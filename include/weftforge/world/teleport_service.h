#pragma once

// WEFTFORGE world: World Teleport Service runtime (WF-WORLD-001
// Phase B; design docs/design/WORLD_001_TELEPORT_DESIGN.md,
// binding rulings docs/reviews/WORLD_001_DESIGN_REVIEW.md).
//
// Host contract:
// - The service holds non-owning references to a WorldInstance and
//   a WorldPartition; both must outlive the service (or call
//   shutdown() before destroying them). All service APIs are
//   host-main-thread only, matching WorldInstance.
// - Each frame the host calls, in order: partition.update() (and
//   poll_completions()), then TeleportService::update(), then the
//   physics sync/step. update() is the world safe boundary: queued
//   commits execute there, after streaming state for the frame has
//   settled and before any physics step observes the world.
// - Timeout accounting reads the instance Simulation clock
//   (TimeSystem), so paused simulation never consumes the wait
//   budget. Anchor TTL uses a separate monotonic clock (injectable
//   for tests) so pause never freezes anchor cleanup.
//
// Transaction guarantees (design §5/§6 + review locked details):
// - prepare performs every fallible check and produces a commit
//   credential; commit performs only operations prepare proved
//   infallible. A commit-time failure is a fatal
//   CommitConsistencyError: migration stops, centers are not
//   migrated, and the error is surfaced by name.
// - Any failure before commit has zero world-state side effects
//   (Actor position, dirty flags, load centers, chunk index all
//   untouched; only the request's own protection center is
//   released).
// - Commit order: physics prepare -> world position commit ->
//   source/destination dirty -> physics commit -> Actor-owned
//   center migration -> protection release / anchor conversion ->
//   completion events. Events are queued and drained by the host
//   after update(), so consumers never observe a half-committed
//   state.
// - Same-boundary commits run in TeleportHandle order (map order,
//   never hash order); event sequence numbers are globally
//   monotonic.

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "weftforge/core/math.h"
#include "weftforge/core/result.h"
#include "weftforge/world/partition.h"
#include "weftforge/world/teleport.h"
#include "weftforge/world/world_instance.h"

namespace wf::world {

// --- Landing safety provider (Phase C+ implementations) -----------

struct LandingAssessment {
  LandingGrade grade = LandingGrade::Unknown;
  WorldPosition landing;  // actual landing (after any adjustment)
  bool adjusted = false;
  std::string detail;  // determination basis (events/logs)
  // E-006: the grade is Unknown only because determination is
  // transiently impossible (e.g. the destination chunk is
  // resident but the physics broadphase generation covering it
  // has not published yet). The service re-waits and retries
  // instead of rejecting; the request timeout still bounds the
  // wait. Determined-unsafe and permanently-undeterminable
  // outcomes keep this false.
  bool determination_pending = false;
};

// Determines landing safety for a destination. Implementations:
// Phase C HeightfieldLandingProvider (GroundOnly), WF-M5-004+
// physics overlap provider (PhysicsValidated). The service treats
// a missing provider as grade Unknown.
class ILandingSafetyProvider {
 public:
  virtual ~ILandingSafetyProvider() = default;
  virtual LandingAssessment assess(const TeleportRequest& request,
                                   const WorldPosition& destination) = 0;
};

// --- Physics adapter (Phase D+ implementations) -------------------

// Adapter-private prepared state = the commit credential's physics
// half. `current_velocity` lets the service resolve velocity
// policies against the body's real velocity when the adapter knows
// it; nullopt means unknown to the world layer.
struct PreparedTeleport {
  virtual ~PreparedTeleport() = default;
  std::optional<Vec3> current_velocity;
  // E-005: angular velocity and current orientation let the
  // service resolve the angular half of the policy and the
  // Transform rotation against the body's real state.
  std::optional<Vec3> current_angular_velocity;
  std::optional<Quat> current_orientation;
};

class ITeleportPhysicsAdapter {
 public:
  virtual ~ITeleportPhysicsAdapter() = default;
  // Validates and prepares. Must not modify physics state. Failure
  // aborts the transaction with zero side effects.
  virtual Result<std::unique_ptr<PreparedTeleport>> prepare(
      const TeleportRequest& request, const WorldPosition& landing) = 0;
  // Applies the prepared teleport after the world position commit.
  // Contract: must not fail (design review locked detail 1).
  virtual void commit(PreparedTeleport& prepared,
                      const std::optional<Vec3>& applied_velocity,
                      const std::optional<Vec3>& applied_angular_velocity,
                      const Quat& orientation) = 0;
  virtual void abort(PreparedTeleport& prepared) = 0;
  // Honest capability reporting for event records: true only when
  // commit actually applies the value to a body.
  virtual bool applies_velocity() const { return false; }
  virtual bool applies_orientation() const { return false; }
  // Phase D+ deterministic default footprint (shape-true); nullopt
  // before physics integration exists.
  virtual std::optional<double> default_footprint_m(WorldObjectId /*actor*/) const {
    return std::nullopt;
  }
};

// Phase B adapter: no physics body exists to move yet. prepare
// always succeeds; commit records the transported velocity /
// orientation without claiming application (applies_* = false).
// Records are exposed for tests and diagnostics.
class NullTeleportPhysicsAdapter final : public ITeleportPhysicsAdapter {
 public:
  Result<std::unique_ptr<PreparedTeleport>> prepare(
      const TeleportRequest& request, const WorldPosition& landing) override;
  void commit(PreparedTeleport& prepared,
              const std::optional<Vec3>& applied_velocity,
              const std::optional<Vec3>& applied_angular_velocity,
              const Quat& orientation) override;
  void abort(PreparedTeleport& prepared) override;

  std::uint64_t prepare_count() const { return prepare_count_; }
  std::uint64_t commit_count() const { return commit_count_; }
  std::uint64_t abort_count() const { return abort_count_; }
  const std::optional<Vec3>& last_velocity() const { return last_velocity_; }
  const std::optional<Vec3>& last_angular_velocity() const {
    return last_angular_velocity_;
  }
  const Quat& last_orientation() const { return last_orientation_; }
  const WorldPosition& last_landing() const { return last_landing_; }

 private:
  std::uint64_t prepare_count_ = 0;
  std::uint64_t commit_count_ = 0;
  std::uint64_t abort_count_ = 0;
  std::optional<Vec3> last_velocity_;
  std::optional<Vec3> last_angular_velocity_;
  Quat last_orientation_{};
  WorldPosition last_landing_{};
};

// --- Service configuration -----------------------------------------

struct TeleportServiceConfig {
  // Protection-center admission caps (design review ruling 2).
  // Defaults derive from the streaming capacity test in
  // tests/test_teleport_service.cpp (evidence
  // docs/evidence/world001b_capacity.txt; batch19 re-measure
  // docs/evidence/m7_batch19/capacity_repeat.txt): with
  // large-footprint teleports (25 required chunks each) under
  // the default 256-chunk budget and two-level kind-fair
  // admission, an ordinary center's worst latency stays at
  // baseline (3 rounds) through 24 concurrent protection
  // centers; teleports stop completing at 12 (anchors saturate
  // the budget), so the measured chosen cap is 8. The shipped
  // default remains 4: inside the measured bound with headroom
  // (cap unchanged per WF-M7-BATCH18-REVIEW-001). Hosts with
  // different streaming budgets should retune from the same test.
  std::size_t max_protection_centers_global = 4;
  std::size_t max_protection_centers_per_instance = 4;
  // Service-level retries of Failed destination chunks (each calls
  // WorldPartition::retry_failed once per observed failure round).
  int max_service_retries = 2;
  // Anchor TTL fallback in monotonic seconds. <= 0 disables TTL
  // (explicit release only). Explicit release is always primary.
  double anchor_ttl_seconds = 300.0;
  // Protection centers live in a reserved load-center ID segment
  // starting at this base; the service skips IDs already in use.
  std::uint64_t protection_center_id_base = 0x7E1E000000000000ull;
  // Scheduling priority of protection centers (0..100). High, but
  // admission still obeys the partition's global budgets and
  // round-robin fairness; it never bypasses them.
  int protection_priority = 90;
  // Extra radius (meters) added to the effective footprint when
  // sizing a protection center, so the destination chunk stays
  // demanded even at chunk borders.
  double protection_radius_margin_m = 1.0;
};

// --- Status / stats -------------------------------------------------

struct TeleportStatus {
  TeleportHandle handle;
  TeleportState state = TeleportState::Requested;
  TeleportFailReason reason = TeleportFailReason::None;
  WorldObjectId actor;
  WorldPosition from;
  WorldPosition destination;
  WorldPosition landing;  // actual landing once assessed/committed
  std::size_t pending_chunks = 0;
  double waited_sim_seconds = 0.0;   // Simulation-clock wait (timeout basis)
  double waited_real_seconds = 0.0;  // monotonic wait (editor watchdog basis)
  LandingGrade landing_grade = LandingGrade::Unknown;
  VelocityPolicyKind velocity_policy = VelocityPolicyKind::ClearVelocity;
  std::optional<Vec3> applied_velocity;
  std::optional<Vec3> applied_angular_velocity;
  bool velocity_applied = false;
  Quat applied_orientation{};
  bool orientation_applied = false;
  FootprintSource footprint_source = FootprintSource::PhaseBCDefault;
  double footprint_radius_m = 0.0;
  TeleportAnchorHandle anchor;  // valid after commit when an anchor was created
  std::string detail;
};

struct TeleportAnchorInfo {
  TeleportAnchorHandle handle;
  WorldObjectId actor;
  std::uint64_t center_id = 0;
  WorldPosition destination;
  double created_monotonic = 0.0;
  double expires_monotonic = 0.0;  // 0 when TTL disabled
  bool released = false;
  // TTL observability (stage verdict constraint): how often expiry
  // was deferred, why, and the last evaluated dependency state
  // ("relying", "covered_by_own_center", "actor_gone",
  // "actor_moved_away", "center_missing", "not_checked").
  std::uint64_t ttl_deferrals = 0;
  std::string last_ttl_deferral_reason;
  std::string dependency_state = "not_checked";
};

struct TeleportStats {
  std::size_t active_requests = 0;
  std::size_t protection_centers_active = 0;
  std::size_t anchors_active = 0;
  std::uint64_t requests_total = 0;
  std::uint64_t completed_total = 0;
  std::uint64_t failed_total = 0;
  std::uint64_t cancelled_total = 0;
  std::uint64_t protection_rejections = 0;
  std::uint64_t anchor_ttl_deferrals = 0;
  std::uint64_t anchor_ttl_releases = 0;
  std::uint64_t timeouts = 0;
  std::uint64_t destination_load_failures = 0;
  std::uint64_t consistency_errors = 0;
  double protection_wait_max_sim_seconds = 0.0;
  double protection_wait_total_sim_seconds = 0.0;
  // Fairness observation (ruling 2): partition queue depth and
  // budget deferrals observed while protection centers were active.
  std::size_t ordinary_queue_depth_max = 0;
  std::uint64_t ordinary_deferred_observed = 0;
};

// --- Service ---------------------------------------------------------

class TeleportService {
 public:
  static Result<std::unique_ptr<TeleportService>> create(
      WorldInstance& instance, WorldPartition& partition,
      TeleportServiceConfig config = {});

  ~TeleportService();
  TeleportService(const TeleportService&) = delete;
  TeleportService& operator=(const TeleportService&) = delete;

  // Validates and registers a request. Rejections are named:
  // validation errors from validate_teleport_request; AlreadyExists
  // (with the active handle/state/destination in the message, the
  // active request unmodified) when the Actor already has a
  // non-terminal request.
  Result<TeleportHandle> request(const TeleportRequest& request);

  // Cancels a non-terminal request synchronously: protection center
  // released and the Actor slot freed before returning, so a new
  // request issued after cancel() returns is accepted. Cancelling
  // a terminal request returns InvalidArgument; an unknown handle
  // returns NotFound. Cancel-before-update wins over a queued
  // commit (ruling 1).
  Status cancel(TeleportHandle handle);

  Result<TeleportStatus> poll(TeleportHandle handle) const;

  // Drops a terminal request record. Non-terminal -> InvalidArgument.
  Status forget(TeleportHandle handle);

  // Safe-boundary driver (see header contract). Advances waiting
  // requests, executes queued commits in handle order, expires
  // anchors. Returns the number of commits executed.
  std::size_t update();

  std::vector<TeleportEvent> drain_events();

  // Fast path for Actor destruction: immediately terminates the
  // Actor's active request (Cancelled/ActorDestroyed), releases
  // its protection center, and force-cleans its anchors. Safe to
  // call for Actors with no teleport state.
  void notify_actor_destroyed(WorldObjectId actor);

  // Actor-owned load-center binding: at commit the bound center is
  // migrated to the landing (all other fields preserved). Without
  // a binding (or when the bound center's radius does not cover
  // the effective footprint), the protection center converts to an
  // anchor instead of being released.
  Status bind_actor_center(WorldObjectId actor, std::uint64_t center_id);
  void unbind_actor_center(WorldObjectId actor);

  // Idempotent anchor release: releasing an already-released
  // anchor succeeds; an unknown handle returns NotFound. Release
  // removes only the anchor's own center, never an Actor-owned
  // center.
  Status release_anchor(TeleportAnchorHandle handle);
  std::vector<TeleportAnchorInfo> anchors() const;

  void set_landing_provider(ILandingSafetyProvider* provider) {
    landing_provider_ = provider;
  }
  void set_physics_adapter(ITeleportPhysicsAdapter* adapter) {
    physics_adapter_ = adapter;
  }
  // Injectable monotonic clock (seconds) for anchor TTL; default
  // is std::chrono::steady_clock.
  void set_monotonic_clock(std::function<double()> clock) {
    monotonic_clock_ = std::move(clock);
  }

  TeleportStats stats() const;

  // Cancels every active request (WorldShutDown), releases all
  // protection centers and anchors. Idempotent; the service must
  // not be used for new requests afterwards (ShutDown).
  void shutdown();
  bool shut_down() const { return shut_down_; }

 private:
  struct ActiveRequest;
  struct AnchorRecord;

  TeleportService(WorldInstance& instance, WorldPartition& partition,
                  TeleportServiceConfig config);

  double monotonic_now() const;
  void emit(TeleportEvent event);
  void transition(ActiveRequest& req, TeleportState next);
  void fail(ActiveRequest& req, TeleportFailReason reason, std::string detail);
  void cancel_internal(ActiveRequest& req, TeleportFailReason reason,
                       std::string detail);
  void release_protection(ActiveRequest& req);
  void finish_terminal(ActiveRequest& req);
  std::uint64_t allocate_center_id();
  bool protection_capacity_available(std::string& rejection) const;
  void advance_request(ActiveRequest& req);
  bool try_commit(ActiveRequest& req);  // true when committed
  void expire_anchors();
  void release_anchor_record(AnchorRecord& anchor, const char* why);
  bool actor_covered_by_own_center(WorldObjectId actor,
                                   const WorldPosition& pos) const;

  WorldInstance& instance_;
  WorldPartition& partition_;
  TeleportServiceConfig config_;
  bool shut_down_ = false;

  std::uint64_t next_handle_id_ = 1;
  std::uint64_t next_anchor_id_ = 1;
  std::uint64_t next_sequence_ = 1;
  std::uint64_t center_id_cursor_ = 0;

  // Handle-ordered storage: iteration order is the commit order.
  std::map<TeleportHandle, std::unique_ptr<ActiveRequest>> requests_;
  std::map<WorldObjectId, TeleportHandle> active_by_actor_;
  std::map<TeleportAnchorHandle, AnchorRecord> anchors_;
  std::map<WorldObjectId, std::uint64_t> actor_centers_;

  std::vector<TeleportEvent> events_;
  ILandingSafetyProvider* landing_provider_ = nullptr;
  ITeleportPhysicsAdapter* physics_adapter_ = nullptr;
  NullTeleportPhysicsAdapter null_adapter_;
  std::function<double()> monotonic_clock_;

  double last_sim_seconds_ = 0.0;
  bool sim_primed_ = false;
  std::uint64_t last_deferred_by_budget_ = 0;

  TeleportStats counters_;
};

}  // namespace wf::world
