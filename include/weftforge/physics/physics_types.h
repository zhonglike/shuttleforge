#pragma once

// WEFTFORGE physics: shared types (WF-M5-001, ADR-0012).
//
// Identity: a physics body IS a world object. BodyId is the M4
// 128-bit WorldObjectId (salt || counter, never reused), so physics
// state, world saves, and gameplay all share one identity system and
// one deterministic sort order. Shapes are content-addressed assets
// (ADR-0009): a ShapeHandle is a SHA-256 content hash plus a cooked
// format version.
//
// WF-M5-002 SCOPE: this header defines identity, descriptors,
// snapshots, events, and persistence records. Collision geometry
// (collision_shape.h / shape_registry.h) is real as of WF-M5-002;
// dynamics arrive in WF-M5-005. Nothing here simulates yet.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "weftforge/core/math.h"
#include "weftforge/world/world_coord.h"
#include "weftforge/world/world_instance.h"

namespace wf::physics {

using BodyId = world::WorldObjectId;
inline constexpr BodyId kInvalidBodyId = world::kInvalidWorldObjectId;

struct BodyIdHash {
  std::size_t operator()(const BodyId& id) const noexcept {
    return world::WorldObjectIdHash{}(id);
  }
};

enum class BodyType {
  Static,     // infinite mass, never moves (chunk collision, props)
  Dynamic,    // integrated by the solver (WF-M5-005)
  Kinematic,  // script-driven velocity, infinite mass in the solver
};

// Content-addressed collision shape identity: SHA-256 of the
// canonical shape source plus the cook version (WF-M5-002). The
// cooked geometry behind a handle lives in the ShapeRegistry.
struct ShapeHandle {
  std::array<std::uint8_t, 32> content_hash{};
  std::uint32_t version = 0;

  bool valid() const {
    if (version == 0) return false;
    for (std::uint8_t byte : content_hash) {
      if (byte != 0) return true;
    }
    return false;
  }
  bool operator==(const ShapeHandle& other) const {
    return version == other.version && content_hash == other.content_hash;
  }
  bool operator!=(const ShapeHandle& other) const { return !(*this == other); }
  bool operator<(const ShapeHandle& other) const {
    if (content_hash != other.content_hash) return content_hash < other.content_hash;
    return version < other.version;
  }
};

struct ShapeHandleHash {
  std::size_t operator()(const ShapeHandle& handle) const noexcept {
    std::uint64_t mixed = handle.version * 0x9E3779B97F4A7C15ull;
    for (std::uint8_t byte : handle.content_hash) {
      mixed = (mixed ^ byte) * 0x100000001B3ull;
    }
    return static_cast<std::size_t>(mixed ^ (mixed >> 29));
  }
};

inline constexpr ShapeHandle kInvalidShapeHandle{};

// Physics material: collision response semantics ONLY (friction,
// restitution, density). Deliberately separate from M6 surface/PBR
// materials; an optional asset-level association table may link them
// for authoring, but neither system reads the other's data at
// runtime (ADR-0012 section 12).
struct PhysicsMaterial {
  float static_friction = 0.5f;
  float dynamic_friction = 0.5f;
  float restitution = 0.0f;
  float density = 1000.0f;  // kg/m^3
};

struct CollisionFilter {
  std::uint32_t layer = 1u;       // layers this body belongs to
  std::uint32_t mask = 0xFFFFFFFFu;  // layers this body collides with
};

// --- Character interaction policy (ADR-0012 section 9, ADR review) ---
// The kinematic WEFT BODY character is never pushed off its path by
// ordinary dynamics, but "dynamics never affect the character" is
// NOT a global rule: how a character interacts with a dynamic body
// is a configurable policy. Physics provides collision and bounded
// impulse interfaces plus contact events; gameplay decides the
// response (push a crate, be blocked by a vehicle, take knockback
// from an explosion through the external impulse channel). The
// policy surface is genre-neutral: FPS, horror, racing, and city
// walking configure it differently over the same base.

enum class CharacterInteractionMode {
  Push,           // character pushes the body with a bounded impulse
  Block,          // body blocks the character; no push impulse
  GameplayEvent,  // no push; contact emits an event for gameplay response
  Ignore,         // character passes through (still emits event if enabled)
};

struct CharacterInteractionPolicy {
  CharacterInteractionMode mode = CharacterInteractionMode::Push;
  float max_push_impulse_ns = 50.0f;  // per-contact-step impulse cap (N*s)
  bool emit_contact_event = true;

  bool operator==(const CharacterInteractionPolicy& other) const {
    return mode == other.mode && max_push_impulse_ns == other.max_push_impulse_ns &&
           emit_contact_event == other.emit_contact_event;
  }
  bool operator!=(const CharacterInteractionPolicy& other) const { return !(*this == other); }
};

struct ResolvedCharacterInteraction {
  CharacterInteractionMode mode = CharacterInteractionMode::Block;
  float impulse_limit_ns = 0.0f;
  bool emit_event = true;
};

// Pure resolution rule (tested as a table):
// - Static and non-character Kinematic bodies always Block.
// - Character vs character: Block (slide resolution is the
//   controller's job in WF-M5-006), event emitted.
// - Dynamic bodies use their effective policy (per-body override,
//   else the world default).
ResolvedCharacterInteraction resolve_character_interaction(
    BodyType other_type, bool other_is_character,
    const CharacterInteractionPolicy& effective_dynamic_policy);

struct BodyDesc {
  BodyId id = kInvalidBodyId;
  BodyType type = BodyType::Dynamic;
  world::WorldPosition position;  // world double meters (ADR-0012 s.1)
  Quat orientation{};
  ShapeHandle shape = kInvalidShapeHandle;  // invalid = no collision
  PhysicsMaterial material;
  CollisionFilter filter;
  bool persistent = true;  // included in chunk physics state capture
  // Declared world-space AABB half extents (meters, ADR-0012 s.5 as
  // amended): every body declares its collision bounds so multi-
  // region registration and size limits are enforceable before
  // geometry cooking exists. WF-M5-002 derives bounds from cooked
  // geometry and cross-checks this declaration. Zero = point body.
  Vec3 collider_half_extents{};
  // WEFT BODY character marker (WF-M5-006 controller). Characters
  // must be Kinematic; enforced at registration.
  bool character = false;
  // Per-body character-interaction override (dynamic bodies). Empty
  // = world default policy.
  std::optional<CharacterInteractionPolicy> character_interaction;
  // Dynamic state carried for persistence round-trips; the solver
  // that integrates it lands in WF-M5-005.
  Vec3 linear_velocity{};
  Vec3 angular_velocity{};
  bool sleeping = false;
  double sleep_timer_seconds = 0.0;
};

// Read view of a registered body. `active` is false while the body's
// home region is inactive (dormant: registered but not simulated and
// absent from snapshots).
struct BodyState {
  BodyId id = kInvalidBodyId;
  BodyType type = BodyType::Dynamic;
  world::WorldPosition position;
  Quat orientation{};
  world::ChunkCoord home_region;  // unique integration identity (ADR-0012 s.5)
  ShapeHandle shape = kInvalidShapeHandle;
  bool active = false;
  bool persistent = true;
  Vec3 collider_half_extents{};
  // Regions the body's declared AABB overlaps (>= 1). The body is
  // integrated only by its home region; overlap regions hold
  // broadphase presence (WF-M5-003), never a second integration.
  std::size_t registered_region_count = 1;
  bool character = false;
  Vec3 linear_velocity{};
  Vec3 angular_velocity{};
  bool sleeping = false;
  // WF-M5-005 dynamics readouts: solved mass (kg; 0 for
  // Static/Kinematic infinite-mass bodies) and the island sleep
  // timer progress in seconds.
  double mass_kg = 0.0;
  double sleep_timer_seconds = 0.0;
  // Half extents the body's shape requires under its current
  // orientation (WF-M5-002 bounds cross-check). Empty when the
  // body has no shape or its shape is an unbounded plane.
  std::optional<Vec3> shape_half_extents;
};

struct BodyTransform {
  BodyId id = kInvalidBodyId;
  world::WorldPosition position;  // world double meters
  Quat orientation{};
};

// Immutable per-step transform publication (ADR-0012 section 12).
// `current` holds transforms after `step_index`; `previous` holds the
// prior step's, for read-only render interpolation with
// `interpolation_alpha` in [0, 1). Both lists are sorted by BodyId
// and contain only bodies in active regions. Snapshots are
// double-buffered: a snapshot handed to a reader never changes.
struct TransformSnapshot {
  std::uint64_t step_index = 0;
  double interpolation_alpha = 0.0;
  std::vector<BodyTransform> current;
  std::vector<BodyTransform> previous;
};

enum class PhysicsEventKind {
  RegionActivated,
  RegionDeactivated,
  BodyRegistered,
  BodyUnregistered,
  BodyMigrated,       // home region changed at a step boundary
  ChunkStateCaptured,
  ChunkStateRestored,
  StepSizeChanged,       // fixed-step change took effect at a step boundary
  SolverSettingsChanged, // solver settings took effect at a step boundary
  ShapeCookReady,        // shape cook finished (WF-M5-002)
  ShapeCookFailed,       // shape cook failed (error via shape_error())
  ShapeCookCancelled,    // shape cook cancelled
  RegionStaticReady,     // region static shapes all cooked -> collidable
  RegionStaticFailed,    // a region static shape failed/was cancelled
  BroadphaseCapacityExceeded,  // max_pairs budget hit (WF-M5-003);
                               // report via last_broadphase_capacity_report()
  BroadphaseGenerationFailed,  // candidate build/validation failed;
                               // previous generation still published
  BroadphaseConfigChanged,     // staged broadphase config/filter applied
  NarrowphaseGenerationFailed,  // contact generation failed (WF-M5-004);
                                // previous contact set still published
  NarrowphaseConfigChanged,     // staged narrowphase config applied
  ContactsInvalidated,          // invalidate_contacts removed manifolds
                                // (event body = invalidated body)
  BodySlept,                    // body fell asleep with its island (WF-M5-005)
  BodyWoke,                     // body woke (impact/impulse/teleport/material)
  BodyTeleported,               // queued teleport commit applied at a step
                                // boundary; `teleport_policy` records the
                                // velocity policy (audit, WF-M5-005)
  RegionUnloadBlocked,          // region unload aborted before commit;
                                // `region_reason` names the block
                                // (WF-M5-007 P1)
  BodyUnloadedDestroyed,        // non-persistent body destroyed by a
                                // committed region unload (WF-M5-007 P1)
  RegionRestored,               // retained captured state restored on
                                // region activation; `region_count` is
                                // the restored body count (WF-M5-007 P1)
  RegionQuiescent,              // region entered quiescence at a step
                                // boundary (WF-M5-007 P3)
  RegionWoken,                  // region left quiescence; `region_reason`
                                // is a RegionWakeReason value (P3)
  RegionActivationDeferred,     // budget refused region admission;
                                // `region_reason` is a
                                // RegionBudgetCategory value (P3)
  RegionRebasedY,               // Y anchor shifted; `region_value` is
                                // the applied delta in meters (P3)
};

// Why a quiescent region woke (WF-M5-007 P3). Carried in
// PhysicsEvent::region_reason for RegionWoken.
enum class RegionWakeReason {
  BodyRegistered = 0,    // a body registered homed in the region
  BodyMigratedIn = 1,    // a body's home migrated into the region
  TeleportCommit = 2,    // a teleport commit targeted a homed body
  ImpulseOrVelocity = 3, // velocity/impulse/pose write on a homed body
  ContactWake = 4,       // dynamics woke a homed island (contact edge)
  CharacterActivity = 5, // character attach/input/impulse homed here
  StaticReassigned = 6,  // static shapes (re)assigned
  ExplicitWake = 7,      // wake_region() API
};

// Which budget bound a deferral (WF-M5-007 P3). Carried in
// PhysicsEvent::region_reason for RegionActivationDeferred and in
// RegionBudgetDeferral records.
enum class RegionBudgetCategory {
  ActiveRegions = 0,   // max_active_regions admission bound
  BodiesTotal = 1,     // max_bodies_total registration bound
  BodiesPerRegion = 2, // max_bodies_per_region registration bound
};

// Why a region unload was blocked before its commit point
// (WF-M5-007 P1). Carried in PhysicsEvent::region_reason.
enum class RegionUnloadBlockReason {
  CaptureFailed = 0,          // capture failed; unload aborted untouched
  PendingTeleportCommit = 1,  // a homed body has a queued step-boundary
                              // teleport commit; retry after it applies
};

struct PhysicsEvent {
  PhysicsEventKind kind = PhysicsEventKind::BodyRegistered;
  std::uint64_t step_index = 0;
  BodyId body = kInvalidBodyId;
  world::ChunkCoord region{};
  ShapeHandle shape = kInvalidShapeHandle;  // set for shape events
  // Set for BodyTeleported: TeleportVelocityPolicy value (audit
  // record of the applied velocity policy, WF-M5-005). -1 = n/a.
  int teleport_policy = -1;
  // Set for RegionUnloadBlocked: RegionUnloadBlockReason value.
  // -1 = n/a. Events fire only for committed facts (an actual
  // abort, destruction, or restore), never for requests or
  // preparations (WF-M5-007 P1).
  int region_reason = -1;
  // Set for RegionRestored: restored body count. 0 = n/a.
  std::size_t region_count = 0;
  // Set for RegionRebasedY: applied Y-anchor delta in meters.
  double region_value = 0.0;
};

// --- Persistence records (ADR-0012 section 11) ----------------------
// In-memory capture/restore lands in WF-M5-001; the ADR-0006 chunk
// file section that stores these records lands in WF-M5-008.

// Version 2 (ADR revision): records carry linear/angular velocity,
// sleep state, declared collider bounds, and character/policy data
// so save/restore stability is testable end to end (ADR-0012 s.11).
// Version 1 records migrate explicitly: velocities zero, awake, no
// declared bounds, not a character. Version 3 (WF-M5-007 P1) adds
// the WEFT BODY controller record (config, input, own/actual/carry
// velocity, ground state, counters) so a character captured at
// region unload restores with its controller attached and its
// trajectory continuous. Version 2 records migrate explicitly: a
// character body without a controller record restores unattached
// (v2 predates controller capture; nothing is fabricated).
// Unknown versions are ParseError.
inline constexpr std::uint32_t kPhysicsStateVersion = 3;
inline constexpr std::uint32_t kPhysicsStateMinSupportedVersion = 1;

// WEFT BODY controller state as captured in chunk physics state
// (WF-M5-007 P1; design docs/design/M5_007_REGION_DESIGN.md s.8.3).
// Config fields mirror CharacterConfig (weft_body.h) by value so
// this header stays free of the controller header; conversion and
// validation happen in PhysicsWorld capture/restore. Velocities are
// double (the controller integrates in double; the body record's
// float linear_velocity is the published actual velocity).
struct PhysicsCharacterRecord {
  BodyId body = kInvalidBodyId;
  // CharacterConfig mirror.
  double max_speed_mps = 6.0;
  double max_acceleration_mps2 = 30.0;
  double air_acceleration_mps2 = 8.0;
  double jump_speed_mps = 5.5;
  double gravity_scale = 1.0;
  double max_fall_speed_mps = 50.0;
  double max_slope_degrees = 50.0;
  double step_height_m = 0.35;
  double snap_distance_m = 0.3;
  double skin_width_m = 0.01;
  double mass_kg = 80.0;
  std::uint32_t max_slide_iterations = 4;
  double stick_speed_mps = 2.0;
  // Pending locomotion input (jump is edge-triggered; a pending
  // request survives capture exactly once).
  Vec3 wish_velocity{};
  bool jump_requested = false;
  // Controller motion state.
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
  int ground_surface_type = 0;  // SurfaceType value
  bool edge_support_active = false;
  // Counters / audit state.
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
  // Teleport audit state (WF-WORLD-001 E-006, integrated at the
  // E-006/P1 merge): step-boundary commits applied to this
  // character, so capture/restore round-trips the full
  // controller state P1 promises.
  std::uint64_t teleports_total = 0;
  std::uint64_t last_teleport_step = 0;
  int last_teleport_policy = -1;  // TeleportVelocityPolicy, -1 = none
  std::array<double, 3> last_teleport_applied_velocity{};
  world::WorldPosition last_teleport_position{};
};

struct PhysicsBodyRecord {
  BodyId id = kInvalidBodyId;
  BodyType type = BodyType::Dynamic;
  world::WorldPosition position;
  Quat orientation{};
  ShapeHandle shape = kInvalidShapeHandle;
  PhysicsMaterial material;
  CollisionFilter filter;
  Vec3 linear_velocity{};
  Vec3 angular_velocity{};
  bool sleeping = false;
  double sleep_timer_seconds = 0.0;
  Vec3 collider_half_extents{};
  bool character = false;
  std::optional<CharacterInteractionPolicy> character_interaction;
  // WEFT BODY controller record (v3+). Present only when a
  // controller was attached at capture; restore re-attaches it
  // atomically with the body (WF-M5-007 P1).
  std::optional<PhysicsCharacterRecord> character_state;
};

// One solver warm-start cache entry (WF-M5-008 P3 warm-start
// amendment): accumulated contact impulses keyed by the
// solver's deterministic warm-cache key. Persisting these
// makes a restored awake stack's first step match the
// uninterrupted reference within the ADR-0012 s.11 bounds
// (S5 evidence: cold-cache restore diverged 2.8 mm).
struct WarmStartEntry {
  std::uint64_t key = 0;
  double normal_impulse = 0.0;
  double tangent1_impulse = 0.0;
  double tangent2_impulse = 0.0;
  std::uint64_t surface_revision_a = 0;
  std::uint64_t surface_revision_b = 0;
};

// One solver manifold-persistence point (WF-M5-008 P3
// warm-start amendment): the persistent contact point whose
// anchors distinguish warm-cache keys. Without these, a
// restored world's fresh narrowphase anchors differ from the
// reference run's persistent anchors and warm entries miss.
struct PersistentPointRecord {
  std::uint64_t key = 0;
  BodyId pair_a = kInvalidBodyId;
  BodyId pair_b = kInvalidBodyId;
  std::uint32_t sub_a = 0;
  std::uint32_t sub_b = 0;
  std::uint64_t feature_id = 0;
  std::array<double, 3> normal{};
  std::array<double, 3> anchor_a{};
  std::array<double, 3> anchor_b{};
  double separation = 0.0;
  std::array<double, 3> world_anchor_a{};
  std::array<double, 3> world_anchor_b{};
  std::uint64_t surface_revision_a = 0;
  std::uint64_t surface_revision_b = 0;
};

struct PhysicsChunkState {
  std::uint32_t version = kPhysicsStateVersion;
  world::ChunkCoord coord{};
  std::vector<PhysicsBodyRecord> bodies;  // sorted by BodyId
  // Warm-start entries whose contact pair's first body homes
  // in this chunk, in solver cache order (sorted by key,
  // duplicate keys in original order).
  std::vector<WarmStartEntry> warm_entries;
  // Manifold persistence points for pairs homed in this
  // chunk, in solver persistent-point order.
  std::vector<PersistentPointRecord> persistent_points;
};

struct PhysicsStats {
  std::uint64_t steps_executed = 0;
  std::size_t bodies_registered = 0;
  std::size_t bodies_active = 0;
  std::size_t regions_active = 0;
  std::size_t regions_static_pending = 0;
  std::size_t shapes_registered = 0;
  std::size_t events_pending = 0;
  std::uint64_t bodies_migrated = 0;
  std::uint64_t chunk_states_captured = 0;
  std::uint64_t chunk_states_restored = 0;
  std::size_t bodies_multi_region = 0;  // declared AABB overlaps > 1 region
  std::uint64_t step_changes_applied = 0;
  std::uint64_t solver_settings_changes = 0;
  // Shape registry (WF-M5-002).
  std::size_t shapes_ready = 0;
  std::size_t shapes_cooking = 0;
  std::size_t shapes_failed = 0;
  std::size_t shapes_cancelled = 0;
  std::size_t shape_cache_entries = 0;
  std::uint64_t shape_cooks_started = 0;
  std::uint64_t shape_cooks_succeeded = 0;
  std::uint64_t shape_cooks_failed = 0;
  std::uint64_t shape_cooks_cancelled = 0;
  std::uint64_t shape_dedup_hits = 0;
  std::uint64_t shape_cache_hits = 0;
  std::size_t shape_cooked_bytes = 0;
  // Broadphase (WF-M5-003).
  std::uint64_t broadphase_generation = 0;
  std::uint64_t broadphase_pairs_raw = 0;
  std::uint64_t broadphase_pairs_eligible = 0;
  std::uint64_t broadphase_pairs_emitted = 0;
  std::uint64_t broadphase_false_positives = 0;
  std::uint64_t broadphase_peak_pairs = 0;
  std::uint64_t broadphase_capacity_failures = 0;
  std::uint64_t broadphase_generation_failures = 0;
  std::size_t broadphase_regions = 0;
  std::size_t broadphase_memory_bytes = 0;
  double broadphase_build_ms = 0.0;
  double broadphase_update_ms = 0.0;
  double broadphase_generate_ms = 0.0;
  double broadphase_query_ms = 0.0;
  std::uint64_t broadphase_query_count = 0;
  std::uint32_t broadphase_workers = 0;
  // (Shape, orientation) extents cache (TD-M5-002-02).
  std::size_t extents_cache_size = 0;
  std::uint64_t extents_cache_hits = 0;
  std::uint64_t extents_cache_misses = 0;
  std::uint64_t extents_cache_evictions = 0;
  // Narrowphase (WF-M5-004).
  std::uint64_t narrowphase_generation = 0;
  std::uint64_t narrowphase_pairs = 0;
  std::uint64_t narrowphase_contacts = 0;
  std::uint64_t narrowphase_no_contacts = 0;
  std::uint64_t narrowphase_filtered = 0;
  std::uint64_t narrowphase_failures = 0;
  std::uint64_t narrowphase_generation_failures = 0;
  std::size_t contact_manifolds = 0;
  std::uint64_t contact_points = 0;
  std::uint64_t contacts_invalidated = 0;
  std::uint64_t manifolds_invalidated = 0;
  double narrowphase_ms = 0.0;
  // Solver (WF-M5-005): last-step stage timing + cumulative counters.
  double solver_velocity_ms = 0.0;
  double solver_position_ms = 0.0;
  double manifold_build_ms = 0.0;
  double integration_ms = 0.0;
  std::size_t solver_islands = 0;
  std::size_t bodies_sleeping = 0;
  std::size_t dormant_points_skipped = 0;
  std::uint64_t solver_velocity_clamps = 0;
  std::uint64_t solver_wakes = 0;
  std::uint64_t solver_sleeps = 0;
  std::uint64_t teleport_commits_applied = 0;
  std::uint64_t teleport_commits_dropped = 0;
  // WEFT BODY (WF-M5-006).
  std::size_t characters_attached = 0;
  std::uint64_t character_contacts = 0;
  std::uint64_t character_pushes = 0;
  std::uint64_t character_query_failures = 0;
  std::uint64_t character_depenetration_failures = 0;
  std::uint64_t character_teleports = 0;  // E-006: commits applied to characters
  double character_phase_ms = 0.0;
  // Region lifecycle (WF-M5-007 P1).
  std::uint64_t bodies_unloaded_destroyed = 0;  // non-persistent, by unload
  std::uint64_t region_unload_blocks = 0;       // aborted unloads (all reasons)
  std::uint64_t region_capture_failures = 0;
  std::uint64_t region_restore_failures = 0;
  std::uint64_t region_static_failures = 0;     // derivation/cook/registration
  std::size_t terrain_bodies_active = 0;        // derived terrain bodies live
  // Region budget / quiescence / rebase (WF-M5-007 P3; 009 inputs).
  std::size_t regions_present = 0;       // region objects existing now
  std::size_t regions_quiescent = 0;     // of those, quiescent now
  std::size_t regions_collidable = 0;    // of those, static_ready now
  std::uint64_t region_budget_deferrals = 0;    // admission/restore deferrals
  std::uint64_t body_budget_rejections = 0;     // register_body CapacityExceeded
  std::uint64_t region_quiescent_entries = 0;
  std::uint64_t region_quiescent_wakes = 0;
  std::uint64_t region_y_rebases = 0;
  double region_last_sync_ms = 0.0;      // wall time of last sync_regions
  std::size_t region_budget_max_active = 0;  // configured caps (0 = unbounded)
  std::size_t region_budget_max_bodies_total = 0;
  std::size_t region_budget_max_bodies_per_region = 0;
  // Persistence (WF-M5-008 P2; 009 inputs).
  std::uint64_t physics_saves = 0;
  std::uint64_t physics_loads = 0;
  std::uint64_t physics_bytes_written = 0;
  std::uint64_t physics_bytes_read = 0;
  std::size_t physics_dirty_chunks = 0;      // chunks with unsaved physics state
  std::size_t captured_store_entries = 0;    // retained captured chunk states
  std::size_t captured_store_bodies = 0;     // bodies across retained states
  std::uint64_t physics_chunks_dropped = 0;  // partial-recovery drops (cumulative)
  std::uint64_t physics_descriptor_bytes = 0;  // last save's descriptor table size
};

}  // namespace wf::physics
