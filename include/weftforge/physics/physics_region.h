#pragma once

// WEFTFORGE physics: region origins, rebase math, pair ownership
// (WF-M5-001, ADR-0012 sections 2 and 5).
//
// One physics region per resident 500 m chunk column. Simulation
// arithmetic is float in region-local coordinates; world-boundary
// transforms are double. Region origins snap to the 500 m grid, so
// rebase translations are exact in double and small in float.

#include <cstddef>
#include <cstdint>
#include <vector>

#include "weftforge/core/math.h"
#include "weftforge/core/result.h"
#include "weftforge/physics/physics_types.h"
#include "weftforge/world/world_coord.h"

namespace wf::physics {

// Border margin: a region's broadphase covers its chunk plus this
// margin so cross-region pairs form before bodies cross (ADR-0012
// section 5). Bodies whose AABB exceeds the margin register in every
// region they overlap (WF-M5-003).
inline constexpr double kDefaultBorderMarginMeters = 8.0;

// Vertical rebase threshold: a region's Y anchor shifts when active
// bodies move farther than this from it (ADR-0012 section 2).
inline constexpr double kRegionRebaseThresholdMeters = 1000.0;

// --- Large-object rules (ADR-0012 section 5, ADR review) -------------
// The 8 m border margin covers ordinary bodies; it is not a universal
// guarantee. Every body declares its world AABB (BodyDesc
// collider_half_extents) and registers in every region that AABB
// overlaps, under ONE physical identity: integration happens only in
// the home region (chunk of the center), overlap regions hold
// broadphase presence only. Size limits keep that mechanism bounded:
//
// - Dynamic/Kinematic collider extent <= 250 m per axis (half a
//   chunk). A larger moving body would permanently span 2+ regions
//   per axis, multiplying pair generation and defeating region-local
//   float precision; vehicles and buildings compose from multiple
//   bodies/constraints instead. Spans at most 2x2 = 4 regions.
// - Static collider extent <= 2000 m per axis (terrain-scale statics
//   are the dedicated large-object path; they never integrate).
//   Spans at most 5x5 = 25 regions.
// - Cross-region interaction range <= 500 m: pairs form only from
//   AABB overlap, and constraint endpoints farther apart than one
//   chunk are rejected at creation (WF-M5-005) because residency
//   cannot guarantee both endpoints' regions.
//
// Oversize declarations fail with a named InvalidArgument at
// registration/restore; nothing is silently clamped or substituted.
inline constexpr double kMaxDynamicColliderExtentMeters = 250.0;
inline constexpr double kMaxStaticColliderExtentMeters = 2000.0;
inline constexpr double kMaxCrossRegionInteractionMeters = 500.0;
inline constexpr std::size_t kMaxRegisteredRegionsPerBody = 25;

// Validates declared collider half extents for a body type: finite,
// non-negative, within the extent limit above.
Status validate_collider_extents(BodyType type, const Vec3& half_extents);

// Regions overlapped by a world AABB (position +/- half extents,
// X/Z columns; Y does not affect chunk columns), sorted ascending.
// Always contains chunk_of(position). Orientation-aware bounds from
// cooked geometry replace the declared AABB in WF-M5-002/003; the
// registration contract (unique identity, home-region integration)
// does not change.
std::vector<world::ChunkCoord> regions_overlapped_by(const world::WorldPosition& position,
                                                     const Vec3& half_extents);

enum class RegionState {
  StaticPending,  // resident; static collision not yet ready (or a
                  // captured-state restore is still pending) — homed
                  // dynamics stay dormant, never simulated against
                  // unfinished statics (WF-M5-007 P1)
  Active,         // collidable: statics ready, restore complete
  Quiescent,      // collidable scheduling/observability state
                  // (WF-M5-007 P3; never changes simulation results)
  Unloading,      // transient inside one unload transaction
                  // (capture -> disposition -> destroy); never a
                  // resting state across steps (WF-M5-007 P1)
};

// --- Derived terrain body identity (WF-M5-007 P1, Q6) ------------------
// Terrain static bodies derived from chunk height grids carry a
// deterministic BodyId derived from the ChunkCoord: high = a
// reserved namespace salt, low = the two int32 coordinates biased
// by 2^31 and packed (cx in the high 32 bits, cz in the low 32).
// The packing is a bijection over all int32 coordinate pairs, so
// distinct chunks never collide and reactivation reproduces the
// identical ID. No hash is involved. The salt namespaces the IDs
// per world: hosts with a WorldInstance pass
// terrain_body_id_salt_for_world(instance.salt()) so terrain IDs
// differ across instances while staying distinct from ordinary
// salt||counter IDs (the top bit flip guarantees salt != world
// salt). PhysicsWorld rejects ordinary body registrations inside
// the reserved namespace, so a derived ID can never collide with
// a host-registered body in the same world.
inline constexpr std::uint64_t kDefaultTerrainBodyIdSalt =
    0x5746545445525241ull;  // "WFTTERRA"

inline std::uint64_t terrain_body_id_salt_for_world(std::uint64_t world_salt) {
  return world_salt ^ 0x8000000000000000ull;
}

// Derived terrain BodyId for `coord` under `salt` (salt must be
// nonzero; PhysicsWorld validates its configured salt at creation).
BodyId terrain_body_id(world::ChunkCoord coord, std::uint64_t salt);

// Inverse of the low-word packing: recovers the ChunkCoord from a
// derived terrain BodyId's low word. Returns false when `id` is
// not in the `salt` namespace.
bool terrain_body_coord(BodyId id, std::uint64_t salt, world::ChunkCoord& out);

// 500 m grid snap for a region Y anchor (floor semantics, matching
// chunk_of for negatives).
double snap_region_y_anchor(double y);

// Region origin for a chunk column: (cx*500, y_anchor, cz*500).
world::WorldPosition region_origin(world::ChunkCoord coord, double y_anchor);

// World (double) -> region-local (float). The subtraction happens in
// double; only the small local result is cast to float.
Vec3 to_region_local(const world::WorldPosition& world_position,
                     const world::WorldPosition& origin);

// Region-local (float) -> world (double).
world::WorldPosition to_world(const Vec3& local, const world::WorldPosition& origin);

// Deterministic cross-region pair ownership (ADR-0012 section 5):
// the pair is generated by the home region of the body with the
// smaller BodyId. Symmetric in argument order.
BodyId pair_owner_body(BodyId a, BodyId b);
world::ChunkCoord pair_owner_region(BodyId a, world::ChunkCoord home_a, BodyId b,
                                    world::ChunkCoord home_b);

class PhysicsRegion {
 public:
  PhysicsRegion(world::ChunkCoord coord, double y_anchor);

  world::ChunkCoord coord() const { return coord_; }
  const world::WorldPosition& origin() const { return origin_; }
  double y_anchor() const { return origin_.y; }
  RegionState state() const { return state_; }
  // Collidable states: Active and Quiescent both keep statics and
  // sleeping bodies in the published generation.
  bool static_ready() const {
    return state_ == RegionState::Active || state_ == RegionState::Quiescent;
  }

  // Static collision cooking finished (WF-M5-002/007 seam).
  void mark_static_ready() { state_ = RegionState::Active; }
  // Lifecycle transitions driven by PhysicsWorld (WF-M5-007 P1):
  // Unloading is entered at the start of an unload transaction and
  // either completes (region destroyed) or rolls back to the exact
  // previous state on a blocked unload.
  void mark_unloading() { state_ = RegionState::Unloading; }
  void restore_state(RegionState previous) { state_ = previous; }
  void mark_quiescent() { state_ = RegionState::Quiescent; }
  // Quiescent -> Active on a wake trigger (WF-M5-007 P3). Only
  // valid from Quiescent; other states are untouched.
  void mark_active() {
    if (state_ == RegionState::Quiescent) state_ = RegionState::Active;
  }

  // Shifts the Y anchor by an exact grid delta. Local coordinates of
  // resident bodies shift by the same delta; world transforms are
  // unchanged. Returns the applied delta.
  double rebase_y(double new_y_anchor);

  Vec3 to_local(const world::WorldPosition& world_position) const {
    return to_region_local(world_position, origin_);
  }
  world::WorldPosition to_world_position(const Vec3& local) const {
    return to_world(local, origin_);
  }

 private:
  world::ChunkCoord coord_;
  world::WorldPosition origin_;
  RegionState state_ = RegionState::StaticPending;
};

}  // namespace wf::physics
