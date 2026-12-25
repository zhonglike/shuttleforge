#pragma once

// WEFTFORGE physics: debug-visualization data buffers
// (WF-M5-009 P2; ADR-0012 s.12 — the physics layer exposes
// shapes/AABBs/contacts/island coloring as plain data; rendering
// belongs to the editor/M6).
//
// A PhysicsDebugFrame is an immutable, self-contained snapshot of
// everything the editor debug view draws: contact points with
// normals, body world AABBs, island bounds with sleep state, and
// region bounds. It is built on demand OUTSIDE the step from
// already-published state (published manifolds, body records,
// island readout); building a frame never runs collision or
// solve work and never writes physics state. Frames carry value
// copies only (BodyIds are values, positions are copies), so a
// frame stays valid after bodies or the world are destroyed —
// staleness is handled by the consumer's world-token binding,
// never by dangling references.
//
// Every collection is capacity-bounded by DebugFrameCaps; when a
// cap binds, the frame reports the true total and sets the
// matching truncated flag (named truncation, never silent
// partial data presented as complete).

#include <cstddef>
#include <cstdint>
#include <vector>

#include "weftforge/physics/physics_types.h"
#include "weftforge/world/world_coord.h"

namespace wf::physics {

struct DebugFrameCaps {
  std::size_t max_contact_points = 4096;
  std::size_t max_bodies = 8192;
  std::size_t max_islands = 1024;
  std::size_t max_regions = 1024;
};

struct DebugContactPoint {
  world::WorldPosition position;
  Vec3 normal{};  // unit, A -> B
  float penetration_depth = 0.0f;
  BodyId body_a = kInvalidBodyId;
  BodyId body_b = kInvalidBodyId;
};

struct DebugBody {
  BodyId id = kInvalidBodyId;
  BodyType type = BodyType::Dynamic;
  world::WorldPosition position;
  world::WorldPosition aabb_min;
  world::WorldPosition aabb_max;
  bool sleeping = false;
  bool active = false;  // home region collidable
  std::int32_t island_index = -1;  // -1 = no island (non-dynamic/no solve yet)
  bool island_sleeping = false;
};

struct DebugIsland {
  std::uint32_t island_index = 0;
  std::size_t member_count = 0;
  bool sleeping = false;
  world::WorldPosition aabb_min;  // union of member body AABBs
  world::WorldPosition aabb_max;
};

struct DebugRegion {
  world::ChunkCoord coord{};
  int state = 0;  // RegionState ordinal
  world::WorldPosition origin;  // chunk_origin(coord), y = region anchor
  double size_m = 500.0;
  std::uint32_t bodies_homed = 0;
};

struct PhysicsDebugFrame {
  std::uint64_t step_index = 0;
  std::vector<DebugContactPoint> contacts;
  std::vector<DebugBody> bodies;
  std::vector<DebugIsland> islands;
  std::vector<DebugRegion> regions;
  // True totals before caps; truncated flags name every cap that
  // bound so consumers can label partial data honestly.
  std::size_t total_contact_points = 0;
  std::size_t total_bodies = 0;
  std::size_t total_islands = 0;
  std::size_t total_regions = 0;
  bool contacts_truncated = false;
  bool bodies_truncated = false;
  bool islands_truncated = false;
  bool regions_truncated = false;
  // FNV-1a over counts + quantized positions, computed at build
  // time. Consumers (and race tests) recompute it to prove a
  // frame was read whole, never torn.
  std::uint64_t checksum = 0;
  // Build cost (reporting only; never fed back into simulation).
  double build_ms = 0.0;

  bool any_truncated() const {
    return contacts_truncated || bodies_truncated || islands_truncated || regions_truncated;
  }
};

// Recomputes the frame checksum from its contents. A frame whose
// stored checksum differs was mutated or torn in transit.
std::uint64_t physics_debug_frame_checksum(const PhysicsDebugFrame& frame);

// World-space AABB half extents of a body with declared local
// half extents under `orientation` (|R| * he). Exposed for
// independent test recomputation.
Vec3 debug_world_half_extents(const Vec3& local_half_extents, const Quat& orientation);

}  // namespace wf::physics
