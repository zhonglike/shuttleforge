#include "weftforge/world/world_coord.h"

#include <algorithm>
#include <cmath>

namespace wf::world {

ChunkCoord chunk_of(const WorldPosition& position) {
  return ChunkCoord{static_cast<std::int32_t>(std::floor(position.x / kChunkSizeMeters)),
                    static_cast<std::int32_t>(std::floor(position.z / kChunkSizeMeters))};
}

WorldPosition chunk_origin(ChunkCoord coord) {
  return WorldPosition{coord.cx * kChunkSizeMeters, 0.0, coord.cz * kChunkSizeMeters};
}

WorldPosition chunk_center(ChunkCoord coord) {
  const WorldPosition origin = chunk_origin(coord);
  return WorldPosition{origin.x + kChunkSizeMeters * 0.5, 0.0,
                       origin.z + kChunkSizeMeters * 0.5};
}

WorldPosition local_in_chunk(const WorldPosition& position) {
  const WorldPosition origin = chunk_origin(chunk_of(position));
  return WorldPosition{position.x - origin.x, position.y, position.z - origin.z};
}

double chunk_rect_distance(ChunkCoord coord, const WorldPosition& position) {
  const double min_x = coord.cx * kChunkSizeMeters;
  const double max_x = min_x + kChunkSizeMeters;
  const double min_z = coord.cz * kChunkSizeMeters;
  const double max_z = min_z + kChunkSizeMeters;
  const double dx = std::max({min_x - position.x, 0.0, position.x - max_x});
  const double dz = std::max({min_z - position.z, 0.0, position.z - max_z});
  return std::sqrt(dx * dx + dz * dz);
}

std::int64_t candidate_units(double radius_meters) {
  if (!(radius_meters > 0.0)) {
    return 0;
  }
  return static_cast<std::int64_t>(std::ceil(radius_meters / kChunkSizeMeters));
}

double ground_distance(const WorldPosition& a, const WorldPosition& b) {
  const double dx = a.x - b.x;
  const double dz = a.z - b.z;
  return std::sqrt(dx * dx + dz * dz);
}

FloatingOrigin::FloatingOrigin(double rebase_threshold_meters)
    : threshold_(rebase_threshold_meters > 0.0 ? rebase_threshold_meters : 1000.0) {}

bool FloatingOrigin::set_focus(const WorldPosition& focus) {
  if (ground_distance(focus, origin_) <= threshold_) {
    return false;
  }
  const WorldPosition old_origin = origin_;
  origin_ = chunk_origin(chunk_of(focus));
  ++rebase_count_;
  if (callback_) {
    callback_(old_origin, origin_);
  }
  return true;
}

void FloatingOrigin::snap_to(const WorldPosition& position) {
  const WorldPosition target = chunk_origin(chunk_of(position));
  if (target == origin_) {
    return;
  }
  const WorldPosition old_origin = origin_;
  origin_ = target;
  ++rebase_count_;
  if (callback_) {
    callback_(old_origin, origin_);
  }
}

Vec3 FloatingOrigin::to_render(const WorldPosition& position) const {
  return Vec3{static_cast<float>(position.x - origin_.x),
              static_cast<float>(position.y - origin_.y),
              static_cast<float>(position.z - origin_.z)};
}

WorldPosition FloatingOrigin::to_world(const Vec3& render_position) const {
  return WorldPosition{origin_.x + render_position.x, origin_.y + render_position.y,
                       origin_.z + render_position.z};
}

}  // namespace wf::world
