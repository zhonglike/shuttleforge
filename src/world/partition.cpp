#include "weftforge/world/partition.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <stdexcept>

#include "weftforge/core/rng.h"

namespace wf::world {

namespace {

std::uint64_t hash_coord(std::uint64_t seed, ChunkCoord coord) {
  std::uint64_t x = seed ^ (static_cast<std::uint64_t>(static_cast<std::uint32_t>(coord.cx)) *
                             0x9E3779B97F4A7C15ull);
  x ^= static_cast<std::uint64_t>(static_cast<std::uint32_t>(coord.cz)) * 0xC2B2AE3D27D4EB4Full;
  x ^= x >> 29;
  x *= 0xBF58476D1CE4E5B9ull;
  x ^= x >> 32;
  return x;
}

// Deterministic lattice value in [0,1) for value noise.
double lattice_value(std::uint64_t seed, std::int64_t ix, std::int64_t iz) {
  std::uint64_t x = seed ^ (static_cast<std::uint64_t>(ix) * 0x9E3779B97F4A7C15ull) ^
                    (static_cast<std::uint64_t>(iz) * 0xC2B2AE3D27D4EB4Full);
  x ^= x >> 29;
  x *= 0xBF58476D1CE4E5B9ull;
  x ^= x >> 32;
  return static_cast<double>(x >> 11) * (1.0 / 9007199254740992.0);
}

double smooth_noise(std::uint64_t seed, double x, double z) {
  const std::int64_t ix = static_cast<std::int64_t>(std::floor(x));
  const std::int64_t iz = static_cast<std::int64_t>(std::floor(z));
  const double fx = x - static_cast<double>(ix);
  const double fz = z - static_cast<double>(iz);
  const double sx = fx * fx * (3.0 - 2.0 * fx);
  const double sz = fz * fz * (3.0 - 2.0 * fz);
  const double a = lattice_value(seed, ix, iz);
  const double b = lattice_value(seed, ix + 1, iz);
  const double c = lattice_value(seed, ix, iz + 1);
  const double d = lattice_value(seed, ix + 1, iz + 1);
  return (a + (b - a) * sx) + ((c + (d - c) * sx) - (a + (b - a) * sx)) * sz;
}

JobPriority priority_for(double distance, double radius) {
  if (distance <= radius / 3.0) return JobPriority::High;
  if (distance <= radius * 2.0 / 3.0) return JobPriority::Normal;
  return JobPriority::Low;
}

}  // namespace

Result<ChunkContent> ProceduralChunkSource::load(ChunkCoord coord) {
  ChunkContent content;
  content.coord = coord;
  content.dependencies = dependencies(coord);

  const WorldPosition origin = chunk_origin(coord);
  content.height_grid.reserve(kHeightGridSize * kHeightGridSize);
  for (int gz = 0; gz < kHeightGridSize; ++gz) {
    for (int gx = 0; gx < kHeightGridSize; ++gx) {
      const double wx = origin.x + gx * (kChunkSizeMeters / (kHeightGridSize - 1));
      const double wz = origin.z + gz * (kChunkSizeMeters / (kHeightGridSize - 1));
      const double h = smooth_noise(seed_, wx / 250.0, wz / 250.0) * 40.0 +
                       smooth_noise(seed_ ^ 0x51ab, wx / 60.0, wz / 60.0) * 6.0;
      content.height_grid.push_back(static_cast<float>(h));
    }
  }

  RngStream rng(seed_, hash_coord(seed_, coord));
  static constexpr const char* kKinds[] = {"tree", "rock", "structure", "prop"};
  const std::uint32_t count = 8 + rng.next_int(17);  // 8..24 objects
  std::set<std::string> refs{"terrain/heightgrid"};
  for (std::uint32_t i = 0; i < count; ++i) {
    GeneratedObject object;
    object.position = WorldPosition{origin.x + rng.next_double() * kChunkSizeMeters, 0.0,
                                    origin.z + rng.next_double() * kChunkSizeMeters};
    object.kind = kKinds[rng.next_int(4)];
    object.state["kind"] = object.kind;
    object.state["variant"] = std::to_string(rng.next_int(4));
    refs.insert(std::string("mesh/") + object.kind + "_01");
    content.objects.push_back(std::move(object));
  }
  content.resource_refs.assign(refs.begin(), refs.end());
  content.byte_size = content.height_grid.size() * sizeof(float) +
                      content.objects.size() * 96 + content.resource_refs.size() * 32;
  return content;
}

std::vector<ChunkCoord> ProceduralChunkSource::dependencies(ChunkCoord coord) const {
  // One in five chunks depends on its west neighbor (deterministic),
  // exercising dependency ordering in tests and the acceptance world.
  if (hash_coord(seed_, coord) % 5 == 0) {
    return {ChunkCoord{coord.cx - 1, coord.cz}};
  }
  return {};
}

WorldPartition::WorldPartition(JobSystem& jobs, IChunkContentSource& source,
                               PartitionConfig config)
    : jobs_(jobs), source_(source), config_(config) {}

WorldPartition::~WorldPartition() {
  std::lock_guard<std::mutex> lock(mutex_);
  for (auto& [coord, record] : chunks_) {
    (void)coord;
    if (record.state == ChunkState::Loading && record.job.valid()) {
      jobs_.cancel(record.job);
    }
  }
}

void WorldPartition::set_load_radius_meters(double radius_m) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (std::isfinite(radius_m) && radius_m > 0.0) {
    config_.load_radius_m = radius_m;
  }
}

void WorldPartition::set_radius_units(std::int64_t units) {
  if (units < 1) {
    units = 1;
  }
  set_load_radius_meters(static_cast<double>(units) * kChunkSizeMeters);
}

void WorldPartition::set_load_centers(std::vector<LoadCenter> centers) {
  std::lock_guard<std::mutex> lock(mutex_);
  centers_.clear();
  for (LoadCenter& center : centers) {
    center.priority = std::clamp(center.priority, 0, 100);
    centers_[center.id] = center;
  }
}

void WorldPartition::upsert_load_center(LoadCenter center) {
  std::lock_guard<std::mutex> lock(mutex_);
  center.priority = std::clamp(center.priority, 0, 100);
  centers_[center.id] = center;
}

bool WorldPartition::remove_load_center(std::uint64_t id) {
  std::lock_guard<std::mutex> lock(mutex_);
  return centers_.erase(id) > 0;
}

std::vector<LoadCenter> WorldPartition::load_centers() const {
  std::lock_guard<std::mutex> lock(mutex_);
  std::vector<LoadCenter> out;
  for (const auto& [id, center] : centers_) {
    (void)id;
    out.push_back(center);
  }
  return out;
}

WorldPosition WorldPartition::predicted_position_locked(const LoadCenter& center) const {
  double dx = center.velocity.x * center.prediction_seconds;
  double dz = center.velocity.z * center.prediction_seconds;
  const double length = std::sqrt(dx * dx + dz * dz);
  if (length > config_.max_prediction_m && length > 0.0) {
    const double scale = config_.max_prediction_m / length;
    dx *= scale;
    dz *= scale;
  }
  return WorldPosition{center.position.x + dx, center.position.y, center.position.z + dz};
}

bool WorldPartition::kept_by_centers_locked(ChunkCoord coord) const {
  if (last_demands_.count(coord) != 0) {
    return true;  // demanded (incl. dependency-expanded) this update
  }
  for (const auto& [id, center] : centers_) {
    (void)id;
    if (!center.enabled) {
      continue;
    }
    const double keep = center.radius_m + config_.hysteresis_m;
    if (chunk_rect_distance(coord, center.position) <= keep) {
      return true;
    }
    if (center.prediction_seconds > 0.0 &&
        chunk_rect_distance(coord, predicted_position_locked(center)) <= keep) {
      return true;
    }
  }
  return false;
}

std::size_t WorldPartition::resident_count_locked() const {
  std::size_t count = 0;
  for (const auto& [coord, record] : chunks_) {
    (void)coord;
    if (record.state == ChunkState::Loaded || record.state == ChunkState::Loading) {
      ++count;
    }
  }
  return count;
}

std::size_t WorldPartition::estimated_bytes_locked() const {
  std::size_t bytes = 0;
  std::size_t loaded = 0;
  for (const auto& [coord, record] : chunks_) {
    (void)coord;
    if (record.state == ChunkState::Loaded && record.content) {
      bytes += record.content->byte_size;
      ++loaded;
    }
  }
  const std::size_t average = loaded > 0 ? bytes / loaded : 32768;
  std::size_t loading = 0;
  for (const auto& [coord, record] : chunks_) {
    (void)coord;
    if (record.state == ChunkState::Loading) ++loading;
  }
  return bytes + loading * average;
}

void WorldPartition::submit_load_locked(ChunkCoord coord, JobPriority priority,
                                        const std::vector<JobHandle>& dependencies) {
  ChunkRecord& record = chunks_[coord];
  record.state = ChunkState::Loading;
  ++record.generation;
  record.submitted_at = std::chrono::steady_clock::now();
  record.has_submit_time = true;
  auto slot = std::make_shared<LoadSlot>();
  record.slot = slot;
  IChunkContentSource* source = &source_;
  auto submitted = jobs_.submit(
      [source, coord, slot](JobContext& context) {
        auto result = source->load(coord);
        if (context.cancel_requested()) {
          slot->content = make_error(ErrorCode::Internal, "load cancelled");
          slot->done.store(true, std::memory_order_release);
          throw std::runtime_error("load cancelled");
        }
        slot->content = std::move(result);
        slot->done.store(true, std::memory_order_release);
        if (!slot->content) {
          throw std::runtime_error(slot->content.error().message);
        }
      },
      priority, dependencies);
  if (submitted) {
    record.job = submitted.value();
  } else {
    record.state = ChunkState::Failed;
    record.job = JobHandle{};
  }
}

void WorldPartition::request_load_locked(
    ChunkCoord coord, JobPriority priority,
    std::vector<std::pair<ChunkCoord, std::shared_ptr<LoadSlot>>>& pending, int depth) {
  ChunkRecord& record = chunks_[coord];
  if (record.state == ChunkState::Loaded || record.state == ChunkState::Loading) {
    ++stats_.merged_requests;
    return;
  }
  if (record.state == ChunkState::Failed && record.attempts > config_.max_retries) {
    return;  // exhausted; retry_failed() resets
  }
  // Budget clamp: defer when resident count or estimated bytes is full.
  if (resident_count_locked() >= config_.max_loaded_chunks ||
      estimated_bytes_locked() >= config_.max_bytes) {
    ++stats_.deferred_by_budget;
    return;
  }
  std::vector<JobHandle> dependency_jobs;
  if (depth < 8) {
    for (ChunkCoord dependency : source_.dependencies(coord)) {
      if (dependency == coord) {
        continue;
      }
      request_load_locked(dependency, priority, pending, depth + 1);
      const ChunkRecord& dep_record = chunks_[dependency];
      if (dep_record.state == ChunkState::Loading && dep_record.job.valid()) {
        dependency_jobs.push_back(dep_record.job);
      }
    }
  }
  // Re-fetch: recursive dependency requests may have rehashed the map.
  ChunkRecord& fresh = chunks_[coord];
  ++fresh.attempts;
  submit_load_locked(coord, priority, dependency_jobs);
  pending.emplace_back(coord, chunks_[coord].slot);
}

void WorldPartition::request_load(ChunkCoord coord) {
  std::vector<std::pair<ChunkCoord, std::shared_ptr<LoadSlot>>> pending;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    request_load_locked(coord, JobPriority::Normal, pending, 0);
  }
}

void WorldPartition::retry_failed() {
  std::vector<std::pair<ChunkCoord, std::shared_ptr<LoadSlot>>> pending;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<ChunkCoord> failed;
    for (auto& [coord, record] : chunks_) {
      if (record.state == ChunkState::Failed) {
        record.attempts = 0;
        record.state = ChunkState::Unloaded;
        failed.push_back(coord);
      }
    }
    for (ChunkCoord coord : failed) {
      request_load_locked(coord, JobPriority::Normal, pending, 0);
    }
  }
}

void WorldPartition::poll_completions() {
  std::vector<ChunkContent> loaded_events;
  std::vector<std::pair<ChunkCoord, std::shared_ptr<LoadSlot>>> retries;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<ChunkCoord> finished;
    for (auto& [coord, record] : chunks_) {
      if (record.state != ChunkState::Loading || !record.slot) {
        continue;
      }
      if (record.slot->done.load(std::memory_order_acquire)) {
        finished.push_back(coord);
        continue;
      }
      // A job whose dependency was cancelled/failed reaches a terminal
      // state without running its function (slot never completes);
      // probe the job so such loads fail/retry instead of sticking.
      if (record.job.valid()) {
        auto probe = jobs_.wait(record.job, 0.0);
        const bool still_running = !probe && probe.error().code == ErrorCode::Timeout;
        // WF-M7-STREAMING-REPEAT-STABILITY-FLAKE-001: the
        // worker may complete between the done check above
        // and this probe; a terminal job whose slot is now
        // done produced content and must not be retried.
        // Only a terminal job with done still false ended
        // without running its function.
        if (!still_running &&
            !record.slot->done.load(std::memory_order_acquire)) {
          record.slot->content =
              make_error(ErrorCode::Unavailable, "load job ended without producing content");
          record.slot->done.store(true, std::memory_order_release);
          finished.push_back(coord);
        } else if (!still_running) {
          finished.push_back(coord);
        }
      }
    }
    const auto now = std::chrono::steady_clock::now();
    for (ChunkCoord coord : finished) {
      ChunkRecord& record = chunks_[coord];
      if (record.job.valid()) {
        (void)jobs_.wait(record.job, 0.0);  // consume terminal state
      }
      if (record.slot->content) {
        if (record.has_submit_time) {
          const double wait_ms =
              std::chrono::duration<double, std::milli>(now - record.submitted_at).count();
          load_wait_samples_ms_.push_back(wait_ms);
          if (load_wait_samples_ms_.size() > 2048) {
            load_wait_samples_ms_.erase(load_wait_samples_ms_.begin(),
                                        load_wait_samples_ms_.begin() + 512);
          }
        }
        record.content = std::make_unique<ChunkContent>(std::move(record.slot->content.value()));
        record.state = ChunkState::Loaded;
        record.attempts = 0;
        ++record.load_count;
        ++stats_.total_loads;
        loaded_events.push_back(*record.content);
      } else if (record.slot->content.error().message == "load cancelled") {
        record.state = ChunkState::Unloaded;
        record.attempts = 0;
      } else if (record.attempts <= config_.max_retries) {
        ++stats_.retries;
        record.state = ChunkState::Unloaded;
        retries.emplace_back(coord, nullptr);
      } else {
        record.state = ChunkState::Failed;
      }
      record.slot.reset();
      record.job = JobHandle{};
      record.has_submit_time = false;
    }
    for (auto& [coord, slot] : retries) {
      (void)slot;
      std::vector<std::pair<ChunkCoord, std::shared_ptr<LoadSlot>>> pending;
      request_load_locked(coord, JobPriority::Normal, pending, 0);
    }
  }
  if (on_loaded_) {
    for (const ChunkContent& content : loaded_events) {
      on_loaded_(content);
    }
  }
}

void WorldPartition::update(const WorldPosition& center) {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    centers_.clear();
    LoadCenter implicit;
    implicit.id = 0;
    implicit.kind = LoadCenterKind::Player;
    implicit.position = center;
    implicit.radius_m = config_.load_radius_m;
    implicit.priority = 50;
    centers_[0] = implicit;
  }
  update();
}

void WorldPartition::update() {
  poll_completions();
  std::vector<ChunkCoord> unloaded_events;
  std::vector<ChunkCoord> unload_candidates;
  {
    std::lock_guard<std::mutex> lock(mutex_);

    // --- Build deduplicated demands from all enabled centers --------
    std::unordered_map<ChunkCoord, Demand, ChunkCoordHash> demands;
    for (const auto& [id, center] : centers_) {
      if (!center.enabled || center.radius_m <= 0.0) {
        continue;
      }
      const WorldPosition predicted = predicted_position_locked(center);
      const double pred_len = ground_distance(center.position, predicted);
      const std::int64_t units = candidate_units(center.radius_m + pred_len);
      const ChunkCoord center_chunk = chunk_of(center.position);
      for (std::int64_t dz = -units; dz <= units; ++dz) {
        for (std::int64_t dx = -units; dx <= units; ++dx) {
          const ChunkCoord coord{static_cast<std::int32_t>(center_chunk.cx + dx),
                                 static_cast<std::int32_t>(center_chunk.cz + dz)};
          const double d_cur = chunk_rect_distance(coord, center.position);
          const double d_pred = chunk_rect_distance(coord, predicted);
          const double distance = std::min(d_cur, d_pred);
          if (distance > center.radius_m) {
            continue;
          }
          const bool predicted_only = d_cur > center.radius_m;
          const double closeness = 1.0 - distance / center.radius_m;
          const double score = static_cast<double>(center.priority) + closeness * 20.0 -
                               (predicted_only ? 5.0 : 0.0);
          Demand& demand = demands[coord];
          demand.coord = coord;
          if (std::find(demand.center_ids.begin(), demand.center_ids.end(), id) ==
              demand.center_ids.end()) {
            demand.center_ids.push_back(id);
          }
          if (demand.center_ids.size() == 1 || score > demand.score) {
            demand.score = score;
            demand.primary_center = id;
            demand.distance = distance;
            demand.predicted_only = predicted_only;
          } else if (distance < demand.distance) {
            demand.distance = distance;
          }
          if (!predicted_only) {
            demand.predicted_only = false;
          }
        }
      }
    }
    // Cross-center deduplication accounting: extra centers demanding
    // an already-demanded chunk merge into the single load.
    for (const auto& [coord, demand] : demands) {
      (void)coord;
      if (demand.center_ids.size() > 1) {
        stats_.merged_requests += demand.center_ids.size() - 1;
      }
    }
    // Dependency expansion: dependencies of demanded chunks are
    // demanded too (protected from unload, scheduled with the parent).
    std::vector<ChunkCoord> frontier;
    for (const auto& [coord, demand] : demands) {
      (void)demand;
      frontier.push_back(coord);
    }
    for (int depth = 0; depth < 8 && !frontier.empty(); ++depth) {
      std::vector<ChunkCoord> next;
      for (ChunkCoord coord : frontier) {
        for (ChunkCoord dependency : source_.dependencies(coord)) {
          if (dependency == coord || demands.count(dependency) != 0) {
            continue;
          }
          Demand dep_demand;
          dep_demand.coord = dependency;
          dep_demand.score = demands[coord].score - 1.0;
          dep_demand.distance = demands[coord].distance;
          dep_demand.primary_center = demands[coord].primary_center;
          dep_demand.center_ids = demands[coord].center_ids;
          dep_demand.dependency = true;
          demands[dependency] = dep_demand;
          next.push_back(dependency);
        }
      }
      frontier = std::move(next);
    }
    last_demands_ = demands;

    // Aging: demanded-but-not-resident chunks accumulate wait updates.
    for (const auto& [coord, demand] : demands) {
      (void)demand;
      auto it = chunks_.find(coord);
      const bool resident = it != chunks_.end() && (it->second.state == ChunkState::Loaded ||
                                                    it->second.state == ChunkState::Loading);
      if (resident) {
        demand_age_.erase(coord);
      } else {
        demand_age_[coord] += 1;
      }
    }
    for (auto it = demand_age_.begin(); it != demand_age_.end();) {
      if (demands.count(it->first) == 0) {
        it = demand_age_.erase(it);
      } else {
        ++it;
      }
    }

    // --- Fair admission: two-level round-robin with aging -----------
    // WF-M7-TELEPORT-CAPACITY-QUANTIZATION-FAIRNESS-001: flat
    // per-center round-robin let N same-kind centers (e.g. teleport
    // protection centers, kind Generic) collectively crowd out an
    // ordinary center: its admission share fell as 1/(N+1), so at
    // the shipped protection cap its latency sat on the integer
    // quantization boundary of the 2x-baseline capacity criterion.
    // Admission is now fair across center KINDS first and across
    // centers within a kind second: the entity count of one kind
    // cannot reduce another kind's share below an equal split of
    // the submission cap (work-conserving: kinds with no pending
    // demand consume nothing). Kind order is the enum order and
    // center order within a kind is priority desc / id asc, both
    // rotated by a persistent cursor, so admission depends neither
    // on center insertion order nor on a fixed first position;
    // with an odd cap the ceil slot alternates across updates.
    std::map<std::uint64_t, std::vector<const Demand*>> by_center;
    for (const auto& [coord, demand] : demands) {
      (void)coord;
      by_center[demand.primary_center].push_back(&demand);
    }
    const auto effective_score = [&](const Demand& demand) {
      const std::uint64_t age = demand_age_.count(demand.coord) ? demand_age_[demand.coord] : 0;
      return demand.score + std::min<std::uint64_t>(age, 50) * 0.5;
    };
    for (auto& [id, list] : by_center) {
      (void)id;
      std::sort(list.begin(), list.end(), [&](const Demand* a, const Demand* b) {
        const double sa = effective_score(*a);
        const double sb = effective_score(*b);
        if (sa != sb) return sa > sb;
        if (a->distance != b->distance) return a->distance < b->distance;
        return a->coord < b->coord;
      });
    }
    const auto is_resident = [&](ChunkCoord coord) {
      auto it = chunks_.find(coord);
      return it != chunks_.end() && (it->second.state == ChunkState::Loaded ||
                                     it->second.state == ChunkState::Loading);
    };
    // Group centers with at least one non-resident demand by kind.
    std::map<LoadCenterKind, std::vector<std::uint64_t>> centers_by_kind;
    for (const auto& [id, list] : by_center) {
      bool pending_demand = false;
      for (const Demand* demand : list) {
        if (!is_resident(demand->coord)) {
          pending_demand = true;
          break;
        }
      }
      if (!pending_demand) {
        continue;
      }
      const LoadCenterKind kind =
          centers_.count(id) ? centers_[id].kind : LoadCenterKind::Generic;
      centers_by_kind[kind].push_back(id);
    }
    std::vector<LoadCenterKind> kind_order;
    for (auto& [kind, ids] : centers_by_kind) {
      std::sort(ids.begin(), ids.end(), [&](std::uint64_t a, std::uint64_t b) {
        const int pa = centers_.count(a) ? centers_[a].priority : 0;
        const int pb = centers_.count(b) ? centers_[b].priority : 0;
        return pa != pb ? pa > pb : a < b;
      });
      // Resume within-kind rotation at the center after the
      // one served last update (persisted cursor).
      const auto next_it = fairness_next_center_.find(kind);
      if (next_it != fairness_next_center_.end() && ids.size() > 1) {
        const auto pos = std::find(ids.begin(), ids.end(), next_it->second);
        if (pos != ids.end()) {
          std::rotate(ids.begin(), pos, ids.end());
        }
      }
      kind_order.push_back(kind);  // std::map iteration = enum order
    }
    if (kind_order.size() > 1) {
      // Resume kind rotation at the persisted next kind so an
      // odd cap's ceil slot alternates across updates.
      std::size_t start = 0;
      while (start < kind_order.size() &&
             static_cast<int>(kind_order[start]) < fairness_next_kind_) {
        ++start;
      }
      if (start == kind_order.size()) {
        start = 0;
      }
      std::rotate(kind_order.begin(),
                  kind_order.begin() + static_cast<std::ptrdiff_t>(start), kind_order.end());
    }
    const std::size_t submission_cap = config_.max_load_submissions_per_update == 0
                                           ? static_cast<std::size_t>(-1)
                                           : config_.max_load_submissions_per_update;
    std::size_t submissions = 0;
    std::map<std::uint64_t, std::size_t> cursor;
    std::map<LoadCenterKind, std::size_t> kind_cursor;
    std::vector<std::pair<ChunkCoord, std::shared_ptr<LoadSlot>>> pending;
    // Admits one demand from the next center of `kind` (round-robin
    // within the kind, skipping exhausted centers). Returns false
    // when the kind has no non-resident demand left this update.
    const auto admit_one = [&](LoadCenterKind kind) {
      const auto& ids = centers_by_kind[kind];
      std::size_t& next = kind_cursor[kind];
      for (std::size_t tried = 0; tried < ids.size(); ++tried) {
        const std::uint64_t center_id = ids[next % ids.size()];
        ++next;
        const auto& list = by_center[center_id];
        std::size_t& index = cursor[center_id];
        // Skip already-resident demands (they need no admission).
        while (index < list.size() && is_resident(list[index]->coord)) {
          ++index;
        }
        if (index >= list.size()) {
          continue;
        }
        const Demand& demand = *list[index];
        ++index;
        fairness_next_center_[kind] = ids[next % ids.size()];
        const int center_priority = centers_.count(center_id) ? centers_[center_id].priority : 50;
        const std::uint64_t age = demand_age_.count(demand.coord) ? demand_age_[demand.coord] : 0;
        JobPriority priority = JobPriority::Normal;
        if (center_priority >= 75 || demand.score >= 90.0) {
          priority = JobPriority::High;
        } else if (demand.score < 35.0 && age < 5) {
          priority = JobPriority::Low;
        } else {
          const double radius = centers_.count(center_id) ? centers_[center_id].radius_m
                                                          : config_.load_radius_m;
          priority = priority_for(demand.distance, radius);
          if (age >= 10 && priority == JobPriority::Low) {
            priority = JobPriority::Normal;  // aging promotion
          }
        }
        const std::uint64_t deferred_before = stats_.deferred_by_budget;
        request_load_locked(demand.coord, priority, pending, 0);
        auto it = chunks_.find(demand.coord);
        if (it != chunks_.end() && it->second.state == ChunkState::Loading) {
          ++submissions;
          ++submitted_by_center_[center_id];
        } else if (stats_.deferred_by_budget > deferred_before) {
          ++deferred_by_center_[center_id];
        }
        return true;
      }
      return false;
    };
    bool progressed = true;
    while (progressed && submissions < submission_cap) {
      progressed = false;
      for (LoadCenterKind kind : kind_order) {
        if (submissions >= submission_cap) {
          break;
        }
        if (admit_one(kind)) {
          progressed = true;
          // Next update resumes after the last kind served.
          fairness_next_kind_ = static_cast<int>(kind) + 1;
        }
      }
    }

    // --- Unload/cancel everything no center keeps -------------------
    std::vector<ChunkCoord> to_unload;
    for (auto& [coord, record] : chunks_) {
      if (kept_by_centers_locked(coord)) {
        continue;
      }
      if (record.state == ChunkState::Loading) {
        if (record.job.valid()) {
          jobs_.cancel(record.job);
        }
        ++record.generation;
        record.state = ChunkState::Unloaded;
        record.attempts = 0;
        record.slot.reset();
        record.job = JobHandle{};
        record.has_submit_time = false;
        ++stats_.cancelled;
      } else if (record.state == ChunkState::Loaded) {
        to_unload.push_back(coord);
      } else if (record.state == ChunkState::Failed) {
        record.state = ChunkState::Unloaded;
        record.attempts = 0;
      }
    }
    unload_candidates = to_unload;
  }
  // Dirty-save hooks run outside the partition lock (they perform file
  // IO); residency is re-checked under the lock before unloading.
  for (ChunkCoord coord : unload_candidates) {
    if (is_dirty_ && is_dirty_(coord)) {
      Status saved = save_dirty_ ? save_dirty_(coord)
                                 : make_error(ErrorCode::Unavailable,
                                              "dirty chunk has no save hook");
      if (!saved) {
        std::lock_guard<std::mutex> lock(mutex_);
        ++stats_.dirty_unload_blocked;
        continue;  // stays Loaded; retried next update
      }
    }
    std::lock_guard<std::mutex> lock(mutex_);
    ChunkRecord& record = chunks_[coord];
    if (record.state != ChunkState::Loaded || kept_by_centers_locked(coord)) {
      continue;
    }
    record.state = ChunkState::Unloading;
    record.content.reset();
    record.state = ChunkState::Unloaded;
    ++stats_.total_unloads;
    unloaded_events.push_back(coord);
  }
  if (on_unloaded_) {
    for (ChunkCoord coord : unloaded_events) {
      on_unloaded_(coord);
    }
  }
  poll_completions();
}

ChunkState WorldPartition::state(ChunkCoord coord) const {
  std::lock_guard<std::mutex> lock(mutex_);
  auto it = chunks_.find(coord);
  return it == chunks_.end() ? ChunkState::Unloaded : it->second.state;
}

std::vector<ChunkCoord> WorldPartition::loaded_chunks() const {
  std::lock_guard<std::mutex> lock(mutex_);
  std::vector<ChunkCoord> out;
  for (const auto& [coord, record] : chunks_) {
    if (record.state == ChunkState::Loaded) {
      out.push_back(coord);
    }
  }
  std::sort(out.begin(), out.end());
  return out;
}

std::optional<ChunkContent> WorldPartition::chunk_content(ChunkCoord coord) const {
  std::lock_guard<std::mutex> lock(mutex_);
  auto it = chunks_.find(coord);
  if (it == chunks_.end() || it->second.state != ChunkState::Loaded || !it->second.content) {
    return std::nullopt;
  }
  return *it->second.content;
}

Status WorldPartition::adopt_chunk(ChunkCoord coord, ChunkContent content) {
  std::lock_guard<std::mutex> lock(mutex_);
  auto it = chunks_.find(coord);
  if (it != chunks_.end() && it->second.state != ChunkState::Unloaded &&
      it->second.state != ChunkState::Failed) {
    return make_error(ErrorCode::InvalidArgument,
                      "adopt_chunk: chunk already resident or loading");
  }
  std::size_t loaded = 0;
  std::size_t bytes = 0;
  for (const auto& [c, record] : chunks_) {
    if (record.state == ChunkState::Loaded) {
      ++loaded;
      bytes += record.content ? record.content->byte_size : 0;
    }
  }
  if (loaded >= config_.max_loaded_chunks || bytes + content.byte_size > config_.max_bytes) {
    return make_error(ErrorCode::AllocationFailed, "adopt_chunk: partition budget exceeded");
  }
  ChunkRecord& record = chunks_[coord];
  record.state = ChunkState::Loaded;
  record.content = std::make_unique<ChunkContent>(std::move(content));
  record.content->coord = coord;
  ++record.load_count;
  ++stats_.total_loads;
  stats_.bytes_loaded += record.content->byte_size;
  return ok_status();
}

const ChunkContent* WorldPartition::content(ChunkCoord coord) const {
  std::lock_guard<std::mutex> lock(mutex_);
  auto it = chunks_.find(coord);
  if (it == chunks_.end() || it->second.state != ChunkState::Loaded) {
    return nullptr;
  }
  return it->second.content.get();
}

std::uint64_t WorldPartition::load_count(ChunkCoord coord) const {
  std::lock_guard<std::mutex> lock(mutex_);
  auto it = chunks_.find(coord);
  return it == chunks_.end() ? 0 : it->second.load_count;
}

bool WorldPartition::chunk_demanded(ChunkCoord coord) const {
  std::lock_guard<std::mutex> lock(mutex_);
  return last_demands_.count(coord) != 0;
}

std::vector<std::uint64_t> WorldPartition::chunk_centers(ChunkCoord coord) const {
  std::lock_guard<std::mutex> lock(mutex_);
  auto it = last_demands_.find(coord);
  return it == last_demands_.end() ? std::vector<std::uint64_t>{} : it->second.center_ids;
}

bool WorldPartition::chunk_predicted_only(ChunkCoord coord) const {
  std::lock_guard<std::mutex> lock(mutex_);
  auto it = last_demands_.find(coord);
  return it != last_demands_.end() && it->second.predicted_only;
}

PartitionStats WorldPartition::stats() const {
  std::lock_guard<std::mutex> lock(mutex_);
  PartitionStats out = stats_;
  out.loaded = 0;
  out.loading = 0;
  out.failed = 0;
  out.bytes_loaded = 0;
  for (const auto& [coord, record] : chunks_) {
    (void)coord;
    switch (record.state) {
      case ChunkState::Loaded:
        ++out.loaded;
        if (record.content) out.bytes_loaded += record.content->byte_size;
        break;
      case ChunkState::Loading:
        ++out.loading;
        break;
      case ChunkState::Failed:
        ++out.failed;
        break;
      default:
        break;
    }
  }
  out.demand_count = last_demands_.size();
  out.queue_depth = 0;
  std::map<std::uint64_t, CenterStats> center_stats;
  for (const auto& [id, center] : centers_) {
    (void)center;
    CenterStats& cs = center_stats[id];
    cs.center_id = id;
    cs.submitted = submitted_by_center_.count(id) ? submitted_by_center_.at(id) : 0;
    cs.deferred = deferred_by_center_.count(id) ? deferred_by_center_.at(id) : 0;
  }
  for (const auto& [coord, demand] : last_demands_) {
    auto it = chunks_.find(coord);
    const ChunkState chunk_state = it == chunks_.end() ? ChunkState::Unloaded : it->second.state;
    if (chunk_state != ChunkState::Loaded && chunk_state != ChunkState::Loading) {
      ++out.queue_depth;
    }
    const double share = demand.center_ids.empty()
                             ? 0.0
                             : 1.0 / static_cast<double>(demand.center_ids.size());
    for (std::uint64_t id : demand.center_ids) {
      CenterStats& cs = center_stats[id];
      cs.center_id = id;
      ++cs.demanded_chunks;
      if (demand.predicted_only) ++cs.predicted_chunks;
      if (chunk_state == ChunkState::Loaded) {
        ++cs.loaded_chunks;
        if (it->second.content) {
          cs.bytes_attributed += static_cast<double>(it->second.content->byte_size) * share;
        }
      } else if (chunk_state == ChunkState::Loading) {
        ++cs.loading_chunks;
      }
    }
  }
  for (const auto& [id, cs] : center_stats) {
    (void)id;
    out.centers.push_back(cs);
  }
  out.load_wait_samples = load_wait_samples_ms_.size();
  if (!load_wait_samples_ms_.empty()) {
    std::vector<double> sorted = load_wait_samples_ms_;
    std::sort(sorted.begin(), sorted.end());
    double sum = 0.0;
    for (double value : sorted) sum += value;
    out.load_wait_avg_ms = sum / static_cast<double>(sorted.size());
    const std::size_t p95_index = static_cast<std::size_t>(
        std::ceil(0.95 * static_cast<double>(sorted.size())));
    out.load_wait_p95_ms = sorted[std::min(p95_index, sorted.size() - 1)];
    out.load_wait_max_ms = sorted.back();
  }
  return out;
}

}  // namespace wf::world
