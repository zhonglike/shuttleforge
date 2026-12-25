// WEFTFORGE editor: Debug Minimap model implementation
// (WF-EDITOR-001 Phase A). Read-only: this file only reads
// WorldPartition state through const accessors.

#include "weftforge/editor/minimap.h"

#include <algorithm>
#include <cmath>

namespace wf::editor {
namespace {

constexpr double kMinPixelsPerMeter = 1e-4;
constexpr double kMaxPixelsPerMeter = 4.0;

}  // namespace

MinimapColor chunk_state_color(world::ChunkState state) {
  switch (state) {
    case world::ChunkState::Loaded:
      return MinimapColor{0.20f, 0.75f, 0.30f, 1.0f};  // green
    case world::ChunkState::Loading:
      return MinimapColor{0.95f, 0.80f, 0.20f, 1.0f};  // yellow
    case world::ChunkState::Unloaded:
      return MinimapColor{0.16f, 0.18f, 0.22f, 1.0f};  // dark slate
    case world::ChunkState::Unloading:
      return MinimapColor{0.55f, 0.35f, 0.85f, 1.0f};  // purple
    case world::ChunkState::Failed:
      return MinimapColor{0.90f, 0.20f, 0.20f, 1.0f};  // red
  }
  return MinimapColor{};
}

const char* chunk_state_name(world::ChunkState state) {
  switch (state) {
    case world::ChunkState::Loaded:
      return "loaded";
    case world::ChunkState::Loading:
      return "loading";
    case world::ChunkState::Unloaded:
      return "unloaded";
    case world::ChunkState::Unloading:
      return "unloading";
    case world::ChunkState::Failed:
      return "failed";
  }
  return "unknown";
}

MinimapColor load_center_color(world::LoadCenterKind kind) {
  switch (kind) {
    case world::LoadCenterKind::Player:
      return MinimapColor{1.0f, 1.0f, 1.0f, 1.0f};
    case world::LoadCenterKind::Teammate:
      return MinimapColor{0.40f, 0.85f, 1.0f, 1.0f};
    case world::LoadCenterKind::Vehicle:
      return MinimapColor{1.0f, 0.60f, 0.20f, 1.0f};
    case world::LoadCenterKind::Camera:
      return MinimapColor{0.85f, 0.85f, 0.30f, 1.0f};
    case world::LoadCenterKind::Story:
      return MinimapColor{1.0f, 0.45f, 0.75f, 1.0f};
    case world::LoadCenterKind::AiUnit:
      return MinimapColor{0.55f, 1.0f, 0.60f, 1.0f};
    case world::LoadCenterKind::RemotePlayer:
      return MinimapColor{0.70f, 0.55f, 1.0f, 1.0f};
    case world::LoadCenterKind::Generic:
      return MinimapColor{0.75f, 0.75f, 0.80f, 1.0f};
  }
  return MinimapColor{};
}

void MinimapView::world_to_map(const world::WorldPosition& pos, float& out_x,
                               float& out_y) const {
  out_x = static_cast<float>((pos.x - center_x) * pixels_per_meter +
                             static_cast<double>(width_px) * 0.5);
  out_y = static_cast<float>((pos.z - center_z) * pixels_per_meter +
                             static_cast<double>(height_px) * 0.5);
}

world::WorldPosition MinimapView::map_to_world(float px, float py) const {
  world::WorldPosition pos;
  pos.x = center_x + (static_cast<double>(px) - static_cast<double>(width_px) * 0.5) /
                         pixels_per_meter;
  pos.y = 0.0;
  pos.z = center_z + (static_cast<double>(py) - static_cast<double>(height_px) * 0.5) /
                         pixels_per_meter;
  return pos;
}

void MinimapView::pan_pixels(float dx, float dy) {
  center_x -= static_cast<double>(dx) / pixels_per_meter;
  center_z -= static_cast<double>(dy) / pixels_per_meter;
}

void MinimapView::zoom_at(float px, float py, float factor) {
  if (!(factor > 0.0f) || !std::isfinite(factor)) return;
  const world::WorldPosition anchor = map_to_world(px, py);
  pixels_per_meter = std::clamp(pixels_per_meter * static_cast<double>(factor),
                                kMinPixelsPerMeter, kMaxPixelsPerMeter);
  // Re-center so the anchor world point returns to the same pixel.
  center_x = anchor.x -
             (static_cast<double>(px) - static_cast<double>(width_px) * 0.5) /
                 pixels_per_meter;
  center_z = anchor.z -
             (static_cast<double>(py) - static_cast<double>(height_px) * 0.5) /
                 pixels_per_meter;
}

void MinimapView::set_center(const world::WorldPosition& pos) {
  center_x = pos.x;
  center_z = pos.z;
}

void MinimapView::visible_chunk_range(world::ChunkCoord& min_coord,
                                      world::ChunkCoord& max_coord) const {
  const world::WorldPosition tl = map_to_world(0.0f, 0.0f);
  const world::WorldPosition br = map_to_world(width_px, height_px);
  min_coord = world::chunk_of(tl);
  max_coord = world::chunk_of(br);
}

std::vector<world::ChunkCoord> MinimapView::visible_chunks() const {
  world::ChunkCoord min_coord;
  world::ChunkCoord max_coord;
  visible_chunk_range(min_coord, max_coord);
  std::vector<world::ChunkCoord> out;
  for (std::int32_t cz = min_coord.cz; cz <= max_coord.cz; ++cz) {
    for (std::int32_t cx = min_coord.cx; cx <= max_coord.cx; ++cx) {
      out.push_back(world::ChunkCoord{cx, cz});
    }
  }
  return out;
}

void MinimapView::chunk_rect_px(world::ChunkCoord coord, float& x0, float& y0,
                                float& x1, float& y1) const {
  const world::WorldPosition origin = world::chunk_origin(coord);
  world_to_map(origin, x0, y0);
  world::WorldPosition far = origin;
  far.x += world::kChunkSizeMeters;
  far.z += world::kChunkSizeMeters;
  world_to_map(far, x1, y1);
}

MinimapColor minimap_player_color() {
  return MinimapColor{0.10f, 0.95f, 1.00f, 1.0f};  // cyan diamond
}

MinimapColor minimap_selected_color() {
  return MinimapColor{1.00f, 0.25f, 0.95f, 1.0f};  // magenta ring
}

MinimapSnapshot build_minimap_snapshot(const world::WorldPartition& partition,
                                       const MinimapView& view,
                                       const std::vector<MinimapActorRef>& actors) {
  MinimapSnapshot snapshot;
  const std::vector<world::ChunkCoord> coords = view.visible_chunks();
  snapshot.cells.reserve(coords.size());
  for (const world::ChunkCoord coord : coords) {
    const world::ChunkState state = partition.state(coord);
    snapshot.cells.push_back(MinimapCell{coord, state});
    switch (state) {
      case world::ChunkState::Loaded:
        ++snapshot.count_loaded;
        break;
      case world::ChunkState::Loading:
        ++snapshot.count_loading;
        break;
      case world::ChunkState::Unloaded:
        ++snapshot.count_unloaded;
        break;
      case world::ChunkState::Unloading:
        ++snapshot.count_unloading;
        break;
      case world::ChunkState::Failed:
        ++snapshot.count_failed;
        break;
    }
  }
  const world::PartitionStats stats = partition.stats();
  for (const world::LoadCenter& center : partition.load_centers()) {
    MinimapCenterMark mark;
    mark.id = center.id;
    mark.kind = center.kind;
    mark.position = center.position;
    mark.radius_m = center.radius_m;
    mark.enabled = center.enabled;
    for (const world::CenterStats& cs : stats.centers) {
      if (cs.center_id == center.id) {
        mark.demanded_chunks = cs.demanded_chunks;
        mark.loaded_chunks = cs.loaded_chunks;
        break;
      }
    }
    snapshot.centers.push_back(mark);
  }
  // Marker layer: live actor positions, read-only. Refs naming
  // the same (instance, actor) merge into one mark.
  for (const MinimapActorRef& ref : actors) {
    if (ref.instance == nullptr || !ref.actor.valid()) continue;
    const world::WorldObject* object = ref.instance->find_object(ref.actor);
    if (object == nullptr) continue;  // destroyed: no mark
    MinimapActorMark* existing = nullptr;
    for (MinimapActorMark& mark : snapshot.actors) {
      if (mark.actor == ref.actor &&
          mark.instance_salt == ref.instance->salt() &&
          mark.instance_name == ref.instance->world_name()) {
        existing = &mark;
        break;
      }
    }
    if (existing == nullptr) {
      MinimapActorMark mark;
      mark.actor = ref.actor;
      mark.instance_name = ref.instance->world_name();
      mark.instance_salt = ref.instance->salt();
      mark.position = object->position;
      snapshot.actors.push_back(mark);
      existing = &snapshot.actors.back();
    }
    existing->player = existing->player || ref.player;
    existing->selected = existing->selected || ref.selected;
    existing->position = object->position;
  }
  return snapshot;
}

}  // namespace wf::editor
