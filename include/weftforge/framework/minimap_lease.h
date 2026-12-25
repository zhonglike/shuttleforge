#pragma once

// WEFTFORGE framework: M7 minimap bake + world streaming
// interest lease (P6; Q9/Q10 adjudicated
// WF-M7-BATCH1-REVIEW-001).
//
// Q9: minimap has its own bake pipeline (sampler ->
// tiles); FAR HORIZON data is a low-zoom source only —
// requesting it above the low-zoom ceiling is a named
// rejection, never a silent quality drop.
// Q10: WorldStreamingInterestLease generalizes the
// teleport protection center: priority player > teleport
// > drone/vehicle > minimap prefetch; a teleport lease in
// committed-wait is non-preemptible; leases carry TTL
// (renewed while their dependency lives, released when it
// dies); budget eviction destroys lowest priority first;
// movement into unloaded chunks is speed-limited or held
// in safe hover, never allowed to cross unloaded world.

#include <cstdint>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "weftforge/core/result.h"

namespace wf::framework {

// --- Minimap bake (Q9) ---

enum class MinimapSource : std::uint32_t {
  Detailed = 0,    // real terrain/object sampling
  FarHorizon = 1,  // far-field reconstruction, low zoom only
};

struct MinimapSample {
  double height_m = 0.0;
  std::uint8_t r = 0, g = 0, b = 0;
};
using MinimapSampler =
    std::function<MinimapSample(double world_x, double world_z)>;

struct MinimapTile {
  int tile_x = 0, tile_z = 0;
  int zoom = 0;  // 0 = farthest; higher = closer
  MinimapSource source = MinimapSource::Detailed;
  int resolution = 0;  // samples per side
  std::vector<std::uint8_t> rgb;  // resolution^2 * 3
  double min_height_m = 0.0, max_height_m = 0.0;
  std::uint64_t content_hash = 0;
};

class MinimapBaker {
 public:
  // Tile world size at zoom 0; halves per zoom level.
  static constexpr double kBaseTileSizeM = 8192.0;
  static constexpr int kFarHorizonMaxZoom = 2;
  static double tile_size_m(int zoom);
  // Bake one tile. FarHorizon above kFarHorizonMaxZoom:
  // named rejection. Deterministic for a deterministic
  // sampler.
  Result<MinimapTile> bake_tile(const MinimapSampler& sampler, int tile_x,
                                int tile_z, int zoom, int resolution,
                                MinimapSource source) const;
};

// --- Interest lease (Q10) ---

enum class LeaseKind : std::uint32_t {
  Player = 0,           // highest priority
  Teleport = 1,
  DroneVehicle = 2,
  MinimapPrefetch = 3,  // lowest
};
int lease_priority(LeaseKind kind);  // lower = higher priority

enum class LeaseState : std::uint32_t {
  Active = 0,
  CommittedWait = 1,  // teleport committed, awaiting load; non-preemptible
  Evicted = 2,
  Released = 3,
  Expired = 4,
};

struct ChunkKey {
  std::int64_t cx = 0, cz = 0;  // 500 m chunks (partition caliber)
  bool operator<(const ChunkKey& o) const {
    return cx != o.cx ? cx < o.cx : cz < o.cz;
  }
  bool operator==(const ChunkKey& o) const {
    return cx == o.cx && cz == o.cz;
  }
};
ChunkKey chunk_of(double world_x, double world_z);

struct LeaseRequest {
  LeaseKind kind = LeaseKind::Player;
  std::string owner;         // dependency identity
  double center_x = 0.0, center_z = 0.0;
  double radius_m = 1500.0;  // demand radius
  double ttl_seconds = 30.0;
};

struct LeaseInfo {
  std::uint64_t id = 0;
  LeaseKind kind = LeaseKind::Player;
  std::string owner;
  LeaseState state = LeaseState::Active;
  double remaining_ttl_s = 0.0;
  std::size_t demanded_chunks = 0;
};

class InterestLeaseManager {
 public:
  // Budget = max simultaneous admitted leases.
  explicit InterestLeaseManager(std::size_t budget_leases)
      : budget_(budget_leases) {}

  // Acquire: admitted immediately if budget allows or by
  // preempting a strictly lower-priority lease (never a
  // CommittedWait teleport). If no preemption possible:
  // named CapacityExceeded rejection.
  Result<std::uint64_t> acquire(const LeaseRequest& request);
  // Teleport committed-wait: non-preemptible until
  // complete_teleport() or release by owner.
  Status commit_teleport_wait(std::uint64_t lease_id);
  Status complete_teleport(std::uint64_t lease_id);
  // TTL renewal while dependency lives.
  Status renew(std::uint64_t lease_id, double ttl_seconds);
  // Dependency gone -> release (owner-initiated).
  Status release(std::uint64_t lease_id);
  // Advance time: TTL expiry (CommittedWait never expires).
  void tick(double dt_seconds);
  // Shrink budget: evict lowest priority first (oldest
  // first within priority), CommittedWait exempt.
  void set_budget(std::size_t budget_leases);

  Result<LeaseInfo> lease_info(std::uint64_t lease_id) const;
  std::size_t admitted_count() const;
  // Union of chunks demanded by admitted leases.
  std::set<ChunkKey> demanded_chunks() const;

 private:
  struct Lease {
    std::uint64_t id = 0;
    LeaseRequest request;
    LeaseState state = LeaseState::Active;
    double remaining_ttl_s = 0.0;
    std::uint64_t acquire_order = 0;
  };
  std::size_t budget_;
  std::map<std::uint64_t, Lease> leases_;
  std::uint64_t next_id_ = 1;
  std::uint64_t next_order_ = 0;
};

// Movement gate against loaded-chunk set (Q10: never
// cross unloaded world).
enum class MoveDecision : std::uint32_t {
  Allow = 0,
  SpeedLimit = 1,  // approaching unloaded boundary
  Hover = 2,       // next chunk unloaded: hold position
};
struct MoveGateResult {
  MoveDecision decision = MoveDecision::Allow;
  double max_speed_mps = 0.0;  // for SpeedLimit
};
// Looks ahead braking_distance_m along velocity; if the
// lookahead chunk is unloaded -> Hover; if within
// warn_distance_m of an unloaded chunk -> SpeedLimit
// proportional to remaining distance.
MoveGateResult check_movement(double x, double z, double vx, double vz,
                              const std::set<ChunkKey>& loaded,
                              double braking_distance_m = 120.0,
                              double warn_distance_m = 400.0);

}  // namespace wf::framework
