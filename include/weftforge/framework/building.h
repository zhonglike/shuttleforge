#pragma once

// Shuttleforge building / construction data layer
// (2026-12-25, clean-room generic algorithms only).
//
// Piece definitions (foundation / wall / floor / roof /
// door+window frames / stairs / pillar / beam) with snap
// points, material costs, durability and support capacity;
// placement validation (snap matching, terrain fit, AABB
// overlap, unsupported rejection -- all named); structural
// integrity wired into physics::StructureGraph (support
// path to an anchored foundation, cascade on demolish /
// damage, weakest-link stability score); blueprints
// (relative transforms, material totals, all-or-nothing
// placement, green/red per-piece preview, text roundtrip);
// material spend/refund/repair against gameplay::Inventory.
//
// Scope honesty: CPU data layer only. No placement ghost
// rendering, no editor UI, no scene/ECS wiring, no rigid
// solver hand-off for fallen pieces (events only), AABB
// overlap is yaw-rotated-box approximation, and the
// structure graph is rebuilt from standing pieces on each
// mutation -- node health persists via piece durability,
// but link damage does not persist across rebuilds.
// Real GPU NOT_VERIFIED (unchanged caliber).

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/core/math.h"
#include "weftforge/framework/gameplay_data.h"
#include "weftforge/physics/destruction.h"
#include "weftforge/physics/terrain_collision.h"

namespace wf::build {

enum class BuildError : std::uint8_t {
  None = 0,
  InvalidDef,
  DuplicateDef,
  UnknownDef,
  UnknownPiece,
  PieceNotStanding,
  InvalidPlacement,   // NaN position/yaw
  Overlap,            // AABB intersects a standing piece
  Unsupported,        // no snap/geometric/ground support
  TerrainOutside,     // footprint leaves the heightfield
  TerrainTooSteep,
  TerrainHeightDelta, // footprint height range too large
  TerrainGap,         // foundation floats above / buried
  BuriedInTerrain,
  InsufficientMaterials,
  Overloaded,         // placement would break/fall structure
  AlreadyFullDurability,
  InvalidAmount,
  InvalidBlueprint,
  RefundNoSpace,
};

inline const char* build_error_name(BuildError e) {
  switch (e) {
    case BuildError::None: return "None";
    case BuildError::InvalidDef: return "InvalidDef";
    case BuildError::DuplicateDef: return "DuplicateDef";
    case BuildError::UnknownDef: return "UnknownDef";
    case BuildError::UnknownPiece: return "UnknownPiece";
    case BuildError::PieceNotStanding: return "PieceNotStanding";
    case BuildError::InvalidPlacement: return "InvalidPlacement";
    case BuildError::Overlap: return "Overlap";
    case BuildError::Unsupported: return "Unsupported";
    case BuildError::TerrainOutside: return "TerrainOutside";
    case BuildError::TerrainTooSteep: return "TerrainTooSteep";
    case BuildError::TerrainHeightDelta:
      return "TerrainHeightDelta";
    case BuildError::TerrainGap: return "TerrainGap";
    case BuildError::BuriedInTerrain: return "BuriedInTerrain";
    case BuildError::InsufficientMaterials:
      return "InsufficientMaterials";
    case BuildError::Overloaded: return "Overloaded";
    case BuildError::AlreadyFullDurability:
      return "AlreadyFullDurability";
    case BuildError::InvalidAmount: return "InvalidAmount";
    case BuildError::InvalidBlueprint: return "InvalidBlueprint";
    case BuildError::RefundNoSpace: return "RefundNoSpace";
  }
  return "?";
}

enum class PieceKind : std::uint8_t {
  Foundation,
  Wall,
  Floor,
  Roof,
  DoorFrame,
  WindowFrame,
  Stairs,
  Pillar,
  Beam,
};

enum class SnapTag : std::uint8_t {
  FoundationTop,
  WallBottom,
  WallTop,
  WallSide,
  FloorEdge,
  RoofUnderside,
  PillarBottom,
  PillarTop,
  BeamEnd,
  StairBottom,
  StairTop,
};

// Symmetric snap compatibility. Side/edge adjacency snaps
// align pieces but is not by itself support (support is
// decided geometrically in preview()).
inline bool snap_compatible(SnapTag a, SnapTag b) {
  using T = SnapTag;
  auto pair = [a, b](T x, T y) {
    return (a == x && b == y) || (a == y && b == x);
  };
  return pair(T::FoundationTop, T::WallBottom) ||
         pair(T::FoundationTop, T::PillarBottom) ||
         pair(T::FoundationTop, T::StairBottom) ||
         pair(T::FoundationTop, T::FloorEdge) ||
         pair(T::WallTop, T::RoofUnderside) ||
         pair(T::WallTop, T::FloorEdge) ||
         pair(T::WallTop, T::BeamEnd) ||
         pair(T::PillarTop, T::BeamEnd) ||
         pair(T::PillarTop, T::RoofUnderside) ||
         pair(T::PillarTop, T::FloorEdge) ||
         pair(T::FloorEdge, T::WallBottom) ||
         pair(T::FloorEdge, T::PillarBottom) ||
         pair(T::StairTop, T::FloorEdge) ||
         pair(T::WallSide, T::WallSide) ||
         pair(T::FloorEdge, T::FloorEdge) ||
         pair(T::BeamEnd, T::BeamEnd);
}

struct SnapPoint {
  Vec3 local_pos{};      // relative to piece center, unrotated
  float yaw_deg = 0.0f;  // facing of the snap point
  SnapTag tag = SnapTag::WallSide;
};

struct MaterialCost {
  std::string item_id;
  std::int64_t count = 0;
};

struct PieceDef {
  std::string id;
  PieceKind kind = PieceKind::Wall;
  Vec3 size{1.0f, 1.0f, 1.0f};  // full extents, meters
  float mass_kg = 50.0f;
  double max_durability = 500.0;
  // Capacity of each support link from this piece down to a
  // supporter (newtons of subtree load). Game tuning.
  float support_capacity_n = 60000.0f;
  std::vector<SnapPoint> snaps;
  std::vector<MaterialCost> cost;
  bool ground_anchor = false;     // foundations anchor to ground
  bool requires_support = true;   // false only for foundations
  float max_terrain_slope = 0.35f;        // rise/run
  float max_terrain_height_delta = 0.6f;  // meters over footprint

  BuildError validate() const {
    if (id.empty()) return BuildError::InvalidDef;
    if (!(size.x > 0.0f) || !(size.y > 0.0f) ||
        !(size.z > 0.0f) || !std::isfinite(size.x) ||
        !std::isfinite(size.y) || !std::isfinite(size.z))
      return BuildError::InvalidDef;
    if (!(mass_kg > 0.0f) || !std::isfinite(mass_kg) ||
        !(max_durability > 0.0) ||
        !(support_capacity_n > 0.0f) ||
        !std::isfinite(support_capacity_n))
      return BuildError::InvalidDef;
    if (!(max_terrain_slope >= 0.0f) ||
        !(max_terrain_height_delta >= 0.0f))
      return BuildError::InvalidDef;
    std::set<std::string> seen_cost;
    for (const auto& c : cost) {
      if (c.item_id.empty() || c.count <= 0 ||
          !seen_cost.insert(c.item_id).second)
        return BuildError::InvalidDef;
    }
    for (const auto& s : snaps) {
      if (!std::isfinite(s.local_pos.x) ||
          !std::isfinite(s.local_pos.y) ||
          !std::isfinite(s.local_pos.z) ||
          !std::isfinite(s.yaw_deg))
        return BuildError::InvalidDef;
    }
    return BuildError::None;
  }
};

class PieceRegistry {
 public:
  BuildError define(PieceDef def) {
    if (BuildError e = def.validate(); e != BuildError::None)
      return e;
    if (defs_.count(def.id)) return BuildError::DuplicateDef;
    defs_.emplace(def.id, std::move(def));
    return BuildError::None;
  }
  const PieceDef* find(const std::string& id) const {
    auto it = defs_.find(id);
    return it == defs_.end() ? nullptr : &it->second;
  }
  std::size_t size() const { return defs_.size(); }
  std::vector<std::string> ids() const {
    std::vector<std::string> out;
    for (const auto& [id, _] : defs_) out.push_back(id);
    return out;
  }

 private:
  std::map<std::string, PieceDef> defs_;
};

// Default wooden cabin catalog. Costs reference item ids the
// game must define in its ItemRegistry (wood_plank / nail /
// stone here); this layer never invents items.
inline BuildError define_default_catalog(PieceRegistry& reg) {
  auto snap = [](float x, float y, float z, float yaw,
                 SnapTag tag) {
    return SnapPoint{Vec3{x, y, z}, yaw, tag};
  };
  std::vector<PieceDef> defs;

  PieceDef foundation;
  foundation.id = "foundation_wood";
  foundation.kind = PieceKind::Foundation;
  foundation.size = {2.0f, 0.5f, 2.0f};
  foundation.mass_kg = 180.0f;
  foundation.max_durability = 1000.0;
  foundation.support_capacity_n = 120000.0f;
  foundation.ground_anchor = true;
  foundation.requires_support = false;
  foundation.cost = {{"wood_plank", 6}, {"stone", 2}};
  for (float sx : {-0.9f, 0.9f})
    for (float sz : {-0.9f, 0.9f})
      foundation.snaps.push_back(
          snap(sx, 0.25f, sz, 0.0f, SnapTag::FoundationTop));
  foundation.snaps.push_back(
      snap(0.0f, 0.25f, 0.0f, 0.0f, SnapTag::FoundationTop));
  defs.push_back(foundation);

  auto wall_like = [&](const char* id, PieceKind kind,
                       double durability,
                       std::vector<MaterialCost> cost) {
    PieceDef d;
    d.id = id;
    d.kind = kind;
    d.size = {2.0f, 2.5f, 0.2f};
    d.mass_kg = 70.0f;
    d.max_durability = durability;
    d.support_capacity_n = 60000.0f;
    d.cost = std::move(cost);
    d.snaps = {
        snap(-0.9f, -1.25f, 0.0f, 0.0f, SnapTag::WallBottom),
        snap(0.9f, -1.25f, 0.0f, 0.0f, SnapTag::WallBottom),
        snap(-0.9f, 1.25f, 0.0f, 0.0f, SnapTag::WallTop),
        snap(0.9f, 1.25f, 0.0f, 0.0f, SnapTag::WallTop),
        snap(0.0f, 1.25f, 0.0f, 0.0f, SnapTag::WallTop),
        snap(-1.0f, 0.0f, 0.0f, -90.0f, SnapTag::WallSide),
        snap(1.0f, 0.0f, 0.0f, 90.0f, SnapTag::WallSide),
    };
    return d;
  };
  defs.push_back(wall_like("wall_wood", PieceKind::Wall, 600.0,
                           {{"wood_plank", 5}, {"nail", 4}}));
  defs.push_back(wall_like("door_frame_wood",
                           PieceKind::DoorFrame, 500.0,
                           {{"wood_plank", 4}, {"nail", 4}}));
  defs.push_back(wall_like("window_frame_wood",
                           PieceKind::WindowFrame, 450.0,
                           {{"wood_plank", 4}, {"nail", 3}}));

  PieceDef floor;
  floor.id = "floor_wood";
  floor.kind = PieceKind::Floor;
  floor.size = {2.0f, 0.2f, 2.0f};
  floor.mass_kg = 60.0f;
  floor.max_durability = 600.0;
  floor.cost = {{"wood_plank", 5}, {"nail", 4}};
  for (float sx : {-1.0f, 1.0f})
    floor.snaps.push_back(
        snap(sx, 0.0f, 0.0f, sx < 0 ? -90.0f : 90.0f,
             SnapTag::FloorEdge));
  for (float sz : {-1.0f, 1.0f})
    floor.snaps.push_back(
        snap(0.0f, 0.0f, sz, sz < 0 ? 180.0f : 0.0f,
             SnapTag::FloorEdge));
  defs.push_back(floor);

  PieceDef roof;
  roof.id = "roof_wood";
  roof.kind = PieceKind::Roof;
  roof.size = {2.0f, 0.15f, 3.6f};
  roof.mass_kg = 55.0f;
  roof.max_durability = 500.0;
  roof.cost = {{"wood_plank", 6}, {"nail", 6}};
  for (float sx : {-0.9f, 0.9f})
    for (float sz : {-1.6f, 1.6f})
      roof.snaps.push_back(
          snap(sx, -0.075f, sz, 0.0f, SnapTag::RoofUnderside));
  defs.push_back(roof);

  PieceDef stairs;
  stairs.id = "stairs_wood";
  stairs.kind = PieceKind::Stairs;
  stairs.size = {1.0f, 0.5f, 2.0f};
  stairs.mass_kg = 45.0f;
  stairs.max_durability = 500.0;
  stairs.cost = {{"wood_plank", 4}, {"nail", 4}};
  stairs.snaps = {
      snap(0.0f, -0.25f, 1.0f, 0.0f, SnapTag::StairBottom),
      snap(0.0f, 0.25f, -1.0f, 180.0f, SnapTag::StairTop),
  };
  defs.push_back(stairs);

  PieceDef pillar;
  pillar.id = "pillar_wood";
  pillar.kind = PieceKind::Pillar;
  pillar.size = {0.25f, 2.5f, 0.25f};
  pillar.mass_kg = 35.0f;
  pillar.max_durability = 700.0;
  pillar.support_capacity_n = 80000.0f;
  pillar.cost = {{"wood_plank", 3}, {"nail", 2}};
  pillar.snaps = {
      snap(0.0f, -1.25f, 0.0f, 0.0f, SnapTag::PillarBottom),
      snap(0.0f, 1.25f, 0.0f, 0.0f, SnapTag::PillarTop),
  };
  defs.push_back(pillar);

  PieceDef beam;
  beam.id = "beam_wood";
  beam.kind = PieceKind::Beam;
  beam.size = {2.0f, 0.2f, 0.25f};
  beam.mass_kg = 30.0f;
  beam.max_durability = 600.0;
  beam.cost = {{"wood_plank", 3}, {"nail", 2}};
  beam.snaps = {
      snap(-1.0f, 0.0f, 0.0f, -90.0f, SnapTag::BeamEnd),
      snap(1.0f, 0.0f, 0.0f, 90.0f, SnapTag::BeamEnd),
  };
  defs.push_back(beam);

  for (auto& d : defs)
    if (BuildError e = reg.define(std::move(d));
        e != BuildError::None)
      return e;
  return BuildError::None;
}

struct PlacedPiece {
  std::uint32_t id = 0;
  std::string def_id;
  Vec3 position{};  // center
  float yaw_deg = 0.0f;
  double durability = 0.0;
  bool standing = true;
  bool anchored = false;  // foundation / ground contact
  std::vector<std::uint32_t> supporters;
};

enum class PlacementMode : std::uint8_t { Snap, Free };

struct PlacementRequest {
  std::string def_id;
  Vec3 position{};
  float yaw_deg = 0.0f;
  PlacementMode mode = PlacementMode::Snap;
};

struct PreviewResult {
  bool valid = false;  // green when true, red otherwise
  BuildError error = BuildError::None;
  std::string reason;  // named, for the red preview tooltip
  Vec3 resolved_position{};
  float resolved_yaw_deg = 0.0f;
  bool snapped = false;
  std::uint32_t snap_target = 0;  // piece id, 0 = none
  bool anchored = false;
  std::vector<std::uint32_t> supporter_ids;
};

struct PlaceResult {
  BuildError error = BuildError::None;
  std::uint32_t piece_id = 0;
  PreviewResult preview;
  std::vector<MaterialCost> shortfall;  // when materials short
};

struct DemolishResult {
  BuildError error = BuildError::None;
  std::vector<MaterialCost> refunded;
  std::vector<physics::DestructionEvent> events;
  std::vector<std::uint32_t> fallen_ids;
};

struct DamageResult {
  BuildError error = BuildError::None;
  bool broken = false;
  std::vector<physics::DestructionEvent> events;
  std::vector<std::uint32_t> fallen_ids;
};

struct StabilityReport {
  double score = 1.0;  // 1 - weakest link load ratio, [0,1]
  std::uint32_t weakest_a = 0;
  std::uint32_t weakest_b = 0;
  float weakest_load_n = 0.0f;
  float weakest_capacity_n = 0.0f;
  double weakest_ratio = 0.0;
  std::size_t standing = 0;
  std::size_t total = 0;
};

struct BuildingConfig {
  float snap_radius_m = 0.6f;
  // 0 = free rotation; otherwise one of 15 / 45 / 90.
  float rotation_step_deg = 45.0f;
  double demolish_refund_ratio = 0.5;  // [0,1], floored
  float overlap_epsilon_m = 0.02f;     // touching is allowed
  float support_top_tolerance_m = 0.1f;
};

namespace detail {

inline Vec3 rotate_yaw(Vec3 v, float yaw_deg) {
  const float r = yaw_deg * 3.14159265358979323846f / 180.0f;
  const float c = std::cos(r);
  const float s = std::sin(r);
  return {v.x * c + v.z * s, v.y, -v.x * s + v.z * c};
}

struct Aabb {
  Vec3 lo{};
  Vec3 hi{};
};

inline Aabb piece_aabb(const PieceDef& def, Vec3 pos,
                       float yaw_deg) {
  const Vec3 h{def.size.x * 0.5f, def.size.y * 0.5f,
               def.size.z * 0.5f};
  const float r = yaw_deg * 3.14159265358979323846f / 180.0f;
  const float c = std::fabs(std::cos(r));
  const float s = std::fabs(std::sin(r));
  const Vec3 e{h.x * c + h.z * s, h.y, h.x * s + h.z * c};
  return {{pos.x - e.x, pos.y - e.y, pos.z - e.z},
          {pos.x + e.x, pos.y + e.y, pos.z + e.z}};
}

inline bool aabb_overlap(const Aabb& a, const Aabb& b,
                         float eps) {
  return a.lo.x < b.hi.x - eps && b.lo.x < a.hi.x - eps &&
         a.lo.y < b.hi.y - eps && b.lo.y < a.hi.y - eps &&
         a.lo.z < b.hi.z - eps && b.lo.z < a.hi.z - eps;
}

inline float snap_yaw(float yaw, float step) {
  if (!(step > 0.0f)) return yaw;
  float snapped = std::round(yaw / step) * step;
  while (snapped >= 360.0f) snapped -= 360.0f;
  while (snapped < 0.0f) snapped += 360.0f;
  return snapped;
}

}  // namespace detail

class Building {
 public:
  Building(const PieceRegistry& registry, BuildingConfig cfg)
      : registry_(&registry), cfg_(cfg) {
    if (cfg_.rotation_step_deg != 0.0f &&
        cfg_.rotation_step_deg != 15.0f &&
        cfg_.rotation_step_deg != 45.0f &&
        cfg_.rotation_step_deg != 90.0f)
      cfg_.rotation_step_deg = 45.0f;  // documented clamp
    cfg_.demolish_refund_ratio =
        std::clamp(cfg_.demolish_refund_ratio, 0.0, 1.0);
    if (!(cfg_.snap_radius_m > 0.0f)) cfg_.snap_radius_m = 0.6f;
  }

  const BuildingConfig& config() const { return cfg_; }
  const std::map<std::uint32_t, PlacedPiece>& pieces() const {
    return pieces_;
  }
  const PlacedPiece* find_piece(std::uint32_t id) const {
    auto it = pieces_.find(id);
    return it == pieces_.end() ? nullptr : &it->second;
  }
  std::size_t standing_count() const {
    std::size_t n = 0;
    for (const auto& [_, p] : pieces_)
      if (p.standing) ++n;
    return n;
  }

  // Green/red placement preview. Pure query: never mutates
  // the building or any inventory. Terrain may be null
  // (foundations then anchor by definition; documented).
  PreviewResult preview(
      const PlacementRequest& req,
      const physics::HeightfieldGrid* terrain = nullptr) const {
    PreviewResult out;
    out.resolved_position = req.position;
    out.resolved_yaw_deg = req.yaw_deg;
    auto fail = [&](BuildError e) {
      out.valid = false;
      out.error = e;
      out.reason = build_error_name(e);
      return out;
    };
    const PieceDef* def = registry_->find(req.def_id);
    if (!def) return fail(BuildError::UnknownDef);
    if (!std::isfinite(req.position.x) ||
        !std::isfinite(req.position.y) ||
        !std::isfinite(req.position.z) ||
        !std::isfinite(req.yaw_deg))
      return fail(BuildError::InvalidPlacement);

    float yaw = req.yaw_deg;
    if (req.mode == PlacementMode::Snap)
      yaw = detail::snap_yaw(yaw, cfg_.rotation_step_deg);
    Vec3 pos = req.position;

    // Snap: nearest compatible snap-point pair within radius
    // pulls the candidate so the points coincide.
    std::uint32_t snap_target = 0;
    if (req.mode == PlacementMode::Snap) {
      float best_d = cfg_.snap_radius_m;
      Vec3 best_delta{};
      for (const auto& [pid, piece] : pieces_) {
        if (!piece.standing) continue;
        const PieceDef* pdef = registry_->find(piece.def_id);
        if (!pdef) continue;
        for (const auto& ts : pdef->snaps) {
          const Vec3 tw = piece.position +
              detail::rotate_yaw(ts.local_pos, piece.yaw_deg);
          for (const auto& cs : def->snaps) {
            if (!snap_compatible(cs.tag, ts.tag)) continue;
            const Vec3 cw =
                pos + detail::rotate_yaw(cs.local_pos, yaw);
            const float d = (tw - cw).length();
            if (d < best_d) {
              best_d = d;
              best_delta = tw - cw;
              snap_target = pid;
            }
          }
        }
      }
      if (snap_target != 0) {
        pos = pos + best_delta;
        out.snapped = true;
        out.snap_target = snap_target;
      }
    }
    out.resolved_position = pos;
    out.resolved_yaw_deg = yaw;

    const detail::Aabb box = detail::piece_aabb(*def, pos, yaw);

    // Terrain fit.
    bool ground_contact = false;
    if (terrain) {
      const float xs[3] = {box.lo.x, pos.x, box.hi.x};
      const float zs[3] = {box.lo.z, pos.z, box.hi.z};
      float h_min = 1e30f, h_max = -1e30f, slope_max = 0.0f;
      for (float x : xs)
        for (float z : zs) {
          auto s = terrain->sample(x, z);
          if (!s) return fail(BuildError::TerrainOutside);
          h_min = std::min(h_min, s->height);
          h_max = std::max(h_max, s->height);
          slope_max = std::max(slope_max, s->slope);
        }
      if (def->ground_anchor) {
        if (slope_max > def->max_terrain_slope)
          return fail(BuildError::TerrainTooSteep);
        if (h_max - h_min > def->max_terrain_height_delta)
          return fail(BuildError::TerrainHeightDelta);
        // Bottom must sit in the ground band: not floating
        // above the lowest corner, not buried under it.
        if (box.lo.y > h_min + 0.05f ||
            box.lo.y < h_min - def->max_terrain_height_delta)
          return fail(BuildError::TerrainGap);
        ground_contact = true;
      } else {
        if (box.lo.y < h_max - 0.05f &&
            box.hi.y > h_min + 0.05f &&
            pos.y < h_max + def->size.y * 0.5f &&
            box.lo.y < h_min - 0.05f)
          return fail(BuildError::BuriedInTerrain);
        if (std::fabs(box.lo.y - h_max) <= 0.1f ||
            (box.lo.y >= h_min - 0.05f &&
             box.lo.y <= h_max + 0.1f))
          ground_contact = true;
      }
    }

    // Overlap against standing pieces (touching allowed).
    for (const auto& [pid, piece] : pieces_) {
      if (!piece.standing) continue;
      const PieceDef* pdef = registry_->find(piece.def_id);
      if (!pdef) continue;
      const detail::Aabb other = detail::piece_aabb(
          *pdef, piece.position, piece.yaw_deg);
      if (detail::aabb_overlap(box, other,
                               cfg_.overlap_epsilon_m)) {
        // Corner join: perpendicular wall-like pieces may
        // share the corner column (overlap no larger than
        // roughly one wall thickness in each XZ axis).
        auto wall_like = [](PieceKind k) {
          return k == PieceKind::Wall ||
                 k == PieceKind::DoorFrame ||
                 k == PieceKind::WindowFrame;
        };
        const float ox = std::min(box.hi.x, other.hi.x) -
                         std::max(box.lo.x, other.lo.x);
        const float oz = std::min(box.hi.z, other.hi.z) -
                         std::max(box.lo.z, other.lo.z);
        const float dyaw =
            std::fabs(std::sin((yaw - piece.yaw_deg) *
                               3.14159265358979323846f / 180.0f));
        const bool corner_join = wall_like(def->kind) &&
                                 wall_like(pdef->kind) &&
                                 dyaw > 0.9f && ox <= 0.31f &&
                                 oz <= 0.31f;
        if (!corner_join) return fail(BuildError::Overlap);
      }
    }

    // Support: geometric (supporter top under candidate
    // bottom with XZ overlap), snap target below candidate,
    // or ground contact / foundation anchoring.
    std::set<std::uint32_t> supporters;
    for (const auto& [pid, piece] : pieces_) {
      if (!piece.standing) continue;
      const PieceDef* pdef = registry_->find(piece.def_id);
      if (!pdef) continue;
      const detail::Aabb other = detail::piece_aabb(
          *pdef, piece.position, piece.yaw_deg);
      const bool xz_overlap =
          box.lo.x < other.hi.x - 0.01f &&
          other.lo.x < box.hi.x - 0.01f &&
          box.lo.z < other.hi.z - 0.01f &&
          other.lo.z < box.hi.z - 0.01f;
      const bool top_under =
          other.hi.y <= box.lo.y + 0.05f &&
          other.hi.y >= box.lo.y - cfg_.support_top_tolerance_m;
      if (xz_overlap && top_under &&
          piece.position.y < pos.y)
        supporters.insert(pid);
    }
    if (snap_target != 0) {
      const PlacedPiece* t = find_piece(snap_target);
      if (t && t->position.y < pos.y - 0.01f)
        supporters.insert(snap_target);
    }
    out.supporter_ids.assign(supporters.begin(),
                             supporters.end());
    out.anchored = def->ground_anchor || ground_contact;
    if (def->requires_support && !out.anchored &&
        supporters.empty())
      return fail(BuildError::Unsupported);

    out.valid = true;
    out.error = BuildError::None;
    out.reason = "ok";
    return out;
  }

  // Transactional placement. Inventory may be null (creative
  // mode: no material spend, documented). On any failure the
  // building and inventory are both unchanged.
  PlaceResult place(
      const PlacementRequest& req,
      gameplay::Inventory* inventory = nullptr,
      const physics::HeightfieldGrid* terrain = nullptr) {
    PlaceResult out;
    out.preview = preview(req, terrain);
    if (!out.preview.valid) {
      out.error = out.preview.error;
      return out;
    }
    const PieceDef* def = registry_->find(req.def_id);
    if (inventory) {
      for (const auto& c : def->cost) {
        const std::int64_t held = inventory->count_of(c.item_id);
        if (held < c.count)
          out.shortfall.push_back(
              {c.item_id, c.count - held});
      }
      if (!out.shortfall.empty()) {
        out.error = BuildError::InsufficientMaterials;
        return out;
      }
    }
    PlacedPiece piece;
    piece.id = next_id_++;
    piece.def_id = req.def_id;
    piece.position = out.preview.resolved_position;
    piece.yaw_deg = out.preview.resolved_yaw_deg;
    piece.durability = def->max_durability;
    piece.standing = true;
    piece.anchored = out.preview.anchored;
    piece.supporters = out.preview.supporter_ids;
    pieces_.emplace(piece.id, piece);

    // Overload gate: if adding this piece breaks a link or
    // drops a component, roll the placement back.
    auto events = rebuild_and_evaluate();
    for (const auto& ev : events) {
      if (ev.kind ==
              physics::DestructionEventKind::ComponentFalling ||
          ev.kind == physics::DestructionEventKind::LinkBroken) {
        pieces_.erase(piece.id);
        rebuild_and_evaluate();
        out.error = BuildError::Overloaded;
        out.preview.valid = false;
        out.preview.error = BuildError::Overloaded;
        out.preview.reason = "Overloaded";
        return out;
      }
    }
    if (inventory) {
      for (const auto& c : def->cost) {
        // Counts were verified above; a failure here would be
        // an inventory invariant break, surfaced by rollback.
        if (inventory->remove(c.item_id, c.count) !=
            gameplay::GameplayError::None) {
          pieces_.erase(piece.id);
          rebuild_and_evaluate();
          out.error = BuildError::InsufficientMaterials;
          return out;
        }
      }
    }
    out.piece_id = piece.id;
    return out;
  }

  // Demolish a standing piece: refund floored ratio of its
  // cost (inventory may be null = no refund), then support
  // re-evaluation; unsupported components fall (events).
  DemolishResult demolish(std::uint32_t piece_id,
                          gameplay::Inventory* inventory = nullptr) {
    DemolishResult out;
    auto it = pieces_.find(piece_id);
    if (it == pieces_.end()) {
      out.error = BuildError::UnknownPiece;
      return out;
    }
    if (!it->second.standing) {
      out.error = BuildError::PieceNotStanding;
      return out;
    }
    const PieceDef* def = registry_->find(it->second.def_id);
    if (inventory && def) {
      for (const auto& c : def->cost) {
        const std::int64_t refund = static_cast<std::int64_t>(
            std::floor(static_cast<double>(c.count) *
                       cfg_.demolish_refund_ratio));
        if (refund > 0)
          out.refunded.push_back({c.item_id, refund});
      }
      // Refund must fit before anything is demolished.
      gameplay::Inventory trial = *inventory;
      for (const auto& r : out.refunded)
        if (trial.add(r.item_id, r.count) !=
            gameplay::GameplayError::None) {
          out.error = BuildError::RefundNoSpace;
          out.refunded.clear();
          return out;
        }
      *inventory = trial;
    }
    it->second.standing = false;
    out.events = rebuild_and_evaluate();
    out.fallen_ids = collect_fallen(out.events);
    return out;
  }

  // Damage in durability points. Reaching zero breaks the
  // piece and re-evaluates support (cascade events).
  DamageResult damage(std::uint32_t piece_id, double amount) {
    DamageResult out;
    if (!(amount > 0.0) || !std::isfinite(amount)) {
      out.error = BuildError::InvalidAmount;
      return out;
    }
    auto it = pieces_.find(piece_id);
    if (it == pieces_.end()) {
      out.error = BuildError::UnknownPiece;
      return out;
    }
    if (!it->second.standing) {
      out.error = BuildError::PieceNotStanding;
      return out;
    }
    it->second.durability -= amount;
    if (it->second.durability <= 0.0) {
      it->second.durability = 0.0;
      it->second.standing = false;
      out.broken = true;
      out.events = rebuild_and_evaluate();
      out.fallen_ids = collect_fallen(out.events);
    } else {
      rebuild_and_evaluate();  // keep graph health in sync
    }
    return out;
  }

  // Material cost to repair to full: per material
  // ceil(cost * missing_ratio). Empty when already full.
  std::vector<MaterialCost> repair_costs(
      std::uint32_t piece_id) const {
    std::vector<MaterialCost> out;
    const PlacedPiece* p = find_piece(piece_id);
    if (!p || !p->standing) return out;
    const PieceDef* def = registry_->find(p->def_id);
    if (!def) return out;
    const double missing =
        1.0 - p->durability / def->max_durability;
    if (missing <= 0.0) return out;
    for (const auto& c : def->cost) {
      const std::int64_t n = static_cast<std::int64_t>(
          std::ceil(static_cast<double>(c.count) * missing));
      if (n > 0) out.push_back({c.item_id, n});
    }
    return out;
  }

  BuildError repair(std::uint32_t piece_id,
                    gameplay::Inventory* inventory = nullptr) {
    auto it = pieces_.find(piece_id);
    if (it == pieces_.end()) return BuildError::UnknownPiece;
    if (!it->second.standing)
      return BuildError::PieceNotStanding;
    const PieceDef* def = registry_->find(it->second.def_id);
    if (!def) return BuildError::UnknownDef;
    if (it->second.durability >= def->max_durability)
      return BuildError::AlreadyFullDurability;
    if (inventory) {
      const auto costs = repair_costs(piece_id);
      for (const auto& c : costs)
        if (inventory->count_of(c.item_id) < c.count)
          return BuildError::InsufficientMaterials;
      for (const auto& c : costs)
        inventory->remove(c.item_id, c.count);
    }
    it->second.durability = def->max_durability;
    rebuild_and_evaluate();
    return BuildError::None;
  }

  StabilityReport stability() {
    StabilityReport out;
    out.total = pieces_.size();
    out.standing = standing_count();
    rebuild_and_evaluate();
    double worst = 0.0;
    for (const auto& [pid, piece] : pieces_) {
      if (!piece.standing) continue;
      const PieceDef* def = registry_->find(piece.def_id);
      if (!def) continue;
      for (std::uint32_t sup : piece.supporters) {
        const PlacedPiece* s = find_piece(sup);
        if (!s || !s->standing) continue;
        const float load = graph_.link_load_n(pid, sup);
        const double ratio =
            static_cast<double>(load) / def->support_capacity_n;
        if (ratio > worst) {
          worst = ratio;
          out.weakest_a = pid;
          out.weakest_b = sup;
          out.weakest_load_n = load;
          out.weakest_capacity_n = def->support_capacity_n;
          out.weakest_ratio = ratio;
        }
      }
    }
    out.score = std::clamp(1.0 - worst, 0.0, 1.0);
    return out;
  }

  std::uint64_t state_hash() const {
    std::uint64_t h = 1469598103934665603ull;
    auto mix = [&h](std::uint64_t v) {
      for (int i = 0; i < 8; ++i) {
        h ^= (v >> (i * 8)) & 0xffu;
        h *= 1099511628211ull;
      }
    };
    for (const auto& [pid, p] : pieces_) {
      mix(pid);
      for (char ch : p.def_id) mix(static_cast<unsigned char>(ch));
      auto mixf = [&](float f) {
        std::uint32_t bits;
        std::memcpy(&bits, &f, 4);
        mix(bits);
      };
      mixf(p.position.x);
      mixf(p.position.y);
      mixf(p.position.z);
      mixf(p.yaw_deg);
      mix(static_cast<std::uint64_t>(p.durability * 1000.0));
      mix(p.standing ? 1u : 0u);
    }
    return h;
  }

 private:
  std::vector<std::uint32_t> collect_fallen(
      const std::vector<physics::DestructionEvent>& events) {
    std::vector<std::uint32_t> fallen;
    for (const auto& ev : events)
      if (ev.kind ==
          physics::DestructionEventKind::ComponentFalling)
        for (std::uint32_t id : ev.node_ids) fallen.push_back(id);
    std::sort(fallen.begin(), fallen.end());
    return fallen;
  }

  // Rebuild the structure graph from standing pieces and
  // evaluate support/load. Fallen/broken graph nodes are
  // synced back to piece.standing = false. Returns events.
  std::vector<physics::DestructionEvent> rebuild_and_evaluate() {
    graph_ = physics::StructureGraph{};
    for (const auto& [pid, piece] : pieces_) {
      if (!piece.standing) continue;
      const PieceDef* def = registry_->find(piece.def_id);
      if (!def) continue;
      physics::StructureNode node;
      node.id = pid;
      node.position = piece.position;
      node.mass_kg = def->mass_kg;
      node.anchored = piece.anchored;
      node.health = static_cast<float>(std::clamp(
          piece.durability / def->max_durability, 0.001, 1.0));
      graph_.add_node(node);
    }
    for (const auto& [pid, piece] : pieces_) {
      if (!piece.standing) continue;
      const PieceDef* def = registry_->find(piece.def_id);
      if (!def) continue;
      for (std::uint32_t sup : piece.supporters) {
        const PlacedPiece* s = find_piece(sup);
        if (!s || !s->standing) continue;
        physics::StructureLink link;
        link.a = pid;
        link.b = sup;
        link.capacity_n = def->support_capacity_n;
        graph_.add_link(link);  // duplicates ignored by graph
      }
    }
    auto result = graph_.evaluate_now();
    for (auto& [pid, piece] : pieces_) {
      if (!piece.standing) continue;
      auto stage = graph_.stage_of(pid);
      if (stage && (*stage == physics::NodeStage::Fallen ||
                    *stage == physics::NodeStage::Broken))
        piece.standing = false;
    }
    return result.events;
  }

  const PieceRegistry* registry_;
  BuildingConfig cfg_;
  std::map<std::uint32_t, PlacedPiece> pieces_;
  std::uint32_t next_id_ = 1;
  physics::StructureGraph graph_;
};

// ---- Blueprints -------------------------------------------------------

struct BlueprintPiece {
  std::string def_id;
  Vec3 rel_position{};
  float rel_yaw_deg = 0.0f;
};

struct Blueprint {
  std::string name;
  std::vector<BlueprintPiece> pieces;  // relative to origin
};

inline Blueprint export_blueprint(const Building& building,
                                  const std::string& name,
                                  Vec3 origin, float origin_yaw_deg) {
  Blueprint bp;
  bp.name = name;
  for (const auto& [pid, piece] : building.pieces()) {
    if (!piece.standing) continue;
    BlueprintPiece bp_piece;
    bp_piece.def_id = piece.def_id;
    bp_piece.rel_position = detail::rotate_yaw(
        piece.position - origin, -origin_yaw_deg);
    bp_piece.rel_yaw_deg = piece.yaw_deg - origin_yaw_deg;
    bp.pieces.push_back(std::move(bp_piece));
  }
  return bp;
}

inline std::vector<MaterialCost> blueprint_material_totals(
    const Blueprint& bp, const PieceRegistry& registry,
    BuildError* error_out = nullptr) {
  std::map<std::string, std::int64_t> totals;
  for (const auto& p : bp.pieces) {
    const PieceDef* def = registry.find(p.def_id);
    if (!def) {
      if (error_out) *error_out = BuildError::UnknownDef;
      return {};
    }
    for (const auto& c : def->cost) totals[c.item_id] += c.count;
  }
  if (error_out) *error_out = BuildError::None;
  std::vector<MaterialCost> out;
  for (const auto& [id, n] : totals) out.push_back({id, n});
  return out;
}

struct BlueprintPreview {
  bool all_valid = false;
  std::vector<PreviewResult> per_piece;  // green/red each
  std::vector<MaterialCost> material_totals;
};

// Simulate blueprint placement on a copy; the real building
// and inventory are untouched. Pieces are attempted in
// ascending relative height (foundations first).
inline BlueprintPreview preview_blueprint(
    const Building& building, const PieceRegistry& registry,
    const Blueprint& bp, Vec3 origin, float origin_yaw_deg,
    const physics::HeightfieldGrid* terrain = nullptr) {
  BlueprintPreview out;
  BuildError err = BuildError::None;
  out.material_totals =
      blueprint_material_totals(bp, registry, &err);
  out.per_piece.resize(bp.pieces.size());
  if (err != BuildError::None) {
    for (auto& p : out.per_piece) {
      p.valid = false;
      p.error = err;
      p.reason = build_error_name(err);
    }
    return out;
  }
  std::vector<std::size_t> order(bp.pieces.size());
  for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
  std::sort(order.begin(), order.end(), [&](std::size_t a,
                                            std::size_t b) {
    return bp.pieces[a].rel_position.y <
           bp.pieces[b].rel_position.y;
  });
  Building sim = building;
  out.all_valid = true;
  for (std::size_t idx : order) {
    const auto& p = bp.pieces[idx];
    PlacementRequest req;
    req.def_id = p.def_id;
    req.position =
        origin + detail::rotate_yaw(p.rel_position,
                                    origin_yaw_deg);
    req.yaw_deg = p.rel_yaw_deg + origin_yaw_deg;
    req.mode = PlacementMode::Free;  // exact blueprint transform
    PlaceResult placed = sim.place(req, nullptr, terrain);
    out.per_piece[idx] = placed.preview;
    if (placed.error != BuildError::None) {
      out.per_piece[idx].valid = false;
      out.per_piece[idx].error = placed.error;
      out.per_piece[idx].reason = build_error_name(placed.error);
      out.all_valid = false;
    }
  }
  return out;
}

struct BlueprintPlaceResult {
  BuildError error = BuildError::None;
  std::size_t failing_index = 0;
  std::vector<std::uint32_t> piece_ids;
  std::vector<MaterialCost> shortfall;
};

// All-or-nothing blueprint placement with material spend.
inline BlueprintPlaceResult place_blueprint(
    Building& building, const PieceRegistry& registry,
    const Blueprint& bp, Vec3 origin, float origin_yaw_deg,
    gameplay::Inventory* inventory = nullptr,
    const physics::HeightfieldGrid* terrain = nullptr) {
  BlueprintPlaceResult out;
  if (bp.pieces.empty()) {
    out.error = BuildError::InvalidBlueprint;
    return out;
  }
  BuildError err = BuildError::None;
  const auto totals =
      blueprint_material_totals(bp, registry, &err);
  if (err != BuildError::None) {
    out.error = err;
    return out;
  }
  if (inventory) {
    for (const auto& c : totals) {
      const std::int64_t held = inventory->count_of(c.item_id);
      if (held < c.count)
        out.shortfall.push_back({c.item_id, c.count - held});
    }
    if (!out.shortfall.empty()) {
      out.error = BuildError::InsufficientMaterials;
      return out;
    }
  }
  std::vector<std::size_t> order(bp.pieces.size());
  for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
  std::sort(order.begin(), order.end(), [&](std::size_t a,
                                            std::size_t b) {
    return bp.pieces[a].rel_position.y <
           bp.pieces[b].rel_position.y;
  });
  Building sim = building;
  std::vector<std::uint32_t> ids(bp.pieces.size(), 0);
  for (std::size_t idx : order) {
    const auto& p = bp.pieces[idx];
    PlacementRequest req;
    req.def_id = p.def_id;
    req.position =
        origin + detail::rotate_yaw(p.rel_position,
                                    origin_yaw_deg);
    req.yaw_deg = p.rel_yaw_deg + origin_yaw_deg;
    req.mode = PlacementMode::Free;
    PlaceResult placed = sim.place(req, nullptr, terrain);
    if (placed.error != BuildError::None) {
      out.error = placed.error;
      out.failing_index = idx;
      return out;  // original building untouched
    }
    ids[idx] = placed.piece_id;
  }
  if (inventory)
    for (const auto& c : totals)
      inventory->remove(c.item_id, c.count);
  building = sim;
  out.piece_ids = std::move(ids);
  return out;
}

// Deterministic text serialization (not a save format;
// versioned header, named parse rejection).
inline std::string serialize_blueprint(const Blueprint& bp) {
  std::ostringstream os;
  os << "WFBLUEPRINT 1\n";
  os << "name " << bp.name << "\n";
  char buf[256];
  for (const auto& p : bp.pieces) {
    std::snprintf(buf, sizeof(buf),
                  "piece %s %.4f %.4f %.4f %.4f\n",
                  p.def_id.c_str(),
                  static_cast<double>(p.rel_position.x),
                  static_cast<double>(p.rel_position.y),
                  static_cast<double>(p.rel_position.z),
                  static_cast<double>(p.rel_yaw_deg));
    os << buf;
  }
  return os.str();
}

inline BuildError parse_blueprint(const std::string& text,
                                  Blueprint& out) {
  std::istringstream is(text);
  std::string line;
  if (!std::getline(is, line) || line != "WFBLUEPRINT 1")
    return BuildError::InvalidBlueprint;
  Blueprint bp;
  bool have_name = false;
  while (std::getline(is, line)) {
    if (line.empty()) continue;
    std::istringstream ls(line);
    std::string tag;
    ls >> tag;
    if (tag == "name") {
      std::string rest;
      std::getline(ls, rest);
      const std::size_t first = rest.find_first_not_of(' ');
      bp.name = first == std::string::npos
                    ? ""
                    : rest.substr(first);
      have_name = true;
    } else if (tag == "piece") {
      BlueprintPiece p;
      double x, y, z, yaw;
      if (!(ls >> p.def_id >> x >> y >> z >> yaw) ||
          p.def_id.empty() || !std::isfinite(x) ||
          !std::isfinite(y) || !std::isfinite(z) ||
          !std::isfinite(yaw))
        return BuildError::InvalidBlueprint;
      p.rel_position = {static_cast<float>(x),
                        static_cast<float>(y),
                        static_cast<float>(z)};
      p.rel_yaw_deg = static_cast<float>(yaw);
      bp.pieces.push_back(std::move(p));
    } else {
      return BuildError::InvalidBlueprint;
    }
  }
  if (!have_name || bp.pieces.empty())
    return BuildError::InvalidBlueprint;
  out = std::move(bp);
  return BuildError::None;
}

}  // namespace wf::build
