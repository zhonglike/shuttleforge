#pragma once

// WEFTFORGE TD-M5-002-03 re-review support: binned-SAH BVH builder
// producing the same MeshBvhNode layout as the WF-M5-002 median
// split cook, plus candidate-level traversal counters (node
// visits, leaf triangle candidates). Compiled only into bench and
// tests; the production cook keeps the median split until the
// re-review data justifies a change.
//
// Traversal here is candidate screening only (ray/AABB slab tests
// against node and triangle bounds); exact ray-triangle
// intersection belongs to WF-M5-004 and is deliberately absent.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

#include "weftforge/physics/broadphase.h"
#include "weftforge/physics/collision_shape.h"

namespace wf::physics::bench {

struct SahBvhResult {
  std::vector<MeshBvhNode> nodes;
  std::vector<std::uint32_t> triangle_order;
  int max_depth = 0;
  std::uint64_t build_node_visits = 0;
};

inline BroadphaseAabb triangle_bounds(const std::vector<Vec3>& vertices,
                                      const std::array<std::uint32_t, 3>& tri) {
  BroadphaseAabb out;
  out.min = world::WorldPosition{std::numeric_limits<double>::max(),
                                 std::numeric_limits<double>::max(),
                                 std::numeric_limits<double>::max()};
  out.max = world::WorldPosition{-std::numeric_limits<double>::max(),
                                 -std::numeric_limits<double>::max(),
                                 -std::numeric_limits<double>::max()};
  for (std::uint32_t index : tri) {
    const Vec3& v = vertices[index];
    out.min.x = std::min(out.min.x, static_cast<double>(v.x));
    out.min.y = std::min(out.min.y, static_cast<double>(v.y));
    out.min.z = std::min(out.min.z, static_cast<double>(v.z));
    out.max.x = std::max(out.max.x, static_cast<double>(v.x));
    out.max.y = std::max(out.max.y, static_cast<double>(v.y));
    out.max.z = std::max(out.max.z, static_cast<double>(v.z));
  }
  return out;
}

namespace detail {

struct SahBuilder {
  const std::vector<Vec3>& vertices;
  const std::vector<std::array<std::uint32_t, 3>>& triangles;
  std::vector<BroadphaseAabb> bounds;
  std::vector<world::WorldPosition> centroids;
  SahBvhResult result;
  static constexpr std::uint32_t kLeafMax = 8;
  static constexpr int kMaxDepth = 32;
  static constexpr int kBins = 16;

  std::uint32_t build_range(std::uint32_t first, std::uint32_t count, int depth) {
    result.max_depth = std::max(result.max_depth, depth);
    BroadphaseAabb node_bounds = bounds[result.triangle_order[first]];
    BroadphaseAabb centroid_bounds;
    centroid_bounds.min = centroids[result.triangle_order[first]];
    centroid_bounds.max = centroid_bounds.min;
    for (std::uint32_t i = first + 1; i < first + count; ++i) {
      const std::uint32_t tri = result.triangle_order[i];
      node_bounds = node_bounds.united(bounds[tri]);
      centroid_bounds.min.x = std::min(centroid_bounds.min.x, centroids[tri].x);
      centroid_bounds.min.y = std::min(centroid_bounds.min.y, centroids[tri].y);
      centroid_bounds.min.z = std::min(centroid_bounds.min.z, centroids[tri].z);
      centroid_bounds.max.x = std::max(centroid_bounds.max.x, centroids[tri].x);
      centroid_bounds.max.y = std::max(centroid_bounds.max.y, centroids[tri].y);
      centroid_bounds.max.z = std::max(centroid_bounds.max.z, centroids[tri].z);
    }
    const std::uint32_t node_index = static_cast<std::uint32_t>(result.nodes.size());
    result.nodes.push_back(MeshBvhNode{});
    MeshBvhNode& node = result.nodes.back();
    node.min = Vec3{static_cast<float>(node_bounds.min.x),
                    static_cast<float>(node_bounds.min.y),
                    static_cast<float>(node_bounds.min.z)};
    node.max = Vec3{static_cast<float>(node_bounds.max.x),
                    static_cast<float>(node_bounds.max.y),
                    static_cast<float>(node_bounds.max.z)};
    ++result.build_node_visits;

    auto make_leaf = [&]() {
      MeshBvhNode& leaf = result.nodes[node_index];
      leaf.left = 0;
      leaf.right = 0;
      leaf.first = first;
      leaf.count = count;
      return node_index;
    };
    if (count <= kLeafMax || depth >= kMaxDepth) return make_leaf();

    // Binned SAH over the three axes.
    const double parent_area = node_bounds.surface_area();
    double best_cost = std::numeric_limits<double>::max();
    int best_axis = -1;
    int best_bin = -1;
    const double extents[3] = {centroid_bounds.max.x - centroid_bounds.min.x,
                               centroid_bounds.max.y - centroid_bounds.min.y,
                               centroid_bounds.max.z - centroid_bounds.min.z};
    const double mins[3] = {centroid_bounds.min.x, centroid_bounds.min.y, centroid_bounds.min.z};
    for (int axis = 0; axis < 3; ++axis) {
      if (extents[axis] <= 0.0) continue;
      struct Bin {
        std::uint32_t count = 0;
        BroadphaseAabb bounds;
        bool empty = true;
      };
      Bin bins[kBins];
      for (std::uint32_t i = first; i < first + count; ++i) {
        const std::uint32_t tri = result.triangle_order[i];
        const double c = axis == 0 ? centroids[tri].x
                                   : (axis == 1 ? centroids[tri].y : centroids[tri].z);
        int bin = static_cast<int>((c - mins[axis]) / extents[axis] * kBins);
        bin = std::min(kBins - 1, std::max(0, bin));
        bins[bin].count += 1;
        bins[bin].bounds = bins[bin].empty ? bounds[tri] : bins[bin].bounds.united(bounds[tri]);
        bins[bin].empty = false;
      }
      // Prefix/suffix sweeps for split costs.
      std::uint32_t left_count[kBins];
      double left_area[kBins];
      std::uint32_t running = 0;
      BroadphaseAabb running_bounds;
      bool running_empty = true;
      for (int b = 0; b < kBins; ++b) {
        running += bins[b].count;
        if (!bins[b].empty) {
          running_bounds = running_empty ? bins[b].bounds : running_bounds.united(bins[b].bounds);
          running_empty = false;
        }
        left_count[b] = running;
        left_area[b] = running_empty ? 0.0 : running_bounds.surface_area();
      }
      running = 0;
      running_empty = true;
      for (int b = kBins - 1; b > 0; --b) {
        running += bins[b].count;
        if (!bins[b].empty) {
          running_bounds = running_empty ? bins[b].bounds : running_bounds.united(bins[b].bounds);
          running_empty = false;
        }
        const std::uint32_t lc = left_count[b - 1];
        const std::uint32_t rc = running;
        if (lc == 0 || rc == 0) continue;
        const double cost = left_area[b - 1] * lc +
                            (running_empty ? 0.0 : running_bounds.surface_area()) * rc;
        if (cost < best_cost) {
          best_cost = cost;
          best_axis = axis;
          best_bin = b;
        }
      }
    }
    // Leaf cost model: testing every triangle in this node. Split
    // only when SAH says it pays.
    if (best_axis < 0 || best_cost >= parent_area * static_cast<double>(count)) {
      return make_leaf();
    }
    const double split_value =
        mins[best_axis] + extents[best_axis] * (static_cast<double>(best_bin) / kBins);
    auto begin = result.triangle_order.begin() + first;
    auto end = begin + count;
    auto mid = std::partition(begin, end, [&](std::uint32_t tri) {
      const double c = best_axis == 0 ? centroids[tri].x
                                      : (best_axis == 1 ? centroids[tri].y : centroids[tri].z);
      return c < split_value;
    });
    const std::uint32_t left_count = static_cast<std::uint32_t>(mid - begin);
    if (left_count == 0 || left_count == count) return make_leaf();
    const std::uint32_t left = build_range(first, left_count, depth + 1);
    const std::uint32_t right = build_range(first + left_count, count - left_count, depth + 1);
    MeshBvhNode& internal = result.nodes[node_index];
    internal.left = left;
    internal.right = right;
    internal.first = 0;
    internal.count = 0;
    return node_index;
  }
};

}  // namespace detail

inline SahBvhResult build_sah_bvh(const std::vector<Vec3>& vertices,
                                  const std::vector<std::array<std::uint32_t, 3>>& triangles) {
  detail::SahBuilder builder{vertices, triangles, {}, {}, SahBvhResult{}};
  builder.bounds.reserve(triangles.size());
  builder.centroids.reserve(triangles.size());
  for (const auto& tri : triangles) {
    builder.bounds.push_back(triangle_bounds(vertices, tri));
    builder.centroids.push_back(builder.bounds.back().center());
  }
  builder.result.triangle_order.resize(triangles.size());
  for (std::uint32_t i = 0; i < triangles.size(); ++i) builder.result.triangle_order[i] = i;
  if (!triangles.empty()) {
    (void)builder.build_range(0, static_cast<std::uint32_t>(triangles.size()), 0);
  }
  return std::move(builder.result);
}

inline BroadphaseAabb node_aabb(const MeshBvhNode& node) {
  BroadphaseAabb out;
  out.min = world::WorldPosition{node.min.x, node.min.y, node.min.z};
  out.max = world::WorldPosition{node.max.x, node.max.y, node.max.z};
  return out;
}

struct BvhTraversalStats {
  std::uint64_t node_visits = 0;
  std::uint64_t triangle_candidates = 0;
};

// Candidate-level ray traversal: counts visited nodes and leaf
// triangles whose bounds the ray passes. Exact intersection is
// WF-M5-004 work and intentionally not done here.
inline BvhTraversalStats bvh_ray_candidates(
    const std::vector<MeshBvhNode>& nodes, const std::vector<std::uint32_t>& order,
    const std::vector<Vec3>& vertices,
    const std::vector<std::array<std::uint32_t, 3>>& triangles,
    const world::WorldPosition& origin, const Vec3& direction, double max_distance) {
  BvhTraversalStats stats;
  if (nodes.empty()) return stats;
  std::vector<std::uint32_t> stack{0};
  while (!stack.empty()) {
    const std::uint32_t index = stack.back();
    stack.pop_back();
    const MeshBvhNode& node = nodes[index];
    ++stats.node_visits;
    auto entry = ray_aabb_entry_distance(origin, direction, max_distance, node_aabb(node));
    if (!entry || entry.value() > max_distance) continue;
    if (node.count > 0) {
      for (std::uint32_t i = node.first; i < node.first + node.count; ++i) {
        const std::uint32_t tri = order[i];
        auto tri_entry = ray_aabb_entry_distance(origin, direction, max_distance,
                                                 triangle_bounds(vertices, triangles[tri]));
        if (tri_entry && tri_entry.value() <= max_distance) ++stats.triangle_candidates;
      }
    } else {
      stack.push_back(node.left);
      stack.push_back(node.right);
    }
  }
  return stats;
}

inline BvhTraversalStats bvh_aabb_candidates(
    const std::vector<MeshBvhNode>& nodes, const std::vector<std::uint32_t>& order,
    const std::vector<Vec3>& vertices,
    const std::vector<std::array<std::uint32_t, 3>>& triangles, const BroadphaseAabb& bounds) {
  BvhTraversalStats stats;
  if (nodes.empty()) return stats;
  std::vector<std::uint32_t> stack{0};
  while (!stack.empty()) {
    const std::uint32_t index = stack.back();
    stack.pop_back();
    const MeshBvhNode& node = nodes[index];
    ++stats.node_visits;
    if (!node_aabb(node).overlaps(bounds)) continue;
    if (node.count > 0) {
      for (std::uint32_t i = node.first; i < node.first + node.count; ++i) {
        const std::uint32_t tri = order[i];
        if (triangle_bounds(vertices, triangles[tri]).overlaps(bounds)) {
          ++stats.triangle_candidates;
        }
      }
    } else {
      stack.push_back(node.left);
      stack.push_back(node.right);
    }
  }
  return stats;
}

inline int bvh_depth(const std::vector<MeshBvhNode>& nodes) {
  if (nodes.empty()) return 0;
  int best = 0;
  std::vector<std::pair<std::uint32_t, int>> stack{{0, 0}};
  while (!stack.empty()) {
    const auto [index, depth] = stack.back();
    stack.pop_back();
    best = std::max(best, depth);
    const MeshBvhNode& node = nodes[index];
    if (node.count == 0) {
      stack.emplace_back(node.left, depth + 1);
      stack.emplace_back(node.right, depth + 1);
    }
  }
  return best;
}

}  // namespace wf::physics::bench
