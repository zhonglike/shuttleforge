#pragma once

// WEFTFORGE physics: teleport physics adapter + physics landing
// provider (WF-WORLD-001 Phase D + E-004; stage verdict
// docs/reviews/WORLD_001_C_STAGE_VERDICT.md, E-004 verdict
// docs/reviews/EDITOR_001_CLOSING_VERDICT.md).
//
// Phase D scope is the WF-M5-003 spatial-index adaptation:
// - prepare screens the destination against the published
//   broadphase generation (003 verified queries) and classifies
//   the outcome into five distinguishable classes; it never
//   mutates physics state and never breaks current contacts.
// - commit moves the body through the physics step-boundary
//   commit queue (WF-M5-005), so the spatial index updates at
//   the next step boundary and old contacts invalidate through
//   the WF-M5-004 TeleportCommitted hook (never bypassed).
// - abort is side-effect free.
//
// Phase E-004 adds exact landing validation
// (landing_validation.h): prepare re-validates the landing
// pose with WF-M5-004 exact geometry at commit time and
// rejects exact penetration (except under CallerAcceptsRisk,
// where the caller explicitly owns the risk); the landing
// provider grants PhysicsValidated only on the full proof
// (no penetration + footprint support + complete region
// coverage + fresh snapshot). Bounds-level screening alone
// still never upgrades a grade: "no candidates" is not proof
// that the destination is physically clear.

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/physics/landing_validation.h"
#include "weftforge/physics/physics_types.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/world/teleport_service.h"

namespace wf::physics {

// Five-class screening outcome (stage verdict: geometry missing,
// query failed, capacity exceeded, allocation failed, and truly
// no collision must be distinguishable and never impersonate one
// another). CandidatesPresent is the honest middle state of
// bounds-level screening: tight-AABB candidates exist, so exact
// geometry (WF-M5-004) must decide; it is neither "collision"
// nor "no collision".
enum class PhysicsScreeningOutcome {
  ClearAtBoundsLevel,  // no tight-AABB candidates in the generation read
  CandidatesPresent,   // bounds candidates exist; exact judgment pending
  GeometryMissing,     // body/shape missing, unready, or stale revision
  QueryFailed,         // query rejected/failed for a named reason
  CapacityExceeded,    // broadphase capacity budget tripped
  AllocationFailed,    // allocation failure in the query path
};

const char* to_string(PhysicsScreeningOutcome outcome);

// Pure error-code classification, unit-tested for every code so
// the five classes stay distinct even where an integration test
// cannot force the underlying failure (allocation failure).
PhysicsScreeningOutcome classify_screening_error(ErrorCode code);

struct PhysicsScreeningResult {
  PhysicsScreeningOutcome outcome = PhysicsScreeningOutcome::QueryFailed;
  // Originating error code for hard-failure outcomes (Ok for
  // Clear/Candidates), so prepare can reject with the precise
  // named error instead of a generic one.
  ErrorCode error_code = ErrorCode::Ok;
  BodyId body = kInvalidBodyId;
  // The body's real linear velocity at screen time (velocity
  // policies resolve against it). Empty when the body is unknown.
  std::optional<Vec3> body_linear_velocity;
  // E-005: angular velocity and orientation at screen time, so
  // the service can resolve the angular policy half and the
  // Transform rotation against real state.
  std::optional<Vec3> body_angular_velocity;
  std::optional<Quat> body_orientation;
  // Shape revision screened against (invalid for no-shape bodies
  // screened on declared bounds).
  ShapeHandle shape = kInvalidShapeHandle;
  // Published broadphase generation actually read (0 = none read).
  std::uint64_t generation = 0;
  // Destination home region was Active (static-ready) at screen
  // time. When false, index coverage of the destination is
  // partial and ClearAtBoundsLevel is qualified accordingly.
  bool destination_region_active = false;
  std::size_t candidate_count = 0;
  std::vector<BodyId> candidates;  // sorted, self excluded
  std::string detail;
};

// Bounds-level destination screening through the WF-M5-003
// verified queries (query_shape_candidates for shaped bodies,
// query_overlap on declared bounds for no-shape bodies). Reads
// exactly one published generation; never mutates physics state.
PhysicsScreeningResult screen_teleport_destination(
    PhysicsWorld& world, BodyId body, const world::WorldPosition& landing,
    const Quat& orientation);

// True when `result` may still be trusted: the body is still
// registered with the same shape revision, the world still
// publishes the same generation, and the last generation build
// did not fail. Stale results must be re-screened, never reused
// (stage verdict: old BodyId / Shape Revision / Generation
// results must not be reused by new state).
bool screening_current(PhysicsWorld& world, const PhysicsScreeningResult& result);

// Actor-relative landing support strategy (WF-WORLD-001
// E-006, design section 20.3): landing validation already
// judges the actor's real shape and footprint; for an attached
// WEFT BODY character the support-quality thresholds derive
// from the character's walkable slope (min_support_up_dot =
// cos(max_slope), max_support_slope_tan = tan(max_slope)) so
// "supported" means "this actor can stand here". All other
// parameters keep the host configuration. Non-character actors
// return `base` unchanged. The five PhysicsValidated granting
// conditions are unchanged; only the support strategy becomes
// actor-configured, and the applied threshold is recorded in
// LandingValidationResult::support_threshold_up_dot.
LandingValidationConfig character_aware_landing_config(
    PhysicsWorld& world, BodyId body, LandingValidationConfig base);

// Adapter-private prepared state: the commit credential's physics
// half. Captures the screened revision so commit can detect
// drift between prepare and commit.
struct PhysicsPreparedTeleport final : world::PreparedTeleport {
  BodyId body = kInvalidBodyId;
  world::WorldPosition landing;
  PhysicsScreeningResult screening;
  // Exact landing validation captured at prepare (WF-WORLD-001
  // E-004): commit re-verifies its freshness before applying.
  LandingValidationResult validation;
  bool has_validation = false;
  // Request velocity policy captured at prepare (WF-M5-005): commit
  // maps it to the physics step-boundary commit policy.
  world::VelocityPolicyKind velocity_policy = world::VelocityPolicyKind::ClearVelocity;
  // SetVelocity angular half captured at prepare (E-005).
  Vec3 set_angular_velocity{};
  // E-006: the actor is an attached WEFT BODY character; the
  // prepared current_velocity is the character's own velocity
  // (the policy target), not the body desc velocity.
  bool actor_is_character = false;
};

struct PhysicsTeleportAdapterStats {
  std::uint64_t prepares = 0;
  std::uint64_t prepare_rejections = 0;
  std::uint64_t commits = 0;
  std::uint64_t commits_queued = 0;  // step-boundary commits queued (WF-M5-005)
  std::uint64_t aborts = 0;
  // Commit-time contract violations (a step prepare proved
  // infallible failed). Observable, never silent; must stay 0 in
  // every service-driven flow.
  std::uint64_t consistency_errors = 0;
  // Shape revision / generation drift detected at commit. The
  // position update still applies (commit is infallible by
  // contract and the world layer already committed), but the
  // screening credential is marked stale and counted.
  std::uint64_t revision_drifts = 0;
  std::uint64_t screenings_clear = 0;
  std::uint64_t screenings_candidates = 0;
  std::uint64_t screenings_geometry_missing = 0;
  std::uint64_t screenings_query_failed = 0;
  std::uint64_t screenings_capacity = 0;
  std::uint64_t screenings_allocation = 0;
  // Exact landing validation (E-004) counters.
  std::uint64_t validations_validated = 0;
  std::uint64_t validations_blocked = 0;
  std::uint64_t validations_unsupported = 0;
  std::uint64_t validations_clear_no_support = 0;
  std::uint64_t validations_no_shape = 0;
  std::uint64_t validations_region_inactive = 0;
  std::uint64_t validations_hard_failure = 0;
  // Prepares rejected because exact validation proved
  // penetration (non-CallerAcceptsRisk policies).
  std::uint64_t prepare_blocked_rejections = 0;
  // Validation snapshots found stale at commit (drift counted;
  // the world-layer commit already happened, so the position
  // update still applies and the stale verdict is never reused).
  std::uint64_t validation_drifts = 0;
};

// ITeleportPhysicsAdapter over a live PhysicsWorld (non-owning;
// the world must outlive the adapter). Attaching this adapter
// asserts physics integration: an Actor without a registered
// body fails prepare with NotFound instead of silently
// teleporting world-layer-only (hosts with body-less actors use
// the Null adapter).
class PhysicsTeleportAdapter final : public world::ITeleportPhysicsAdapter {
 public:
  explicit PhysicsTeleportAdapter(PhysicsWorld& world) : world_(world) {}

  // Screens the destination, runs exact landing validation
  // (E-004), and captures the commit credential. Hard screening
  // or validation failures (GeometryMissing / QueryFailed /
  // CapacityExceeded / AllocationFailed) reject with a named
  // error and zero side effects. Exact penetration (Blocked)
  // rejects unless the request policy is CallerAcceptsRisk.
  // CandidatesPresent alone never rejects: bounds candidates
  // are not proof of collision — the exact verdict decides. On
  // success, PreparedTeleport::current_velocity carries the
  // body's real linear velocity so velocity policies resolve
  // against truth, and the credential carries the validation
  // snapshot commit re-verifies.
  Result<std::unique_ptr<world::PreparedTeleport>> prepare(
      const world::TeleportRequest& request,
      const world::WorldPosition& landing) override;

  // Queues a physics teleport commit (WF-M5-005): position,
  // orientation, and the request's velocity policy apply atomically
  // at the next PhysicsWorld step boundary (contact invalidation
  // and wake ride the commit; BodyTeleported audit event records
  // the policy). The world-layer commit already happened; the
  // one-step physics lag is the step-boundary contract.
  void commit(world::PreparedTeleport& prepared,
              const std::optional<Vec3>& applied_velocity,
              const std::optional<Vec3>& applied_angular_velocity,
              const Quat& orientation) override;
  void abort(world::PreparedTeleport& prepared) override;

  bool applies_velocity() const override { return true; }
  bool applies_orientation() const override { return true; }
  // Shape-true default footprint (design review ruling 6, Phase
  // D): ground-plane radius covering the body's current shape
  // bounds (declared bounds for no-shape bodies). nullopt when
  // the body is unknown, so the service falls back honestly.
  std::optional<double> default_footprint_m(world::WorldObjectId actor) const override;

  // Exact-validation configuration + test fault seam (E-004).
  void set_landing_validation_config(LandingValidationConfig config) {
    validation_config_ = config;
  }
  const LandingValidationConfig& landing_validation_config() const {
    return validation_config_;
  }
  void set_fault_injection(LandingFaultInjection fault) { fault_ = fault; }

  const PhysicsTeleportAdapterStats& stats() const { return stats_; }
  const std::optional<PhysicsScreeningResult>& last_screening() const {
    return last_screening_;
  }
  const std::optional<LandingValidationResult>& last_validation() const {
    return last_validation_;
  }
  const std::string& last_consistency_error() const { return last_consistency_error_; }
  const std::optional<Vec3>& last_recorded_velocity() const {
    return last_recorded_velocity_;
  }

 private:
  PhysicsWorld& world_;
  LandingValidationConfig validation_config_;
  LandingFaultInjection fault_;
  PhysicsTeleportAdapterStats stats_;
  std::optional<PhysicsScreeningResult> last_screening_;
  std::optional<LandingValidationResult> last_validation_;
  std::string last_consistency_error_;
  std::optional<Vec3> last_recorded_velocity_;
};

// Physics landing provider (Phase D skeleton upgraded by
// E-004): composes an inner provider (e.g.
// HeightfieldLandingProvider, GroundOnly) with exact landing
// validation (landing_validation.h).
//
// Grade rules (E-004 verdict):
// - PhysicsValidated only on the full proof: exact validation
//   Validated, or exact overlap clear + inner ground support +
//   complete region coverage + fresh snapshot. Never from a
//   single overlap query or bounds screening alone.
// - Exact penetration (Blocked) vetoes any inner determination
//   (Unknown), except that FindSafeLanding searches for a
//   validated landing first.
// - Physics ground present but support inadequate
//   (Unsupported) vetoes likewise; physics-neutral clear
//   (ClearNoSupport) preserves the inner grade and upgrades
//   it only under the proof above.
// - RegionInactive / NoShape preserve the inner grade (never
//   PhysicsValidated); hard failures return Unknown with the
//   named class.
// Screening classes stay observable via last_screening() and
// per-class counters (Phase D observability preserved);
// validation outcomes via last_validation() and validations().
class PhysicsLandingProvider final : public world::ILandingSafetyProvider {
 public:
  PhysicsLandingProvider(PhysicsWorld& world,
                         world::ILandingSafetyProvider* inner = nullptr,
                         LandingValidationConfig config = {})
      : world_(world), inner_(inner), config_(config) {}

  world::LandingAssessment assess(const world::TeleportRequest& request,
                                  const world::WorldPosition& destination) override;

  void set_fault_injection(LandingFaultInjection fault) { fault_ = fault; }
  const LandingValidationConfig& config() const { return config_; }

  // Optional partition wiring: when set, assess() syncs
  // physics region coverage from current partition residency
  // before judging, so a destination chunk that became
  // resident this frame is judged with current coverage.
  // Hosts that sync regions themselves before driving the
  // teleport service may leave this unset.
  void set_partition(const world::WorldPartition* partition) {
    partition_ = partition;
  }

  const std::optional<PhysicsScreeningResult>& last_screening() const {
    return last_screening_;
  }
  std::uint64_t screenings(PhysicsScreeningOutcome outcome) const;
  const std::optional<LandingValidationResult>& last_validation() const {
    return last_validation_;
  }
  std::uint64_t validations(LandingValidationOutcome outcome) const;
  std::uint64_t search_candidates_tried() const { return search_tried_; }

 private:
  // One candidate evaluation: inner ground determination +
  // exact validation + grade decision (no search).
  struct CandidateVerdict {
    world::LandingGrade grade = world::LandingGrade::Unknown;
    world::WorldPosition landing;
    LandingValidationResult validation;
    bool inner_ground = false;   // inner proved ground support
    bool winnable = false;       // PhysicsValidated-grade candidate
    bool fallback = false;       // GroundOnly-grade fallback candidate
    // E-006: determination transiently impossible (destination
    // region active but no published generation covers it yet);
    // the service re-waits instead of rejecting.
    bool pending = false;
    std::string detail;
  };
  CandidateVerdict evaluate_candidate(const world::TeleportRequest& request,
                                      const world::WorldPosition& point,
                                      bool use_inner_landing);
  world::LandingAssessment search_landing(const world::TeleportRequest& request,
                                          const world::WorldPosition& destination,
                                          const CandidateVerdict& first);

  PhysicsWorld& world_;
  world::ILandingSafetyProvider* inner_ = nullptr;
  const world::WorldPartition* partition_ = nullptr;
  LandingValidationConfig config_;
  LandingFaultInjection fault_;
  std::optional<PhysicsScreeningResult> last_screening_;
  std::optional<LandingValidationResult> last_validation_;
  std::uint64_t counts_[6] = {};
  std::uint64_t validation_counts_[10] = {};
  std::uint64_t search_tried_ = 0;
};

}  // namespace wf::physics
