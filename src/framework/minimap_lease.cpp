#include "weftforge/framework/minimap_lease.h"

#include <algorithm>
#include <cmath>

namespace wf::framework {
namespace {
Error err(ErrorCode code, const std::string& msg) {
  return make_error(code, msg);
}
}  // namespace

double MinimapBaker::tile_size_m(int zoom) {
  return kBaseTileSizeM / static_cast<double>(1 << std::max(0, zoom));
}

Result<MinimapTile> MinimapBaker::bake_tile(const MinimapSampler& sampler,
                                            int tile_x, int tile_z, int zoom,
                                            int resolution,
                                            MinimapSource source) const {
  if (!sampler)
    return err(ErrorCode::InvalidArgument, "minimap sampler missing");
  if (zoom < 0 || zoom > 12)
    return err(ErrorCode::OutOfRange, "minimap zoom out of range");
  if (resolution < 2 || resolution > 512)
    return err(ErrorCode::OutOfRange, "minimap resolution out of range");
  if (source == MinimapSource::FarHorizon && zoom > kFarHorizonMaxZoom)
    return err(ErrorCode::InvalidArgument,
               "far horizon source is low-zoom only (zoom>" +
                   std::to_string(kFarHorizonMaxZoom) + " rejected)");
  MinimapTile tile;
  tile.tile_x = tile_x;
  tile.tile_z = tile_z;
  tile.zoom = zoom;
  tile.source = source;
  tile.resolution = resolution;
  tile.rgb.resize(static_cast<std::size_t>(resolution) * resolution * 3);
  const double size = tile_size_m(zoom);
  const double origin_x = tile_x * size;
  const double origin_z = tile_z * size;
  tile.min_height_m = 1e300;
  tile.max_height_m = -1e300;
  std::uint64_t hash = 1469598103934665603ull;
  for (int row = 0; row < resolution; ++row) {
    for (int col = 0; col < resolution; ++col) {
      double wx = origin_x + size * (col + 0.5) / resolution;
      double wz = origin_z + size * (row + 0.5) / resolution;
      MinimapSample s = sampler(wx, wz);
      std::size_t idx =
          (static_cast<std::size_t>(row) * resolution + col) * 3;
      tile.rgb[idx] = s.r;
      tile.rgb[idx + 1] = s.g;
      tile.rgb[idx + 2] = s.b;
      tile.min_height_m = std::min(tile.min_height_m, s.height_m);
      tile.max_height_m = std::max(tile.max_height_m, s.height_m);
      for (int k = 0; k < 3; ++k) {
        hash ^= tile.rgb[idx + k];
        hash *= 1099511628211ull;
      }
    }
  }
  tile.content_hash = hash;
  return tile;
}

int lease_priority(LeaseKind kind) { return static_cast<int>(kind); }

ChunkKey chunk_of(double world_x, double world_z) {
  return {static_cast<std::int64_t>(std::floor(world_x / 500.0)),
          static_cast<std::int64_t>(std::floor(world_z / 500.0))};
}

namespace {
bool admitted(const LeaseState s) {
  return s == LeaseState::Active || s == LeaseState::CommittedWait;
}
std::set<ChunkKey> lease_chunks(const LeaseRequest& r) {
  std::set<ChunkKey> out;
  ChunkKey center = chunk_of(r.center_x, r.center_z);
  int span = static_cast<int>(std::ceil(r.radius_m / 500.0));
  for (std::int64_t cx = center.cx - span; cx <= center.cx + span; ++cx)
    for (std::int64_t cz = center.cz - span; cz <= center.cz + span; ++cz) {
      double chunk_center_x = (cx + 0.5) * 500.0;
      double chunk_center_z = (cz + 0.5) * 500.0;
      double d = std::hypot(chunk_center_x - r.center_x,
                            chunk_center_z - r.center_z);
      if (d <= r.radius_m + 250.0) out.insert({cx, cz});
    }
  return out;
}
}  // namespace

std::size_t InterestLeaseManager::admitted_count() const {
  std::size_t n = 0;
  for (const auto& [id, lease] : leases_)
    if (admitted(lease.state)) ++n;
  return n;
}

Result<std::uint64_t> InterestLeaseManager::acquire(
    const LeaseRequest& request) {
  if (request.owner.empty())
    return err(ErrorCode::InvalidArgument, "lease owner empty");
  if (!(request.radius_m > 0) || !(request.ttl_seconds > 0))
    return err(ErrorCode::InvalidArgument, "lease radius/ttl must be > 0");
  if (admitted_count() >= budget_) {
    // Preempt strictly lower priority, oldest first;
    // CommittedWait is exempt (teleport protection).
    Lease* victim = nullptr;
    for (auto& [id, lease] : leases_) {
      if (lease.state != LeaseState::Active) continue;
      if (lease_priority(lease.request.kind) <=
          lease_priority(request.kind))
        continue;
      if (!victim || lease_priority(lease.request.kind) >
                             lease_priority(victim->request.kind) ||
          (lease_priority(lease.request.kind) ==
               lease_priority(victim->request.kind) &&
           lease.acquire_order < victim->acquire_order))
        victim = &lease;
    }
    if (!victim)
      return err(ErrorCode::CapacityExceeded,
                 "lease budget full, no lower-priority lease to preempt");
    victim->state = LeaseState::Evicted;
  }
  Lease lease;
  lease.id = next_id_++;
  lease.request = request;
  lease.state = LeaseState::Active;
  lease.remaining_ttl_s = request.ttl_seconds;
  lease.acquire_order = next_order_++;
  leases_[lease.id] = lease;
  return lease.id;
}

Status InterestLeaseManager::commit_teleport_wait(std::uint64_t lease_id) {
  auto it = leases_.find(lease_id);
  if (it == leases_.end())
    return err(ErrorCode::NotFound, "lease unknown");
  if (it->second.request.kind != LeaseKind::Teleport)
    return err(ErrorCode::InvalidArgument,
               "committed-wait is teleport-only");
  if (it->second.state != LeaseState::Active)
    return err(ErrorCode::InvalidArgument, "lease not active");
  it->second.state = LeaseState::CommittedWait;
  return ok_status();
}

Status InterestLeaseManager::complete_teleport(std::uint64_t lease_id) {
  auto it = leases_.find(lease_id);
  if (it == leases_.end())
    return err(ErrorCode::NotFound, "lease unknown");
  if (it->second.state != LeaseState::CommittedWait)
    return err(ErrorCode::InvalidArgument, "lease not in committed-wait");
  it->second.state = LeaseState::Active;
  return ok_status();
}

Status InterestLeaseManager::renew(std::uint64_t lease_id,
                                   double ttl_seconds) {
  auto it = leases_.find(lease_id);
  if (it == leases_.end())
    return err(ErrorCode::NotFound, "lease unknown");
  if (!admitted(it->second.state))
    return err(ErrorCode::InvalidArgument, "lease not admitted, cannot renew");
  if (!(ttl_seconds > 0))
    return err(ErrorCode::InvalidArgument, "renew ttl must be > 0");
  it->second.remaining_ttl_s = ttl_seconds;
  return ok_status();
}

Status InterestLeaseManager::release(std::uint64_t lease_id) {
  auto it = leases_.find(lease_id);
  if (it == leases_.end())
    return err(ErrorCode::NotFound, "lease unknown");
  if (!admitted(it->second.state))
    return err(ErrorCode::InvalidArgument, "lease already released/evicted");
  it->second.state = LeaseState::Released;
  return ok_status();
}

void InterestLeaseManager::tick(double dt_seconds) {
  if (!(dt_seconds > 0)) return;
  for (auto& [id, lease] : leases_) {
    if (lease.state != LeaseState::Active) continue;  // CommittedWait exempt
    lease.remaining_ttl_s -= dt_seconds;
    if (lease.remaining_ttl_s <= 0) lease.state = LeaseState::Expired;
  }
}

void InterestLeaseManager::set_budget(std::size_t budget_leases) {
  budget_ = budget_leases;
  while (admitted_count() > budget_) {
    Lease* victim = nullptr;
    for (auto& [id, lease] : leases_) {
      if (lease.state != LeaseState::Active) continue;
      if (!victim || lease_priority(lease.request.kind) >
                             lease_priority(victim->request.kind) ||
          (lease_priority(lease.request.kind) ==
               lease_priority(victim->request.kind) &&
           lease.acquire_order < victim->acquire_order))
        victim = &lease;
    }
    if (!victim) break;  // only CommittedWait remain: exempt
    victim->state = LeaseState::Evicted;
  }
}

Result<LeaseInfo> InterestLeaseManager::lease_info(
    std::uint64_t lease_id) const {
  auto it = leases_.find(lease_id);
  if (it == leases_.end())
    return err(ErrorCode::NotFound, "lease unknown");
  LeaseInfo info;
  info.id = it->second.id;
  info.kind = it->second.request.kind;
  info.owner = it->second.request.owner;
  info.state = it->second.state;
  info.remaining_ttl_s = it->second.remaining_ttl_s;
  info.demanded_chunks = lease_chunks(it->second.request).size();
  return info;
}

std::set<ChunkKey> InterestLeaseManager::demanded_chunks() const {
  std::set<ChunkKey> out;
  for (const auto& [id, lease] : leases_)
    if (admitted(lease.state)) {
      auto chunks = lease_chunks(lease.request);
      out.insert(chunks.begin(), chunks.end());
    }
  return out;
}

MoveGateResult check_movement(double x, double z, double vx, double vz,
                              const std::set<ChunkKey>& loaded,
                              double braking_distance_m,
                              double warn_distance_m) {
  double speed = std::hypot(vx, vz);
  if (speed < 1e-9) return {MoveDecision::Allow, 0.0};
  double dx = vx / speed, dz = vz / speed;
  // Sample along the path; first unloaded sample distance.
  double first_unloaded = -1.0;
  for (double d = 25.0; d <= warn_distance_m; d += 25.0) {
    if (!loaded.count(chunk_of(x + dx * d, z + dz * d))) {
      first_unloaded = d;
      break;
    }
  }
  if (first_unloaded < 0) return {MoveDecision::Allow, 0.0};
  if (first_unloaded <= braking_distance_m)
    return {MoveDecision::Hover, 0.0};
  // Speed limit proportional to remaining margin.
  double margin = first_unloaded - braking_distance_m;
  double limit = std::max(1.0, margin * 0.25);
  return {MoveDecision::SpeedLimit, limit};
}

}  // namespace wf::framework
