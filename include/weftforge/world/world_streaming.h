#pragma once

// Shuttleforge P2 world streaming + HLOD + vegetation
// instancing, CPU reference layer (2026-12-25, UE5
// capability gap list P2 clean-room route: generic
// cell streaming / distance-tier proxies / rule-based
// scatter, no third-party engine code or assets).
//
// Scope honesty: deterministic software/data layer only.
// Existing M4 WorldPartition (500 m async chunks, job
// system, multi-center) is untouched; StreamingPlanner
// below is the synchronous per-frame planning layer it
// lacked: 2x2 km world cells, multi-ring residency,
// hysteresis, distance-priority load/unload queues with
// per-frame budgets, and a validated cell state machine.
// HLOD here is tier selection + merged-batch descriptors
// + a proxy *request* interface; it does not generate
// proxy meshes or impostor art. Vegetation is instance
// data + scatter rules + spatial culling queries; there
// is no GPU instancing, wind shader, or render wiring.
// Real GPU / frame-rate claims: NOT_VERIFIED.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

#include "weftforge/core/math.h"
#include "weftforge/physics/terrain_collision.h"

namespace wf::world {

// ------------------------------------------------------------------
// 1. World partition streaming planner
// ------------------------------------------------------------------

enum class StreamError {
  Ok,
  InvalidConfig,
  OutOfWorld,
  BadTransition,
  NotLoading,
  NotUnloading,
};

inline const char* stream_error_name(StreamError e) {
  switch (e) {
    case StreamError::Ok: return "Ok";
    case StreamError::InvalidConfig: return "InvalidConfig";
    case StreamError::OutOfWorld: return "OutOfWorld";
    case StreamError::BadTransition: return "BadTransition";
    case StreamError::NotLoading: return "NotLoading";
    case StreamError::NotUnloading: return "NotUnloading";
  }
  return "Unknown";
}

struct CellCoord {
  std::int32_t ix = 0;
  std::int32_t iz = 0;
  bool operator==(const CellCoord& o) const {
    return ix == o.ix && iz == o.iz;
  }
  bool operator<(const CellCoord& o) const {
    return iz != o.iz ? iz < o.iz : ix < o.ix;
  }
};

enum class CellState { Unloaded, Loading, Loaded, Unloading };

// Residency ring by distance from the focus point to the
// cell rectangle: Core = full detail, Near = proxy/HLOD
// territory, Far = impostor territory, Outside = not
// resident. Ring radii are independent of the load
// radius so visuals can tier inside the resident set.
enum class Ring { Core, Near, Far, Outside };

struct StreamingConfig {
  float world_min_x = -1000.0f;  // 2x2 km world default
  float world_min_z = -1000.0f;
  float world_size_m = 2000.0f;
  float cell_size_m = 125.0f;  // 16x16 = 256 cells
  float load_radius_m = 500.0f;
  float hysteresis_m = 125.0f;  // unload beyond load+hyst
  float core_radius_m = 250.0f;
  float near_radius_m = 500.0f;
  std::size_t load_budget_per_frame = 4;
  std::size_t unload_budget_per_frame = 4;
  std::size_t max_resident_cells = 0;  // 0 = unbounded
};

struct FramePlan {
  std::vector<CellCoord> started_loads;    // priority order
  std::vector<CellCoord> started_unloads;  // farthest first
  std::vector<CellCoord> cancelled_loads;  // loading, fell out
  std::size_t desired_cells = 0;
  std::size_t resident_cells = 0;  // Loaded after plan
  std::size_t pending_loads = 0;   // desired, budget-deferred
  std::size_t pending_unloads = 0;
};

class StreamingPlanner {
 public:
  explicit StreamingPlanner(StreamingConfig config)
      : config_(config) {
    if (!(config_.world_size_m > 0.0f) ||
        !(config_.cell_size_m > 0.0f) ||
        config_.cell_size_m > config_.world_size_m ||
        !(config_.load_radius_m > 0.0f) ||
        config_.hysteresis_m < 0.0f ||
        !(config_.core_radius_m > 0.0f) ||
        config_.near_radius_m < config_.core_radius_m ||
        config_.load_budget_per_frame == 0 ||
        config_.unload_budget_per_frame == 0) {
      error_ = StreamError::InvalidConfig;
      return;
    }
    cells_per_side_ = static_cast<std::int32_t>(
        std::ceil(config_.world_size_m / config_.cell_size_m));
    states_.assign(
        static_cast<std::size_t>(cells_per_side_) *
            static_cast<std::size_t>(cells_per_side_),
        CellState::Unloaded);
  }

  bool valid() const { return error_ == StreamError::Ok; }
  StreamError error() const { return error_; }
  std::int32_t cells_per_side() const { return cells_per_side_; }
  const StreamingConfig& config() const { return config_; }

  bool in_world(CellCoord c) const {
    return valid() && c.ix >= 0 && c.iz >= 0 &&
           c.ix < cells_per_side_ && c.iz < cells_per_side_;
  }

  std::optional<CellCoord> cell_at(float x, float z) const {
    if (!valid()) return std::nullopt;
    const auto ix = static_cast<std::int32_t>(std::floor(
        (x - config_.world_min_x) / config_.cell_size_m));
    const auto iz = static_cast<std::int32_t>(std::floor(
        (z - config_.world_min_z) / config_.cell_size_m));
    const CellCoord c{ix, iz};
    if (!in_world(c)) return std::nullopt;
    return c;
  }

  // World-space rectangle of a cell: [min, min+cell).
  void cell_rect(CellCoord c, float& min_x, float& min_z,
                 float& max_x, float& max_z) const {
    min_x = config_.world_min_x +
            static_cast<float>(c.ix) * config_.cell_size_m;
    min_z = config_.world_min_z +
            static_cast<float>(c.iz) * config_.cell_size_m;
    max_x = min_x + config_.cell_size_m;
    max_z = min_z + config_.cell_size_m;
  }

  // Distance from point to cell rectangle (0 inside).
  float rect_distance(CellCoord c, float x, float z) const {
    float min_x, min_z, max_x, max_z;
    cell_rect(c, min_x, min_z, max_x, max_z);
    const float dx = std::max({min_x - x, 0.0f, x - max_x});
    const float dz = std::max({min_z - z, 0.0f, z - max_z});
    return std::sqrt(dx * dx + dz * dz);
  }

  Ring ring_of(CellCoord c, float x, float z) const {
    const float d = rect_distance(c, x, z);
    if (d <= config_.core_radius_m) return Ring::Core;
    if (d <= config_.near_radius_m) return Ring::Near;
    if (d <= config_.load_radius_m + config_.hysteresis_m)
      return Ring::Far;
    return Ring::Outside;
  }

  CellState state(CellCoord c) const {
    if (!in_world(c)) return CellState::Unloaded;
    return states_[index(c)];
  }

  std::size_t count_state(CellState s) const {
    return static_cast<std::size_t>(
        std::count(states_.begin(), states_.end(), s));
  }

  // Host completion hooks. Illegal transitions are
  // rejected by name, never silently repaired.
  StreamError complete_load(CellCoord c) {
    if (!in_world(c)) return StreamError::OutOfWorld;
    if (states_[index(c)] != CellState::Loading)
      return StreamError::NotLoading;
    states_[index(c)] = CellState::Loaded;
    return StreamError::Ok;
  }
  StreamError complete_unload(CellCoord c) {
    if (!in_world(c)) return StreamError::OutOfWorld;
    if (states_[index(c)] != CellState::Unloading)
      return StreamError::NotUnloading;
    states_[index(c)] = CellState::Unloaded;
    return StreamError::Ok;
  }
  // Direct transition entry for hosts/tests; only the
  // legal edges of the state machine are accepted.
  StreamError transition(CellCoord c, CellState to) {
    if (!in_world(c)) return StreamError::OutOfWorld;
    const CellState from = states_[index(c)];
    const bool legal =
        (from == CellState::Unloaded && to == CellState::Loading) ||
        (from == CellState::Loading && to == CellState::Loaded) ||
        (from == CellState::Loading && to == CellState::Unloaded) ||
        (from == CellState::Loaded && to == CellState::Unloading) ||
        (from == CellState::Unloading && to == CellState::Unloaded);
    if (!legal) return StreamError::BadTransition;
    states_[index(c)] = to;
    return StreamError::Ok;
  }

  // One frame of planning around focus (x,z). Desired =
  // rect distance <= load_radius. Resident/loading cells
  // are kept until distance > load_radius + hysteresis
  // (anti-thrash band). Loads start nearest-first,
  // unloads farthest-first, each capped by its per-frame
  // budget; the remainder stays queued for later frames
  // (reported as pending). Loading cells that fell
  // beyond the unload radius are cancelled outright.
  // Deterministic: ties break by (iz, ix).
  FramePlan update(float x, float z) {
    FramePlan plan;
    if (!valid()) return plan;
    const float unload_radius =
        config_.load_radius_m + config_.hysteresis_m;
    struct Scored {
      float dist;
      CellCoord coord;
    };
    std::vector<Scored> want_load;
    std::vector<Scored> want_unload;
    for (std::int32_t iz = 0; iz < cells_per_side_; ++iz) {
      for (std::int32_t ix = 0; ix < cells_per_side_; ++ix) {
        const CellCoord c{ix, iz};
        const float d = rect_distance(c, x, z);
        const CellState s = states_[index(c)];
        const bool desired = d <= config_.load_radius_m;
        if (desired) ++plan.desired_cells;
        switch (s) {
          case CellState::Unloaded:
            if (desired) want_load.push_back({d, c});
            break;
          case CellState::Loading:
            if (d > unload_radius) {
              states_[index(c)] = CellState::Unloaded;
              plan.cancelled_loads.push_back(c);
            }
            break;
          case CellState::Loaded:
            if (d > unload_radius) want_unload.push_back({d, c});
            break;
          case CellState::Unloading:
            break;  // host completes; never re-demanded mid-way
        }
      }
    }
    const auto by_dist_asc = [](const Scored& a, const Scored& b) {
      if (a.dist != b.dist) return a.dist < b.dist;
      return a.coord < b.coord;
    };
    std::sort(want_load.begin(), want_load.end(), by_dist_asc);
    std::sort(want_unload.begin(), want_unload.end(),
              [](const Scored& a, const Scored& b) {
                if (a.dist != b.dist) return a.dist > b.dist;
                return a.coord < b.coord;
              });
    std::sort(plan.cancelled_loads.begin(),
              plan.cancelled_loads.end());

    std::size_t resident = count_state(CellState::Loaded) +
                           count_state(CellState::Loading);
    for (const Scored& s : want_load) {
      if (plan.started_loads.size() >=
          config_.load_budget_per_frame)
        break;
      if (config_.max_resident_cells > 0 &&
          resident >= config_.max_resident_cells)
        break;
      states_[index(s.coord)] = CellState::Loading;
      plan.started_loads.push_back(s.coord);
      ++resident;
    }
    plan.pending_loads =
        want_load.size() - plan.started_loads.size();
    for (const Scored& s : want_unload) {
      if (plan.started_unloads.size() >=
          config_.unload_budget_per_frame)
        break;
      states_[index(s.coord)] = CellState::Unloading;
      plan.started_unloads.push_back(s.coord);
    }
    plan.pending_unloads =
        want_unload.size() - plan.started_unloads.size();
    plan.resident_cells = count_state(CellState::Loaded);
    return plan;
  }

  // Convenience for hosts/tests: finish every in-flight
  // load/unload (synchronous reference behaviour).
  void complete_all_in_flight() {
    for (CellState& s : states_) {
      if (s == CellState::Loading) s = CellState::Loaded;
      if (s == CellState::Unloading) s = CellState::Unloaded;
    }
  }

  std::vector<CellCoord> cells_in_state(CellState s) const {
    std::vector<CellCoord> out;
    for (std::int32_t iz = 0; iz < cells_per_side_; ++iz)
      for (std::int32_t ix = 0; ix < cells_per_side_; ++ix) {
        const CellCoord c{ix, iz};
        if (states_[index(c)] == s) out.push_back(c);
      }
    return out;
  }

 private:
  std::size_t index(CellCoord c) const {
    return static_cast<std::size_t>(c.iz) *
               static_cast<std::size_t>(cells_per_side_) +
           static_cast<std::size_t>(c.ix);
  }

  StreamingConfig config_;
  StreamError error_ = StreamError::Ok;
  std::int32_t cells_per_side_ = 0;
  std::vector<CellState> states_;
};

// ------------------------------------------------------------------
// 2. HLOD tier selection + merged batch descriptors
// ------------------------------------------------------------------

enum class HlodTier { Full, Proxy, Impostor, Culled };

struct HlodObject {
  std::uint64_t id = 0;
  Vec3 bounds_min{};
  Vec3 bounds_max{};
  std::uint32_t triangles_full = 0;
  std::uint32_t material_id = 0;
  CellCoord cell{};
};

struct HlodConfig {
  float full_distance_m = 250.0f;      // <= : Full
  float proxy_distance_m = 600.0f;     // <= : Proxy
  float impostor_distance_m = 1500.0f; // <= : Impostor
  float hysteresis_m = 40.0f;
  // Per-object triangle ceilings per tier. Proxy/impostor
  // budgets are descriptors for an offline generator;
  // nothing here builds the simplified mesh.
  std::uint32_t proxy_triangle_budget = 2000;
  std::uint32_t impostor_triangle_budget = 32;
};

// Stateful per-object tier selection with hysteresis:
// downgrading requires crossing threshold + hysteresis,
// upgrading requires crossing threshold - hysteresis, so
// an object sitting on a boundary does not flicker.
class HlodSelector {
 public:
  explicit HlodSelector(HlodConfig config) : config_(config) {}

  bool valid() const {
    return config_.full_distance_m > 0.0f &&
           config_.proxy_distance_m >= config_.full_distance_m &&
           config_.impostor_distance_m >=
               config_.proxy_distance_m &&
           config_.hysteresis_m >= 0.0f;
  }

  // Stateless tier for a distance (initial placement).
  HlodTier tier_at(float distance_m) const {
    if (distance_m <= config_.full_distance_m)
      return HlodTier::Full;
    if (distance_m <= config_.proxy_distance_m)
      return HlodTier::Proxy;
    if (distance_m <= config_.impostor_distance_m)
      return HlodTier::Impostor;
    return HlodTier::Culled;
  }

  // Stateful update for one object; first sight adopts
  // the stateless tier.
  HlodTier update(std::uint64_t object_id, float distance_m) {
    auto it = current_.find(object_id);
    if (it == current_.end()) {
      const HlodTier t = tier_at(distance_m);
      current_[object_id] = t;
      return t;
    }
    HlodTier t = it->second;
    const float h = config_.hysteresis_m;
    // Downgrade step by step past threshold + h.
    if (t == HlodTier::Full &&
        distance_m > config_.full_distance_m + h)
      t = HlodTier::Proxy;
    if (t == HlodTier::Proxy &&
        distance_m > config_.proxy_distance_m + h)
      t = HlodTier::Impostor;
    if (t == HlodTier::Impostor &&
        distance_m > config_.impostor_distance_m + h)
      t = HlodTier::Culled;
    // Upgrade step by step inside threshold - h.
    if (t == HlodTier::Culled &&
        distance_m <= config_.impostor_distance_m - h)
      t = HlodTier::Impostor;
    if (t == HlodTier::Impostor &&
        distance_m <= config_.proxy_distance_m - h)
      t = HlodTier::Proxy;
    if (t == HlodTier::Proxy &&
        distance_m <= config_.full_distance_m - h)
      t = HlodTier::Full;
    it->second = t;
    return t;
  }

  void forget(std::uint64_t object_id) {
    current_.erase(object_id);
  }

  std::uint32_t triangle_budget(const HlodObject& obj,
                                HlodTier tier) const {
    switch (tier) {
      case HlodTier::Full:
        return obj.triangles_full;
      case HlodTier::Proxy:
        return std::min(obj.triangles_full,
                        config_.proxy_triangle_budget);
      case HlodTier::Impostor:
        return std::min(obj.triangles_full,
                        config_.impostor_triangle_budget);
      case HlodTier::Culled:
        return 0;
    }
    return 0;
  }

 private:
  HlodConfig config_;
  std::unordered_map<std::uint64_t, HlodTier> current_;
};

// Data-layer request handed to an offline proxy/impostor
// generator. `generated` stays false until a real
// generator fills atlas_slot / mesh_ref; this layer
// never pretends the art exists.
struct ProxyRequest {
  std::uint64_t object_id = 0;
  HlodTier tier = HlodTier::Proxy;
  std::uint32_t target_triangles = 0;
  Vec3 bounds_min{};
  Vec3 bounds_max{};
  bool generated = false;
  std::int32_t atlas_slot = -1;
};

inline ProxyRequest make_proxy_request(const HlodObject& obj,
                                       HlodTier tier,
                                       const HlodSelector& sel) {
  ProxyRequest r;
  r.object_id = obj.id;
  r.tier = tier;
  r.target_triangles = sel.triangle_budget(obj, tier);
  r.bounds_min = obj.bounds_min;
  r.bounds_max = obj.bounds_max;
  return r;
}

// One merged draw-batch descriptor: objects sharing
// (cell, tier, material) collapse into a single batch
// with summed triangle budget and union bounds.
struct HlodBatch {
  CellCoord cell{};
  HlodTier tier = HlodTier::Full;
  std::uint32_t material_id = 0;
  std::size_t object_count = 0;
  std::uint64_t triangle_budget = 0;
  Vec3 bounds_min{};
  Vec3 bounds_max{};
  std::vector<std::uint64_t> object_ids;  // sorted
};

// Deterministic: input order does not matter; batches
// sort by (cell, tier, material), ids sort ascending.
// Culled objects produce no batch.
inline std::vector<HlodBatch> build_hlod_batches(
    const std::vector<HlodObject>& objects,
    const std::vector<HlodTier>& tiers,
    const HlodSelector& sel) {
  std::vector<HlodBatch> out;
  if (objects.size() != tiers.size()) return out;
  std::vector<std::size_t> order(objects.size());
  for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
  std::sort(order.begin(), order.end(), [&](std::size_t a,
                                            std::size_t b) {
    const HlodObject& oa = objects[a];
    const HlodObject& ob = objects[b];
    if (!(oa.cell == ob.cell)) return oa.cell < ob.cell;
    if (tiers[a] != tiers[b]) return tiers[a] < tiers[b];
    if (oa.material_id != ob.material_id)
      return oa.material_id < ob.material_id;
    return oa.id < ob.id;
  });
  for (const std::size_t i : order) {
    if (tiers[i] == HlodTier::Culled) continue;
    const HlodObject& o = objects[i];
    if (out.empty() || !(out.back().cell == o.cell) ||
        out.back().tier != tiers[i] ||
        out.back().material_id != o.material_id) {
      HlodBatch b;
      b.cell = o.cell;
      b.tier = tiers[i];
      b.material_id = o.material_id;
      b.bounds_min = o.bounds_min;
      b.bounds_max = o.bounds_max;
      out.push_back(std::move(b));
    }
    HlodBatch& b = out.back();
    ++b.object_count;
    b.triangle_budget += sel.triangle_budget(o, tiers[i]);
    b.bounds_min.x = std::min(b.bounds_min.x, o.bounds_min.x);
    b.bounds_min.y = std::min(b.bounds_min.y, o.bounds_min.y);
    b.bounds_min.z = std::min(b.bounds_min.z, o.bounds_min.z);
    b.bounds_max.x = std::max(b.bounds_max.x, o.bounds_max.x);
    b.bounds_max.y = std::max(b.bounds_max.y, o.bounds_max.y);
    b.bounds_max.z = std::max(b.bounds_max.z, o.bounds_max.z);
    b.object_ids.push_back(o.id);
  }
  return out;
}

// ------------------------------------------------------------------
// 3. Vegetation instancing data layer
// ------------------------------------------------------------------

struct VegetationSpecies {
  std::uint32_t id = 0;
  float density_weight = 1.0f;   // relative pick weight
  float min_height_m = -1e9f;    // terrain height band
  float max_height_m = 1e9f;
  float max_slope = 1e9f;        // rise/run ceiling
  std::uint32_t biome_mask = 0xFFFFFFFFu;  // bit per biome
  float scale_min = 0.8f;
  float scale_max = 1.2f;
  float wind_strength = 1.0f;    // per-instance phase scale
  float cull_radius_m = 3.0f;    // frustum sphere radius
};

struct VegetationInstance {
  Vec3 position{};  // y = terrain height (grounded)
  float yaw = 0.0f;
  float scale = 1.0f;
  std::uint32_t species_id = 0;
  float wind_phase = 0.0f;     // [0, 2pi) per-instance
  float wind_strength = 1.0f;
};

struct ScatterConfig {
  std::uint64_t seed = 1;
  float area_min_x = -1000.0f;
  float area_min_z = -1000.0f;
  float area_size_m = 2000.0f;
  // Jittered-grid spacing: one candidate per spacing^2
  // cell, jittered inside it. Density ceiling is
  // 1/spacing^2 per m^2 before mask rejection.
  float spacing_m = 4.0f;
  // Optional masks; empty = accept everywhere.
  // density_mask returns acceptance probability [0,1].
  std::function<float(float x, float z)> density_mask;
  std::function<std::uint8_t(float x, float z)> biome_at;
};

namespace detail {
// splitmix64: small deterministic stream, seed-stable
// across platforms (integer math only).
struct SplitMix64 {
  std::uint64_t state;
  explicit SplitMix64(std::uint64_t seed) : state(seed) {}
  std::uint64_t next() {
    std::uint64_t z = (state += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
  }
  // Uniform [0,1) from the top 24 bits.
  float unit() {
    return static_cast<float>(next() >> 40) *
           (1.0f / 16777216.0f);
  }
};
}  // namespace detail

// Deterministic rule-based scatter grounded on the P3
// heightfield (nullptr terrain = flat y=0, slope 0).
// Same (seed, config, species, terrain) -> identical
// instance list, in identical order. Rejection rules:
// density mask, biome bit, terrain height band, slope
// ceiling; species chosen by density_weight among the
// species eligible at that point.
inline std::vector<VegetationInstance> scatter_vegetation(
    const ScatterConfig& config,
    const std::vector<VegetationSpecies>& species,
    const physics::HeightfieldGrid* terrain) {
  std::vector<VegetationInstance> out;
  if (species.empty() || !(config.spacing_m > 0.0f) ||
      !(config.area_size_m > 0.0f))
    return out;
  const auto cells = static_cast<std::int32_t>(
      std::ceil(config.area_size_m / config.spacing_m));
  detail::SplitMix64 rng(config.seed);
  constexpr float kTwoPi = 6.283185307179586f;
  for (std::int32_t gz = 0; gz < cells; ++gz) {
    for (std::int32_t gx = 0; gx < cells; ++gx) {
      // Draw all randomness unconditionally so rejection
      // of one candidate never shifts later candidates.
      const float jx = rng.unit();
      const float jz = rng.unit();
      const float accept_roll = rng.unit();
      const float pick_roll = rng.unit();
      const float yaw_roll = rng.unit();
      const float scale_roll = rng.unit();
      const float phase_roll = rng.unit();
      const float x = config.area_min_x +
                      (static_cast<float>(gx) + jx) *
                          config.spacing_m;
      const float z = config.area_min_z +
                      (static_cast<float>(gz) + jz) *
                          config.spacing_m;
      if (x > config.area_min_x + config.area_size_m ||
          z > config.area_min_z + config.area_size_m)
        continue;
      if (config.density_mask &&
          accept_roll > config.density_mask(x, z))
        continue;
      float height = 0.0f;
      float slope = 0.0f;
      if (terrain != nullptr) {
        const auto s = terrain->sample(x, z);
        if (!s.has_value()) continue;  // off-terrain: no plant
        height = s->height;
        slope = s->slope;
      }
      const std::uint32_t biome_bit =
          config.biome_at
              ? (1u << (config.biome_at(x, z) & 31u))
              : 0xFFFFFFFFu;
      float weight_sum = 0.0f;
      for (const VegetationSpecies& sp : species) {
        if (sp.density_weight <= 0.0f) continue;
        if ((sp.biome_mask & biome_bit) == 0) continue;
        if (height < sp.min_height_m ||
            height > sp.max_height_m)
          continue;
        if (slope > sp.max_slope) continue;
        weight_sum += sp.density_weight;
      }
      if (weight_sum <= 0.0f) continue;
      float pick = pick_roll * weight_sum;
      const VegetationSpecies* chosen = nullptr;
      for (const VegetationSpecies& sp : species) {
        if (sp.density_weight <= 0.0f) continue;
        if ((sp.biome_mask & biome_bit) == 0) continue;
        if (height < sp.min_height_m ||
            height > sp.max_height_m)
          continue;
        if (slope > sp.max_slope) continue;
        pick -= sp.density_weight;
        if (pick <= 0.0f) {
          chosen = &sp;
          break;
        }
      }
      if (chosen == nullptr) continue;
      VegetationInstance inst;
      inst.position = {x, height, z};
      inst.yaw = yaw_roll * kTwoPi;
      inst.scale = chosen->scale_min +
                   scale_roll *
                       (chosen->scale_max - chosen->scale_min);
      inst.species_id = chosen->id;
      inst.wind_phase = phase_roll * kTwoPi;
      inst.wind_strength = chosen->wind_strength;
      out.push_back(inst);
    }
  }
  return out;
}

// Uniform spatial grid over instances for radius and
// frustum culling queries. Query results are instance
// indices sorted ascending (deterministic), optionally
// grouped into per-species batches for instanced draws.
class VegetationIndex {
 public:
  VegetationIndex(const std::vector<VegetationInstance>& instances,
                  float cell_size_m)
      : instances_(&instances), cell_(cell_size_m) {
    if (!(cell_ > 0.0f)) cell_ = 16.0f;
    for (std::size_t i = 0; i < instances.size(); ++i) {
      const auto key = key_of(instances[i].position.x,
                              instances[i].position.z);
      grid_[key].push_back(static_cast<std::uint32_t>(i));
    }
  }

  std::size_t size() const { return instances_->size(); }

  std::vector<std::uint32_t> query_radius(float x, float z,
                                          float radius_m) const {
    std::vector<std::uint32_t> out;
    if (!(radius_m >= 0.0f)) return out;
    const float r2 = radius_m * radius_m;
    for_each_cell(x - radius_m, z - radius_m, x + radius_m,
                  z + radius_m, [&](std::uint32_t i) {
                    const Vec3& p = (*instances_)[i].position;
                    const float dx = p.x - x;
                    const float dz = p.z - z;
                    if (dx * dx + dz * dz <= r2) out.push_back(i);
                  });
    std::sort(out.begin(), out.end());
    return out;
  }

  // Frustum as 6 planes (a,b,c,d), inside when
  // a*x+b*y+c*z+d >= -sphere_radius. Sphere radius comes
  // from the species cull radius scaled per instance;
  // species lookup by id, unknown species use 3 m.
  std::vector<std::uint32_t> query_frustum(
      const std::array<std::array<float, 4>, 6>& planes,
      const std::vector<VegetationSpecies>& species) const {
    std::unordered_map<std::uint32_t, float> radius_of;
    for (const VegetationSpecies& sp : species)
      radius_of[sp.id] = sp.cull_radius_m;
    std::vector<std::uint32_t> out;
    for (std::size_t i = 0; i < instances_->size(); ++i) {
      const VegetationInstance& inst = (*instances_)[i];
      const auto it = radius_of.find(inst.species_id);
      const float r =
          (it == radius_of.end() ? 3.0f : it->second) *
          inst.scale;
      bool inside = true;
      for (const auto& pl : planes) {
        const float d = pl[0] * inst.position.x +
                        pl[1] * inst.position.y +
                        pl[2] * inst.position.z + pl[3];
        if (d < -r) {
          inside = false;
          break;
        }
      }
      if (inside) out.push_back(static_cast<std::uint32_t>(i));
    }
    return out;  // already ascending
  }

  struct SpeciesBatch {
    std::uint32_t species_id = 0;
    std::vector<std::uint32_t> indices;  // ascending
  };

  // Group a query result into per-species batches,
  // batches sorted by species id.
  std::vector<SpeciesBatch> batch_by_species(
      const std::vector<std::uint32_t>& indices) const {
    std::vector<SpeciesBatch> out;
    std::vector<std::uint32_t> sorted = indices;
    std::sort(sorted.begin(), sorted.end(),
              [&](std::uint32_t a, std::uint32_t b) {
                const auto sa = (*instances_)[a].species_id;
                const auto sb = (*instances_)[b].species_id;
                return sa != sb ? sa < sb : a < b;
              });
    for (const std::uint32_t i : sorted) {
      const std::uint32_t sid = (*instances_)[i].species_id;
      if (out.empty() || out.back().species_id != sid)
        out.push_back({sid, {}});
      out.back().indices.push_back(i);
    }
    return out;
  }

 private:
  std::int64_t key_of(float x, float z) const {
    const auto gx =
        static_cast<std::int64_t>(std::floor(x / cell_));
    const auto gz =
        static_cast<std::int64_t>(std::floor(z / cell_));
    return (gx << 32) ^ (gz & 0xFFFFFFFFll);
  }
  template <typename Fn>
  void for_each_cell(float min_x, float min_z, float max_x,
                     float max_z, Fn&& fn) const {
    const auto gx0 =
        static_cast<std::int64_t>(std::floor(min_x / cell_));
    const auto gx1 =
        static_cast<std::int64_t>(std::floor(max_x / cell_));
    const auto gz0 =
        static_cast<std::int64_t>(std::floor(min_z / cell_));
    const auto gz1 =
        static_cast<std::int64_t>(std::floor(max_z / cell_));
    for (std::int64_t gz = gz0; gz <= gz1; ++gz) {
      for (std::int64_t gx = gx0; gx <= gx1; ++gx) {
        const std::int64_t key =
            (gx << 32) ^ (gz & 0xFFFFFFFFll);
        const auto it = grid_.find(key);
        if (it == grid_.end()) continue;
        for (const std::uint32_t i : it->second) fn(i);
      }
    }
  }

  const std::vector<VegetationInstance>* instances_;
  float cell_;
  std::unordered_map<std::int64_t,
                     std::vector<std::uint32_t>>
      grid_;
};

}  // namespace wf::world
