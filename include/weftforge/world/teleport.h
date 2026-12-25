#pragma once

// WEFTFORGE world: World Teleport Service interface (WF-WORLD-001;
// see docs/design/WORLD_001_TELEPORT_DESIGN.md,
// docs/reviews/TELEPORT_MINIMAP_VERDICT.md and the binding design
// review docs/reviews/WORLD_001_DESIGN_REVIEW.md).
//
// Teleport is a transaction, not a position write: the destination
// region must finish streaming before an atomic commit at a world
// safe boundary moves the Actor; failure or cancellation leaves the
// Actor untouched; load centers migrate only after a successful
// commit. This header holds the public types, the request state
// machine, request validation, velocity-policy resolution, and
// destination chunk-set computation as pure functions. The runtime
// (streaming wait, commit transaction, events, anchors) is
// TeleportService in teleport_service.h.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "weftforge/core/math.h"
#include "weftforge/core/result.h"
#include "weftforge/world/world_coord.h"
#include "weftforge/world/world_instance.h"

namespace wf::world {

// Request lifecycle. Completed/Failed/Cancelled are terminal.
enum class TeleportState {
  Requested,
  PreparingDestination,
  WaitingForStreaming,
  QueuedForCommit,
  Completed,
  Failed,
  Cancelled,
};

enum class TeleportFailReason {
  None,
  InvalidRequest,
  ActorNotFound,
  ActorDestroyed,
  DestinationLoadFailed,
  Timeout,
  LandingRejected,
  AdapterRejected,
  WorldShutDown,
  // Protection-center capacity (global or per-instance) exhausted;
  // the request never entered the streaming wait and the source
  // region's demand was untouched (design review ruling 2).
  ProtectionCapacityExceeded,
  // The two-phase commit contract was violated at commit time (a
  // step that prepare proved infallible failed). Fatal consistency
  // error: migration stops, centers are not migrated (design
  // review locked detail 1).
  CommitConsistencyError,
};

// Landing-safety determination grade (design review ruling 4).
// GroundOnly means ground height was determined but object overlap
// was NOT checked; it must never be presented as "Safe" in UI,
// logs, or events. Unknown means no determination capability.
enum class LandingGrade {
  Unknown,
  GroundOnly,
  PhysicsValidated,
  CallerAcceptedRisk,
};

// Stable machine-readable grade name ("unknown", "ground_only",
// "physics_validated", "caller_accepted_risk"). Never "safe".
const char* to_string(LandingGrade grade);

// Where the effective destination footprint came from (ruling 6).
enum class FootprintSource {
  Explicit,        // caller supplied a value (0.0 = point footprint)
  AdapterDefault,  // Phase D+: physics adapter default (shape-true)
  PhaseBCDefault,  // Phase B/C rule before adapters exist: 0.0
};

const char* to_string(FootprintSource source);

// Destination readiness footprint. An explicit value (including
// 0.0, a point footprint) always wins. When absent, the effective
// radius is resolved by resolve_footprint: Phase D+ adapters supply
// a deterministic shape-true default; before that the Phase B/C
// rule is 0.0 (destination chunk only), recorded as such in status
// and events instead of pretending a full physics check happened.
struct TeleportFootprint {
  std::optional<double> radius_m;
};

// Explicit post-teleport velocity semantics (never implicit).
// One policy governs linear and angular velocity together (the
// WF-M5-005 step-boundary commit contract); SetVelocity carries
// both vectors in the request. TransformVelocity rotates the
// preserved world-frame velocity by the orientation change
// (target * inverse(current)), so the velocity follows the
// Actor's facing change instead of staying world-fixed.
enum class VelocityPolicyKind {
  PreserveWorldVelocity,
  ClearVelocity,
  SetVelocity,
  TransformVelocity,
};

// Stable machine-readable policy name ("preserve_world_velocity",
// "clear_velocity", "set_velocity", "transform_velocity").
const char* to_string(VelocityPolicyKind policy);

// Landing safety semantics. RejectIfUnsafe also rejects when safety
// cannot be determined (no silent penetration, ever).
enum class LandingPolicyKind {
  RejectIfUnsafe,
  FindSafeLanding,
  CallerAcceptsRisk,
};

struct TeleportRequest {
  WorldObjectId actor;
  WorldPosition destination;
  // Orientation after commit (authority lives in physics/scene; the
  // world layer transports it to adapters at commit time).
  Quat target_orientation{};
  VelocityPolicyKind velocity_policy = VelocityPolicyKind::ClearVelocity;
  Vec3 set_velocity{};          // used only by SetVelocity (linear)
  Vec3 set_angular_velocity{};  // used only by SetVelocity (angular)
  // Destination readiness footprint (Optional semantics, ruling 6):
  // chunks whose rectangle is within the effective radius of the
  // destination must be Loaded before commit.
  TeleportFootprint footprint;
  // Streaming-wait budget in Simulation seconds (paused time does not
  // consume it). Must be finite and > 0.
  double timeout_seconds = 30.0;
  LandingPolicyKind landing_policy = LandingPolicyKind::RejectIfUnsafe;
  // Explicit ground-only limitation for RejectIfUnsafe (stage
  // verdict): a GroundOnly determination satisfies the reject
  // policy only when the caller explicitly limits the policy to
  // ground support. Default false: GroundOnly rejects, because
  // object overlap was not checked.
  bool ground_only_satisfies_reject_if_unsafe = false;
  double landing_search_radius_m = 2.0;  // FindSafeLanding only
  // Caller tag for events/diagnostics ("minimap", "gameplay", ...).
  std::string source;
};

struct TeleportHandle {
  std::uint64_t id = 0;  // 0 = invalid; service-issued, never reused
  bool valid() const { return id != 0; }
  bool operator==(const TeleportHandle& other) const { return id == other.id; }
  bool operator!=(const TeleportHandle& other) const { return !(*this == other); }
  bool operator<(const TeleportHandle& other) const { return id < other.id; }
};

// Independent identity of a teleport anchor: a protection center
// converted at commit for an Actor without covering load-center
// protection of its own (design review ruling 3). Released
// explicitly (idempotent) with a monotonic-clock TTL fallback.
struct TeleportAnchorHandle {
  std::uint64_t id = 0;  // 0 = invalid; service-issued, never reused
  bool valid() const { return id != 0; }
  bool operator==(const TeleportAnchorHandle& other) const { return id == other.id; }
  bool operator!=(const TeleportAnchorHandle& other) const { return !(*this == other); }
  bool operator<(const TeleportAnchorHandle& other) const { return id < other.id; }
};

enum class TeleportEventKind {
  Requested,
  PreparingDestination,
  WaitingForStreaming,
  DestinationReady,
  LandingAdjusted,
  Committed,
  Completed,
  Failed,
  Cancelled,
  AnchorCreated,
  AnchorReleased,
  // TTL expired but a legitimate holder still relies on the anchor;
  // expiry is deferred by one TTL period (observable, never a
  // silent protection drop under a live Actor).
  AnchorTtlDeferred,
};

struct TeleportEvent {
  TeleportEventKind kind = TeleportEventKind::Requested;
  TeleportHandle handle;
  TeleportAnchorHandle anchor;  // Anchor* events, and Completed when created
  WorldObjectId actor;
  WorldPosition from;
  WorldPosition to;  // actual landing (after any adjustment)
  TeleportFailReason reason = TeleportFailReason::None;
  std::uint64_t sequence = 0;      // global monotonic event order
  std::size_t pending_chunks = 0;  // WaitingForStreaming only
  // Landing determination at commit (ruling 4); Unknown before the
  // commit-time assessment.
  LandingGrade landing_grade = LandingGrade::Unknown;
  // Velocity/orientation transport record. velocity_applied /
  // orientation_applied are true only when a physics adapter
  // actually applied the values to a body; the NullAdapter (Phase
  // B) transports and records them without claiming application.
  // velocity_policy is the request's explicit policy (audit:
  // every Committed/Completed event names the policy that ran).
  VelocityPolicyKind velocity_policy = VelocityPolicyKind::ClearVelocity;
  std::optional<Vec3> applied_velocity;
  std::optional<Vec3> applied_angular_velocity;
  bool velocity_applied = false;
  Quat applied_orientation{};
  bool orientation_applied = false;
  FootprintSource footprint_source = FootprintSource::PhaseBCDefault;
  double footprint_radius_m = 0.0;  // effective radius used
  std::string detail;               // human-readable basis (logs/UI)
};

// --- Pure logic (design-phase skeleton) ---------------------------------

// True for Completed/Failed/Cancelled.
bool is_terminal(TeleportState state);

// Legal-transition table of the request state machine (design §4).
bool is_valid_transition(TeleportState from, TeleportState to);

// Applies a transition: on success `state` becomes `next`; on an
// illegal transition returns InvalidArgument and leaves `state`
// unchanged.
Status apply_transition(TeleportState& state, TeleportState next);

// World facts validation needs but the pure layer must not fetch.
struct TeleportValidationContext {
  bool actor_exists = false;
};

// Named rejection of malformed requests. Checks: actor exists
// (NotFound); destination finite; explicit footprint (when given)
// finite and >= 0; timeout finite and > 0; SetVelocity value
// finite; target orientation finite and unit-length (within 1e-3);
// landing search radius finite and >= 0. All other failures are
// InvalidArgument naming the field.
Status validate_teleport_request(const TeleportRequest& request,
                                 const TeleportValidationContext& context);

// Effective footprint resolution (ruling 6). An explicit caller
// value wins (including 0.0). Otherwise `adapter_default` (Phase
// D+, when provided) wins; before adapters exist the Phase B/C
// rule applies: 0.0, destination chunk only. `source_out` records
// which rule produced the value so status/events never overclaim.
double resolve_footprint(const TeleportFootprint& footprint,
                         std::optional<double> adapter_default,
                         FootprintSource& source_out);

// Velocity applied at commit for each policy. Preserve returns
// `current` unchanged (world-frame velocity, translation-invariant
// across the jump); Clear returns zero; Set returns `set_value`;
// Transform rotates `current` by (to * inverse(from)) so the
// velocity follows the orientation change. The three-argument
// overload has no orientation context and treats Transform as
// Preserve (documented; the service uses the full overload).
Vec3 resolve_velocity(VelocityPolicyKind policy, const Vec3& current,
                      const Vec3& set_value, const Quat& from_orientation,
                      const Quat& to_orientation);
Vec3 resolve_velocity(VelocityPolicyKind policy, const Vec3& current,
                      const Vec3& set_value);

// Chunks that must be Loaded before commit: the destination chunk
// plus every chunk whose rectangle is within `footprint_radius_m`
// (ground plane) of the destination. Sorted by ChunkCoord order.
// A negative or non-finite radius yields just the destination chunk
// (validation rejects such requests before this is consulted).
std::vector<ChunkCoord> required_chunks(const WorldPosition& destination,
                                        double footprint_radius_m);

}  // namespace wf::world
