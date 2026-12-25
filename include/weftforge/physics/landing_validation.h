#pragma once

// WEFTFORGE physics: exact teleport landing validation
// (WF-WORLD-001 Phase E-004; verdict
// docs/reviews/EDITOR_001_CLOSING_VERDICT.md, design
// docs/design/WORLD_001_TELEPORT_DESIGN.md section 17.1/18).
//
// Phase D screening (teleport_adapter.h) answers only "do
// tight-AABB candidates exist at the destination bounds". This
// module answers the exact question with WF-M5-004 geometry:
// does the actor's REAL collision shape, placed at the landing
// pose with the request's target orientation, penetrate any
// body, and is it supported by ground under its actual
// footprint? Broadphase candidates are only the screening
// input; every verdict comes from exact overlap/contact
// geometry (overlap_pair / collide_pair) and exact raycasts.
//
// PhysicsValidated is never granted by a single overlap query:
// validate_landing() proves (a) no penetration beyond the
// WF-M5-004 centralized tolerance, (b) ground support under the
// shape-true footprint (contact + footprint coverage), (c) the
// destination region's physics index coverage is complete
// (region Active), and (d) the result is bound to a
// (shape revision, broadphase generation, step, candidate pose)
// snapshot that landing_validation_current() can re-verify at
// commit time. Hard failures (geometry missing, query failed,
// capacity, allocation) are named outcomes, never "no
// collision".
//
// Validation is read-only: it never mutates physics state, so
// prepare/abort/failure paths keep the Phase D zero-side-effect
// contract. Tolerances for geometry come from
// NarrowphaseConfig (WF-M5-004 centralized config); this module
// adds only landing-policy parameters (support slope quality,
// resting gap, footprint coverage allowance), all named in
// LandingValidationConfig.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/physics/physics_types.h"
#include "weftforge/physics/physics_world.h"

namespace wf::physics {

enum class LandingValidationOutcome {
  // Physics-side proof complete: no penetration, footprint
  // support proven, region coverage complete, snapshot fresh.
  Validated,
  // No penetration and no physics ground found beneath the
  // footprint (physics-neutral: an inner ground provider may
  // still prove support, e.g. heightfield terrain that is not
  // physics geometry).
  ClearNoSupport,
  // Exact penetration beyond tolerance against at least one
  // body. The landing pose is physically occupied.
  Blocked,
  // Ground is present but support is inadequate: floating gap
  // beyond tolerance, support normal too steep, or footprint
  // coverage incomplete (cliff edge / half-suspended).
  Unsupported,
  // The actor body has no collision shape: exact validation is
  // impossible (declared bounds are not geometry). Never
  // PhysicsValidated.
  NoShape,
  // Destination region is not Active: index coverage partial,
  // so no exact verdict may be granted. A penetration found
  // against a known candidate is still reported as Blocked
  // (penetration is sound evidence even with partial coverage).
  RegionInactive,
  GeometryMissing,    // body/shape missing, unready, stale revision
  QueryFailed,        // exact query failed for a named reason
  CapacityExceeded,   // candidate/query capacity budget tripped
  AllocationFailed,   // allocation failure in the validation path
};

const char* to_string(LandingValidationOutcome outcome);
// True for outcomes that must reject a prepare / veto a grade:
// Blocked plus the four hard-failure classes. ClearNoSupport,
// Unsupported, NoShape, and RegionInactive are determination
// limits, not prepare rejections by themselves.
bool landing_validation_is_hard_failure(LandingValidationOutcome outcome);

struct LandingValidationConfig {
  // Support-normal quality: a support surface counts only when
  // its outward normal satisfies normal.y >= this value.
  // Default 0.8 matches the heightfield provider's slope limit
  // (max_ground_slope 0.75 rise/run -> up-dot 0.8).
  double min_support_up_dot = 0.8;
  // Maximum gap (m) between the shape bottom and the support
  // surface that still counts as resting (the solver settles
  // the remainder). Penetration tolerance itself comes from
  // NarrowphaseConfig::contact_threshold_m.
  double support_gap_tolerance_m = 0.05;
  // Footprint coverage allowance: ground under a footprint
  // sample may be lower than the center ground by up to
  // distance * this tangent (slope) plus the gap tolerance.
  double max_support_slope_tan = 0.75;
  // Exact-check candidate cap. Exceeding it is a named
  // CapacityExceeded, never a silently truncated check.
  std::size_t max_candidates = 256;
  // FindSafeLanding search (provider level): deterministic ring
  // spacing and candidate cap, mirroring the heightfield
  // provider's search order (center, then rings of 8).
  double search_step_m = 2.5;
  std::size_t max_search_candidates = 256;
};

Status validate_landing_validation_config(const LandingValidationConfig& config);

// Test-only fault-injection seam (E4-G7). Disabled by default;
// production paths never arm it. When armed, the validation
// path's guarded allocations throw std::bad_alloc after
// `fail_allocation_after` successful guarded allocations,
// exercising the real AllocationFailed catch path end to end.
// The seam changes no verdict logic: it only makes an
// allocation fail at a named point, exactly like a real
// allocation failure would.
struct LandingFaultInjection {
  bool enabled = false;
  std::uint64_t fail_allocation_after = 0;
};

// One exactly-checked candidate body, recorded for freshness
// re-verification (pose + shape revision snapshot).
struct LandingCandidateRecord {
  BodyId body = kInvalidBodyId;
  ShapeHandle shape = kInvalidShapeHandle;  // invalid = no-shape body
  world::WorldPosition position;
  Quat orientation{};
  // Signed separation actor->body (m): <0 penetration depth
  // magnitude negated, 0 touching, >0 gap. +infinity for
  // no-shape candidates (no geometry to penetrate).
  double separation = 0.0;
  bool penetrating = false;
  bool support_contact = false;   // touching with support-quality normal
  std::uint32_t sub_shape = 0;    // deepest compound child (0 = none)
};

struct LandingValidationResult {
  LandingValidationOutcome outcome = LandingValidationOutcome::QueryFailed;
  ErrorCode error_code = ErrorCode::Ok;  // originating code for hard failures
  BodyId body = kInvalidBodyId;
  ShapeHandle shape = kInvalidShapeHandle;  // actor shape revision validated
  world::WorldPosition landing;
  Quat orientation{};
  // Freshness snapshot: published generation + step the verdict
  // binds to, and the destination region coverage at that time.
  std::uint64_t generation = 0;
  std::uint64_t step_index = 0;
  bool destination_region_active = false;
  // Exact-check summary (valid when geometry was judged).
  double min_separation = 0.0;  // deepest signed separation over candidates
  BodyId deepest_body = kInvalidBodyId;
  std::uint32_t deepest_sub_shape = 0;
  std::size_t candidate_count = 0;
  std::vector<LandingCandidateRecord> candidates;  // sorted by BodyId
  // Support proof summary.
  bool physics_support_contact = false;  // touching a support-quality surface
  bool support_proven = false;           // contact/gap + footprint coverage
  double support_gap_m = 0.0;            // shape-bottom to support surface gap
  double support_up_dot = 0.0;           // best support normal quality
  bool footprint_covered = false;
  std::size_t support_samples_hit = 0;
  std::size_t support_samples_total = 0;
  double footprint_radius_m = 0.0;  // shape-true footprint used
  // Support-normal quality threshold actually applied (from the
  // effective config; character actors derive it from their
  // max slope, E-006). Recorded so the granting strategy is
  // auditable per verdict.
  double support_threshold_up_dot = 0.8;
  std::string detail;
};

// Exact landing validation for `body` placed at `landing` with
// `orientation`. Read-only. Screening reuses the Phase D
// generation-bound queries; verdicts come from WF-M5-004 exact
// geometry. Never throws: allocation failures surface as the
// AllocationFailed outcome.
LandingValidationResult validate_landing(
    PhysicsWorld& world, BodyId body, const world::WorldPosition& landing,
    const Quat& orientation, const LandingValidationConfig& config = {},
    const LandingFaultInjection& fault = {});

// True when `result` may still be trusted at commit time: the
// actor body is still registered with the same shape revision,
// the world still publishes the same generation at the same
// step, the destination region coverage is unchanged, the
// broadphase build is healthy, and every recorded candidate
// body still exists with the identical pose and shape revision.
// Any drift makes the result stale; stale results must be
// re-validated, never reused.
bool landing_validation_current(PhysicsWorld& world,
                                const LandingValidationResult& result);

// Physics resting height for a shape dropped vertically at
// (x, z): casts the actor's real shape down from `probe_y` and
// returns the body-origin Y at first exact contact. Used by
// the provider's FindSafeLanding search to place candidates on
// physics geometry. nullopt when nothing is hit below, the
// shape is missing/unready, or the probe starts overlapping
// (detail via `why` when non-null).
std::optional<double> physics_resting_y(PhysicsWorld& world, BodyId body,
                                        double x, double probe_y, double z,
                                        const Quat& orientation,
                                        std::string* why = nullptr);

}  // namespace wf::physics
