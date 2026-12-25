#include "weftforge/world/world_instance.h"

#include <algorithm>
#include <cmath>

namespace wf::world {

namespace {

char hex_digit(unsigned value) { return value < 10 ? static_cast<char>('0' + value)
                                                   : static_cast<char>('a' + value - 10); }

bool hex_value(char c, unsigned& out) {
  if (c >= '0' && c <= '9') {
    out = static_cast<unsigned>(c - '0');
    return true;
  }
  if (c >= 'a' && c <= 'f') {
    out = static_cast<unsigned>(c - 'a' + 10);
    return true;
  }
  return false;
}

std::uint64_t splitmix64(std::uint64_t x) {
  x += 0x9E3779B97F4A7C15ull;
  x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
  x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
  return x ^ (x >> 31);
}

}  // namespace

std::string WorldObjectId::to_string() const {
  std::string out;
  out.reserve(32);
  for (int shift = 60; shift >= 0; shift -= 4) {
    out.push_back(hex_digit(static_cast<unsigned>((high >> shift) & 0xFu)));
  }
  for (int shift = 60; shift >= 0; shift -= 4) {
    out.push_back(hex_digit(static_cast<unsigned>((low >> shift) & 0xFu)));
  }
  return out;
}

bool WorldObjectId::from_string(const std::string& text, WorldObjectId& out) {
  if (text.size() != 32) {
    return false;
  }
  std::uint64_t high = 0;
  std::uint64_t low = 0;
  for (std::size_t i = 0; i < 16; ++i) {
    unsigned value = 0;
    if (!hex_value(text[i], value)) return false;
    high = (high << 4) | value;
  }
  for (std::size_t i = 16; i < 32; ++i) {
    unsigned value = 0;
    if (!hex_value(text[i], value)) return false;
    low = (low << 4) | value;
  }
  out = WorldObjectId{high, low};
  return true;
}

WorldInstance::WorldInstance(std::string world_name, std::uint64_t seed, std::uint64_t salt)
    : world_name_(std::move(world_name)), seed_(seed), salt_(salt) {}

WorldInstance::~WorldInstance() = default;

std::unique_ptr<WorldInstance> WorldInstance::create(std::string world_name,
                                                     std::uint64_t seed,
                                                     std::uint64_t instance_ordinal) {
  const std::uint64_t salt = splitmix64(seed ^ (instance_ordinal * 0x9E3779B97F4A7C15ull));
  return std::unique_ptr<WorldInstance>(
      new WorldInstance(std::move(world_name), seed, salt == 0 ? 1 : salt));
}

std::unique_ptr<WorldInstance> WorldInstance::create_restored(std::string world_name,
                                                              std::uint64_t seed,
                                                              std::uint64_t salt,
                                                              std::uint64_t next_id_counter) {
  auto instance = std::unique_ptr<WorldInstance>(
      new WorldInstance(std::move(world_name), seed, salt == 0 ? 1 : salt));
  instance->next_counter_ = next_id_counter == 0 ? 1 : next_id_counter;
  return instance;
}

void WorldInstance::unload() {
  objects_.clear();
  chunk_index_.clear();
  dirty_chunks_.clear();
  loaded_ = false;
}

Status WorldInstance::require_loaded() const {
  if (!loaded_) {
    return make_error(ErrorCode::ShutDown, "world instance '" + world_name_ + "' is unloaded");
  }
  return ok_status();
}

void WorldInstance::index_add(const WorldObject& object) {
  chunk_index_[chunk_of(object.position)].push_back(object.id);
}

void WorldInstance::index_remove(const WorldObject& object) {
  const ChunkCoord coord = chunk_of(object.position);
  auto it = chunk_index_.find(coord);
  if (it == chunk_index_.end()) {
    return;
  }
  auto& ids = it->second;
  ids.erase(std::remove(ids.begin(), ids.end(), object.id), ids.end());
  if (ids.empty()) {
    chunk_index_.erase(it);
  }
}

Result<WorldObjectId> WorldInstance::create_object(const WorldPosition& position,
                                                   std::uint32_t flags) {
  if (Status status = require_loaded(); !status) {
    return status.error();
  }
  if (!std::isfinite(position.x) || !std::isfinite(position.y) || !std::isfinite(position.z)) {
    return make_error(ErrorCode::InvalidArgument, "object position must be finite");
  }
  WorldObject object;
  object.id = WorldObjectId{salt_, next_counter_++};
  object.position = position;
  object.flags = flags;
  const WorldObjectId id = object.id;
  objects_.emplace(id, object);
  index_add(object);
  dirty_chunks_.insert(chunk_of(position));
  return id;
}

Status WorldInstance::destroy_object(WorldObjectId id) {
  if (Status status = require_loaded(); !status) {
    return status;
  }
  auto it = objects_.find(id);
  if (it == objects_.end()) {
    return make_error(ErrorCode::NotFound, "world object " + id.to_string() + " not found");
  }
  index_remove(it->second);
  dirty_chunks_.insert(chunk_of(it->second.position));
  objects_.erase(it);
  return ok_status();
}

const WorldObject* WorldInstance::find_object(WorldObjectId id) const {
  auto it = objects_.find(id);
  return it == objects_.end() ? nullptr : &it->second;
}

Status WorldInstance::set_position(WorldObjectId id, const WorldPosition& position) {
  if (Status status = require_loaded(); !status) {
    return status;
  }
  if (!std::isfinite(position.x) || !std::isfinite(position.y) || !std::isfinite(position.z)) {
    return make_error(ErrorCode::InvalidArgument, "object position must be finite");
  }
  auto it = objects_.find(id);
  if (it == objects_.end()) {
    return make_error(ErrorCode::NotFound, "world object " + id.to_string() + " not found");
  }
  const ChunkCoord old_chunk = chunk_of(it->second.position);
  const ChunkCoord new_chunk = chunk_of(position);
  if (old_chunk != new_chunk) {
    index_remove(it->second);
    it->second.position = position;
    index_add(it->second);
    dirty_chunks_.insert(old_chunk);
  } else {
    it->second.position = position;
  }
  dirty_chunks_.insert(new_chunk);
  return ok_status();
}

Status WorldInstance::set_state(WorldObjectId id, const std::string& key,
                                const std::string& value) {
  if (Status status = require_loaded(); !status) {
    return status;
  }
  auto it = objects_.find(id);
  if (it == objects_.end()) {
    return make_error(ErrorCode::NotFound, "world object " + id.to_string() + " not found");
  }
  it->second.state[key] = value;
  dirty_chunks_.insert(chunk_of(it->second.position));
  return ok_status();
}

Result<std::string> WorldInstance::get_state(WorldObjectId id, const std::string& key) const {
  const WorldObject* object = find_object(id);
  if (object == nullptr) {
    return make_error(ErrorCode::NotFound, "world object " + id.to_string() + " not found");
  }
  auto it = object->state.find(key);
  if (it == object->state.end()) {
    return make_error(ErrorCode::NotFound,
                      "world object " + id.to_string() + " has no state key '" + key + "'");
  }
  return it->second;
}

Status WorldInstance::restore_object(const WorldObject& object) {
  if (Status status = require_loaded(); !status) {
    return status;
  }
  if (!object.id.valid()) {
    return make_error(ErrorCode::InvalidArgument, "restored object has invalid id");
  }
  if (objects_.count(object.id) != 0) {
    return make_error(ErrorCode::AlreadyExists,
                      "world object " + object.id.to_string() + " already exists");
  }
  objects_.emplace(object.id, object);
  index_add(object);
  if (object.id.high == salt_ && object.id.low >= next_counter_) {
    next_counter_ = object.id.low + 1;
  }
  return ok_status();
}

std::vector<const WorldObject*> WorldInstance::all_objects() const {
  std::vector<const WorldObject*> out;
  out.reserve(objects_.size());
  for (const auto& [id, object] : objects_) {
    (void)id;
    out.push_back(&object);
  }
  std::sort(out.begin(), out.end(),
            [](const WorldObject* a, const WorldObject* b) { return a->id < b->id; });
  return out;
}

std::vector<WorldObjectId> WorldInstance::query_chunk(ChunkCoord coord) const {
  auto it = chunk_index_.find(coord);
  if (it == chunk_index_.end()) {
    return {};
  }
  std::vector<WorldObjectId> out = it->second;
  std::sort(out.begin(), out.end());
  return out;
}

std::vector<WorldObjectId> WorldInstance::query_radius(const WorldPosition& center,
                                                       double radius_meters) const {
  std::vector<std::pair<double, WorldObjectId>> hits;
  if (radius_meters < 0.0) {
    return {};
  }
  const std::int64_t units = candidate_units(radius_meters);
  const ChunkCoord center_chunk = chunk_of(center);
  for (std::int64_t dz = -units; dz <= units; ++dz) {
    for (std::int64_t dx = -units; dx <= units; ++dx) {
      const ChunkCoord coord{static_cast<std::int32_t>(center_chunk.cx + dx),
                             static_cast<std::int32_t>(center_chunk.cz + dz)};
      if (chunk_rect_distance(coord, center) > radius_meters) {
        continue;
      }
      for (WorldObjectId id : query_chunk(coord)) {
        const WorldObject* object = find_object(id);
        const double distance = ground_distance(center, object->position);
        if (distance <= radius_meters) {
          hits.emplace_back(distance, id);
        }
      }
    }
  }
  std::sort(hits.begin(), hits.end(), [](const auto& a, const auto& b) {
    return a.first != b.first ? a.first < b.first : a.second < b.second;
  });
  std::vector<WorldObjectId> out;
  out.reserve(hits.size());
  for (const auto& hit : hits) {
    out.push_back(hit.second);
  }
  return out;
}

std::vector<ChunkCoord> WorldInstance::ray_chunks(const WorldPosition& origin, double dir_x,
                                                  double dir_z, double max_distance) const {
  std::vector<ChunkCoord> out;
  ChunkCoord current = chunk_of(origin);
  out.push_back(current);
  const double length = std::sqrt(dir_x * dir_x + dir_z * dir_z);
  if (length < 1e-12 || max_distance <= 0.0) {
    return out;
  }
  const double dx = dir_x / length;
  const double dz = dir_z / length;
  const int step_x = dx > 0.0 ? 1 : -1;
  const int step_z = dz > 0.0 ? 1 : -1;
  const double boundary_x =
      dx > 0.0 ? (current.cx + 1) * kChunkSizeMeters : current.cx * kChunkSizeMeters;
  const double boundary_z =
      dz > 0.0 ? (current.cz + 1) * kChunkSizeMeters : current.cz * kChunkSizeMeters;
  double t_max_x = std::abs(dx) > 1e-12 ? (boundary_x - origin.x) / dx : 1e300;
  double t_max_z = std::abs(dz) > 1e-12 ? (boundary_z - origin.z) / dz : 1e300;
  const double t_delta_x = std::abs(dx) > 1e-12 ? kChunkSizeMeters / std::abs(dx) : 1e300;
  const double t_delta_z = std::abs(dz) > 1e-12 ? kChunkSizeMeters / std::abs(dz) : 1e300;
  double travelled = 0.0;
  while (travelled < max_distance) {
    if (t_max_x < t_max_z) {
      travelled = t_max_x;
      if (travelled > max_distance) break;
      current.cx += step_x;
      t_max_x += t_delta_x;
    } else {
      travelled = t_max_z;
      if (travelled > max_distance) break;
      current.cz += step_z;
      t_max_z += t_delta_z;
    }
    out.push_back(current);
  }
  return out;
}

std::vector<ChunkCoord> WorldInstance::dirty_chunks() const {
  std::vector<ChunkCoord> out(dirty_chunks_.begin(), dirty_chunks_.end());
  std::sort(out.begin(), out.end());
  return out;
}

}  // namespace wf::world
