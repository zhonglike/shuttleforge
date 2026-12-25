#pragma once

// Shuttleforge AI behavior + navigation + perception,
// CPU reference layer (2026-12-25, clean-room generic
// algorithms: behavior tree, typed blackboard, grid A*,
// stimulus perception). No existing behavior-tree/nav
// layer was in the tree; this fills that gap only.
//
// Scope honesty: deterministic software layer with
// tests. Not wired into ECS/scene/agent update, no
// navmesh generation from real meshes (grid from the
// P3 heightfield + obstacle marks), no animation or
// movement execution, no editor UI. Perception occlusion
// is a caller-supplied ray callback, not a scene query.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <queue>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "weftforge/core/math.h"
#include "weftforge/physics/terrain_collision.h"

namespace wf::ai {

// ---- Blackboard -------------------------------------------------------
using BbValue =
    std::variant<bool, std::int64_t, double, std::string, Vec3>;

inline bool bb_equal(const BbValue& a, const BbValue& b) {
  if (a.index() != b.index()) return false;
  if (const Vec3* va = std::get_if<Vec3>(&a)) {
    const Vec3& vb = std::get<Vec3>(b);
    return va->x == vb.x && va->y == vb.y && va->z == vb.z;
  }
  return std::visit(
      [&](const auto& x) {
        using T = std::decay_t<decltype(x)>;
        if constexpr (std::is_same_v<T, Vec3>) {
          return true;  // handled above
        } else {
          return x == std::get<T>(b);
        }
      },
      a);
}

class Blackboard {
 public:
  using Observer =
      std::function<void(const std::string&, const BbValue*)>;
  void set(const std::string& key, BbValue value) {
    auto it = values_.find(key);
    const bool changed =
        it == values_.end() || !bb_equal(it->second, value);
    values_[key] = std::move(value);
    if (changed) notify(key);
  }
  bool erase(const std::string& key) {
    if (values_.erase(key) == 0) return false;
    notify(key);
    return true;
  }
  const BbValue* get(const std::string& key) const {
    auto it = values_.find(key);
    return it == values_.end() ? nullptr : &it->second;
  }
  template <typename T>
  std::optional<T> get_as(const std::string& key) const {
    const BbValue* v = get(key);
    if (!v) return std::nullopt;
    if (const T* t = std::get_if<T>(v)) return *t;
    return std::nullopt;
  }
  bool has(const std::string& key) const {
    return values_.count(key) != 0;
  }
  std::vector<std::string> keys() const {
    std::vector<std::string> out;
    for (const auto& [k, _] : values_) out.push_back(k);
    return out;  // map order: deterministic
  }
  void observe(std::string key, Observer cb) {
    observers_[std::move(key)].push_back(std::move(cb));
  }

 private:
  void notify(const std::string& key) {
    auto it = observers_.find(key);
    if (it == observers_.end()) return;
    const BbValue* v = get(key);
    for (const auto& cb : it->second) cb(key, v);
  }
  std::map<std::string, BbValue> values_;
  std::map<std::string, std::vector<Observer>> observers_;
};

// ---- Behavior tree ----------------------------------------------------
enum class BtStatus { Success, Failure, Running };

struct BtNode {
  enum class Kind {
    Selector,   // first success/running wins (memory)
    Sequence,   // all must succeed (memory)
    Parallel,   // tick all; success_threshold decides
    Inverter,   // success<->failure, running passes
    Cooldown,   // after child completes, block seconds
    Condition,  // blackboard predicate leaf
    Action,     // caller leaf
    Wait        // running for seconds, then success
  };
  Kind kind = Kind::Sequence;
  std::vector<BtNode> children;
  // Parallel: successes needed (0 = all children).
  std::size_t success_threshold = 0;
  // Cooldown / Wait duration.
  double seconds = 0.0;
  // Condition: key compared with expected (==), or with
  // numeric greater-than when greater_than is set.
  std::string key;
  BbValue expected = true;
  bool greater_than = false;
  // Action leaf; must be deterministic for replay.
  std::function<BtStatus(double, Blackboard&)> action;

  // Runtime state (reset() restores initial).
  std::size_t running_child = 0;
  double timer = 0.0;
  bool cooling = false;

  void reset() {
    running_child = 0;
    timer = 0.0;
    cooling = false;
    for (auto& c : children) c.reset();
  }

  BtStatus tick(double dt, Blackboard& bb) {
    if (!(dt >= 0.0)) return BtStatus::Failure;
    switch (kind) {
      case Kind::Selector: {
        for (std::size_t i = running_child; i < children.size();
             ++i) {
          BtStatus s = children[i].tick(dt, bb);
          if (s == BtStatus::Running) {
            running_child = i;
            return s;
          }
          if (s == BtStatus::Success) {
            running_child = 0;
            return s;
          }
        }
        running_child = 0;
        return BtStatus::Failure;
      }
      case Kind::Sequence: {
        for (std::size_t i = running_child; i < children.size();
             ++i) {
          BtStatus s = children[i].tick(dt, bb);
          if (s == BtStatus::Running) {
            running_child = i;
            return s;
          }
          if (s == BtStatus::Failure) {
            running_child = 0;
            return s;
          }
        }
        running_child = 0;
        return BtStatus::Success;
      }
      case Kind::Parallel: {
        if (children.empty()) return BtStatus::Failure;
        const std::size_t need = success_threshold == 0
                                     ? children.size()
                                     : std::min(success_threshold,
                                                children.size());
        std::size_t ok = 0, bad = 0;
        for (auto& c : children) {
          BtStatus s = c.tick(dt, bb);
          if (s == BtStatus::Success) ++ok;
          if (s == BtStatus::Failure) ++bad;
        }
        if (ok >= need) return BtStatus::Success;
        if (bad > children.size() - need) return BtStatus::Failure;
        return BtStatus::Running;
      }
      case Kind::Inverter: {
        if (children.size() != 1) return BtStatus::Failure;
        BtStatus s = children[0].tick(dt, bb);
        if (s == BtStatus::Success) return BtStatus::Failure;
        if (s == BtStatus::Failure) return BtStatus::Success;
        return BtStatus::Running;
      }
      case Kind::Cooldown: {
        if (children.size() != 1) return BtStatus::Failure;
        if (cooling) {
          timer += dt;
          if (timer < seconds) return BtStatus::Failure;
          cooling = false;
          timer = 0.0;
          children[0].reset();
        }
        BtStatus s = children[0].tick(dt, bb);
        if (s != BtStatus::Running) {
          cooling = true;
          timer = 0.0;
        }
        return s;
      }
      case Kind::Condition: {
        const BbValue* v = bb.get(key);
        if (!v) return BtStatus::Failure;
        if (greater_than) {
          auto num = [](const BbValue& x) -> std::optional<double> {
            if (auto* d = std::get_if<double>(&x)) return *d;
            if (auto* i = std::get_if<std::int64_t>(&x))
              return static_cast<double>(*i);
            return std::nullopt;
          };
          auto a = num(*v), b = num(expected);
          if (!a || !b) return BtStatus::Failure;
          return *a > *b ? BtStatus::Success : BtStatus::Failure;
        }
        return bb_equal(*v, expected) ? BtStatus::Success
                              : BtStatus::Failure;
      }
      case Kind::Action:
        return action ? action(dt, bb) : BtStatus::Failure;
      case Kind::Wait:
        timer += dt;
        if (timer >= seconds) {
          timer = 0.0;
          return BtStatus::Success;
        }
        return BtStatus::Running;
    }
    return BtStatus::Failure;
  }
};

inline BtNode bt_selector(std::vector<BtNode> kids) {
  BtNode n;
  n.kind = BtNode::Kind::Selector;
  n.children = std::move(kids);
  return n;
}
inline BtNode bt_sequence(std::vector<BtNode> kids) {
  BtNode n;
  n.kind = BtNode::Kind::Sequence;
  n.children = std::move(kids);
  return n;
}
inline BtNode bt_condition(std::string key, BbValue expected) {
  BtNode n;
  n.kind = BtNode::Kind::Condition;
  n.key = std::move(key);
  n.expected = std::move(expected);
  return n;
}
inline BtNode bt_action(
    std::function<BtStatus(double, Blackboard&)> fn) {
  BtNode n;
  n.kind = BtNode::Kind::Action;
  n.action = std::move(fn);
  return n;
}
inline BtNode bt_cooldown(double seconds, BtNode child) {
  BtNode n;
  n.kind = BtNode::Kind::Cooldown;
  n.seconds = seconds;
  n.children = {std::move(child)};
  return n;
}
inline BtNode bt_wait(double seconds) {
  BtNode n;
  n.kind = BtNode::Kind::Wait;
  n.seconds = seconds;
  return n;
}

// ---- NavGrid A* -------------------------------------------------------
enum class NavResult {
  Ok,
  Unreachable,
  StartBlocked,
  GoalBlocked,
  OutOfBounds,
  InvalidGrid
};

struct NavPath {
  NavResult result = NavResult::Unreachable;
  std::vector<Vec3> points;  // world, start..goal cell centers
  double cost = 0.0;         // summed step cost (meters-ish)
  std::size_t expanded = 0;
};

class NavGrid {
 public:
  // Walkable where heightfield slope <= max_slope and not
  // obstacle-marked. Cells align with heightfield samples.
  NavGrid(const physics::HeightfieldGrid& ground, float max_slope,
          float slope_cost_penalty = 2.0f)
      : origin_(ground.origin()),
        cell_(ground.cell_size()),
        nx_(ground.nx()),
        nz_(ground.nz()),
        heights_(ground.heights()),
        walkable_(static_cast<std::size_t>(std::max(nx_, 0)) *
                      static_cast<std::size_t>(std::max(nz_, 0)),
                  0),
        slope_(walkable_.size(), 0.0f),
        valid_(ground.valid() && max_slope >= 0.0f) {
    if (!valid_) return;
    penalty_ = std::max(0.0f, slope_cost_penalty);
    for (std::int32_t iz = 0; iz < nz_; ++iz) {
      for (std::int32_t ix = 0; ix < nx_; ++ix) {
        const float x = origin_.x + ix * cell_;
        const float z = origin_.z + iz * cell_;
        auto s = ground.sample(x, z);
        const std::size_t idx = index(ix, iz);
        slope_[idx] = s ? s->slope : 1e9f;
        walkable_[idx] = (s && s->slope <= max_slope) ? 1 : 0;
      }
    }
  }

  bool valid() const { return valid_; }
  std::uint64_t version() const { return version_; }
  bool walkable(std::int32_t ix, std::int32_t iz) const {
    return inside(ix, iz) && walkable_[index(ix, iz)] != 0;
  }
  // Dynamic obstacle toggle; bumps version so callers can
  // detect stale paths and replan.
  bool set_blocked(std::int32_t ix, std::int32_t iz, bool blocked) {
    if (!inside(ix, iz)) return false;
    const std::size_t idx = index(ix, iz);
    const std::uint8_t want = blocked ? 0 : 1;
    if (walkable_[idx] == want) return true;
    walkable_[idx] = want;
    ++version_;
    return true;
  }
  void block_circle(float cx, float cz, float radius) {
    for (std::int32_t iz = 0; iz < nz_; ++iz)
      for (std::int32_t ix = 0; ix < nx_; ++ix) {
        Vec3 c = cell_center(ix, iz);
        const float dx = c.x - cx, dz = c.z - cz;
        if (dx * dx + dz * dz <= radius * radius)
          set_blocked(ix, iz, true);
      }
  }
  Vec3 cell_center(std::int32_t ix, std::int32_t iz) const {
    return {origin_.x + ix * cell_,
            heights_.empty() ? origin_.y
                             : heights_[index(
                                   std::clamp(ix, 0, nx_ - 1),
                                   std::clamp(iz, 0, nz_ - 1))],
            origin_.z + iz * cell_};
  }
  std::optional<std::pair<std::int32_t, std::int32_t>> cell_at(
      float x, float z) const {
    if (!valid_ || !(cell_ > 0.0f)) return std::nullopt;
    const auto ix = static_cast<std::int32_t>(
        std::lround((x - origin_.x) / cell_));
    const auto iz = static_cast<std::int32_t>(
        std::lround((z - origin_.z) / cell_));
    if (!inside(ix, iz)) return std::nullopt;
    return std::pair{ix, iz};
  }

  NavPath find_path(float sx, float sz, float gx, float gz,
                    bool smooth = true) const {
    NavPath out;
    if (!valid_) {
      out.result = NavResult::InvalidGrid;
      return out;
    }
    auto start = cell_at(sx, sz);
    auto goal = cell_at(gx, gz);
    if (!start || !goal) {
      out.result = NavResult::OutOfBounds;
      return out;
    }
    if (!walkable(start->first, start->second)) {
      out.result = NavResult::StartBlocked;
      return out;
    }
    if (!walkable(goal->first, goal->second)) {
      out.result = NavResult::GoalBlocked;
      return out;
    }
    const std::size_t total = walkable_.size();
    const double inf = std::numeric_limits<double>::infinity();
    std::vector<double> g(total, inf);
    std::vector<std::int32_t> parent(total, -1);
    std::vector<std::uint8_t> closed(total, 0);
    auto heuristic = [&](std::int32_t ix, std::int32_t iz) {
      const double dx = (ix - goal->first) * cell_;
      const double dz = (iz - goal->second) * cell_;
      return std::sqrt(dx * dx + dz * dz);
    };
    using Item = std::pair<double, std::size_t>;  // f, idx
    std::priority_queue<Item, std::vector<Item>,
                        std::greater<Item>>
        open;
    const std::size_t s_idx = index(start->first, start->second);
    const std::size_t g_idx = index(goal->first, goal->second);
    g[s_idx] = 0.0;
    open.push({heuristic(start->first, start->second), s_idx});
    static constexpr std::int32_t kDirs[8][2] = {
        {1, 0}, {-1, 0}, {0, 1},  {0, -1},
        {1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
    while (!open.empty()) {
      auto [f, idx] = open.top();
      open.pop();
      if (closed[idx]) continue;
      closed[idx] = 1;
      ++out.expanded;
      if (idx == g_idx) break;
      const auto ix = static_cast<std::int32_t>(idx % nx_);
      const auto iz = static_cast<std::int32_t>(idx / nx_);
      for (auto [dx, dz] : kDirs) {
        const std::int32_t jx = ix + dx, jz = iz + dz;
        if (!walkable(jx, jz)) continue;
        if (dx != 0 && dz != 0 &&
            (!walkable(ix + dx, iz) || !walkable(ix, iz + dz)))
          continue;  // no corner cutting
        const std::size_t j = index(jx, jz);
        if (closed[j]) continue;
        const double step =
            cell_ * std::sqrt(static_cast<double>(dx * dx + dz * dz)) *
            (1.0 + penalty_ * slope_[j]);
        const double ng = g[idx] + step;
        if (ng < g[j] - 1e-12) {
          g[j] = ng;
          parent[j] = static_cast<std::int32_t>(idx);
          open.push({ng + heuristic(jx, jz), j});
        }
      }
      (void)f;
    }
    if (g[g_idx] == inf) {
      out.result = NavResult::Unreachable;
      return out;
    }
    std::vector<std::pair<std::int32_t, std::int32_t>> cells;
    for (std::int32_t cur = static_cast<std::int32_t>(g_idx);
         cur >= 0; cur = parent[static_cast<std::size_t>(cur)]) {
      cells.push_back({cur % nx_, cur / nx_});
      if (static_cast<std::size_t>(cur) == s_idx) break;
    }
    std::reverse(cells.begin(), cells.end());
    out.cost = g[g_idx];
    out.result = NavResult::Ok;
    if (smooth) cells = smooth_cells(cells);
    for (auto [ix, iz] : cells) out.points.push_back(cell_center(ix, iz));
    return out;
  }

 private:
  bool inside(std::int32_t ix, std::int32_t iz) const {
    return ix >= 0 && iz >= 0 && ix < nx_ && iz < nz_;
  }
  std::size_t index(std::int32_t ix, std::int32_t iz) const {
    return static_cast<std::size_t>(iz) * nx_ + ix;
  }
  bool line_clear(std::pair<std::int32_t, std::int32_t> a,
                  std::pair<std::int32_t, std::int32_t> b) const {
    const int steps = std::max(std::abs(b.first - a.first),
                               std::abs(b.second - a.second)) *
                      2;
    for (int i = 0; i <= steps; ++i) {
      const double t = steps == 0 ? 0.0 : double(i) / steps;
      const auto ix = static_cast<std::int32_t>(std::lround(
          a.first + (b.first - a.first) * t));
      const auto iz = static_cast<std::int32_t>(std::lround(
          a.second + (b.second - a.second) * t));
      if (!walkable(ix, iz)) return false;
    }
    return true;
  }
  std::vector<std::pair<std::int32_t, std::int32_t>> smooth_cells(
      const std::vector<std::pair<std::int32_t, std::int32_t>>& cells)
      const {
    if (cells.size() <= 2) return cells;
    std::vector<std::pair<std::int32_t, std::int32_t>> out;
    out.push_back(cells.front());
    std::size_t anchor = 0;
    for (std::size_t i = 2; i < cells.size(); ++i) {
      if (!line_clear(cells[anchor], cells[i])) {
        out.push_back(cells[i - 1]);
        anchor = i - 1;
      }
    }
    out.push_back(cells.back());
    return out;
  }

  Vec3 origin_{};
  float cell_ = 1.0f;
  std::int32_t nx_ = 0, nz_ = 0;
  std::vector<float> heights_;
  std::vector<std::uint8_t> walkable_;
  std::vector<float> slope_;
  float penalty_ = 2.0f;
  bool valid_ = false;
  std::uint64_t version_ = 0;
};

// ---- Perception -------------------------------------------------------
struct Sensor {
  Vec3 position{};
  Vec3 forward{0.0f, 0.0f, 1.0f};
  float fov_degrees = 90.0f;
  float sight_range = 30.0f;
  float hearing_range = 20.0f;
};

struct Stimulus {
  Vec3 position{};
  float loudness = 1.0f;  // scales hearing range, 0..1+
};

struct PerceptionResult {
  bool seen = false;
  bool heard = false;
  float strength = 0.0f;  // 0..1, strongest channel
  float distance = 0.0f;
};

// occluded(from,to) returns true when sight is blocked;
// pass nullptr for no occlusion data (then range+fov only,
// caller must not claim line-of-sight was verified).
inline PerceptionResult perceive(
    const Sensor& sensor, const Stimulus& stim,
    const std::function<bool(Vec3, Vec3)>& occluded) {
  PerceptionResult r;
  const Vec3 to = stim.position - sensor.position;
  r.distance = to.length();
  const float hear_range =
      sensor.hearing_range * std::max(0.0f, stim.loudness);
  if (hear_range > 0.0f && r.distance <= hear_range) {
    r.heard = true;
    r.strength = std::max(r.strength, 1.0f - r.distance / hear_range);
  }
  if (sensor.sight_range > 0.0f && r.distance <= sensor.sight_range) {
    bool in_cone = r.distance < 1e-6f;
    if (!in_cone) {
      const Vec3 f = sensor.forward.normalized();
      const float cosang = f.dot(to.normalized());
      const float half = sensor.fov_degrees * 0.5f *
                         3.14159265358979f / 180.0f;
      in_cone = cosang >= std::cos(half);
    }
    if (in_cone &&
        (!occluded || !occluded(sensor.position, stim.position))) {
      r.seen = true;
      r.strength =
          std::max(r.strength, 1.0f - r.distance / sensor.sight_range);
    }
  }
  return r;
}

// Decaying memory of one target: confidence rises on
// stimulus, decays exponentially, forgotten below floor.
struct PerceptionMemory {
  float confidence = 0.0f;
  Vec3 last_known{};
  bool has_last_known = false;
  float decay_per_second = 0.15f;  // exponential rate
  float forget_below = 0.05f;

  void observe(const PerceptionResult& r, Vec3 target_pos) {
    if (!r.seen && !r.heard) return;
    confidence = std::min(1.0f, confidence + r.strength);
    if (r.seen) {
      last_known = target_pos;
      has_last_known = true;
    }
  }
  void update(double dt) {
    if (!(dt > 0.0)) return;
    confidence *= static_cast<float>(
        std::exp(-decay_per_second * dt));
    if (confidence < forget_below) {
      confidence = 0.0f;
      has_last_known = false;
    }
  }
  bool aware() const { return confidence >= forget_below; }
};

}  // namespace wf::ai
