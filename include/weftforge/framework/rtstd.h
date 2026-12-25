#pragma once

// WEFTFORGE framework: rts_td runtime carrier
// (B15-01..05, WF-M7-BATCH14-REVIEW-001). One session
// class carries both RTS and TD on shared
// infrastructure: grid A* pathfinding with dynamic
// obstacles (towers block cells, runtime obstacle
// toggle forces repath), unit management + box
// selection, per-unit command queues (move /
// attack-move / stop, shift-queue append), combat
// with spatial-hash target acquisition, economy
// (gold, kill bounty, tower build cost, unit
// production queue), tower-defense waves pathing to
// the player base, win/lose, ESC pause contract,
// editable tuning, versioned save, evidence summary
// for the five-loop gate.
// Boundary: single-player session carrier on CPU
// logic; rendering, audio, networking, and per-class
// shipping package are separate evidence items, not
// claimed here. Scale records are measurements on
// this VM, not performance promises.

#include <cstddef>
#include <cstdint>
#include <deque>
#include <string>
#include <unordered_map>
#include <vector>

#include "weftforge/core/result.h"

namespace wf::framework {

struct RtsTdConfig {
  double unit_speed = 3.0;        // cells/s, > 0
  double unit_damage = 10.0;      // hp per hit, > 0
  double unit_range = 1.6;        // cells, > 0
  double unit_cooldown_s = 0.8;   // >= 0
  double unit_hp = 60.0;          // > 0
  double aggro_range = 4.0;       // cells, > 0
  double tower_damage = 18.0;     // hp per hit, > 0
  double tower_range = 4.5;       // cells, > 0
  double tower_cooldown_s = 0.6;  // >= 0
  std::int64_t tower_cost = 50;   // gold, >= 0
  std::int64_t unit_cost = 40;    // gold, >= 0
  double train_time_s = 2.0;      // > 0
  std::int64_t kill_bounty = 6;   // gold, >= 0
  double time_limit_s = 600.0;    // > 0
  Status validate() const;
};

struct RtsTdWaveDesc {
  std::int64_t count = 5;         // > 0
  double hp = 40.0;               // > 0
  double damage = 6.0;            // > 0, vs units/base
  double speed = 1.6;             // cells/s, > 0
  double spawn_interval_s = 1.0;  // > 0
  Status validate() const;
};

struct RtsTdUnitDesc {
  bool player = true;
  double x = 0.0, y = 0.0;  // cell-space position
  double hp = 0.0;          // 0 = config unit_hp
};

struct RtsTdLevelDesc {
  RtsTdConfig config;
  std::int64_t grid_w = 32;  // cells, 4..256
  std::int64_t grid_h = 24;  // cells, 4..256
  std::vector<std::int64_t> blocked;  // static obstacle cells (y*w+x)
  std::vector<RtsTdUnitDesc> units;
  std::vector<RtsTdWaveDesc> waves;  // empty = pure RTS
  std::int64_t base_cell = -1;       // player base (required)
  double base_hp = 500.0;            // > 0
  std::int64_t enemy_base_cell = -1;  // -1 = none (pure TD)
  double enemy_base_hp = 300.0;       // > 0 when present
  std::int64_t spawn_cell = -1;       // wave spawn (waves need it)
  std::int64_t start_gold = 150;      // >= 0
  Status validate() const;
};

// Default RTS level: wall with a gap, 6 player units
// west, 4 enemy guards + enemy base east. Win =
// destroy enemy base. Lose = base destroyed/timeout.
RtsTdLevelDesc rtstd_default_rts_level();
// Default TD level: open field, spawn west, base
// east, 2 starting units, 3 waves. Win = clear all
// waves. Lose = base destroyed/timeout.
RtsTdLevelDesc rtstd_default_td_level();

enum class RtsTdPhase : std::uint32_t {
  Playing = 0,
  Won = 1,
  Lost = 2,
};
const char* to_string(RtsTdPhase phase);

enum class RtsTdOrderKind : std::uint32_t {
  Move = 0,        // go, ignore enemies en route
  AttackMove = 1,  // go, engage enemies in aggro
  Stop = 2,        // clear queue, hold position
};

struct RtsTdUnit {
  std::uint64_t id = 0;
  bool player = true;
  double x = 0.0, y = 0.0;
  double hp = 0.0, max_hp = 0.0;
  double damage = 0.0, speed = 0.0;  // per-unit (waves differ)
  bool alive = true;
  std::size_t queued_orders = 0;  // mirror for tests/evidence
};

struct RtsTdTower {
  std::int64_t cell = -1;
  double cooldown = 0.0;
  std::uint64_t shots = 0, kills = 0;
};

// B16-01 pathfinding service (WF-M7-BATCH15-REVIEW-001):
// per-frame request budget amortization, path cache keyed
// by (start, goal) validated against obstacle_version,
// explicit cancel + stale discard. Total work is not
// hidden: stats count every enqueue/serve/discard and
// A* expansions; budget only spreads it across frames.
struct RtsTdPathServiceConfig {
  std::int64_t max_requests_per_frame = 128;   // > 0
  std::int64_t max_expansions_per_frame = 60000;  // > 0
  bool cache_enabled = true;
  std::size_t cache_capacity = 8192;  // entries, > 0
  // A7 PATH-QUEUE-BOUNDS: hard pending bound. When full,
  // enqueue defers (path_dirty stays set, retried next
  // frame in unit-index order); never drops the order.
  std::int64_t max_pending_requests = 4096;  // > 0
  Status validate() const;
};
struct RtsTdPathStats {
  std::uint64_t requests_enqueued = 0;
  std::uint64_t requests_served = 0;
  std::uint64_t cache_hits = 0;
  std::uint64_t cache_misses = 0;
  std::uint64_t stale_discarded = 0;   // goal/version moved on
  std::uint64_t cancelled = 0;         // Stop / superseded order
  std::uint64_t expansions_total = 0;  // A* nodes expanded
  std::uint64_t cache_invalidations = 0;
  std::int64_t pending = 0;
  std::uint64_t backpressure_deferred = 0;  // A7 bound hits
  std::int64_t max_pending_observed = 0;
  std::uint64_t max_wait_frames = 0;  // A7 tail latency
  std::size_t cache_entries = 0;
  std::uint64_t obstacle_version = 0;
};
// Profiler split of the last simulated frame (wall-clock
// measurement aid; never feeds simulation state/hash).
struct RtsTdFrameProfile {
  double path_ms = 0.0;
  double waves_ms = 0.0;
  double production_ms = 0.0;
  double units_ms = 0.0;
  double towers_ms = 0.0;
  double total_ms = 0.0;
  std::int64_t path_requests_served = 0;
  std::int64_t path_pending_after = 0;
};

class RtsTdSession {
 public:
  static Result<RtsTdSession> create(const RtsTdLevelDesc& desc);
  // One fixed step dt=1/60. Terminal phases sticky.
  // Pause contract: while paused, frames are inert
  // except pause_toggle resumes; toggling pause
  // itself does not advance the simulation.
  Status frame(bool pause_toggle = false);
  Status restart();
  Status apply_config_edit(const RtsTdConfig& config);
  const RtsTdConfig& config() const { return desc_.config; }

  // Selection (player units only). Box select returns
  // the selected count; illegal box is named rejection.
  Result<std::int64_t> select_box(double x0, double y0, double x1,
                                  double y1);
  Status select_ids(const std::vector<std::uint64_t>& ids);
  void clear_selection() { selection_.clear(); }
  const std::vector<std::uint64_t>& selection() const {
    return selection_;
  }

  // Commands apply to the current selection (or the
  // given ids). queue=true appends (shift-queue),
  // otherwise replaces the queue. Illegal target /
  // empty selection / unknown id: named rejection,
  // queues untouched.
  Status issue_order(RtsTdOrderKind kind, double x, double y,
                     bool queue = false);
  Status issue_order_ids(const std::vector<std::uint64_t>& ids,
                         RtsTdOrderKind kind, double x, double y,
                         bool queue = false);

  // Economy / construction. Tower occupies and blocks
  // its cell (dynamic obstacle). Rejected when gold is
  // short, cell occupied/blocked/out of bounds, or the
  // tower would fully block the spawn->base path
  // (classic TD rule) / enemy-base reachability.
  Status build_tower(std::int64_t cell_x, std::int64_t cell_y);
  Status train_unit();  // production queue at player base
  Status start_next_wave();

  // Runtime dynamic obstacle toggle (non-tower cells).
  // Units whose path crosses it repath next frame.
  Status set_dynamic_obstacle(std::int64_t cell_x, std::int64_t cell_y,
                              bool blocked);
  bool cell_blocked(std::int64_t cell_x, std::int64_t cell_y) const;

  // Grid A* (4-dir). Returns cell path start..goal
  // inclusive, empty when unreachable. Exposed for
  // evidence/scale measurement.
  std::vector<std::int64_t> find_path(std::int64_t sx, std::int64_t sy,
                                      std::int64_t gx,
                                      std::int64_t gy) const;

  RtsTdPhase phase() const { return phase_; }
  bool paused() const { return paused_; }
  std::uint64_t steps() const { return steps_; }
  double elapsed_s() const { return elapsed_; }
  std::int64_t gold() const { return gold_; }
  double base_hp() const { return base_hp_; }
  double enemy_base_hp() const { return enemy_base_hp_; }
  std::int64_t wave_index() const { return wave_index_; }
  std::int64_t wave_total() const {
    return static_cast<std::int64_t>(desc_.waves.size());
  }
  bool wave_active() const { return wave_active_; }
  std::int64_t production_queued() const { return production_; }
  std::uint64_t kills() const { return kills_; }
  std::uint64_t losses() const { return losses_; }
  std::uint64_t repaths() const { return repaths_; }
  const std::vector<RtsTdUnit>& units() const { return units_; }
  const std::vector<RtsTdTower>& towers() const { return towers_; }
  std::int64_t alive_count(bool player) const;
  const RtsTdLevelDesc& level() const { return desc_; }
  std::uint64_t state_hash() const;
  // Rough resident-state estimate for scale records
  // (units + paths + grid), bytes. Measurement aid,
  // not an allocator accounting claim.
  std::uint64_t state_bytes_estimate() const;

  // Path service tuning (not part of save format;
  // simulation results are budget-independent, only the
  // frame a path lands on changes).
  Status set_path_service_config(const RtsTdPathServiceConfig& cfg);
  const RtsTdPathServiceConfig& path_service_config() const {
    return path_cfg_;
  }
  RtsTdPathStats path_stats() const;
  const RtsTdFrameProfile& last_frame_profile() const {
    return profile_;
  }

  std::string serialize_save() const;
  Status load_save(const std::string& text);

  // Cross-session binary persistence (A1, 2026-12-18),
  // isomorphic with the other six sessions: magic+
  // version+CRC32 via core serialization, supported
  // version exactly 1. Scope mirrors the text save
  // (config + session fields + units/orders + towers +
  // dynamic-blocked bits + selection); the level
  // description (grid/waves/bases) and path-service
  // tuning come from the live session, same as
  // load_save. Path queue/cache are runtime state and
  // are rebuilt (units restored path_dirty). Unknown
  // versions, corruption, and invalid/inconsistent
  // fields are named rejections retaining live state.
  // save_state uses the core atomic write helper
  // (unique temp sibling).
  static constexpr std::uint32_t kStateMagic = 0x57465254u;  // "WFRT"
  static constexpr std::uint32_t kStateVersion = 1;
  std::vector<std::uint8_t> serialize_state() const;
  Status restore_state(const std::vector<std::uint8_t>& bytes);
  Status save_state(const std::string& path) const;
  Status load_state(const std::string& path);

  std::string evidence_summary() const;

 private:
  struct Order {
    RtsTdOrderKind kind = RtsTdOrderKind::Move;
    double x = 0.0, y = 0.0;
  };
  struct UnitState {
    std::vector<Order> orders;
    std::vector<std::int64_t> path;  // remaining cells
    std::size_t path_pos = 0;
    double cooldown = 0.0;
    std::uint64_t target_id = 0;  // 0 = none
    bool path_dirty = true;
    std::uint64_t path_generation = 0;  // request validity tag
    bool path_pending = false;
    // A7: queued request identity for O(1) pending check
    // (was an O(queue) scan per dirty unit per frame).
    std::int64_t queued_goal_cell = -1;
    std::uint64_t queued_obstacle_version = 0;
    std::uint64_t queued_generation = 0;
  };
  struct PathRequest {
    std::size_t unit = 0;
    std::uint64_t generation = 0;
    std::int64_t start_cell = -1;
    std::int64_t goal_cell = -1;
    std::uint64_t obstacle_version = 0;
    std::uint64_t enqueue_step = 0;
  };
  struct PathCacheEntry {
    std::uint64_t obstacle_version = 0;
    std::vector<std::int64_t> path;
  };
  RtsTdSession() = default;
  void reset_state();
  bool in_bounds(std::int64_t x, std::int64_t y) const {
    return x >= 0 && y >= 0 && x < desc_.grid_w && y < desc_.grid_h;
  }
  std::int64_t cell_index(std::int64_t x, std::int64_t y) const {
    return y * desc_.grid_w + x;
  }
  bool passable(std::int64_t idx) const;
  std::uint64_t spawn_unit(bool player, double x, double y, double hp,
                           double damage, double speed);
  std::vector<std::int64_t> find_path_counted(
      std::int64_t sx, std::int64_t sy, std::int64_t gx,
      std::int64_t gy, std::uint64_t* expansions) const;
  void enqueue_dirty_path_requests();
  void serve_path_requests();
  void cancel_path_request(std::size_t i, bool count_cancelled);
  void bump_obstacle_version();
  void step_units(double dt);
  void step_towers(double dt);
  void step_waves(double dt);
  void step_production(double dt);
  void check_phase();

  RtsTdLevelDesc desc_;
  std::vector<RtsTdUnit> units_;
  std::vector<UnitState> ustate_;
  std::vector<RtsTdTower> towers_;
  std::vector<char> dynamic_blocked_;
  std::vector<std::uint64_t> selection_;
  std::uint64_t next_id_ = 1;
  std::int64_t gold_ = 0;
  double base_hp_ = 0.0, enemy_base_hp_ = 0.0;
  std::int64_t wave_index_ = 0;  // next wave to start
  bool wave_active_ = false;
  std::int64_t wave_spawned_ = 0;
  double wave_timer_ = 0.0;
  std::int64_t production_ = 0;
  double production_timer_ = 0.0;
  double elapsed_ = 0.0;
  bool paused_ = false;
  RtsTdPhase phase_ = RtsTdPhase::Playing;
  std::uint64_t steps_ = 0;
  std::uint64_t kills_ = 0, losses_ = 0, repaths_ = 0;
  RtsTdPathServiceConfig path_cfg_;
  std::deque<PathRequest> path_queue_;
  // A7-fix accounting: queued entries already counted as
  // cancelled/stale at lazy-cancel time, still physically
  // in path_queue_ awaiting discard at serve time. Live
  // pending = queue size - this count, so the identity
  // enqueued == served + cancelled + stale + pending
  // holds at all times (b16/b22/b24).
  std::int64_t path_accounted_queued_ = 0;
  std::unordered_map<std::uint64_t, PathCacheEntry> path_cache_;
  std::deque<std::uint64_t> path_cache_order_;  // FIFO eviction
  std::uint64_t obstacle_version_ = 0;
  RtsTdPathStats path_stats_;
  RtsTdFrameProfile profile_;
};

}  // namespace wf::framework
