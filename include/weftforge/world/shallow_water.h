#pragma once

// Shuttleforge shallow-water data layer (2026-12-25,
// clean-room; rivers/ponds/wading for natural scenes).
//
// Scope honesty: diffusive-wave simplification on a
// heightfield grid -- pairwise flux proportional to
// water-surface height difference, antisymmetric
// transfers, so volume is conserved exactly apart from
// accounted sources/sinks. No momentum/inertia term, no
// waves, no spray, no GPU, not wired into rendering or
// the rigid-body solver. Buoyancy/wading are query
// interfaces for physics/character/audio to consume,
// not a swimming system. Fixed-step deterministic:
// same inputs -> bitwise identical depths.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <optional>
#include <vector>

#include "weftforge/physics/terrain_collision.h"

namespace wf::world {

enum class WaterError : std::uint8_t {
  None,
  InvalidConfig,
  InvalidDt,
  InvalidRate,
  InvalidSource,
};

struct WaterSource {
  std::int32_t ix = 0, iz = 0;
  float rate_m3_s = 0.0f;  // constant inflow (river head)
};

struct WaterAccounting {
  double initial_volume_m3 = 0.0;
  double rain_in_m3 = 0.0;
  double spring_in_m3 = 0.0;
  double evaporation_out_m3 = 0.0;
  double boundary_out_m3 = 0.0;
  // volume_now - (initial + in - out); ~0 by construction.
  double balance_residual_m3 = 0.0;
};

struct WadingSample {
  float depth_m = 0.0f;
  float flow_speed_ms = 0.0f;
  float drag_factor = 0.0f;  // 0 dry .. 1 deep/fast
  bool passable = true;      // depth below wading limit
};

struct BuoyancySample {
  float depth_m = 0.0f;
  float submerged_fraction = 0.0f;
  // Upward acceleration for a body of the given mean
  // density ratio (body/water); >g means it floats up.
  float buoyancy_accel_ms2 = 0.0f;
};

class ShallowWater {
 public:
  // bed: nx*nz bed heights, row-major (z rows), sample
  // (ix,iz) at origin + (ix*cell, bed, iz*cell) -- same
  // convention as physics::HeightfieldGrid.
  ShallowWater(float origin_x, float origin_z, float cell_size,
               std::int32_t nx, std::int32_t nz,
               std::vector<float> bed, bool open_boundary = false)
      : origin_x_(origin_x),
        origin_z_(origin_z),
        cell_(cell_size),
        nx_(nx),
        nz_(nz),
        bed_(std::move(bed)),
        open_boundary_(open_boundary) {
    if (valid()) {
      depth_.assign(bed_.size(), 0.0f);
      flow_x_.assign(bed_.size(), 0.0f);
      flow_z_.assign(bed_.size(), 0.0f);
    }
  }

  static ShallowWater from_heightfield(
      const physics::HeightfieldGrid& ground,
      bool open_boundary = false) {
    return ShallowWater(ground.origin().x, ground.origin().z,
                        ground.cell_size(), ground.nx(),
                        ground.nz(), ground.heights(),
                        open_boundary);
  }

  bool valid() const {
    if (!(cell_ > 0.0f) || nx_ < 2 || nz_ < 2) return false;
    if (bed_.size() != static_cast<std::size_t>(nx_) *
                           static_cast<std::size_t>(nz_))
      return false;
    for (float h : bed_)
      if (!std::isfinite(h)) return false;
    return true;
  }

  std::int32_t nx() const { return nx_; }
  std::int32_t nz() const { return nz_; }
  float cell_size() const { return cell_; }
  std::uint64_t step_count() const { return steps_; }

  WaterError add_source(WaterSource s) {
    if (!valid()) return WaterError::InvalidConfig;
    if (s.ix < 0 || s.iz < 0 || s.ix >= nx_ || s.iz >= nz_ ||
        !std::isfinite(s.rate_m3_s) || s.rate_m3_s < 0.0f)
      return WaterError::InvalidSource;
    sources_.push_back(s);
    return WaterError::None;
  }

  // Direct depth edit (level setup / tests). Accounted
  // as initial volume so the balance stays meaningful.
  WaterError set_depth(std::int32_t ix, std::int32_t iz,
                       float depth_m) {
    if (!valid()) return WaterError::InvalidConfig;
    if (ix < 0 || iz < 0 || ix >= nx_ || iz >= nz_ ||
        !std::isfinite(depth_m) || depth_m < 0.0f)
      return WaterError::InvalidSource;
    float& d = depth_[idx(ix, iz)];
    accounting_.initial_volume_m3 +=
        (depth_m - d) * cell_ * cell_;
    d = depth_m;
    return WaterError::None;
  }

  float depth_at_index(std::int32_t ix, std::int32_t iz) const {
    ix = std::clamp(ix, 0, nx_ - 1);
    iz = std::clamp(iz, 0, nz_ - 1);
    return depth_[idx(ix, iz)];
  }
  float surface_at_index(std::int32_t ix,
                         std::int32_t iz) const {
    ix = std::clamp(ix, 0, nx_ - 1);
    iz = std::clamp(iz, 0, nz_ - 1);
    return bed_[idx(ix, iz)] + depth_[idx(ix, iz)];
  }

  double total_volume_m3() const {
    double v = 0.0;
    for (float d : depth_) v += d;
    return v * cell_ * cell_;
  }
  float max_depth_m() const {
    float m = 0.0f;
    for (float d : depth_) m = std::max(m, d);
    return m;
  }

  WaterAccounting accounting() const {
    WaterAccounting a = accounting_;
    a.balance_residual_m3 =
        total_volume_m3() -
        (a.initial_volume_m3 + a.rain_in_m3 + a.spring_in_m3 -
         a.evaporation_out_m3 - a.boundary_out_m3);
    return a;
  }

  // Advance fixed dt. Rain/evaporation in mm/h water
  // equivalent (weather precip feeds rain directly).
  // Internally substeps for stability; deterministic.
  WaterError step(float dt_s, float rain_mm_h = 0.0f,
                  float evaporation_mm_h = 0.0f) {
    if (!valid()) return WaterError::InvalidConfig;
    if (!std::isfinite(dt_s) || dt_s <= 0.0f)
      return WaterError::InvalidDt;
    if (!std::isfinite(rain_mm_h) || rain_mm_h < 0.0f ||
        !std::isfinite(evaporation_mm_h) ||
        evaporation_mm_h < 0.0f)
      return WaterError::InvalidRate;
    constexpr float kMaxSubDt = 0.05f;
    int sub = std::max(
        1, static_cast<int>(std::ceil(dt_s / kMaxSubDt)));
    sub = std::min(sub, 400);
    float h = dt_s / static_cast<float>(sub);
    for (int i = 0; i < sub; ++i)
      substep(h, rain_mm_h, evaporation_mm_h);
    ++steps_;
    return WaterError::None;
  }

  // Bilinear queries; nullopt outside the grid (never
  // silently fake dry/wet ground off-grid).
  std::optional<float> depth_at(float x, float z) const {
    return bilinear(depth_, x, z);
  }
  std::optional<float> surface_at(float x, float z) const {
    auto d = depth_at(x, z);
    if (!d) return std::nullopt;
    auto b = bilinear(bed_, x, z);
    return *b + *d;
  }
  // Mean flow velocity (m/s) from last substep fluxes.
  std::optional<Vec3> flow_velocity(float x,
                                             float z) const {
    auto fx = bilinear(flow_x_, x, z);
    auto fz = bilinear(flow_z_, x, z);
    auto d = depth_at(x, z);
    if (!fx || !fz || !d) return std::nullopt;
    float denom = cell_ * std::max(*d, 0.02f);
    float vx = std::clamp(*fx / denom, -10.0f, 10.0f);
    float vz = std::clamp(*fz / denom, -10.0f, 10.0f);
    if (*d <= 0.001f) vx = vz = 0.0f;
    return Vec3{vx, 0.0f, vz};
  }

  std::optional<WadingSample> wading_at(float x, float z) const {
    auto d = depth_at(x, z);
    auto v = flow_velocity(x, z);
    if (!d || !v) return std::nullopt;
    WadingSample s;
    s.depth_m = *d;
    s.flow_speed_ms = std::sqrt(v->x * v->x + v->z * v->z);
    s.drag_factor = std::clamp(
        *d / 0.8f * 0.7f + s.flow_speed_ms / 3.0f * 0.3f,
        0.0f, 1.0f);
    s.passable = *d < 1.2f;
    return s;
  }

  std::optional<BuoyancySample> buoyancy_at(
      float x, float z, float body_height_m,
      float density_ratio = 0.6f) const {
    auto d = depth_at(x, z);
    if (!d || !(body_height_m > 0.0f) ||
        !(density_ratio > 0.0f))
      return std::nullopt;
    BuoyancySample s;
    s.depth_m = *d;
    s.submerged_fraction =
        std::clamp(*d / body_height_m, 0.0f, 1.0f);
    s.buoyancy_accel_ms2 =
        s.submerged_fraction * 9.81f / density_ratio;
    return s;
  }

  std::uint64_t state_hash() const {
    std::uint64_t h = 1469598103934665603ull;
    auto mix = [&h](std::uint64_t v) {
      h ^= v;
      h *= 1099511628211ull;
    };
    mix(steps_);
    for (float d : depth_) {
      std::uint32_t bits;
      std::memcpy(&bits, &d, sizeof(bits));
      mix(bits);
    }
    return h;
  }

 private:
  std::size_t idx(std::int32_t ix, std::int32_t iz) const {
    return static_cast<std::size_t>(iz) * nx_ + ix;
  }

  std::optional<float> bilinear(const std::vector<float>& g,
                                float x, float z) const {
    if (!valid()) return std::nullopt;
    float fx = (x - origin_x_) / cell_;
    float fz = (z - origin_z_) / cell_;
    if (fx < 0.0f || fz < 0.0f || fx > nx_ - 1 || fz > nz_ - 1)
      return std::nullopt;
    auto ix = std::min(static_cast<std::int32_t>(fx), nx_ - 2);
    auto iz = std::min(static_cast<std::int32_t>(fz), nz_ - 2);
    float tx = fx - ix, tz = fz - iz;
    float a = g[idx(ix, iz)], b = g[idx(ix + 1, iz)];
    float c = g[idx(ix, iz + 1)], d = g[idx(ix + 1, iz + 1)];
    return (a * (1 - tx) + b * tx) * (1 - tz) +
           (c * (1 - tx) + d * tx) * tz;
  }

  void substep(float dt, float rain_mm_h, float evap_mm_h) {
    const float area = cell_ * cell_;
    // Sources/sinks first, exactly accounted.
    if (rain_mm_h > 0.0f) {
      float add = rain_mm_h * 0.001f * dt / 3600.0f;
      for (float& d : depth_) d += add;
      accounting_.rain_in_m3 +=
          static_cast<double>(add) * area * depth_.size();
    }
    if (evap_mm_h > 0.0f) {
      float want = evap_mm_h * 0.001f * dt / 3600.0f;
      double removed = 0.0;
      for (float& d : depth_) {
        float take = std::min(d, want);
        d -= take;
        removed += take;
      }
      accounting_.evaporation_out_m3 += removed * area;
    }
    for (const auto& s : sources_) {
      double vol = static_cast<double>(s.rate_m3_s) * dt;
      depth_[idx(s.ix, s.iz)] +=
          static_cast<float>(vol / area);
      accounting_.spring_in_m3 += vol;
    }

    // Pairwise diffusive flux, each pair once, transfer
    // applied antisymmetrically -> exact conservation.
    std::vector<float> delta(depth_.size(), 0.0f);
    std::fill(flow_x_.begin(), flow_x_.end(), 0.0f);
    std::fill(flow_z_.begin(), flow_z_.end(), 0.0f);
    const float conductance = 2.0f * cell_;  // m2/s per m dh
    auto transfer = [&](std::int32_t ax, std::int32_t az,
                        std::int32_t bx, std::int32_t bz,
                        bool x_axis) {
      std::size_t ia = idx(ax, az), ib = idx(bx, bz);
      float surf_a = bed_[ia] + depth_[ia];
      float surf_b = bed_[ib] + depth_[ib];
      float dh = surf_a - surf_b;
      if (dh == 0.0f) return;
      // Volume a->b this substep; clamp to half the
      // equalization volume and to what the donor has.
      float vol = conductance * dh * dt;
      float max_vol = 0.5f * std::fabs(dh) * area;
      vol = std::clamp(vol, -max_vol, max_vol);
      float donor_depth = vol > 0.0f ? depth_[ia] : depth_[ib];
      float donor_cap = donor_depth * area * 0.45f;
      vol = std::clamp(vol, -donor_cap, donor_cap);
      if (vol == 0.0f) return;
      delta[ia] -= vol / area;
      delta[ib] += vol / area;
      float q = vol / dt;  // m3/s, signed a->b
      if (x_axis) {
        flow_x_[ia] += q;
        flow_x_[ib] += q;
      } else {
        flow_z_[ia] += q;
        flow_z_[ib] += q;
      }
    };
    for (std::int32_t iz = 0; iz < nz_; ++iz)
      for (std::int32_t ix = 0; ix < nx_; ++ix) {
        if (ix + 1 < nx_) transfer(ix, iz, ix + 1, iz, true);
        if (iz + 1 < nz_) transfer(ix, iz, ix, iz + 1, false);
      }
    for (std::size_t i = 0; i < depth_.size(); ++i) {
      depth_[i] += delta[i];
      // Donor caps keep this >= 0 up to float dust.
      if (depth_[i] < 0.0f && depth_[i] > -1e-6f)
        depth_[i] = 0.0f;
    }

    if (open_boundary_) {
      double out = 0.0;
      auto drain = [&](std::int32_t ix, std::int32_t iz) {
        std::size_t i = idx(ix, iz);
        // Edge drains toward outside at bed level.
        float vol = std::min(depth_[i] * area * 0.45f,
                             conductance * depth_[i] * dt);
        if (vol <= 0.0f) return;
        depth_[i] -= vol / area;
        out += vol;
      };
      for (std::int32_t ix = 0; ix < nx_; ++ix) {
        drain(ix, 0);
        drain(ix, nz_ - 1);
      }
      for (std::int32_t iz = 1; iz + 1 < nz_; ++iz) {
        drain(0, iz);
        drain(nx_ - 1, iz);
      }
      accounting_.boundary_out_m3 += out;
    }
  }

  float origin_x_, origin_z_, cell_;
  std::int32_t nx_, nz_;
  std::vector<float> bed_, depth_, flow_x_, flow_z_;
  std::vector<WaterSource> sources_;
  bool open_boundary_;
  WaterAccounting accounting_;
  std::uint64_t steps_ = 0;
};

}  // namespace wf::world
