#pragma once

// Shuttleforge P3 solid physics / terrain interaction,
// CPU reference layer (2026-12-25, UE5 capability gap
// list P3 clean-room route: heightfield collision +
// triangle-mesh BVH queries + character controller +
// diggable-terrain data layer, generic algorithms only).
//
// Scope honesty: software/CPU reference implementation
// with deterministic tests. It is not wired into the
// rigid-body solver's step yet, has no GPU anything, and
// proves nothing about gameplay feel. Digging is a data
// layer only (height edit + dirty region + version for
// collision sync), not a complete digging feature.
// Existing heightfield_landing.h (chunk ground support)
// is untouched; this is the dense local grid a character
// actually stands on.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <vector>

#include "weftforge/core/math.h"

namespace wf::physics {

// ---- Heightfield grid -------------------------------------------------
struct HeightfieldSample {
  float height = 0.0f;
  Vec3 normal{0.0f, 1.0f, 0.0f};
  float slope = 0.0f;        // rise/run magnitude
  float slope_angle = 0.0f;  // radians from horizontal
};

struct DirtyRect {
  bool any = false;
  std::int32_t min_ix = 0, min_iz = 0, max_ix = -1, max_iz = -1;
};

class HeightfieldGrid {
 public:
  // nx*nz samples, row-major (z rows), world position of
  // sample (ix,iz) = origin + (ix*cell, h, iz*cell).
  HeightfieldGrid(Vec3 origin, float cell_size, std::int32_t nx,
                  std::int32_t nz, std::vector<float> heights)
      : origin_(origin),
        cell_(cell_size),
        nx_(nx),
        nz_(nz),
        heights_(std::move(heights)) {}

  bool valid() const {
    if (!(cell_ > 0.0f) || nx_ < 2 || nz_ < 2) return false;
    if (heights_.size() !=
        static_cast<std::size_t>(nx_) * static_cast<std::size_t>(nz_))
      return false;
    for (float h : heights_)
      if (!std::isfinite(h)) return false;
    return true;
  }
  std::int32_t nx() const { return nx_; }
  std::int32_t nz() const { return nz_; }
  float cell_size() const { return cell_; }
  Vec3 origin() const { return origin_; }
  std::uint64_t version() const { return version_; }
  const std::vector<float>& heights() const { return heights_; }
  float height_at_index(std::int32_t ix, std::int32_t iz) const {
    ix = std::clamp(ix, 0, nx_ - 1);
    iz = std::clamp(iz, 0, nz_ - 1);
    return heights_[static_cast<std::size_t>(iz) * nx_ + ix];
  }

  // Bilinear sample; nullopt outside the grid (callers
  // must not silently treat outside as flat ground).
  std::optional<HeightfieldSample> sample(float x, float z) const {
    if (!valid()) return std::nullopt;
    const float fx = (x - origin_.x) / cell_;
    const float fz = (z - origin_.z) / cell_;
    if (fx < 0.0f || fz < 0.0f || fx > static_cast<float>(nx_ - 1) ||
        fz > static_cast<float>(nz_ - 1)) {
      return std::nullopt;
    }
    const std::int32_t ix =
        std::min(static_cast<std::int32_t>(fx), nx_ - 2);
    const std::int32_t iz =
        std::min(static_cast<std::int32_t>(fz), nz_ - 2);
    const float tx = fx - static_cast<float>(ix);
    const float tz = fz - static_cast<float>(iz);
    const float h00 = height_at_index(ix, iz);
    const float h10 = height_at_index(ix + 1, iz);
    const float h01 = height_at_index(ix, iz + 1);
    const float h11 = height_at_index(ix + 1, iz + 1);
    HeightfieldSample s;
    s.height = (h00 * (1 - tx) + h10 * tx) * (1 - tz) +
               (h01 * (1 - tx) + h11 * tx) * tz;
    // Analytic gradient of the bilinear patch.
    const float dhdx =
        ((h10 - h00) * (1 - tz) + (h11 - h01) * tz) / cell_;
    const float dhdz =
        ((h01 - h00) * (1 - tx) + (h11 - h10) * tx) / cell_;
    s.normal = Vec3{-dhdx, 1.0f, -dhdz}.normalized();
    s.slope = std::sqrt(dhdx * dhdx + dhdz * dhdz);
    s.slope_angle = std::atan(s.slope);
    return s;
  }

  // Diggable-terrain data layer: radial brush edit with
  // smoothstep falloff. Returns the dirty sample rect so
  // collision/render sync only rebuilds that region;
  // version() increments on any actual change.
  DirtyRect apply_brush(float center_x, float center_z, float radius,
                        float delta_height) {
    DirtyRect dirty;
    if (!valid() || !(radius > 0.0f) || delta_height == 0.0f ||
        !std::isfinite(delta_height)) {
      return dirty;
    }
    const std::int32_t ix0 = std::max(
        0, static_cast<std::int32_t>(
               std::floor((center_x - radius - origin_.x) / cell_)));
    const std::int32_t ix1 = std::min(
        nx_ - 1, static_cast<std::int32_t>(
                     std::ceil((center_x + radius - origin_.x) / cell_)));
    const std::int32_t iz0 = std::max(
        0, static_cast<std::int32_t>(
               std::floor((center_z - radius - origin_.z) / cell_)));
    const std::int32_t iz1 = std::min(
        nz_ - 1, static_cast<std::int32_t>(
                     std::ceil((center_z + radius - origin_.z) / cell_)));
    for (std::int32_t iz = iz0; iz <= iz1; ++iz) {
      for (std::int32_t ix = ix0; ix <= ix1; ++ix) {
        const float wx = origin_.x + static_cast<float>(ix) * cell_;
        const float wz = origin_.z + static_cast<float>(iz) * cell_;
        const float d = std::sqrt((wx - center_x) * (wx - center_x) +
                                  (wz - center_z) * (wz - center_z));
        if (d >= radius) continue;
        const float t = 1.0f - d / radius;
        const float falloff = t * t * (3.0f - 2.0f * t);
        heights_[static_cast<std::size_t>(iz) * nx_ + ix] +=
            delta_height * falloff;
        if (!dirty.any) {
          dirty = {true, ix, iz, ix, iz};
        } else {
          dirty.min_ix = std::min(dirty.min_ix, ix);
          dirty.max_ix = std::max(dirty.max_ix, ix);
          dirty.min_iz = std::min(dirty.min_iz, iz);
          dirty.max_iz = std::max(dirty.max_iz, iz);
        }
      }
    }
    if (dirty.any) ++version_;
    return dirty;
  }

 private:
  Vec3 origin_;
  float cell_ = 1.0f;
  std::int32_t nx_ = 0, nz_ = 0;
  std::vector<float> heights_;
  std::uint64_t version_ = 1;
};

// ---- Triangle BVH -----------------------------------------------------
struct Triangle {
  Vec3 a, b, c;
};
struct RayHit {
  float t = 0.0f;
  std::uint32_t triangle = 0;
  Vec3 point{};
  Vec3 normal{};
};

namespace detail {
struct Aabb {
  Vec3 lo{std::numeric_limits<float>::max(),
          std::numeric_limits<float>::max(),
          std::numeric_limits<float>::max()};
  Vec3 hi{-std::numeric_limits<float>::max(),
          -std::numeric_limits<float>::max(),
          -std::numeric_limits<float>::max()};
  void grow(const Vec3& p) {
    lo.x = std::min(lo.x, p.x); lo.y = std::min(lo.y, p.y);
    lo.z = std::min(lo.z, p.z);
    hi.x = std::max(hi.x, p.x); hi.y = std::max(hi.y, p.y);
    hi.z = std::max(hi.z, p.z);
  }
  bool ray_intersects(const Vec3& o, const Vec3& inv_d, float t_max) const {
    float t0 = 0.0f, t1 = t_max;
    const float o3[3] = {o.x, o.y, o.z};
    const float inv3[3] = {inv_d.x, inv_d.y, inv_d.z};
    const float lo3[3] = {lo.x, lo.y, lo.z};
    const float hi3[3] = {hi.x, hi.y, hi.z};
    for (int i = 0; i < 3; ++i) {
      float ta = (lo3[i] - o3[i]) * inv3[i];
      float tb = (hi3[i] - o3[i]) * inv3[i];
      if (ta > tb) std::swap(ta, tb);
      t0 = std::max(t0, ta);
      t1 = std::min(t1, tb);
      if (t0 > t1) return false;
    }
    return true;
  }
  bool sphere_intersects(const Vec3& c, float r) const {
    const float dx = std::max({lo.x - c.x, 0.0f, c.x - hi.x});
    const float dy = std::max({lo.y - c.y, 0.0f, c.y - hi.y});
    const float dz = std::max({lo.z - c.z, 0.0f, c.z - hi.z});
    return dx * dx + dy * dy + dz * dz <= r * r;
  }
};

inline Vec3 closest_point_triangle(const Vec3& p, const Triangle& tri) {
  // Standard closest-point-on-triangle (Ericson RTCD 5.1.5,
  // generic published algorithm).
  const Vec3 ab = tri.b - tri.a, ac = tri.c - tri.a, ap = p - tri.a;
  const float d1 = ab.dot(ap), d2 = ac.dot(ap);
  if (d1 <= 0.0f && d2 <= 0.0f) return tri.a;
  const Vec3 bp = p - tri.b;
  const float d3 = ab.dot(bp), d4 = ac.dot(bp);
  if (d3 >= 0.0f && d4 <= d3) return tri.b;
  const float vc = d1 * d4 - d3 * d2;
  if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) {
    return tri.a + ab * (d1 / (d1 - d3));
  }
  const Vec3 cp = p - tri.c;
  const float d5 = ab.dot(cp), d6 = ac.dot(cp);
  if (d6 >= 0.0f && d5 <= d6) return tri.c;
  const float vb = d5 * d2 - d1 * d6;
  if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) {
    return tri.a + ac * (d2 / (d2 - d6));
  }
  const float va = d3 * d6 - d5 * d4;
  if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f) {
    const float w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
    return tri.b + (tri.c - tri.b) * w;
  }
  const float denom = 1.0f / (va + vb + vc);
  return tri.a + ab * (vb * denom) + ac * (vc * denom);
}
}  // namespace detail

class TriangleBvh {
 public:
  explicit TriangleBvh(std::vector<Triangle> triangles)
      : triangles_(std::move(triangles)) {
    order_.resize(triangles_.size());
    for (std::uint32_t i = 0; i < order_.size(); ++i) order_[i] = i;
    if (!order_.empty()) build(0, static_cast<std::uint32_t>(order_.size()));
  }
  std::size_t triangle_count() const { return triangles_.size(); }
  std::size_t node_count() const { return nodes_.size(); }

  // Nearest hit along ray (dir need not be normalized;
  // t is in dir units). Double-sided.
  std::optional<RayHit> raycast(const Vec3& origin, const Vec3& dir,
                                float t_max) const {
    if (nodes_.empty() || dir.length() <= 0.0f || !(t_max > 0.0f))
      return std::nullopt;
    const Vec3 inv{1.0f / dir.x, 1.0f / dir.y, 1.0f / dir.z};
    std::optional<RayHit> best;
    float best_t = t_max;
    std::vector<std::uint32_t> stack{0};
    while (!stack.empty()) {
      const std::uint32_t ni = stack.back();
      stack.pop_back();
      const Node& node = nodes_[ni];
      if (!node.box.ray_intersects(origin, inv, best_t)) continue;
      if (node.count > 0) {
        for (std::uint32_t i = 0; i < node.count; ++i) {
          const std::uint32_t ti = order_[node.start + i];
          if (auto hit = ray_triangle(origin, dir, triangles_[ti], ti);
              hit && hit->t < best_t) {
            best_t = hit->t;
            best = hit;
          }
        }
      } else {
        stack.push_back(node.left);
        stack.push_back(node.right);
      }
    }
    return best;
  }

  // Indices of triangles within radius of center, sorted
  // ascending (deterministic output order).
  std::vector<std::uint32_t> sphere_overlap(const Vec3& center,
                                            float radius) const {
    std::vector<std::uint32_t> out;
    if (nodes_.empty() || !(radius >= 0.0f)) return out;
    std::vector<std::uint32_t> stack{0};
    while (!stack.empty()) {
      const std::uint32_t ni = stack.back();
      stack.pop_back();
      const Node& node = nodes_[ni];
      if (!node.box.sphere_intersects(center, radius)) continue;
      if (node.count > 0) {
        for (std::uint32_t i = 0; i < node.count; ++i) {
          const std::uint32_t ti = order_[node.start + i];
          const Vec3 cp =
              detail::closest_point_triangle(center, triangles_[ti]);
          if ((cp - center).length() <= radius) out.push_back(ti);
        }
      } else {
        stack.push_back(node.left);
        stack.push_back(node.right);
      }
    }
    std::sort(out.begin(), out.end());
    return out;
  }

 private:
  struct Node {
    detail::Aabb box;
    std::uint32_t start = 0, count = 0;  // leaf when count>0
    std::uint32_t left = 0, right = 0;
  };
  static std::optional<RayHit> ray_triangle(const Vec3& o, const Vec3& d,
                                            const Triangle& tri,
                                            std::uint32_t index) {
    // Moeller-Trumbore, double-sided.
    const Vec3 e1 = tri.b - tri.a, e2 = tri.c - tri.a;
    const Vec3 p = d.cross(e2);
    const float det = e1.dot(p);
    if (std::abs(det) < 1e-9f) return std::nullopt;
    const float inv_det = 1.0f / det;
    const Vec3 tv = o - tri.a;
    const float u = tv.dot(p) * inv_det;
    if (u < 0.0f || u > 1.0f) return std::nullopt;
    const Vec3 q = tv.cross(e1);
    const float v = d.dot(q) * inv_det;
    if (v < 0.0f || u + v > 1.0f) return std::nullopt;
    const float t = e2.dot(q) * inv_det;
    if (t <= 0.0f) return std::nullopt;
    RayHit hit;
    hit.t = t;
    hit.triangle = index;
    hit.point = o + d * t;
    hit.normal = e1.cross(e2).normalized();
    if (hit.normal.dot(d) > 0.0f) hit.normal = -hit.normal;
    return hit;
  }
  std::uint32_t build(std::uint32_t start, std::uint32_t end) {
    const std::uint32_t ni = static_cast<std::uint32_t>(nodes_.size());
    nodes_.push_back(Node{});
    detail::Aabb box;
    detail::Aabb centroid_box;
    for (std::uint32_t i = start; i < end; ++i) {
      const Triangle& t = triangles_[order_[i]];
      box.grow(t.a); box.grow(t.b); box.grow(t.c);
      centroid_box.grow((t.a + t.b + t.c) * (1.0f / 3.0f));
    }
    nodes_[ni].box = box;
    const std::uint32_t count = end - start;
    if (count <= 4) {
      nodes_[ni].start = start;
      nodes_[ni].count = count;
      return ni;
    }
    const Vec3 ext = centroid_box.hi - centroid_box.lo;
    const int axis = (ext.x >= ext.y && ext.x >= ext.z) ? 0
                     : (ext.y >= ext.z ? 1 : 2);
    const std::uint32_t mid = start + count / 2;
    std::nth_element(order_.begin() + start, order_.begin() + mid,
                     order_.begin() + end,
                     [&](std::uint32_t a, std::uint32_t b) {
                       const Triangle& ta = triangles_[a];
                       const Triangle& tb = triangles_[b];
                       const float ca = axis == 0 ? (ta.a.x + ta.b.x + ta.c.x)
                                        : axis == 1
                                            ? (ta.a.y + ta.b.y + ta.c.y)
                                            : (ta.a.z + ta.b.z + ta.c.z);
                       const float cb = axis == 0 ? (tb.a.x + tb.b.x + tb.c.x)
                                        : axis == 1
                                            ? (tb.a.y + tb.b.y + tb.c.y)
                                            : (tb.a.z + tb.b.z + tb.c.z);
                       return ca < cb;
                     });
    const std::uint32_t left = build(start, mid);
    const std::uint32_t right = build(mid, end);
    nodes_[ni].left = left;
    nodes_[ni].right = right;
    nodes_[ni].count = 0;
    return ni;
  }
  std::vector<Triangle> triangles_;
  std::vector<std::uint32_t> order_;
  std::vector<Node> nodes_;
};

// ---- Character controller (heightfield) -------------------------------
struct CharacterConfig {
  float radius = 0.35f;
  float height = 1.8f;
  float step_height = 0.45f;
  float max_slope = 0.9f;  // rise/run; steeper blocks uphill
  float gravity = 22.0f;   // m/s^2, game-tuned
  float jump_speed = 7.5f;
  float ground_snap = 0.35f;  // stick distance downhill
};

struct CharacterState {
  Vec3 position{};  // feet
  float velocity_y = 0.0f;
  bool grounded = false;
};

struct CharacterInput {
  Vec3 move_dir{};  // xz, magnitude <=1 (analog)
  float speed = 4.0f;
  bool jump = false;
};

// Fixed-step deterministic controller against a
// heightfield. Mesh/BVH body collision is query-only in
// this batch (sphere_overlap above); capsule-vs-mesh
// resolution is a later step, stated not faked.
class CharacterController {
 public:
  CharacterController(CharacterConfig cfg, Vec3 start_feet)
      : cfg_(cfg), state_{start_feet, 0.0f, false} {}
  const CharacterState& state() const { return state_; }
  const CharacterConfig& config() const { return cfg_; }

  void step(float dt, const CharacterInput& input,
            const HeightfieldGrid& ground) {
    if (!(dt > 0.0f) || !std::isfinite(dt)) return;
    Vec3 move{input.move_dir.x, 0.0f, input.move_dir.z};
    const float mag = move.length();
    if (mag > 1.0f) move = move * (1.0f / mag);
    const Vec3 delta = move * (input.speed * dt);

    // Horizontal move with axis separation so a blocked
    // axis still slides along the other.
    try_move_axis(delta.x, 0.0f, ground);
    try_move_axis(0.0f, delta.z, ground);

    const auto sample = ground.sample(state_.position.x, state_.position.z);
    if (!sample) {  // off-grid: fall, never fake ground
      state_.grounded = false;
      state_.velocity_y -= cfg_.gravity * dt;
      state_.position.y += state_.velocity_y * dt;
      return;
    }
    if (state_.grounded && input.jump) {
      state_.velocity_y = cfg_.jump_speed;
      state_.grounded = false;
    }
    if (!state_.grounded) {
      state_.velocity_y -= cfg_.gravity * dt;
      state_.position.y += state_.velocity_y * dt;
      if (state_.position.y <= sample->height) {
        state_.position.y = sample->height;
        state_.velocity_y = 0.0f;
        state_.grounded = true;
      }
    } else if (state_.position.y - sample->height <= cfg_.ground_snap) {
      state_.position.y = sample->height;  // stick downhill
      state_.velocity_y = 0.0f;
    } else {
      state_.grounded = false;  // walked off a ledge
      state_.velocity_y = 0.0f;
    }
  }

 private:
  void try_move_axis(float dx, float dz, const HeightfieldGrid& ground) {
    if (dx == 0.0f && dz == 0.0f) return;
    const float nx = state_.position.x + dx;
    const float nz = state_.position.z + dz;
    const auto target = ground.sample(nx, nz);
    if (!target) return;  // grid edge blocks horizontal move
    if (state_.grounded) {
      const float rise = target->height - state_.position.y;
      if (rise > cfg_.step_height) return;  // wall / cliff
      if (rise > 0.0f && target->slope > cfg_.max_slope)
        return;  // too steep to climb
    }
    state_.position.x = nx;
    state_.position.z = nz;
    if (state_.grounded &&
        target->height - state_.position.y <= cfg_.step_height &&
        state_.position.y - target->height <= cfg_.ground_snap) {
      state_.position.y = target->height;
    }
  }
  CharacterConfig cfg_;
  CharacterState state_;
};

// FNV-1a hash of quantized character state, for fixed-step
// replay determinism checks.
inline std::uint64_t character_state_hash(const CharacterState& s) {
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&h](std::int64_t v) {
    for (int i = 0; i < 8; ++i) {
      h ^= static_cast<std::uint64_t>((v >> (i * 8)) & 0xff);
      h *= 1099511628211ull;
    }
  };
  mix(static_cast<std::int64_t>(std::llround(s.position.x * 10000.0f)));
  mix(static_cast<std::int64_t>(std::llround(s.position.y * 10000.0f)));
  mix(static_cast<std::int64_t>(std::llround(s.position.z * 10000.0f)));
  mix(static_cast<std::int64_t>(std::llround(s.velocity_y * 10000.0f)));
  mix(s.grounded ? 1 : 0);
  return h;
}

}  // namespace wf::physics
