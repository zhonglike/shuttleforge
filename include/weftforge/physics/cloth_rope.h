#pragma once

// Shuttleforge cloth/rope Verlet physics, CPU reference
// layer (2026-12-25, UE5 capability gap follow-up P4:
// flag/sleeve-grade cloth + rope, clean-room generic
// particle-constraint algorithm; no UE/Chaos code).
//
// Scope honesty: deterministic fixed-step CPU solver
// only. Not wired into the rigid-body solver or any
// renderer/skinning path, no GPU cloth, no self-
// collision, gameplay/visual quality NOT_VERIFIED.
// Low-spec tiers may disable it (caller decides).

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "weftforge/core/math.h"
#include "weftforge/core/result.h"

namespace wf::physics {

struct ClothParticle {
  Vec3 pos;
  Vec3 prev;
  float inv_mass = 1.0f;  // 0 = pinned
  bool pinned = false;
};

enum class ConstraintKind : std::uint32_t {
  Structural = 0,
  Shear = 1,
  Bend = 2,
  RopeSegment = 3,
};

struct ClothConstraint {
  std::uint32_t a = 0, b = 0;
  float rest = 0.0f;
  float stiffness = 1.0f;   // (0,1] correction fraction
  float tear_ratio = 0.0f;  // 0 = never; break if len > rest*ratio
  ConstraintKind kind = ConstraintKind::Structural;
  bool broken = false;
};

struct SphereCollider {
  Vec3 center;
  float radius = 0.5f;
};
struct PlaneCollider {
  Vec3 normal{0.0f, 1.0f, 0.0f};  // unit
  float offset = 0.0f;            // dot(normal,p) >= offset
};
// Dense height grid, same layout convention as P3
// HeightfieldGrid (row-major z rows) but standalone so
// cloth does not depend on terrain module internals.
struct HeightCollider {
  Vec3 origin;
  float cell = 1.0f;
  std::int32_t nx = 0, nz = 0;
  std::vector<float> heights;
  bool valid() const {
    return cell > 0.0f && nx >= 2 && nz >= 2 &&
           heights.size() ==
               static_cast<std::size_t>(nx) * static_cast<std::size_t>(nz);
  }
  // Bilinear height; outside grid returns false.
  bool height_at(float x, float z, float& out) const {
    if (!valid()) return false;
    const float fx = (x - origin.x) / cell;
    const float fz = (z - origin.z) / cell;
    if (fx < 0.0f || fz < 0.0f || fx > nx - 1 || fz > nz - 1) return false;
    const std::int32_t ix = std::min<std::int32_t>(
        static_cast<std::int32_t>(fx), nx - 2);
    const std::int32_t iz = std::min<std::int32_t>(
        static_cast<std::int32_t>(fz), nz - 2);
    const float tx = fx - ix, tz = fz - iz;
    auto h = [&](std::int32_t i, std::int32_t j) {
      return heights[static_cast<std::size_t>(j) * nx + i];
    };
    out = origin.y + (h(ix, iz) * (1 - tx) * (1 - tz) +
                      h(ix + 1, iz) * tx * (1 - tz) +
                      h(ix, iz + 1) * (1 - tx) * tz +
                      h(ix + 1, iz + 1) * tx * tz);
    return true;
  }
};

struct ClothSettings {
  Vec3 gravity{0.0f, -9.81f, 0.0f};
  Vec3 wind{0.0f, 0.0f, 0.0f};       // uniform acceleration
  float wind_gust_amp = 0.0f;         // fraction, sin(time*gust_freq)
  float wind_gust_freq = 1.0f;        // rad/s
  float damping = 0.01f;              // velocity retention loss [0,1)
  std::uint32_t iterations = 8;
  float particle_radius = 0.01f;
};

class ClothRopeSim {
 public:
  explicit ClothRopeSim(ClothSettings settings = {}) : settings_(settings) {}

  std::uint32_t add_particle(Vec3 pos, bool pinned = false,
                             float mass = 1.0f) {
    ClothParticle p;
    p.pos = pos;
    p.prev = pos;
    p.pinned = pinned;
    p.inv_mass = (pinned || mass <= 0.0f) ? 0.0f : 1.0f / mass;
    particles_.push_back(p);
    return static_cast<std::uint32_t>(particles_.size() - 1);
  }
  Status add_constraint(std::uint32_t a, std::uint32_t b, float stiffness,
                        ConstraintKind kind, float tear_ratio = 0.0f) {
    if (a >= particles_.size() || b >= particles_.size() || a == b)
      return make_error(ErrorCode::InvalidArgument,
                        "cloth constraint index invalid");
    if (!(stiffness > 0.0f && stiffness <= 1.0f))
      return make_error(ErrorCode::InvalidArgument,
                        "cloth stiffness must be in (0,1]");
    if (tear_ratio != 0.0f && tear_ratio <= 1.0f)
      return make_error(ErrorCode::InvalidArgument,
                        "tear_ratio must be 0 (never) or > 1");
    ClothConstraint c;
    c.a = a; c.b = b;
    c.rest = (particles_[b].pos - particles_[a].pos).length();
    if (!(c.rest > 0.0f))
      return make_error(ErrorCode::InvalidArgument,
                        "cloth constraint rest length is 0");
    c.stiffness = stiffness;
    c.kind = kind;
    c.tear_ratio = tear_ratio;
    constraints_.push_back(c);
    return ok_status();
  }
  void add_sphere(SphereCollider s) { spheres_.push_back(s); }
  void add_plane(PlaneCollider p) { planes_.push_back(p); }
  Status set_height_collider(HeightCollider h) {
    if (!h.valid())
      return make_error(ErrorCode::InvalidArgument,
                        "height collider grid invalid");
    height_ = std::move(h);
    has_height_ = true;
    return ok_status();
  }
  void set_wind(Vec3 wind) { settings_.wind = wind; }
  const ClothSettings& settings() const { return settings_; }
  const std::vector<ClothParticle>& particles() const { return particles_; }
  std::size_t constraint_count() const { return constraints_.size(); }
  std::size_t broken_count() const {
    std::size_t n = 0;
    for (const auto& c : constraints_) n += c.broken ? 1 : 0;
    return n;
  }
  double time() const { return time_; }

  // One fixed step. Same initial state + same dt sequence
  // => bit-identical trajectory (no RNG, no wall clock;
  // wind gust is a pure function of accumulated sim time).
  Status step(float dt) {
    if (!(dt > 0.0f) || !std::isfinite(dt))
      return make_error(ErrorCode::InvalidArgument, "cloth dt must be > 0");
    if (settings_.iterations == 0)
      return make_error(ErrorCode::InvalidArgument,
                        "cloth iterations must be >= 1");
    const float gust = 1.0f + settings_.wind_gust_amp *
        static_cast<float>(std::sin(time_ * settings_.wind_gust_freq));
    const Vec3 accel = settings_.gravity + settings_.wind * gust;
    const float keep = 1.0f - std::clamp(settings_.damping, 0.0f, 0.99f);
    for (auto& p : particles_) {
      if (p.pinned || p.inv_mass == 0.0f) { p.prev = p.pos; continue; }
      const Vec3 vel = (p.pos - p.prev) * keep;
      p.prev = p.pos;
      p.pos = p.pos + vel + accel * (dt * dt);
    }
    for (std::uint32_t it = 0; it < settings_.iterations; ++it) {
      for (auto& c : constraints_) {
        if (c.broken) continue;
        ClothParticle& pa = particles_[c.a];
        ClothParticle& pb = particles_[c.b];
        const Vec3 delta = pb.pos - pa.pos;
        const float len = delta.length();
        if (len <= 1e-9f) continue;
        if (c.tear_ratio > 0.0f && len > c.rest * c.tear_ratio) {
          c.broken = true;
          continue;
        }
        const float wsum = pa.inv_mass + pb.inv_mass;
        if (wsum <= 0.0f) continue;
        const float diff = (len - c.rest) / len * c.stiffness;
        pa.pos = pa.pos + delta * (diff * pa.inv_mass / wsum);
        pb.pos = pb.pos - delta * (diff * pb.inv_mass / wsum);
      }
      collide();
    }
    time_ += dt;
    return ok_status();
  }

  float max_speed(float dt) const {
    float m = 0.0f;
    if (dt <= 0.0f) return m;
    for (const auto& p : particles_)
      m = std::max(m, (p.pos - p.prev).length() / dt);
    return m;
  }
  // FNV-1a over millimetre-quantized positions: replay
  // identity check, not a cryptographic hash.
  std::uint64_t state_hash() const {
    std::uint64_t h = 1469598103934665603ull;
    auto mix = [&](std::int64_t v) {
      std::uint64_t u = static_cast<std::uint64_t>(v);
      for (int i = 0; i < 8; ++i) {
        h ^= (u >> (i * 8)) & 0xFFull;
        h *= 1099511628211ull;
      }
    };
    for (const auto& p : particles_) {
      mix(static_cast<std::int64_t>(std::llround(p.pos.x * 1000.0)));
      mix(static_cast<std::int64_t>(std::llround(p.pos.y * 1000.0)));
      mix(static_cast<std::int64_t>(std::llround(p.pos.z * 1000.0)));
    }
    return h;
  }

 private:
  void collide() {
    const float r = settings_.particle_radius;
    for (auto& p : particles_) {
      if (p.pinned || p.inv_mass == 0.0f) continue;
      for (const auto& s : spheres_) {
        const Vec3 d = p.pos - s.center;
        const float dist = d.length();
        const float min_dist = s.radius + r;
        if (dist < min_dist) {
          const Vec3 n = dist > 1e-9f ? d * (1.0f / dist)
                                       : Vec3{0.0f, 1.0f, 0.0f};
          p.pos = s.center + n * min_dist;
        }
      }
      for (const auto& pl : planes_) {
        const float d = pl.normal.dot(p.pos) - pl.offset;
        if (d < r) p.pos = p.pos + pl.normal * (r - d);
      }
      if (has_height_) {
        float h = 0.0f;
        if (height_.height_at(p.pos.x, p.pos.z, h) && p.pos.y < h + r)
          p.pos.y = h + r;
      }
    }
  }

  ClothSettings settings_;
  std::vector<ClothParticle> particles_;
  std::vector<ClothConstraint> constraints_;
  std::vector<SphereCollider> spheres_;
  std::vector<PlaneCollider> planes_;
  HeightCollider height_;
  bool has_height_ = false;
  double time_ = 0.0;
};

// Grid cloth in the plane spanned by right/down axes.
// Pin modes: top row (flag/curtain) or top corners only.
inline Result<ClothRopeSim> make_cloth(
    std::uint32_t nx, std::uint32_t ny, float spacing, Vec3 origin,
    Vec3 right, Vec3 down, bool pin_top_row, ClothSettings settings = {},
    float structural_stiffness = 1.0f, float shear_stiffness = 0.9f,
    float bend_stiffness = 0.5f, float tear_ratio = 0.0f) {
  if (nx < 2 || ny < 2 || !(spacing > 0.0f))
    return make_error(ErrorCode::InvalidArgument,
                      "cloth grid needs nx,ny >= 2 and spacing > 0");
  ClothRopeSim sim(settings);
  auto idx = [&](std::uint32_t x, std::uint32_t y) { return y * nx + x; };
  for (std::uint32_t y = 0; y < ny; ++y)
    for (std::uint32_t x = 0; x < nx; ++x) {
      const bool pin = (y == 0) &&
          (pin_top_row || x == 0 || x == nx - 1);
      sim.add_particle(origin + right * (spacing * x) +
                           down * (spacing * y),
                       pin);
    }
  auto link = [&](std::uint32_t a, std::uint32_t b, float stiff,
                  ConstraintKind kind) -> Status {
    return sim.add_constraint(a, b, stiff, kind, tear_ratio);
  };
  for (std::uint32_t y = 0; y < ny; ++y)
    for (std::uint32_t x = 0; x < nx; ++x) {
      if (x + 1 < nx) {
        if (auto s = link(idx(x, y), idx(x + 1, y), structural_stiffness,
                          ConstraintKind::Structural); !s.ok())
          return s.error();
      }
      if (y + 1 < ny) {
        if (auto s = link(idx(x, y), idx(x, y + 1), structural_stiffness,
                          ConstraintKind::Structural); !s.ok())
          return s.error();
      }
      if (x + 1 < nx && y + 1 < ny) {
        if (auto s = link(idx(x, y), idx(x + 1, y + 1), shear_stiffness,
                          ConstraintKind::Shear); !s.ok())
          return s.error();
        if (auto s = link(idx(x + 1, y), idx(x, y + 1), shear_stiffness,
                          ConstraintKind::Shear); !s.ok())
          return s.error();
      }
      if (x + 2 < nx) {
        if (auto s = link(idx(x, y), idx(x + 2, y), bend_stiffness,
                          ConstraintKind::Bend); !s.ok())
          return s.error();
      }
      if (y + 2 < ny) {
        if (auto s = link(idx(x, y), idx(x, y + 2), bend_stiffness,
                          ConstraintKind::Bend); !s.ok())
          return s.error();
      }
    }
  return sim;
}

// Chain rope from origin along dir; first particle pinned
// when pin_first (pendulum/anchor), bend constraints at
// distance 2 keep it from folding sharply.
inline Result<ClothRopeSim> make_rope(std::uint32_t segments, float spacing,
                                      Vec3 origin, Vec3 dir, bool pin_first,
                                      ClothSettings settings = {},
                                      float stiffness = 1.0f,
                                      float bend_stiffness = 0.3f) {
  if (segments < 1 || !(spacing > 0.0f) || dir.length() <= 0.0f)
    return make_error(ErrorCode::InvalidArgument,
                      "rope needs segments >= 1, spacing > 0, dir != 0");
  ClothRopeSim sim(settings);
  const Vec3 d = dir.normalized();
  for (std::uint32_t i = 0; i <= segments; ++i)
    sim.add_particle(origin + d * (spacing * i), pin_first && i == 0);
  for (std::uint32_t i = 0; i < segments; ++i)
    if (auto s = sim.add_constraint(i, i + 1, stiffness,
                                    ConstraintKind::RopeSegment); !s.ok())
      return s.error();
  if (bend_stiffness > 0.0f)
    for (std::uint32_t i = 0; i + 2 <= segments; ++i)
      if (auto s = sim.add_constraint(i, i + 2, bend_stiffness,
                                      ConstraintKind::Bend); !s.ok())
        return s.error();
  return sim;
}

}  // namespace wf::physics
