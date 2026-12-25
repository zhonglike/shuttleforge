#pragma once

// WEFTFORGE TD-M5-002-02 re-review support: exact heightfield
// world-AABB computation via tiled branch-and-bound, compared
// against the WF-M5-002 full vertex scan in shape_world_bounds.
//
// Method: the cooked grid is split into 16x16 tiles; each tile
// stores its local AABB (exact over its vertices). For a query
// orientation, the world-space bound of a tile is the AABB of its
// 8 transformed local-AABB corners (a valid upper bound on every
// vertex in the tile). Per axis, tiles are visited in descending
// bound order and their vertices scanned exactly until the next
// tile's bound can no longer beat the current best; the result is
// therefore exact, identical to the full scan, while typically
// scanning a small fraction of vertices. A conservative-only
// variant (transformed tile AABBs without the exact vertex pass)
// is NOT acceptable for the registration cross-check because it
// overestimates extents; this prototype always finishes with
// exact vertex values.
//
// Operates on the cooked shape (post-scale grid), mirroring the
// production scan's vertex formula exactly:
//   local = (x * cell_size, heights[z * nx + x], z * cell_size_z)
// Compiled only into bench and tests. Production adoption is a
// WF-M5-003 design-review decision based on this data.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

#include "weftforge/physics/collision_shape.h"

namespace wf::physics::bench {

struct Rotation3 {
  double m[3][3];
};

inline Rotation3 rotation_from_quat(const Quat& q) {
  const double x = q.x, y = q.y, z = q.z, w = q.w;
  Rotation3 r;
  r.m[0][0] = 1.0 - 2.0 * (y * y + z * z);
  r.m[0][1] = 2.0 * (x * y - z * w);
  r.m[0][2] = 2.0 * (x * z + y * w);
  r.m[1][0] = 2.0 * (x * y + z * w);
  r.m[1][1] = 1.0 - 2.0 * (x * x + z * z);
  r.m[1][2] = 2.0 * (y * z - x * w);
  r.m[2][0] = 2.0 * (x * z - y * w);
  r.m[2][1] = 2.0 * (y * z + x * w);
  r.m[2][2] = 1.0 - 2.0 * (x * x + y * y);
  return r;
}

struct DVec {
  double x = 0.0, y = 0.0, z = 0.0;
};

inline DVec rotate_point(const Rotation3& r, double x, double y, double z) {
  return DVec{r.m[0][0] * x + r.m[0][1] * y + r.m[0][2] * z,
              r.m[1][0] * x + r.m[1][1] * y + r.m[1][2] * z,
              r.m[2][0] * x + r.m[2][1] * y + r.m[2][2] * z};
}

class HeightfieldTileBounds {
 public:
  static constexpr std::uint32_t kTileSize = 16;

  void build(const CookedShape& shape) {
    nx_ = shape.grid_nx;
    nz_ = shape.grid_nz;
    cell_x_ = shape.cell_size;
    cell_z_ = shape.cell_size_z;
    heights_ = shape.heights;
    tiles_.clear();
    const std::uint32_t tiles_x = (nx_ + kTileSize - 1) / kTileSize;
    const std::uint32_t tiles_z = (nz_ + kTileSize - 1) / kTileSize;
    tiles_.reserve(static_cast<std::size_t>(tiles_x) * tiles_z);
    for (std::uint32_t tz = 0; tz < tiles_z; ++tz) {
      for (std::uint32_t tx = 0; tx < tiles_x; ++tx) {
        Tile tile;
        tile.gx0 = tx * kTileSize;
        tile.gz0 = tz * kTileSize;
        tile.gx1 = std::min(nx_, tile.gx0 + kTileSize);
        tile.gz1 = std::min(nz_, tile.gz0 + kTileSize);
        tile.local_min = DVec{std::numeric_limits<double>::max(),
                              std::numeric_limits<double>::max(),
                              std::numeric_limits<double>::max()};
        tile.local_max = DVec{-std::numeric_limits<double>::max(),
                              -std::numeric_limits<double>::max(),
                              -std::numeric_limits<double>::max()};
        for (std::uint32_t gz = tile.gz0; gz < tile.gz1; ++gz) {
          for (std::uint32_t gx = tile.gx0; gx < tile.gx1; ++gx) {
            const DVec v = vertex(gx, gz);
            tile.local_min.x = std::min(tile.local_min.x, v.x);
            tile.local_min.y = std::min(tile.local_min.y, v.y);
            tile.local_min.z = std::min(tile.local_min.z, v.z);
            tile.local_max.x = std::max(tile.local_max.x, v.x);
            tile.local_max.y = std::max(tile.local_max.y, v.y);
            tile.local_max.z = std::max(tile.local_max.z, v.z);
          }
        }
        tiles_.push_back(tile);
      }
    }
  }

  // Exact world bounds, identical to shape_world_bounds' scan.
  ShapeBounds bounds(const Vec3& position, const Quat& orientation) const {
    const Rotation3 rotation = rotation_from_quat(orientation);
    struct TileBound {
      std::size_t tile = 0;
      DVec min;
      DVec max;
    };
    std::vector<TileBound> bounds;
    bounds.reserve(tiles_.size());
    for (std::size_t i = 0; i < tiles_.size(); ++i) {
      TileBound bound;
      bound.tile = i;
      bound.min = DVec{std::numeric_limits<double>::max(), std::numeric_limits<double>::max(),
                       std::numeric_limits<double>::max()};
      bound.max = DVec{-std::numeric_limits<double>::max(), -std::numeric_limits<double>::max(),
                       -std::numeric_limits<double>::max()};
      for (int corner = 0; corner < 8; ++corner) {
        const double x = (corner & 1) ? tiles_[i].local_max.x : tiles_[i].local_min.x;
        const double y = (corner & 2) ? tiles_[i].local_max.y : tiles_[i].local_min.y;
        const double z = (corner & 4) ? tiles_[i].local_max.z : tiles_[i].local_min.z;
        const DVec w = rotate_point(rotation, x, y, z);
        bound.min.x = std::min(bound.min.x, w.x);
        bound.min.y = std::min(bound.min.y, w.y);
        bound.min.z = std::min(bound.min.z, w.z);
        bound.max.x = std::max(bound.max.x, w.x);
        bound.max.y = std::max(bound.max.y, w.y);
        bound.max.z = std::max(bound.max.z, w.z);
      }
      bounds.push_back(bound);
    }
    DVec result_min{std::numeric_limits<double>::max(), std::numeric_limits<double>::max(),
                    std::numeric_limits<double>::max()};
    DVec result_max{-std::numeric_limits<double>::max(), -std::numeric_limits<double>::max(),
                    -std::numeric_limits<double>::max()};
    vertices_scanned_ = 0;
    tiles_scanned_ = 0;
    // Six extrema searches with branch-and-bound. The epsilon
    // guard keeps the bound valid under rounding of tile corners;
    // it only ever causes one extra tile scan, never a missed
    // vertex.
    constexpr double kEpsilon = 1e-6;
    auto component = [](const DVec& v, int axis) {
      return axis == 0 ? v.x : (axis == 1 ? v.y : v.z);
    };
    for (int axis = 0; axis < 3; ++axis) {
      for (int sign = 0; sign < 2; ++sign) {
        std::vector<const TileBound*> order;
        order.reserve(bounds.size());
        for (const TileBound& bound : bounds) order.push_back(&bound);
        auto bound_value = [&](const TileBound& bound) {
          return component(sign == 0 ? bound.max : bound.min, axis);
        };
        std::sort(order.begin(), order.end(), [&](const TileBound* a, const TileBound* b) {
          return sign == 0 ? bound_value(*a) > bound_value(*b)
                           : bound_value(*a) < bound_value(*b);
        });
        double best = sign == 0 ? -std::numeric_limits<double>::max()
                                : std::numeric_limits<double>::max();
        for (const TileBound* bound : order) {
          const double limit = bound_value(*bound);
          if (sign == 0 && limit + kEpsilon <= best) break;
          if (sign == 1 && limit - kEpsilon >= best) break;
          ++tiles_scanned_;
          const Tile& tile = tiles_[bound->tile];
          for (std::uint32_t gz = tile.gz0; gz < tile.gz1; ++gz) {
            for (std::uint32_t gx = tile.gx0; gx < tile.gx1; ++gx) {
              const DVec local = vertex(gx, gz);
              const DVec w = rotate_point(rotation, local.x, local.y, local.z);
              ++vertices_scanned_;
              const double value = component(w, axis);
              best = sign == 0 ? std::max(best, value) : std::min(best, value);
            }
          }
        }
        if (sign == 0) {
          if (axis == 0) result_max.x = best;
          if (axis == 1) result_max.y = best;
          if (axis == 2) result_max.z = best;
        } else {
          if (axis == 0) result_min.x = best;
          if (axis == 1) result_min.y = best;
          if (axis == 2) result_min.z = best;
        }
      }
    }
    ShapeBounds out;
    out.min = Vec3{static_cast<float>(result_min.x + position.x),
                   static_cast<float>(result_min.y + position.y),
                   static_cast<float>(result_min.z + position.z)};
    out.max = Vec3{static_cast<float>(result_max.x + position.x),
                   static_cast<float>(result_max.y + position.y),
                   static_cast<float>(result_max.z + position.z)};
    out.finite = true;
    return out;
  }

  std::size_t tile_count() const { return tiles_.size(); }
  std::size_t tile_memory_bytes() const { return tiles_.size() * sizeof(Tile); }
  std::uint64_t vertices_scanned() const { return vertices_scanned_; }
  std::uint64_t tiles_scanned() const { return tiles_scanned_; }
  std::uint64_t total_vertices() const {
    return static_cast<std::uint64_t>(nx_) * nz_;
  }

 private:
  struct Tile {
    std::uint32_t gx0 = 0, gz0 = 0, gx1 = 0, gz1 = 0;
    DVec local_min;
    DVec local_max;
  };

  DVec vertex(std::uint32_t gx, std::uint32_t gz) const {
    return DVec{static_cast<double>(gx) * cell_x_,
                heights_[static_cast<std::size_t>(gz) * nx_ + gx],
                static_cast<double>(gz) * cell_z_};
  }

  std::uint32_t nx_ = 0;
  std::uint32_t nz_ = 0;
  double cell_x_ = 0.0;
  double cell_z_ = 0.0;
  std::vector<float> heights_;
  std::vector<Tile> tiles_;
  mutable std::uint64_t vertices_scanned_ = 0;
  mutable std::uint64_t tiles_scanned_ = 0;
};

}  // namespace wf::physics::bench
