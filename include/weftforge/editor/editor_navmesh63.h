#pragma once

// Shuttleforge editor step 13 (sixty-third cut,
// 2026-12-26): navmesh panel, data layer.
// Bake parameters (cell size/height, agent radius /
// height / max slope / max step height, bake bounds),
// areas (id, numeric area id, traversal cost, flags)
// and off-mesh links (endpoints, endpoint areas,
// bidirectional flag, radius) are validated field by
// field; every illegal value is refused by name with
// the entry id and the offending field, never clamped
// silently. Edits (set params, add / update / remove
// area, add / update / remove link) are transactional:
// a refused edit leaves the panel untouched. Removing
// an area still referenced by a link is refused by
// name; a link pointing at an unknown area is a named
// dangling-area refusal.
//
// Adaptation, not a rewrite: the runtime navigation
// layer is wf::ai::NavGrid in framework/ai_behavior.h
// (grid A* over a heightfield, slope-gated walkable
// cells); it has no voxel bake, no areas and no
// off-mesh links, so this panel only records the
// authoring data a future baker would consume and
// estimates the bake grid from bounds / cell size.
// make_bake_plan is a readiness gate only: it never
// bakes, registers nothing with the runtime, and the
// plan carries registered=false / baked=false in
// plain fields. Header-only; real-window panel
// rendering and real navmesh baking / pathfinding on
// a baked mesh NOT_VERIFIED. Nothing here voxelizes,
// pathfinds, or writes files.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace wf::editor::navmesh63 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealBakeVerified = false;
inline constexpr std::size_t kMaxAreas = 256;
inline constexpr std::size_t kMaxLinks = 4096;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr float kMinCellSize = 0.01f;
inline constexpr float kMaxCellSize = 10.0f;
inline constexpr float kMaxAgentRadius = 10.0f;
inline constexpr float kMaxAgentHeight = 20.0f;
inline constexpr float kMaxSlopeDeg = 89.0f;
inline constexpr float kMaxAreaCost = 1000.0f;
inline constexpr float kMaxLinkRadius = 10.0f;
inline constexpr float kMaxBoundsExtent = 100000.0f;
// Readiness-gate cap on the estimated voxel count; a
// plan above it is refused by name instead of being
// handed to a baker that would exhaust memory.
inline constexpr std::uint64_t kMaxEstimatedVoxels =
    512ull * 1024ull * 1024ull;

// Area flag bits. Unknown bits are refused by name so
// a typo never becomes a silently ignored flag.
enum AreaFlags : std::uint32_t {
  AreaFlagNone = 0,
  AreaFlagWalkable = 1u << 0,
  AreaFlagSwim = 1u << 1,
  AreaFlagDoor = 1u << 2,
  AreaFlagJump = 1u << 3,
  AreaFlagDisabled = 1u << 4,
};
inline constexpr std::uint32_t kKnownAreaFlags =
    AreaFlagWalkable | AreaFlagSwim | AreaFlagDoor |
    AreaFlagJump | AreaFlagDisabled;

struct Point3 {
  float x = 0.0f, y = 0.0f, z = 0.0f;
  bool operator==(const Point3& o) const {
    return x == o.x && y == o.y && z == o.z;
  }
};

struct BakeParams {
  float cell_size = 0.3f;    // xz voxel size, metres
  float cell_height = 0.2f;  // y voxel size, metres
  float agent_radius = 0.6f;
  float agent_height = 1.8f;
  float agent_max_slope_deg = 45.0f;
  float agent_max_step_height = 0.4f;
  // Bake volume; min must be strictly below max on
  // every axis.
  Point3 bounds_min{-50.0f, 0.0f, -50.0f};
  Point3 bounds_max{50.0f, 20.0f, 50.0f};
  bool operator==(const BakeParams& o) const {
    return cell_size == o.cell_size &&
           cell_height == o.cell_height &&
           agent_radius == o.agent_radius &&
           agent_height == o.agent_height &&
           agent_max_slope_deg == o.agent_max_slope_deg &&
           agent_max_step_height ==
               o.agent_max_step_height &&
           bounds_min == o.bounds_min &&
           bounds_max == o.bounds_max;
  }
};

struct Area {
  std::string id;
  // Numeric area type written into a baked mesh;
  // 0 is the null / unwalkable area and is refused
  // here so an authored area always means something.
  std::uint32_t area_id = 1;
  // Traversal cost multiplier, >= 1 keeps pathfinding
  // heuristics admissible; below 1 is refused.
  float cost = 1.0f;
  std::uint32_t flags = AreaFlagWalkable;
  bool operator==(const Area& o) const {
    return id == o.id && area_id == o.area_id &&
           cost == o.cost && flags == o.flags;
  }
};

struct OffMeshLink {
  std::string id;
  Point3 start;
  Point3 end;
  // Area ids (Area::id) the endpoints land on; both
  // must exist in the panel.
  std::string start_area_id;
  std::string end_area_id;
  bool bidirectional = true;
  // Endpoint snap radius, metres.
  float radius = 0.5f;
  bool operator==(const OffMeshLink& o) const {
    return id == o.id && start == o.start && end == o.end &&
           start_area_id == o.start_area_id &&
           end_area_id == o.end_area_id &&
           bidirectional == o.bidirectional &&
           radius == o.radius;
  }
};

struct NavmeshPanel {
  BakeParams params;
  std::vector<Area> areas;
  std::vector<OffMeshLink> links;
  const Area* find_area(const std::string& id) const {
    for (const Area& area : areas)
      if (area.id == id) return &area;
    return nullptr;
  }
  const OffMeshLink* find_link(const std::string& id) const {
    for (const OffMeshLink& link : links)
      if (link.id == id) return &link;
    return nullptr;
  }
  bool operator==(const NavmeshPanel& o) const {
    return params == o.params && areas == o.areas &&
           links == o.links;
  }
};

namespace detail {
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline std::string fmt(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%g",
                static_cast<double>(value));
  return buf;
}
inline bool finite_point(const Point3& point) {
  return std::isfinite(point.x) && std::isfinite(point.y) &&
         std::isfinite(point.z);
}
inline float distance(const Point3& a, const Point3& b) {
  const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
  return std::sqrt(dx * dx + dy * dy + dz * dz);
}
}  // namespace detail

inline std::string validate_params(const BakeParams& params) {
  const auto range = [](const char* name, float value,
                        float lo, float hi) {
    if (!std::isfinite(value) || value < lo || value > hi)
      return std::string("NavBakeParamOutOfRange:") + name +
             "=" + detail::fmt(value) + ":range=" +
             detail::fmt(lo) + ".." + detail::fmt(hi);
    return std::string();
  };
  std::string err;
  if (!(err = range("cell_size", params.cell_size,
                    kMinCellSize, kMaxCellSize))
           .empty())
    return err;
  if (!(err = range("cell_height", params.cell_height,
                    kMinCellSize, kMaxCellSize))
           .empty())
    return err;
  if (!(err = range("agent_radius", params.agent_radius,
                    kMinCellSize, kMaxAgentRadius))
           .empty())
    return err;
  if (!(err = range("agent_height", params.agent_height,
                    kMinCellSize, kMaxAgentHeight))
           .empty())
    return err;
  if (!(err = range("agent_max_slope_deg",
                    params.agent_max_slope_deg, 0.0f,
                    kMaxSlopeDeg))
           .empty())
    return err;
  if (!(err = range("agent_max_step_height",
                    params.agent_max_step_height, 0.0f,
                    kMaxAgentHeight))
           .empty())
    return err;
  // Cross-field rules a baker would silently mis-handle.
  if (params.cell_size > params.agent_radius)
    return "NavCellSizeExceedsAgentRadius:cell_size=" +
           detail::fmt(params.cell_size) +
           ":agent_radius=" +
           detail::fmt(params.agent_radius);
  if (params.cell_height > params.agent_height)
    return "NavCellHeightExceedsAgentHeight:cell_height=" +
           detail::fmt(params.cell_height) +
           ":agent_height=" +
           detail::fmt(params.agent_height);
  if (params.agent_max_step_height >= params.agent_height)
    return "NavStepHeightNotBelowAgentHeight:"
           "agent_max_step_height=" +
           detail::fmt(params.agent_max_step_height) +
           ":agent_height=" +
           detail::fmt(params.agent_height);
  if (!detail::finite_point(params.bounds_min) ||
      !detail::finite_point(params.bounds_max))
    return "NavBakeBoundsNotFinite";
  struct Axis {
    const char* name;
    float lo, hi;
  };
  const Axis axes[] = {
      {"x", params.bounds_min.x, params.bounds_max.x},
      {"y", params.bounds_min.y, params.bounds_max.y},
      {"z", params.bounds_min.z, params.bounds_max.z},
  };
  for (const Axis& axis : axes) {
    if (!(axis.lo < axis.hi))
      return std::string("NavBakeBoundsInverted:axis=") +
             axis.name + ":min=" + detail::fmt(axis.lo) +
             ":max=" + detail::fmt(axis.hi);
    if (axis.hi - axis.lo > kMaxBoundsExtent)
      return std::string("NavBakeBoundsTooLarge:axis=") +
             axis.name +
             ":extent=" + detail::fmt(axis.hi - axis.lo) +
             ":max=" + detail::fmt(kMaxBoundsExtent);
  }
  return "";
}

inline std::string validate_area(const Area& area) {
  if (!detail::valid_id(area.id))
    return "NavAreaIdInvalid:id=" + area.id;
  const std::string where = "id=" + area.id;
  if (area.area_id == 0)
    return "NavAreaNumericIdReserved:" + where +
           ":area_id=0:reserved=null_area";
  if (!std::isfinite(area.cost) || area.cost < 1.0f ||
      area.cost > kMaxAreaCost)
    return "NavAreaCostOutOfRange:" + where +
           ":cost=" + detail::fmt(area.cost) +
           ":range=1.." + detail::fmt(kMaxAreaCost);
  if ((area.flags & ~kKnownAreaFlags) != 0)
    return "NavAreaFlagsUnknown:" + where + ":flags=" +
           std::to_string(area.flags);
  if ((area.flags & AreaFlagWalkable) != 0 &&
      (area.flags & AreaFlagDisabled) != 0)
    return "NavAreaFlagsContradictory:" + where +
           ":flags=walkable+disabled";
  return "";
}

inline std::string validate_link(const OffMeshLink& link) {
  if (!detail::valid_id(link.id))
    return "NavLinkIdInvalid:id=" + link.id;
  const std::string where = "id=" + link.id;
  if (!detail::valid_id(link.start_area_id))
    return "NavLinkStartAreaIdInvalid:" + where +
           ":start_area_id=" + link.start_area_id;
  if (!detail::valid_id(link.end_area_id))
    return "NavLinkEndAreaIdInvalid:" + where +
           ":end_area_id=" + link.end_area_id;
  if (!detail::finite_point(link.start))
    return "NavLinkStartNotFinite:" + where;
  if (!detail::finite_point(link.end))
    return "NavLinkEndNotFinite:" + where;
  if (!std::isfinite(link.radius) || link.radius <= 0.0f ||
      link.radius > kMaxLinkRadius)
    return "NavLinkRadiusOutOfRange:" + where +
           ":radius=" + detail::fmt(link.radius) +
           ":range=0.." + detail::fmt(kMaxLinkRadius) +
           ":exclusive_low=true";
  const float length = detail::distance(link.start, link.end);
  if (length <= link.radius)
    return "NavLinkEndpointsTooClose:" + where +
           ":length=" + detail::fmt(length) +
           ":radius=" + detail::fmt(link.radius);
  return "";
}

// Whole-panel validation: params, caps, every area and
// link, duplicate ids (string and numeric), and link
// endpoint areas existing (dangling areas named).
inline std::string validate_panel(const NavmeshPanel& panel) {
  const std::string params_err = validate_params(panel.params);
  if (!params_err.empty()) return params_err;
  if (panel.areas.size() > kMaxAreas)
    return "NavAreaCountInvalid:count=" +
           std::to_string(panel.areas.size()) + ":max=" +
           std::to_string(kMaxAreas);
  if (panel.links.size() > kMaxLinks)
    return "NavLinkCountInvalid:count=" +
           std::to_string(panel.links.size()) + ":max=" +
           std::to_string(kMaxLinks);
  for (std::size_t i = 0; i < panel.areas.size(); ++i) {
    const Area& area = panel.areas[i];
    const std::string err = validate_area(area);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.areas.size(); ++j) {
      if (panel.areas[j].id == area.id)
        return "NavAreaIdDuplicate:id=" + area.id;
      if (panel.areas[j].area_id == area.area_id)
        return "NavAreaNumericIdDuplicate:id=" + area.id +
               ":area_id=" + std::to_string(area.area_id) +
               ":other_id=" + panel.areas[j].id;
    }
  }
  for (std::size_t i = 0; i < panel.links.size(); ++i) {
    const OffMeshLink& link = panel.links[i];
    const std::string err = validate_link(link);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.links.size(); ++j)
      if (panel.links[j].id == link.id)
        return "NavLinkIdDuplicate:id=" + link.id;
    if (panel.find_area(link.start_area_id) == nullptr)
      return "NavLinkAreaUnknown:id=" + link.id +
             ":endpoint=start:start_area_id=" +
             link.start_area_id;
    if (panel.find_area(link.end_area_id) == nullptr)
      return "NavLinkAreaUnknown:id=" + link.id +
             ":endpoint=end:end_area_id=" + link.end_area_id;
  }
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string set_params(NavmeshPanel* panel,
                              const BakeParams& params) {
  NavmeshPanel next = *panel;
  next.params = params;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_area(NavmeshPanel* panel,
                            const Area& area) {
  NavmeshPanel next = *panel;
  next.areas.push_back(area);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_area(NavmeshPanel* panel,
                               const Area& area) {
  NavmeshPanel next = *panel;
  bool found = false;
  for (Area& entry : next.areas)
    if (entry.id == area.id) {
      entry = area;
      found = true;
    }
  if (!found) return "NavAreaUnknown:id=" + area.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
// Removing an area a link still points at is refused
// by name; remove or retarget the link first. There
// is no silent cascade.
inline std::string remove_area(NavmeshPanel* panel,
                               const std::string& id) {
  if (panel->find_area(id) == nullptr)
    return "NavAreaUnknown:id=" + id;
  for (const OffMeshLink& link : panel->links)
    if (link.start_area_id == id || link.end_area_id == id)
      return "NavAreaInUseByLink:id=" + id +
             ":link_id=" + link.id;
  NavmeshPanel next = *panel;
  std::vector<Area> kept;
  for (const Area& entry : next.areas)
    if (entry.id != id) kept.push_back(entry);
  next.areas = kept;
  *panel = next;
  return "";
}
inline std::string add_link(NavmeshPanel* panel,
                            const OffMeshLink& link) {
  NavmeshPanel next = *panel;
  next.links.push_back(link);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_link(NavmeshPanel* panel,
                               const OffMeshLink& link) {
  NavmeshPanel next = *panel;
  bool found = false;
  for (OffMeshLink& entry : next.links)
    if (entry.id == link.id) {
      entry = link;
      found = true;
    }
  if (!found) return "NavLinkUnknown:id=" + link.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_link(NavmeshPanel* panel,
                               const std::string& id) {
  if (panel->find_link(id) == nullptr)
    return "NavLinkUnknown:id=" + id;
  NavmeshPanel next = *panel;
  std::vector<OffMeshLink> kept;
  for (const OffMeshLink& entry : next.links)
    if (entry.id != id) kept.push_back(entry);
  next.links = kept;
  *panel = next;
  return "";
}

struct BakePlan {
  std::string error;
  // Estimated voxel grid over the bake bounds.
  std::uint64_t cells_x = 0, cells_y = 0, cells_z = 0;
  std::uint64_t estimated_voxels = 0;
  std::size_t walkable_areas = 0;
  std::size_t link_count = 0;
  std::size_t bidirectional_links = 0;
  // Plain caliber: a plan is not a bake and nothing
  // was registered with any runtime navigation.
  bool registered = false;
  bool baked = false;
  bool ok() const { return error.empty(); }
};

// Readiness gate only. Refuses by name when the panel
// is invalid, has no areas, has no walkable area, or
// the estimated voxel grid exceeds the cap. Never
// bakes: registered/baked stay false on success too.
inline BakePlan make_bake_plan(const NavmeshPanel& panel) {
  BakePlan plan;
  plan.error = validate_panel(panel);
  if (!plan.error.empty()) return plan;
  if (panel.areas.empty()) {
    plan.error = "NavBakeNoAreas:areas=0";
    return plan;
  }
  for (const Area& area : panel.areas)
    if ((area.flags & AreaFlagWalkable) != 0 &&
        (area.flags & AreaFlagDisabled) == 0)
      ++plan.walkable_areas;
  if (plan.walkable_areas == 0) {
    plan.error = "NavBakeNoWalkableArea:areas=" +
                 std::to_string(panel.areas.size());
    return plan;
  }
  const BakeParams& params = panel.params;
  const auto cells = [](float extent, float cell) {
    return static_cast<std::uint64_t>(
        std::ceil(static_cast<double>(extent) /
                  static_cast<double>(cell)));
  };
  plan.cells_x = cells(params.bounds_max.x -
                           params.bounds_min.x,
                       params.cell_size);
  plan.cells_y = cells(params.bounds_max.y -
                           params.bounds_min.y,
                       params.cell_height);
  plan.cells_z = cells(params.bounds_max.z -
                           params.bounds_min.z,
                       params.cell_size);
  // Overflow-safe product against the cap.
  const std::uint64_t xz = plan.cells_x * plan.cells_z;
  if (plan.cells_y != 0 &&
      xz > kMaxEstimatedVoxels / plan.cells_y) {
    plan.error =
        "NavBakeEstimateTooLarge:cells_x=" +
        std::to_string(plan.cells_x) + ":cells_y=" +
        std::to_string(plan.cells_y) + ":cells_z=" +
        std::to_string(plan.cells_z) + ":max_voxels=" +
        std::to_string(kMaxEstimatedVoxels);
    plan.estimated_voxels = 0;
    return plan;
  }
  plan.estimated_voxels = xz * plan.cells_y;
  plan.link_count = panel.links.size();
  for (const OffMeshLink& link : panel.links)
    if (link.bidirectional) ++plan.bidirectional_links;
  return plan;
}

// Executing a bake is outside the data layer and is
// refused by name, plan or no plan.
inline std::string execute_bake(const BakePlan& plan) {
  return "NavBakeExecutionRefused:registered=" +
         std::string(plan.registered ? "true" : "false") +
         ":baked=" + (plan.baked ? "true" : "false") +
         ":real_bake=NOT_VERIFIED";
}

inline std::string describe_panel(const NavmeshPanel& panel) {
  return "NavmeshPanel cell_size=" +
         detail::fmt(panel.params.cell_size) +
         " agent_radius=" +
         detail::fmt(panel.params.agent_radius) +
         " agent_height=" +
         detail::fmt(panel.params.agent_height) +
         " max_slope_deg=" +
         detail::fmt(panel.params.agent_max_slope_deg) +
         " areas=" + std::to_string(panel.areas.size()) +
         " links=" + std::to_string(panel.links.size()) +
         " registered=false baked=false"
         " real_window=NOT_VERIFIED"
         " real_bake=NOT_VERIFIED";
}

}  // namespace wf::editor::navmesh63
