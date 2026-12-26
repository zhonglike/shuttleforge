#pragma once

// Shuttleforge editor step 15 (sixty-fifth cut,
// 2026-12-26): building panel, data layer. Building
// components (foundation / wall / floor / roof /
// door / window / stair / column / beam) are
// authored on an integer snap grid with a material,
// a cell position and size, a quarter-turn rotation
// and an optional supporting component. Every field
// is range-checked and structural rules are refused
// by name: kind/material contradictions (a glass
// foundation, a thatch beam), overlapping cell
// volumes, dangling support references, a raised
// component with no support, a support whose top is
// not exactly under the component or whose footprint
// does not overlap, a roof resting on a door, a
// building with components but no foundation, and a
// tower too slender for its foundation footprint.
// Edits are transactional: a refused edit leaves
// the panel untouched, and removing a component
// still supporting others is refused by name. The
// material bill and stability report are
// deterministic arithmetic over the authored cells.
//
// Caliber, in plain fields: built=false everywhere.
// Nothing here places a component in a scene, runs
// structural physics, or writes files; build is
// refused by name. Header-only; real-window panel
// rendering and real building placement
// NOT_VERIFIED.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace wf::editor::building65 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealBuildingPlacementVerified = false;
inline constexpr std::size_t kMaxComponents = 4096;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr float kMinSnapGridM = 0.05f;
inline constexpr float kMaxSnapGridM = 10.0f;
inline constexpr std::int32_t kMaxCellCoord = 10000;
inline constexpr std::int32_t kMaxCellSize = 64;
inline constexpr std::int32_t kMaxTopCell = 256;
// A structure may rise at most this many cells per
// cell of foundation footprint width (authoring
// slenderness gate, not structural engineering).
inline constexpr float kMaxSlenderness = 6.0f;

enum class ComponentKind {
  Foundation,
  Wall,
  Floor,
  Roof,
  Door,
  Window,
  Stair,
  Column,
  Beam,
};

inline const char* component_kind_name(ComponentKind kind) {
  switch (kind) {
    case ComponentKind::Foundation: return "foundation";
    case ComponentKind::Wall: return "wall";
    case ComponentKind::Floor: return "floor";
    case ComponentKind::Roof: return "roof";
    case ComponentKind::Door: return "door";
    case ComponentKind::Window: return "window";
    case ComponentKind::Stair: return "stair";
    case ComponentKind::Column: return "column";
    case ComponentKind::Beam: return "beam";
  }
  return "unknown";
}

enum class Material {
  Wood,
  Stone,
  Brick,
  Concrete,
  Steel,
  Glass,
  Thatch,
};

inline const char* material_name(Material material) {
  switch (material) {
    case Material::Wood: return "wood";
    case Material::Stone: return "stone";
    case Material::Brick: return "brick";
    case Material::Concrete: return "concrete";
    case Material::Steel: return "steel";
    case Material::Glass: return "glass";
    case Material::Thatch: return "thatch";
  }
  return "unknown";
}

struct Component {
  std::string id;
  ComponentKind kind = ComponentKind::Wall;
  Material material = Material::Wood;
  // Snap-grid cell position of the minimum corner;
  // y is up, ground level is y == 0.
  std::int32_t cell_x = 0;
  std::int32_t cell_y = 0;
  std::int32_t cell_z = 0;
  // Size in cells before rotation.
  std::int32_t size_x = 1;
  std::int32_t size_y = 1;
  std::int32_t size_z = 1;
  // Quarter turns only: 0 / 90 / 180 / 270 degrees.
  std::int32_t rotation_deg = 0;
  // Component directly underneath; empty = resting
  // on the ground (only allowed at cell_y == 0).
  std::string support_id;
  bool operator==(const Component& o) const {
    return id == o.id && kind == o.kind &&
           material == o.material && cell_x == o.cell_x &&
           cell_y == o.cell_y && cell_z == o.cell_z &&
           size_x == o.size_x && size_y == o.size_y &&
           size_z == o.size_z &&
           rotation_deg == o.rotation_deg &&
           support_id == o.support_id;
  }
};

// Footprint after rotation: a quarter turn swaps
// the x / z extents. Height never changes.
inline std::int32_t footprint_x(const Component& component) {
  return (component.rotation_deg == 90 ||
          component.rotation_deg == 270)
             ? component.size_z
             : component.size_x;
}
inline std::int32_t footprint_z(const Component& component) {
  return (component.rotation_deg == 90 ||
          component.rotation_deg == 270)
             ? component.size_x
             : component.size_z;
}
inline std::int32_t top_cell(const Component& component) {
  return component.cell_y + component.size_y;
}
inline std::int64_t volume_cells(const Component& component) {
  return static_cast<std::int64_t>(component.size_x) *
         component.size_y * component.size_z;
}

struct BuildingPanel {
  // World size of one snap-grid cell, metres.
  float snap_grid_m = 1.0f;
  std::vector<Component> components;
  // Plain caliber: authoring data only, nothing has
  // been placed / built from it.
  bool built = false;
  const Component* find_component(const std::string& id) const {
    for (const Component& entry : components)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  bool operator==(const BuildingPanel& o) const {
    return snap_grid_m == o.snap_grid_m &&
           components == o.components && built == o.built;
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
inline bool overlaps(const Component& a, const Component& b) {
  return a.cell_x < b.cell_x + footprint_x(b) &&
         b.cell_x < a.cell_x + footprint_x(a) &&
         a.cell_y < top_cell(b) && b.cell_y < top_cell(a) &&
         a.cell_z < b.cell_z + footprint_z(b) &&
         b.cell_z < a.cell_z + footprint_z(a);
}
inline bool footprint_overlaps(const Component& a,
                               const Component& b) {
  return a.cell_x < b.cell_x + footprint_x(b) &&
         b.cell_x < a.cell_x + footprint_x(a) &&
         a.cell_z < b.cell_z + footprint_z(b) &&
         b.cell_z < a.cell_z + footprint_z(a);
}
}  // namespace detail

// Kind/material authoring compatibility.
inline bool material_allowed(ComponentKind kind,
                             Material material) {
  switch (kind) {
    case ComponentKind::Foundation:
      return material == Material::Stone ||
             material == Material::Brick ||
             material == Material::Concrete;
    case ComponentKind::Window:
      return material == Material::Glass ||
             material == Material::Wood ||
             material == Material::Steel;
    case ComponentKind::Roof:
      return material != Material::Glass;
    case ComponentKind::Beam:
    case ComponentKind::Column:
    case ComponentKind::Stair:
      return material != Material::Glass &&
             material != Material::Thatch;
    case ComponentKind::Wall:
    case ComponentKind::Floor:
    case ComponentKind::Door:
      return material != Material::Glass &&
             material != Material::Thatch;
  }
  return false;
}

// Single-component fields only; overlap / support /
// whole-structure rules are checked in
// validate_panel.
inline std::string validate_component(
    const Component& component) {
  if (!detail::valid_id(component.id))
    return "BuildingComponentIdInvalid:id=" + component.id;
  const std::string where = "id=" + component.id;
  const std::string kind =
      std::string(":kind=") +
      component_kind_name(component.kind);
  if (!material_allowed(component.kind, component.material))
    return "BuildingMaterialContradiction:" + where + kind +
           ":material=" + material_name(component.material);
  const auto coord = [&where](const char* name,
                              std::int32_t value,
                              std::int32_t lo) {
    if (value >= lo && value <= kMaxCellCoord)
      return std::string();
    return std::string("BuildingCellOutOfRange:") + where +
           ":" + name + "=" + std::to_string(value) +
           ":range=" + std::to_string(lo) + ".." +
           std::to_string(kMaxCellCoord);
  };
  std::string err;
  if (!(err = coord("cell_x", component.cell_x, -kMaxCellCoord))
           .empty())
    return err;
  if (!(err = coord("cell_y", component.cell_y, 0)).empty())
    return err;
  if (!(err = coord("cell_z", component.cell_z, -kMaxCellCoord))
           .empty())
    return err;
  const auto size = [&where](const char* name,
                             std::int32_t value) {
    if (value >= 1 && value <= kMaxCellSize)
      return std::string();
    return std::string("BuildingSizeOutOfRange:") + where +
           ":" + name + "=" + std::to_string(value) +
           ":range=1.." + std::to_string(kMaxCellSize);
  };
  if (!(err = size("size_x", component.size_x)).empty())
    return err;
  if (!(err = size("size_y", component.size_y)).empty())
    return err;
  if (!(err = size("size_z", component.size_z)).empty())
    return err;
  if (component.rotation_deg != 0 &&
      component.rotation_deg != 90 &&
      component.rotation_deg != 180 &&
      component.rotation_deg != 270)
    return "BuildingRotationNotQuarterTurn:" + where +
           ":rotation_deg=" +
           std::to_string(component.rotation_deg) +
           ":expected=0_or_90_or_180_or_270";
  if (top_cell(component) > kMaxTopCell)
    return "BuildingTopTooHigh:" + where + ":top_cell=" +
           std::to_string(top_cell(component)) + ":max=" +
           std::to_string(kMaxTopCell);
  if (!component.support_id.empty() &&
      !detail::valid_id(component.support_id))
    return "BuildingSupportIdInvalid:" + where +
           ":support_id=" + component.support_id;
  if (component.support_id == component.id)
    return "BuildingSupportSelf:" + where;
  // Per-kind shape rules.
  if (component.kind == ComponentKind::Foundation) {
    if (component.cell_y != 0)
      return "BuildingFoundationNotOnGround:" + where +
             ":cell_y=" + std::to_string(component.cell_y) +
             ":expected=0";
    if (!component.support_id.empty())
      return "BuildingFoundationHasSupport:" + where +
             ":support_id=" + component.support_id +
             ":expected=empty";
  }
  if (component.kind == ComponentKind::Door &&
      component.size_y < 2)
    return "BuildingDoorTooShort:" + where + ":size_y=" +
           std::to_string(component.size_y) + ":min=2";
  if (component.kind == ComponentKind::Stair &&
      component.size_x < 2 && component.size_z < 2)
    return "BuildingStairTooShort:" + where + ":size_x=" +
           std::to_string(component.size_x) + ":size_z=" +
           std::to_string(component.size_z) +
           ":expected=run_of_2_cells";
  if (component.cell_y > 0 && component.support_id.empty())
    return "BuildingUnsupported:" + where + kind +
           ":cell_y=" + std::to_string(component.cell_y) +
           ":support_id=empty";
  if (component.cell_y == 0 && !component.support_id.empty())
    return "BuildingGroundComponentHasSupport:" + where +
           ":support_id=" + component.support_id +
           ":expected=empty_at_ground";
  return "";
}

// Whole-panel validation: snap grid, every
// component, duplicate ids, cell overlaps, dangling
// / misaligned supports, foundation presence and
// the slenderness gate.
inline std::string validate_panel(const BuildingPanel& panel) {
  if (panel.built)
    return "BuildingBuiltInDataLayer:built=true:"
           "expected=false";
  if (!std::isfinite(panel.snap_grid_m) ||
      panel.snap_grid_m < kMinSnapGridM ||
      panel.snap_grid_m > kMaxSnapGridM)
    return "BuildingSnapGridOutOfRange:snap_grid_m=" +
           detail::fmt(panel.snap_grid_m) + ":range=" +
           detail::fmt(kMinSnapGridM) + ".." +
           detail::fmt(kMaxSnapGridM);
  if (panel.components.size() > kMaxComponents)
    return "BuildingComponentCountInvalid:count=" +
           std::to_string(panel.components.size()) + ":max=" +
           std::to_string(kMaxComponents);
  for (std::size_t i = 0; i < panel.components.size(); ++i) {
    const Component& component = panel.components[i];
    const std::string err = validate_component(component);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.components.size();
         ++j) {
      const Component& other = panel.components[j];
      if (other.id == component.id)
        return "BuildingComponentIdDuplicate:id=" + component.id;
      if (detail::overlaps(component, other))
        return "BuildingComponentOverlap:id=" + component.id +
               ":other_id=" + other.id;
    }
  }
  std::size_t foundations = 0;
  std::int64_t foundation_footprint = 0;
  std::int32_t max_top = 0;
  for (const Component& component : panel.components) {
    if (component.kind == ComponentKind::Foundation) {
      ++foundations;
      foundation_footprint +=
          static_cast<std::int64_t>(footprint_x(component)) *
          footprint_z(component);
    }
    if (top_cell(component) > max_top)
      max_top = top_cell(component);
    if (component.support_id.empty()) continue;
    const Component* support =
        panel.find_component(component.support_id);
    if (support == nullptr)
      return "BuildingSupportUnknown:id=" + component.id +
             ":support_id=" + component.support_id;
    if (top_cell(*support) != component.cell_y)
      return "BuildingSupportTopMismatch:id=" + component.id +
             ":cell_y=" + std::to_string(component.cell_y) +
             ":support_id=" + support->id + ":support_top=" +
             std::to_string(top_cell(*support));
    if (!detail::footprint_overlaps(component, *support))
      return "BuildingSupportFootprintDisjoint:id=" +
             component.id + ":support_id=" + support->id;
    if (component.kind == ComponentKind::Roof &&
        support->kind != ComponentKind::Wall &&
        support->kind != ComponentKind::Column &&
        support->kind != ComponentKind::Beam)
      return "BuildingRoofSupportContradiction:id=" +
             component.id + ":support_id=" + support->id +
             ":support_kind=" +
             component_kind_name(support->kind) +
             ":expected=wall_or_column_or_beam";
    if ((component.kind == ComponentKind::Door ||
         component.kind == ComponentKind::Window) &&
        support->kind == ComponentKind::Roof)
      return "BuildingOpeningOnRoof:id=" + component.id +
             ":kind=" + component_kind_name(component.kind) +
             ":support_id=" + support->id;
  }
  if (!panel.components.empty() && foundations == 0)
    return "BuildingNoFoundation:components=" +
           std::to_string(panel.components.size()) +
           ":foundations=0";
  if (foundations > 0) {
    const double width =
        std::sqrt(static_cast<double>(foundation_footprint));
    const double slenderness =
        static_cast<double>(max_top) / width;
    if (slenderness > static_cast<double>(kMaxSlenderness))
      return "BuildingTooSlender:max_top_cell=" +
             std::to_string(max_top) +
             ":foundation_footprint_cells=" +
             std::to_string(foundation_footprint) +
             ":slenderness=" +
             detail::fmt(static_cast<float>(slenderness)) +
             ":max=" + detail::fmt(kMaxSlenderness);
  }
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string set_snap_grid(BuildingPanel* panel,
                                 float snap_grid_m) {
  BuildingPanel next = *panel;
  next.snap_grid_m = snap_grid_m;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_component(BuildingPanel* panel,
                                 const Component& component) {
  BuildingPanel next = *panel;
  next.components.push_back(component);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_component(BuildingPanel* panel,
                                    const Component& component) {
  BuildingPanel next = *panel;
  bool found = false;
  for (Component& entry : next.components)
    if (entry.id == component.id) {
      entry = component;
      found = true;
    }
  if (!found) return "BuildingComponentUnknown:id=" + component.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_component(BuildingPanel* panel,
                                    const std::string& id) {
  if (panel->find_component(id) == nullptr)
    return "BuildingComponentUnknown:id=" + id;
  for (const Component& component : panel->components)
    if (component.support_id == id)
      return "BuildingComponentInUseAsSupport:id=" + id +
             ":component_id=" + component.id;
  BuildingPanel next = *panel;
  std::vector<Component> kept;
  for (const Component& entry : next.components)
    if (entry.id != id) kept.push_back(entry);
  next.components = kept;
  // Removing the last foundation under a remaining
  // structure is refused by whole-panel validation.
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

// World position of a component's minimum corner on
// the snap grid; arithmetic only, nothing is placed.
inline void world_position_m(const BuildingPanel& panel,
                             const Component& component,
                             float* x_m, float* y_m,
                             float* z_m) {
  *x_m = static_cast<float>(component.cell_x) * panel.snap_grid_m;
  *y_m = static_cast<float>(component.cell_y) * panel.snap_grid_m;
  *z_m = static_cast<float>(component.cell_z) * panel.snap_grid_m;
}

struct MaterialBillEntry {
  Material material = Material::Wood;
  std::size_t component_count = 0;
  std::int64_t volume_cells = 0;
  double volume_m3 = 0.0;
};

struct BuildingReport {
  std::string error;
  std::size_t component_count = 0;
  std::size_t foundation_count = 0;
  std::int64_t foundation_footprint_cells = 0;
  std::int32_t max_top_cell = 0;
  double height_m = 0.0;
  float slenderness = 0.0f;
  bool slenderness_warning = false;
  // Deterministic order: material enum order, only
  // materials actually used.
  std::vector<MaterialBillEntry> material_bill;
  // Plain caliber: arithmetic on authored cells, not
  // a structural simulation or a placed building.
  bool built = false;
  bool ok() const { return error.empty(); }
};

inline BuildingReport report_building(
    const BuildingPanel& panel) {
  BuildingReport report;
  report.error = validate_panel(panel);
  report.component_count = panel.components.size();
  const double cell_volume =
      static_cast<double>(panel.snap_grid_m) *
      panel.snap_grid_m * panel.snap_grid_m;
  for (const Component& component : panel.components) {
    if (component.kind == ComponentKind::Foundation) {
      ++report.foundation_count;
      report.foundation_footprint_cells +=
          static_cast<std::int64_t>(footprint_x(component)) *
          footprint_z(component);
    }
    if (top_cell(component) > report.max_top_cell)
      report.max_top_cell = top_cell(component);
  }
  report.height_m = static_cast<double>(report.max_top_cell) *
                    panel.snap_grid_m;
  if (report.foundation_footprint_cells > 0)
    report.slenderness =
        static_cast<float>(report.max_top_cell) /
        std::sqrt(static_cast<float>(
            report.foundation_footprint_cells));
  report.slenderness_warning =
      report.slenderness > kMaxSlenderness * 0.75f;
  const Material order[] = {Material::Wood, Material::Stone,
                            Material::Brick, Material::Concrete,
                            Material::Steel, Material::Glass,
                            Material::Thatch};
  for (Material material : order) {
    MaterialBillEntry entry;
    entry.material = material;
    for (const Component& component : panel.components)
      if (component.material == material) {
        ++entry.component_count;
        entry.volume_cells += volume_cells(component);
      }
    if (entry.component_count == 0) continue;
    entry.volume_m3 =
        static_cast<double>(entry.volume_cells) * cell_volume;
    report.material_bill.push_back(entry);
  }
  return report;
}

// Placing / building in a scene is outside the data
// layer and is refused by name.
inline std::string build(const BuildingPanel& panel) {
  return "BuildingBuildRefused:built=" +
         std::string(panel.built ? "true" : "false") +
         ":components=" +
         std::to_string(panel.components.size()) +
         ":real_building_placement=NOT_VERIFIED";
}

inline std::string describe_panel(const BuildingPanel& panel) {
  std::size_t foundations = 0, walls = 0, roofs = 0;
  for (const Component& component : panel.components) {
    if (component.kind == ComponentKind::Foundation)
      ++foundations;
    if (component.kind == ComponentKind::Wall) ++walls;
    if (component.kind == ComponentKind::Roof) ++roofs;
  }
  return "BuildingPanel components=" +
         std::to_string(panel.components.size()) +
         " foundations=" + std::to_string(foundations) +
         " walls=" + std::to_string(walls) +
         " roofs=" + std::to_string(roofs) +
         " snap_grid_m=" + detail::fmt(panel.snap_grid_m) +
         " built=false"
         " real_window=NOT_VERIFIED"
         " real_building_placement=NOT_VERIFIED";
}

}  // namespace wf::editor::building65
