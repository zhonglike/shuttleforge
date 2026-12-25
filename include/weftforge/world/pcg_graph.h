#pragma once

// Shuttleforge PCG procedural-generation graph, CPU data
// layer (2026-12-25, UE5 capability gap clean-room route:
// generic node-graph scatter/filter/transform concept, no
// third-party engine code or assets).
//
// Scope honesty: deterministic point-set generation only.
// Nodes produce/transform PcgPoint sets (and path
// polylines); output converts to P2 VegetationInstance
// data and buckets by streaming cell. There is no editor
// graph UI, no mesh spawning, no GPU compute, and no
// runtime regeneration wiring. Real GPU NOT_VERIFIED.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <utility>
#include <vector>

#include "weftforge/world/world_streaming.h"

namespace wf::world {

enum class PcgError {
  Ok,
  UnknownNode,
  DuplicateNode,
  SlotOccupied,
  SlotOutOfRange,
  TypeMismatch,
  Cycle,
  MissingInput,
  InvalidParam,
  NoOutput,
  DuplicateOutput,
};

inline const char* pcg_error_name(PcgError e) {
  switch (e) {
    case PcgError::Ok: return "Ok";
    case PcgError::UnknownNode: return "UnknownNode";
    case PcgError::DuplicateNode: return "DuplicateNode";
    case PcgError::SlotOccupied: return "SlotOccupied";
    case PcgError::SlotOutOfRange: return "SlotOutOfRange";
    case PcgError::TypeMismatch: return "TypeMismatch";
    case PcgError::Cycle: return "Cycle";
    case PcgError::MissingInput: return "MissingInput";
    case PcgError::InvalidParam: return "InvalidParam";
    case PcgError::NoOutput: return "NoOutput";
    case PcgError::DuplicateOutput: return "DuplicateOutput";
  }
  return "Unknown";
}

struct PcgPoint {
  Vec3 position{};
  Vec3 normal{0.0f, 1.0f, 0.0f};
  float yaw = 0.0f;
  float scale = 1.0f;
  std::uint32_t species_id = 0;
  // Attributes filled by nodes; -1 = not yet computed.
  float density = -1.0f;    // value-noise density [0,1]
  float slope = -1.0f;      // rise/run from TerrainSample
  float height = 0.0f;      // terrain height (valid if sampled)
  float dist_path = -1.0f;  // metres to path polyline
  bool terrain_sampled = false;
  std::uint64_t seed = 0;  // per-point deterministic stream key
};

struct PcgPath {
  std::vector<Vec3> points;     // polyline vertices (XZ used)
  std::vector<float> tangents;  // yaw per vertex
};

enum class PcgPortType { Points, Path, None };

enum class PcgNodeKind {
  Scatter,        // -> Points (jittered grid in rect)
  PathSpline,     // -> Path (Catmull-Rom through controls)
  PointsFromPath, // Path -> Points (resampled by spacing)
  TerrainSample,  // Points -> Points (ground/slope/height)
  Filter,         // Points [+ Path] -> Points
  Transform,      // Points -> Points
  Merge,          // Points + Points -> Points
  Output,         // Points -> graph result
};

struct PcgNodeParams {
  // Scatter
  float area_min_x = -100.0f, area_min_z = -100.0f;
  float area_size_x = 200.0f, area_size_z = 200.0f;
  float spacing_m = 4.0f;
  std::uint32_t species_id = 0;
  float scale_min = 0.8f, scale_max = 1.2f;
  float density_frequency = 0.01f;  // value-noise cells / m
  // PathSpline / PointsFromPath
  std::vector<Vec3> control_points;
  float path_spacing_m = 2.0f;
  float lateral_jitter_m = 0.0f;
  // TerrainSample
  bool drop_off_terrain = true;
  // Filter (sentinel <0 / huge = rule disabled)
  float min_density = -1.0f;
  float max_slope = 1e9f;
  float min_height = -1e9f, max_height = 1e9f;
  float min_dist_path = -1.0f, max_dist_path = 1e9f;
  float keep_probability = 1.0f;
  // Transform
  Vec3 translate{};
  float yaw_offset = 0.0f;
  float yaw_jitter = 0.0f;  // radians, +/- uniform
  float scale_factor = 1.0f;
  float scale_jitter = 0.0f;  // fraction, +/- uniform
};

struct PcgNode {
  std::uint32_t id = 0;
  PcgNodeKind kind = PcgNodeKind::Scatter;
  PcgNodeParams params;
  // Input node ids by slot; 0 = unconnected. Slot types:
  // Filter: [Points, Path?]; Merge: [Points, Points];
  // PointsFromPath: [Path]; others single [Points].
  std::vector<std::uint32_t> inputs;
};

inline PcgPortType pcg_output_type(PcgNodeKind k) {
  switch (k) {
    case PcgNodeKind::PathSpline: return PcgPortType::Path;
    case PcgNodeKind::Output: return PcgPortType::None;
    default: return PcgPortType::Points;
  }
}
inline std::vector<PcgPortType> pcg_input_types(PcgNodeKind k) {
  switch (k) {
    case PcgNodeKind::Scatter:
    case PcgNodeKind::PathSpline: return {};
    case PcgNodeKind::PointsFromPath: return {PcgPortType::Path};
    case PcgNodeKind::Filter:
      return {PcgPortType::Points, PcgPortType::Path};
    case PcgNodeKind::Merge:
      return {PcgPortType::Points, PcgPortType::Points};
    default: return {PcgPortType::Points};
  }
}
inline bool pcg_input_required(PcgNodeKind k, std::size_t slot) {
  // Filter's path input is optional unless a distance rule
  // is set; that cross-check happens in validate().
  if (k == PcgNodeKind::Filter && slot == 1) return false;
  return true;
}

namespace pcg_detail {
inline std::uint64_t mix64(std::uint64_t z) {
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
  z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
  return z ^ (z >> 31);
}
struct Rng {
  std::uint64_t s;
  explicit Rng(std::uint64_t seed) : s(seed) {}
  std::uint64_t next() {
    s += 0x9E3779B97F4A7C15ull;
    return mix64(s);
  }
  float unit() {
    return static_cast<float>(next() >> 40) * (1.0f / 16777216.0f);
  }
};
// Deterministic value noise in [0,1], smoothstep interp.
inline float lattice(std::int64_t ix, std::int64_t iz,
                     std::uint64_t seed) {
  const std::uint64_t h = mix64(
      seed ^ (static_cast<std::uint64_t>(ix) * 0x9E3779B97F4A7C15ull) ^
      (static_cast<std::uint64_t>(iz) * 0xC2B2AE3D27D4EB4Full));
  return static_cast<float>(h >> 40) * (1.0f / 16777216.0f);
}
inline float value_noise(float x, float z, float freq,
                         std::uint64_t seed) {
  const float fx = x * freq, fz = z * freq;
  const auto ix = static_cast<std::int64_t>(std::floor(fx));
  const auto iz = static_cast<std::int64_t>(std::floor(fz));
  float tx = fx - static_cast<float>(ix);
  float tz = fz - static_cast<float>(iz);
  tx = tx * tx * (3.0f - 2.0f * tx);
  tz = tz * tz * (3.0f - 2.0f * tz);
  const float a = lattice(ix, iz, seed), b = lattice(ix + 1, iz, seed);
  const float c = lattice(ix, iz + 1, seed),
              d = lattice(ix + 1, iz + 1, seed);
  return (a + (b - a) * tx) * (1.0f - tz) +
         (c + (d - c) * tx) * tz;
}
inline float dist_point_segment_xz(Vec3 p, Vec3 a, Vec3 b) {
  const float abx = b.x - a.x, abz = b.z - a.z;
  const float len2 = abx * abx + abz * abz;
  float t = 0.0f;
  if (len2 > 0.0f)
    t = std::clamp(((p.x - a.x) * abx + (p.z - a.z) * abz) / len2,
                   0.0f, 1.0f);
  const float dx = p.x - (a.x + abx * t);
  const float dz = p.z - (a.z + abz * t);
  return std::sqrt(dx * dx + dz * dz);
}
inline float dist_to_path(Vec3 p, const PcgPath& path) {
  if (path.points.empty()) return -1.0f;
  if (path.points.size() == 1)
    return dist_point_segment_xz(p, path.points[0], path.points[0]);
  float best = 1e30f;
  for (std::size_t i = 0; i + 1 < path.points.size(); ++i)
    best = std::min(
        best, dist_point_segment_xz(p, path.points[i],
                                    path.points[i + 1]));
  return best;
}
}  // namespace pcg_detail

class PcgGraph {
 public:
  explicit PcgGraph(std::uint64_t seed = 1) : seed_(seed) {}

  PcgError add_node(PcgNode node) {
    if (node.id == 0) return PcgError::InvalidParam;
    if (nodes_.count(node.id)) return PcgError::DuplicateNode;
    if (node.kind == PcgNodeKind::Output) {
      if (output_id_ != 0) return PcgError::DuplicateOutput;
      output_id_ = node.id;
    }
    node.inputs.assign(pcg_input_types(node.kind).size(), 0);
    nodes_.emplace(node.id, std::move(node));
    return PcgError::Ok;
  }

  PcgError connect(std::uint32_t from, std::uint32_t to,
                   std::size_t slot) {
    auto fit = nodes_.find(from), tit = nodes_.find(to);
    if (fit == nodes_.end() || tit == nodes_.end())
      return PcgError::UnknownNode;
    const auto types = pcg_input_types(tit->second.kind);
    if (slot >= types.size()) return PcgError::SlotOutOfRange;
    if (pcg_output_type(fit->second.kind) != types[slot])
      return PcgError::TypeMismatch;
    if (tit->second.inputs[slot] != 0)
      return PcgError::SlotOccupied;
    tit->second.inputs[slot] = from;
    return PcgError::Ok;
  }

  PcgError validate() const {
    if (output_id_ == 0) return PcgError::NoOutput;
    for (const auto& [id, node] : nodes_) {
      const PcgNodeParams& p = node.params;
      switch (node.kind) {
        case PcgNodeKind::Scatter:
          if (!(p.spacing_m > 0.0f) || !(p.area_size_x > 0.0f) ||
              !(p.area_size_z > 0.0f) || p.scale_min <= 0.0f ||
              p.scale_max < p.scale_min ||
              !(p.density_frequency > 0.0f))
            return PcgError::InvalidParam;
          break;
        case PcgNodeKind::PathSpline:
          if (p.control_points.size() < 2 ||
              !(p.path_spacing_m > 0.0f))
            return PcgError::InvalidParam;
          break;
        case PcgNodeKind::PointsFromPath:
          if (!(p.path_spacing_m > 0.0f) ||
              p.lateral_jitter_m < 0.0f)
            return PcgError::InvalidParam;
          break;
        case PcgNodeKind::Filter:
          if (p.keep_probability < 0.0f ||
              p.keep_probability > 1.0f ||
              p.min_height > p.max_height ||
              (p.min_dist_path >= 0.0f &&
               p.max_dist_path < p.min_dist_path))
            return PcgError::InvalidParam;
          if ((p.min_dist_path >= 0.0f ||
               p.max_dist_path < 1e8f) &&
              node.inputs[1] == 0)
            return PcgError::MissingInput;
          break;
        case PcgNodeKind::Transform:
          if (!(p.scale_factor > 0.0f) || p.scale_jitter < 0.0f ||
              p.scale_jitter >= 1.0f || p.yaw_jitter < 0.0f)
            return PcgError::InvalidParam;
          break;
        default: break;
      }
      for (std::size_t s = 0; s < node.inputs.size(); ++s) {
        if (node.inputs[s] == 0 &&
            pcg_input_required(node.kind, s))
          return PcgError::MissingInput;
        if (node.inputs[s] != 0 && !nodes_.count(node.inputs[s]))
          return PcgError::UnknownNode;
      }
      (void)id;
    }
    // Cycle check (Kahn) over all nodes.
    std::map<std::uint32_t, int> indeg;
    for (const auto& [id, node] : nodes_) {
      int d = 0;
      for (auto in : node.inputs)
        if (in != 0) ++d;
      indeg[id] = d;
    }
    std::vector<std::uint32_t> ready;
    for (const auto& [id, d] : indeg)
      if (d == 0) ready.push_back(id);
    std::size_t done = 0;
    while (!ready.empty()) {
      const auto cur = ready.back();
      ready.pop_back();
      ++done;
      for (const auto& [id, node] : nodes_)
        for (auto in : node.inputs)
          if (in == cur && --indeg[id] == 0) ready.push_back(id);
    }
    if (done != nodes_.size()) return PcgError::Cycle;
    return PcgError::Ok;
  }

  struct Result {
    PcgError error = PcgError::Ok;
    std::vector<PcgPoint> points;
  };

  // terrain may be nullptr (TerrainSample then keeps points
  // ungrounded unless drop_off_terrain, matching scatter
  // semantics of "no terrain = flat, but say so").
  Result evaluate(const physics::HeightfieldGrid* terrain) const {
    if (const PcgError e = validate(); e != PcgError::Ok)
      return {e, {}};
    std::map<std::uint32_t, std::vector<PcgPoint>> pts;
    std::map<std::uint32_t, PcgPath> paths;
    for (const std::uint32_t id : topo_order()) {
      const PcgNode& node = nodes_.at(id);
      const PcgNodeParams& p = node.params;
      pcg_detail::Rng rng(pcg_detail::mix64(
          seed_ ^ (static_cast<std::uint64_t>(id) *
                   0x9E3779B97F4A7C15ull)));
      switch (node.kind) {
        case PcgNodeKind::Scatter: {
          std::vector<PcgPoint> out;
          const auto nx = static_cast<std::int32_t>(
              std::ceil(p.area_size_x / p.spacing_m));
          const auto nz = static_cast<std::int32_t>(
              std::ceil(p.area_size_z / p.spacing_m));
          for (std::int32_t gz = 0; gz < nz; ++gz)
            for (std::int32_t gx = 0; gx < nx; ++gx) {
              // Draw unconditionally: rejection never shifts
              // later candidates.
              const float jx = rng.unit(), jz = rng.unit();
              const float yaw_r = rng.unit(), scale_r = rng.unit();
              const std::uint64_t pseed = rng.next();
              const float x = p.area_min_x +
                  (static_cast<float>(gx) + jx) * p.spacing_m;
              const float z = p.area_min_z +
                  (static_cast<float>(gz) + jz) * p.spacing_m;
              if (x > p.area_min_x + p.area_size_x ||
                  z > p.area_min_z + p.area_size_z)
                continue;
              PcgPoint pt;
              pt.position = {x, 0.0f, z};
              pt.yaw = yaw_r * 6.283185307179586f;
              pt.scale = p.scale_min +
                         scale_r * (p.scale_max - p.scale_min);
              pt.species_id = p.species_id;
              pt.density = pcg_detail::value_noise(
                  x, z, p.density_frequency,
                  pcg_detail::mix64(seed_ ^ id));
              pt.seed = pseed;
              out.push_back(pt);
            }
          pts[id] = std::move(out);
          break;
        }
        case PcgNodeKind::PathSpline: {
          paths[id] = sample_spline(p);
          break;
        }
        case PcgNodeKind::PointsFromPath: {
          const PcgPath& path = paths.at(node.inputs[0]);
          std::vector<PcgPoint> out;
          float carry = 0.0f;  // distance since last emit
          for (std::size_t i = 0; i < path.points.size(); ++i) {
            const float lat = (rng.unit() * 2.0f - 1.0f) *
                              p.lateral_jitter_m;
            const float yaw_r = rng.unit();
            const std::uint64_t pseed = rng.next();
            if (i > 0) {
              const Vec3 d = path.points[i] - path.points[i - 1];
              carry += std::sqrt(d.x * d.x + d.z * d.z);
            }
            if (i != 0 && carry < p.path_spacing_m) continue;
            carry = 0.0f;
            const float tyaw = i < path.tangents.size()
                                   ? path.tangents[i] : 0.0f;
            PcgPoint pt;
            pt.position = path.points[i];
            // Lateral offset perpendicular to tangent.
            pt.position.x += std::cos(tyaw) * lat;
            pt.position.z += -std::sin(tyaw) * lat;
            pt.yaw = tyaw + (yaw_r - 0.5f) * 0.2f;
            pt.species_id = p.species_id;
            pt.dist_path = std::abs(lat);
            pt.seed = pseed;
            out.push_back(pt);
          }
          pts[id] = std::move(out);
          break;
        }
        case PcgNodeKind::TerrainSample: {
          std::vector<PcgPoint> out;
          for (PcgPoint pt : pts.at(node.inputs[0])) {
            if (terrain == nullptr) {
              if (p.drop_off_terrain) continue;
              out.push_back(pt);
              continue;
            }
            const auto s =
                terrain->sample(pt.position.x, pt.position.z);
            if (!s.has_value()) {
              if (p.drop_off_terrain) continue;
              out.push_back(pt);
              continue;
            }
            pt.position.y = s->height;
            pt.height = s->height;
            pt.slope = s->slope;
            pt.normal = s->normal;
            pt.terrain_sampled = true;
            out.push_back(pt);
          }
          pts[id] = std::move(out);
          break;
        }
        case PcgNodeKind::Filter: {
          std::vector<PcgPoint> out;
          const PcgPath* path = node.inputs[1] != 0
                                    ? &paths.at(node.inputs[1])
                                    : nullptr;
          for (PcgPoint pt : pts.at(node.inputs[0])) {
            if (path != nullptr)
              pt.dist_path =
                  pcg_detail::dist_to_path(pt.position, *path);
            if (p.min_density >= 0.0f &&
                pt.density < p.min_density)
              continue;
            // Slope/height rules need sampled data; an
            // unsampled point fails an active rule rather
            // than silently passing as flat.
            if (p.max_slope < 1e8f &&
                (!pt.terrain_sampled || pt.slope > p.max_slope))
              continue;
            if ((p.min_height > -1e8f || p.max_height < 1e8f) &&
                (!pt.terrain_sampled || pt.height < p.min_height ||
                 pt.height > p.max_height))
              continue;
            if (p.min_dist_path >= 0.0f &&
                pt.dist_path < p.min_dist_path)
              continue;
            if (p.max_dist_path < 1e8f &&
                pt.dist_path > p.max_dist_path)
              continue;
            if (p.keep_probability < 1.0f) {
              pcg_detail::Rng keep(pcg_detail::mix64(
                  pt.seed ^ seed_ ^ id));
              if (keep.unit() >= p.keep_probability) continue;
            }
            out.push_back(pt);
          }
          pts[id] = std::move(out);
          break;
        }
        case PcgNodeKind::Transform: {
          std::vector<PcgPoint> out = pts.at(node.inputs[0]);
          for (PcgPoint& pt : out) {
            pcg_detail::Rng r(pcg_detail::mix64(
                pt.seed ^ seed_ ^ (id * 2654435761ull)));
            pt.position = pt.position + p.translate;
            pt.yaw += p.yaw_offset +
                      (r.unit() * 2.0f - 1.0f) * p.yaw_jitter;
            pt.scale *= p.scale_factor *
                        (1.0f + (r.unit() * 2.0f - 1.0f) *
                                    p.scale_jitter);
          }
          pts[id] = std::move(out);
          break;
        }
        case PcgNodeKind::Merge: {
          std::vector<PcgPoint> out = pts.at(node.inputs[0]);
          const auto& b = pts.at(node.inputs[1]);
          out.insert(out.end(), b.begin(), b.end());
          pts[id] = std::move(out);
          break;
        }
        case PcgNodeKind::Output: {
          pts[id] = pts.at(node.inputs[0]);
          break;
        }
      }
    }
    return {PcgError::Ok, pts.at(output_id_)};
  }

 private:
  std::vector<std::uint32_t> topo_order() const {
    // Kahn with smallest-id-first tie-break: deterministic
    // regardless of insertion order.
    std::map<std::uint32_t, int> indeg;
    for (const auto& [id, node] : nodes_) {
      int d = 0;
      for (auto in : node.inputs)
        if (in != 0) ++d;
      indeg[id] = d;
    }
    std::vector<std::uint32_t> order;
    while (order.size() < nodes_.size()) {
      std::uint32_t pick = 0;
      for (const auto& [id, d] : indeg)
        if (d == 0 &&
            std::find(order.begin(), order.end(), id) ==
                order.end()) {
          pick = id;
          break;
        }
      if (pick == 0) break;  // cycle; validate() rejects first
      order.push_back(pick);
      for (const auto& [id, node] : nodes_)
        for (auto in : node.inputs)
          if (in == pick) --indeg[id];
    }
    return order;
  }

  static PcgPath sample_spline(const PcgNodeParams& p) {
    // Catmull-Rom through control points (endpoints
    // duplicated), resampled at ~path_spacing_m by arc
    // length walk over fine subdivisions.
    const auto& c = p.control_points;
    std::vector<Vec3> fine;
    auto at = [&](std::int32_t i) -> Vec3 {
      return c[static_cast<std::size_t>(
          std::clamp<std::int32_t>(
              i, 0, static_cast<std::int32_t>(c.size()) - 1))];
    };
    for (std::size_t i = 0; i + 1 < c.size(); ++i) {
      const Vec3 p0 = at(static_cast<std::int32_t>(i) - 1);
      const Vec3 p1 = at(static_cast<std::int32_t>(i));
      const Vec3 p2 = at(static_cast<std::int32_t>(i) + 1);
      const Vec3 p3 = at(static_cast<std::int32_t>(i) + 2);
      constexpr int kSub = 32;
      for (int s = 0; s < kSub; ++s) {
        const float t = static_cast<float>(s) / kSub;
        const float t2 = t * t, t3 = t2 * t;
        auto cr = [&](float a, float b, float cc, float d) {
          return 0.5f * ((2.0f * b) + (-a + cc) * t +
                         (2.0f * a - 5.0f * b + 4.0f * cc - d) * t2 +
                         (-a + 3.0f * b - 3.0f * cc + d) * t3);
        };
        fine.push_back({cr(p0.x, p1.x, p2.x, p3.x),
                        cr(p0.y, p1.y, p2.y, p3.y),
                        cr(p0.z, p1.z, p2.z, p3.z)});
      }
    }
    fine.push_back(c.back());
    PcgPath path;
    float carry = 1e30f;  // always emit first vertex
    for (std::size_t i = 0; i < fine.size(); ++i) {
      if (i > 0) {
        const Vec3 d = fine[i] - fine[i - 1];
        carry += std::sqrt(d.x * d.x + d.z * d.z);
      }
      if (carry < p.path_spacing_m && i + 1 != fine.size())
        continue;
      carry = 0.0f;
      path.points.push_back(fine[i]);
    }
    path.tangents.resize(path.points.size(), 0.0f);
    for (std::size_t i = 0; i < path.points.size(); ++i) {
      const Vec3 a = path.points[i == 0 ? 0 : i - 1];
      const Vec3 b = path.points[std::min(
          i + 1, path.points.size() - 1)];
      path.tangents[i] = std::atan2(b.x - a.x, b.z - a.z);
    }
    return path;
  }

  std::uint64_t seed_;
  std::map<std::uint32_t, PcgNode> nodes_;
  std::uint32_t output_id_ = 0;
};

// P2 interface: convert to vegetation instance data.
// wind_phase derives from the per-point seed (stable).
inline std::vector<VegetationInstance> pcg_to_vegetation(
    const std::vector<PcgPoint>& points, float wind_strength) {
  std::vector<VegetationInstance> out;
  out.reserve(points.size());
  for (const PcgPoint& pt : points) {
    VegetationInstance v;
    v.position = pt.position;
    v.yaw = pt.yaw;
    v.scale = pt.scale;
    v.species_id = pt.species_id;
    v.wind_phase = static_cast<float>(
                       pcg_detail::mix64(pt.seed) >> 40) *
                   (1.0f / 16777216.0f) * 6.283185307179586f;
    v.wind_strength = wind_strength;
    out.push_back(v);
  }
  return out;
}

// Streaming interface: bucket point indices by world cell
// (same CellCoord the StreamingPlanner uses).
inline std::map<CellCoord, std::vector<std::size_t>>
pcg_bucket_by_cell(const std::vector<PcgPoint>& points,
                   float cell_size_m, float origin_x,
                   float origin_z) {
  std::map<CellCoord, std::vector<std::size_t>> out;
  if (!(cell_size_m > 0.0f)) return out;
  for (std::size_t i = 0; i < points.size(); ++i) {
    CellCoord c;
    c.ix = static_cast<std::int32_t>(std::floor(
        (points[i].position.x - origin_x) / cell_size_m));
    c.iz = static_cast<std::int32_t>(std::floor(
        (points[i].position.z - origin_z) / cell_size_m));
    out[c].push_back(i);
  }
  return out;
}

}  // namespace wf::world
