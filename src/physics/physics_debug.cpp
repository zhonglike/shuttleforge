// WEFTFORGE physics: debug-visualization data buffers
// (WF-M5-009 P2). See physics_debug.h for the contract.

#include "weftforge/physics/physics_debug.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <map>

#include "weftforge/physics/physics_world.h"

namespace wf::physics {

Vec3 debug_world_half_extents(const Vec3& local_half_extents, const Quat& orientation) {
  const Vec3 cx = orientation.rotate(Vec3{1.0f, 0.0f, 0.0f});
  const Vec3 cy = orientation.rotate(Vec3{0.0f, 1.0f, 0.0f});
  const Vec3 cz = orientation.rotate(Vec3{0.0f, 0.0f, 1.0f});
  Vec3 out;
  out.x = std::fabs(cx.x) * local_half_extents.x + std::fabs(cy.x) * local_half_extents.y +
          std::fabs(cz.x) * local_half_extents.z;
  out.y = std::fabs(cx.y) * local_half_extents.x + std::fabs(cy.y) * local_half_extents.y +
          std::fabs(cz.y) * local_half_extents.z;
  out.z = std::fabs(cx.z) * local_half_extents.x + std::fabs(cy.z) * local_half_extents.y +
          std::fabs(cz.z) * local_half_extents.z;
  return out;
}

namespace {

std::uint64_t fnv_mix(std::uint64_t hash, std::uint64_t value) {
  for (int i = 0; i < 8; ++i) {
    hash ^= (value >> (i * 8)) & 0xffu;
    hash *= 1099511628211ull;
  }
  return hash;
}

std::uint64_t quantize(double value) {
  // Millimeter quantization: stable across the value copies a
  // frame carries, sensitive to any torn/mutated coordinate.
  return static_cast<std::uint64_t>(std::llround(value * 1000.0));
}

void mix_position(std::uint64_t& hash, const world::WorldPosition& pos) {
  hash = fnv_mix(hash, quantize(pos.x));
  hash = fnv_mix(hash, quantize(pos.y));
  hash = fnv_mix(hash, quantize(pos.z));
}

}  // namespace

std::uint64_t physics_debug_frame_checksum(const PhysicsDebugFrame& frame) {
  std::uint64_t hash = 1469598103934665603ull;
  hash = fnv_mix(hash, frame.step_index);
  hash = fnv_mix(hash, frame.contacts.size());
  hash = fnv_mix(hash, frame.bodies.size());
  hash = fnv_mix(hash, frame.islands.size());
  hash = fnv_mix(hash, frame.regions.size());
  for (const DebugContactPoint& point : frame.contacts) {
    mix_position(hash, point.position);
    hash = fnv_mix(hash, point.body_a.high);
    hash = fnv_mix(hash, point.body_a.low);
    hash = fnv_mix(hash, point.body_b.high);
    hash = fnv_mix(hash, point.body_b.low);
  }
  for (const DebugBody& body : frame.bodies) {
    hash = fnv_mix(hash, body.id.high);
    hash = fnv_mix(hash, body.id.low);
    mix_position(hash, body.position);
    mix_position(hash, body.aabb_min);
    mix_position(hash, body.aabb_max);
    hash = fnv_mix(hash, body.sleeping ? 1u : 0u);
    hash = fnv_mix(hash, static_cast<std::uint64_t>(body.island_index + 1));
  }
  for (const DebugIsland& island : frame.islands) {
    hash = fnv_mix(hash, island.island_index);
    hash = fnv_mix(hash, island.member_count);
    mix_position(hash, island.aabb_min);
    mix_position(hash, island.aabb_max);
  }
  for (const DebugRegion& region : frame.regions) {
    hash = fnv_mix(hash, static_cast<std::uint64_t>(region.coord.cx + 4096));
    hash = fnv_mix(hash, static_cast<std::uint64_t>(region.coord.cz + 4096));
    hash = fnv_mix(hash, static_cast<std::uint64_t>(region.state));
  }
  return hash;
}

PhysicsDebugFrame PhysicsWorld::debug_frame(const DebugFrameCaps& caps) const {
  const auto started = std::chrono::steady_clock::now();
  PhysicsDebugFrame frame;
  frame.step_index = step_index_;

  // Contacts: the published manifold set (atomic shared_ptr read;
  // no new narrowphase work).
  const std::shared_ptr<const std::vector<ContactManifold>> manifolds = contact_manifolds();
  if (manifolds) {
    for (const ContactManifold& manifold : *manifolds) {
      frame.total_contact_points += manifold.points.size();
    }
    frame.contacts.reserve(std::min(caps.max_contact_points, frame.total_contact_points));
    for (const ContactManifold& manifold : *manifolds) {
      for (const ContactPoint& point : manifold.points) {
        if (frame.contacts.size() >= caps.max_contact_points) break;
        DebugContactPoint out;
        out.position = point.position;
        out.normal = point.normal;
        out.penetration_depth = point.penetration_depth;
        out.body_a = manifold.pair.a;
        out.body_b = manifold.pair.b;
        frame.contacts.push_back(out);
      }
    }
  }
  frame.contacts_truncated = frame.contacts.size() < frame.total_contact_points;

  // Bodies + islands. Island membership comes from the most
  // recent solve readout (body_island); island bounds are the
  // union of member AABBs.
  frame.total_bodies = bodies_.size();
  frame.bodies.reserve(std::min(caps.max_bodies, frame.total_bodies));
  std::map<std::uint32_t, DebugIsland> islands;
  std::map<world::ChunkCoord, std::size_t> homed_by_region;
  std::vector<BodyId> ids;
  ids.reserve(bodies_.size());
  for (const auto& [id, record] : bodies_) {
    (void)record;
    ids.push_back(id);
  }
  std::sort(ids.begin(), ids.end());
  for (BodyId id : ids) {
    const BodyRecord& record = bodies_.at(id);
    homed_by_region[world::chunk_of(record.desc.position)] += 1;
    DebugBody body;
    body.id = id;
    body.type = record.desc.type;
    body.position = record.desc.position;
    const Vec3 world_he =
        debug_world_half_extents(record.desc.collider_half_extents, record.desc.orientation);
    body.aabb_min = world::WorldPosition{body.position.x - world_he.x,
                                         body.position.y - world_he.y,
                                         body.position.z - world_he.z};
    body.aabb_max = world::WorldPosition{body.position.x + world_he.x,
                                         body.position.y + world_he.y,
                                         body.position.z + world_he.z};
    body.sleeping = record.desc.sleeping;
    {
      const auto region_it = regions_.find(world::chunk_of(body.position));
      body.active = region_it != regions_.end() && region_it->second.static_ready();
    }
    if (record.island_index >= 0) {
      body.island_index = record.island_index;
      body.island_sleeping = record.island_sleeping;
      DebugIsland& entry = islands[static_cast<std::uint32_t>(record.island_index)];
      if (entry.member_count == 0) {
        entry.island_index = static_cast<std::uint32_t>(record.island_index);
        entry.sleeping = record.island_sleeping;
        entry.aabb_min = body.aabb_min;
        entry.aabb_max = body.aabb_max;
      } else {
        entry.aabb_min.x = std::min(entry.aabb_min.x, body.aabb_min.x);
        entry.aabb_min.y = std::min(entry.aabb_min.y, body.aabb_min.y);
        entry.aabb_min.z = std::min(entry.aabb_min.z, body.aabb_min.z);
        entry.aabb_max.x = std::max(entry.aabb_max.x, body.aabb_max.x);
        entry.aabb_max.y = std::max(entry.aabb_max.y, body.aabb_max.y);
        entry.aabb_max.z = std::max(entry.aabb_max.z, body.aabb_max.z);
      }
      ++entry.member_count;
    }
    if (frame.bodies.size() < caps.max_bodies) {
      frame.bodies.push_back(body);
    }
  }
  frame.bodies_truncated = frame.bodies.size() < frame.total_bodies;
  frame.total_islands = islands.size();
  for (const auto& [index, island] : islands) {
    (void)index;
    if (frame.islands.size() >= caps.max_islands) break;
    frame.islands.push_back(island);
  }
  frame.islands_truncated = frame.islands.size() < frame.total_islands;

  // Regions: bounds from the 500 m partition grid + live state.
  frame.total_regions = regions_.size();
  for (const auto& [coord, region] : regions_) {
    if (frame.regions.size() >= caps.max_regions) break;
    DebugRegion out;
    out.coord = coord;
    out.state = static_cast<int>(region.state());
    out.origin = region.origin();
    out.size_m = world::kChunkSizeMeters;
    const auto homed = homed_by_region.find(coord);
    if (homed != homed_by_region.end()) {
      out.bodies_homed = static_cast<std::uint32_t>(homed->second);
    }
    frame.regions.push_back(out);
  }
  frame.regions_truncated = frame.regions.size() < frame.total_regions;

  frame.checksum = physics_debug_frame_checksum(frame);
  frame.build_ms =
      std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started)
          .count();
  return frame;
}

}  // namespace wf::physics
