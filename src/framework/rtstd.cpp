// rts_td runtime carrier (B15-01..05). See header.
#include "weftforge/framework/rtstd.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <queue>
#include <sstream>
#include <unordered_map>
#include <utility>

#include "weftforge/core/filesystem.h"
#include "weftforge/core/serialization.h"

namespace wf::framework {
namespace {
bool finite(double v) { return std::isfinite(v); }
Status bad(const char* m) {
  return make_error(ErrorCode::InvalidArgument, m);
}
std::uint64_t fnv1a(const std::string& s) {
  std::uint64_t h = 1469598103934665603ull;
  for (unsigned char c : s) {
    h ^= c;
    h *= 1099511628211ull;
  }
  return h;
}
std::string num(double v) {
  char buf[40];
  std::snprintf(buf, sizeof(buf), "%.17g", v);
  return buf;
}
constexpr double kDt = 1.0 / 60.0;
double dist2(double ax, double ay, double bx, double by) {
  const double dx = ax - bx, dy = ay - by;
  return dx * dx + dy * dy;
}
}  // namespace

Status RtsTdConfig::validate() const {
  if (!finite(unit_speed) || unit_speed <= 0.0)
    return bad("rtstd unit_speed must be > 0");
  if (!finite(unit_damage) || unit_damage <= 0.0)
    return bad("rtstd unit_damage must be > 0");
  if (!finite(unit_range) || unit_range <= 0.0)
    return bad("rtstd unit_range must be > 0");
  if (!finite(unit_cooldown_s) || unit_cooldown_s < 0.0)
    return bad("rtstd unit_cooldown_s must be >= 0");
  if (!finite(unit_hp) || unit_hp <= 0.0)
    return bad("rtstd unit_hp must be > 0");
  if (!finite(aggro_range) || aggro_range <= 0.0)
    return bad("rtstd aggro_range must be > 0");
  if (!finite(tower_damage) || tower_damage <= 0.0)
    return bad("rtstd tower_damage must be > 0");
  if (!finite(tower_range) || tower_range <= 0.0)
    return bad("rtstd tower_range must be > 0");
  if (!finite(tower_cooldown_s) || tower_cooldown_s < 0.0)
    return bad("rtstd tower_cooldown_s must be >= 0");
  if (tower_cost < 0) return bad("rtstd tower_cost must be >= 0");
  if (unit_cost < 0) return bad("rtstd unit_cost must be >= 0");
  if (!finite(train_time_s) || train_time_s <= 0.0)
    return bad("rtstd train_time_s must be > 0");
  if (kill_bounty < 0) return bad("rtstd kill_bounty must be >= 0");
  if (!finite(time_limit_s) || time_limit_s <= 0.0)
    return bad("rtstd time_limit_s must be > 0");
  return ok_status();
}

Status RtsTdWaveDesc::validate() const {
  if (count <= 0) return bad("rtstd wave count must be > 0");
  if (!finite(hp) || hp <= 0.0) return bad("rtstd wave hp must be > 0");
  if (!finite(damage) || damage <= 0.0)
    return bad("rtstd wave damage must be > 0");
  if (!finite(speed) || speed <= 0.0)
    return bad("rtstd wave speed must be > 0");
  if (!finite(spawn_interval_s) || spawn_interval_s <= 0.0)
    return bad("rtstd wave spawn_interval_s must be > 0");
  return ok_status();
}

Status RtsTdLevelDesc::validate() const {
  if (auto s = config.validate(); !s) return s;
  if (grid_w < 4 || grid_w > 256 || grid_h < 4 || grid_h > 256)
    return bad("rtstd grid dimensions must be 4..256");
  const std::int64_t cells = grid_w * grid_h;
  for (std::int64_t c : blocked)
    if (c < 0 || c >= cells) return bad("rtstd blocked cell out of range");
  if (base_cell < 0 || base_cell >= cells)
    return bad("rtstd base_cell required and in range");
  if (!finite(base_hp) || base_hp <= 0.0)
    return bad("rtstd base_hp must be > 0");
  if (enemy_base_cell >= cells)
    return bad("rtstd enemy_base_cell out of range");
  if (enemy_base_cell >= 0 &&
      (!finite(enemy_base_hp) || enemy_base_hp <= 0.0))
    return bad("rtstd enemy_base_hp must be > 0");
  if (!waves.empty()) {
    if (spawn_cell < 0 || spawn_cell >= cells)
      return bad("rtstd waves require spawn_cell in range");
    for (const auto& w : waves)
      if (auto s = w.validate(); !s) return s;
  }
  if (start_gold < 0) return bad("rtstd start_gold must be >= 0");
  for (const auto& u : units) {
    if (!finite(u.x) || !finite(u.y) || u.x < 0.0 || u.y < 0.0 ||
        u.x >= static_cast<double>(grid_w) ||
        u.y >= static_cast<double>(grid_h))
      return bad("rtstd unit position out of bounds");
    if (u.hp < 0.0 || !finite(u.hp))
      return bad("rtstd unit hp must be >= 0");
  }
  return ok_status();
}

RtsTdLevelDesc rtstd_default_rts_level() {
  RtsTdLevelDesc d;
  d.grid_w = 32;
  d.grid_h = 24;
  // Vertical wall x=16 with gap at y=11..12.
  for (std::int64_t y = 0; y < d.grid_h; ++y)
    if (y != 11 && y != 12) d.blocked.push_back(y * d.grid_w + 16);
  d.base_cell = 11 * d.grid_w + 2;
  d.enemy_base_cell = 11 * d.grid_w + 29;
  d.enemy_base_hp = 200.0;
  for (int i = 0; i < 6; ++i)
    d.units.push_back({true, 4.5, 8.5 + i * 1.2, 0.0});
  for (int i = 0; i < 4; ++i)
    d.units.push_back({false, 26.5, 9.5 + i * 1.2, 0.0});
  return d;
}

RtsTdLevelDesc rtstd_default_td_level() {
  RtsTdLevelDesc d;
  d.grid_w = 32;
  d.grid_h = 24;
  d.spawn_cell = 11 * d.grid_w + 0;
  d.base_cell = 11 * d.grid_w + 30;
  d.base_hp = 300.0;
  d.units.push_back({true, 24.5, 10.5, 0.0});
  d.units.push_back({true, 24.5, 12.5, 0.0});
  d.waves = {{5, 40.0, 6.0, 1.6, 1.0},
             {8, 55.0, 7.0, 1.8, 0.8},
             {10, 75.0, 8.0, 2.0, 0.7}};
  return d;
}

const char* to_string(RtsTdPhase phase) {
  switch (phase) {
    case RtsTdPhase::Playing: return "playing";
    case RtsTdPhase::Won: return "won";
    case RtsTdPhase::Lost: return "lost";
  }
  return "unknown";
}

bool RtsTdSession::passable(std::int64_t idx) const {
  if (idx < 0 || idx >= desc_.grid_w * desc_.grid_h) return false;
  if (idx == desc_.base_cell || idx == desc_.enemy_base_cell)
    return true;  // bases are attack targets, enterable ring handled by range
  if (dynamic_blocked_[static_cast<std::size_t>(idx)]) return false;
  for (std::int64_t c : desc_.blocked)
    if (c == idx) return false;
  for (const auto& t : towers_)
    if (t.cell == idx) return false;
  return true;
}

bool RtsTdSession::cell_blocked(std::int64_t x, std::int64_t y) const {
  if (!in_bounds(x, y)) return true;
  return !passable(cell_index(x, y));
}

std::vector<std::int64_t> RtsTdSession::find_path(
    std::int64_t sx, std::int64_t sy, std::int64_t gx,
    std::int64_t gy) const {
  std::uint64_t expansions = 0;
  return find_path_counted(sx, sy, gx, gy, &expansions);
}

std::vector<std::int64_t> RtsTdSession::find_path_counted(
    std::int64_t sx, std::int64_t sy, std::int64_t gx,
    std::int64_t gy, std::uint64_t* expansions) const {
  *expansions = 0;
  if (!in_bounds(sx, sy) || !in_bounds(gx, gy)) return {};
  const std::int64_t w = desc_.grid_w, h = desc_.grid_h;
  const std::int64_t start = sy * w + sx, goal = gy * w + gx;
  if (!passable(goal)) return {};
  if (start == goal) return {start};
  const std::int64_t n = w * h;
  std::vector<std::int64_t> came(static_cast<std::size_t>(n), -2);
  std::vector<double> g(static_cast<std::size_t>(n), 1e100);
  auto heur = [&](std::int64_t idx) {
    return static_cast<double>(std::llabs(idx % w - gx) +
                               std::llabs(idx / w - gy));
  };
  using Node = std::pair<double, std::int64_t>;
  std::priority_queue<Node, std::vector<Node>, std::greater<Node>> open;
  g[static_cast<std::size_t>(start)] = 0.0;
  came[static_cast<std::size_t>(start)] = -1;
  open.push({heur(start), start});
  const std::int64_t dx[4] = {1, -1, 0, 0};
  const std::int64_t dy[4] = {0, 0, 1, -1};
  while (!open.empty()) {
    const auto [f, cur] = open.top();
    open.pop();
    ++*expansions;
    if (cur == goal) break;
    if (f > g[static_cast<std::size_t>(cur)] + heur(cur) + 1e-9)
      continue;
    const std::int64_t cx = cur % w, cy = cur / w;
    for (int dir = 0; dir < 4; ++dir) {
      const std::int64_t nx = cx + dx[dir], ny = cy + dy[dir];
      if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
      const std::int64_t ni = ny * w + nx;
      if (!passable(ni)) continue;
      const double ng = g[static_cast<std::size_t>(cur)] + 1.0;
      if (ng < g[static_cast<std::size_t>(ni)] - 1e-9) {
        g[static_cast<std::size_t>(ni)] = ng;
        came[static_cast<std::size_t>(ni)] = cur;
        open.push({ng + heur(ni), ni});
      }
    }
  }
  if (came[static_cast<std::size_t>(goal)] == -2) return {};
  std::vector<std::int64_t> path;
  for (std::int64_t cur = goal; cur != -1;
       cur = came[static_cast<std::size_t>(cur)])
    path.push_back(cur);
  std::reverse(path.begin(), path.end());
  return path;
}

Result<RtsTdSession> RtsTdSession::create(const RtsTdLevelDesc& desc) {
  if (auto s = desc.validate(); !s) return s.error();
  RtsTdSession session;
  session.desc_ = desc;
  session.reset_state();
  return session;
}

void RtsTdSession::reset_state() {
  units_.clear();
  ustate_.clear();
  towers_.clear();
  selection_.clear();
  dynamic_blocked_.assign(
      static_cast<std::size_t>(desc_.grid_w * desc_.grid_h), 0);
  next_id_ = 1;
  gold_ = desc_.start_gold;
  base_hp_ = desc_.base_hp;
  enemy_base_hp_ =
      desc_.enemy_base_cell >= 0 ? desc_.enemy_base_hp : 0.0;
  wave_index_ = 0;
  wave_active_ = false;
  wave_spawned_ = 0;
  wave_timer_ = 0.0;
  production_ = 0;
  production_timer_ = 0.0;
  elapsed_ = 0.0;
  paused_ = false;
  phase_ = RtsTdPhase::Playing;
  steps_ = 0;
  kills_ = losses_ = repaths_ = 0;
  path_queue_.clear();
  path_accounted_queued_ = 0;
  path_cache_.clear();
  path_cache_order_.clear();
  obstacle_version_ = 0;
  path_stats_ = RtsTdPathStats{};
  profile_ = RtsTdFrameProfile{};
  for (const auto& u : desc_.units) {
    const double hp = u.hp > 0.0 ? u.hp : desc_.config.unit_hp;
    spawn_unit(u.player, u.x, u.y, hp, desc_.config.unit_damage,
               desc_.config.unit_speed);
  }
}

std::uint64_t RtsTdSession::spawn_unit(bool player, double x, double y,
                                       double hp, double damage,
                                       double speed) {
  RtsTdUnit u;
  u.id = next_id_++;
  u.player = player;
  u.x = x;
  u.y = y;
  u.hp = u.max_hp = hp;
  u.damage = damage;
  u.speed = speed;
  units_.push_back(u);
  ustate_.emplace_back();
  return u.id;
}

Status RtsTdSession::restart() {
  reset_state();
  return ok_status();
}

Status RtsTdSession::apply_config_edit(const RtsTdConfig& config) {
  if (auto s = config.validate(); !s) return s;
  desc_.config = config;
  return ok_status();
}

Result<std::int64_t> RtsTdSession::select_box(double x0, double y0,
                                              double x1, double y1) {
  if (!finite(x0) || !finite(y0) || !finite(x1) || !finite(y1))
    return bad("rtstd select_box coordinates must be finite").error();
  const double lo_x = std::min(x0, x1), hi_x = std::max(x0, x1);
  const double lo_y = std::min(y0, y1), hi_y = std::max(y0, y1);
  selection_.clear();
  for (const auto& u : units_)
    if (u.alive && u.player && u.x >= lo_x && u.x <= hi_x &&
        u.y >= lo_y && u.y <= hi_y)
      selection_.push_back(u.id);
  return static_cast<std::int64_t>(selection_.size());
}

Status RtsTdSession::select_ids(
    const std::vector<std::uint64_t>& ids) {
  for (std::uint64_t id : ids) {
    bool found = false;
    for (const auto& u : units_)
      if (u.id == id && u.alive && u.player) found = true;
    if (!found)
      return make_error(ErrorCode::NotFound,
                        "rtstd select_ids unknown player unit id");
  }
  selection_ = ids;
  return ok_status();
}

Status RtsTdSession::issue_order(RtsTdOrderKind kind, double x, double y,
                                 bool queue) {
  return issue_order_ids(selection_, kind, x, y, queue);
}

Status RtsTdSession::issue_order_ids(
    const std::vector<std::uint64_t>& ids, RtsTdOrderKind kind,
    double x, double y, bool queue) {
  if (ids.empty()) return bad("rtstd order with empty selection");
  if (kind != RtsTdOrderKind::Stop &&
      (!finite(x) || !finite(y) || x < 0.0 || y < 0.0 ||
       x >= static_cast<double>(desc_.grid_w) ||
       y >= static_cast<double>(desc_.grid_h)))
    return bad("rtstd order target out of bounds");
  // Validate all ids before mutating any queue.
  std::vector<std::size_t> idx;
  for (std::uint64_t id : ids) {
    std::size_t found = units_.size();
    for (std::size_t i = 0; i < units_.size(); ++i)
      if (units_[i].id == id && units_[i].alive && units_[i].player)
        found = i;
    if (found == units_.size())
      return make_error(ErrorCode::NotFound,
                        "rtstd order unknown player unit id");
    idx.push_back(found);
  }
  for (std::size_t i : idx) {
    auto& st = ustate_[i];
    if (kind == RtsTdOrderKind::Stop) {
      cancel_path_request(i, true);
      st.path_dirty = false;
      st.orders.clear();
      st.path.clear();
      st.path_pos = 0;
      st.target_id = 0;
    } else {
      if (!queue) {
        cancel_path_request(i, true);
        st.orders.clear();
        st.path.clear();
        st.path_pos = 0;
      }
      st.orders.push_back({kind, x, y});
      if (!queue || st.orders.size() == 1) st.path_dirty = true;
    }
    units_[i].queued_orders = st.orders.size();
  }
  return ok_status();
}

Status RtsTdSession::build_tower(std::int64_t cx, std::int64_t cy) {
  if (phase_ != RtsTdPhase::Playing)
    return bad("rtstd build_tower after terminal phase");
  if (!in_bounds(cx, cy)) return bad("rtstd tower cell out of bounds");
  const std::int64_t cell = cell_index(cx, cy);
  if (cell == desc_.base_cell || cell == desc_.enemy_base_cell ||
      cell == desc_.spawn_cell)
    return bad("rtstd tower cell reserved");
  if (!passable(cell)) return bad("rtstd tower cell blocked/occupied");
  for (const auto& u : units_)
    if (u.alive && static_cast<std::int64_t>(u.x) == cx &&
        static_cast<std::int64_t>(u.y) == cy)
      return bad("rtstd tower cell occupied by unit");
  if (gold_ < desc_.config.tower_cost)
    return bad("rtstd insufficient gold for tower");
  // TD rule: never fully block spawn->base (or base reach).
  towers_.push_back({cell, 0.0, 0, 0});
  bool reachable = true;
  if (!desc_.waves.empty()) {
    reachable = !find_path(desc_.spawn_cell % desc_.grid_w,
                           desc_.spawn_cell / desc_.grid_w,
                           desc_.base_cell % desc_.grid_w,
                           desc_.base_cell / desc_.grid_w)
                     .empty();
  }
  if (!reachable) {
    towers_.pop_back();
    return bad("rtstd tower would fully block wave path");
  }
  gold_ -= desc_.config.tower_cost;
  bump_obstacle_version();
  for (auto& st : ustate_) st.path_dirty = true;
  return ok_status();
}

Status RtsTdSession::train_unit() {
  if (phase_ != RtsTdPhase::Playing)
    return bad("rtstd train_unit after terminal phase");
  if (gold_ < desc_.config.unit_cost)
    return bad("rtstd insufficient gold to train unit");
  gold_ -= desc_.config.unit_cost;
  if (production_ == 0) production_timer_ = desc_.config.train_time_s;
  ++production_;
  return ok_status();
}

Status RtsTdSession::start_next_wave() {
  if (desc_.waves.empty()) return bad("rtstd level has no waves");
  if (wave_active_) return bad("rtstd wave already active");
  if (wave_index_ >= wave_total())
    return bad("rtstd no waves remaining");
  wave_active_ = true;
  wave_spawned_ = 0;
  wave_timer_ = 0.0;
  return ok_status();
}

Status RtsTdSession::set_dynamic_obstacle(std::int64_t cx,
                                           std::int64_t cy,
                                           bool blocked) {
  if (!in_bounds(cx, cy))
    return bad("rtstd dynamic obstacle out of bounds");
  const std::int64_t cell = cell_index(cx, cy);
  if (cell == desc_.base_cell || cell == desc_.enemy_base_cell ||
      cell == desc_.spawn_cell)
    return bad("rtstd dynamic obstacle on reserved cell");
  for (const auto& t : towers_)
    if (t.cell == cell)
      return bad("rtstd dynamic obstacle on tower cell");
  const bool changed =
      (dynamic_blocked_[static_cast<std::size_t>(cell)] != 0) != blocked;
  dynamic_blocked_[static_cast<std::size_t>(cell)] = blocked ? 1 : 0;
  if (changed) bump_obstacle_version();
  for (auto& st : ustate_) st.path_dirty = true;
  return ok_status();
}

Status RtsTdPathServiceConfig::validate() const {
  if (max_requests_per_frame <= 0)
    return bad("rtstd path max_requests_per_frame must be > 0");
  if (max_expansions_per_frame <= 0)
    return bad("rtstd path max_expansions_per_frame must be > 0");
  if (cache_capacity == 0)
    return bad("rtstd path cache_capacity must be > 0");
  if (max_pending_requests <= 0)
    return bad("rtstd path max_pending_requests must be > 0");
  return ok_status();
}

Status RtsTdSession::set_path_service_config(
    const RtsTdPathServiceConfig& cfg) {
  if (auto s = cfg.validate(); !s) return s;
  path_cfg_ = cfg;
  return ok_status();
}

RtsTdPathStats RtsTdSession::path_stats() const {
  RtsTdPathStats out = path_stats_;
  out.pending = static_cast<std::int64_t>(path_queue_.size()) -
                path_accounted_queued_;  // live pending only
  out.cache_entries = path_cache_.size();
  out.obstacle_version = obstacle_version_;
  return out;
}

void RtsTdSession::bump_obstacle_version() {
  ++obstacle_version_;
  if (!path_cache_.empty()) ++path_stats_.cache_invalidations;
  path_cache_.clear();
  path_cache_order_.clear();
}

void RtsTdSession::cancel_path_request(std::size_t i,
                                       bool count_cancelled) {
  auto& st = ustate_[i];
  ++st.path_generation;  // any queued entry is now stale
  if (!st.path_pending) return;
  st.path_pending = false;
  // A7 PATH-THROUGHPUT: lazy cancellation. The queued
  // entry stays and is discarded at serve time
  // (generation mismatch); the old O(queue) rebuild per
  // cancel made mass repath quadratic.
  // A7-fix: this entry is accounted exactly once, here
  // (cancelled, or stale via the enqueue-mismatch caller
  // which increments stale_discarded itself). Serve time
  // must not count it again; generation mismatch is the
  // already-accounted marker (only cancel bumps it).
  ++path_accounted_queued_;
  if (count_cancelled) ++path_stats_.cancelled;
}

void RtsTdSession::enqueue_dirty_path_requests() {
  for (std::size_t i = 0; i < units_.size(); ++i) {
    auto& st = ustate_[i];
    if (!units_[i].alive || !st.path_dirty || st.orders.empty())
      continue;
    const Order& o = st.orders.front();
    const std::int64_t start = cell_index(
        static_cast<std::int64_t>(units_[i].x),
        static_cast<std::int64_t>(units_[i].y));
    const std::int64_t goal = cell_index(
        static_cast<std::int64_t>(o.x), static_cast<std::int64_t>(o.y));
    if (st.path_pending) {
      // Already queued: keep it only if it still matches
      // the current goal and obstacle version (A7 O(1)
      // identity check, no queue scan).
      if (st.queued_goal_cell == goal &&
          st.queued_obstacle_version == obstacle_version_ &&
          st.queued_generation == st.path_generation)
        continue;
      cancel_path_request(i, false);
      ++path_stats_.stale_discarded;
    }
    if (static_cast<std::int64_t>(path_queue_.size()) -
            path_accounted_queued_ >=
        path_cfg_.max_pending_requests) {
      // A7 backpressure: defer, order retained via
      // path_dirty; retried next frame.
      ++path_stats_.backpressure_deferred;
      continue;
    }
    PathRequest r;
    r.unit = i;
    r.generation = st.path_generation;
    r.start_cell = start;
    r.goal_cell = goal;
    r.obstacle_version = obstacle_version_;
    r.enqueue_step = steps_;
    path_queue_.push_back(r);
    st.path_pending = true;
    st.queued_goal_cell = goal;
    st.queued_obstacle_version = obstacle_version_;
    st.queued_generation = st.path_generation;
    path_stats_.max_pending_observed = std::max(
        path_stats_.max_pending_observed,
        static_cast<std::int64_t>(path_queue_.size()) -
            path_accounted_queued_);
    ++path_stats_.requests_enqueued;
  }
}

void RtsTdSession::serve_path_requests() {
  std::int64_t served = 0;
  std::uint64_t expansions_frame = 0;
  while (!path_queue_.empty() &&
         served < path_cfg_.max_requests_per_frame) {
    // Expansion budget: always serve at least one request
    // so the queue provably drains (no starvation).
    if (served > 0 &&
        expansions_frame >=
            static_cast<std::uint64_t>(
                path_cfg_.max_expansions_per_frame))
      break;
    const PathRequest r = path_queue_.front();
    path_queue_.pop_front();
    if (r.unit >= units_.size()) {
      ++path_stats_.stale_discarded;
      continue;
    }
    auto& st = ustate_[r.unit];
    // A7 lazy cancel: a stale entry must not clear the
    // pending flag of a newer queued request.
    if (r.generation == st.queued_generation)
      st.path_pending = false;
    if (steps_ >= r.enqueue_step)
      path_stats_.max_wait_frames = std::max(
          path_stats_.max_wait_frames, steps_ - r.enqueue_step);
    const bool stale =
        !units_[r.unit].alive || st.orders.empty() ||
        r.generation != st.path_generation ||
        r.obstacle_version != obstacle_version_ ||
        r.goal_cell !=
            cell_index(static_cast<std::int64_t>(st.orders.front().x),
                       static_cast<std::int64_t>(st.orders.front().y));
    if (stale) {
      if (r.generation != st.path_generation) {
        // Already accounted at lazy-cancel time (cancelled
        // or stale); do not double-count (A7-fix b22/b24).
        if (path_accounted_queued_ > 0) --path_accounted_queued_;
      } else {
        ++path_stats_.stale_discarded;
      }
      continue;  // path_dirty stays set; re-enqueued fresh
    }
    const std::uint64_t key =
        (static_cast<std::uint64_t>(
             static_cast<std::uint32_t>(r.start_cell))
         << 32) |
        static_cast<std::uint32_t>(r.goal_cell);
    std::vector<std::int64_t> path;
    bool hit = false;
    if (path_cfg_.cache_enabled) {
      auto it = path_cache_.find(key);
      if (it != path_cache_.end() &&
          it->second.obstacle_version == obstacle_version_) {
        path = it->second.path;
        hit = true;
        ++path_stats_.cache_hits;
      } else {
        ++path_stats_.cache_misses;
      }
    }
    if (!hit) {
      std::uint64_t expansions = 0;
      path = find_path_counted(
          r.start_cell % desc_.grid_w, r.start_cell / desc_.grid_w,
          r.goal_cell % desc_.grid_w, r.goal_cell / desc_.grid_w,
          &expansions);
      expansions_frame += expansions;
      path_stats_.expansions_total += expansions;
      if (path_cfg_.cache_enabled) {
        if (path_cache_.find(key) == path_cache_.end())
          path_cache_order_.push_back(key);
        path_cache_[key] = {obstacle_version_, path};
        while (path_cache_.size() > path_cfg_.cache_capacity &&
               !path_cache_order_.empty()) {
          path_cache_.erase(path_cache_order_.front());
          path_cache_order_.pop_front();
        }
      }
    }
    st.path_dirty = false;
    st.path.clear();
    st.path_pos = 0;
    if (path.size() > 1) {
      st.path = std::move(path);
      st.path_pos = 1;  // skip current cell
    }
    ++repaths_;
    ++path_stats_.requests_served;
    ++served;
  }
  profile_.path_requests_served = served;
  profile_.path_pending_after =
      static_cast<std::int64_t>(path_queue_.size()) -
      path_accounted_queued_;  // live pending (A7-fix)
}

void RtsTdSession::step_waves(double dt) {
  if (!wave_active_) return;
  const RtsTdWaveDesc& w =
      desc_.waves[static_cast<std::size_t>(wave_index_)];
  wave_timer_ -= dt;
  while (wave_spawned_ < w.count && wave_timer_ <= 0.0) {
    const double sx = static_cast<double>(desc_.spawn_cell % desc_.grid_w) + 0.5;
    const double sy = static_cast<double>(desc_.spawn_cell / desc_.grid_w) + 0.5;
    const std::uint64_t id =
        spawn_unit(false, sx, sy, w.hp, w.damage, w.speed);
    // Wave units attack-move on the player base.
    ustate_.back().orders.push_back(
        {RtsTdOrderKind::AttackMove,
         static_cast<double>(desc_.base_cell % desc_.grid_w) + 0.5,
         static_cast<double>(desc_.base_cell / desc_.grid_w) + 0.5});
    ustate_.back().path_dirty = true;
    units_.back().queued_orders = 1;
    (void)id;
    ++wave_spawned_;
    wave_timer_ += w.spawn_interval_s;
  }
  if (wave_spawned_ >= w.count && alive_count(false) == 0) {
    wave_active_ = false;
    ++wave_index_;
  }
}

void RtsTdSession::step_production(double dt) {
  if (production_ <= 0) return;
  production_timer_ -= dt;
  while (production_ > 0 && production_timer_ <= 0.0) {
    const double bx =
        static_cast<double>(desc_.base_cell % desc_.grid_w) + 0.5;
    const double by =
        static_cast<double>(desc_.base_cell / desc_.grid_w) + 0.5;
    spawn_unit(true, bx, by + 1.0, desc_.config.unit_hp,
               desc_.config.unit_damage, desc_.config.unit_speed);
    --production_;
    if (production_ > 0) production_timer_ += desc_.config.train_time_s;
  }
}

void RtsTdSession::step_towers(double dt) {
  const RtsTdConfig& cfg = desc_.config;
  for (auto& t : towers_) {
    t.cooldown -= dt;
    if (t.cooldown > 0.0) continue;
    const double tx = static_cast<double>(t.cell % desc_.grid_w) + 0.5;
    const double ty = static_cast<double>(t.cell / desc_.grid_w) + 0.5;
    std::size_t best = units_.size();
    double best_d2 = cfg.tower_range * cfg.tower_range;
    for (std::size_t i = 0; i < units_.size(); ++i) {
      const auto& u = units_[i];
      if (!u.alive || u.player) continue;
      const double d2 = dist2(tx, ty, u.x, u.y);
      if (d2 <= best_d2) {
        best_d2 = d2;
        best = i;
      }
    }
    if (best == units_.size()) continue;
    t.cooldown = cfg.tower_cooldown_s;
    ++t.shots;
    units_[best].hp -= cfg.tower_damage;
    if (units_[best].hp <= 0.0 && units_[best].alive) {
      units_[best].alive = false;
      ++t.kills;
      ++kills_;
      gold_ += cfg.kill_bounty;
    }
  }
}

void RtsTdSession::step_units(double dt) {
  const RtsTdConfig& cfg = desc_.config;
  const std::size_t n = units_.size();
  // Spatial hash, bucket = 4 cells, for acquisition +
  // separation. Rebuilt per frame: O(n).
  constexpr double kBucket = 4.0;
  std::unordered_map<std::int64_t, std::vector<std::size_t>> hash;
  hash.reserve(n * 2 + 16);
  auto bucket_key = [&](double x, double y) {
    const std::int64_t bx = static_cast<std::int64_t>(x / kBucket);
    const std::int64_t by = static_cast<std::int64_t>(y / kBucket);
    return by * 4096 + bx;
  };
  for (std::size_t i = 0; i < n; ++i)
    if (units_[i].alive) hash[bucket_key(units_[i].x, units_[i].y)].push_back(i);
  auto neighbors = [&](double x, double y, double radius,
                       auto&& fn) {
    const std::int64_t span =
        static_cast<std::int64_t>(radius / kBucket) + 1;
    const std::int64_t bx = static_cast<std::int64_t>(x / kBucket);
    const std::int64_t by = static_cast<std::int64_t>(y / kBucket);
    for (std::int64_t oy = -span; oy <= span; ++oy)
      for (std::int64_t ox = -span; ox <= span; ++ox) {
        auto it = hash.find((by + oy) * 4096 + (bx + ox));
        if (it == hash.end()) continue;
        for (std::size_t j : it->second) fn(j);
      }
  };

  std::vector<std::pair<double, double>> push(n, {0.0, 0.0});
  for (std::size_t i = 0; i < n; ++i) {
    auto& u = units_[i];
    auto& st = ustate_[i];
    if (!u.alive) continue;
    st.cooldown -= dt;
    const bool attack_move =
        st.orders.empty() ||
        st.orders.front().kind == RtsTdOrderKind::AttackMove;
    // Target acquisition (attack-move / idle defend).
    std::size_t target = n;
    if (attack_move) {
      double best_d2 = cfg.aggro_range * cfg.aggro_range;
      neighbors(u.x, u.y, cfg.aggro_range, [&](std::size_t j) {
        const auto& v = units_[j];
        if (!v.alive || v.player == u.player || j == i) return;
        const double d2 = dist2(u.x, u.y, v.x, v.y);
        if (d2 <= best_d2) {
          best_d2 = d2;
          target = j;
        }
      });
    }
    st.target_id = target < n ? units_[target].id : 0;
    const double range2 = cfg.unit_range * cfg.unit_range;
    bool acted = false;
    if (target < n && dist2(u.x, u.y, units_[target].x,
                            units_[target].y) <= range2) {
      acted = true;  // in range: fight, do not move
      if (st.cooldown <= 0.0) {
        st.cooldown = cfg.unit_cooldown_s;
        const double dmg = u.player ? cfg.unit_damage : u.damage;
        units_[target].hp -= dmg;
        if (units_[target].hp <= 0.0 && units_[target].alive) {
          units_[target].alive = false;
          if (u.player) {
            ++kills_;
            gold_ += cfg.kill_bounty;
          } else {
            ++losses_;
          }
        }
      }
    }
    // Base attack: opposing base in range and no unit
    // target in range.
    if (!acted && attack_move) {
      const std::int64_t foe_base =
          u.player ? desc_.enemy_base_cell : desc_.base_cell;
      if (foe_base >= 0) {
        const double bx =
            static_cast<double>(foe_base % desc_.grid_w) + 0.5;
        const double by =
            static_cast<double>(foe_base / desc_.grid_w) + 0.5;
        const double brange = cfg.unit_range + 0.6;
        if (dist2(u.x, u.y, bx, by) <= brange * brange) {
          acted = true;
          if (st.cooldown <= 0.0) {
            st.cooldown = cfg.unit_cooldown_s;
            const double dmg = u.player ? cfg.unit_damage : u.damage;
            if (u.player)
              enemy_base_hp_ -= dmg;
            else
              base_hp_ -= dmg;
          }
        }
      }
    }
    if (acted) continue;
    // Movement: chase target, else follow order path.
    double goal_x = 0.0, goal_y = 0.0;
    bool have_goal = false;
    if (target < n) {
      goal_x = units_[target].x;
      goal_y = units_[target].y;
      have_goal = true;
    } else if (!st.orders.empty()) {
      // Path lands via the budgeted service at frame
      // start; unserved units hold position this frame.
      if (st.path_dirty) continue;
      if (st.path_pos < st.path.size()) {
        const std::int64_t cell = st.path[st.path_pos];
        goal_x = static_cast<double>(cell % desc_.grid_w) + 0.5;
        goal_y = static_cast<double>(cell / desc_.grid_w) + 0.5;
        have_goal = true;
        if (dist2(u.x, u.y, goal_x, goal_y) < 0.04) {
          ++st.path_pos;
          continue;
        }
      } else {
        goal_x = st.orders.front().x;
        goal_y = st.orders.front().y;
        have_goal = true;
        if (dist2(u.x, u.y, goal_x, goal_y) < 0.09) {
          st.orders.erase(st.orders.begin());
          st.path_dirty = true;
          u.queued_orders = st.orders.size();
          continue;
        }
      }
    }
    if (!have_goal) continue;
    const double dx = goal_x - u.x, dy = goal_y - u.y;
    const double d = std::sqrt(dx * dx + dy * dy);
    if (d < 1e-9) continue;
    const double speed = u.player ? cfg.unit_speed : u.speed;
    const double step = std::min(d, speed * dt);
    const double nx = u.x + dx / d * step;
    const double ny = u.y + dy / d * step;
    // Never enter a blocked cell (dynamic obstacle may
    // have appeared on the path): repath instead.
    if (!passable(cell_index(static_cast<std::int64_t>(nx),
                             static_cast<std::int64_t>(ny))) &&
        cell_index(static_cast<std::int64_t>(nx),
                   static_cast<std::int64_t>(ny)) !=
            cell_index(static_cast<std::int64_t>(u.x),
                       static_cast<std::int64_t>(u.y))) {
      st.path_dirty = true;
      continue;
    }
    u.x = nx;
    u.y = ny;
    // Separation-lite via hash neighbors.
    neighbors(u.x, u.y, 0.6, [&](std::size_t j) {
      if (j == i || !units_[j].alive) return;
      const double ddx = u.x - units_[j].x;
      const double ddy = u.y - units_[j].y;
      const double dd2 = ddx * ddx + ddy * ddy;
      if (dd2 > 1e-9 && dd2 < 0.36) {
        const double dd = std::sqrt(dd2);
        push[i].first += ddx / dd * (0.6 - dd) * 0.5;
        push[i].second += ddy / dd * (0.6 - dd) * 0.5;
      }
    });
  }
  for (std::size_t i = 0; i < n; ++i) {
    if (!units_[i].alive) continue;
    const double nx = units_[i].x + push[i].first;
    const double ny = units_[i].y + push[i].second;
    if (nx >= 0.0 && ny >= 0.0 &&
        nx < static_cast<double>(desc_.grid_w) &&
        ny < static_cast<double>(desc_.grid_h) &&
        passable(cell_index(static_cast<std::int64_t>(nx),
                            static_cast<std::int64_t>(ny))))
      units_[i].x = nx, units_[i].y = ny;
  }
}

void RtsTdSession::check_phase() {
  if (phase_ != RtsTdPhase::Playing) return;
  if (base_hp_ <= 0.0) {
    phase_ = RtsTdPhase::Lost;
    return;
  }
  if (desc_.enemy_base_cell >= 0 && enemy_base_hp_ <= 0.0) {
    phase_ = RtsTdPhase::Won;
    return;
  }
  if (!desc_.waves.empty() && wave_index_ >= wave_total() &&
      !wave_active_) {
    phase_ = RtsTdPhase::Won;
    return;
  }
  if (elapsed_ > desc_.config.time_limit_s) phase_ = RtsTdPhase::Lost;
}

Status RtsTdSession::frame(bool pause_toggle) {
  if (phase_ != RtsTdPhase::Playing) return ok_status();
  if (pause_toggle) {
    paused_ = !paused_;
    return ok_status();
  }
  if (paused_) return ok_status();
  elapsed_ += kDt;
  ++steps_;
  using Clock = std::chrono::steady_clock;
  auto ms_since = [](Clock::time_point a, Clock::time_point b) {
    return std::chrono::duration<double, std::milli>(b - a).count();
  };
  const auto t0 = Clock::now();
  step_waves(kDt);
  const auto t1 = Clock::now();
  step_production(kDt);
  const auto t2 = Clock::now();
  enqueue_dirty_path_requests();
  serve_path_requests();
  const auto t3 = Clock::now();
  step_units(kDt);
  const auto t4 = Clock::now();
  step_towers(kDt);
  const auto t5 = Clock::now();
  profile_.waves_ms = ms_since(t0, t1);
  profile_.production_ms = ms_since(t1, t2);
  profile_.path_ms = ms_since(t2, t3);
  profile_.units_ms = ms_since(t3, t4);
  profile_.towers_ms = ms_since(t4, t5);
  profile_.total_ms = ms_since(t0, t5);
  // Wave completion is also checked here so a wave
  // cleared by towers ends the same frame.
  if (wave_active_) {
    const RtsTdWaveDesc& w =
        desc_.waves[static_cast<std::size_t>(wave_index_)];
    if (wave_spawned_ >= w.count && alive_count(false) == 0) {
      wave_active_ = false;
      ++wave_index_;
    }
  }
  check_phase();
  return ok_status();
}

std::int64_t RtsTdSession::alive_count(bool player) const {
  std::int64_t count = 0;
  for (const auto& u : units_)
    if (u.alive && u.player == player) ++count;
  return count;
}

std::uint64_t RtsTdSession::state_bytes_estimate() const {
  std::uint64_t bytes =
      static_cast<std::uint64_t>(desc_.grid_w * desc_.grid_h);
  bytes += units_.size() * (sizeof(RtsTdUnit) + sizeof(UnitState));
  for (const auto& st : ustate_)
    bytes += (st.path.size() + st.orders.size() * 4) * 8;
  bytes += towers_.size() * sizeof(RtsTdTower);
  return bytes;
}

std::uint64_t RtsTdSession::state_hash() const {
  std::ostringstream body;
  body << steps_ << ' ' << num(elapsed_) << ' ' << gold_ << ' '
       << num(base_hp_) << ' ' << num(enemy_base_hp_) << ' '
       << wave_index_ << ' ' << (wave_active_ ? 1 : 0) << ' '
       << wave_spawned_ << ' ' << num(wave_timer_) << ' '
       << production_ << ' ' << num(production_timer_) << ' '
       << next_id_ << ' ' << kills_ << ' ' << losses_ << ' '
       << static_cast<std::uint32_t>(phase_) << ' '
       << (paused_ ? 1 : 0) << '\n';
  for (std::size_t i = 0; i < units_.size(); ++i) {
    const auto& u = units_[i];
    body << u.id << ' ' << (u.player ? 1 : 0) << ' ' << num(u.x)
         << ' ' << num(u.y) << ' ' << num(u.hp) << ' '
         << (u.alive ? 1 : 0) << ' ' << ustate_[i].orders.size()
         << ' ' << num(ustate_[i].cooldown) << '\n';
    for (const auto& o : ustate_[i].orders)
      body << static_cast<std::uint32_t>(o.kind) << ' ' << num(o.x)
           << ' ' << num(o.y) << '\n';
  }
  for (const auto& t : towers_)
    body << "t " << t.cell << ' ' << num(t.cooldown) << ' ' << t.shots
         << ' ' << t.kills << '\n';
  for (char b : dynamic_blocked_) body << (b ? '1' : '0');
  body << '\n';
  return fnv1a(body.str());
}

std::string RtsTdSession::serialize_save() const {
  std::ostringstream body;
  body << "wf-rtstd-save v1\n";
  const RtsTdConfig& c = desc_.config;
  body << "config " << num(c.unit_speed) << ' ' << num(c.unit_damage)
       << ' ' << num(c.unit_range) << ' ' << num(c.unit_cooldown_s)
       << ' ' << num(c.unit_hp) << ' ' << num(c.aggro_range) << ' '
       << num(c.tower_damage) << ' ' << num(c.tower_range) << ' '
       << num(c.tower_cooldown_s) << ' ' << c.tower_cost << ' '
       << c.unit_cost << ' ' << num(c.train_time_s) << ' '
       << c.kill_bounty << ' ' << num(c.time_limit_s) << "\n";
  body << "session " << steps_ << ' ' << num(elapsed_) << ' ' << gold_
       << ' ' << num(base_hp_) << ' ' << num(enemy_base_hp_) << ' '
       << wave_index_ << ' ' << (wave_active_ ? 1 : 0) << ' '
       << wave_spawned_ << ' ' << num(wave_timer_) << ' '
       << production_ << ' ' << num(production_timer_) << ' '
       << next_id_ << ' ' << kills_ << ' ' << losses_ << ' '
       << repaths_ << ' ' << static_cast<std::uint32_t>(phase_)
       << ' ' << (paused_ ? 1 : 0) << "\n";
  body << "units " << units_.size() << "\n";
  for (std::size_t i = 0; i < units_.size(); ++i) {
    const auto& u = units_[i];
    body << "unit " << u.id << ' ' << (u.player ? 1 : 0) << ' '
         << num(u.x) << ' ' << num(u.y) << ' ' << num(u.hp) << ' '
         << num(u.max_hp) << ' ' << num(u.damage) << ' '
         << num(u.speed) << ' ' << (u.alive ? 1 : 0) << ' '
         << num(ustate_[i].cooldown) << ' '
         << ustate_[i].orders.size() << "\n";
    for (const auto& o : ustate_[i].orders)
      body << "order " << static_cast<std::uint32_t>(o.kind) << ' '
           << num(o.x) << ' ' << num(o.y) << "\n";
  }
  body << "towers " << towers_.size() << "\n";
  for (const auto& t : towers_)
    body << "tower " << t.cell << ' ' << num(t.cooldown) << ' '
         << t.shots << ' ' << t.kills << "\n";
  body << "dynamic ";
  for (char b : dynamic_blocked_) body << (b ? '1' : '0');
  body << "\nselection " << selection_.size();
  for (std::uint64_t id : selection_) body << ' ' << id;
  body << "\n";
  const std::string text = body.str();
  std::ostringstream out;
  out << text << "checksum " << fnv1a(text) << "\n";
  return out.str();
}

Status RtsTdSession::load_save(const std::string& text) {
  const std::string marker = "\nchecksum ";
  const std::size_t pos = text.rfind(marker);
  if (pos == std::string::npos)
    return make_error(ErrorCode::ParseError,
                      "rtstd save checksum missing");
  const std::string body = text.substr(0, pos + 1);
  std::uint64_t stored = 0;
  {
    std::istringstream tail(text.substr(pos + marker.size()));
    std::string extra;
    if (!(tail >> stored) || (tail >> extra))
      return make_error(ErrorCode::ParseError,
                        "rtstd save checksum malformed");
  }
  if (stored != fnv1a(body))
    return make_error(ErrorCode::ChecksumMismatch,
                      "rtstd save checksum mismatch");
  auto created = RtsTdSession::create(desc_);
  if (!created.ok()) return created.error();
  RtsTdSession candidate = created.value();
  candidate.units_.clear();
  candidate.ustate_.clear();
  std::istringstream in(body);
  std::string line;
  if (!std::getline(in, line) || line != "wf-rtstd-save v1")
    return make_error(ErrorCode::ParseError,
                      "rtstd save header/version mismatch");
  bool saw_session = false, saw_units = false;
  std::int64_t expect_units = -1, expect_towers = -1;
  while (std::getline(in, line)) {
    std::istringstream ls(line);
    std::string kind;
    ls >> kind;
    if (kind == "config") {
      RtsTdConfig c;
      if (!(ls >> c.unit_speed >> c.unit_damage >> c.unit_range >>
            c.unit_cooldown_s >> c.unit_hp >> c.aggro_range >>
            c.tower_damage >> c.tower_range >> c.tower_cooldown_s >>
            c.tower_cost >> c.unit_cost >> c.train_time_s >>
            c.kill_bounty >> c.time_limit_s))
        return make_error(ErrorCode::ParseError,
                          "rtstd save config malformed");
      if (auto s = c.validate(); !s) return s;
      candidate.desc_.config = c;
    } else if (kind == "session") {
      std::uint32_t phase = 0;
      int wave_active = 0, paused = 0;
      if (!(ls >> candidate.steps_ >> candidate.elapsed_ >>
            candidate.gold_ >> candidate.base_hp_ >>
            candidate.enemy_base_hp_ >> candidate.wave_index_ >>
            wave_active >> candidate.wave_spawned_ >>
            candidate.wave_timer_ >> candidate.production_ >>
            candidate.production_timer_ >> candidate.next_id_ >>
            candidate.kills_ >> candidate.losses_ >>
            candidate.repaths_ >> phase >> paused) ||
          phase > 2 || !finite(candidate.elapsed_) ||
          !finite(candidate.base_hp_) || candidate.gold_ < 0 ||
          candidate.wave_index_ < 0 ||
          candidate.wave_index_ > candidate.wave_total())
        return make_error(ErrorCode::ParseError,
                          "rtstd save session malformed");
      candidate.phase_ = static_cast<RtsTdPhase>(phase);
      candidate.wave_active_ = wave_active != 0;
      candidate.paused_ = paused != 0;
      saw_session = true;
    } else if (kind == "units") {
      if (!(ls >> expect_units) || expect_units < 0)
        return make_error(ErrorCode::ParseError,
                          "rtstd save units malformed");
      saw_units = true;
    } else if (kind == "unit") {
      RtsTdUnit u;
      int player = 0, alive = 0;
      double cooldown = 0.0;
      std::size_t orders = 0;
      if (!(ls >> u.id >> player >> u.x >> u.y >> u.hp >> u.max_hp >>
            u.damage >> u.speed >> alive >> cooldown >> orders) ||
          !finite(u.x) || !finite(u.y) || !finite(u.hp) || u.id == 0)
        return make_error(ErrorCode::ParseError,
                          "rtstd save unit malformed");
      u.player = player != 0;
      u.alive = alive != 0;
      u.queued_orders = orders;
      candidate.units_.push_back(u);
      candidate.ustate_.emplace_back();
      candidate.ustate_.back().cooldown = cooldown;
      candidate.ustate_.back().path_dirty = true;
      for (std::size_t k = 0; k < orders; ++k) {
        std::string oline;
        if (!std::getline(in, oline))
          return make_error(ErrorCode::ParseError,
                            "rtstd save order missing");
        std::istringstream os(oline);
        std::string okind;
        std::uint32_t ok = 0;
        Order o;
        if (!(os >> okind >> ok >> o.x >> o.y) || okind != "order" ||
            ok > 2 || !finite(o.x) || !finite(o.y))
          return make_error(ErrorCode::ParseError,
                            "rtstd save order malformed");
        o.kind = static_cast<RtsTdOrderKind>(ok);
        candidate.ustate_.back().orders.push_back(o);
      }
    } else if (kind == "towers") {
      if (!(ls >> expect_towers) || expect_towers < 0)
        return make_error(ErrorCode::ParseError,
                          "rtstd save towers malformed");
    } else if (kind == "tower") {
      RtsTdTower t;
      if (!(ls >> t.cell >> t.cooldown >> t.shots >> t.kills) ||
          t.cell < 0 ||
          t.cell >= candidate.desc_.grid_w * candidate.desc_.grid_h)
        return make_error(ErrorCode::ParseError,
                          "rtstd save tower malformed");
      candidate.towers_.push_back(t);
    } else if (kind == "dynamic") {
      std::string bits;
      if (!(ls >> bits) ||
          bits.size() != candidate.dynamic_blocked_.size())
        return make_error(ErrorCode::ParseError,
                          "rtstd save dynamic malformed");
      for (std::size_t i = 0; i < bits.size(); ++i) {
        if (bits[i] != '0' && bits[i] != '1')
          return make_error(ErrorCode::ParseError,
                            "rtstd save dynamic malformed");
        candidate.dynamic_blocked_[i] = bits[i] == '1' ? 1 : 0;
      }
    } else if (kind == "selection") {
      std::size_t count = 0;
      if (!(ls >> count))
        return make_error(ErrorCode::ParseError,
                          "rtstd save selection malformed");
      candidate.selection_.clear();
      for (std::size_t i = 0; i < count; ++i) {
        std::uint64_t id = 0;
        if (!(ls >> id))
          return make_error(ErrorCode::ParseError,
                            "rtstd save selection malformed");
        candidate.selection_.push_back(id);
      }
    } else {
      return make_error(ErrorCode::ParseError,
                        "rtstd save unknown line: " + line);
    }
  }
  if (!saw_session || !saw_units ||
      static_cast<std::int64_t>(candidate.units_.size()) !=
          expect_units ||
      (expect_towers >= 0 &&
       static_cast<std::int64_t>(candidate.towers_.size()) !=
           expect_towers))
    return make_error(ErrorCode::ParseError, "rtstd save incomplete");
  candidate.path_cfg_ = path_cfg_;
  *this = candidate;
  return ok_status();
}

namespace {
// Bounded counts: a corrupt/hostile buffer must not force
// unbounded allocation before validation completes.
constexpr std::uint32_t kMaxStateUnits = 1048576;
constexpr std::uint32_t kMaxStateOrders = 1048576;
constexpr std::uint32_t kMaxStateTowers = 1048576;
Status read_f64_field(BinaryReader& r, double* out, const char* name) {
  auto got = r.read_f64();
  if (!got) return got.error();
  if (!std::isfinite(got.value()))
    return make_error(ErrorCode::InvalidArgument,
                      std::string("rtstd state invalid: ") + name);
  *out = got.value();
  return ok_status();
}
}  // namespace

std::vector<std::uint8_t> RtsTdSession::serialize_state() const {
  BinaryWriter w;
  w.write_header(kStateMagic, kStateVersion);
  const RtsTdConfig& c = desc_.config;
  for (double v : {c.unit_speed, c.unit_damage, c.unit_range,
                   c.unit_cooldown_s, c.unit_hp, c.aggro_range,
                   c.tower_damage, c.tower_range, c.tower_cooldown_s})
    w.write_f64(v);
  w.write_i64(c.tower_cost);
  w.write_i64(c.unit_cost);
  w.write_f64(c.train_time_s);
  w.write_i64(c.kill_bounty);
  w.write_f64(c.time_limit_s);
  w.write_u64(steps_);
  w.write_f64(elapsed_);
  w.write_i64(gold_);
  w.write_f64(base_hp_);
  w.write_f64(enemy_base_hp_);
  w.write_i64(wave_index_);
  w.write_bool(wave_active_);
  w.write_i64(wave_spawned_);
  w.write_f64(wave_timer_);
  w.write_i64(production_);
  w.write_f64(production_timer_);
  w.write_u64(next_id_);
  w.write_u64(kills_);
  w.write_u64(losses_);
  w.write_u64(repaths_);
  w.write_u32(static_cast<std::uint32_t>(phase_));
  w.write_bool(paused_);
  w.write_u32(static_cast<std::uint32_t>(units_.size()));
  for (std::size_t i = 0; i < units_.size(); ++i) {
    const RtsTdUnit& u = units_[i];
    w.write_u64(u.id);
    w.write_bool(u.player);
    for (double v : {u.x, u.y, u.hp, u.max_hp, u.damage, u.speed})
      w.write_f64(v);
    w.write_bool(u.alive);
    w.write_f64(ustate_[i].cooldown);
    w.write_u32(
        static_cast<std::uint32_t>(ustate_[i].orders.size()));
    for (const Order& o : ustate_[i].orders) {
      w.write_u32(static_cast<std::uint32_t>(o.kind));
      w.write_f64(o.x);
      w.write_f64(o.y);
    }
  }
  w.write_u32(static_cast<std::uint32_t>(towers_.size()));
  for (const RtsTdTower& t : towers_) {
    w.write_i64(t.cell);
    w.write_f64(t.cooldown);
    w.write_u64(t.shots);
    w.write_u64(t.kills);
  }
  w.write_u32(static_cast<std::uint32_t>(dynamic_blocked_.size()));
  for (char b : dynamic_blocked_) w.write_bool(b != 0);
  w.write_u32(static_cast<std::uint32_t>(selection_.size()));
  for (std::uint64_t id : selection_) w.write_u64(id);
  w.finalize_with_crc();
  return w.bytes();
}

Status RtsTdSession::restore_state(
    const std::vector<std::uint8_t>& bytes) {
  BinaryReader r(bytes);
  if (auto s = r.verify_crc(); !s) return s;
  auto header = r.read_header(kStateMagic, kStateVersion, kStateVersion);
  if (!header) return header.error();
  // Parse into a candidate; commit only on full success so
  // any rejection retains the live session untouched.
  auto created = RtsTdSession::create(desc_);
  if (!created.ok()) return created.error();
  RtsTdSession candidate = created.value();
  candidate.units_.clear();
  candidate.ustate_.clear();
  RtsTdConfig& c = candidate.desc_.config;
  double* config_fields[] = {&c.unit_speed,    &c.unit_damage,
                             &c.unit_range,    &c.unit_cooldown_s,
                             &c.unit_hp,       &c.aggro_range,
                             &c.tower_damage,  &c.tower_range,
                             &c.tower_cooldown_s};
  const char* config_names[] = {"unit_speed",    "unit_damage",
                                "unit_range",    "unit_cooldown_s",
                                "unit_hp",       "aggro_range",
                                "tower_damage",  "tower_range",
                                "tower_cooldown_s"};
  for (std::size_t i = 0; i < 9; ++i)
    if (auto s = read_f64_field(r, config_fields[i], config_names[i]); !s)
      return s;
  auto tower_cost = r.read_i64();
  if (!tower_cost) return tower_cost.error();
  auto unit_cost = r.read_i64();
  if (!unit_cost) return unit_cost.error();
  if (auto s = read_f64_field(r, &c.train_time_s, "train_time_s"); !s)
    return s;
  auto kill_bounty = r.read_i64();
  if (!kill_bounty) return kill_bounty.error();
  if (auto s = read_f64_field(r, &c.time_limit_s, "time_limit_s"); !s)
    return s;
  c.tower_cost = tower_cost.value();
  c.unit_cost = unit_cost.value();
  c.kill_bounty = kill_bounty.value();
  if (auto s = c.validate(); !s) return s;
  auto steps = r.read_u64();
  if (!steps) return steps.error();
  if (auto s = read_f64_field(r, &candidate.elapsed_, "elapsed"); !s)
    return s;
  auto gold = r.read_i64();
  if (!gold) return gold.error();
  if (auto s = read_f64_field(r, &candidate.base_hp_, "base_hp"); !s)
    return s;
  if (auto s = read_f64_field(r, &candidate.enemy_base_hp_,
                              "enemy_base_hp");
      !s)
    return s;
  auto wave_index = r.read_i64();
  if (!wave_index) return wave_index.error();
  auto wave_active = r.read_bool();
  if (!wave_active) return wave_active.error();
  auto wave_spawned = r.read_i64();
  if (!wave_spawned) return wave_spawned.error();
  if (auto s = read_f64_field(r, &candidate.wave_timer_, "wave_timer");
      !s)
    return s;
  auto production = r.read_i64();
  if (!production) return production.error();
  if (auto s = read_f64_field(r, &candidate.production_timer_,
                              "production_timer");
      !s)
    return s;
  auto next_id = r.read_u64();
  if (!next_id) return next_id.error();
  auto kills = r.read_u64();
  if (!kills) return kills.error();
  auto losses = r.read_u64();
  if (!losses) return losses.error();
  auto repaths = r.read_u64();
  if (!repaths) return repaths.error();
  auto phase = r.read_u32();
  if (!phase) return phase.error();
  auto paused = r.read_bool();
  if (!paused) return paused.error();
  if (phase.value() > 2 || gold.value() < 0 ||
      wave_index.value() < 0 ||
      wave_index.value() > candidate.wave_total())
    return make_error(ErrorCode::InvalidArgument,
                      "rtstd state session fields invalid");
  candidate.steps_ = steps.value();
  candidate.gold_ = gold.value();
  candidate.wave_index_ = wave_index.value();
  candidate.wave_active_ = wave_active.value();
  candidate.wave_spawned_ = wave_spawned.value();
  candidate.production_ = production.value();
  candidate.next_id_ = next_id.value();
  candidate.kills_ = kills.value();
  candidate.losses_ = losses.value();
  candidate.repaths_ = repaths.value();
  candidate.phase_ = static_cast<RtsTdPhase>(phase.value());
  candidate.paused_ = paused.value();
  auto unit_count = r.read_u32();
  if (!unit_count) return unit_count.error();
  if (unit_count.value() > kMaxStateUnits)
    return make_error(ErrorCode::InvalidArgument,
                      "rtstd state unit count too large");
  for (std::uint32_t i = 0; i < unit_count.value(); ++i) {
    RtsTdUnit u;
    auto id = r.read_u64();
    if (!id) return id.error();
    auto player = r.read_bool();
    if (!player) return player.error();
    double* unit_fields[] = {&u.x, &u.y, &u.hp,
                             &u.max_hp, &u.damage, &u.speed};
    const char* unit_names[] = {"unit.x", "unit.y", "unit.hp",
                                "unit.max_hp", "unit.damage",
                                "unit.speed"};
    for (std::size_t k = 0; k < 6; ++k)
      if (auto s = read_f64_field(r, unit_fields[k], unit_names[k]); !s)
        return s;
    auto alive = r.read_bool();
    if (!alive) return alive.error();
    double cooldown = 0.0;
    if (auto s = read_f64_field(r, &cooldown, "unit.cooldown"); !s)
      return s;
    auto order_count = r.read_u32();
    if (!order_count) return order_count.error();
    if (id.value() == 0 || order_count.value() > kMaxStateOrders)
      return make_error(ErrorCode::InvalidArgument,
                        "rtstd state unit invalid");
    u.id = id.value();
    u.player = player.value();
    u.alive = alive.value();
    u.queued_orders = order_count.value();
    candidate.units_.push_back(u);
    candidate.ustate_.emplace_back();
    candidate.ustate_.back().cooldown = cooldown;
    candidate.ustate_.back().path_dirty = true;
    for (std::uint32_t k = 0; k < order_count.value(); ++k) {
      auto kind = r.read_u32();
      if (!kind) return kind.error();
      Order o;
      if (auto s = read_f64_field(r, &o.x, "order.x"); !s) return s;
      if (auto s = read_f64_field(r, &o.y, "order.y"); !s) return s;
      if (kind.value() > 2)
        return make_error(ErrorCode::InvalidArgument,
                          "rtstd state order kind invalid");
      o.kind = static_cast<RtsTdOrderKind>(kind.value());
      candidate.ustate_.back().orders.push_back(o);
    }
  }
  auto tower_count = r.read_u32();
  if (!tower_count) return tower_count.error();
  if (tower_count.value() > kMaxStateTowers)
    return make_error(ErrorCode::InvalidArgument,
                      "rtstd state tower count too large");
  for (std::uint32_t i = 0; i < tower_count.value(); ++i) {
    RtsTdTower t;
    auto cell = r.read_i64();
    if (!cell) return cell.error();
    if (auto s = read_f64_field(r, &t.cooldown, "tower.cooldown"); !s)
      return s;
    auto shots = r.read_u64();
    if (!shots) return shots.error();
    auto tower_kills = r.read_u64();
    if (!tower_kills) return tower_kills.error();
    if (cell.value() < 0 ||
        cell.value() >= candidate.desc_.grid_w * candidate.desc_.grid_h)
      return make_error(ErrorCode::InvalidArgument,
                        "rtstd state tower cell invalid");
    t.cell = cell.value();
    t.shots = shots.value();
    t.kills = tower_kills.value();
    candidate.towers_.push_back(t);
  }
  auto dynamic_count = r.read_u32();
  if (!dynamic_count) return dynamic_count.error();
  if (dynamic_count.value() != candidate.dynamic_blocked_.size())
    return make_error(ErrorCode::InvalidArgument,
                      "rtstd state dynamic count mismatch");
  for (std::size_t i = 0; i < candidate.dynamic_blocked_.size(); ++i) {
    auto flag = r.read_bool();
    if (!flag) return flag.error();
    candidate.dynamic_blocked_[i] = flag.value() ? 1 : 0;
  }
  auto selection_count = r.read_u32();
  if (!selection_count) return selection_count.error();
  if (selection_count.value() > kMaxStateUnits)
    return make_error(ErrorCode::InvalidArgument,
                      "rtstd state selection count too large");
  candidate.selection_.clear();
  for (std::uint32_t i = 0; i < selection_count.value(); ++i) {
    auto id = r.read_u64();
    if (!id) return id.error();
    candidate.selection_.push_back(id.value());
  }
  if (!r.at_end())
    return make_error(ErrorCode::InvalidArgument,
                      "rtstd state trailing bytes");
  candidate.path_cfg_ = path_cfg_;
  *this = candidate;
  return ok_status();
}

Status RtsTdSession::save_state(const std::string& path) const {
  if (path.empty())
    return make_error(ErrorCode::InvalidArgument,
                      "rtstd state path empty");
  return fs::write_binary_file_atomic(path, serialize_state());
}

Status RtsTdSession::load_state(const std::string& path) {
  auto bytes = fs::read_binary_file(path);
  if (!bytes) return bytes.error();
  return restore_state(bytes.value());
}

std::string RtsTdSession::evidence_summary() const {
  std::ostringstream out;
  out << "rtstd carrier phase=" << to_string(phase_)
      << " paused=" << (paused_ ? 1 : 0) << " steps=" << steps_
      << " gold=" << gold_ << " base_hp=" << num(base_hp_)
      << " enemy_base_hp=" << num(enemy_base_hp_)
      << " wave=" << wave_index_ << "/" << wave_total()
      << " units=" << alive_count(true) << "v" << alive_count(false)
      << " towers=" << towers_.size() << " kills=" << kills_
      << " losses=" << losses_ << " repaths=" << repaths_
      << " path_pending=" << path_queue_.size()
      << " path_served=" << path_stats_.requests_served
      << " obstacle_version=" << obstacle_version_
      << " state_hash=" << state_hash();
  return out.str();
}

}  // namespace wf::framework
