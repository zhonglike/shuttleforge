#pragma once

// WEFTFORGE physics: PhysicsWorld (WF-M5-001 seams + WF-M5-002
// collision resources + WF-M5-003 broadphase/spatial queries,
// ADR-0012).
//
// SCOPE — read before use: body/shape registries with named-error
// lifecycle, real collision-shape cooking through the
// ShapeRegistry (content addressing, async cook, bounds and
// mass-property cross-checks at body registration), region
// activation with step-boundary reconciliation against M4
// partition residency, fixed-step advance (step index, migration,
// deferred frees, snapshot publication), immutable transform
// snapshots, the deterministic event queue, and in-memory chunk
// state capture/restore. WF-M5-003 adds the production broadphase:
// each step builds and publishes one immutable broadphase
// generation (candidate pairs + spatial query index) from the
// step-boundary body state; queries read the published generation.
// WF-M5-004 adds narrowphase contact generation. WF-M5-005 adds
// rigid-body dynamics: step_once() runs force integration,
// sequential-impulse velocity solving over the published contacts,
// position integration, split-impulse position correction, then
// broadphase+narrowphase publication at the new poses (design:
// docs/design/M5_005_SOLVER_DESIGN.md). Teleport commits queue to
// step boundaries; surface material/state providers feed the
// solver through the generic surface interface.

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/physics/collision_shape.h"
#include "weftforge/physics/narrowphase.h"
#include "weftforge/physics/physics_debug.h"
#include "weftforge/physics/physics_observatory.h"
#include "weftforge/physics/physics_region.h"
#include "weftforge/physics/physics_save_format.h"
#include "weftforge/physics/physics_types.h"
#include "weftforge/physics/production_broadphase.h"
#include "weftforge/physics/rigid_solver.h"
#include "weftforge/physics/shape_registry.h"
#include "weftforge/physics/solver_settings.h"
#include "weftforge/physics/surface_material.h"
#include "weftforge/physics/weft_body.h"

namespace wf::world {
class WorldPartition;
struct ChunkContent;
}  // namespace wf::world

namespace wf::physics {

struct PhysicsWorldConfig {
  // Fixed step in seconds; validated to [1/240, 1/30] (ADR-0012 s.3).
  double step_seconds = 1.0 / 60.0;
  double gravity_y = -9.81;  // m/s^2; consumed by WF-M5-005 dynamics
  double border_margin_m = kDefaultBorderMarginMeters;
  SolverSettings solver;  // validated at creation (ADR-0012 s.10)
  // Default character<->dynamic interaction policy; per-body
  // overrides live on BodyDesc (ADR-0012 s.9).
  CharacterInteractionPolicy character_interaction_default;
  // Shape cook pipeline (WF-M5-002). Non-owning JobSystem; null =
  // synchronous cooking on the requesting thread.
  JobSystem* job_system = nullptr;
  std::size_t shape_cache_capacity = 256;
  // Cooked-shape cache byte budget (TD-M5-002-01 policy,
  // WF-M5-009 P3). 0 = entry bound only.
  std::size_t shape_cache_byte_budget = 256ull * 1024ull * 1024ull;
  // Broadphase (WF-M5-003). broadphase_workers 0 = use the
  // configured JobSystem's worker count (or 1 without one).
  BroadphaseConfig broadphase;
  BroadphaseFilterContext broadphase_filter;
  std::uint32_t broadphase_workers = 0;
  // (Shape, orientation) extents cache capacity (TD-M5-002-02).
  // 0 disables caching; the cache is bounded LRU either way.
  std::size_t heightfield_extents_cache_capacity = 256;
  // Narrowphase (WF-M5-004). narrowphase_workers 0 = use the
  // configured JobSystem's worker count (or 1 without one).
  NarrowphaseConfig narrowphase;
  std::uint32_t narrowphase_workers = 0;
  // Reserved namespace salt for derived terrain BodyIds
  // (WF-M5-007 P1; see terrain_body_id in physics_region.h).
  // Must be nonzero and distinct from the salt of ordinary body
  // IDs in this world; hosts with a WorldInstance use
  // terrain_body_id_salt_for_world(instance.salt()).
  std::uint64_t terrain_body_id_salt = kDefaultTerrainBodyIdSalt;
  // Physics Observatory level (WF-M5-009), fixed at creation.
  // Shipping defaults to Off; diagnostic builds may select
  // Counters/Full explicitly.
  ObservatoryLevel observatory_level = kDefaultObservatoryLevel;
};

// --- Region sync report (WF-M5-007 P1) -----------------------------------
// sync_regions returns a full per-region audit record: every
// processed region names its phase outcome, failure (if any),
// whether its transition committed, and whether captured state is
// retained. Partial success is therefore explicit — there is no
// bare success=false and no swallowed status anywhere in the
// region lifecycle.

enum class RegionSyncPhase {
  ActivationPrepare,   // residency snapshot / region creation
  StaticDerivation,    // height-grid -> shape cook -> terrain body
  Restore,             // retained captured-state restore
  ActivationCommit,    // region became collidable (Active)
  UnloadPrepare,       // pending-commit / residency checks
  Capture,             // chunk physics-state capture
  UnloadCommit,        // disposition + unregister + destroy
};

struct RegionSyncFailure {
  world::ChunkCoord coord{};
  RegionSyncPhase phase = RegionSyncPhase::ActivationPrepare;
  Error error;                       // named failure (never Ok here)
  bool committed = false;            // did this region's transition commit?
  bool captured_state_retained = false;
};

struct RegionUnloadBlock {
  world::ChunkCoord coord{};
  RegionUnloadBlockReason reason = RegionUnloadBlockReason::CaptureFailed;
  Error error;
  bool captured_state_retained = false;
};

// One processed region's auditable outcome within a sync.
struct RegionSyncOutcome {
  world::ChunkCoord coord{};
  RegionSyncPhase phase = RegionSyncPhase::ActivationPrepare;  // last phase reached
  bool committed = false;            // transition committed (activated/deactivated)
  bool static_pending = false;       // region exists but not yet collidable
  bool restored = false;             // captured state restored this sync
  bool budget_deferred = false;      // budget refused admission/restore (P3)
  bool captured_state_retained = false;
  std::size_t bodies_captured = 0;
  std::size_t bodies_restored = 0;
  std::size_t bodies_destroyed_nonpersistent = 0;
  bool terrain_registered = false;   // derived terrain body live after sync
  Error error;                       // Ok when the region processed cleanly
};

// --- Region budget (WF-M5-007 P3) ----------------------------------------
// Physics-side capacity bounds, independent of and subordinate to
// partition residency budgets: the partition decides residency;
// physics decides how much residency it simulates. 0 = unbounded
// for every field. Budget gates admission and body registration;
// it never evicts an existing region and never silently drops a
// body: refusals are named CapacityExceeded outcomes with a full
// deferral record (limit / occupancy / demand).
struct RegionBudgetConfig {
  std::size_t max_active_regions = 0;     // region objects (any state)
  std::size_t max_bodies_total = 0;       // registered non-terrain bodies
  std::size_t max_bodies_per_region = 0;  // non-terrain bodies homed per region
};

// One budget refusal, fully auditable (WF-M5-007 P3).
struct RegionBudgetDeferral {
  world::ChunkCoord coord{};
  RegionBudgetCategory category = RegionBudgetCategory::ActiveRegions;
  std::size_t limit = 0;      // configured cap that bound
  std::size_t occupancy = 0;  // usage when refused
  std::size_t demand = 0;     // requested additional amount
  int center_priority = -1;   // highest demanding center priority (-1 = none)
  Error error;                // CapacityExceeded, named
};

struct RegionSyncReport {
  std::uint64_t step_index = 0;  // completed steps when the sync ran
  std::vector<world::ChunkCoord> activated;    // sorted (region created)
  std::vector<world::ChunkCoord> deactivated;  // sorted (region destroyed)
  std::vector<world::ChunkCoord> deferred_budget;  // sorted (budget-refused)
  std::vector<RegionBudgetDeferral> budget_deferrals;
  std::vector<world::ChunkCoord> rebased_y;  // regions Y-rebased this sync
  std::vector<RegionUnloadBlock> unload_blocked;
  std::vector<RegionSyncFailure> failures;
  std::vector<RegionSyncOutcome> outcomes;  // every processed region
  std::size_t regions_present = 0;          // post-sync region count
  std::size_t regions_active = 0;           // post-sync collidable count
  std::size_t regions_static_pending = 0;
  std::size_t regions_quiescent = 0;
  std::size_t bodies_captured = 0;
  std::size_t bodies_restored = 0;
  std::size_t bodies_destroyed_nonpersistent = 0;
  bool ok() const { return failures.empty() && unload_blocked.empty(); }
};

// Test-only fault-injection seam for the region lifecycle
// (WF-M5-007 P1, following the E-004 precedent): injected
// failures travel the same Status channels as real serializer /
// cook / allocation failures. `during_sync` runs once inside a
// sync after the reentrancy guard is set, so tests can prove a
// nested sync is rejected with Unavailable.
struct RegionFaultInjection {
  bool fail_next_capture = false;
  bool fail_next_restore = false;
  bool fail_static_derivation = false;
  std::function<void()> during_sync;
};

inline constexpr double kMinStepSeconds = 1.0 / 240.0;
inline constexpr double kMaxStepSeconds = 1.0 / 30.0;
// Step-size profiles (ADR review ruling 1): 1/60 is the universal
// default; 1/120 is the named high-precision profile for
// character-heavy scenes, not a new default.
inline constexpr double kStepSecondsDefault = 1.0 / 60.0;
inline constexpr double kStepSecondsHighPrecision = 1.0 / 120.0;

class FixedStepDriver;

class PhysicsWorld {
 public:
  static Result<std::unique_ptr<PhysicsWorld>> create(PhysicsWorldConfig config);
  ~PhysicsWorld();

  PhysicsWorld(const PhysicsWorld&) = delete;
  PhysicsWorld& operator=(const PhysicsWorld&) = delete;

  // Releases all registries. Later operations fail with ShutDown.
  void shutdown();
  bool is_shutdown() const { return shutdown_; }

  double step_seconds() const { return config_.step_seconds; }
  double gravity_y() const { return config_.gravity_y; }
  std::uint64_t step_index() const { return step_index_; }

  // --- Solver settings (ADR-0012 s.10) ----------------------------------
  // The active settings (what the next executed step will use).
  const SolverSettings& solver_settings() const { return solver_active_; }
  // Step index from which the active settings took effect (0 = from
  // creation). Recorded so benchmarks/replays state exact values.
  std::uint64_t solver_settings_applied_step() const { return solver_applied_step_; }
  std::optional<SolverSettings> pending_solver_settings() const { return solver_pending_; }
  // Validates and stages new settings; they take effect at the next
  // step boundary (start of step_once) and emit SolverSettingsChanged.
  Status set_solver_settings(const SolverSettings& settings);

  // --- Fixed-step ownership and safe switching (ADR-0012 s.3) ------------
  // Stages a step-size change. The change applies at the end of the
  // next step_once() (the completed step keeps the old dt; the new
  // dt governs from the following step), emits StepSizeChanged, and
  // never executes a step with mixed dt. The Simulation accumulator
  // is preserved in seconds; interpolation alpha recomputes against
  // the new step. While a FixedStepDriver coordinates this world,
  // direct requests are rejected (Unavailable): step changes go
  // through FixedStepDriver::request_step_change so every world on
  // the shared Simulation clock changes together or not at all.
  Status request_step_change(double new_step_seconds);
  std::optional<double> pending_step_seconds() const { return pending_step_; }
  std::uint64_t last_step_change_step() const { return last_step_change_step_; }
  bool step_coordinated() const { return step_coordinated_; }

  // --- Shape registry (WF-M5-002: content-addressed cook pipeline) ------
  // Requests a shape by source description: identical sources dedup
  // to one cooked resource. Returns a handle owning one reference.
  // Cooking is async when a JobSystem is configured, inline
  // otherwise. See ShapeRegistry for the full lifecycle contract.
  Result<ShapeHandle> request_shape(const ShapeDesc& desc);
  Status acquire_shape(ShapeHandle handle);
  // Decrements the refcount. At zero the entry is freed at the next
  // step boundary (never mid-step); acquiring before then cancels
  // the free.
  Status release_shape(ShapeHandle handle);
  bool shape_registered(ShapeHandle handle) const;
  Result<std::size_t> shape_refcount(ShapeHandle handle) const;
  Result<ShapeState> shape_state(ShapeHandle handle) const;
  Result<std::optional<Error>> shape_error(ShapeHandle handle) const;
  Result<std::shared_ptr<const CookedShape>> cooked_shape(ShapeHandle handle) const;
  Status cancel_shape_cook(ShapeHandle handle);
  Status retry_shape_cook(ShapeHandle handle);
  Result<ShapeState> wait_shape_ready(ShapeHandle handle, double timeout_seconds);
  // Cook-version management: bump invalidates the cooked cache and
  // makes old handles stale for acquire (ParseError); recook_shape
  // returns a current-version handle from the retained source.
  std::uint32_t shape_cook_version() const;
  Status set_shape_cook_version(std::uint32_t version);
  Result<ShapeHandle> recook_shape(ShapeHandle old_handle);
  ShapeRegistryStats shape_registry_stats() const;
  // Reclaims all evictable cooked-shape cache bytes (live
  // entries untouched); returns charged bytes reclaimed.
  std::size_t clear_shape_cache();
  // Half extents a body must declare to contain `handle`'s shape
  // under `orientation` (the WF-M5-002 bounds cross-check value).
  Result<Vec3> shape_required_half_extents(ShapeHandle handle, const Quat& orientation) const;

  // --- Body registry ---------------------------------------------------
  // Registers a body. Errors: ShutDown; InvalidArgument (invalid
  // BodyId, character not Kinematic, declared bounds smaller than
  // the shape requires, surface shape on a Dynamic body, plane on
  // a non-Static body); AlreadyExists (duplicate BodyId); NotFound
  // (shape handle not registered); ParseError (stale cook
  // version); Unavailable (shape not cooked yet). A body whose
  // home region is inactive is dormant (registered, absent from
  // snapshots) until the region activates.
  Status register_body(const BodyDesc& desc);
  Status unregister_body(BodyId id);
  // Teleports a body. Region migration is processed at the next step
  // boundary; snapshots reflect the new position from that step.
  Status set_body_position(BodyId id, const world::WorldPosition& position);
  Status set_body_orientation(BodyId id, const Quat& orientation);
  Result<BodyState> body_state(BodyId id) const;
  std::size_t body_count() const { return bodies_.size(); }
  // Home region by current position (chunk_of), whether or not that
  // region is active.
  Result<world::ChunkCoord> body_home_region(BodyId id) const;
  // All regions the body's declared AABB overlaps (sorted). The
  // body integrates only in its home region (unique identity).
  Result<std::vector<world::ChunkCoord>> body_registered_regions(BodyId id) const;

  // --- Character interaction policy (ADR-0012 s.9) -------------------------
  const CharacterInteractionPolicy& character_interaction_default() const {
    return config_.character_interaction_default;
  }
  Status set_character_interaction_default(const CharacterInteractionPolicy& policy);
  // Per-body override for a dynamic body; std::nullopt clears it.
  Status set_body_character_interaction(
      BodyId id, std::optional<CharacterInteractionPolicy> policy);
  // Effective policy for a body (override or world default).
  Result<CharacterInteractionPolicy> body_character_interaction(BodyId id) const;
  // Resolved interaction when a character meets body `other_id`.
  Result<ResolvedCharacterInteraction> resolve_character_interaction_for(BodyId other_id) const;

  // --- Regions ---------------------------------------------------------
  // Creates the region (StaticPending), wakes dormant-registered
  // homed dynamics, and restores retained captured state when one
  // exists (restored bodies keep their captured sleep state —
  // WF-M5-007 P1 sleep-origin rule). A restore failure leaves the
  // region StaticPending with the captured state retained and
  // returns the named restore Status; the next sync_regions
  // retries. Statics are host-assigned on this path (sync_regions
  // derives them from chunk content).
  Status activate_region(world::ChunkCoord coord, double y_anchor = 0.0);
  // Unload transaction: capture -> disposition -> unregister ->
  // destroy. Capture failure or a queued teleport commit for a
  // homed body aborts the unload with the region fully untouched
  // (RegionUnloadBlocked event + named error). On success the
  // captured state is returned and retained for
  // take_captured_state / restore-on-activation. Non-persistent
  // homed bodies are destroyed observably (BodyUnloadedDestroyed);
  // the derived terrain body is removed with the region and never
  // captured.
  Result<PhysicsChunkState> deactivate_region(world::ChunkCoord coord);
  bool region_active(world::ChunkCoord coord) const;
  Result<RegionState> region_state(world::ChunkCoord coord) const;
  // Assigns the region's static collision shapes (WF-M5-002). The
  // region stays StaticPending until every assigned shape is
  // Ready, then becomes collidable at a step boundary
  // (RegionStaticReady event); a failed/cancelled shape keeps it
  // pending and emits RegionStaticFailed once per assignment.
  // Assignment holds shape references; replacing or deactivating
  // the region releases them. Errors: NotFound (region inactive or
  // shape unregistered); ParseError (stale cook version).
  Status assign_region_static_shapes(world::ChunkCoord coord,
                                     std::vector<ShapeHandle> shapes);
  Result<std::vector<ShapeHandle>> region_static_shapes(world::ChunkCoord coord) const;
  // Manual static-ready mark for regions without assigned shapes
  // (e.g. heightfield statics wired in WF-M5-007). With shapes
  // assigned but not all Ready this returns Unavailable — readiness
  // must come from cooking, not assertion.
  Status mark_region_static_ready(world::ChunkCoord coord);
  std::vector<world::ChunkCoord> active_regions() const;  // sorted
  // True when the published broadphase generation was built
  // while `coord` was an active region, i.e. its spatial
  // index covers the region's bodies. A region activated
  // after the last publish is NOT covered until the next
  // step publishes a generation including it; exact queries
  // against such a region would miss restored bodies.
  bool generation_covers_region(world::ChunkCoord coord) const;
  // Step-boundary reconciliation against partition residency
  // (ADR-0012 section 5; WF-M5-007 P1): activates regions for
  // resident chunks (deriving heightfield statics from chunk
  // content and restoring retained captured state), retries
  // pending static/restore work for StaticPending regions, and
  // deactivates departed regions through the unload transaction.
  // Activations process in ChunkCoord order before deactivations
  // (also ChunkCoord order). Returns the per-region audit report;
  // per-region failures are report entries, not a bare error.
  // The Result itself fails only for ShutDown or a nested
  // (reentrant) sync (Unavailable). Call before stepping; never
  // called mid-step.
  Result<RegionSyncReport> sync_regions(const world::WorldPartition& partition);
  // Read-only region readout (WF-M5-007 P1): lifecycle state,
  // homed/registered body counts, terrain/restore status, the
  // last named failure, and generation coverage.
  struct RegionInfo {
    world::ChunkCoord coord{};
    RegionState state = RegionState::StaticPending;
    world::WorldPosition origin;
    std::size_t bodies_homed = 0;
    std::size_t bodies_registered = 0;  // coverage presence (AABB overlap)
    bool terrain_registered = false;
    bool restore_pending = false;
    bool generation_covered = false;
    Error last_failure;  // Ok when no failure is outstanding
    // WF-M5-007 P3 observability (009 inputs).
    std::size_t islands_homed = 0;   // islands with >= 1 homed dynamic
    std::size_t islands_awake = 0;   // of those, not sleeping
    std::size_t bodies_awake = 0;    // homed dynamics not sleeping
    std::uint64_t activated_step = 0;
    std::uint64_t static_ready_step = 0;    // 0 while pending
    std::uint64_t quiescent_since_step = 0; // 0 when not quiescent
    std::uint64_t quiescent_total_steps = 0;
    std::uint64_t y_rebases = 0;
  };
  Result<RegionInfo> region_info(world::ChunkCoord coord) const;
  std::vector<RegionInfo> region_infos() const;  // sorted by coord
  // Region budget (WF-M5-007 P3): region admission applies at the
  // next sync_regions (the only place admission happens); body
  // caps apply to subsequent registrations/restores. Existing
  // regions are never evicted by a budget change.
  Status set_region_budget(const RegionBudgetConfig& config);
  RegionBudgetConfig region_budget() const { return region_budget_; }
  // Wakes a quiescent region (RegionWoken/ExplicitWake). Ok no-op
  // when the region is Active; NotFound when absent; a
  // StaticPending region stays pending (wake does not fabricate
  // static readiness) and also returns Ok.
  Status wake_region(world::ChunkCoord coord);
  // Test-only region fault injection (see RegionFaultInjection).
  void set_region_fault_injection(RegionFaultInjection injection) {
    region_faults_ = std::move(injection);
  }
  // State captured by the most recent deactivation of `coord`, if
  // any. Taking it clears the retained copy.
  std::optional<PhysicsChunkState> take_captured_state(world::ChunkCoord coord);

  // --- Dynamics (WF-M5-005) ------------------------------------------------
  // Sets a body's velocities (COM linear + angular). Finite-checked;
  // wakes the body's island at the next step boundary wake pass (the
  // body itself wakes immediately). Static bodies reject with
  // InvalidArgument (infinite mass); Kinematic bodies accept (this
  // is their scripted motion input).
  Status set_body_velocity(BodyId id, const Vec3& linear, const Vec3& angular);
  // External impulse channel: applies impulse (N*s) at a world point
  // to a Dynamic body (linear + angular response about the COM) and
  // wakes it. Static/Kinematic reject with InvalidArgument.
  Status apply_impulse(BodyId id, const Vec3& impulse_ns,
                       const world::WorldPosition& world_point);
  Status apply_angular_impulse(BodyId id, const Vec3& angular_impulse);
  // Wakes a sleeping body (island-granular at the next solve).
  Status wake_body(BodyId id);
  // Island membership from the most recent solve; nullopt for
  // non-dynamic bodies or before the first step.
  Result<std::optional<IslandInfo>> body_island(BodyId id) const;
  SolverMetrics solver_metrics() const;
  // Surface providers (non-owning; null clears). Providers are
  // consulted at constraint build; see surface_material.h for the
  // resolution/validation contract.
  void set_surface_material_provider(SurfaceMaterialProvider* provider) {
    surface_material_provider_ = provider;
  }
  void set_surface_state_provider(SurfaceStateProvider* provider) {
    surface_state_provider_ = provider;
  }
  // Queues a physics teleport commit for the next step boundary
  // (design section 6). Validates now; applies atomically at the
  // boundary or drops with a counter if the body vanished.
  Status queue_teleport_commit(const TeleportCommitRequest& request);
  std::size_t pending_teleport_commits() const { return teleport_queue_.size(); }

  // --- WEFT BODY character control (WF-M5-006) ----------------------------
  // Attaches the kinematic character controller to a character
  // body (BodyDesc.character, Kinematic, castable shape:
  // Sphere/Box/Capsule/ConvexHull/Compound). The controller owns
  // the body's motion from the next step's character phase
  // (swept collide-and-slide in the step query phase, design
  // docs/design/M5_006_BODY_DESIGN.md). Errors: NotFound (body
  // not registered); InvalidArgument (not a character body, not
  // Kinematic, missing/surface shape, invalid config);
  // AlreadyExists (already attached); Unavailable (shape not
  // cooked yet); ParseError (stale cook version).
  Status attach_character(BodyId id, const CharacterConfig& config);
  // Removes controller state; the body remains a plain kinematic
  // body. NotFound when no controller is attached.
  Status detach_character(BodyId id);
  bool character_attached(BodyId id) const {
    return characters_.find(id) != characters_.end();
  }
  // Validated config replacement; applies from the next
  // character phase (applied step recorded in the readout).
  Status set_character_config(BodyId id, const CharacterConfig& config);
  // Current controller configuration (NotFound when unattached).
  // The teleport landing strategy derives its support threshold
  // from max_slope_degrees for character actors (E-006).
  Result<CharacterConfig> character_config(BodyId id) const;
  // Stores locomotion input consumed by subsequent character
  // phases. jump_requested is edge-triggered (consumed once).
  Status set_character_input(BodyId id, const CharacterInput& input);
  Result<CharacterState> character_state(BodyId id) const;
  // Explicit external-impulse channel (knockback/explosions):
  // adds impulse / config.mass_kg to the character's own
  // velocity. Ordinary dynamics never write character velocity;
  // this channel and locomotion are the only writers.
  Status apply_character_impulse(BodyId id, const Vec3& impulse_ns);
  // Drains character events in deterministic order (step, then
  // character BodyId, then emission order).
  std::vector<CharacterContactEvent> drain_character_events();
  // Resolved surface sample at a point on a body (WF-M5-005
  // resolution order: state provider -> material provider ->
  // body material fallback; illegal/stale samples rejected and
  // counted, never returned). Shared by the solver and the
  // character controller so both read identical surface truth.
  SurfaceMaterial surface_sample_at(BodyId body, const world::WorldPosition& point,
                                    const Vec3& normal);

  // --- Stepping and snapshots -------------------------------------------
  // Advances one fixed step: boundary work (settings, shape
  // lifecycle, queued teleport commits, migration), dynamics
  // substeps (force integration, velocity solve, position
  // integration, position solve, broadphase+narrowphase
  // publication, sleep update), snapshot publication.
  void step_once();
  // Immutable snapshot of the last published step. Safe to call from
  // any thread; the returned snapshot never changes.
  std::shared_ptr<const TransformSnapshot> snapshot() const;
  // Interpolation alpha for the next published snapshot, in [0, 1).
  // The FixedStepDriver sets this from the Simulation accumulator.
  void set_interpolation_alpha(double alpha);

  // --- Broadphase & spatial queries (WF-M5-003) ---------------------------
  // Each step_once() builds one broadphase generation from the
  // step-boundary body state and publishes it atomically before
  // the transform snapshot. Candidate pairs are candidacy for
  // WF-M5-004 narrowphase only. Queries read the published
  // generation and report its id; WF-M5-006 sweeps run against
  // the generation published for their step (design doc s.5.1).
  std::vector<BroadphasePair> broadphase_pairs() const;
  BroadphaseMetrics broadphase_metrics() const;
  BroadphaseGenerationInfo broadphase_generation() const;
  // Status of the most recent step's generation build (ok, or the
  // named failure; on failure the previous generation stayed live).
  Status broadphase_status() const { return broadphase_status_; }
  BroadphaseCapacityReport last_broadphase_capacity_report() const;
  const BroadphaseConfig& broadphase_config() const { return broadphase_config_; }
  const BroadphaseFilterContext& broadphase_filter_context() const {
    return broadphase_filter_;
  }
  // Validate + stage; applies at the next step boundary and emits
  // BroadphaseConfigChanged. Budget increases therefore take
  // effect at a safe boundary, never mid-generation.
  Status set_broadphase_config(const BroadphaseConfig& config);
  Status set_broadphase_filter_context(const BroadphaseFilterContext& context);
  Result<SpatialQueryResult> query_aabb(const AabbQuery& query) const;
  Result<SpatialQueryResult> query_overlap(const OverlapQuery& query) const;
  Result<SpatialQueryResult> query_sphere(const SphereQuery& query) const;
  Result<SpatialQueryResult> query_ray_candidates(const RayCandidateQuery& query) const;
  Result<SpatialQueryResult> query_shape_candidates(
      const ShapeCandidateQuery& query) const;
  // E-006: bodies present in the published generation's input
  // snapshot whose shape geometry is unavailable (stale cook
  // revision or not cooked): the generation index excludes
  // them (WF-M5-003 ShapeNotReady), so candidate queries never
  // surface them. Exact consumers (landing validation) merge
  // these ids into their candidate set so stale occupants are
  // named GeometryMissing instead of silently absent. Reads
  // the same snapshot the published generation was built from;
  // `bounds` uses declared-bounds overlap or registered-region
  // membership for the destination region.
  std::vector<BodyId> generation_unavailable_shape_bodies(
      const BroadphaseAabb& bounds, world::ChunkCoord destination_region,
      BodyId exclude) const;

  // --- Narrowphase & contacts (WF-M5-004) ---------------------------------
  // Each step_once() runs narrowphase stage 3 after the broadphase
  // generation publishes: candidate pairs become contact manifolds
  // (docs/design/M5_004_NARROWPHASE_DESIGN.md). The published set
  // is replaced atomically on success; on a hard failure the
  // previous set stays in effect and narrowphase_status() names
  // the failure. Contacts are data for WF-M5-005/006; nothing here
  // solves or integrates.
  std::shared_ptr<const std::vector<ContactManifold>> contact_manifolds() const;
  // Cache lookup by canonical pair; nullopt when no manifold is
  // published for the pair.
  std::optional<ContactManifold> contact_manifold(const BroadphasePair& pair) const;
  Status narrowphase_status() const { return narrowphase_status_; }
  // Last step's metrics with invalidation counters merged in.
  NarrowphaseMetrics narrowphase_metrics() const;
  const NarrowphaseConfig& narrowphase_config() const { return narrowphase_config_; }
  // Validate + stage; applies at the next step boundary and emits
  // NarrowphaseConfigChanged.
  Status set_narrowphase_config(const NarrowphaseConfig& config);
  // Removes every published manifold containing `body`, counts the
  // removal under `reason`, and emits ContactsInvalidated.
  // Idempotent (no manifolds = successful no-op). Unknown BodyId
  // is NotFound. Commit-boundary rule (design s.10): call only at
  // or after a teleport commit; set_body_position, unregister,
  // region deactivation, cook-version bumps, and chunk restore
  // invalidate automatically with their reasons.
  Status invalidate_contacts(BodyId body, ContactInvalidationReason reason);
  // Exact ray query: broadphase ray candidates screened against
  // the published generation, exact-tested per shape (all kinds),
  // hits sorted by (distance, BodyId).
  Result<RaycastResult> raycast_exact(const RayQuery& query) const;
  // Exact overlap query: broadphase AABB screening against the
  // published generation, exact shape-vs-shape verdicts (touching
  // counts), hits sorted by (separation, BodyId). The query shape
  // must be cooked and current-version; an unready shape is a
  // named error, never an empty result.
  Result<OverlapExactResult> overlap_exact(const OverlapExactQuery& query) const;
  // Exact shape cast: swept-AABB screening, GJK conservative
  // advancement per candidate, hits sorted by (distance, BodyId).
  Result<ShapeCastResult> shapecast_exact(const ShapeCastQuery& query) const;

  // --- Events -------------------------------------------------------------
  // Drains pending events in deterministic order (step, then BodyId,
  // then emission order).
  std::vector<PhysicsEvent> drain_events();

  // --- Persistence seams ----------------------------------------------------
  // Captures persistent bodies homed in `coord` (registry state;
  // velocities/sleep join in WF-M5-005/008).
  Result<PhysicsChunkState> capture_chunk_state(world::ChunkCoord coord) const;
  // Recreates captured bodies with their original BodyIds. Errors:
  // ParseError (unsupported version); AlreadyExists (a captured
  // BodyId is already registered); NotFound (unregistered shape).
  Status restore_chunk_state(const PhysicsChunkState& state);

  // --- Disk persistence (WF-M5-008 P2) --------------------------------------
  // Per-chunk versioned dirty tracking (design s.6/s.15.5):
  // physics_version increments on every physics-state mutation
  // homed in the chunk; saved_version is the version last
  // committed to disk. A chunk is save-dirty iff they differ, so
  // mutations after a save snapshot stay dirty by construction.
  struct ChunkSaveVersions {
    std::uint64_t physics_version = 1;
    std::uint64_t saved_version = 0;  // 0 = never saved
    bool dirty() const { return physics_version != saved_version; }
  };
  ChunkSaveVersions chunk_save_versions(world::ChunkCoord coord) const;
  bool chunk_physics_dirty(world::ChunkCoord coord) const {
    return chunk_save_versions(coord).dirty();
  }
  std::vector<world::ChunkCoord> physics_dirty_chunks() const;
  bool has_captured_state(world::ChunkCoord coord) const {
    return captured_.find(coord) != captured_.end();
  }
  // Read-only view of a retained captured state (observability;
  // take_captured_state remains the custody-transfer path).
  std::optional<PhysicsChunkState> captured_state(world::ChunkCoord coord) const {
    auto it = captured_.find(coord);
    if (it == captured_.end()) return std::nullopt;
    return it->second;
  }
  // True when the chunk holds a retained captured state whose
  // version has not been committed to disk (partition hook input).
  bool has_unsaved_captured_state(world::ChunkCoord coord) const {
    return has_captured_state(coord) && chunk_physics_dirty(coord);
  }
  BodyId body_id_high_water() const { return body_id_high_water_; }

  // Save transaction (design s.15.1): begin_physics_save runs the
  // legality checks (ShutDown; Unavailable mid-step or when a
  // save is already in flight — save transactions are mutually
  // exclusive) and fixes the snapshot step + dirty set.
  // capture_save_snapshot produces one immutable snapshot per
  // dirty chunk; the write phase reads only snapshots.
  // commit_physics_save advances saved_version to each snapshot
  // version (never to the live version); abort leaves every
  // version untouched.
  struct PhysicsSaveSnapshot {
    world::ChunkCoord coord{};
    std::uint64_t snapshot_version = 0;
    std::shared_ptr<const PhysicsChunkState> state;
  };
  struct PhysicsSavePlan {
    std::uint64_t snapshot_step = 0;
    std::vector<world::ChunkCoord> dirty_chunks;  // ChunkCoord order
    std::map<world::ChunkCoord, std::uint64_t> snapshot_versions;
    std::size_t pending_teleport_commits = 0;
    std::size_t nonpersistent_bodies_excluded = 0;
  };
  Result<PhysicsSavePlan> begin_physics_save();
  Result<PhysicsSaveSnapshot> capture_save_snapshot(world::ChunkCoord coord);
  Status commit_physics_save(const PhysicsSavePlan& plan);
  void abort_physics_save();
  bool physics_save_in_progress() const { return save_in_progress_; }
  // World-level physics header payload for the save transaction
  // (design s.4.2): active dt/gravity/solver snapshot, step
  // index, BodyId high-water mark, caller-supplied salt check.
  PhysicsHeaderInfo physics_header_info(std::uint64_t salt_check) const;

  // Shape-descriptor persistence (design s.16): registers one
  // descriptor (canonical-form parse, registry dedup, full-byte
  // collision defense against resident geometry) without waiting
  // for its cook; the caller waits via wait_shape_ready.
  // descriptor_bytes_for_hash returns retained canonical bytes
  // for a shape referenced by saved state (registry first, then
  // the retained-bytes store that survives shape freeing).
  Result<ShapeHandle> register_shape_descriptor(const ShapeDescriptorEntry& entry);
  Result<std::vector<std::uint8_t>> descriptor_bytes_for_hash(
      const std::array<std::uint8_t, 32>& content_hash) const;

  // Load staging (design s.8): installs one validated chunk state
  // into the captured-state store (restore happens later through
  // restore-on-activation). Load-into-fresh-world only: a chunk
  // with live homed bodies or an existing store entry is
  // AlreadyExists. Marks the chunk clean at its loaded version.
  Status install_loaded_chunk_state(PhysicsChunkState state);
  // Applies the saved simulation configuration (dt, gravity,
  // solver settings, step index, BodyId high-water mark). Fresh
  // world only (no bodies, no store entries, step 0).
  Status apply_loaded_physics_configuration(const PhysicsHeaderInfo& info);
  // Persistence observability counters (009 inputs).
  void note_physics_saved(std::uint64_t bytes_written, std::uint64_t descriptor_bytes);
  void note_physics_loaded(std::uint64_t bytes_read, std::size_t chunks_dropped);
  // Test-only seam: sets a chunk's save versions directly (the
  // version-overflow refusal test drives physics_version to
  // UINT64_MAX without 2^64 mutations).
  void set_chunk_save_versions_for_test(world::ChunkCoord coord,
                                        std::uint64_t physics_version,
                                        std::uint64_t saved_version);

  PhysicsStats stats() const;

  // --- Physics Observatory (WF-M5-009) -------------------------------------
  // Read-only observation: snapshots, memory accounting, cook
  // observability, budgets, and versioned diagnostic export.
  // Observation never writes physics state and never changes
  // save bytes (design s.3/s.9). At level Off, snapshot queries
  // return Unavailable naming the level.
  ObservatoryLevel observatory_level() const { return observatory_.level(); }
  PhysicsObservatory& observatory() { return observatory_; }
  const PhysicsObservatory& observatory() const { return observatory_; }
  Result<PhysicsSnapshot> observatory_snapshot() const;
  MemoryReport observatory_memory_report() const;
  RegionObservability observatory_region_report() const;
  ShapeCookObservability shape_cook_observability() const {
    return shapes_.cook_observability();
  }
  ShapeMemoryAccounting shape_memory_accounting() const {
    return shapes_.memory_accounting();
  }
  // SHA-256 (hex) over the canonical physics configuration:
  // step, gravity, solver settings, broadphase/narrowphase
  // config, observatory level. Identifies the exact physics
  // configuration a diagnostic export or benchmark ran under.
  std::string physics_config_hash() const;
  DiagnosticMetadata observatory_metadata(const std::string& benchmark_id = "") const;
  // Debug-visualization data frame (WF-M5-009 P2): contacts,
  // body AABBs, island bounds/sleep, region bounds as plain
  // bounded data, built on demand outside the step from
  // published state. Read-only; caps report named truncation.
  PhysicsDebugFrame debug_frame(const DebugFrameCaps& caps = DebugFrameCaps{}) const;

 private:
  struct BodyRecord {
    BodyDesc desc;
    world::ChunkCoord home_region{};
    bool migration_pending = false;
    // WF-M5-008 P2 save-dirty fingerprint: hash of every
    // capture-relevant field, refreshed after each mutation site
    // and at every step end; a change bumps the home chunk's
    // physics_version (design s.15.5).
    std::uint64_t save_fingerprint = 0;
    bool save_fingerprint_valid = false;
    world::ChunkCoord save_home{};
    // WF-M5-007 P2: a RegionUnloaded invalidation removed one of
    // this body's contacts; the next dynamics evaluation decides
    // support-loss wake vs continued sleep (design section 6.3).
    // Consumed (cleared) by the first substep that evaluates the
    // body while active.
    bool unload_wake_relevant = false;
    // WF-M5-005 dynamics (computed at registration from the cooked
    // shape's mass properties x material density).
    double mass_kg = 0.0;
    double inv_mass = 0.0;
    Vec3 com_local{};                              // shape-local COM
    std::array<double, 9> inv_inertia_local{};    // row-major, about COM
    double feature_size_m = 0.0;                  // CCD feature size
    // Frozen-pair reuse bookkeeping: transform/revision at the last
    // collide stage.
    bool has_prev_pose = false;
    world::WorldPosition prev_position;
    Quat prev_orientation{};
    std::uint32_t prev_shape_version = 0;
    bool prev_integrating = true;
    // Island observability from the last solve.
    int island_index = -1;
    std::size_t island_members = 0;
    bool island_sleeping = false;
  };

  struct DynamicsState;
  std::unique_ptr<DynamicsState> dynamics_;

  explicit PhysicsWorld(PhysicsWorldConfig config);

  friend class FixedStepDriver;

  Status require_running() const;
  void emit(PhysicsEventKind kind, BodyId body, world::ChunkCoord region);
  void publish_snapshot();
  // Broadphase step stage (WF-M5-003): applies staged config/filter,
  // builds the step snapshot, publishes one generation. Runs after
  // migration, before the step index increments.
  void run_broadphase_stage();
  BroadphaseInputSnapshot build_broadphase_snapshot() const;
  // Narrowphase step stage (WF-M5-004): binds the published
  // broadphase generation, generates manifolds, publishes
  // atomically. Runs after run_broadphase_stage(). WF-M5-005 adds
  // frozen-pair manifold reuse for provably unchanged geometry.
  void run_narrowphase_stage();
  // Dynamics (WF-M5-005): applies queued teleport commits at the
  // step boundary; runs one dynamics substep (forces -> velocity
  // solve -> integrate -> position solve -> collide -> sleep);
  // computes the CCD substep count for this step.
  void apply_teleport_commits();
  void run_dynamics_substep(double h, bool final_substep);
  std::uint32_t compute_substeps() const;
  void wake_record(BodyRecord& record);
  // Surface resolution shared by solver and character controller
  // (WF-M5-005 section 4 order with validation/staleness
  // counting). Returns nullopt when no provider yields a legal
  // sample; the caller applies the body-material fallback.
  std::optional<SurfaceMaterial> resolve_surface_sample(
      BodyId body, const world::WorldPosition& point, const Vec3& normal);
  // WEFT BODY (WF-M5-006): per-character controller state and the
  // step query-phase movement solve (design sections 4-6).
  struct CharacterRecord {
    CharacterConfig config;
    CharacterInput input;
    std::array<double, 3> own_velocity{};
    std::array<double, 3> actual_velocity{};
    std::array<double, 3> carry_velocity{};
    bool grounded = false;
    bool slope_contact = false;
    bool ceiling_contact = false;
    bool stuck = false;
    BodyId ground_body = kInvalidBodyId;
    Vec3 ground_normal{0.0f, 1.0f, 0.0f};
    double ground_slope_degrees = 0.0;
    SurfaceType ground_surface_type = SurfaceType::Generic;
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
    // Teleport integration (WF-WORLD-001 E-006).
    std::uint64_t teleports_total = 0;
    std::uint64_t last_teleport_step = 0;
    int last_teleport_policy = -1;
    std::array<double, 3> last_teleport_applied_velocity{};
    world::WorldPosition last_teleport_position{};
    // Shape-derived probe geometry from the cooked bounds under
    // the body's current orientation (refreshed at attach and
    // whenever the orientation changes: teleport commits and
    // set_body_orientation).
    double footprint_radius_m = 0.4;
    double bottom_offset_m = 0.9;
    // Step-edge support hysteresis: while set, the edge motor
    // budget applies even when the edge contact normal crosses
    // the walkable threshold mid-climb (without hysteresis the
    // traction-capped walkable motor and the edge motor fight
    // at the threshold and the capsule oscillates on the edge).
    bool edge_support_active = false;
  };
  void run_character_phase();
  void step_character(BodyId id, BodyRecord& body, CharacterRecord& record);
  // Recomputes footprint/bottom probe geometry from the cooked
  // bounds rotated by the body's current orientation (E-006).
  void refresh_character_probe_geometry(BodyId id, CharacterRecord& record);
  void character_on_teleport(BodyId id, const TeleportCommitRequest& request,
                             const Quat& old_orientation);
  void character_on_body_removed(BodyId id);
  void drop_warm_cache_for(BodyId body);
  void publish_contacts(std::vector<ContactManifold> manifolds);
  std::size_t invalidate_contacts_locked(BodyId body,
                                         ContactInvalidationReason reason);
  static Status validate_broadphase_filter(const BroadphaseFilterContext& context);
  // Bounded LRU (shape, orientation) -> required half extents
  // (TD-M5-002-02). Orientation keyed by normalized quaternion bits.
  struct ExtentsCacheKey {
    ShapeHandle shape = kInvalidShapeHandle;
    std::uint32_t qx = 0;
    std::uint32_t qy = 0;
    std::uint32_t qz = 0;
    std::uint32_t qw = 0;
    bool operator==(const ExtentsCacheKey& other) const {
      return shape == other.shape && qx == other.qx && qy == other.qy && qz == other.qz &&
             qw == other.qw;
    }
  };
  struct ExtentsCacheKeyHash {
    std::size_t operator()(const ExtentsCacheKey& key) const {
      std::size_t hash = ShapeHandleHash{}(key.shape);
      hash ^= static_cast<std::size_t>(key.qx) + 0x9e3779b9u + (hash << 6) + (hash >> 2);
      hash ^= static_cast<std::size_t>(key.qy) + 0x9e3779b9u + (hash << 6) + (hash >> 2);
      hash ^= static_cast<std::size_t>(key.qz) + 0x9e3779b9u + (hash << 6) + (hash >> 2);
      hash ^= static_cast<std::size_t>(key.qw) + 0x9e3779b9u + (hash << 6) + (hash >> 2);
      return hash;
    }
  };
  Result<Vec3> cached_required_half_extents(ShapeHandle handle,
                                            const Quat& orientation) const;
  // Region lifecycle internals (WF-M5-007 P1).
  struct RegionRuntime {
    bool static_derived = false;     // statics derived from chunk content
    bool derivation_pending = false; // derivation failed; retry at sync
    bool terrain_pending = false;    // shape assigned; body not yet live
    ShapeHandle terrain_shape = kInvalidShapeHandle;
    BodyId terrain_body = kInvalidBodyId;
    bool terrain_registered = false;
    bool restore_pending = false;    // retained state awaiting restore
    Error last_failure;              // outstanding named failure (Ok = none)
    std::uint64_t activated_step = 0;
    // WF-M5-007 P3.
    std::uint64_t static_ready_step = 0;
    std::uint64_t quiescent_since_step = 0;
    std::uint64_t quiescent_total_steps = 0;
    std::uint64_t y_rebases = 0;
  };
  struct UnloadOutcome {
    PhysicsChunkState captured;
    std::size_t bodies_destroyed_nonpersistent = 0;
  };
  void emit_region(PhysicsEventKind kind, world::ChunkCoord region,
                   int reason = -1, std::size_t count = 0);
  // WF-M5-007 P3 helpers.
  void wake_region_locked(world::ChunkCoord coord, RegionWakeReason reason);
  void evaluate_quiescence_locked();
  std::vector<world::ChunkCoord> evaluate_y_rebase_locked();
  std::size_t count_non_terrain_bodies() const;
  std::size_t count_homed_non_terrain_bodies(world::ChunkCoord coord) const;
  bool is_terrain_body(BodyId id) const;
  // Budget pre-check for one additional non-terrain body homed in
  // `home`. Returns the deferral record when a cap binds.
  std::optional<RegionBudgetDeferral> body_budget_refusal(
      world::ChunkCoord home, std::size_t additional_total,
      std::size_t additional_homed) const;
  Status create_region_locked(world::ChunkCoord coord, double y_anchor);
  // Attempts retained-state restore for a region. Ok = restored or
  // nothing retained; failure leaves the state retained.
  Status restore_retained_locked(world::ChunkCoord coord, std::size_t& restored_bodies);
  // Height-grid static derivation for a resident chunk. Records
  // failures in the runtime + outcome; never substitutes geometry.
  Status derive_region_statics_locked(world::ChunkCoord coord,
                                      const world::ChunkContent& content,
                                      RegionSyncOutcome& outcome);
  Status register_terrain_body_locked(world::ChunkCoord coord);
  // Marks the region Active when statics are ready and no restore
  // is pending; emits RegionStaticReady on the transition.
  void maybe_activate_region_locked(world::ChunkCoord coord);
  Result<UnloadOutcome> unload_region_locked(world::ChunkCoord coord);
  Result<PhysicsChunkState> capture_locked_result(world::ChunkCoord coord) const;
  PhysicsChunkState capture_locked(world::ChunkCoord coord) const;
  Status register_body_internal(const BodyDesc& desc, bool allow_reserved_terrain_id);
  Status validate_body_desc(const BodyDesc& desc, bool allow_reserved_terrain_id) const;
  void unregister_locked(BodyId id,
                         ContactInvalidationReason reason =
                             ContactInvalidationReason::BodyDestroyed);
  // Full body-descriptor validation (no mutation): shared by
  // register_body and atomic restore pre-validation (declared
  // above with the region lifecycle internals).
  // Step-boundary shape lifecycle: registry frees/completions,
  // shape events, region static-readiness transitions.
  void process_shape_boundary();
  void release_region_static_shapes(world::ChunkCoord coord);
  // Step-coordination seam used by FixedStepDriver: while coordinated,
  // step changes are staged for all worlds on the clock together.
  void set_step_coordinated(bool coordinated) { step_coordinated_ = coordinated; }
  Status stage_step_change(double new_step_seconds);  // range-validated staging
  static Status validate_step_seconds(double step_seconds);
  static Status validate_interaction_policy(const CharacterInteractionPolicy& policy);

  PhysicsWorldConfig config_;
  bool shutdown_ = false;
  std::uint64_t step_index_ = 0;
  double interpolation_alpha_ = 0.0;

  SolverSettings solver_active_;
  std::optional<SolverSettings> solver_pending_;
  std::uint64_t solver_applied_step_ = 0;
  std::uint64_t solver_settings_changes_ = 0;

  std::optional<double> pending_step_;
  std::uint64_t last_step_change_step_ = 0;
  std::uint64_t step_changes_applied_ = 0;
  bool step_coordinated_ = false;

  std::unordered_map<BodyId, BodyRecord, BodyIdHash> bodies_;
  ShapeRegistry shapes_;
  std::map<world::ChunkCoord, PhysicsRegion> regions_;
  std::map<world::ChunkCoord, RegionRuntime> region_runtime_;
  std::map<world::ChunkCoord, std::vector<ShapeHandle>> region_static_shapes_;
  std::map<world::ChunkCoord, bool> region_static_failed_reported_;
  std::map<world::ChunkCoord, PhysicsChunkState> captured_;
  bool sync_in_progress_ = false;
  // WF-M5-008 P2 save-dirty tracking + transaction state.
  std::map<world::ChunkCoord, ChunkSaveVersions> save_versions_;
  bool save_in_progress_ = false;
  bool in_step_ = false;
  bool save_bump_suppressed_ = false;   // restore/install paths
  bool save_version_overflow_ = false;  // named refusal, never wraps
  BodyId body_id_high_water_ = kInvalidBodyId;
  bool body_id_high_water_loaded_ = false;
  std::map<std::array<std::uint8_t, 32>, std::vector<std::uint8_t>> retained_shape_bytes_;
  std::uint64_t physics_saves_ = 0;
  std::uint64_t physics_loads_ = 0;
  std::uint64_t physics_bytes_written_ = 0;
  std::uint64_t physics_bytes_read_ = 0;
  std::uint64_t physics_chunks_dropped_ = 0;
  std::uint64_t physics_descriptor_bytes_ = 0;
  void bump_save_version(world::ChunkCoord coord);
  std::uint64_t body_save_fingerprint(const BodyRecord& record) const;
  void refresh_body_save_fingerprint(BodyRecord& record);
  void retain_shape_bytes(ShapeHandle handle);
  void retain_shape_bytes(const std::array<std::uint8_t, 32>& content_hash,
                          const std::vector<std::uint8_t>& bytes);
  mutable RegionFaultInjection region_faults_;
  std::vector<PhysicsEvent> events_;

  mutable std::mutex snapshot_mutex_;
  std::shared_ptr<const TransformSnapshot> snapshot_;

  // Broadphase state (WF-M5-003). The index is mutable because its
  // queries record observability counters.
  mutable ProductionBroadphaseIndex broadphase_;
  BroadphaseConfig broadphase_config_;
  BroadphaseFilterContext broadphase_filter_;
  std::optional<BroadphaseConfig> broadphase_config_pending_;
  std::optional<BroadphaseFilterContext> broadphase_filter_pending_;
  Status broadphase_status_ = ok_status();
  // Snapshot the published generation was built from; narrowphase
  // reuses its filter fields (one filter semantics, design s.7).
  BroadphaseInputSnapshot last_broadphase_snapshot_;
  // Regions active when the published generation was built
  // (sorted); backs generation_covers_region().
  std::vector<world::ChunkCoord> generation_regions_;

  // Narrowphase state (WF-M5-004).
  NarrowphaseEngine narrowphase_;
  NarrowphaseConfig narrowphase_config_;
  std::optional<NarrowphaseConfig> narrowphase_config_pending_;
  Status narrowphase_status_ = ok_status();
  NarrowphaseMetrics narrowphase_metrics_;
  mutable std::mutex contacts_mutex_;
  std::shared_ptr<const std::vector<ContactManifold>> contacts_ =
      std::make_shared<const std::vector<ContactManifold>>();
  std::map<BroadphasePair, std::size_t> contact_index_;

  // Observatory accounting publication (WF-M5-009 P3): memory
  // and region reports are computed on the stepping thread at
  // step end and published as immutable values. A report call
  // that arrives while a step is executing returns the last
  // published report instead of reading world containers
  // mid-mutation; a call between steps computes live (step
  // entry waits for the compute via accounting_mutex_).
  mutable std::mutex accounting_mutex_;
  bool accounting_stepping_ = false;
  // Double-buffered so step-end publication allocates nothing
  // after warmup (O3 zero in-step allocation bound).
  mutable MemoryReport published_memory_[2]{};
  mutable RegionObservability published_regions_[2]{};
  mutable std::vector<RegionSplit> published_splits_[2];
  mutable int published_slot_ = 0;
  mutable bool published_valid_ = false;
  mutable ShapeMemoryAccounting cached_shapes_accounting_{};
  mutable std::uint64_t cached_shapes_generation_ = 0;
  std::uint64_t invalidations_total_ = 0;
  std::uint64_t manifolds_invalidated_ = 0;
  // Per-reason invalidation call counts, indexed by
  // ContactInvalidationReason (design s.10).
  std::uint64_t invalidations_by_reason_[5] = {};

  // Extents cache (mutable: shape_required_half_extents is const).
  mutable std::mutex extents_cache_mutex_;
  mutable std::list<ExtentsCacheKey> extents_cache_lru_;
  mutable std::unordered_map<
      ExtentsCacheKey,
      std::pair<Vec3, std::list<ExtentsCacheKey>::iterator>, ExtentsCacheKeyHash>
      extents_cache_;
  mutable std::uint64_t extents_cache_hits_ = 0;
  mutable std::uint64_t extents_cache_misses_ = 0;
  mutable std::uint64_t extents_cache_evictions_ = 0;

  std::uint64_t bodies_migrated_ = 0;
  std::uint64_t chunk_states_captured_ = 0;
  std::uint64_t chunk_states_restored_ = 0;
  std::uint64_t bodies_unloaded_destroyed_ = 0;
  std::uint64_t region_unload_blocks_ = 0;
  std::uint64_t region_capture_failures_ = 0;
  std::uint64_t region_restore_failures_ = 0;
  std::uint64_t region_static_failures_ = 0;
  // WF-M5-007 P3.
  RegionBudgetConfig region_budget_;
  std::uint64_t region_budget_deferrals_ = 0;
  std::uint64_t body_budget_rejections_ = 0;
  std::uint64_t region_quiescent_entries_ = 0;
  std::uint64_t region_quiescent_wakes_ = 0;
  std::uint64_t region_y_rebases_ = 0;
  double region_last_sync_ms_ = 0.0;

  // Dynamics (WF-M5-005).
  std::vector<TeleportCommitRequest> teleport_queue_;
  SurfaceMaterialProvider* surface_material_provider_ = nullptr;
  SurfaceStateProvider* surface_state_provider_ = nullptr;
  bool contacts_config_dirty_ = true;  // unfreezes all pairs once
  // WF-M6-006: set by restore_chunk_state; the next dynamics
  // substep republishes broadphase+narrowphase contacts from
  // the restored poses before building constraints.
  bool contacts_need_republish_ = false;

  // WEFT BODY (WF-M5-006). std::map keeps BodyId processing
  // order deterministic.
  std::map<BodyId, CharacterRecord> characters_;
  std::vector<CharacterContactEvent> character_events_;
  std::uint64_t character_contacts_total_ = 0;
  std::uint64_t character_pushes_total_ = 0;
  std::uint64_t character_query_failures_total_ = 0;
  std::uint64_t character_depenetration_failures_total_ = 0;
  std::uint64_t character_teleports_total_ = 0;
  double character_phase_ms_ = 0.0;

  // WF-M5-009 observatory state. The observatory itself holds
  // only bounded aggregates; the world keeps the previous
  // cumulative counters needed to form per-step deltas, the
  // O(1) body-type counts, and region demand/deferral clocks.
  PhysicsObservatory observatory_{ObservatoryLevel::Off};
  std::size_t bodies_by_type_[3] = {};  // indexed by BodyType
  struct ObservatoryPrevCumulative {
    std::uint64_t velocity_clamps = 0;
    std::uint64_t ccd_clamps = 0;
    std::uint64_t wakes = 0;
    std::uint64_t sleeps = 0;
    std::uint64_t surface_fallbacks = 0;
    std::uint64_t surface_invalid = 0;
    std::uint64_t surface_stale = 0;
    std::uint64_t warm_hits = 0;
    std::uint64_t warm_misses = 0;
    std::uint64_t broadphase_capacity = 0;
    std::uint64_t character_depenetration = 0;
  };
  ObservatoryPrevCumulative observatory_prev_{};
  std::map<world::ChunkCoord, std::uint64_t> region_demand_step_;
  std::map<world::ChunkCoord, std::uint64_t> region_deferral_since_step_;
  std::uint64_t region_activations_total_ = 0;
  void record_observatory_step();
  // Live report computation; caller must guarantee no step is
  // executing concurrently (stepping thread, or accounting
  // mutex held with accounting_stepping_ == false).
  void compute_memory_report(MemoryReport& report) const;
  void compute_region_report(RegionObservability& report) const;
  void compute_region_splits(std::vector<RegionSplit>& splits) const;
  void publish_observatory_reports() const;
};

}  // namespace wf::physics
