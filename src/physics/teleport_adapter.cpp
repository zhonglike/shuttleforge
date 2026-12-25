// WEFTFORGE physics: teleport physics adapter + physics landing
// provider (WF-WORLD-001 Phase D). See teleport_adapter.h for
// the scope contract: 003 spatial-index adaptation and provider
// skeleton only; exact overlap judgment and PhysicsValidated
// land with WF-M5-004 (Phase E).

#include "weftforge/physics/teleport_adapter.h"

#include <algorithm>
#include <cmath>

namespace wf::physics {
namespace {

bool hard_failure(PhysicsScreeningOutcome outcome) {
  return outcome == PhysicsScreeningOutcome::GeometryMissing ||
         outcome == PhysicsScreeningOutcome::QueryFailed ||
         outcome == PhysicsScreeningOutcome::CapacityExceeded ||
         outcome == PhysicsScreeningOutcome::AllocationFailed;
}

void count_screening(PhysicsTeleportAdapterStats& stats,
                     PhysicsScreeningOutcome outcome) {
  switch (outcome) {
    case PhysicsScreeningOutcome::ClearAtBoundsLevel:
      ++stats.screenings_clear;
      break;
    case PhysicsScreeningOutcome::CandidatesPresent:
      ++stats.screenings_candidates;
      break;
    case PhysicsScreeningOutcome::GeometryMissing:
      ++stats.screenings_geometry_missing;
      break;
    case PhysicsScreeningOutcome::QueryFailed:
      ++stats.screenings_query_failed;
      break;
    case PhysicsScreeningOutcome::CapacityExceeded:
      ++stats.screenings_capacity;
      break;
    case PhysicsScreeningOutcome::AllocationFailed:
      ++stats.screenings_allocation;
      break;
  }
}

std::size_t outcome_index(PhysicsScreeningOutcome outcome) {
  return static_cast<std::size_t>(outcome);
}

bool finite_position(const world::WorldPosition& p) {
  return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
}

}  // namespace

const char* to_string(PhysicsScreeningOutcome outcome) {
  switch (outcome) {
    case PhysicsScreeningOutcome::ClearAtBoundsLevel:
      return "clear_at_bounds_level";
    case PhysicsScreeningOutcome::CandidatesPresent:
      return "candidates_present";
    case PhysicsScreeningOutcome::GeometryMissing:
      return "geometry_missing";
    case PhysicsScreeningOutcome::QueryFailed:
      return "query_failed";
    case PhysicsScreeningOutcome::CapacityExceeded:
      return "capacity_exceeded";
    case PhysicsScreeningOutcome::AllocationFailed:
      return "allocation_failed";
  }
  return "query_failed";
}

PhysicsScreeningOutcome classify_screening_error(ErrorCode code) {
  switch (code) {
    case ErrorCode::NotFound:
    case ErrorCode::ParseError:
    case ErrorCode::Unavailable:
      // Missing body/shape, stale cook revision, geometry not
      // cooked: the geometry needed for screening is absent.
      return PhysicsScreeningOutcome::GeometryMissing;
    case ErrorCode::CapacityExceeded:
      return PhysicsScreeningOutcome::CapacityExceeded;
    case ErrorCode::AllocationFailed:
      return PhysicsScreeningOutcome::AllocationFailed;
    default:
      return PhysicsScreeningOutcome::QueryFailed;
  }
}

PhysicsScreeningResult screen_teleport_destination(
    PhysicsWorld& world, BodyId body, const world::WorldPosition& landing,
    const Quat& orientation) {
  PhysicsScreeningResult result;
  result.body = body;

  auto fail = [&](ErrorCode code, std::string detail) {
    result.outcome = classify_screening_error(code);
    result.error_code = code;
    result.detail = std::move(detail);
    return result;
  };

  if (!body.valid()) {
    return fail(ErrorCode::InvalidArgument,
                "screening requested for an invalid BodyId");
  }
  if (!finite_position(landing)) {
    return fail(ErrorCode::InvalidArgument,
                "screening destination is not finite");
  }

  auto state = world.body_state(body);
  if (!state) {
    return fail(state.error().code,
                "no physics body for actor: " + state.error().message);
  }
  result.shape = state.value().shape;
  result.body_linear_velocity = state.value().linear_velocity;
  result.body_angular_velocity = state.value().angular_velocity;
  result.body_orientation = state.value().orientation;

  // A failed generation build leaves the previous generation
  // live; screening against it could miss occupants, so the
  // failure class is reported instead of a bounds verdict.
  if (Status status = world.broadphase_status(); !status) {
    return fail(status.error().code,
                "broadphase generation build failed: " + status.error().message);
  }

  const world::ChunkCoord dest_region = world::chunk_of(landing);
  auto region = world.region_state(dest_region);
  // Collidable semantics (WF-M5-007 P3): Quiescent counts as
  // active for screening/grant purposes.
  result.destination_region_active =
      region && (region.value() == RegionState::Active ||
                 region.value() == RegionState::Quiescent);

  SpatialQueryFilter filter;
  filter.exclude_body = body;
  // Conservative occupancy: all layers/classes count. Filtered
  // exact judgment is WF-M5-004's; screening must never falsely
  // clear because of a layer mask.

  Result<SpatialQueryResult> query = [&]() -> Result<SpatialQueryResult> {
    if (state.value().shape.valid()) {
      if (state.value().shape.version != world.shape_cook_version()) {
        return make_error(
            ErrorCode::ParseError,
            "stale shape revision: body shape version " +
                std::to_string(state.value().shape.version) +
                ", current cook version " +
                std::to_string(world.shape_cook_version()));
      }
      auto shape_state = world.shape_state(state.value().shape);
      if (!shape_state) return shape_state.error();
      if (shape_state.value() != ShapeState::Ready) {
        return make_error(ErrorCode::Unavailable,
                          std::string("body shape is not cooked: state ") +
                              to_string(shape_state.value()));
      }
      ShapeCandidateQuery q;
      q.shape = state.value().shape;
      q.position = landing;
      q.orientation = orientation;
      q.filter = filter;
      return world.query_shape_candidates(q);
    }
    // No-shape body: screen its declared index bounds.
    const Vec3 half = state.value().collider_half_extents;
    OverlapQuery q;
    q.bounds.min = world::WorldPosition{landing.x - half.x, landing.y - half.y,
                                        landing.z - half.z};
    q.bounds.max = world::WorldPosition{landing.x + half.x, landing.y + half.y,
                                        landing.z + half.z};
    q.filter = filter;
    return world.query_overlap(q);
  }();

  if (!query) {
    return fail(query.error().code,
                "destination screening query failed: " + query.error().message);
  }

  result.generation = query.value().generation;
  result.candidates.reserve(query.value().hits.size());
  for (const SpatialQueryHit& hit : query.value().hits) {
    result.candidates.push_back(hit.body);
  }
  std::sort(result.candidates.begin(), result.candidates.end());
  result.candidates.erase(
      std::unique(result.candidates.begin(), result.candidates.end()),
      result.candidates.end());
  result.candidate_count = result.candidates.size();

  const std::string coverage =
      result.destination_region_active
          ? ""
          : "; destination region not Active in physics, index coverage partial";
  if (result.candidate_count == 0) {
    result.outcome = PhysicsScreeningOutcome::ClearAtBoundsLevel;
    result.detail = "bounds_clear: generation " +
                    std::to_string(result.generation) +
                    ", 0 tight-AABB candidates (bounds-level screening; "
                    "exact validation pending WF-M5-004)" +
                    coverage;
  } else {
    result.outcome = PhysicsScreeningOutcome::CandidatesPresent;
    result.detail = "bounds_candidates_present: " +
                    std::to_string(result.candidate_count) +
                    " candidate bodies at destination bounds, generation " +
                    std::to_string(result.generation) +
                    " (exact overlap judgment pending WF-M5-004)" + coverage;
  }
  if (!state.value().shape.valid()) {
    result.detail += "; screened on declared bounds (body has no collision shape)";
  }
  return result;
}

LandingValidationConfig character_aware_landing_config(
    PhysicsWorld& world, BodyId body, LandingValidationConfig base) {
  auto config = world.character_config(body);
  if (!config) return base;
  const double slope_rad =
      config.value().max_slope_degrees * 3.14159265358979323846 / 180.0;
  base.min_support_up_dot = std::cos(slope_rad);
  // tan(89 deg) ~ 57.3; cap keeps the coverage allowance finite
  // and inside the validated config range.
  base.max_support_slope_tan = std::min(std::tan(slope_rad), 100.0);
  return base;
}

bool screening_current(PhysicsWorld& world, const PhysicsScreeningResult& result) {
  if (hard_failure(result.outcome)) return false;
  auto state = world.body_state(result.body);
  if (!state) return false;
  if (state.value().shape != result.shape) return false;
  if (result.shape.valid() &&
      result.shape.version != world.shape_cook_version()) {
    return false;
  }
  if (Status status = world.broadphase_status(); !status) return false;
  return world.broadphase_generation().generation == result.generation;
}

// --- PhysicsTeleportAdapter -------------------------------------------

Result<std::unique_ptr<world::PreparedTeleport>> PhysicsTeleportAdapter::prepare(
    const world::TeleportRequest& request, const world::WorldPosition& landing) {
  ++stats_.prepares;
  PhysicsScreeningResult screening = screen_teleport_destination(
      world_, request.actor, landing, request.target_orientation);
  count_screening(stats_, screening.outcome);
  last_screening_ = screening;

  if (hard_failure(screening.outcome)) {
    ++stats_.prepare_rejections;
    return make_error(screening.error_code,
                      std::string("physics screening ") +
                          to_string(screening.outcome) + ": " + screening.detail);
  }

  // E-004: exact landing validation at commit time (the
  // fallible phase). Hard validation failures reject with the
  // named class; exact penetration rejects unless the caller
  // explicitly accepted the risk. Determination limits
  // (Unsupported / ClearNoSupport / NoShape / RegionInactive)
  // do not reject here: the grade decision belongs to the
  // landing provider + service policy, which already ran.
  LandingValidationResult validation = validate_landing(
      world_, request.actor, landing, request.target_orientation,
      character_aware_landing_config(world_, request.actor,
                                     validation_config_),
      fault_);
  last_validation_ = validation;
  switch (validation.outcome) {
    case LandingValidationOutcome::Validated:
      ++stats_.validations_validated;
      break;
    case LandingValidationOutcome::Blocked:
      ++stats_.validations_blocked;
      break;
    case LandingValidationOutcome::Unsupported:
      ++stats_.validations_unsupported;
      break;
    case LandingValidationOutcome::ClearNoSupport:
      ++stats_.validations_clear_no_support;
      break;
    case LandingValidationOutcome::NoShape:
      ++stats_.validations_no_shape;
      break;
    case LandingValidationOutcome::RegionInactive:
      ++stats_.validations_region_inactive;
      break;
    case LandingValidationOutcome::GeometryMissing:
    case LandingValidationOutcome::QueryFailed:
    case LandingValidationOutcome::CapacityExceeded:
    case LandingValidationOutcome::AllocationFailed:
      ++stats_.validations_hard_failure;
      break;
  }
  if (validation.outcome == LandingValidationOutcome::GeometryMissing ||
      validation.outcome == LandingValidationOutcome::QueryFailed ||
      validation.outcome == LandingValidationOutcome::CapacityExceeded ||
      validation.outcome == LandingValidationOutcome::AllocationFailed) {
    ++stats_.prepare_rejections;
    return make_error(validation.error_code,
                      std::string("physics landing validation ") +
                          to_string(validation.outcome) + ": " +
                          validation.detail);
  }
  if (validation.outcome == LandingValidationOutcome::Blocked &&
      request.landing_policy != world::LandingPolicyKind::CallerAcceptsRisk) {
    ++stats_.prepare_rejections;
    ++stats_.prepare_blocked_rejections;
    return make_error(ErrorCode::Unavailable,
                      "landing_blocked: " + validation.detail);
  }

  auto prepared = std::make_unique<PhysicsPreparedTeleport>();
  prepared->body = request.actor;
  prepared->landing = landing;
  prepared->screening = screening;
  prepared->validation = validation;
  prepared->has_validation = true;
  prepared->velocity_policy = request.velocity_policy;
  prepared->set_angular_velocity = request.set_angular_velocity;
  prepared->current_velocity = screening.body_linear_velocity;
  prepared->current_angular_velocity = screening.body_angular_velocity;
  prepared->current_orientation = screening.body_orientation;
  // E-006 character velocity semantics (design section 20.2):
  // velocity policies act on the character's own velocity (the
  // controller-relative velocity), so policies resolve against
  // it — the body desc velocity additionally carries ground
  // carry and is overwritten by the character phase. Character
  // angular velocity is gameplay-owned (solver treats it as
  // zero), captured as zero. No character phase runs between
  // prepare and the step boundary, so the resolved audit value
  // equals the applied own velocity exactly.
  if (auto cstate = world_.character_state(request.actor); cstate) {
    prepared->actor_is_character = true;
    // Teleport momentum (stick component removed while
    // grounded): the exact input the step-boundary hook
    // applies the policy to.
    prepared->current_velocity = cstate.value().teleport_momentum_velocity;
    prepared->current_angular_velocity = Vec3{};
  }
  return Result<std::unique_ptr<world::PreparedTeleport>>(std::move(prepared));
}

void PhysicsTeleportAdapter::commit(
    world::PreparedTeleport& prepared_base,
    const std::optional<Vec3>& applied_velocity,
    const std::optional<Vec3>& applied_angular_velocity,
    const Quat& orientation) {
  ++stats_.commits;
  last_recorded_velocity_ = applied_velocity;
  auto* prepared = dynamic_cast<PhysicsPreparedTeleport*>(&prepared_base);
  if (prepared == nullptr) {
    ++stats_.consistency_errors;
    last_consistency_error_ =
        "commit received a foreign PreparedTeleport (not from this adapter)";
    return;
  }

  // Drift detection: the screening credential names a shape
  // revision and generation. Drift cannot un-commit the world
  // layer (it already moved), so the position update still
  // applies; the drift is counted and the stale screening is
  // never reused (screening_current() reports it stale).
  if (!screening_current(world_, prepared->screening)) {
    ++stats_.revision_drifts;
  }
  // E-004: re-verify the exact validation snapshot at commit.
  // Prepare ran it fresh in this same transaction, so drift
  // here means state changed between prepare and commit; it is
  // counted and the stale verdict is never reused (the next
  // prepare re-validates from scratch).
  if (prepared->has_validation &&
      !landing_validation_current(world_, prepared->validation)) {
    ++stats_.validation_drifts;
  }

  // WF-M5-005: queue a step-boundary physics commit. Position,
  // orientation, and velocity policy apply atomically at the next
  // step boundary; contact invalidation, wake, and the
  // BodyTeleported audit event ride the commit. Queueing validated
  // state cannot fail after a successful prepare (body existence
  // was proven there); a queue failure is a consistency error.
  TeleportCommitRequest commit_request;
  commit_request.body = prepared->body;
  commit_request.position = prepared->landing;
  commit_request.orientation = orientation;
  switch (prepared->velocity_policy) {
    case world::VelocityPolicyKind::PreserveWorldVelocity:
      commit_request.velocity_policy = TeleportVelocityPolicy::Preserve;
      break;
    case world::VelocityPolicyKind::ClearVelocity:
      commit_request.velocity_policy = TeleportVelocityPolicy::Reset;
      break;
    case world::VelocityPolicyKind::SetVelocity:
      commit_request.velocity_policy = TeleportVelocityPolicy::Set;
      commit_request.set_velocity = applied_velocity.value_or(Vec3{});
      commit_request.set_angular_velocity =
          applied_angular_velocity.value_or(prepared->set_angular_velocity);
      break;
    case world::VelocityPolicyKind::TransformVelocity:
      // Physics rotates the body's live velocity by the
      // orientation delta at the step boundary (005 contract);
      // the service-resolved value is the audit record of the
      // same rotation against prepare-time state.
      commit_request.velocity_policy = TeleportVelocityPolicy::Transform;
      break;
  }
  if (Status status = world_.queue_teleport_commit(commit_request); !status) {
    ++stats_.consistency_errors;
    last_consistency_error_ =
        "queue_teleport_commit failed at commit after successful prepare: " +
        status.error().message;
    return;
  }
  ++stats_.commits_queued;
}

void PhysicsTeleportAdapter::abort(world::PreparedTeleport& /*prepared*/) {
  // prepare never mutated physics state; nothing to roll back.
  ++stats_.aborts;
}

std::optional<double> PhysicsTeleportAdapter::default_footprint_m(
    world::WorldObjectId actor) const {
  auto state = world_.body_state(actor);
  if (!state) return std::nullopt;
  if (state.value().shape.valid()) {
    auto extents =
        world_.shape_required_half_extents(state.value().shape,
                                           state.value().orientation);
    if (extents) {
      return static_cast<double>(
          std::max(extents.value().x, extents.value().z));
    }
    // Unbounded (plane) or unready shape: no finite shape-true
    // footprint; fall through to declared bounds below only when
    // the body declares finite bounds.
    if (!state.value().shape_half_extents.has_value()) return std::nullopt;
    const Vec3 half = state.value().shape_half_extents.value();
    return static_cast<double>(std::max(half.x, half.z));
  }
  const Vec3 half = state.value().collider_half_extents;
  return static_cast<double>(std::max(half.x, half.z));
}

// --- PhysicsLandingProvider -------------------------------------------

namespace {

std::size_t validation_index(LandingValidationOutcome outcome) {
  return static_cast<std::size_t>(outcome);
}

// WF-M5-007 P1: convert an inner ground contact point to the
// actor body-origin pose resting on it (shape bottom under the
// target orientation). Exact validation and the commit both use
// this pose; without it, derived terrain (a real body since
// P1) correctly vetoes every ground landing as penetration.
world::WorldPosition ground_point_to_body_pose(PhysicsWorld& world, BodyId actor,
                                               Quat orientation,
                                               world::WorldPosition ground) {
  auto actor_state = world.body_state(actor);
  if (!actor_state || !actor_state.value().shape.valid()) return ground;
  auto cooked = world.cooked_shape(actor_state.value().shape);
  if (!cooked || !cooked.value()->bounds.finite) return ground;
  const ShapeBounds& bounds = cooked.value()->bounds;
  double min_y = std::numeric_limits<double>::max();
  for (int i = 0; i < 8; ++i) {
    const Vec3 corner{(i & 1) ? bounds.max.x : bounds.min.x,
                      (i & 2) ? bounds.max.y : bounds.min.y,
                      (i & 4) ? bounds.max.z : bounds.min.z};
    const Vec3 rotated = orientation.rotate(corner);
    min_y = std::min(min_y, static_cast<double>(rotated.y));
  }
  ground.y -= min_y;
  return ground;
}

bool validation_hard_failure(LandingValidationOutcome outcome) {
  return outcome == LandingValidationOutcome::GeometryMissing ||
         outcome == LandingValidationOutcome::QueryFailed ||
         outcome == LandingValidationOutcome::CapacityExceeded ||
         outcome == LandingValidationOutcome::AllocationFailed;
}

}  // namespace

PhysicsLandingProvider::CandidateVerdict
PhysicsLandingProvider::evaluate_candidate(const world::TeleportRequest& request,
                                           const world::WorldPosition& point,
                                           bool use_inner_landing) {
  CandidateVerdict verdict;
  verdict.landing = point;

  std::string inner_detail;
  world::LandingGrade inner_grade = world::LandingGrade::Unknown;
  if (inner_ != nullptr) {
    // Inner ground determination at this exact point: the
    // inner provider's own search must not run per candidate,
    // so assess with RejectIfUnsafe semantics (exact point).
    world::TeleportRequest inner_request = request;
    inner_request.landing_policy = world::LandingPolicyKind::RejectIfUnsafe;
    world::LandingAssessment inner = inner_->assess(inner_request, point);
    inner_grade = inner.grade;
    inner_detail = inner.detail;
    if (use_inner_landing && inner_grade != world::LandingGrade::Unknown) {
      verdict.landing = ground_point_to_body_pose(
          world_, request.actor, request.target_orientation, inner.landing);
    }
  }
  verdict.inner_ground = inner_grade == world::LandingGrade::GroundOnly ||
                         inner_grade == world::LandingGrade::PhysicsValidated;

  // Phase D screening observability (counters + last result).
  PhysicsScreeningResult screening = screen_teleport_destination(
      world_, request.actor, verdict.landing, request.target_orientation);
  ++counts_[outcome_index(screening.outcome)];
  last_screening_ = screening;

  LandingValidationResult validation = validate_landing(
      world_, request.actor, verdict.landing, request.target_orientation,
      character_aware_landing_config(world_, request.actor, config_),
      fault_);
  ++validation_counts_[validation_index(validation.outcome)];
  last_validation_ = validation;
  verdict.validation = validation;

  const std::string inner_note =
      inner_ != nullptr
          ? std::string("; inner_grade=") + world::to_string(inner_grade) +
                (inner_detail.empty() ? "" : " (" + inner_detail + ")")
          : "; no inner provider";
  const std::string screening_note = "; screening: " + screening.detail;
  // E-006: make the actor-relative support strategy visible in
  // the determination basis whenever it differs from the host
  // default threshold.
  std::string strategy_note;
  if (world_.character_attached(request.actor)) {
    strategy_note = "; character support strategy threshold_up_dot=" +
                    std::to_string(validation.support_threshold_up_dot);
  }

  switch (validation.outcome) {
    case LandingValidationOutcome::Validated:
      // Full physics proof (penetration-free + footprint
      // support + complete coverage + fresh snapshot).
      verdict.grade = world::LandingGrade::PhysicsValidated;
      verdict.winnable = true;
      verdict.detail = validation.detail + inner_note + strategy_note;
      break;
    case LandingValidationOutcome::ClearNoSupport: {
      // Physics-neutral: no obstruction, no physics ground.
      // Upgrade only on the full remaining proof: inner ground
      // support + complete region coverage + coverage actually
      // evaluated (bounded shape) + fresh snapshot.
      const bool coverage_evaluated = validation.support_samples_total > 0;
      if (verdict.inner_ground && validation.destination_region_active &&
          coverage_evaluated && landing_validation_current(world_, validation)) {
        verdict.grade = world::LandingGrade::PhysicsValidated;
        verdict.winnable = true;
        verdict.detail =
            "physics_validated: exact overlap clear, inner ground support "
            "proven, region coverage complete, snapshot fresh (generation " +
            std::to_string(validation.generation) + ")" + inner_note +
            screening_note;
      } else {
        verdict.grade = inner_grade;
        verdict.fallback = verdict.inner_ground;
        verdict.detail = validation.detail + inner_note + screening_note;
      }
      break;
    }
    case LandingValidationOutcome::Blocked:
      // Exact penetration vetoes any inner determination.
      verdict.grade = world::LandingGrade::Unknown;
      verdict.detail = "landing_blocked: " + validation.detail + inner_note + strategy_note;
      break;
    case LandingValidationOutcome::Unsupported:
      // Physics ground present but inadequate: vetoes inner
      // support (the actor would fall or tip at this pose).
      verdict.grade = world::LandingGrade::Unknown;
      verdict.detail =
          "landing_unsupported: " + validation.detail + inner_note +
          strategy_note;
      break;
    case LandingValidationOutcome::RegionInactive:
    case LandingValidationOutcome::NoShape:
      // Determination limits: preserve the inner grade, never
      // upgrade (coverage incomplete / no shape to validate).
      verdict.grade = inner_grade;
      verdict.fallback = verdict.inner_ground;
      verdict.detail = validation.detail + inner_note + screening_note;
      // E-006: RegionInactive with the region resident/active
      // is transient (the covering broadphase generation has
      // not published yet): signal pending so the service
      // re-waits for the next physics step instead of
      // rejecting a destination that just finished streaming.
      // NoShape is permanent and never pending.
      verdict.pending =
          validation.outcome == LandingValidationOutcome::RegionInactive;
      break;
    case LandingValidationOutcome::GeometryMissing:
    case LandingValidationOutcome::QueryFailed:
    case LandingValidationOutcome::CapacityExceeded:
    case LandingValidationOutcome::AllocationFailed:
      verdict.grade = world::LandingGrade::Unknown;
      verdict.detail = std::string("physics_validation_") +
                       to_string(validation.outcome) + ": " +
                       validation.detail + inner_note;
      break;
  }
  return verdict;
}

world::LandingAssessment PhysicsLandingProvider::search_landing(
    const world::TeleportRequest& request,
    const world::WorldPosition& destination, const CandidateVerdict& first) {
  // Deterministic ring search (heightfield provider order:
  // center, then rings by increasing radius, 8 directions per
  // ring). Each candidate gets an exact verdict; the first
  // PhysicsValidated candidate wins, else the first GroundOnly
  // fallback, else a named exhaustion failure.
  std::optional<CandidateVerdict> fallback;
  if (first.fallback) fallback = first;
  bool any_pending = first.pending;

  auto consider = [&](CandidateVerdict verdict) -> std::optional<world::LandingAssessment> {
    ++search_tried_;
    if (verdict.pending) any_pending = true;
    if (verdict.winnable) {
      world::LandingAssessment out;
      out.grade = world::LandingGrade::PhysicsValidated;
      out.landing = verdict.landing;
      out.adjusted = !(verdict.landing == destination);
      out.detail = verdict.detail;
      return out;
    }
    if (verdict.fallback && !fallback.has_value()) {
      fallback = verdict;
    }
    return std::nullopt;
  };

  // Y resolution for a search XZ: inner ground Y first (when
  // the inner provider supports the point); when exact
  // validation blocks that Y with penetration, retry once at
  // the physics resting Y (standing on physics geometry).
  auto evaluate_xz = [&](double x, double z) -> std::optional<world::LandingAssessment> {
    world::WorldPosition point{x, destination.y, z};
    CandidateVerdict verdict = evaluate_candidate(request, point, true);
    if (auto won = consider(verdict)) return won;
    // E-006: retry at the physics resting Y also when the
    // exact-point Y floats above the surface (Unsupported by
    // gap, or ClearNoSupport with no inner ground determination
    // to contradict — e.g. slope candidates searched at the
    // center Y): the resting pose is the true standing
    // candidate. Search order and determinism are unchanged.
    if (verdict.validation.outcome == LandingValidationOutcome::Blocked ||
        verdict.validation.outcome == LandingValidationOutcome::Unsupported ||
        (verdict.validation.outcome ==
             LandingValidationOutcome::ClearNoSupport &&
         !verdict.inner_ground)) {
      auto state = world_.body_state(request.actor);
      double probe_y = destination.y + 2.0;
      if (state && state.value().shape.valid()) {
        auto extents = world_.shape_required_half_extents(
            state.value().shape, request.target_orientation);
        if (extents) probe_y += extents.value().y;
      }
      // Probe from above the blocking geometry so the downward
      // cast finds its top surface instead of starting inside it.
      probe_y = std::max(probe_y, verdict.landing.y + 2.0);
      if (auto resting = physics_resting_y(world_, request.actor, x, probe_y, z,
                                           request.target_orientation)) {
        CandidateVerdict retry =
            evaluate_candidate(request, world::WorldPosition{x, *resting, z},
                               false);
        if (auto won = consider(retry)) return won;
      }
    }
    return std::nullopt;
  };

  std::size_t tried = 0;
  const double radius = request.landing_search_radius_m;
  for (double ring = config_.search_step_m; ring <= radius + 1e-9;
       ring += config_.search_step_m) {
    for (int i = 0; i < 8; ++i) {
      if (tried >= config_.max_search_candidates) break;
      ++tried;
      const double angle = 3.14159265358979323846 * static_cast<double>(i) / 4.0;
      const double x = destination.x + ring * std::cos(angle);
      const double z = destination.z + ring * std::sin(angle);
      if (auto won = evaluate_xz(x, z)) return *won;
    }
    if (tried >= config_.max_search_candidates) break;
  }

  world::LandingAssessment out;
  if (fallback.has_value()) {
    out.grade = world::LandingGrade::GroundOnly;
    out.landing = fallback->landing;
    out.adjusted = !(fallback->landing == destination);
    out.detail = fallback->detail;
    return out;
  }
  out.grade = world::LandingGrade::Unknown;
  out.landing = destination;
  out.detail = "landing_search_exhausted: no validated landing within " +
               std::to_string(radius) + " m (" + std::to_string(tried) +
               " candidates exact-checked); center verdict: " + first.detail;
  // E-006: candidates were undeterminable only because the
  // covering generation had not published; retry next update
  // instead of rejecting.
  out.determination_pending = any_pending;
  return out;
}

world::LandingAssessment PhysicsLandingProvider::assess(
    const world::TeleportRequest& request, const world::WorldPosition& destination) {
  // Region coverage must reflect current partition residency
  // before any grade judgment: hosts may assess in the same
  // frame a destination chunk became resident, before their
  // own sync step. When a partition is wired, sync first
  // (idempotent coverage maintenance); without one, region
  // state is whatever the host last synced and validation
  // reports it honestly.
  if (partition_ != nullptr) {
    // Coverage maintenance only: a sync failure (e.g. shut-down
    // world) is reported honestly by validation below as
    // RegionInactive/QueryFailed, never upgraded past.
    (void)world_.sync_regions(*partition_);
  }
  // Center candidate: the inner provider's landing when it
  // supports the destination (its own FindSafeLanding search
  // runs inside assess for the center point, preserving the
  // Phase C contract), else the destination itself.
  world::WorldPosition center = destination;
  bool center_adjusted = false;
  if (inner_ != nullptr) {
    world::LandingAssessment inner = inner_->assess(request, destination);
    if (inner.grade != world::LandingGrade::Unknown) {
      center = ground_point_to_body_pose(world_, request.actor,
                                         request.target_orientation, inner.landing);
      center_adjusted = inner.adjusted;
    }
  }

  CandidateVerdict verdict = evaluate_candidate(request, center, false);
  // evaluate_candidate re-ran the inner provider at the center
  // point with exact-point semantics; the inner search landing
  // is preserved as the candidate point.
  verdict.landing = center;

  const bool searchable =
      request.landing_policy == world::LandingPolicyKind::FindSafeLanding &&
      !validation_hard_failure(verdict.validation.outcome) &&
      verdict.validation.outcome != LandingValidationOutcome::NoShape &&
      !verdict.pending;
  if (!verdict.winnable && searchable) {
    return search_landing(request, destination, verdict);
  }

  world::LandingAssessment out;
  out.grade = verdict.grade;
  out.landing = center;
  out.adjusted = center_adjusted || !(center == destination);
  out.detail = verdict.detail;
  out.determination_pending = verdict.pending && !verdict.winnable &&
                              !verdict.fallback;
  return out;
}

std::uint64_t PhysicsLandingProvider::screenings(
    PhysicsScreeningOutcome outcome) const {
  return counts_[outcome_index(outcome)];
}

std::uint64_t PhysicsLandingProvider::validations(
    LandingValidationOutcome outcome) const {
  return validation_counts_[validation_index(outcome)];
}

}  // namespace wf::physics
