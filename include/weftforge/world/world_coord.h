#pragma once

// WEFTFORGE world: coordinate system and floating origin (WF-M4-001,
// ADR-0011).
//
// Three spaces: world coordinates (double meters, Y-up), chunk
// coordinates (500 m x 500 m columns on the X/Z plane), and render
// coordinates (float meters relative to a floating origin). Loading
// distances are straight-line distances to the chunk rectangle.

#include <cstdint>
#include <functional>

#include "weftforge/core/math.h"

namespace wf::world {

// Standard world chunk edge length in meters (master directive).
inline constexpr double kChunkSizeMeters = 500.0;

struct WorldPosition {
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;

  bool operator==(const WorldPosition& other) const {
    return x == other.x && y == other.y && z == other.z;
  }
  WorldPosition operator+(const WorldPosition& other) const {
    return WorldPosition{x + other.x, y + other.y, z + other.z};
  }
  WorldPosition operator-(const WorldPosition& other) const {
    return WorldPosition{x - other.x, y - other.y, z - other.z};
  }
};

struct ChunkCoord {
  std::int32_t cx = 0;
  std::int32_t cz = 0;

  bool operator==(const ChunkCoord& other) const {
    return cx == other.cx && cz == other.cz;
  }
  bool operator!=(const ChunkCoord& other) const { return !(*this == other); }
  bool operator<(const ChunkCoord& other) const {
    return cx != other.cx ? cx < other.cx : cz < other.cz;
  }
};

struct ChunkCoordHash {
  std::size_t operator()(const ChunkCoord& coord) const noexcept {
    const std::uint64_t mixed =
        (static_cast<std::uint64_t>(static_cast<std::uint32_t>(coord.cx)) *
             0x9E3779B97F4A7C15ull) ^
        (static_cast<std::uint64_t>(static_cast<std::uint32_t>(coord.cz)) *
         0xC2B2AE3D27D4EB4Full);
    return static_cast<std::size_t>(mixed ^ (mixed >> 29));
  }
};

// Chunk containing a world position. Floor semantics: x = -1 m is chunk
// -1 (local offset 499 m), never truncation toward zero.
ChunkCoord chunk_of(const WorldPosition& position);

// World position of the chunk's minimum corner (y = 0).
WorldPosition chunk_origin(ChunkCoord coord);

// World position of the chunk center (y = 0).
WorldPosition chunk_center(ChunkCoord coord);

// Position inside its chunk: x/z in [0, 500), y unchanged.
WorldPosition local_in_chunk(const WorldPosition& position);

// Straight-line distance on the ground plane from a position to the
// chunk rectangle; 0 when the position is inside the chunk. This is
// the loading-decision distance (never a square-ring approximation).
double chunk_rect_distance(ChunkCoord coord, const WorldPosition& position);

// Candidate radius in chunk units for a load radius: N = ceil(R / 500).
// R <= 0 yields 0. Examples: 100 -> 1, 500 -> 1, 501 -> 2, 16000 -> 32.
std::int64_t candidate_units(double radius_meters);

// Euclidean distance on the ground plane (Y ignored).
double ground_distance(const WorldPosition& a, const WorldPosition& b);

// Floating origin: keeps render-space float coordinates small and
// precise at any world scale. The origin snaps to chunk boundaries;
// when the focus moves beyond the rebase threshold, the origin rebases
// and listeners are notified. World positions never change.
class FloatingOrigin {
 public:
  using RebaseCallback =
      std::function<void(const WorldPosition& old_origin, const WorldPosition& new_origin)>;

  explicit FloatingOrigin(double rebase_threshold_meters = 1000.0);

  const WorldPosition& origin() const { return origin_; }
  double rebase_threshold() const { return threshold_; }
  std::uint64_t rebase_count() const { return rebase_count_; }

  void set_rebase_callback(RebaseCallback callback) { callback_ = std::move(callback); }

  // Moves the focus; rebases when the focus is farther than the
  // threshold from the origin. Returns true when a rebase happened.
  bool set_focus(const WorldPosition& focus);

  // Forces the origin to the chunk origin of the given position.
  void snap_to(const WorldPosition& position);

  Vec3 to_render(const WorldPosition& position) const;
  WorldPosition to_world(const Vec3& render_position) const;

 private:
  WorldPosition origin_{};
  double threshold_;
  std::uint64_t rebase_count_ = 0;
  RebaseCallback callback_;
};

}  // namespace wf::world
