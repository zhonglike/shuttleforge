// WEFTFORGE physics: production broadphase + spatial queries
// (WF-M5-003). Per-region static/dynamic AABB trees, unbounded
// plane list, shared-registration pair ownership, immutable
// published generations with atomic swap, named capacity failure,
// and the five candidate spatial queries. See
// docs/design/M5_003_BROADPHASE_DESIGN.md sections 2-6.

#include "weftforge/physics/production_broadphase.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <map>
#include <set>
#include <unordered_map>
#include <utility>

namespace wf::physics {
namespace {

using Clock = std::chrono::steady_clock;

double elapsed_ms(Clock::time_point begin, Clock::time_point end) {
  return std::chrono::duration<double, std::milli>(end - begin).count();
}

bool storage_eligible(const BroadphaseBodyInput& body, BroadphaseExclusion* reason) {
  BroadphaseFilterContext all_classes;
  all_classes.class_mask = kCollisionClassAll;
  const BroadphaseExclusion exclusion = broadphase_body_exclusion(body, all_classes);
  if (reason != nullptr) *reason = exclusion;
  return exclusion == BroadphaseExclusion::None;
}

double body_fat_margin(const BroadphaseBodyInput& body, const BroadphaseConfig& config) {
  if (body.type == BodyType::Static) return 0.0;
  double margin = body.fatten_margin_m >= 0.0 ? body.fatten_margin_m : config.fatten_margin_m;
  if (config.dynamic_fatten_max_margin_m > 0.0) {
    margin = std::min(margin, config.dynamic_fatten_max_margin_m);
  }
  return std::max(0.0, margin);
}

const BroadphaseBodyInput* find_body(const BroadphaseInputSnapshot& snapshot, BodyId id) {
  std::size_t lo = 0;
  std::size_t hi = snapshot.bodies.size();
  while (lo < hi) {
    const std::size_t mid = lo + (hi - lo) / 2;
    if (snapshot.bodies[mid].id < id) {
      lo = mid + 1;
    } else {
      hi = mid;
    }
  }
  if (lo < snapshot.bodies.size() && snapshot.bodies[lo].id == id) {
    return &snapshot.bodies[lo];
  }
  return nullptr;
}

// --- AABB tree ---------------------------------------------------------------

class AabbTree {
 public:
  struct LeafInfo {
    BodyId id = kInvalidBodyId;
    BroadphaseAabb tight;
    double margin = 0.0;
  };

  void clear() {
    nodes_.clear();
    free_nodes_.clear();
    leaves_.clear();
    alive_.clear();
    slot_of_.clear();
    leaf_node_.clear();
    root_ = -1;
  }

  bool empty() const { return root_ < 0; }
  std::size_t leaf_count() const { return slot_of_.size(); }
  int height() const { return root_ < 0 ? 0 : nodes_[root_].height; }

  const LeafInfo* leaf(BodyId id) const {
    auto it = slot_of_.find(id);
    if (it == slot_of_.end()) return nullptr;
    return &leaves_[it->second];
  }

  std::vector<LeafInfo> live_leaves() const {
    std::vector<LeafInfo> out;
    out.reserve(slot_of_.size());
    for (std::size_t i = 0; i < leaves_.size(); ++i) {
      if (alive_[i]) out.push_back(leaves_[i]);
    }
    return out;
  }

  void collect_leaf_ids(std::vector<BodyId>& out) const {
    out.clear();
    out.reserve(slot_of_.size());
    for (std::size_t i = 0; i < leaves_.size(); ++i) {
      if (alive_[i]) out.push_back(leaves_[i].id);
    }
  }

  // True when the live leaf set equals `expected` (BodyId -> tight
  // AABB), without allocating an intermediate map.
  bool same_leaf_set(const std::vector<LeafInfo>& expected) const {
    if (slot_of_.size() != expected.size()) return false;
    for (const LeafInfo& leaf : expected) {
      const LeafInfo* existing = this->leaf(leaf.id);
      if (existing == nullptr) return false;
      if (!(existing->tight.min.x == leaf.tight.min.x &&
            existing->tight.min.y == leaf.tight.min.y &&
            existing->tight.min.z == leaf.tight.min.z &&
            existing->tight.max.x == leaf.tight.max.x &&
            existing->tight.max.y == leaf.tight.max.y &&
            existing->tight.max.z == leaf.tight.max.z)) {
        return false;
      }
    }
    return true;
  }

  // Balanced bulk build (static trees): recursive median split on
  // leaf centroids with BodyId tie-breaking. Deterministic.
  void build_bulk(std::vector<LeafInfo> leaves) {
    clear();
    leaves_ = std::move(leaves);
    alive_.assign(leaves_.size(), 1);
    for (std::size_t i = 0; i < leaves_.size(); ++i) slot_of_[leaves_[i].id] = i;
    if (leaves_.empty()) return;
    std::vector<std::size_t> slots(leaves_.size());
    for (std::size_t i = 0; i < slots.size(); ++i) slots[i] = i;
    root_ = build_range(slots, 0, slots.size());
    if (root_ >= 0) nodes_[root_].parent = -1;
  }

  void insert(const LeafInfo& info) {
    const std::size_t slot = leaves_.size();
    leaves_.push_back(info);
    alive_.push_back(1);
    slot_of_[info.id] = slot;
    insert_leaf(slot);
  }

  void remove(BodyId id) {
    auto it = slot_of_.find(id);
    if (it == slot_of_.end()) return;
    const std::size_t slot = it->second;
    remove_leaf(leaf_node_[slot]);
    leaf_node_.erase(slot);
    slot_of_.erase(it);
    alive_[slot] = 0;
  }

  // Returns true when the leaf was reinserted (fat escape or
  // margin change), false when retained in place.
  bool update(const LeafInfo& info) {
    auto it = slot_of_.find(info.id);
    if (it == slot_of_.end()) {
      insert(info);
      return true;
    }
    const std::size_t slot = it->second;
    const int node = leaf_node_[slot];
    const bool margin_same = leaves_[slot].margin == info.margin;
    leaves_[slot] = info;
    if (margin_same && nodes_[node].aabb.contains(info.tight)) return false;
    remove_leaf(node);
    insert_leaf(slot);
    return true;
  }

  void query_aabb(const BroadphaseAabb& bounds, std::vector<BodyId>& out,
                  std::uint64_t& visits, std::uint64_t& screened) const {
    if (root_ < 0) return;
    std::vector<int> stack{root_};
    while (!stack.empty()) {
      const int node = stack.back();
      stack.pop_back();
      ++visits;
      if (!nodes_[node].aabb.overlaps(bounds)) continue;
      if (nodes_[node].body >= 0) {
        ++screened;
        out.push_back(leaves_[nodes_[node].body].id);
      } else {
        stack.push_back(nodes_[node].child1);
        stack.push_back(nodes_[node].child2);
      }
    }
  }

  void query_ray(const world::WorldPosition& origin, const Vec3& direction,
                 double max_distance_m, std::vector<BodyId>& out, std::uint64_t& visits,
                 std::uint64_t& screened) const {
    if (root_ < 0) return;
    std::vector<int> stack{root_};
    while (!stack.empty()) {
      const int node = stack.back();
      stack.pop_back();
      ++visits;
      if (!ray_aabb_entry_distance(origin, direction, max_distance_m, nodes_[node].aabb)) {
        continue;
      }
      if (nodes_[node].body >= 0) {
        ++screened;
        out.push_back(leaves_[nodes_[node].body].id);
      } else {
        stack.push_back(nodes_[node].child1);
        stack.push_back(nodes_[node].child2);
      }
    }
  }

  // Fat-overlap leaf pairs, each unordered pair exactly once.
  void self_pairs(std::vector<std::pair<BodyId, BodyId>>& out,
                  std::uint64_t& visits) const {
    if (root_ < 0) return;
    std::vector<std::pair<int, int>> stack;
    stack.emplace_back(root_, root_);
    while (!stack.empty()) {
      const auto [a, b] = stack.back();
      stack.pop_back();
      ++visits;
      if (!nodes_[a].aabb.overlaps(nodes_[b].aabb)) continue;
      const bool a_leaf = nodes_[a].body >= 0;
      const bool b_leaf = nodes_[b].body >= 0;
      if (a_leaf && b_leaf) {
        if (a != b) {
          out.emplace_back(leaves_[nodes_[a].body].id, leaves_[nodes_[b].body].id);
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
      } else if (nodes_[a].aabb.surface_area() > nodes_[b].aabb.surface_area()) {
        stack.emplace_back(nodes_[a].child1, b);
        stack.emplace_back(nodes_[a].child2, b);
      } else {
        stack.emplace_back(a, nodes_[b].child1);
        stack.emplace_back(a, nodes_[b].child2);
      }
    }
  }

  std::size_t memory_bytes() const {
    return nodes_.capacity() * sizeof(Node) + leaves_.capacity() * sizeof(LeafInfo) +
           alive_.capacity() + slot_of_.size() * (sizeof(BodyId) + sizeof(std::size_t) + 16) +
           leaf_node_.size() * (sizeof(std::size_t) + sizeof(int) + 16);
  }

  bool validate(std::string* error) const {
    auto fail = [&](const char* message) {
      if (error != nullptr) *error = message;
      return false;
    };
    if (root_ < 0) return slot_of_.empty() ? true : fail("tree root missing with live leaves");
    std::size_t leaves_seen = 0;
    std::vector<int> stack{root_};
    std::vector<char> visited(nodes_.size(), 0);
    while (!stack.empty()) {
      const int node = stack.back();
      stack.pop_back();
      if (node < 0 || static_cast<std::size_t>(node) >= nodes_.size()) {
        return fail("tree node index out of range");
      }
      if (visited[node]) return fail("tree node visited twice");
      visited[node] = 1;
      if (!nodes_[node].aabb.valid()) return fail("tree node AABB invalid");
      if (nodes_[node].body >= 0) {
        const std::size_t slot = static_cast<std::size_t>(nodes_[node].body);
        if (slot >= leaves_.size() || !alive_[slot]) return fail("tree leaf slot invalid");
        if (!nodes_[node].aabb.contains(leaves_[slot].tight)) {
          return fail("tree leaf fat AABB does not contain tight AABB");
        }
        ++leaves_seen;
      } else {
        const int c1 = nodes_[node].child1;
        const int c2 = nodes_[node].child2;
        if (c1 < 0 || c2 < 0 || static_cast<std::size_t>(c1) >= nodes_.size() ||
            static_cast<std::size_t>(c2) >= nodes_.size()) {
          return fail("tree internal node has invalid children");
        }
        if (!nodes_[node].aabb.contains(nodes_[c1].aabb) ||
            !nodes_[node].aabb.contains(nodes_[c2].aabb)) {
          return fail("tree internal AABB does not contain children");
        }
        stack.push_back(c1);
        stack.push_back(c2);
      }
    }
    if (leaves_seen != slot_of_.size()) return fail("tree leaf count mismatch");
    return true;
  }

 private:
  struct Node {
    BroadphaseAabb aabb;
    int parent = -1;
    int child1 = -1;
    int child2 = -1;
    int body = -1;  // leaf slot index; -1 = internal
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

  BroadphaseAabb fat_aabb(const LeafInfo& info) const {
    return info.tight.expanded(info.margin);
  }

  int build_range(std::vector<std::size_t>& slots, std::size_t begin, std::size_t end) {
    const int node = alloc_node();
    if (end - begin == 1) {
      const std::size_t slot = slots[begin];
      nodes_[node].aabb = fat_aabb(leaves_[slot]);
      nodes_[node].body = static_cast<int>(slot);
      nodes_[node].height = 0;
      leaf_node_[slot] = node;
      return node;
    }
    // Median split on the largest centroid-extent axis.
    world::WorldPosition lo = leaves_[slots[begin]].tight.center();
    world::WorldPosition hi = lo;
    for (std::size_t i = begin + 1; i < end; ++i) {
      const world::WorldPosition c = leaves_[slots[i]].tight.center();
      lo.x = std::min(lo.x, c.x);
      lo.y = std::min(lo.y, c.y);
      lo.z = std::min(lo.z, c.z);
      hi.x = std::max(hi.x, c.x);
      hi.y = std::max(hi.y, c.y);
      hi.z = std::max(hi.z, c.z);
    }
    const double ex = hi.x - lo.x;
    const double ey = hi.y - lo.y;
    const double ez = hi.z - lo.z;
    const int axis = (ex >= ey && ex >= ez) ? 0 : (ey >= ez ? 1 : 2);
    auto axis_value = [&](std::size_t slot) {
      const world::WorldPosition c = leaves_[slot].tight.center();
      return axis == 0 ? c.x : (axis == 1 ? c.y : c.z);
    };
    const std::size_t mid = begin + (end - begin) / 2;
    std::nth_element(slots.begin() + static_cast<std::ptrdiff_t>(begin),
                     slots.begin() + static_cast<std::ptrdiff_t>(mid),
                     slots.begin() + static_cast<std::ptrdiff_t>(end),
                     [&](std::size_t a, std::size_t b) {
                       const double ca = axis_value(a);
                       const double cb = axis_value(b);
                       if (ca != cb) return ca < cb;
                       return leaves_[a].id < leaves_[b].id;
                     });
    const int left = build_range(slots, begin, mid);
    const int right = build_range(slots, mid, end);
    nodes_[node].child1 = left;
    nodes_[node].child2 = right;
    nodes_[left].parent = node;
    nodes_[right].parent = node;
    nodes_[node].aabb = nodes_[left].aabb.united(nodes_[right].aabb);
    nodes_[node].height = 1 + std::max(nodes_[left].height, nodes_[right].height);
    return node;
  }

  void insert_leaf(std::size_t slot) {
    const int leaf = alloc_node();
    nodes_[leaf].aabb = fat_aabb(leaves_[slot]);
    nodes_[leaf].body = static_cast<int>(slot);
    nodes_[leaf].height = 0;
    leaf_node_[slot] = leaf;
    if (root_ < 0) {
      root_ = leaf;
      nodes_[leaf].parent = -1;
      return;
    }
    const BroadphaseAabb leaf_aabb = nodes_[leaf].aabb;
    int node = root_;
    while (nodes_[node].body < 0) {
      const int child1 = nodes_[node].child1;
      const int child2 = nodes_[node].child2;
      const double cost1 = nodes_[child1].aabb.united(leaf_aabb).surface_area() -
                           nodes_[child1].aabb.surface_area();
      const double cost2 = nodes_[child2].aabb.united(leaf_aabb).surface_area() -
                           nodes_[child2].aabb.surface_area();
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
    const int sibling =
        nodes_[parent].child1 == leaf ? nodes_[parent].child2 : nodes_[parent].child1;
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

  int balance(int node) {
    if (nodes_[node].body >= 0 || nodes_[node].height < 2) return node;
    const int child1 = nodes_[node].child1;
    const int child2 = nodes_[node].child2;
    const int factor = nodes_[child2].height - nodes_[child1].height;
    if (factor > 1) return rotate_left(node);
    if (factor < -1) return rotate_right(node);
    return node;
  }

  int rotate_left(int node) {
    const int child2 = nodes_[node].child2;
    const int grandchild1 = nodes_[child2].child1;
    const int grandchild2 = nodes_[child2].child2;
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
    nodes_[node].aabb =
        nodes_[nodes_[node].child1].aabb.united(nodes_[nodes_[node].child2].aabb);
    nodes_[child2].aabb =
        nodes_[nodes_[child2].child1].aabb.united(nodes_[nodes_[child2].child2].aabb);
    nodes_[node].height =
        1 + std::max(nodes_[nodes_[node].child1].height, nodes_[nodes_[node].child2].height);
    nodes_[child2].height = 1 + std::max(nodes_[nodes_[child2].child1].height,
                                         nodes_[nodes_[child2].child2].height);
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
    nodes_[node].aabb =
        nodes_[nodes_[node].child1].aabb.united(nodes_[nodes_[node].child2].aabb);
    nodes_[child1].aabb =
        nodes_[nodes_[child1].child1].aabb.united(nodes_[nodes_[child1].child2].aabb);
    nodes_[node].height =
        1 + std::max(nodes_[nodes_[node].child1].height, nodes_[nodes_[node].child2].height);
    nodes_[child1].height = 1 + std::max(nodes_[nodes_[child1].child1].height,
                                         nodes_[nodes_[child1].child2].height);
    return child1;
  }

  std::vector<Node> nodes_;
  std::vector<int> free_nodes_;
  std::vector<LeafInfo> leaves_;
  std::vector<char> alive_;
  std::unordered_map<BodyId, std::size_t, BodyIdHash> slot_of_;
  std::unordered_map<std::size_t, int> leaf_node_;
  int root_ = -1;
};

struct RegionIndex {
  AabbTree static_tree;
  AabbTree dynamic_tree;
};

}  // namespace

struct ProductionBroadphaseIndex::Generation {
  std::uint64_t generation = 0;
  std::uint64_t step_index = 0;
  BroadphaseInputSnapshot snapshot;
  BroadphaseConfig config;
  BroadphaseFilterContext pair_context;
  std::map<world::ChunkCoord, RegionIndex> regions;
  std::vector<BodyId> plane_ids;
  std::vector<BroadphasePair> pairs;
  BroadphaseMetrics metrics;
};

struct ProductionBroadphaseIndex::Candidate {
  BroadphaseInputSnapshot snapshot;
  BroadphaseConfig config;
  std::map<world::ChunkCoord, RegionIndex> regions;
  std::vector<BodyId> plane_ids;
  BroadphaseMetrics metrics;
  bool built = false;
};

ProductionBroadphaseIndex::ProductionBroadphaseIndex() {
  auto generation = std::make_shared<Generation>();
  generation->generation = 0;
  generation->step_index = 0;
  published_ = std::move(generation);
}

ProductionBroadphaseIndex::~ProductionBroadphaseIndex() {
  std::lock_guard<std::mutex> lock(jobs_mutex_);
  if (internal_jobs_) internal_jobs_->stop();
}

void ProductionBroadphaseIndex::set_job_system(JobSystem* job_system) {
  std::lock_guard<std::mutex> lock(jobs_mutex_);
  job_system_ = job_system;
}

void ProductionBroadphaseIndex::set_worker_count(std::uint32_t workers) {
  std::lock_guard<std::mutex> lock(jobs_mutex_);
  requested_workers_ = std::max<std::uint32_t>(1, workers);
  if (internal_jobs_) {
    internal_jobs_->stop();
    internal_jobs_.reset();
  }
  if (job_system_ == nullptr && requested_workers_ > 1) {
    internal_jobs_ = std::make_unique<JobSystem>(requested_workers_);
    internal_jobs_->start();
  }
}

std::uint32_t ProductionBroadphaseIndex::worker_count() const {
  std::lock_guard<std::mutex> lock(jobs_mutex_);
  if (job_system_ != nullptr) {
    return std::max<std::uint32_t>(1, static_cast<std::uint32_t>(job_system_->worker_count()));
  }
  return requested_workers_;
}

JobSystem* ProductionBroadphaseIndex::active_job_system() const {
  std::lock_guard<std::mutex> lock(jobs_mutex_);
  if (job_system_ != nullptr) return job_system_;
  return internal_jobs_.get();
}

void ProductionBroadphaseIndex::set_shape_resolver(ShapeResolver resolver) {
  shape_resolver_ = std::move(resolver);
}

void ProductionBroadphaseIndex::request_build_cancellation() {
  cancel_requested_.store(true, std::memory_order_relaxed);
}

void ProductionBroadphaseIndex::clear_build_cancellation() {
  cancel_requested_.store(false, std::memory_order_relaxed);
}

std::shared_ptr<const ProductionBroadphaseIndex::Generation>
ProductionBroadphaseIndex::published_generation() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return published_;
}

void ProductionBroadphaseIndex::record_failure(
    const Error& error, const BroadphaseCapacityReport* capacity) {
  std::lock_guard<std::mutex> lock(mutex_);
  last_status_ = error;
  ++generation_failures_;
  if (capacity != nullptr) {
    last_capacity_ = *capacity;
    ++capacity_exceeded_count_;
  }
  candidate_.reset();
}

Status ProductionBroadphaseIndex::build_candidate(const BroadphaseInputSnapshot& snapshot_in,
                                                  const BroadphaseConfig& config) {
  const auto begin = Clock::now();
  if (Status status = validate_broadphase_config(config); !status) {
    record_failure(status.error(), nullptr);
    return status;
  }
  if ((config.max_pairs == 0) == false && config.max_pairs > (std::size_t{1} << 31)) {
    Status status = make_error(ErrorCode::InvalidArgument,
                               "broadphase max_pairs budget is unreasonably large");
    record_failure(status.error(), nullptr);
    return status;
  }
  BroadphaseInputSnapshot snapshot = snapshot_in;
  canonicalize_broadphase_snapshot(snapshot);
  if (Status status = validate_broadphase_snapshot(snapshot); !status) {
    record_failure(status.error(), nullptr);
    return status;
  }
  if (cancel_requested_.exchange(false, std::memory_order_relaxed)) {
    Status status = make_error(ErrorCode::Unavailable, "broadphase generation cancelled");
    record_failure(status.error(), nullptr);
    return status;
  }

  auto candidate = std::make_unique<Candidate>();
  candidate->snapshot = snapshot;
  candidate->config = config;
  BroadphaseMetrics& metrics = candidate->metrics;
  metrics.step_index = snapshot.step_index;
  metrics.bodies_considered = snapshot.bodies.size();
  metrics.worker_count = worker_count();

  struct RegionMembers {
    std::vector<AabbTree::LeafInfo> statics;
    std::vector<AabbTree::LeafInfo> dynamics;
  };
  std::map<world::ChunkCoord, RegionMembers> members;
  std::uint64_t indexed = 0;
  for (const BroadphaseBodyInput& body : snapshot.bodies) {
    BroadphaseExclusion reason = BroadphaseExclusion::None;
    if (!storage_eligible(body, &reason)) {
      ++metrics.bodies_excluded;
      switch (reason) {
        case BroadphaseExclusion::NoShape: ++metrics.excluded_no_shape; break;
        case BroadphaseExclusion::ShapeNotReady: ++metrics.excluded_not_ready; break;
        case BroadphaseExclusion::RegionInactive: ++metrics.excluded_region_inactive; break;
        default: ++metrics.excluded_invalid; break;
      }
      continue;
    }
    ++indexed;
    if (body.unbounded_plane) {
      candidate->plane_ids.push_back(body.id);
      continue;
    }
    const double margin = body_fat_margin(body, config);
    if (!std::isfinite(margin) || margin < 0.0) {
      Status status = make_error(ErrorCode::InvalidArgument,
                                 "broadphase fat margin must be finite and non-negative");
      record_failure(status.error(), nullptr);
      return status;
    }
    AabbTree::LeafInfo leaf{body.id, body.aabb, margin};
    for (world::ChunkCoord region : body.registered_regions) {
      if (body.type == BodyType::Static) {
        members[region].statics.push_back(leaf);
      } else {
        members[region].dynamics.push_back(leaf);
      }
    }
  }
  metrics.bodies_indexed = indexed;

  // Start from the published generation's trees (deep copy) and
  // apply diffs: static trees rebuild when their leaf set changes,
  // dynamic trees update incrementally.
  std::shared_ptr<const Generation> previous = published_generation();
  const auto update_begin = Clock::now();
  for (const auto& [region, region_members] : members) {
    if (cancel_requested_.load(std::memory_order_relaxed)) {
      cancel_requested_.store(false, std::memory_order_relaxed);
      Status status = make_error(ErrorCode::Unavailable, "broadphase generation cancelled");
      record_failure(status.error(), nullptr);
      return status;
    }
    RegionIndex index;
    auto previous_it = previous->regions.find(region);
    const bool had_previous = previous_it != previous->regions.end();
    // Static tree: rebuild unless the leaf set is identical.
    const bool static_same =
        had_previous && previous_it->second.static_tree.same_leaf_set(region_members.statics);
    if (static_same) {
      index.static_tree = previous_it->second.static_tree;
    } else {
      index.static_tree.build_bulk(region_members.statics);
      ++metrics.static_rebuilds;
    }
    // Dynamic tree: incremental diff against the previous tree.
    // region_members.dynamics is BodyId-sorted (built from the
    // canonical snapshot), so membership is a binary search.
    if (had_previous) index.dynamic_tree = previous_it->second.dynamic_tree;
    auto wanted_contains = [&](BodyId id) {
      const auto& dynamics = region_members.dynamics;
      std::size_t lo = 0;
      std::size_t hi = dynamics.size();
      while (lo < hi) {
        const std::size_t mid = lo + (hi - lo) / 2;
        if (dynamics[mid].id < id) {
          lo = mid + 1;
        } else {
          hi = mid;
        }
      }
      return lo < dynamics.size() && dynamics[lo].id == id;
    };
    std::vector<BodyId> old_ids;
    index.dynamic_tree.collect_leaf_ids(old_ids);
    for (BodyId id : old_ids) {
      if (!wanted_contains(id)) {
        index.dynamic_tree.remove(id);
        ++metrics.dynamic_removes;
      }
    }
    for (const auto& leaf : region_members.dynamics) {
      const AabbTree::LeafInfo* existing = index.dynamic_tree.leaf(leaf.id);
      if (existing == nullptr) {
        index.dynamic_tree.insert(leaf);
        ++metrics.dynamic_inserts;
      } else if (!(existing->tight.min.x == leaf.tight.min.x &&
                   existing->tight.min.y == leaf.tight.min.y &&
                   existing->tight.min.z == leaf.tight.min.z &&
                   existing->tight.max.x == leaf.tight.max.x &&
                   existing->tight.max.y == leaf.tight.max.y &&
                   existing->tight.max.z == leaf.tight.max.z &&
                   existing->margin == leaf.margin)) {
        index.dynamic_tree.update(leaf);
        ++metrics.dynamic_updates;
      }
    }
    candidate->regions.emplace(region, std::move(index));
  }
  metrics.update_ms = elapsed_ms(update_begin, Clock::now());

  // Validation: tree structure + membership exactly-once.
  for (const auto& [region, index] : candidate->regions) {
    std::string error;
    if (!index.static_tree.validate(&error) || !index.dynamic_tree.validate(&error)) {
      Status status = make_error(ErrorCode::Internal,
                                 "broadphase tree validation failed: " + error);
      record_failure(status.error(), nullptr);
      return status;
    }
    const RegionMembers& expected = members[region];
    if (index.static_tree.leaf_count() != expected.statics.size() ||
        index.dynamic_tree.leaf_count() != expected.dynamics.size()) {
      Status status = make_error(ErrorCode::Internal,
                                 "broadphase region membership count mismatch");
      record_failure(status.error(), nullptr);
      return status;
    }
    for (const auto& leaf : expected.statics) {
      if (index.static_tree.leaf(leaf.id) == nullptr) {
        Status status = make_error(ErrorCode::Internal,
                                   "broadphase static membership missing a body");
        record_failure(status.error(), nullptr);
        return status;
      }
    }
    for (const auto& leaf : expected.dynamics) {
      if (index.dynamic_tree.leaf(leaf.id) == nullptr) {
        Status status = make_error(ErrorCode::Internal,
                                   "broadphase dynamic membership missing a body");
        record_failure(status.error(), nullptr);
        return status;
      }
    }
  }

  metrics.region_count = candidate->regions.size();
  std::size_t memory = snapshot.bodies.size() * sizeof(BroadphaseBodyInput);
  for (const auto& [region, index] : candidate->regions) {
    (void)region;
    memory += index.static_tree.memory_bytes() + index.dynamic_tree.memory_bytes();
    metrics.static_tree_max_depth =
        std::max(metrics.static_tree_max_depth,
                 static_cast<std::uint32_t>(index.static_tree.height()));
    metrics.dynamic_tree_max_depth =
        std::max(metrics.dynamic_tree_max_depth,
                 static_cast<std::uint32_t>(index.dynamic_tree.height()));
  }
  metrics.memory_bytes = memory;
  metrics.build_ms = elapsed_ms(begin, Clock::now());
  candidate->built = true;

  std::lock_guard<std::mutex> lock(mutex_);
  candidate_ = std::move(candidate);
  return ok_status();
}

Status ProductionBroadphaseIndex::build(const BroadphaseInputSnapshot& snapshot,
                                        const BroadphaseConfig& config) {
  return build_candidate(snapshot, config);
}

Result<std::vector<BroadphasePair>> ProductionBroadphaseIndex::complete_candidate(
    const BroadphaseFilterContext& context) {
  const auto begin = Clock::now();
  std::unique_ptr<Candidate> candidate;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    candidate = std::move(candidate_);
  }
  if (!candidate || !candidate->built) {
    Status status = make_error(ErrorCode::Unavailable,
                               "no broadphase candidate generation has been built");
    record_failure(status.error(), nullptr);
    return status.error();
  }
  if ((context.class_mask & ~kCollisionClassAll) != 0) {
    Status status = make_error(ErrorCode::InvalidArgument,
                               "broadphase filter class mask has unknown bits");
    record_failure(status.error(), nullptr);
    return status.error();
  }
  const BroadphaseConfig& config = candidate->config;
  const BroadphaseInputSnapshot& snapshot = candidate->snapshot;
  const std::size_t storage_cap = config.max_pairs;  // per-region emitted storage cap

  struct RegionWork {
    world::ChunkCoord region{};
    std::vector<BroadphasePair> emitted;
    std::uint64_t raw = 0;
    std::uint64_t eligible = 0;
    std::uint64_t emitted_count = 0;
    std::uint64_t false_positives = 0;
    std::uint64_t excl_participation = 0;
    std::uint64_t excl_layer = 0;
    std::uint64_t excl_forbidden = 0;
    std::uint64_t excl_body = 0;
    std::uint64_t node_visits = 0;
    bool cancelled = false;
  };

  auto process_pair = [&](RegionWork& work, BodyId id_a, BodyId id_b) {
    const BroadphaseBodyInput* a = find_body(snapshot, id_a);
    const BroadphaseBodyInput* b = find_body(snapshot, id_b);
    if (a == nullptr || b == nullptr) return;
    if (shared_pair_owner_region(*a, *b) != work.region) return;
    ++work.raw;
    const BroadphaseExclusion exclusion = broadphase_pair_exclusion(*a, *b, context);
    if (exclusion != BroadphaseExclusion::None) {
      switch (exclusion) {
        case BroadphaseExclusion::StaticStaticPair:
        case BroadphaseExclusion::NonDynamicPair: ++work.excl_participation; break;
        case BroadphaseExclusion::FilteredByLayerMask: ++work.excl_layer; break;
        case BroadphaseExclusion::ForbiddenPair: ++work.excl_forbidden; break;
        default: ++work.excl_body; break;
      }
      return;
    }
    ++work.eligible;
    if (!broadphase_tight_pair_candidate(*a, *b)) {
      ++work.false_positives;
      return;
    }
    ++work.emitted_count;
    if (storage_cap == 0 || work.emitted.size() < storage_cap) {
      if (auto pair = make_broadphase_pair(id_a, id_b)) work.emitted.push_back(pair.value());
    }
  };

  std::vector<RegionWork> works;
  works.reserve(candidate->regions.size());
  for (const auto& [region, index] : candidate->regions) {
    (void)index;
    RegionWork work;
    work.region = region;
    works.push_back(std::move(work));
  }
  auto run_region = [&](std::size_t slot) {
    RegionWork& work = works[slot];
    if (cancel_requested_.load(std::memory_order_relaxed)) {
      work.cancelled = true;
      return;
    }
    const RegionIndex& index = candidate->regions.at(work.region);
    std::vector<std::pair<BodyId, BodyId>> raw_pairs;
    index.dynamic_tree.self_pairs(raw_pairs, work.node_visits);
    for (const auto& [a, b] : raw_pairs) process_pair(work, a, b);
    // Dynamic vs static: query the static tree with each dynamic
    // body's fat AABB.
    std::vector<BodyId> hits;
    for (const AabbTree::LeafInfo& leaf : index.dynamic_tree.live_leaves()) {
      hits.clear();
      std::uint64_t screened = 0;
      index.static_tree.query_aabb(leaf.tight.expanded(leaf.margin), hits, work.node_visits,
                                   screened);
      for (BodyId static_id : hits) process_pair(work, leaf.id, static_id);
    }
  };

  JobSystem* jobs = active_job_system();
  if (jobs != nullptr && works.size() > 1) {
    std::vector<Result<JobHandle>> submitted;
    submitted.reserve(works.size());
    for (std::size_t i = 0; i < works.size(); ++i) {
      submitted.push_back(jobs->submit([&run_region, i](JobContext&) { run_region(i); }));
      if (!submitted.back()) break;
    }
    bool submit_failed = submitted.size() != works.size() || !submitted.back().ok();
    if (Status status = jobs->wait_idle(120.0); !status || submit_failed) {
      Status failure = !status ? status
                                : make_error(ErrorCode::Internal,
                                             "broadphase generation job submission failed");
      record_failure(failure.error(), nullptr);
      return failure.error();
    }
  } else {
    for (std::size_t i = 0; i < works.size(); ++i) run_region(i);
  }
  for (const RegionWork& work : works) {
    if (work.cancelled) {
      cancel_requested_.store(false, std::memory_order_relaxed);
      Status status = make_error(ErrorCode::Unavailable, "broadphase generation cancelled");
      record_failure(status.error(), nullptr);
      return status.error();
    }
  }

  // Plane pass: exact half-space screening against every finite
  // storage-eligible body, generated once globally.
  RegionWork plane_work;
  {
    std::vector<const BroadphaseBodyInput*> finite_bodies;
    for (const BroadphaseBodyInput& body : snapshot.bodies) {
      if (!body.unbounded_plane && storage_eligible(body, nullptr)) {
        finite_bodies.push_back(&body);
      }
    }
    for (BodyId plane_id : candidate->plane_ids) {
      const BroadphaseBodyInput* plane = find_body(snapshot, plane_id);
      if (plane == nullptr) continue;
      for (const BroadphaseBodyInput* body : finite_bodies) {
        if (!plane_aabb_candidate(plane->plane_normal, plane->plane_offset, body->aabb)) {
          continue;
        }
        ++plane_work.raw;
        const BroadphaseExclusion exclusion =
            broadphase_pair_exclusion(*plane, *body, context);
        if (exclusion != BroadphaseExclusion::None) {
          switch (exclusion) {
            case BroadphaseExclusion::StaticStaticPair:
            case BroadphaseExclusion::NonDynamicPair: ++plane_work.excl_participation; break;
            case BroadphaseExclusion::FilteredByLayerMask: ++plane_work.excl_layer; break;
            case BroadphaseExclusion::ForbiddenPair: ++plane_work.excl_forbidden; break;
            default: ++plane_work.excl_body; break;
          }
          continue;
        }
        ++plane_work.eligible;
        ++plane_work.emitted_count;
        if (storage_cap == 0 || plane_work.emitted.size() < storage_cap) {
          if (auto pair = make_broadphase_pair(plane_id, body->id)) {
            plane_work.emitted.push_back(pair.value());
          }
        }
      }
    }
  }

  BroadphaseMetrics& metrics = candidate->metrics;
  std::uint64_t total_emitted = plane_work.emitted_count;
  std::set<world::ChunkCoord> involved_regions;
  if (plane_work.emitted_count > 0) {
    for (const BroadphasePair& pair : plane_work.emitted) {
      if (const BroadphaseBodyInput* body = find_body(snapshot, pair.b)) {
        involved_regions.insert(body->home_region);
      }
      if (const BroadphaseBodyInput* body = find_body(snapshot, pair.a)) {
        involved_regions.insert(body->home_region);
      }
    }
  }
  for (const RegionWork& work : works) {
    metrics.candidate_pairs_raw += work.raw;
    metrics.candidate_pairs_eligible += work.eligible;
    metrics.false_positive_pairs += work.false_positives;
    metrics.pairs_excluded_participation += work.excl_participation;
    metrics.pairs_excluded_layer_mask += work.excl_layer;
    metrics.pairs_excluded_forbidden += work.excl_forbidden;
    metrics.pairs_excluded_body += work.excl_body;
    metrics.node_visits += work.node_visits;
    total_emitted += work.emitted_count;
    if (work.emitted_count > 0) involved_regions.insert(work.region);
  }
  metrics.candidate_pairs_raw += plane_work.raw;
  metrics.candidate_pairs_eligible += plane_work.eligible;
  metrics.pairs_excluded_participation += plane_work.excl_participation;
  metrics.pairs_excluded_layer_mask += plane_work.excl_layer;
  metrics.pairs_excluded_forbidden += plane_work.excl_forbidden;
  metrics.pairs_excluded_body += plane_work.excl_body;
  metrics.candidate_pairs = total_emitted;
  metrics.tight_overlap_pairs = total_emitted;
  metrics.generate_ms = elapsed_ms(begin, Clock::now());

  // Capacity circuit breaker: exact count, named failure, no
  // incomplete publication.
  if (config.max_pairs > 0 && total_emitted > config.max_pairs) {
    BroadphaseCapacityReport report;
    report.exceeded = true;
    report.pair_count = static_cast<std::size_t>(total_emitted);
    report.raw_pair_count = static_cast<std::size_t>(metrics.candidate_pairs_raw);
    report.max_pairs = config.max_pairs;
    report.step_index = snapshot.step_index;
    {
      std::lock_guard<std::mutex> lock(mutex_);
      report.generation = published_->generation;
    }
    report.regions.assign(involved_regions.begin(), involved_regions.end());
    Status status = make_error(
        ErrorCode::CapacityExceeded,
        "broadphase candidate pair budget exceeded: " + std::to_string(total_emitted) +
            " pairs > max_pairs " + std::to_string(config.max_pairs) + " across " +
            std::to_string(report.regions.size()) +
            " region(s); previous generation preserved");
    record_failure(status.error(), &report);
    return status.error();
  }

  // Merge + uniqueness validation.
  std::vector<BroadphasePair> emitted;
  emitted.reserve(static_cast<std::size_t>(total_emitted));
  for (RegionWork& work : works) {
    emitted.insert(emitted.end(), work.emitted.begin(), work.emitted.end());
  }
  emitted.insert(emitted.end(), plane_work.emitted.begin(), plane_work.emitted.end());
  std::sort(emitted.begin(), emitted.end());
  if (std::adjacent_find(emitted.begin(), emitted.end()) != emitted.end()) {
    Status status = make_error(ErrorCode::Internal,
                               "broadphase pair ownership produced a duplicate pair");
    record_failure(status.error(), nullptr);
    return status.error();
  }
  if (emitted.size() != total_emitted) {
    Status status = make_error(ErrorCode::Internal,
                               "broadphase emitted pair count mismatch");
    record_failure(status.error(), nullptr);
    return status.error();
  }
  // Every emitted pair must pass eligibility + tight test.
  for (const BroadphasePair& pair : emitted) {
    const BroadphaseBodyInput* a = find_body(snapshot, pair.a);
    const BroadphaseBodyInput* b = find_body(snapshot, pair.b);
    if (a == nullptr || b == nullptr ||
        broadphase_pair_exclusion(*a, *b, context) != BroadphaseExclusion::None ||
        !broadphase_tight_pair_candidate(*a, *b)) {
      Status status = make_error(ErrorCode::Internal,
                                 "broadphase emitted pair failed validation");
      record_failure(status.error(), nullptr);
      return status.error();
    }
  }

  auto generation = std::make_shared<Generation>();
  generation->snapshot = candidate->snapshot;
  generation->config = candidate->config;
  generation->pair_context = context;
  generation->regions = std::move(candidate->regions);
  generation->plane_ids = candidate->plane_ids;
  generation->pairs = emitted;
  generation->step_index = snapshot.step_index;
  metrics.memory_bytes += emitted.capacity() * sizeof(BroadphasePair);
  {
    std::lock_guard<std::mutex> lock(mutex_);
    generation->generation = next_generation_id_++;
    metrics.generation = generation->generation;
    peak_candidate_pairs_ = std::max(peak_candidate_pairs_, total_emitted);
    metrics.peak_candidate_pairs = peak_candidate_pairs_;
    metrics.capacity_exceeded_count = capacity_exceeded_count_;
    metrics.generation_failures = generation_failures_;
    generation->metrics = metrics;
    published_ = generation;
    last_status_ = ok_status();
    last_capacity_ = BroadphaseCapacityReport{};
  }
  return emitted;
}

Result<std::vector<BroadphasePair>> ProductionBroadphaseIndex::generate_pairs(
    const BroadphaseFilterContext& context) {
  return complete_candidate(context);
}

Result<std::vector<BroadphasePair>> ProductionBroadphaseIndex::build_generation(
    const BroadphaseInputSnapshot& snapshot, const BroadphaseConfig& config,
    const BroadphaseFilterContext& context) {
  if (Status status = build_candidate(snapshot, config); !status) return status.error();
  return complete_candidate(context);
}

BroadphaseGenerationInfo ProductionBroadphaseIndex::generation_info() const {
  std::shared_ptr<const Generation> generation = published_generation();
  BroadphaseGenerationInfo info;
  info.generation = generation->generation;
  info.step_index = generation->step_index;
  info.bodies = generation->snapshot.bodies.size();
  info.regions = generation->regions.size();
  info.pairs = generation->pairs.size();
  return info;
}

std::vector<BroadphasePair> ProductionBroadphaseIndex::published_pairs() const {
  return published_generation()->pairs;
}

BroadphaseMetrics ProductionBroadphaseIndex::metrics() const {
  std::shared_ptr<const Generation> generation = published_generation();
  BroadphaseMetrics metrics = generation->metrics;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    metrics.peak_candidate_pairs = peak_candidate_pairs_;
    metrics.capacity_exceeded_count = capacity_exceeded_count_;
    metrics.generation_failures = generation_failures_;
  }
  metrics.query_count = query_count_.load(std::memory_order_relaxed);
  metrics.query_candidates_screened = query_screened_.load(std::memory_order_relaxed);
  metrics.node_visits += query_node_visits_.load(std::memory_order_relaxed);
  {
    std::lock_guard<std::mutex> lock(query_time_mutex_);
    metrics.query_ms = query_ms_total_;
  }
  return metrics;
}

BroadphaseCapacityReport ProductionBroadphaseIndex::last_capacity_report() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return last_capacity_;
}

Status ProductionBroadphaseIndex::last_build_status() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return last_status_;
}

void ProductionBroadphaseIndex::reset() {
  std::lock_guard<std::mutex> lock(mutex_);
  auto generation = std::make_shared<Generation>();
  generation->generation = 0;
  generation->step_index = 0;
  published_ = std::move(generation);
  candidate_.reset();
  next_generation_id_ = 1;
  last_capacity_ = BroadphaseCapacityReport{};
  last_status_ = ok_status();
  peak_candidate_pairs_ = 0;
  capacity_exceeded_count_ = 0;
  generation_failures_ = 0;
  query_count_.store(0, std::memory_order_relaxed);
  query_screened_.store(0, std::memory_order_relaxed);
  query_node_visits_.store(0, std::memory_order_relaxed);
  std::lock_guard<std::mutex> time_lock(query_time_mutex_);
  query_ms_total_ = 0.0;
}

// --- Queries -------------------------------------------------------------------

namespace {

struct QueryAccumulator {
  std::vector<BodyId> candidates;
  std::uint64_t screened = 0;
  std::uint64_t node_visits = 0;
};

bool region_in_bounds(world::ChunkCoord region, const BroadphaseAabb& bounds) {
  const world::ChunkCoord lo = world::chunk_of(bounds.min);
  const world::ChunkCoord hi = world::chunk_of(bounds.max);
  return region.cx >= lo.cx && region.cx <= hi.cx && region.cz >= lo.cz && region.cz <= hi.cz;
}

template <typename GenerationT>
void collect_aabb_candidates(const GenerationT& generation, const BroadphaseAabb& bounds,
                             QueryAccumulator& acc) {
  for (const auto& [region, index] : generation.regions) {
    if (!region_in_bounds(region, bounds)) continue;
    index.static_tree.query_aabb(bounds, acc.candidates, acc.node_visits, acc.screened);
    index.dynamic_tree.query_aabb(bounds, acc.candidates, acc.node_visits, acc.screened);
  }
  for (BodyId plane_id : generation.plane_ids) {
    ++acc.screened;
    const BroadphaseBodyInput* plane = find_body(generation.snapshot, plane_id);
    if (plane != nullptr &&
        plane_aabb_candidate(plane->plane_normal, plane->plane_offset, bounds)) {
      acc.candidates.push_back(plane_id);
    }
  }
}

template <typename GenerationT>
void collect_ray_candidates(const GenerationT& generation,
                            const world::WorldPosition& origin, const Vec3& direction,
                            double max_distance_m, QueryAccumulator& acc) {
  const Vec3 d = direction.normalized();
  BroadphaseAabb segment;
  const world::WorldPosition end{origin.x + d.x * max_distance_m,
                                 origin.y + d.y * max_distance_m,
                                 origin.z + d.z * max_distance_m};
  segment.min = world::WorldPosition{std::min(origin.x, end.x), std::min(origin.y, end.y),
                                     std::min(origin.z, end.z)};
  segment.max = world::WorldPosition{std::max(origin.x, end.x), std::max(origin.y, end.y),
                                     std::max(origin.z, end.z)};
  for (const auto& [region, index] : generation.regions) {
    if (!region_in_bounds(region, segment)) continue;
    index.static_tree.query_ray(origin, direction, max_distance_m, acc.candidates,
                                acc.node_visits, acc.screened);
    index.dynamic_tree.query_ray(origin, direction, max_distance_m, acc.candidates,
                                 acc.node_visits, acc.screened);
  }
}

// Entry distance into a plane's solid half-space along the ray.
std::optional<double> ray_plane_entry_distance(const world::WorldPosition& origin,
                                               const Vec3& direction,
                                               double max_distance_m,
                                               const BroadphaseBodyInput& plane) {
  const Vec3 n = plane.plane_normal.normalized();
  const Vec3 d = direction.normalized();
  if (n.length() <= 0.0f || d.length() <= 0.0f) return std::nullopt;
  const double signed_distance = static_cast<double>(n.x) * origin.x +
                                 static_cast<double>(n.y) * origin.y +
                                 static_cast<double>(n.z) * origin.z - plane.plane_offset;
  if (signed_distance <= 0.0) return 0.0;
  const double approach = static_cast<double>(n.x) * d.x + static_cast<double>(n.y) * d.y +
                          static_cast<double>(n.z) * d.z;
  if (approach >= 0.0) return std::nullopt;
  const double entry = signed_distance / -approach;
  if (entry > max_distance_m) return std::nullopt;
  return entry;
}

bool sphere_plane_candidate(const world::WorldPosition& center, double radius_m,
                            const BroadphaseBodyInput& plane) {
  const Vec3 n = plane.plane_normal.normalized();
  if (n.length() <= 0.0f) return false;
  const double signed_distance = static_cast<double>(n.x) * center.x +
                                 static_cast<double>(n.y) * center.y +
                                 static_cast<double>(n.z) * center.z - plane.plane_offset;
  return signed_distance - radius_m <= 0.0;
}

}  // namespace

Result<SpatialQueryResult> ProductionBroadphaseIndex::query_aabb(const AabbQuery& query) const {
  const auto begin = Clock::now();
  if (Status status = validate_aabb_query(query); !status) return status.error();
  std::shared_ptr<const Generation> generation = published_generation();
  QueryAccumulator acc;
  collect_aabb_candidates(*generation, query.bounds, acc);
  SpatialQueryResult result;
  result.generation = generation->generation;
  result.candidates_screened = acc.screened;
  std::sort(acc.candidates.begin(), acc.candidates.end());
  acc.candidates.erase(std::unique(acc.candidates.begin(), acc.candidates.end()),
                       acc.candidates.end());
  for (BodyId id : acc.candidates) {
    const BroadphaseBodyInput* body = find_body(generation->snapshot, id);
    if (body == nullptr) continue;
    if (spatial_query_body_exclusion(*body, query.filter) != BroadphaseExclusion::None) {
      continue;
    }
    result.hits.push_back(SpatialQueryHit{id, 0.0, SpatialQueryResultKind::Candidate});
  }
  result.truncated =
      canonicalize_query_hits(result.hits, SpatialQueryKind::Aabb, query.max_results);
  query_count_.fetch_add(1, std::memory_order_relaxed);
  query_screened_.fetch_add(acc.screened, std::memory_order_relaxed);
  query_node_visits_.fetch_add(acc.node_visits, std::memory_order_relaxed);
  std::lock_guard<std::mutex> lock(query_time_mutex_);
  query_ms_total_ += elapsed_ms(begin, Clock::now());
  return result;
}

Result<SpatialQueryResult> ProductionBroadphaseIndex::query_overlap(
    const OverlapQuery& query) const {
  const auto begin = Clock::now();
  if (Status status = validate_overlap_query(query); !status) return status.error();
  std::shared_ptr<const Generation> generation = published_generation();
  QueryAccumulator acc;
  collect_aabb_candidates(*generation, query.bounds, acc);
  SpatialQueryResult result;
  result.generation = generation->generation;
  result.candidates_screened = acc.screened;
  std::sort(acc.candidates.begin(), acc.candidates.end());
  acc.candidates.erase(std::unique(acc.candidates.begin(), acc.candidates.end()),
                       acc.candidates.end());
  for (BodyId id : acc.candidates) {
    const BroadphaseBodyInput* body = find_body(generation->snapshot, id);
    if (body == nullptr) continue;
    if (spatial_query_body_exclusion(*body, query.filter) != BroadphaseExclusion::None) {
      continue;
    }
    const bool tight = body->unbounded_plane
                           ? plane_aabb_candidate(body->plane_normal, body->plane_offset,
                                                  query.bounds)
                           : body->aabb.overlaps(query.bounds);
    if (!tight) continue;
    result.hits.push_back(SpatialQueryHit{id, 0.0, SpatialQueryResultKind::Candidate});
  }
  result.truncated =
      canonicalize_query_hits(result.hits, SpatialQueryKind::Overlap, query.max_results);
  query_count_.fetch_add(1, std::memory_order_relaxed);
  query_screened_.fetch_add(acc.screened, std::memory_order_relaxed);
  query_node_visits_.fetch_add(acc.node_visits, std::memory_order_relaxed);
  std::lock_guard<std::mutex> lock(query_time_mutex_);
  query_ms_total_ += elapsed_ms(begin, Clock::now());
  return result;
}

Result<SpatialQueryResult> ProductionBroadphaseIndex::query_sphere(
    const SphereQuery& query) const {
  const auto begin = Clock::now();
  if (Status status = validate_sphere_query(query); !status) return status.error();
  std::shared_ptr<const Generation> generation = published_generation();
  BroadphaseAabb bounds;
  bounds.min = world::WorldPosition{query.center.x - query.radius_m,
                                    query.center.y - query.radius_m,
                                    query.center.z - query.radius_m};
  bounds.max = world::WorldPosition{query.center.x + query.radius_m,
                                    query.center.y + query.radius_m,
                                    query.center.z + query.radius_m};
  QueryAccumulator acc;
  collect_aabb_candidates(*generation, bounds, acc);
  SpatialQueryResult result;
  result.generation = generation->generation;
  result.candidates_screened = acc.screened;
  std::sort(acc.candidates.begin(), acc.candidates.end());
  acc.candidates.erase(std::unique(acc.candidates.begin(), acc.candidates.end()),
                       acc.candidates.end());
  for (BodyId id : acc.candidates) {
    const BroadphaseBodyInput* body = find_body(generation->snapshot, id);
    if (body == nullptr) continue;
    if (spatial_query_body_exclusion(*body, query.filter) != BroadphaseExclusion::None) {
      continue;
    }
    const bool tight = body->unbounded_plane
                           ? sphere_plane_candidate(query.center, query.radius_m, *body)
                           : aabb_sphere_intersects(body->aabb, query.center, query.radius_m);
    if (!tight) continue;
    result.hits.push_back(SpatialQueryHit{id, 0.0, SpatialQueryResultKind::Candidate});
  }
  result.truncated =
      canonicalize_query_hits(result.hits, SpatialQueryKind::Sphere, query.max_results);
  query_count_.fetch_add(1, std::memory_order_relaxed);
  query_screened_.fetch_add(acc.screened, std::memory_order_relaxed);
  query_node_visits_.fetch_add(acc.node_visits, std::memory_order_relaxed);
  std::lock_guard<std::mutex> lock(query_time_mutex_);
  query_ms_total_ += elapsed_ms(begin, Clock::now());
  return result;
}

Result<SpatialQueryResult> ProductionBroadphaseIndex::query_ray_candidates(
    const RayCandidateQuery& query) const {
  const auto begin = Clock::now();
  if (Status status = validate_ray_candidate_query(query); !status) return status.error();
  std::shared_ptr<const Generation> generation = published_generation();
  QueryAccumulator acc;
  collect_ray_candidates(*generation, query.origin, query.direction, query.max_distance_m,
                         acc);
  SpatialQueryResult result;
  result.generation = generation->generation;
  std::sort(acc.candidates.begin(), acc.candidates.end());
  acc.candidates.erase(std::unique(acc.candidates.begin(), acc.candidates.end()),
                       acc.candidates.end());
  for (BodyId id : acc.candidates) {
    const BroadphaseBodyInput* body = find_body(generation->snapshot, id);
    if (body == nullptr) continue;
    if (spatial_query_body_exclusion(*body, query.filter) != BroadphaseExclusion::None) {
      continue;
    }
    auto entry = ray_aabb_entry_distance(query.origin, query.direction, query.max_distance_m,
                                         body->aabb);
    if (!entry) continue;
    result.hits.push_back(
        SpatialQueryHit{id, entry.value(), SpatialQueryResultKind::Candidate});
  }
  // Planes: exact half-space entry screening.
  for (BodyId plane_id : generation->plane_ids) {
    ++acc.screened;
    const BroadphaseBodyInput* plane = find_body(generation->snapshot, plane_id);
    if (plane == nullptr) continue;
    if (spatial_query_body_exclusion(*plane, query.filter) != BroadphaseExclusion::None) {
      continue;
    }
    auto entry = ray_plane_entry_distance(query.origin, query.direction,
                                          query.max_distance_m, *plane);
    if (!entry) continue;
    result.hits.push_back(
        SpatialQueryHit{plane_id, entry.value(), SpatialQueryResultKind::Candidate});
  }
  result.candidates_screened = acc.screened;
  result.truncated = canonicalize_query_hits(result.hits, SpatialQueryKind::RayCandidates,
                                             query.max_results);
  query_count_.fetch_add(1, std::memory_order_relaxed);
  query_screened_.fetch_add(acc.screened, std::memory_order_relaxed);
  query_node_visits_.fetch_add(acc.node_visits, std::memory_order_relaxed);
  std::lock_guard<std::mutex> lock(query_time_mutex_);
  query_ms_total_ += elapsed_ms(begin, Clock::now());
  return result;
}

Result<SpatialQueryResult> ProductionBroadphaseIndex::query_shape_candidates(
    const ShapeCandidateQuery& query) const {
  const auto begin = Clock::now();
  if (Status status = validate_shape_candidate_query(query); !status) return status.error();
  if (!shape_resolver_) {
    return make_error(ErrorCode::Unavailable,
                      "shape candidate query has no shape resolver configured");
  }
  auto cooked = shape_resolver_(query.shape);
  if (!cooked) return cooked.error();
  std::shared_ptr<const Generation> generation = published_generation();
  SpatialQueryResult result;
  result.generation = generation->generation;
  QueryAccumulator acc;
  if (cooked.value()->kind == ShapeKind::Plane) {
    // Half-space path: world plane from the query transform.
    BroadphaseBodyInput query_plane;
    query_plane.unbounded_plane = true;
    const Mat4 m = query.orientation.normalized().to_mat4();
    const Vec3 local_n = cooked.value()->plane_normal;
    Vec3 world_n{m.m[0] * local_n.x + m.m[4] * local_n.y + m.m[8] * local_n.z,
                 m.m[1] * local_n.x + m.m[5] * local_n.y + m.m[9] * local_n.z,
                 m.m[2] * local_n.x + m.m[6] * local_n.y + m.m[10] * local_n.z};
    world_n = world_n.normalized();
    query_plane.plane_normal = world_n;
    query_plane.plane_offset =
        static_cast<double>(cooked.value()->plane_offset) +
        static_cast<double>(world_n.x) * query.position.x +
        static_cast<double>(world_n.y) * query.position.y +
        static_cast<double>(world_n.z) * query.position.z;
    for (const BroadphaseBodyInput& body : generation->snapshot.bodies) {
      if (!storage_eligible(body, nullptr)) continue;
      ++acc.screened;
      if (spatial_query_body_exclusion(body, query.filter) != BroadphaseExclusion::None) {
        continue;
      }
      if (!broadphase_tight_pair_candidate(query_plane, body)) continue;
      result.hits.push_back(
          SpatialQueryHit{body.id, 0.0, SpatialQueryResultKind::Candidate});
    }
  } else {
    auto bounds = shape_candidate_bounds(*cooked.value(), query.position, query.orientation);
    if (!bounds) return bounds.error();
    collect_aabb_candidates(*generation, bounds.value(), acc);
    std::sort(acc.candidates.begin(), acc.candidates.end());
    acc.candidates.erase(std::unique(acc.candidates.begin(), acc.candidates.end()),
                         acc.candidates.end());
    for (BodyId id : acc.candidates) {
      const BroadphaseBodyInput* body = find_body(generation->snapshot, id);
      if (body == nullptr) continue;
      if (spatial_query_body_exclusion(*body, query.filter) != BroadphaseExclusion::None) {
        continue;
      }
      result.hits.push_back(SpatialQueryHit{id, 0.0, SpatialQueryResultKind::Candidate});
    }
  }
  result.candidates_screened = acc.screened;
  result.truncated = canonicalize_query_hits(result.hits, SpatialQueryKind::ShapeCandidates,
                                             query.max_results);
  query_count_.fetch_add(1, std::memory_order_relaxed);
  query_screened_.fetch_add(acc.screened, std::memory_order_relaxed);
  query_node_visits_.fetch_add(acc.node_visits, std::memory_order_relaxed);
  std::lock_guard<std::mutex> lock(query_time_mutex_);
  query_ms_total_ += elapsed_ms(begin, Clock::now());
  return result;
}

}  // namespace wf::physics
