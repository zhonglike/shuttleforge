#pragma once

// WEFTFORGE world: live world instance and object registry (WF-M4-001,
// ADR-0011).
//
// A WorldInstance is one running instance of a World: object registry
// with stable never-reused IDs, chunk index, dirty-chunk tracking for
// persistence, and spatial index queries (radius / chunk / ray-vs-grid
// traversal). Spatial queries are index operations, not collision
// detection (physics is M5). Instances are fully isolated.

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/world/time_system.h"
#include "weftforge/world/world_coord.h"

namespace wf::world {

// 128-bit stable world object identity: salt || counter, never reused
// within a world save lineage (the counter persists in saves).
struct WorldObjectId {
  std::uint64_t high = 0;  // per-world salt
  std::uint64_t low = 0;   // monotonic counter

  bool valid() const { return high != 0 || low != 0; }
  bool operator==(const WorldObjectId& other) const {
    return high == other.high && low == other.low;
  }
  bool operator!=(const WorldObjectId& other) const { return !(*this == other); }
  bool operator<(const WorldObjectId& other) const {
    return high != other.high ? high < other.high : low < other.low;
  }
  std::string to_string() const;  // 32 lowercase hex chars
  static bool from_string(const std::string& text, WorldObjectId& out);
};

struct WorldObjectIdHash {
  std::size_t operator()(const WorldObjectId& id) const noexcept {
    return static_cast<std::size_t>(id.high * 0x9E3779B97F4A7C15ull ^ id.low);
  }
};

constexpr WorldObjectId kInvalidWorldObjectId{0, 0};

// Runtime state flags (bitmask). Bits are engine-defined; game code
// uses the key/value state map for its own data.
enum WorldObjectFlags : std::uint32_t {
  kObjectNone = 0,
  kObjectPersistent = 1u << 0,  // included in world saves
  kObjectStatic = 1u << 1,      // never moves (index hint)
};

struct WorldObject {
  WorldObjectId id;
  WorldPosition position;
  std::uint32_t flags = kObjectPersistent;
  // Generic runtime state (switches, container contents, quest flags).
  // Versioned for M5 physics-state extension (ADR-0011 seam).
  std::map<std::string, std::string> state;
};

class WorldInstance {
 public:
  // Creates a running instance. The salt derives deterministically
  // from (seed, instance ordinal) so tests and replays reproduce IDs.
  static std::unique_ptr<WorldInstance> create(std::string world_name, std::uint64_t seed,
                                               std::uint64_t instance_ordinal = 0);

  // Creates an instance with an explicit identity lineage (save
  // loading): the salt and ID counter come from the save header so
  // restored IDs stay unique and new IDs never reuse old ones.
  static std::unique_ptr<WorldInstance> create_restored(std::string world_name,
                                                        std::uint64_t seed,
                                                        std::uint64_t salt,
                                                        std::uint64_t next_id_counter);

  ~WorldInstance();
  WorldInstance(const WorldInstance&) = delete;
  WorldInstance& operator=(const WorldInstance&) = delete;

  const std::string& world_name() const { return world_name_; }
  std::uint64_t seed() const { return seed_; }
  std::uint64_t salt() const { return salt_; }
  std::uint64_t next_id_counter() const { return next_counter_; }
  bool loaded() const { return loaded_; }

  // Releases all objects and residency. Later operations fail with
  // ShutDown instead of touching freed state.
  void unload();

  Result<WorldObjectId> create_object(const WorldPosition& position,
                                      std::uint32_t flags = kObjectPersistent);
  Status destroy_object(WorldObjectId id);
  const WorldObject* find_object(WorldObjectId id) const;
  Status set_position(WorldObjectId id, const WorldPosition& position);
  Status set_state(WorldObjectId id, const std::string& key, const std::string& value);
  Result<std::string> get_state(WorldObjectId id, const std::string& key) const;

  // Restores an object with a known ID (save loading). Advances the
  // counter past the restored ID so it can never be reused.
  Status restore_object(const WorldObject& object);
  void set_next_id_counter(std::uint64_t counter) {
    if (counter > next_counter_) next_counter_ = counter;
  }

  std::size_t object_count() const { return objects_.size(); }
  // All objects, sorted by ID (deterministic for saves and tests).
  std::vector<const WorldObject*> all_objects() const;

  // --- Spatial index queries (not collision detection) -----------------
  std::vector<WorldObjectId> query_chunk(ChunkCoord coord) const;
  // Objects within ground-plane radius, sorted by distance then ID.
  std::vector<WorldObjectId> query_radius(const WorldPosition& center,
                                          double radius_meters) const;
  // Chunks crossed by a ground-plane ray (grid DDA), in traversal
  // order, up to max_distance. A near-vertical ray yields its origin
  // chunk only.
  std::vector<ChunkCoord> ray_chunks(const WorldPosition& origin, double dir_x,
                                     double dir_z, double max_distance) const;

  // --- Dirty tracking (persistence) ------------------------------------
  bool chunk_dirty(ChunkCoord coord) const { return dirty_chunks_.count(coord) != 0; }
  std::vector<ChunkCoord> dirty_chunks() const;
  void clear_dirty(ChunkCoord coord) { dirty_chunks_.erase(coord); }
  void clear_all_dirty() { dirty_chunks_.clear(); }
  void mark_dirty(ChunkCoord coord) { dirty_chunks_.insert(coord); }

  FloatingOrigin& floating_origin() { return floating_origin_; }
  const FloatingOrigin& floating_origin() const { return floating_origin_; }

  // World time belongs to the instance (WEFT TIME, WF-M4-002).
  TimeSystem& time() { return time_; }
  const TimeSystem& time() const { return time_; }

 private:
  WorldInstance(std::string world_name, std::uint64_t seed, std::uint64_t salt);

  Status require_loaded() const;
  void index_add(const WorldObject& object);
  void index_remove(const WorldObject& object);

  std::string world_name_;
  std::uint64_t seed_ = 0;
  std::uint64_t salt_ = 0;
  std::uint64_t next_counter_ = 1;
  bool loaded_ = true;
  std::unordered_map<WorldObjectId, WorldObject, WorldObjectIdHash> objects_;
  std::unordered_map<ChunkCoord, std::vector<WorldObjectId>, ChunkCoordHash> chunk_index_;
  std::unordered_set<ChunkCoord, ChunkCoordHash> dirty_chunks_;
  FloatingOrigin floating_origin_;
  TimeSystem time_;
};

}  // namespace wf::world
