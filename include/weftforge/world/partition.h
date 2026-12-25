#pragma once

// WEFTFORGE world: WEFT WORLD PARTITION + multi-center streaming
// (WF-M4-004/005, ADR-0011).
//
// 500 m x 500 m chunks are the unit of residency, persistence and
// budgeting. Loading decisions use straight-line distance to the chunk
// rectangle (candidate units N = ceil(R/500), never square-ring
// loading), with load/unload hysteresis, asynchronous JobSystem loads
// (cancel, priority, retry, request merging, dependency jobs), budget
// clamping, and dirty-chunk unload protection.
//
// WF-M4-005 generalizes the single load center into a set of load
// centers (player, teammates, vehicles, cameras, story regions, AI
// units, remote players). Overlapping demands are deduplicated (one
// load job per chunk), a chunk unloads only when no center needs it
// (independent lifetimes), movement prediction preloads ahead of a
// moving center, and admission is scheduled round-robin across centers
// with demand aging so low-priority centers cannot starve. Budgets are
// attributed per center (shared chunks split their bytes).
//
// Chunk content comes from an IChunkContentSource; the procedural
// source generates deterministic test worlds from (seed, coordinate).

#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "weftforge/core/job_system.h"
#include "weftforge/core/result.h"
#include "weftforge/world/world_coord.h"

namespace wf::world {

enum class ChunkState { Unloaded, Loading, Loaded, Unloading, Failed };

struct GeneratedObject {
  WorldPosition position;
  std::string kind;
  std::map<std::string, std::string> state;
};

struct ChunkContent {
  ChunkCoord coord;
  // Terrain height samples, 17x17 grid over the chunk (row-major,
  // 31.25 m spacing).
  std::vector<float> height_grid;
  std::vector<GeneratedObject> objects;
  std::vector<std::string> resource_refs;
  std::vector<ChunkCoord> dependencies;
  std::size_t byte_size = 0;
};

inline constexpr int kHeightGridSize = 17;

class IChunkContentSource {
 public:
  virtual ~IChunkContentSource() = default;
  virtual Result<ChunkContent> load(ChunkCoord coord) = 0;
  // Declared dependencies, known before loading (drives job ordering).
  virtual std::vector<ChunkCoord> dependencies(ChunkCoord coord) const {
    (void)coord;
    return {};
  }
};

// Deterministic procedural test world: value-noise terrain heights and
// scattered objects, reproducible from (seed, chunk coordinate) so
// unloaded chunks regenerate identically (ADR-0011).
class ProceduralChunkSource final : public IChunkContentSource {
 public:
  explicit ProceduralChunkSource(std::uint64_t seed) : seed_(seed) {}
  Result<ChunkContent> load(ChunkCoord coord) override;
  std::vector<ChunkCoord> dependencies(ChunkCoord coord) const override;
  std::uint64_t seed() const { return seed_; }

 private:
  std::uint64_t seed_;
};

enum class LoadCenterKind {
  Player,
  Teammate,
  Vehicle,
  Camera,
  Story,
  AiUnit,
  RemotePlayer,
  Generic,
};

// One streaming demand source. `velocity` + `prediction_seconds` drive
// movement-prediction preloading: chunks within `radius_m` of the
// predicted position are demanded before the center arrives.
// `priority` is 0..100 (higher wins scheduling order within its
// kind). Admission fairness is two-level: round-robin across center
// kinds first, then across centers within a kind, so the entity
// count of one kind cannot crowd out another kind's share of the
// per-update submission cap (WF-M7-TELEPORT-CAPACITY-
// QUANTIZATION-FAIRNESS-001).
struct LoadCenter {
  std::uint64_t id = 0;
  LoadCenterKind kind = LoadCenterKind::Generic;
  WorldPosition position;
  WorldPosition velocity;  // meters/second, ground plane used
  double radius_m = 1500.0;
  double prediction_seconds = 0.0;
  int priority = 50;
  bool enabled = true;
};

struct PartitionConfig {
  double load_radius_m = 1500.0;   // 3 chunk units (single-center path)
  double hysteresis_m = 250.0;     // unload at load_radius + hysteresis
  std::size_t max_loaded_chunks = 256;
  std::size_t max_bytes = 64u << 20;
  int max_retries = 3;
  // Admission cap per update() call (fairness scheduling quantum).
  // 0 = unlimited (the chunk/byte budgets still clamp admission).
  std::size_t max_load_submissions_per_update = 0;
  // Movement-prediction displacement is clamped to this distance.
  double max_prediction_m = 2000.0;
};

struct CenterStats {
  std::uint64_t center_id = 0;
  std::size_t demanded_chunks = 0;
  std::size_t loaded_chunks = 0;   // shared chunks counted per center
  std::size_t loading_chunks = 0;
  std::size_t predicted_chunks = 0;  // demanded only via prediction
  double bytes_attributed = 0.0;     // shared chunk bytes split evenly
  std::uint64_t submitted = 0;       // cumulative load submissions
  std::uint64_t deferred = 0;        // cumulative budget deferrals
};

struct PartitionStats {
  std::size_t loaded = 0;
  std::size_t loading = 0;
  std::size_t failed = 0;
  std::uint64_t total_loads = 0;
  std::uint64_t total_unloads = 0;
  std::uint64_t cancelled = 0;
  std::uint64_t retries = 0;
  std::uint64_t merged_requests = 0;
  std::uint64_t deferred_by_budget = 0;
  std::uint64_t dirty_unload_blocked = 0;
  std::size_t bytes_loaded = 0;
  // WF-M4-005/007 observability:
  std::size_t demand_count = 0;   // chunks demanded by >= 1 center
  std::size_t queue_depth = 0;    // demanded but not Loading/Loaded
  double load_wait_avg_ms = 0.0;  // submit -> resident latency
  double load_wait_p95_ms = 0.0;
  double load_wait_max_ms = 0.0;
  std::uint64_t load_wait_samples = 0;
  std::vector<CenterStats> centers;
};

class WorldPartition {
 public:
  WorldPartition(JobSystem& jobs, IChunkContentSource& source, PartitionConfig config = {});
  ~WorldPartition();

  WorldPartition(const WorldPartition&) = delete;
  WorldPartition& operator=(const WorldPartition&) = delete;

  // Callbacks (invoked outside the partition lock):
  //  on_loaded: chunk content became resident (spawn into instance).
  //  on_unloaded: chunk content was released.
  //  is_dirty + on_before_unload: dirty chunks are saved before
  //  unload; a failing save blocks the unload (state stays Loaded).
  void set_on_loaded(std::function<void(const ChunkContent&)> callback) {
    on_loaded_ = std::move(callback);
  }
  void set_on_unloaded(std::function<void(ChunkCoord)> callback) {
    on_unloaded_ = std::move(callback);
  }
  void set_dirty_hooks(std::function<bool(ChunkCoord)> is_dirty,
                       std::function<Status(ChunkCoord)> save_dirty) {
    is_dirty_ = std::move(is_dirty);
    save_dirty_ = std::move(save_dirty);
  }

  // --- Load centers (WF-M4-005) ---------------------------------------
  void set_load_centers(std::vector<LoadCenter> centers);
  void upsert_load_center(LoadCenter center);
  bool remove_load_center(std::uint64_t id);
  std::vector<LoadCenter> load_centers() const;

  // Drives residency toward the load-center set: builds deduplicated
  // demands (current + predicted positions, dependency-expanded),
  // admits loads with two-level (kind, then center) round-robin
  // fairness + aging, cancels/unloads
  // chunks no center needs (beyond radius+hysteresis for every
  // center), and processes completions.
  void update();

  // Single-center convenience (M4 phase 1 API): replaces the center
  // set with one implicit center (id 0) at `center` using the
  // configured load radius, then updates.
  void update(const WorldPosition& center);

  // Processes finished load jobs (completions, retries, failures).
  void poll_completions();

  // Explicit load request (merged when already loading/loaded).
  void request_load(ChunkCoord coord);

  // Re-requests all Failed chunks with a fresh retry budget.
  void retry_failed();

  void set_load_radius_meters(double radius_m);
  double load_radius_meters() const { return config_.load_radius_m; }
  // Read-only configuration view (budgets/caps) for observability
  // and admission-control consumers such as the teleport service.
  const PartitionConfig& config() const { return config_; }
  std::int64_t radius_units() const { return candidate_units(config_.load_radius_m); }
  void set_radius_units(std::int64_t units);

  ChunkState state(ChunkCoord coord) const;
  const ChunkContent* content(ChunkCoord coord) const;
  // All currently resident (Loaded) chunk coordinates, sorted.
  std::vector<ChunkCoord> loaded_chunks() const;

  // Copy of a resident chunk's content (empty when not resident).
  // Safe to keep across partition updates, unlike content().
  std::optional<ChunkContent> chunk_content(ChunkCoord coord) const;

  // Adopts externally produced content as resident without a source
  // load (save restore, editor import, M5 physics resource seam).
  // Fails with InvalidArgument when the chunk is already resident or
  // loading; budget limits apply exactly as for streamed loads.
  Status adopt_chunk(ChunkCoord coord, ChunkContent content);
  std::uint64_t load_count(ChunkCoord coord) const;
  PartitionStats stats() const;

  // Demand introspection (tests / observatory): centers demanding a
  // chunk in the most recent update; empty when not demanded.
  bool chunk_demanded(ChunkCoord coord) const;
  std::vector<std::uint64_t> chunk_centers(ChunkCoord coord) const;
  bool chunk_predicted_only(ChunkCoord coord) const;

 private:
  struct LoadSlot {
    // WF-M7-STREAMING-REPEAT-STABILITY-FLAKE-001: written by
    // the load worker, read by poll_completions on another
    // thread. done is the release/acquire publication flag
    // for content; a plain bool here was a data race and let
    // poll_completions misclassify a just-finished load as
    // "job ended without content", retrying it (duplicate
    // source load).
    std::atomic<bool> done{false};
    Result<ChunkContent> content = make_error(ErrorCode::Internal, "not loaded");
  };
  struct ChunkRecord {
    ChunkState state = ChunkState::Unloaded;
    JobHandle job;
    std::shared_ptr<LoadSlot> slot;
    std::uint64_t generation = 0;
    int attempts = 0;
    std::uint64_t load_count = 0;
    std::unique_ptr<ChunkContent> content;
    std::chrono::steady_clock::time_point submitted_at{};
    bool has_submit_time = false;
  };
  struct Demand {
    ChunkCoord coord;
    double distance = 0.0;  // min rect distance over demanding centers
    double score = 0.0;     // best center score (priority + closeness)
    std::uint64_t primary_center = 0;
    std::vector<std::uint64_t> center_ids;
    bool predicted_only = false;
    bool dependency = false;
  };

  WorldPosition predicted_position_locked(const LoadCenter& center) const;
  bool kept_by_centers_locked(ChunkCoord coord) const;
  void request_load_locked(ChunkCoord coord, JobPriority priority,
                           std::vector<std::pair<ChunkCoord, std::shared_ptr<LoadSlot>>>& pending,
                           int depth);
  void submit_load_locked(ChunkCoord coord, JobPriority priority,
                          const std::vector<JobHandle>& dependencies);
  std::size_t resident_count_locked() const;
  std::size_t estimated_bytes_locked() const;

  JobSystem& jobs_;
  IChunkContentSource& source_;
  PartitionConfig config_;
  mutable std::mutex mutex_;
  std::unordered_map<ChunkCoord, ChunkRecord, ChunkCoordHash> chunks_;
  PartitionStats stats_;
  std::map<std::uint64_t, LoadCenter> centers_;
  std::unordered_map<ChunkCoord, Demand, ChunkCoordHash> last_demands_;
  std::unordered_map<ChunkCoord, std::uint64_t, ChunkCoordHash> demand_age_;
  std::map<std::uint64_t, std::uint64_t> submitted_by_center_;
  std::map<std::uint64_t, std::uint64_t> deferred_by_center_;
  // Two-level fairness cursors: next kind / next center within
  // a kind to serve, persisted across updates so rotation
  // continues where it stopped instead of restarting at a
  // rotated head (which biased short runs toward fixed ids).
  int fairness_next_kind_ = 0;
  std::map<LoadCenterKind, std::uint64_t> fairness_next_center_;
  std::vector<double> load_wait_samples_ms_;
  std::function<void(const ChunkContent&)> on_loaded_;
  std::function<void(ChunkCoord)> on_unloaded_;
  std::function<bool(ChunkCoord)> is_dirty_;
  std::function<Status(ChunkCoord)> save_dirty_;
};

}  // namespace wf::world
