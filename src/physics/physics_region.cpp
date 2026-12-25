// WEFTFORGE physics: region origins and rebase math (WF-M5-001).

#include "weftforge/physics/physics_region.h"

#include <cmath>
#include <string>

namespace wf::physics {

Status validate_collider_extents(BodyType type, const Vec3& half_extents) {
  const float components[3] = {half_extents.x, half_extents.y, half_extents.z};
  for (float component : components) {
    if (!std::isfinite(component) || component < 0.0f) {
      return make_error(ErrorCode::InvalidArgument,
                        "collider half extents must be finite and >= 0");
    }
  }
  const double extent = 2.0 * static_cast<double>(
                                  std::max(components[0], std::max(components[1], components[2])));
  const double limit = type == BodyType::Static ? kMaxStaticColliderExtentMeters
                                                : kMaxDynamicColliderExtentMeters;
  if (extent > limit) {
    return make_error(
        ErrorCode::InvalidArgument,
        "collider extent " + std::to_string(extent) + " m exceeds the " +
            std::to_string(limit) +
            " m limit for this body type; compose the object from multiple bodies "
            "or use static large-object registration (ADR-0012 section 5)");
  }
  return ok_status();
}

std::vector<world::ChunkCoord> regions_overlapped_by(const world::WorldPosition& position,
                                                     const Vec3& half_extents) {
  const world::WorldPosition min_corner{position.x - half_extents.x, position.y,
                                        position.z - half_extents.z};
  const world::WorldPosition max_corner{position.x + half_extents.x, position.y,
                                        position.z + half_extents.z};
  const world::ChunkCoord lo = world::chunk_of(min_corner);
  const world::ChunkCoord hi = world::chunk_of(max_corner);
  std::vector<world::ChunkCoord> regions;
  for (std::int32_t cx = lo.cx; cx <= hi.cx; ++cx) {
    for (std::int32_t cz = lo.cz; cz <= hi.cz; ++cz) {
      regions.push_back(world::ChunkCoord{cx, cz});
    }
  }
  return regions;  // ascending ChunkCoord order (cx, then cz)
}

double snap_region_y_anchor(double y) {
  return std::floor(y / world::kChunkSizeMeters) * world::kChunkSizeMeters;
}

world::WorldPosition region_origin(world::ChunkCoord coord, double y_anchor) {
  return world::WorldPosition{static_cast<double>(coord.cx) * world::kChunkSizeMeters,
                              y_anchor,
                              static_cast<double>(coord.cz) * world::kChunkSizeMeters};
}

Vec3 to_region_local(const world::WorldPosition& world_position,
                     const world::WorldPosition& origin) {
  // Subtract in double first: at 100 km the double difference is
  // exact to ~1e-11 m, so the float cast only rounds the small
  // local result (ulp <= 6.1e-5 m within the rebase threshold).
  const world::WorldPosition delta = world_position - origin;
  return Vec3{static_cast<float>(delta.x), static_cast<float>(delta.y),
              static_cast<float>(delta.z)};
}

world::WorldPosition to_world(const Vec3& local, const world::WorldPosition& origin) {
  return world::WorldPosition{origin.x + static_cast<double>(local.x),
                              origin.y + static_cast<double>(local.y),
                              origin.z + static_cast<double>(local.z)};
}

BodyId terrain_body_id(world::ChunkCoord coord, std::uint64_t salt) {
  const std::uint64_t biased_cx =
      static_cast<std::uint64_t>(static_cast<std::uint32_t>(coord.cx) ^ 0x80000000u);
  const std::uint64_t biased_cz =
      static_cast<std::uint64_t>(static_cast<std::uint32_t>(coord.cz) ^ 0x80000000u);
  return BodyId{salt, (biased_cx << 32) | biased_cz};
}

bool terrain_body_coord(BodyId id, std::uint64_t salt, world::ChunkCoord& out) {
  if (id.high != salt) return false;
  const std::uint32_t biased_cx = static_cast<std::uint32_t>(id.low >> 32);
  const std::uint32_t biased_cz = static_cast<std::uint32_t>(id.low & 0xFFFFFFFFull);
  out.cx = static_cast<std::int32_t>(biased_cx ^ 0x80000000u);
  out.cz = static_cast<std::int32_t>(biased_cz ^ 0x80000000u);
  return true;
}

BodyId pair_owner_body(BodyId a, BodyId b) { return (b < a) ? b : a; }

world::ChunkCoord pair_owner_region(BodyId a, world::ChunkCoord home_a, BodyId b,
                                    world::ChunkCoord home_b) {
  return (b < a) ? home_b : home_a;
}

PhysicsRegion::PhysicsRegion(world::ChunkCoord coord, double y_anchor)
    : coord_(coord), origin_(region_origin(coord, snap_region_y_anchor(y_anchor))) {}

double PhysicsRegion::rebase_y(double new_y_anchor) {
  const double snapped = snap_region_y_anchor(new_y_anchor);
  const double delta = snapped - origin_.y;
  origin_.y = snapped;
  return delta;
}

}  // namespace wf::physics
