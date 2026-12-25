#pragma once

// WEFTFORGE editor: Debug Minimap model (WF-EDITOR-001 Phase A+B).
//
// Read-only by construction: the snapshot builder takes a const
// WorldPartition& and const WorldInstance actor references, and
// only reads streaming/actor state. Nothing in this module can
// mutate world state; click-to-teleport (Phase C) lives in
// minimap_teleport.h and goes through the TeleportService API,
// never a position write. A source audit
// (tools/check_minimap_readonly.py, CTest minimap_readonly_audit)
// enforces the same rule textually.
//
// Coordinates: world X/Z ground plane -> map pixels. Map +x is
// world +X (east), map +y (down) is world +Z (south), so north
// (-Z) is up. Chunk cells align exactly with the M4 500 m
// partition (chunk_of / chunk_origin semantics, floor for
// negatives).

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/world/partition.h"
#include "weftforge/world/world_instance.h"

namespace wf::editor {

struct MinimapColor {
  float r = 0.0f;
  float g = 0.0f;
  float b = 0.0f;
  float a = 1.0f;
  bool operator==(const MinimapColor& other) const {
    return r == other.r && g == other.g && b == other.b && a == other.a;
  }
};

// One distinct color per real ChunkState. Colors are chosen far
// apart so pixel-level tests can identify states unambiguously.
MinimapColor chunk_state_color(world::ChunkState state);
const char* chunk_state_name(world::ChunkState state);
MinimapColor load_center_color(world::LoadCenterKind kind);

// Affine world<->map transform (pure value type; all operations
// are deterministic and unit-tested).
struct MinimapView {
  double center_x = 0.0;          // world meters at canvas center
  double center_z = 0.0;
  double pixels_per_meter = 0.05; // 500 m chunk = 25 px by default
  float width_px = 0.0f;          // canvas size, set by the panel
  float height_px = 0.0f;

  void world_to_map(const world::WorldPosition& pos, float& out_x,
                    float& out_y) const;
  world::WorldPosition map_to_world(float px, float py) const;
  // Drag pan: content follows the cursor by (dx, dy) pixels.
  void pan_pixels(float dx, float dy);
  // Zoom around a canvas pixel: the world point under the pixel
  // stays under the pixel. Scale is clamped to [1e-4, 4] px/m.
  void zoom_at(float px, float py, float factor);
  void set_center(const world::WorldPosition& pos);

  // Inclusive chunk-coordinate range intersecting the canvas.
  void visible_chunk_range(world::ChunkCoord& min_coord,
                           world::ChunkCoord& max_coord) const;
  std::vector<world::ChunkCoord> visible_chunks() const;
  // Pixel rectangle of one chunk cell (may extend off-canvas).
  void chunk_rect_px(world::ChunkCoord coord, float& x0, float& y0, float& x1,
                      float& y1) const;
};

struct MinimapCell {
  world::ChunkCoord coord;
  world::ChunkState state = world::ChunkState::Unloaded;
};

struct MinimapCenterMark {
  std::uint64_t id = 0;
  world::LoadCenterKind kind = world::LoadCenterKind::Generic;
  world::WorldPosition position;
  double radius_m = 0.0;
  bool enabled = true;
  std::size_t demanded_chunks = 0;  // from PartitionStats::centers
  std::size_t loaded_chunks = 0;
};

// Actor marker layer (Phase B). A ref names one real Actor in one
// real WorldInstance; the snapshot reads its live position via
// find_object. Missing/destroyed actors produce no mark (the
// panel reports them missing). Player and selected are distinct
// view roles; one actor may carry both.
struct MinimapActorRef {
  const world::WorldInstance* instance = nullptr;
  world::WorldObjectId actor;
  bool player = false;
  bool selected = false;
};

struct MinimapActorMark {
  world::WorldObjectId actor;
  std::string instance_name;      // WorldInstance::world_name()
  std::uint64_t instance_salt = 0;  // WorldInstance::salt()
  world::WorldPosition position;  // live position at snapshot time
  bool player = false;
  bool selected = false;
};

// Marker colors, distinct from every chunk-state color so the
// marker layer is visually independent of the state layer.
MinimapColor minimap_player_color();
MinimapColor minimap_selected_color();

struct MinimapSnapshot {
  std::vector<MinimapCell> cells;  // visible range, row-major (cz, cx)
  std::vector<MinimapCenterMark> centers;
  std::vector<MinimapActorMark> actors;  // marker layer (Phase B)
  std::size_t count_loaded = 0;
  std::size_t count_loading = 0;
  std::size_t count_unloaded = 0;
  std::size_t count_unloading = 0;
  std::size_t count_failed = 0;
};

// Builds the render snapshot from real partition state. Every
// cell's state is partition.state(coord) verbatim — never inferred
// from distance (hard failure 9). Center marks come from
// load_centers() + per-center stats. Actor marks read live
// WorldInstance positions; refs naming the same actor merge into
// one mark with combined roles. Actor marks never alter cells.
MinimapSnapshot build_minimap_snapshot(const world::WorldPartition& partition,
                                       const MinimapView& view,
                                       const std::vector<MinimapActorRef>& actors = {});

}  // namespace wf::editor
