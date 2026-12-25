#pragma once

// WEFTFORGE WF-M5-003 design-phase benchmark support: real spatial
// structure candidates compared on reproducible scenes before the
// production broadphase is implemented. This header is compiled
// only into weftforge_bench and weftforge_tests; it is NOT part of
// the runtime physics library. The selected structure's production
// implementation lands in the WF-M5-003 implementation phase.
//
// Structures compared:
// - DynamicAabbTree: fat-AABB dynamic tree (SAH sibling choice,
//   rotations), self-collision pair generation.
// - SweepAndPrune: x-axis endpoints with insertion-sort updates.
// - SpatialHashGrid: hashed uniform cells + oversize overflow list.
// - HybridStaticDynamic: static bodies in a dynamic AABB tree
//   (bulk-inserted), dynamic/kinematic bodies in a spatial hash.
//
// All structures operate on finite-AABB bodies. Unbounded planes
// are handled by a common plane pass in the harness (the design
// keeps planes off finite indexes). RegionedIndex wraps a
// structure per physics region: bodies register in every overlapped
// region, pairs are kept only from the pair-owner region
// (ADR-0012 section 5), and the merge is canonical, so multi-region
// registration cannot duplicate pairs.
//
// Correctness gate for every structure/scene: raw candidate pairs
// must be a superset of the brute-force eligible tight-AABB pairs,
// and raw pairs post-filtered to tight overlap must equal the
// brute-force set exactly. Candidate completeness beats speed.

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <map>
#include <random>
#include <unordered_map>
#include <utility>
#include <vector>

#include "weftforge/core/job_system.h"
#include "weftforge/physics/broadphase.h"
#include "weftforge/physics/spatial_query.h"

namespace wf::physics::bench {

inline BroadphaseAabb aabb_from_center_half(const world::WorldPosition& center, double hx,
                                            double hy, double hz) {
  BroadphaseAabb out;
  out.min = world::WorldPosition{center.x - hx, center.y - hy, center.z - hz};
  out.max = world::WorldPosition{center.x + hx, center.y + hy, center.z + hz};
  return out;
}

inline double aabb_area(const BroadphaseAabb& aabb) { return aabb.surface_area(); }


// Movable atomic visit counter: const queries run in parallel
// against shared structures, so visit accounting must be atomic;
// structures stay movable for std::map storage.
struct VisitCounter {
  std::atomic<std::uint64_t> value{0};
  VisitCounter() = default;
  VisitCounter(const VisitCounter& other) : value(other.get()) {}
  VisitCounter(VisitCounter&& other) noexcept : value(other.get()) {}
  VisitCounter& operator=(const VisitCounter& other) {
    value.store(other.get(), std::memory_order_relaxed);
    return *this;
  }
  VisitCounter& operator=(VisitCounter&& other) noexcept {
    value.store(other.get(), std::memory_order_relaxed);
    return *this;
  }
  void add(std::uint64_t n = 1) { value.fetch_add(n, std::memory_order_relaxed); }
  std::uint64_t get() const { return value.load(std::memory_order_relaxed); }
  void reset() { value.store(0, std::memory_order_relaxed); }
};

// --- Dynamic AABB tree ------------------------------------------------------

class DynamicAabbTree {
 public:
  explicit DynamicAabbTree(double fatten_margin_m = 0.1) : fatten_(fatten_margin_m) {}

  void build(const std::vector<BroadphaseBodyInput>& bodies) {
    bodies_ = bodies;
    alive_.assign(bodies_.size(), 1);
    leaf_of_body_.assign(bodies_.size(), -1);
    nodes_.clear();
    free_nodes_.clear();
    root_ = -1;
    for (std::size_t i = 0; i < bodies_.size(); ++i) {
      insert_leaf(static_cast<int>(i));
    }
  }

  std::size_t insert_body(const BroadphaseBodyInput& body) {
    bodies_.push_back(body);
    alive_.push_back(1);
    leaf_of_body_.push_back(-1);
    const std::size_t index = bodies_.size() - 1;
    insert_leaf(static_cast<int>(index));
    return index;
  }

  void remove_body(std::size_t index) {
    if (index >= bodies_.size() || !alive_[index]) return;
    remove_leaf(leaf_of_body_[index]);
    leaf_of_body_[index] = -1;
    alive_[index] = 0;
  }

  void update_body(std::size_t index, const BroadphaseAabb& new_aabb) {
    if (index >= bodies_.size() || !alive_[index]) return;
    bodies_[index].aabb = new_aabb;
    const int leaf = leaf_of_body_[index];
    if (nodes_[leaf].aabb.contains(new_aabb)) return;  // fat AABB still covers
    remove_leaf(leaf);
    insert_leaf(static_cast<int>(index));
  }

  std::vector<BroadphasePair> generate_pairs_native() {
    std::vector<BroadphasePair> pairs;
    if (root_ < 0) return pairs;
    std::vector<std::pair<int, int>> stack;
    stack.emplace_back(root_, root_);
    while (!stack.empty()) {
      const auto [a, b] = stack.back();
      stack.pop_back();
      node_visits_.add();
      if (!nodes_[a].aabb.overlaps(nodes_[b].aabb)) continue;
      const bool a_leaf = nodes_[a].body >= 0;
      const bool b_leaf = nodes_[b].body >= 0;
      if (a_leaf && b_leaf) {
        if (a != b) {
          if (auto pair = make_broadphase_pair(bodies_[nodes_[a].body].id,
                                               bodies_[nodes_[b].body].id)) {
            pairs.push_back(pair.value());
          }
        }
        continue;
      }
      if (a == b) {
        const int l = nodes_[a].child1;
        const int r = nodes_[a].child2;
        stack.emplace_back(l, l);
        stack.emplace_back(r, r);
        stack.emplace_back(l, r);
      } else if (a_leaf) {
        stack.emplace_back(a, nodes_[b].child1);
        stack.emplace_back(a, nodes_[b].child2);
      } else if (b_leaf) {
        stack.emplace_back(nodes_[a].child1, b);
        stack.emplace_back(nodes_[a].child2, b);
      } else {
        // Descend the larger node to keep the traversal balanced.
        if (aabb_area(nodes_[a].aabb) > aabb_area(nodes_[b].aabb)) {
          stack.emplace_back(nodes_[a].child1, b);
          stack.emplace_back(nodes_[a].child2, b);
        } else {
          stack.emplace_back(a, nodes_[b].child1);
          stack.emplace_back(a, nodes_[b].child2);
        }
      }
    }
    return pairs;
  }

  void query_aabb(const BroadphaseAabb& bounds, std::vector<BodyId>& out) const {
    if (root_ < 0) return;
    std::vector<int> stack{root_};
    while (!stack.empty()) {
      const int node = stack.back();
      stack.pop_back();
      node_visits_.add();
      if (!nodes_[node].aabb.overlaps(bounds)) continue;
      if (nodes_[node].body >= 0) {
        out.push_back(bodies_[nodes_[node].body].id);
      } else {
        stack.push_back(nodes_[node].child1);
        stack.push_back(nodes_[node].child2);
      }
    }
  }

  std::size_t memory_bytes() const {
    return nodes_.capacity() * sizeof(Node) + bodies_.capacity() * sizeof(BroadphaseBodyInput) +
           leaf_of_body_.capacity() * sizeof(int) + alive_.capacity();
  }
  std::uint64_t node_visits() const { return node_visits_.get(); }
  void reset_visits() { node_visits_.reset(); }
  int height() const { return root_ < 0 ? 0 : nodes_[root_].height; }
  const std::vector<BroadphaseBodyInput>& bodies() const { return bodies_; }
  bool alive(std::size_t index) const { return index < alive_.size() && alive_[index] != 0; }

 private:
  struct Node {
    BroadphaseAabb aabb;
    int parent = -1;
    int child1 = -1;
    int child2 = -1;
    int body = -1;  // >= 0: leaf for bodies_[body]
    int height = 0;
  };

  int alloc_node() {
    if (!free_nodes_.empty()) {
      const int index = free_nodes_.back();
      free_nodes_.pop_back();
      nodes_[index] = Node{};
      return index;
    }
    nodes_.push_back(Node{});
    return static_cast<int>(nodes_.size()) - 1;
  }
  void free_node(int index) { free_nodes_.push_back(index); }

  void insert_leaf(int body_index) {
    const int leaf = alloc_node();
    nodes_[leaf].aabb = bodies_[body_index].aabb.expanded(fatten_);
    nodes_[leaf].body = body_index;
    nodes_[leaf].height = 0;
    leaf_of_body_[body_index] = leaf;
    if (root_ < 0) {
      root_ = leaf;
      nodes_[leaf].parent = -1;
      return;
    }
    // Find the best sibling by surface-area cost increase.
    const BroadphaseAabb leaf_aabb = nodes_[leaf].aabb;
    int node = root_;
    while (nodes_[node].body < 0) {
      const int child1 = nodes_[node].child1;
      const int child2 = nodes_[node].child2;
      const double cost1 = aabb_area(nodes_[child1].aabb.united(leaf_aabb)) -
                           aabb_area(nodes_[child1].aabb);
      const double cost2 = aabb_area(nodes_[child2].aabb.united(leaf_aabb)) -
                           aabb_area(nodes_[child2].aabb);
      node = cost1 < cost2 ? child1 : child2;
    }
    const int sibling = node;
    const int old_parent = nodes_[sibling].parent;
    const int new_parent = alloc_node();
    nodes_[new_parent].parent = old_parent;
    nodes_[new_parent].aabb = leaf_aabb.united(nodes_[sibling].aabb);
    nodes_[new_parent].height = nodes_[sibling].height + 1;
    nodes_[new_parent].child1 = sibling;
    nodes_[new_parent].child2 = leaf;
    nodes_[sibling].parent = new_parent;
    nodes_[leaf].parent = new_parent;
    if (old_parent >= 0) {
      if (nodes_[old_parent].child1 == sibling) {
        nodes_[old_parent].child1 = new_parent;
      } else {
        nodes_[old_parent].child2 = new_parent;
      }
    } else {
      root_ = new_parent;
    }
    refit_from(new_parent);
  }

  void remove_leaf(int leaf) {
    if (leaf < 0) return;
    if (leaf == root_) {
      root_ = -1;
      free_node(leaf);
      return;
    }
    const int parent = nodes_[leaf].parent;
    const int grandparent = nodes_[parent].parent;
    const int sibling = nodes_[parent].child1 == leaf ? nodes_[parent].child2
                                                       : nodes_[parent].child1;
    if (grandparent >= 0) {
      if (nodes_[grandparent].child1 == parent) {
        nodes_[grandparent].child1 = sibling;
      } else {
        nodes_[grandparent].child2 = sibling;
      }
      nodes_[sibling].parent = grandparent;
      free_node(parent);
      free_node(leaf);
      refit_from(grandparent);
    } else {
      root_ = sibling;
      nodes_[sibling].parent = -1;
      free_node(parent);
      free_node(leaf);
    }
  }

  void refit_from(int node) {
    while (node >= 0) {
      node = balance(node);
      const int child1 = nodes_[node].child1;
      const int child2 = nodes_[node].child2;
      if (child1 >= 0) {
        nodes_[node].height = 1 + std::max(nodes_[child1].height, nodes_[child2].height);
        nodes_[node].aabb = nodes_[child1].aabb.united(nodes_[child2].aabb);
      }
      node = nodes_[node].parent;
    }
  }

  // Rotates an unbalanced subtree; returns the new subtree root.
  int balance(int node) {
    if (nodes_[node].body >= 0 || nodes_[node].height < 2) return node;
    const int child1 = nodes_[node].child1;
    const int child2 = nodes_[node].child2;
    const int balance_factor = nodes_[child2].height - nodes_[child1].height;
    if (balance_factor > 1) return rotate_left(node);
    if (balance_factor < -1) return rotate_right(node);
    return node;
  }

  int rotate_left(int node) {
    const int child2 = nodes_[node].child2;
    const int grandchild1 = nodes_[child2].child1;
    const int grandchild2 = nodes_[child2].child2;
    // child2 takes node's place.
    nodes_[child2].parent = nodes_[node].parent;
    if (nodes_[node].parent >= 0) {
      if (nodes_[nodes_[node].parent].child1 == node) {
        nodes_[nodes_[node].parent].child1 = child2;
      } else {
        nodes_[nodes_[node].parent].child2 = child2;
      }
    } else {
      root_ = child2;
    }
    nodes_[node].parent = child2;
    // The taller grandchild stays with child2; the other moves down.
    if (nodes_[grandchild1].height > nodes_[grandchild2].height) {
      nodes_[child2].child2 = grandchild1;
      nodes_[node].child2 = grandchild2;
      nodes_[grandchild2].parent = node;
    } else {
      nodes_[child2].child2 = grandchild2;
      nodes_[node].child2 = grandchild1;
      nodes_[grandchild1].parent = node;
    }
    nodes_[child2].child1 = node;
    nodes_[node].aabb = nodes_[nodes_[node].child1].aabb.united(nodes_[nodes_[node].child2].aabb);
    nodes_[child2].aabb =
        nodes_[nodes_[child2].child1].aabb.united(nodes_[nodes_[child2].child2].aabb);
    nodes_[node].height =
        1 + std::max(nodes_[nodes_[node].child1].height, nodes_[nodes_[node].child2].height);
    nodes_[child2].height =
        1 + std::max(nodes_[nodes_[child2].child1].height, nodes_[nodes_[child2].child2].height);
    return child2;
  }

  int rotate_right(int node) {
    const int child1 = nodes_[node].child1;
    const int grandchild1 = nodes_[child1].child1;
    const int grandchild2 = nodes_[child1].child2;
    nodes_[child1].parent = nodes_[node].parent;
    if (nodes_[node].parent >= 0) {
      if (nodes_[nodes_[node].parent].child1 == node) {
        nodes_[nodes_[node].parent].child1 = child1;
      } else {
        nodes_[nodes_[node].parent].child2 = child1;
      }
    } else {
      root_ = child1;
    }
    nodes_[node].parent = child1;
    if (nodes_[grandchild1].height > nodes_[grandchild2].height) {
      nodes_[child1].child1 = grandchild1;
      nodes_[node].child1 = grandchild2;
      nodes_[grandchild2].parent = node;
    } else {
      nodes_[child1].child1 = grandchild2;
      nodes_[node].child1 = grandchild1;
      nodes_[grandchild1].parent = node;
    }
    nodes_[child1].child2 = node;
    nodes_[node].aabb = nodes_[nodes_[node].child1].aabb.united(nodes_[nodes_[node].child2].aabb);
    nodes_[child1].aabb =
        nodes_[nodes_[child1].child1].aabb.united(nodes_[nodes_[child1].child2].aabb);
    nodes_[node].height =
        1 + std::max(nodes_[nodes_[node].child1].height, nodes_[nodes_[node].child2].height);
    nodes_[child1].height =
        1 + std::max(nodes_[nodes_[child1].child1].height, nodes_[nodes_[child1].child2].height);
    return child1;
  }

  std::vector<Node> nodes_;
  std::vector<int> free_nodes_;
  std::vector<BroadphaseBodyInput> bodies_;
  std::vector<char> alive_;
  std::vector<int> leaf_of_body_;
  int root_ = -1;
  double fatten_;
  mutable VisitCounter node_visits_;
};

// --- Sweep and prune --------------------------------------------------------

class SweepAndPrune {
 public:
  void build(const std::vector<BroadphaseBodyInput>& bodies) {
    bodies_ = bodies;
    alive_.assign(bodies_.size(), 1);
    endpoints_.clear();
    for (std::size_t i = 0; i < bodies_.size(); ++i) {
      endpoints_.push_back(Endpoint{bodies_[i].aabb.min.x, static_cast<int>(i), true});
      endpoints_.push_back(Endpoint{bodies_[i].aabb.max.x, static_cast<int>(i), false});
    }
    std::sort(endpoints_.begin(), endpoints_.end(), endpoint_less);
    rebuild_positions();
  }

  std::size_t insert_body(const BroadphaseBodyInput& body) {
    bodies_.push_back(body);
    alive_.push_back(1);
    min_pos_.push_back(-1);
    max_pos_.push_back(-1);
    const std::size_t index = bodies_.size() - 1;
    insert_endpoint(Endpoint{body.aabb.min.x, static_cast<int>(index), true});
    insert_endpoint(Endpoint{body.aabb.max.x, static_cast<int>(index), false});
    return index;
  }

  void remove_body(std::size_t index) {
    if (index >= bodies_.size() || !alive_[index]) return;
    alive_[index] = 0;
    endpoints_.erase(std::remove_if(endpoints_.begin(), endpoints_.end(),
                                     [index](const Endpoint& e) {
                                       return e.body == static_cast<int>(index);
                                     }),
                     endpoints_.end());
    rebuild_positions();
  }

  void update_body(std::size_t index, const BroadphaseAabb& new_aabb) {
    if (index >= bodies_.size() || !alive_[index]) return;
    bodies_[index].aabb = new_aabb;
    move_endpoint(min_pos_[index], new_aabb.min.x);
    move_endpoint(max_pos_[index], new_aabb.max.x);
  }

  std::vector<BroadphasePair> generate_pairs_native() {
    std::vector<BroadphasePair> pairs;
    std::vector<int> active;
    for (const Endpoint& endpoint : endpoints_) {
      node_visits_.add();
      if (endpoint.is_min) {
        const BroadphaseBodyInput& body = bodies_[endpoint.body];
        for (int other : active) {
          const BroadphaseBodyInput& candidate = bodies_[other];
          if (body.aabb.min.y <= candidate.aabb.max.y &&
              candidate.aabb.min.y <= body.aabb.max.y &&
              body.aabb.min.z <= candidate.aabb.max.z &&
              candidate.aabb.min.z <= body.aabb.max.z) {
            if (auto pair = make_broadphase_pair(body.id, candidate.id)) {
              pairs.push_back(pair.value());
            }
          }
        }
        active.push_back(endpoint.body);
      } else {
        for (std::size_t i = 0; i < active.size(); ++i) {
          if (active[i] == endpoint.body) {
            active[i] = active.back();
            active.pop_back();
            break;
          }
        }
      }
    }
    return pairs;
  }

  void query_aabb(const BroadphaseAabb& bounds, std::vector<BodyId>& out) const {
    // X-overlap candidates: bodies whose x interval intersects the
    // query x range. Y/Z filtering is the caller's tight test.
    std::vector<char> started(bodies_.size(), 0);
    for (const Endpoint& endpoint : endpoints_) {
      node_visits_.add();
      if (endpoint.value > bounds.max.x) break;
      if (endpoint.is_min) {
        started[endpoint.body] = 1;
      } else if (endpoint.value < bounds.min.x) {
        started[endpoint.body] = 0;
      }
    }
    for (std::size_t i = 0; i < bodies_.size(); ++i) {
      if (alive_[i] && started[i]) out.push_back(bodies_[i].id);
    }
  }

  std::size_t memory_bytes() const {
    return endpoints_.capacity() * sizeof(Endpoint) +
           bodies_.capacity() * sizeof(BroadphaseBodyInput) +
           (min_pos_.capacity() + max_pos_.capacity()) * sizeof(int) + alive_.capacity();
  }
  std::uint64_t node_visits() const { return node_visits_.get(); }
  void reset_visits() { node_visits_.reset(); }
  const std::vector<BroadphaseBodyInput>& bodies() const { return bodies_; }
  bool alive(std::size_t index) const { return index < alive_.size() && alive_[index] != 0; }

 private:
  struct Endpoint {
    double value = 0.0;
    int body = -1;
    bool is_min = true;
  };

  // Inclusive bounds: at equal values, min endpoints sort before
  // max endpoints so touching intervals pair.
  static bool endpoint_less(const Endpoint& a, const Endpoint& b) {
    if (a.value != b.value) return a.value < b.value;
    if (a.is_min != b.is_min) return a.is_min;
    return a.body < b.body;
  }

  void rebuild_positions() {
    min_pos_.assign(bodies_.size(), -1);
    max_pos_.assign(bodies_.size(), -1);
    for (std::size_t i = 0; i < endpoints_.size(); ++i) {
      if (endpoints_[i].is_min) {
        min_pos_[endpoints_[i].body] = static_cast<int>(i);
      } else {
        max_pos_[endpoints_[i].body] = static_cast<int>(i);
      }
    }
  }

  void insert_endpoint(Endpoint endpoint) {
    const auto it = std::lower_bound(endpoints_.begin(), endpoints_.end(), endpoint,
                                     endpoint_less);
    const std::size_t at = static_cast<std::size_t>(it - endpoints_.begin());
    endpoints_.insert(it, endpoint);
    for (std::size_t i = at; i < endpoints_.size(); ++i) note_position(static_cast<int>(i));
  }

  void note_position(int position) {
    const Endpoint& endpoint = endpoints_[position];
    if (endpoint.is_min) {
      min_pos_[endpoint.body] = position;
    } else {
      max_pos_[endpoint.body] = position;
    }
  }

  void move_endpoint(int position, double new_value) {
    if (position < 0) return;
    endpoints_[position].value = new_value;
    int i = position;
    while (i > 0 && endpoint_less(endpoints_[i], endpoints_[i - 1])) {
      std::swap(endpoints_[i], endpoints_[i - 1]);
      note_position(i);
      note_position(i - 1);
      --i;
    }
    while (i + 1 < static_cast<int>(endpoints_.size()) &&
           endpoint_less(endpoints_[i + 1], endpoints_[i])) {
      std::swap(endpoints_[i], endpoints_[i + 1]);
      note_position(i);
      note_position(i + 1);
      ++i;
    }
  }

  std::vector<Endpoint> endpoints_;
  std::vector<BroadphaseBodyInput> bodies_;
  std::vector<char> alive_;
  std::vector<int> min_pos_;
  std::vector<int> max_pos_;
  mutable VisitCounter node_visits_;
};

// --- Spatial hash grid ------------------------------------------------------

class SpatialHashGrid {
 public:
  explicit SpatialHashGrid(double cell_size_m = 4.0) : cell_size_(cell_size_m) {}

  void build(const std::vector<BroadphaseBodyInput>& bodies) {
    bodies_ = bodies;
    alive_.assign(bodies_.size(), 1);
    body_cells_.assign(bodies_.size(), {});
    body_overflow_.assign(bodies_.size(), 0);
    seen_.assign(bodies_.size(), 0);
    cells_.clear();
    overflow_.clear();
    for (std::size_t i = 0; i < bodies_.size(); ++i) insert_into_cells(static_cast<int>(i));
  }

  std::size_t insert_body(const BroadphaseBodyInput& body) {
    bodies_.push_back(body);
    alive_.push_back(1);
    body_cells_.push_back({});
    body_overflow_.push_back(0);
    seen_.push_back(0);
    const std::size_t index = bodies_.size() - 1;
    insert_into_cells(static_cast<int>(index));
    return index;
  }

  void remove_body(std::size_t index) {
    if (index >= bodies_.size() || !alive_[index]) return;
    remove_from_cells(static_cast<int>(index));
    alive_[index] = 0;
  }

  void update_body(std::size_t index, const BroadphaseAabb& new_aabb) {
    if (index >= bodies_.size() || !alive_[index]) return;
    const CellRange old_range = range_of(bodies_[index].aabb);
    const CellRange new_range = range_of(new_aabb);
    bodies_[index].aabb = new_aabb;
    if (old_range == new_range && !body_overflow_[index]) return;
    remove_from_cells(static_cast<int>(index));
    insert_into_cells(static_cast<int>(index));
  }

  std::vector<BroadphasePair> generate_pairs_native() {
    std::vector<BroadphasePair> pairs;
    for (std::size_t i = 0; i < bodies_.size(); ++i) {
      if (!alive_[i]) continue;
      ++stamp_;
      auto consider = [&](int j) {
        if (j == static_cast<int>(i) || seen_[j] == stamp_) return;
        seen_[j] = stamp_;
        if (bodies_[i].id < bodies_[j].id) {
          if (auto pair = make_broadphase_pair(bodies_[i].id, bodies_[j].id)) {
            pairs.push_back(pair.value());
          }
        }
      };
      if (body_overflow_[i]) {
        for (std::size_t j = 0; j < bodies_.size(); ++j) {
          if (alive_[j]) consider(static_cast<int>(j));
        }
      } else {
        for (const CellKey& cell : body_cells_[i]) {
          auto it = cells_.find(cell);
          if (it == cells_.end()) continue;
          cell_visits_.add();
          for (int j : it->second) consider(j);
        }
        for (int j : overflow_) consider(j);
      }
    }
    return pairs;
  }

  void query_aabb(const BroadphaseAabb& bounds, std::vector<BodyId>& out) const {
    // No shared dedup state: queries run in parallel against the
    // same grid. A body in several cells may appear more than
    // once; callers canonicalize (sort + unique).
    auto consider = [&](int j) { out.push_back(bodies_[j].id); };
    const CellRange range = range_of(bounds);
    const std::int64_t cell_count = (range.max_x - range.min_x + 1) *
                                    (range.max_y - range.min_y + 1) *
                                    (range.max_z - range.min_z + 1);
    if (cell_count > 4096) {
      // Huge query: scanning bodies is cheaper than enumerating
      // mostly-empty cells; still a candidate superset.
      for (std::size_t j = 0; j < bodies_.size(); ++j) {
        if (alive_[j] && bodies_[j].aabb.overlaps(bounds)) consider(static_cast<int>(j));
      }
      return;
    }
    for (std::int64_t x = range.min_x; x <= range.max_x; ++x) {
      for (std::int64_t y = range.min_y; y <= range.max_y; ++y) {
        for (std::int64_t z = range.min_z; z <= range.max_z; ++z) {
          auto it = cells_.find(CellKey{x, y, z});
          if (it == cells_.end()) continue;
          cell_visits_.add();
          for (int j : it->second) consider(j);
        }
      }
    }
    for (int j : overflow_) consider(j);
  }

  std::size_t memory_bytes() const {
    std::size_t bytes = bodies_.capacity() * sizeof(BroadphaseBodyInput) +
                        alive_.capacity() + seen_.capacity() * sizeof(std::uint32_t) +
                        overflow_.capacity() * sizeof(int);
    bytes += cells_.size() * (sizeof(CellKey) + sizeof(std::vector<int>) + 32);
    for (const auto& [key, members] : cells_) {
      (void)key;
      bytes += members.capacity() * sizeof(int);
    }
    for (const auto& cells : body_cells_) bytes += cells.capacity() * sizeof(CellKey);
    return bytes;
  }
  std::uint64_t node_visits() const { return cell_visits_.get(); }
  void reset_visits() { cell_visits_.reset(); }
  const std::vector<BroadphaseBodyInput>& bodies() const { return bodies_; }
  bool alive(std::size_t index) const { return index < alive_.size() && alive_[index] != 0; }
  std::size_t overflow_count() const { return overflow_.size(); }

 private:
  struct CellKey {
    std::int64_t x = 0;
    std::int64_t y = 0;
    std::int64_t z = 0;
    bool operator==(const CellKey& other) const {
      return x == other.x && y == other.y && z == other.z;
    }
  };
  struct CellKeyHash {
    std::size_t operator()(const CellKey& key) const noexcept {
      std::uint64_t h = static_cast<std::uint64_t>(key.x) * 0x9E3779B97F4A7C15ull;
      h ^= static_cast<std::uint64_t>(key.y) * 0xC2B2AE3D27D4EB4Full;
      h ^= static_cast<std::uint64_t>(key.z) * 0x165667B19E3779F9ull;
      return static_cast<std::size_t>(h ^ (h >> 29));
    }
  };
  struct CellRange {
    std::int64_t min_x = 0, min_y = 0, min_z = 0;
    std::int64_t max_x = -1, max_y = -1, max_z = -1;
    bool operator==(const CellRange& other) const {
      return min_x == other.min_x && min_y == other.min_y && min_z == other.min_z &&
             max_x == other.max_x && max_y == other.max_y && max_z == other.max_z;
    }
  };

  static constexpr std::int64_t kMaxCellsPerBody = 64;

  std::int64_t cell_of(double value) const {
    return static_cast<std::int64_t>(std::floor(value / cell_size_));
  }
  CellRange range_of(const BroadphaseAabb& aabb) const {
    return CellRange{cell_of(aabb.min.x), cell_of(aabb.min.y), cell_of(aabb.min.z),
                     cell_of(aabb.max.x), cell_of(aabb.max.y), cell_of(aabb.max.z)};
  }

  void insert_into_cells(int index) {
    const CellRange range = range_of(bodies_[index].aabb);
    const std::int64_t count = (range.max_x - range.min_x + 1) *
                               (range.max_y - range.min_y + 1) *
                               (range.max_z - range.min_z + 1);
    if (count > kMaxCellsPerBody) {
      body_overflow_[index] = 1;
      overflow_.push_back(index);
      return;
    }
    body_overflow_[index] = 0;
    for (std::int64_t x = range.min_x; x <= range.max_x; ++x) {
      for (std::int64_t y = range.min_y; y <= range.max_y; ++y) {
        for (std::int64_t z = range.min_z; z <= range.max_z; ++z) {
          const CellKey key{x, y, z};
          cells_[key].push_back(index);
          body_cells_[index].push_back(key);
        }
      }
    }
  }

  void remove_from_cells(int index) {
    if (body_overflow_[index]) {
      for (std::size_t i = 0; i < overflow_.size(); ++i) {
        if (overflow_[i] == index) {
          overflow_[i] = overflow_.back();
          overflow_.pop_back();
          break;
        }
      }
      body_overflow_[index] = 0;
      return;
    }
    for (const CellKey& key : body_cells_[index]) {
      auto it = cells_.find(key);
      if (it == cells_.end()) continue;
      std::vector<int>& members = it->second;
      for (std::size_t i = 0; i < members.size(); ++i) {
        if (members[i] == index) {
          members[i] = members.back();
          members.pop_back();
          break;
        }
      }
      if (members.empty()) cells_.erase(it);
    }
    body_cells_[index].clear();
  }

  double cell_size_;
  std::unordered_map<CellKey, std::vector<int>, CellKeyHash> cells_;
  std::vector<int> overflow_;
  std::vector<BroadphaseBodyInput> bodies_;
  std::vector<char> alive_;
  std::vector<std::vector<CellKey>> body_cells_;
  std::vector<char> body_overflow_;
  mutable std::vector<std::uint32_t> seen_;
  mutable std::uint32_t stamp_ = 0;
  mutable VisitCounter cell_visits_;
};

// --- Hybrid static/dynamic ----------------------------------------------------

class HybridStaticDynamic {
 public:
  explicit HybridStaticDynamic(double grid_cell_size_m = 4.0)
      : grid_(grid_cell_size_m) {}

  void build(const std::vector<BroadphaseBodyInput>& bodies) {
    bodies_ = bodies;
    alive_.assign(bodies_.size(), 1);
    route_.assign(bodies_.size(), Route{});
    std::vector<BroadphaseBodyInput> statics;
    std::vector<BroadphaseBodyInput> dynamics;
    for (std::size_t i = 0; i < bodies_.size(); ++i) {
      if (bodies_[i].type == BodyType::Static) {
        route_[i] = Route{true, statics.size()};
        statics.push_back(bodies_[i]);
      } else {
        route_[i] = Route{false, dynamics.size()};
        dynamics.push_back(bodies_[i]);
      }
    }
    static_tree_.build(statics);
    grid_.build(dynamics);
  }

  std::size_t insert_body(const BroadphaseBodyInput& body) {
    bodies_.push_back(body);
    alive_.push_back(1);
    const std::size_t index = bodies_.size() - 1;
    if (body.type == BodyType::Static) {
      route_.push_back(Route{true, static_tree_.insert_body(body)});
    } else {
      route_.push_back(Route{false, grid_.insert_body(body)});
    }
    return index;
  }

  void remove_body(std::size_t index) {
    if (index >= bodies_.size() || !alive_[index]) return;
    if (route_[index].is_static) {
      static_tree_.remove_body(route_[index].local);
    } else {
      grid_.remove_body(route_[index].local);
    }
    alive_[index] = 0;
  }

  void update_body(std::size_t index, const BroadphaseAabb& new_aabb) {
    if (index >= bodies_.size() || !alive_[index]) return;
    bodies_[index].aabb = new_aabb;
    if (route_[index].is_static) {
      static_tree_.update_body(route_[index].local, new_aabb);
    } else {
      grid_.update_body(route_[index].local, new_aabb);
    }
  }

  std::vector<BroadphasePair> generate_pairs_native() {
    std::vector<BroadphasePair> pairs = grid_.generate_pairs_native();
    std::vector<BodyId> hits;
    for (std::size_t i = 0; i < bodies_.size(); ++i) {
      if (!alive_[i] || route_[i].is_static) continue;
      hits.clear();
      static_tree_.query_aabb(bodies_[i].aabb, hits);
      for (BodyId other : hits) {
        if (auto pair = make_broadphase_pair(bodies_[i].id, other)) {
          pairs.push_back(pair.value());
        }
      }
    }
    return pairs;
  }

  void query_aabb(const BroadphaseAabb& bounds, std::vector<BodyId>& out) const {
    static_tree_.query_aabb(bounds, out);
    grid_.query_aabb(bounds, out);
  }

  std::size_t memory_bytes() const {
    return static_tree_.memory_bytes() + grid_.memory_bytes() +
           bodies_.capacity() * sizeof(BroadphaseBodyInput) +
           route_.capacity() * sizeof(Route) + alive_.capacity();
  }
  std::uint64_t node_visits() const { return static_tree_.node_visits() + grid_.node_visits(); }
  void reset_visits() {
    static_tree_.reset_visits();
    grid_.reset_visits();
  }
  const std::vector<BroadphaseBodyInput>& bodies() const { return bodies_; }
  bool alive(std::size_t index) const { return index < alive_.size() && alive_[index] != 0; }

 private:
  struct Route {
    bool is_static = false;
    std::size_t local = 0;
  };
  DynamicAabbTree static_tree_;
  SpatialHashGrid grid_;
  std::vector<BroadphaseBodyInput> bodies_;
  std::vector<char> alive_;
  std::vector<Route> route_;
};

// --- Brute-force reference ----------------------------------------------------

// Eligible tight-AABB pairs by O(N^2) enumeration, including the
// plane pass. This is the completeness reference every structure
// is gated against.
inline std::vector<BroadphasePair> brute_force_pairs(
    const std::vector<BroadphaseBodyInput>& bodies, const BroadphaseFilterContext& context) {
  std::vector<BroadphasePair> pairs;
  for (std::size_t i = 0; i < bodies.size(); ++i) {
    for (std::size_t j = i + 1; j < bodies.size(); ++j) {
      const BroadphaseBodyInput& a = bodies[i];
      const BroadphaseBodyInput& b = bodies[j];
      if (broadphase_pair_exclusion(a, b, context) != BroadphaseExclusion::None) continue;
      bool candidate = false;
      if (a.unbounded_plane && b.unbounded_plane) {
        candidate = false;  // static-static, already excluded
      } else if (a.unbounded_plane) {
        candidate = plane_aabb_candidate(a.plane_normal, a.plane_offset, b.aabb);
      } else if (b.unbounded_plane) {
        candidate = plane_aabb_candidate(b.plane_normal, b.plane_offset, a.aabb);
      } else {
        candidate = a.aabb.overlaps(b.aabb);
      }
      if (candidate) {
        if (auto pair = make_broadphase_pair(a.id, b.id)) pairs.push_back(pair.value());
      }
    }
  }
  canonicalize_pairs(pairs);
  return pairs;
}

// Plane pass shared by all structures: plane vs finite bodies.
inline void append_plane_pairs(const std::vector<BroadphaseBodyInput>& bodies,
                               const BroadphaseFilterContext& context,
                               std::vector<BroadphasePair>& pairs) {
  for (const BroadphaseBodyInput& plane : bodies) {
    if (!plane.unbounded_plane) continue;
    for (const BroadphaseBodyInput& body : bodies) {
      if (body.unbounded_plane || body.id == plane.id) continue;
      if (broadphase_pair_exclusion(plane, body, context) != BroadphaseExclusion::None) {
        continue;
      }
      if (plane_aabb_candidate(plane.plane_normal, plane.plane_offset, body.aabb)) {
        if (auto pair = make_broadphase_pair(plane.id, body.id)) pairs.push_back(pair.value());
      }
    }
  }
}

// Post-filter raw candidates to eligible tight-overlap pairs. The
// result must equal brute_force_pairs for a correct structure.
inline std::vector<BroadphasePair> tight_filter_pairs(
    const std::vector<BroadphasePair>& raw, const std::vector<BroadphaseBodyInput>& bodies,
    const BroadphaseFilterContext& context) {
  std::unordered_map<BodyId, const BroadphaseBodyInput*, BodyIdHash> by_id;
  for (const BroadphaseBodyInput& body : bodies) by_id[body.id] = &body;
  std::vector<BroadphasePair> out;
  for (const BroadphasePair& pair : raw) {
    auto ia = by_id.find(pair.a);
    auto ib = by_id.find(pair.b);
    if (ia == by_id.end() || ib == by_id.end()) continue;
    const BroadphaseBodyInput& a = *ia->second;
    const BroadphaseBodyInput& b = *ib->second;
    if (broadphase_pair_exclusion(a, b, context) != BroadphaseExclusion::None) continue;
    bool candidate = false;
    if (a.unbounded_plane && !b.unbounded_plane) {
      candidate = plane_aabb_candidate(a.plane_normal, a.plane_offset, b.aabb);
    } else if (b.unbounded_plane && !a.unbounded_plane) {
      candidate = plane_aabb_candidate(b.plane_normal, b.plane_offset, a.aabb);
    } else if (!a.unbounded_plane && !b.unbounded_plane) {
      candidate = a.aabb.overlaps(b.aabb);
    }
    if (candidate) out.push_back(pair);
  }
  canonicalize_pairs(out);
  return out;
}


// Deterministic pair ownership over shared registration lives in
// production code now (wf::physics::shared_pair_owner_region,
// broadphase.h): home region of the smaller BodyId when the other
// body is registered there, otherwise the smallest shared
// registered region. The design-phase prototype that lived here
// was removed when the production function landed (identical
// semantics; see design doc section 2.4).

// --- Regioned wrapper -----------------------------------------------------------

// Per-region structure instances with pair-owner filtering. Bodies
// register in every overlapped region; a pair is kept only from
// the home region of its smaller BodyId, then merged canonically.
template <typename Structure>
class RegionedIndex {
 public:
  void build(const std::vector<BroadphaseBodyInput>& bodies) {
    bodies_ = bodies;
    regions_.clear();
    std::map<world::ChunkCoord, std::vector<BroadphaseBodyInput>> per_region;
    for (const BroadphaseBodyInput& body : bodies_) {
      if (body.unbounded_plane) continue;
      for (world::ChunkCoord region : body.registered_regions) {
        per_region[region].push_back(body);
      }
    }
    for (auto& [region, members] : per_region) {
      Structure structure;
      structure.build(members);
      regions_.emplace(region, std::move(structure));
    }
  }

  // Native per-region generation with owner filtering. workers > 1
  // runs regions as JobSystem jobs; the merge is canonical either
  // way, so results are worker-count independent.
  std::vector<BroadphasePair> generate_pairs(const BroadphaseFilterContext& context,
                                             std::uint32_t workers) {
    std::vector<std::pair<world::ChunkCoord, Structure*>> work;
    for (auto& [region, structure] : regions_) work.emplace_back(region, &structure);
    std::vector<std::vector<BroadphasePair>> per_region(work.size());
    auto run_one = [&](std::size_t slot) {
      const world::ChunkCoord region = work[slot].first;
      std::vector<BroadphasePair> raw = work[slot].second->generate_pairs_native();
      for (const BroadphasePair& pair : raw) {
        const BroadphaseBodyInput* a = find_body(pair.a);
        const BroadphaseBodyInput* b = find_body(pair.b);
        if (a == nullptr || b == nullptr) continue;
        if (shared_pair_owner_region(*a, *b) != region) {
          continue;
        }
        per_region[slot].push_back(pair);
      }
    };
    if (workers <= 1 || work.size() <= 1) {
      for (std::size_t i = 0; i < work.size(); ++i) run_one(i);
    } else {
      JobSystem jobs(workers);
      jobs.start();
      for (std::size_t i = 0; i < work.size(); ++i) {
        (void)jobs.submit([&run_one, i](JobContext&) { run_one(i); });
      }
      (void)jobs.wait_idle(120.0);
      jobs.stop();
    }
    std::vector<BroadphasePair> pairs;
    for (auto& region_pairs : per_region) {
      pairs.insert(pairs.end(), region_pairs.begin(), region_pairs.end());
    }
    append_plane_pairs(bodies_, context, pairs);
    canonicalize_pairs(pairs);
    return pairs;
  }

  // Parallel per-body query generation (uniform across structures):
  // each body queries the regioned index with its tight AABB and
  // emits pairs with greater BodyIds. Used for worker-scaling
  // measurement and worker-count consistency checks.
  std::vector<BroadphasePair> generate_pairs_by_query(std::uint32_t workers) {
    std::vector<std::vector<BroadphasePair>> per_body(bodies_.size());
    auto run_body = [&](std::size_t i) {
      const BroadphaseBodyInput& body = bodies_[i];
      if (body.unbounded_plane) return;
      std::vector<BodyId> hits;
      query_aabb(body.aabb, hits);
      for (BodyId other : hits) {
        if (body.id < other) {
          if (auto pair = make_broadphase_pair(body.id, other)) {
            per_body[i].push_back(pair.value());
          }
        }
      }
    };
    if (workers <= 1) {
      for (std::size_t i = 0; i < bodies_.size(); ++i) run_body(i);
    } else {
      JobSystem jobs(workers);
      jobs.start();
      const std::size_t slice = (bodies_.size() + workers * 4 - 1) / (workers * 4);
      for (std::size_t begin = 0; begin < bodies_.size(); begin += slice) {
        const std::size_t end = std::min(bodies_.size(), begin + slice);
        (void)jobs.submit([&run_body, begin, end](JobContext&) {
          for (std::size_t i = begin; i < end; ++i) run_body(i);
        });
      }
      (void)jobs.wait_idle(120.0);
      jobs.stop();
    }
    std::vector<BroadphasePair> pairs;
    for (auto& body_pairs : per_body) {
      pairs.insert(pairs.end(), body_pairs.begin(), body_pairs.end());
    }
    canonicalize_pairs(pairs);
    return pairs;
  }

  void query_aabb(const BroadphaseAabb& bounds, std::vector<BodyId>& out) const {
    const std::int32_t cx0 = world::chunk_of(bounds.min).cx;
    const std::int32_t cx1 = world::chunk_of(bounds.max).cx;
    const std::int32_t cz0 = world::chunk_of(bounds.min).cz;
    const std::int32_t cz1 = world::chunk_of(bounds.max).cz;
    std::vector<BodyId> collected;
    for (std::int32_t cx = cx0; cx <= cx1; ++cx) {
      for (std::int32_t cz = cz0; cz <= cz1; ++cz) {
        auto it = regions_.find(world::ChunkCoord{cx, cz});
        if (it == regions_.end()) continue;
        it->second.query_aabb(bounds, collected);
      }
    }
    std::sort(collected.begin(), collected.end());
    collected.erase(std::unique(collected.begin(), collected.end()), collected.end());
    out.insert(out.end(), collected.begin(), collected.end());
  }

  std::size_t memory_bytes() const {
    std::size_t bytes = bodies_.capacity() * sizeof(BroadphaseBodyInput);
    for (const auto& [region, structure] : regions_) {
      (void)region;
      bytes += structure.memory_bytes();
    }
    return bytes;
  }
  std::uint64_t node_visits() const {
    std::uint64_t visits = 0;
    for (const auto& [region, structure] : regions_) {
      (void)region;
      visits += structure.node_visits();
    }
    return visits;
  }
  void reset_visits() {
    for (auto& [region, structure] : regions_) {
      (void)region;
      structure.reset_visits();
    }
  }
  const std::vector<BroadphaseBodyInput>& bodies() const { return bodies_; }
  std::size_t region_count() const { return regions_.size(); }

 private:
  const BroadphaseBodyInput* find_body(BodyId id) const {
    // bodies_ is sorted by BodyId in all harness scenes.
    std::size_t lo = 0;
    std::size_t hi = bodies_.size();
    while (lo < hi) {
      const std::size_t mid = lo + (hi - lo) / 2;
      if (bodies_[mid].id < id) {
        lo = mid + 1;
      } else {
        hi = mid;
      }
    }
    if (lo < bodies_.size() && bodies_[lo].id == id) return &bodies_[lo];
    return nullptr;
  }

  std::vector<BroadphaseBodyInput> bodies_;
  std::map<world::ChunkCoord, Structure> regions_;
};

// --- Scenes -------------------------------------------------------------------

inline ShapeHandle bench_shape_handle(std::uint64_t seed) {
  ShapeHandle handle;
  handle.version = 1;
  for (std::size_t i = 0; i < handle.content_hash.size(); ++i) {
    handle.content_hash[i] = static_cast<std::uint8_t>((seed >> (8 * (i % 8))) + i * 31);
  }
  if (!handle.valid()) handle.content_hash[0] = 1;
  return handle;
}

inline BroadphaseBodyInput make_bench_body(std::uint64_t counter, BodyType type,
                                           const BroadphaseAabb& aabb) {
  BroadphaseBodyInput body;
  body.id = BodyId{77, counter};
  body.shape = bench_shape_handle(counter + 1);
  body.type = type;
  body.aabb = aabb;
  const world::WorldPosition center = aabb.center();
  body.home_region = world::chunk_of(center);
  body.registered_regions = regions_overlapped_by(center, aabb.half_extents());
  body.filter = CollisionFilter{1u, 0xFFFFFFFFu};
  body.shape_ready = true;
  body.region_active = true;
  return body;
}

inline BroadphaseBodyInput make_ground_plane(std::uint64_t counter) {
  BroadphaseBodyInput body;
  body.id = BodyId{77, counter};
  body.shape = bench_shape_handle(counter + 1);
  body.type = BodyType::Static;
  body.unbounded_plane = true;
  body.plane_normal = Vec3{0.0f, 1.0f, 0.0f};
  body.plane_offset = 0.0;  // solid where y <= 0
  body.home_region = world::ChunkCoord{0, 0};
  body.registered_regions = {body.home_region};
  body.filter = CollisionFilter{1u, 0xFFFFFFFFu};
  body.shape_ready = true;
  body.region_active = true;
  return body;
}

struct BenchScene {
  const char* name = "";
  std::vector<BroadphaseBodyInput> bodies;  // sorted by BodyId
  std::vector<world::WorldPosition> velocities;  // per body, m/step-batch
  world::WorldPosition extent_min{-750.0, 0.0, -750.0};
  world::WorldPosition extent_max{750.0, 60.0, 750.0};
};

inline void finish_scene(BenchScene& scene) {
  std::sort(scene.bodies.begin(), scene.bodies.end(),
            [](const BroadphaseBodyInput& a, const BroadphaseBodyInput& b) {
              return a.id < b.id;
            });
  // Velocities were generated in creation order; re-derive a stable
  // per-body velocity from the ID so sorting cannot desync them.
  scene.velocities.clear();
  for (const BroadphaseBodyInput& body : scene.bodies) {
    std::mt19937_64 rng(body.id.low * 2654435761ull + 97);
    std::uniform_real_distribution<double> dist(-2.0, 2.0);
    if (body.type == BodyType::Static) {
      scene.velocities.push_back(world::WorldPosition{0.0, 0.0, 0.0});
    } else {
      scene.velocities.push_back(world::WorldPosition{dist(rng), dist(rng) * 0.25, dist(rng)});
    }
  }
}

inline BenchScene make_scene_static_heavy(std::uint64_t seed = 1001) {
  BenchScene scene;
  scene.name = "static_heavy";
  std::mt19937_64 rng(seed);
  std::uniform_real_distribution<double> jitter(-3.0, 3.0);
  std::uint64_t counter = 1;
  scene.bodies.push_back(make_ground_plane(counter++));
  // 4000 static props on a jittered grid across 3x3 regions.
  for (int gx = 0; gx < 64; ++gx) {
    for (int gz = 0; gz < 63; ++gz) {
      const double x = -720.0 + gx * 23.0 + jitter(rng);
      const double z = -720.0 + gz * 23.0 + jitter(rng);
      const double half = 1.0 + (counter % 5) * 0.5;
      scene.bodies.push_back(make_bench_body(
          counter++, BodyType::Static,
          aabb_from_center_half(world::WorldPosition{x, half, z}, half, half, half)));
    }
  }
  std::uniform_real_distribution<double> pos(-700.0, 700.0);
  for (int i = 0; i < 200; ++i) {
    scene.bodies.push_back(make_bench_body(
        counter++, BodyType::Dynamic,
        aabb_from_center_half(world::WorldPosition{pos(rng), 2.0, pos(rng)}, 0.5, 0.5, 0.5)));
  }
  finish_scene(scene);
  return scene;
}

inline BenchScene make_scene_dynamic_heavy(std::uint64_t seed = 2002) {
  BenchScene scene;
  scene.name = "dynamic_heavy";
  std::mt19937_64 rng(seed);
  std::uniform_real_distribution<double> pos(-700.0, 700.0);
  std::uniform_real_distribution<double> height(0.5, 30.0);
  std::uint64_t counter = 1;
  scene.bodies.push_back(make_ground_plane(counter++));
  for (int i = 0; i < 500; ++i) {
    const double half = 2.0 + (i % 7);
    scene.bodies.push_back(make_bench_body(
        counter++, BodyType::Static,
        aabb_from_center_half(world::WorldPosition{pos(rng), half, pos(rng)}, half, half, half)));
  }
  for (int i = 0; i < 3000; ++i) {
    scene.bodies.push_back(make_bench_body(
        counter++, i % 10 == 0 ? BodyType::Kinematic : BodyType::Dynamic,
        aabb_from_center_half(world::WorldPosition{pos(rng), height(rng), pos(rng)}, 0.4, 0.9,
                              0.4)));
  }
  finish_scene(scene);
  return scene;
}

inline BenchScene make_scene_dense_stack(std::uint64_t seed = 3003) {
  BenchScene scene;
  scene.name = "dense_stack";
  scene.extent_min = world::WorldPosition{-20.0, 0.0, -20.0};
  scene.extent_max = world::WorldPosition{20.0, 40.0, 20.0};
  std::mt19937_64 rng(seed);
  std::uniform_real_distribution<double> jitter(-0.2, 0.2);
  std::uint64_t counter = 1;
  scene.bodies.push_back(make_ground_plane(counter++));
  // 12x12x10 stack of 1 m boxes with jitter: dense contacts.
  for (int layer = 0; layer < 10; ++layer) {
    for (int gx = 0; gx < 12; ++gx) {
      for (int gz = 0; gz < 12; ++gz) {
        const double x = -6.0 + gx * 1.05 + jitter(rng);
        const double z = -6.0 + gz * 1.05 + jitter(rng);
        const double y = 0.5 + layer * 1.02;
        scene.bodies.push_back(make_bench_body(
            counter++, BodyType::Dynamic,
            aabb_from_center_half(world::WorldPosition{x, y, z}, 0.5, 0.5, 0.5)));
      }
    }
  }
  finish_scene(scene);
  return scene;
}

inline BenchScene make_scene_cross_region_large(std::uint64_t seed = 4004) {
  BenchScene scene;
  scene.name = "cross_region_large";
  std::mt19937_64 rng(seed);
  std::uniform_real_distribution<double> pos(-700.0, 700.0);
  std::uint64_t counter = 1;
  scene.bodies.push_back(make_ground_plane(counter++));
  // Large statics spanning multiple regions (up to the 2000 m cap
  // exercised at 1900 m), large dynamics at the 250 m cap, plus
  // ordinary bodies near region borders.
  for (int i = 0; i < 12; ++i) {
    const double extent = 300.0 + (i % 4) * 400.0;  // 300..1500 m
    scene.bodies.push_back(make_bench_body(
        counter++, BodyType::Static,
        aabb_from_center_half(world::WorldPosition{pos(rng) * 0.3, 10.0, pos(rng) * 0.3},
                              extent * 0.5, 10.0, extent * 0.5)));
  }
  scene.bodies.push_back(make_bench_body(
      counter++, BodyType::Static,
      aabb_from_center_half(world::WorldPosition{0.0, 5.0, 0.0}, 950.0, 5.0, 950.0)));
  for (int i = 0; i < 30; ++i) {
    const double extent = 60.0 + (i % 5) * 45.0;  // 60..240 m
    scene.bodies.push_back(make_bench_body(
        counter++, BodyType::Dynamic,
        aabb_from_center_half(world::WorldPosition{pos(rng), 15.0, pos(rng)}, extent * 0.5, 5.0,
                              extent * 0.5)));
  }
  for (int i = 0; i < 300; ++i) {
    // Border-straddling ordinary bodies near x/z = -500, 0, 500.
    const double border = (i % 3 - 1) * 500.0;
    scene.bodies.push_back(make_bench_body(
        counter++, i % 2 == 0 ? BodyType::Dynamic : BodyType::Static,
        aabb_from_center_half(world::WorldPosition{border + pos(rng) * 0.05, 2.0, pos(rng)},
                              1.5, 1.5, 1.5)));
  }
  finish_scene(scene);
  return scene;
}

inline BenchScene make_scene_extreme_aspect(std::uint64_t seed = 5005) {
  BenchScene scene;
  scene.name = "extreme_aspect";
  std::mt19937_64 rng(seed);
  std::uniform_real_distribution<double> pos(-600.0, 600.0);
  std::uint64_t counter = 1;
  scene.bodies.push_back(make_ground_plane(counter++));
  for (int i = 0; i < 2000; ++i) {
    const int axis = i % 3;
    double hx = 0.05, hy = 0.05, hz = 0.05;
    const double len = 20.0 + (i % 9) * 10.0;  // 20..100 m half-length
    if (axis == 0) hx = len;
    if (axis == 1) hy = len * 0.2;
    if (axis == 2) hz = len;
    scene.bodies.push_back(make_bench_body(
        counter++, i % 3 == 0 ? BodyType::Static : BodyType::Dynamic,
        aabb_from_center_half(world::WorldPosition{pos(rng), 5.0 + (i % 20), pos(rng)}, hx, hy,
                              hz)));
  }
  finish_scene(scene);
  return scene;
}

inline std::vector<BenchScene> make_all_scenes() {
  std::vector<BenchScene> scenes;
  scenes.push_back(make_scene_static_heavy());
  scenes.push_back(make_scene_dynamic_heavy());
  scenes.push_back(make_scene_dense_stack());
  scenes.push_back(make_scene_cross_region_large());
  scenes.push_back(make_scene_extreme_aspect());
  return scenes;
}

// Moves dynamic/kinematic bodies by their velocities with bounce
// inside the scene extent; recomputes home/registered regions.
inline void advance_scene(BenchScene& scene, double scale = 1.0) {
  for (std::size_t i = 0; i < scene.bodies.size(); ++i) {
    BroadphaseBodyInput& body = scene.bodies[i];
    if (body.unbounded_plane || body.type == BodyType::Static) continue;
    world::WorldPosition center = body.aabb.center();
    const Vec3 half = body.aabb.half_extents();
    world::WorldPosition velocity = scene.velocities[i];
    center.x += velocity.x * scale;
    center.y += velocity.y * scale;
    center.z += velocity.z * scale;
    auto bounce = [&](double& value, double& vel, double lo, double hi, double extent) {
      if (value - extent < lo) {
        value = lo + extent;
        vel = std::abs(vel);
      } else if (value + extent > hi) {
        value = hi - extent;
        vel = -std::abs(vel);
      }
    };
    bounce(center.x, velocity.x, scene.extent_min.x, scene.extent_max.x, half.x);
    bounce(center.y, velocity.y, 0.0, scene.extent_max.y, half.y);
    bounce(center.z, velocity.z, scene.extent_min.z, scene.extent_max.z, half.z);
    scene.velocities[i] = velocity;
    body.aabb = aabb_from_center_half(center, half.x, half.y, half.z);
    body.home_region = world::chunk_of(center);
    body.registered_regions = regions_overlapped_by(center, half);
  }
}

}  // namespace wf::physics::bench
