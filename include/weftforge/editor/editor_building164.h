#pragma once

// Shuttleforge editor, 164th cut B group
// (2026-12-27): building / construction
// definition upgrade (building parts and
// structural-integrity data layer), mounted as
// a section of the existing Building panel
// (panels79 draw_building over building65, below
// the building65 component rows / selected
// component editor / report / footprint map),
// not a new panel: the Building panel already
// authors building65 components, so the upgraded
// definitions live beside them. Registry stays
// 68, the editor i18n table stays 114 entries
// and the CJK atlas merge stays 359 (English
// section copy, ripple zero asserted in tests).
// editor_app.cpp unchanged.
//
// What this adds over building65 (which authors
// flat snap-grid components with structural
// refusals only, no building definitions, no
// loads and no integrity figure):
//   - building definitions: id / name / category
//     (residential, commercial, industrial,
//     defense or infrastructure) with authored
//     parameters in stated legal domains, all
//     integer milli-units -- floors [1, 200],
//     footprint area in milli m^2
//     [1000, 1000000000] and height in milli m
//     [1000, 1000000]. A parameter outside its
//     legal domain is a ParameterOutOfRange
//     diagnostic, never clamped silently; an
//     edit that would author one is refused by
//     name. The category must also agree with
//     the numbers and parts that define it
//     (height at most residential 200 /
//     commercial 300 / industrial 100 / defense
//     60 / infrastructure 500 m, floors at most
//     60 / 100 / 20 / 20 / 10, industrial
//     footprint at least 100 m^2, defense parts
//     never glass or thatch), else
//     CategoryConflict;
//   - a part table per building: part id, kind
//     (foundation / wall / floor / roof / door /
//     window / stair / column / beam, the
//     building65 kinds), material (wood / stone
//     / brick / concrete / steel / glass /
//     thatch, the building65 materials), the id
//     of the part directly supporting it (empty
//     only for a foundation resting on the
//     ground), storey level [0, 200] and milli
//     parameters with stated legal domains --
//     width / depth in milli m [100, 200000],
//     height in milli m [100, 100000], load
//     capacity and dead load in milli kN
//     [0, 100000000] and durability in permille
//     [0, 1000]. Kind / material contradictions
//     (a glass or thatch foundation, beam or
//     column; a door or window carrying load; a
//     foundation above level 0; a roof at level
//     0) are PartConflict; a missing, unknown,
//     self, cyclic or non-structural (door /
//     window / roof) support, or a support above
//     the part it carries, is SupportBroken; a
//     part whose supported subtree dead load
//     exceeds its load capacity is
//     LoadOverLimit; duplicate part ids and
//     duplicate part signatures (same kind,
//     level, support and dimensions under a
//     second id) are named; a building with
//     parts but no foundation is NoFoundation,
//     one with no roof is NoRoof (infrastructure
//     is exempt: a pier or mast has no roof) and
//     a residential / commercial building with
//     no door is NoDoor;
//   - pure-function structural integrity: part /
//     foundation / roof counts, total dead load,
//     foundation load capacity, load ratio in
//     permille (total dead load over foundation
//     capacity), support-chain depth and the
//     count of parts whose support chain reaches
//     a foundation, and an integrity score in
//     permille (supported share minus half the
//     load ratio, capped), withheld by name
//     under a diagnostic that makes the figure
//     untrustworthy, never guessed. An empty
//     name does not withhold a figure. This is
//     authored-data arithmetic, not structural
//     engineering and not a simulation;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / shop158 /
//     craft159 / loot160 / buff161 / weather162 /
//     vehicle163 paradigm), 13 kinds: duplicate
//     building id, empty building name, parameter
//     out of range, category conflict, duplicate
//     part id, duplicate part, part conflict,
//     support broken, load over limit, no
//     foundation, no roof, no door and authored
//     capacity exceeded (building rows, parts
//     per building, dead load per building).
//     Each is named and can be healed one at a
//     time, strictly reducing the count, until
//     summary ok; placeholder heals are
//     disclosed in the healed line;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize164). Pre-existing
//     diagnostics never block unrelated edits or
//     heals; category and every building
//     parameter are authored atomically, and a
//     part's kind, material, support, level and
//     parameters are authored atomically, so no
//     intermediate diagnostic is created;
//     renaming a part rewrites support
//     references atomically;
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings /
//     count / shape / enum / number / range /
//     escape / missing-end / trailing text is
//     refused by name.
//
// Honest limits: runtime construction /
// placement simulation NOT_DONE (nothing here
// places a part in a scene, runs structural
// physics, collapses a building, spawns a
// building or touches a game world; definitions
// are authored data and pure functions only, and
// building65 built stays false), persistence
// NOT_DONE (serialize164 is canonical in-memory
// text, not a saved format), real window / real
// click / GPU NOT_VERIFIED. A3 unauthorized, no
// AiPolicy widened, no claim of surpassing UE.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

namespace wf::editor::building164 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInBuildingPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeConstructionDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredBuildingOnly = true;
inline constexpr std::size_t kAppPanelCount164 = 68;
inline constexpr std::size_t kI18nEntryCount164 = 114;
inline constexpr std::size_t kCjkMergeCount164 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxBuildings164 = 256;
inline constexpr std::size_t kMaxPartsPerBuilding164 = 512;
inline constexpr std::size_t kMaxIdLength164 = 64;
inline constexpr std::size_t kMaxPartIdLength164 = 48;
inline constexpr std::size_t kMaxNameLength164 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinFloors164 = 1;
inline constexpr std::int64_t kMaxFloors164 = 200;
inline constexpr std::int64_t kMinFootprintMilliM2164 = 1000;
inline constexpr std::int64_t kMaxFootprintMilliM2164 =
    1000000000;
inline constexpr std::int64_t kMinHeightMilliM164 = 1000;
inline constexpr std::int64_t kMaxHeightMilliM164 = 1000000;
inline constexpr std::int64_t kMaxLevel164 = 200;
inline constexpr std::int64_t kMinPartWidthMilliM164 = 100;
inline constexpr std::int64_t kMaxPartWidthMilliM164 = 200000;
inline constexpr std::int64_t kMinPartHeightMilliM164 = 100;
inline constexpr std::int64_t kMaxPartHeightMilliM164 = 100000;
inline constexpr std::int64_t kMaxLoadMilliKn164 = 100000000;
inline constexpr std::int64_t kMaxDurabilityPermille164 = 1000;
// Industrial footprint floor, milli m^2.
inline constexpr std::int64_t
    kMinIndustrialFootprintMilliM2164 = 100000;

enum class Category164 {
  Residential,
  Commercial,
  Industrial,
  Defense,
  Infrastructure,
};

inline const char* category_name164(Category164 category) {
  switch (category) {
    case Category164::Residential: return "residential";
    case Category164::Commercial: return "commercial";
    case Category164::Industrial: return "industrial";
    case Category164::Defense: return "defense";
    case Category164::Infrastructure:
      return "infrastructure";
  }
  return "residential";
}

// Per-category height cap, milli m.
inline std::int64_t height_cap_milli_m164(
    Category164 category) {
  switch (category) {
    case Category164::Residential: return 200000;
    case Category164::Commercial: return 300000;
    case Category164::Industrial: return 100000;
    case Category164::Defense: return 60000;
    case Category164::Infrastructure: return 500000;
  }
  return 200000;
}

// Per-category floor cap.
inline std::int64_t floors_cap164(Category164 category) {
  switch (category) {
    case Category164::Residential: return 60;
    case Category164::Commercial: return 100;
    case Category164::Industrial: return 20;
    case Category164::Defense: return 20;
    case Category164::Infrastructure: return 10;
  }
  return 60;
}

enum class PartKind164 {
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

inline const char* part_kind_name164(PartKind164 kind) {
  switch (kind) {
    case PartKind164::Foundation: return "foundation";
    case PartKind164::Wall: return "wall";
    case PartKind164::Floor: return "floor";
    case PartKind164::Roof: return "roof";
    case PartKind164::Door: return "door";
    case PartKind164::Window: return "window";
    case PartKind164::Stair: return "stair";
    case PartKind164::Column: return "column";
    case PartKind164::Beam: return "beam";
  }
  return "wall";
}

// Door / window / roof parts carry nothing: a
// part authored on top of one has a broken
// support chain (building65 refuses a roof
// resting on a door the same way).
inline bool part_can_support164(PartKind164 kind) {
  return kind != PartKind164::Door &&
         kind != PartKind164::Window &&
         kind != PartKind164::Roof;
}

enum class Material164 {
  Wood,
  Stone,
  Brick,
  Concrete,
  Steel,
  Glass,
  Thatch,
};

inline const char* material_name164(Material164 material) {
  switch (material) {
    case Material164::Wood: return "wood";
    case Material164::Stone: return "stone";
    case Material164::Brick: return "brick";
    case Material164::Concrete: return "concrete";
    case Material164::Steel: return "steel";
    case Material164::Glass: return "glass";
    case Material164::Thatch: return "thatch";
  }
  return "wood";
}

enum class DiagnosticKind164 {
  DuplicateBuildingId,
  EmptyBuildingName,
  ParameterOutOfRange,
  CategoryConflict,
  DuplicatePartId,
  DuplicatePart,
  PartConflict,
  SupportBroken,
  LoadOverLimit,
  NoFoundation,
  NoRoof,
  NoDoor,
  CapacityExceeded,
};

inline const char* diagnostic_kind_name164(
    DiagnosticKind164 kind) {
  switch (kind) {
    case DiagnosticKind164::DuplicateBuildingId:
      return "DuplicateBuildingId";
    case DiagnosticKind164::EmptyBuildingName:
      return "EmptyBuildingName";
    case DiagnosticKind164::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind164::CategoryConflict:
      return "CategoryConflict";
    case DiagnosticKind164::DuplicatePartId:
      return "DuplicatePartId";
    case DiagnosticKind164::DuplicatePart:
      return "DuplicatePart";
    case DiagnosticKind164::PartConflict:
      return "PartConflict";
    case DiagnosticKind164::SupportBroken:
      return "SupportBroken";
    case DiagnosticKind164::LoadOverLimit:
      return "LoadOverLimit";
    case DiagnosticKind164::NoFoundation:
      return "NoFoundation";
    case DiagnosticKind164::NoRoof: return "NoRoof";
    case DiagnosticKind164::NoDoor: return "NoDoor";
    case DiagnosticKind164::CapacityExceeded:
      return "CapacityExceeded";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err164(const char* name,
                          const std::string& detail) {
  return std::string("Building164") + name + ":" + detail;
}
inline bool valid_id164(const std::string& id,
                        std::size_t max_length) {
  if (id.empty() || id.size() > max_length) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline bool blank164(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free164(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp164(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Part164 {
  std::string id;
  PartKind164 kind = PartKind164::Wall;
  Material164 material = Material164::Wood;
  // Part directly underneath; empty = resting on
  // the ground (only a foundation may).
  std::string support_id;
  std::int64_t level = 0;  // storey, [0, 200]
  std::int64_t width_milli_m = 10000;
  std::int64_t depth_milli_m = 300;
  std::int64_t height_milli_m = 3000;
  std::int64_t load_capacity_milli_kn = 50000;
  std::int64_t dead_load_milli_kn = 3000;
  std::int64_t durability_permille = 800;
  bool operator==(const Part164& o) const {
    return id == o.id && kind == o.kind &&
           material == o.material &&
           support_id == o.support_id && level == o.level &&
           width_milli_m == o.width_milli_m &&
           depth_milli_m == o.depth_milli_m &&
           height_milli_m == o.height_milli_m &&
           load_capacity_milli_kn ==
               o.load_capacity_milli_kn &&
           dead_load_milli_kn == o.dead_load_milli_kn &&
           durability_permille == o.durability_permille;
  }
};

struct Building164 {
  std::string id;
  std::string name;
  Category164 category = Category164::Residential;
  std::int64_t floors = 2;
  std::int64_t footprint_milli_m2 = 80000;
  std::int64_t height_milli_m = 7000;
  std::vector<Part164> parts;
  const Part164* find_part(const std::string& part_id) const {
    for (const Part164& entry : parts)
      if (entry.id == part_id) return &entry;
    return nullptr;
  }
  bool operator==(const Building164& o) const {
    return id == o.id && name == o.name &&
           category == o.category && floors == o.floors &&
           footprint_milli_m2 == o.footprint_milli_m2 &&
           height_milli_m == o.height_milli_m &&
           parts == o.parts;
  }
};

struct State164 {
  std::size_t capacity = 64;  // authored building rows
  // Authored part bound per building.
  std::size_t max_parts_per_building = 64;
  // Authored dead-load bound per building, milli kN.
  std::int64_t max_dead_load_per_building_milli_kn =
      100000000;
  std::vector<Building164> buildings;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateBuildingId diagnostic, never used.
  const Building164* find_building(
      const std::string& id) const {
    for (const Building164& building : buildings)
      if (building.id == id) return &building;
    return nullptr;
  }
  bool operator==(const State164& o) const {
    return capacity == o.capacity &&
           max_parts_per_building ==
               o.max_parts_per_building &&
           max_dead_load_per_building_milli_kn ==
               o.max_dead_load_per_building_milli_kn &&
           buildings == o.buildings &&
           authored_only == o.authored_only;
  }
};

inline State164 make_default_state164() { return State164(); }

inline Part164 make_part164(
    const std::string& id, PartKind164 kind,
    Material164 material, const std::string& support_id,
    std::int64_t level, std::int64_t width_milli_m,
    std::int64_t depth_milli_m, std::int64_t height_milli_m,
    std::int64_t load_capacity_milli_kn,
    std::int64_t dead_load_milli_kn,
    std::int64_t durability_permille) {
  Part164 part;
  part.id = id;
  part.kind = kind;
  part.material = material;
  part.support_id = support_id;
  part.level = level;
  part.width_milli_m = width_milli_m;
  part.depth_milli_m = depth_milli_m;
  part.height_milli_m = height_milli_m;
  part.load_capacity_milli_kn = load_capacity_milli_kn;
  part.dead_load_milli_kn = dead_load_milli_kn;
  part.durability_permille = durability_permille;
  return part;
}

inline Building164 make_building164(
    const std::string& id, const std::string& name,
    Category164 category, std::int64_t floors,
    std::int64_t footprint_milli_m2,
    std::int64_t height_milli_m) {
  Building164 building;
  building.id = id;
  building.name = name;
  building.category = category;
  building.floors = floors;
  building.footprint_milli_m2 = footprint_milli_m2;
  building.height_milli_m = height_milli_m;
  return building;
}

// ---- Pure-function data layer ----------------------
// Pure functions of the authored rows. Distinct
// parts are first rows per part id; duplicate
// part rows never contribute. The support chain
// of a part follows support_id links; it reaches
// the ground only through a foundation with an
// empty support. Cycles and missing links end
// the chain without reaching a foundation.
inline std::vector<const Part164*> distinct_parts164(
    const Building164& building) {
  std::vector<const Part164*> out;
  std::set<std::string> seen;
  for (const Part164& part : building.parts)
    if (seen.insert(part.id).second) out.push_back(&part);
  return out;
}

inline std::size_t part_kind_count164(
    const Building164& building, PartKind164 kind) {
  std::size_t count = 0;
  for (const Part164* part : distinct_parts164(building))
    if (part->kind == kind) ++count;
  return count;
}

inline std::int64_t total_dead_load_milli_kn164(
    const Building164& building) {
  std::int64_t total = 0;
  for (const Part164* part : distinct_parts164(building))
    total += part->dead_load_milli_kn;
  return total;
}

inline std::int64_t foundation_capacity_milli_kn164(
    const Building164& building) {
  std::int64_t total = 0;
  for (const Part164* part : distinct_parts164(building))
    if (part->kind == PartKind164::Foundation)
      total += part->load_capacity_milli_kn;
  return total;
}

// Dead load of a part plus every distinct part
// resting on it directly or indirectly. The
// visited set makes cycles terminate; a part in
// a cycle counts each member once.
inline std::int64_t subtree_dead_load_milli_kn164(
    const Building164& building, const std::string& part_id) {
  std::set<std::string> visited;
  std::vector<std::string> stack;
  stack.push_back(part_id);
  std::int64_t total = 0;
  while (!stack.empty()) {
    const std::string current = stack.back();
    stack.pop_back();
    if (!visited.insert(current).second) continue;
    const Part164* part = building.find_part(current);
    if (part == nullptr) continue;
    total += part->dead_load_milli_kn;
    for (const Part164* child : distinct_parts164(building))
      if (child->support_id == current)
        stack.push_back(child->id);
  }
  return total;
}

// Support-chain depth: a foundation on the
// ground is depth 1, a part on it depth 2, and
// so on. Zero when the chain never reaches a
// grounded foundation (missing / cyclic /
// non-structural link).
inline std::size_t support_depth164(
    const Building164& building, const std::string& part_id) {
  std::set<std::string> visited;
  std::string current = part_id;
  std::size_t depth = 0;
  while (true) {
    if (!visited.insert(current).second) return 0;
    const Part164* part = building.find_part(current);
    if (part == nullptr) return 0;
    ++depth;
    if (part->kind == PartKind164::Foundation)
      return part->support_id.empty() ? depth : 0;
    if (part->support_id.empty()) return 0;
    const Part164* support =
        building.find_part(part->support_id);
    if (support == nullptr ||
        !part_can_support164(support->kind))
      return 0;
    current = part->support_id;
  }
}

inline std::size_t supported_part_count164(
    const Building164& building) {
  std::size_t count = 0;
  for (const Part164* part : distinct_parts164(building))
    if (support_depth164(building, part->id) > 0) ++count;
  return count;
}

inline std::size_t max_support_depth164(
    const Building164& building) {
  std::size_t deepest = 0;
  for (const Part164* part : distinct_parts164(building))
    deepest = std::max(
        deepest, support_depth164(building, part->id));
  return deepest;
}

// Total dead load over foundation capacity, in
// permille; zero when no foundation capacity is
// authored (that absence is the diagnostic, not
// a ratio).
inline std::int64_t load_ratio_permille164(
    const Building164& building) {
  const std::int64_t capacity =
      foundation_capacity_milli_kn164(building);
  if (capacity <= 0) return 0;
  return total_dead_load_milli_kn164(building) * 1000 /
         capacity;
}

// Integrity score in permille: the supported
// share of distinct parts, minus half the load
// ratio capped at 400, floored at zero. Authored
// arithmetic only, not structural engineering.
inline std::int64_t integrity_permille164(
    const Building164& building) {
  const std::size_t parts =
      distinct_parts164(building).size();
  if (parts == 0) return 0;
  const std::int64_t supported_share =
      static_cast<std::int64_t>(
          supported_part_count164(building)) *
      1000 / static_cast<std::int64_t>(parts);
  const std::int64_t load_penalty =
      std::min<std::int64_t>(400,
                             load_ratio_permille164(building) /
                                 2);
  const std::int64_t score = supported_share - load_penalty;
  return score < 0 ? 0 : score;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state164(const State164& state) {
  if (!state.authored_only)
    return detail::err164("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxBuildings164)
    return detail::err164(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_parts_per_building < 1 ||
      state.max_parts_per_building > kMaxPartsPerBuilding164)
    return detail::err164(
        "MaxPartsInvalid",
        "max_parts_per_building=" +
            std::to_string(state.max_parts_per_building));
  if (state.max_dead_load_per_building_milli_kn < 1 ||
      state.max_dead_load_per_building_milli_kn >
          2000000000LL)
    return detail::err164(
        "MaxDeadLoadInvalid",
        "max_dead_load_per_building_milli_kn=" +
            std::to_string(
                state.max_dead_load_per_building_milli_kn));
  if (state.buildings.size() > kMaxBuildings164)
    return detail::err164(
        "BuildingCountOverCap",
        "count=" + std::to_string(state.buildings.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -2000000000LL && value <= 2000000000LL;
  };
  for (const Building164& building : state.buildings) {
    if (!detail::valid_id164(building.id, kMaxIdLength164))
      return detail::err164("BuildingIdInvalid",
                            "id=" + building.id);
    if (building.name.size() > kMaxNameLength164 ||
        !detail::control_free164(building.name))
      return detail::err164("BuildingNameInvalid",
                            "id=" + building.id);
    if (!wide(building.floors) ||
        !wide(building.footprint_milli_m2) ||
        !wide(building.height_milli_m))
      return detail::err164("BuildingParameterInvalid",
                            "id=" + building.id);
    if (building.parts.size() > kMaxPartsPerBuilding164)
      return detail::err164(
          "PartCountOverCap",
          "id=" + building.id + ":count=" +
              std::to_string(building.parts.size()));
    for (const Part164& part : building.parts) {
      if (!detail::valid_id164(part.id, kMaxPartIdLength164))
        return detail::err164(
            "PartIdInvalid",
            "building=" + building.id + ":part=" + part.id);
      // A support reference names a part in the
      // same building; a dangling one is the
      // SupportBroken diagnostic, but a malformed
      // identifier is structural.
      if (!part.support_id.empty() &&
          !detail::valid_id164(part.support_id,
                               kMaxPartIdLength164))
        return detail::err164(
            "PartSupportInvalid",
            "building=" + building.id + ":part=" + part.id +
                ":support_id=" + part.support_id);
      if (!wide(part.level) || !wide(part.width_milli_m) ||
          !wide(part.depth_milli_m) ||
          !wide(part.height_milli_m) ||
          !wide(part.load_capacity_milli_kn) ||
          !wide(part.dead_load_milli_kn) ||
          !wide(part.durability_permille))
        return detail::err164(
            "PartParameterInvalid",
            "building=" + building.id + ":part=" + part.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic164 {
  DiagnosticKind164 kind =
      DiagnosticKind164::ParameterOutOfRange;
  std::string entity;     // building / part / buildings
  std::string subject;    // building id (or buildings)
  std::string reference;  // defect field / part:field
  std::size_t index = 0;       // building row
  std::size_t sub_index = 0;   // part row, when relevant
  std::string detail;          // full named line
};

namespace detail {
inline Diagnostic164 make_diagnostic164(
    DiagnosticKind164 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic164 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err164(diagnostic_kind_name164(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain164 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain164> building_domains164(
    const Building164& building) {
  std::vector<ParamDomain164> domains;
  ParamDomain164 floors;
  floors.field = "floors";
  floors.value = building.floors;
  floors.lo = kMinFloors164;
  floors.hi = kMaxFloors164;
  domains.push_back(floors);
  ParamDomain164 footprint;
  footprint.field = "footprint_milli_m2";
  footprint.value = building.footprint_milli_m2;
  footprint.lo = kMinFootprintMilliM2164;
  footprint.hi = kMaxFootprintMilliM2164;
  domains.push_back(footprint);
  ParamDomain164 height;
  height.field = "height_milli_m";
  height.value = building.height_milli_m;
  height.lo = kMinHeightMilliM164;
  height.hi = kMaxHeightMilliM164;
  domains.push_back(height);
  return domains;
}
inline std::vector<ParamDomain164> part_domains164(
    const Part164& part) {
  std::vector<ParamDomain164> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo,
                              std::int64_t hi) {
    ParamDomain164 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("level", part.level, 0, kMaxLevel164);
  add("width_milli_m", part.width_milli_m,
      kMinPartWidthMilliM164, kMaxPartWidthMilliM164);
  add("depth_milli_m", part.depth_milli_m,
      kMinPartWidthMilliM164, kMaxPartWidthMilliM164);
  add("height_milli_m", part.height_milli_m,
      kMinPartHeightMilliM164, kMaxPartHeightMilliM164);
  add("load_capacity_milli_kn", part.load_capacity_milli_kn,
      0, kMaxLoadMilliKn164);
  add("dead_load_milli_kn", part.dead_load_milli_kn, 0,
      kMaxLoadMilliKn164);
  add("durability_permille", part.durability_permille, 0,
      kMaxDurabilityPermille164);
  return domains;
}
// First category rule the building breaks, as
// field + expectation; empty when it agrees.
// Heal fixes every broken rule at once.
inline std::string category_conflict164(
    const Building164& building, std::string* field) {
  const auto conflict = [field](const char* name,
                                const std::string& extra) {
    *field = name;
    return extra;
  };
  const std::int64_t height_cap =
      height_cap_milli_m164(building.category);
  if (building.height_milli_m > height_cap)
    return conflict(
        "height_milli_m",
        "height_milli_m=" +
            std::to_string(building.height_milli_m) +
            ":category_cap=" + std::to_string(height_cap));
  const std::int64_t floor_cap =
      floors_cap164(building.category);
  if (building.floors > floor_cap)
    return conflict("floors",
                    "floors=" +
                        std::to_string(building.floors) +
                        ":category_cap=" +
                        std::to_string(floor_cap));
  if (building.category == Category164::Industrial &&
      building.footprint_milli_m2 <
          kMinIndustrialFootprintMilliM2164)
    return conflict(
        "footprint_milli_m2",
        "footprint_milli_m2=" +
            std::to_string(building.footprint_milli_m2) +
            ":expected>=" +
            std::to_string(
                kMinIndustrialFootprintMilliM2164));
  if (building.category == Category164::Defense) {
    for (const Part164* part : distinct_parts164(building)) {
      if (part->material == Material164::Glass ||
          part->material == Material164::Thatch)
        return conflict(
            "material",
            "part=" + part->id + ":material=" +
                material_name164(part->material) +
                ":expected=not_glass_or_thatch:defense");
    }
  }
  field->clear();
  return "";
}
// First kind / material contradiction of a part;
// empty when it agrees. Heal fixes every broken
// rule of the part at once.
inline std::string part_conflict164(const Part164& part,
                                    std::string* field) {
  const auto conflict = [field](const char* name,
                                const std::string& extra) {
    *field = name;
    return extra;
  };
  const bool weak_material =
      part.material == Material164::Glass ||
      part.material == Material164::Thatch;
  if (weak_material &&
      (part.kind == PartKind164::Foundation ||
       part.kind == PartKind164::Beam ||
       part.kind == PartKind164::Column))
    return conflict("material",
                    std::string("kind=") +
                        part_kind_name164(part.kind) +
                        ":material=" +
                        material_name164(part.material) +
                        ":expected=structural_material");
  if ((part.kind == PartKind164::Door ||
       part.kind == PartKind164::Window) &&
      part.load_capacity_milli_kn != 0)
    return conflict(
        "load_capacity_milli_kn",
        "load_capacity_milli_kn=" +
            std::to_string(part.load_capacity_milli_kn) +
            ":expected=0:non_structural_part");
  if (part.kind == PartKind164::Foundation &&
      part.level != 0)
    return conflict("level",
                    "level=" + std::to_string(part.level) +
                        ":expected=0:foundation_on_ground");
  if (part.kind == PartKind164::Roof && part.level == 0)
    return conflict("level",
                    "level=0:expected>=1:roof_above_ground");
  field->clear();
  return "";
}
// Why a part's direct support link is broken;
// empty when the link itself is sound. (A sound
// link into a broken chain is diagnosed on the
// part whose own link breaks, not repeated.)
inline std::string support_broken164(
    const Building164& building, const Part164& part) {
  if (part.kind == PartKind164::Foundation) {
    if (!part.support_id.empty())
      return "support_id=" + part.support_id +
             ":expected=empty:foundation_on_ground";
    return "";
  }
  if (part.support_id.empty())
    return "support_id=empty:expected=named_support";
  if (part.support_id == part.id)
    return "support_id=" + part.support_id +
           ":expected=other_part:self_support";
  const Part164* support = building.find_part(part.support_id);
  if (support == nullptr)
    return "support_id=" + part.support_id +
           ":expected=known_part:unknown_support";
  if (!part_can_support164(support->kind))
    return "support_id=" + part.support_id + ":support_kind=" +
           part_kind_name164(support->kind) +
           ":expected=structural_support";
  if (support->level > part.level)
    return "support_id=" + part.support_id +
           ":support_level=" + std::to_string(support->level) +
           ":level=" + std::to_string(part.level) +
           ":expected=support_not_above_part";
  // Cycle: following sound links revisits a part.
  std::set<std::string> visited;
  std::string current = part.id;
  while (true) {
    if (!visited.insert(current).second)
      return "support_id=" + part.support_id +
             ":expected=acyclic_chain:support_cycle";
    const Part164* node = building.find_part(current);
    if (node == nullptr || node->support_id.empty()) break;
    current = node->support_id;
  }
  return "";
}
}  // namespace detail

inline std::vector<Diagnostic164> diagnostics164(
    const State164& state) {
  std::vector<Diagnostic164> out;
  if (state.buildings.size() > state.capacity) {
    out.push_back(detail::make_diagnostic164(
        DiagnosticKind164::CapacityExceeded, "buildings",
        "buildings", "capacity", state.buildings.size(), 0,
        "buildings=" + std::to_string(state.buildings.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_buildings;
  for (std::size_t i = 0; i < state.buildings.size(); ++i) {
    const Building164& building = state.buildings[i];
    if (!seen_buildings.insert(building.id).second) {
      out.push_back(detail::make_diagnostic164(
          DiagnosticKind164::DuplicateBuildingId, "building",
          building.id, "id", i, 0,
          "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank164(building.name)) {
      out.push_back(detail::make_diagnostic164(
          DiagnosticKind164::EmptyBuildingName, "building",
          building.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain164& domain :
         detail::building_domains164(building)) {
      if (domain.value >= domain.lo &&
          domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic164(
          DiagnosticKind164::ParameterOutOfRange, "building",
          building.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::category_conflict164(building, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic164(
          DiagnosticKind164::CategoryConflict, "building",
          building.id, conflict_field, i, 0,
          std::string("category=") +
              category_name164(building.category) + ":" +
              conflict));
    }
    std::set<std::string> seen_parts;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < building.parts.size(); ++s) {
      const Part164& part = building.parts[s];
      if (!seen_parts.insert(part.id).second) {
        out.push_back(detail::make_diagnostic164(
            DiagnosticKind164::DuplicatePartId, "part",
            building.id, part.id + ":id", i, s,
            "part=" + part.id + ":row=" + std::to_string(s)));
        continue;  // duplicate parts not re-diagnosed
      }
      const std::string signature =
          std::string(part_kind_name164(part.kind)) + "|" +
          std::to_string(part.level) + "|" + part.support_id +
          "|" + std::to_string(part.width_milli_m) + "|" +
          std::to_string(part.depth_milli_m) + "|" +
          std::to_string(part.height_milli_m);
      if (!seen_signatures.insert(signature).second) {
        out.push_back(detail::make_diagnostic164(
            DiagnosticKind164::DuplicatePart, "part",
            building.id, part.id + ":signature", i, s,
            "part=" + part.id + ":kind=" +
                part_kind_name164(part.kind) +
                ":level=" + std::to_string(part.level) +
                ":support_id=" + part.support_id +
                ":duplicate_signature"));
      }
      for (const detail::ParamDomain164& domain :
           detail::part_domains164(part)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic164(
            DiagnosticKind164::ParameterOutOfRange, "part",
            building.id,
            part.id + ":" + std::string(domain.field), i, s,
            "part=" + part.id + ":" +
                std::string(domain.field) + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string part_field;
      const std::string part_conflict =
          detail::part_conflict164(part, &part_field);
      if (!part_conflict.empty()) {
        out.push_back(detail::make_diagnostic164(
            DiagnosticKind164::PartConflict, "part",
            building.id, part.id + ":" + part_field, i, s,
            "part=" + part.id + ":" + part_conflict));
      }
      const std::string broken =
          detail::support_broken164(building, part);
      if (!broken.empty()) {
        out.push_back(detail::make_diagnostic164(
            DiagnosticKind164::SupportBroken, "part",
            building.id, part.id + ":support_id", i, s,
            "part=" + part.id + ":" + broken));
      }
      if (part_can_support164(part.kind)) {
        const std::int64_t subtree =
            subtree_dead_load_milli_kn164(building, part.id);
        if (subtree > part.load_capacity_milli_kn) {
          out.push_back(detail::make_diagnostic164(
              DiagnosticKind164::LoadOverLimit, "part",
              building.id,
              part.id + ":load_capacity_milli_kn", i, s,
              "part=" + part.id +
                  ":subtree_dead_load_milli_kn=" +
                  std::to_string(subtree) +
                  ":load_capacity_milli_kn=" +
                  std::to_string(
                      part.load_capacity_milli_kn)));
        }
      }
    }
    if (!building.parts.empty() &&
        part_kind_count164(building,
                           PartKind164::Foundation) == 0) {
      out.push_back(detail::make_diagnostic164(
          DiagnosticKind164::NoFoundation, "building",
          building.id, "foundation", i, 0,
          "foundations=0:expected>=1:parts=" +
              std::to_string(building.parts.size())));
    }
    if (!building.parts.empty() &&
        building.category != Category164::Infrastructure &&
        part_kind_count164(building, PartKind164::Roof) == 0) {
      out.push_back(detail::make_diagnostic164(
          DiagnosticKind164::NoRoof, "building", building.id,
          "roof", i, 0,
          "roofs=0:expected>=1:parts=" +
              std::to_string(building.parts.size())));
    }
    if (!building.parts.empty() &&
        (building.category == Category164::Residential ||
         building.category == Category164::Commercial) &&
        part_kind_count164(building, PartKind164::Door) == 0) {
      out.push_back(detail::make_diagnostic164(
          DiagnosticKind164::NoDoor, "building", building.id,
          "door", i, 0,
          "doors=0:expected>=1:parts=" +
              std::to_string(building.parts.size())));
    }
    if (building.parts.size() >
        state.max_parts_per_building) {
      out.push_back(detail::make_diagnostic164(
          DiagnosticKind164::CapacityExceeded, "building",
          building.id, "parts", i, building.parts.size(),
          "parts=" + std::to_string(building.parts.size()) +
              ":max_parts_per_building=" +
              std::to_string(state.max_parts_per_building)));
    }
    const std::int64_t dead_load =
        total_dead_load_milli_kn164(building);
    if (dead_load >
        state.max_dead_load_per_building_milli_kn) {
      out.push_back(detail::make_diagnostic164(
          DiagnosticKind164::CapacityExceeded, "building",
          building.id, "dead_load", i, 0,
          "dead_load_milli_kn=" + std::to_string(dead_load) +
              ":max_dead_load_per_building_milli_kn=" +
              std::to_string(
                  state.max_dead_load_per_building_milli_kn)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count164(
    const State164& state) {
  return diagnostics164(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, category conflict, any part defect,
// missing foundation / roof / door, authored
// part / dead-load bound); it is never guessed.
// An empty name does not withhold.
namespace detail {
inline std::string withheld_reason164(
    const State164& state, const std::string& building_id) {
  std::size_t rows = 0;
  for (const Building164& row : state.buildings)
    if (row.id == building_id) ++rows;
  if (rows > 1) return "DuplicateBuildingId";
  for (const Diagnostic164& diagnostic :
       diagnostics164(state)) {
    if (diagnostic.subject != building_id) continue;
    if (diagnostic.kind ==
        DiagnosticKind164::EmptyBuildingName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind164::DuplicateBuildingId)
      continue;
    return diagnostic_kind_name164(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct BuildingEvaluation164 {
  std::string building_id;
  bool known = false;
  bool withheld = true;
  Category164 category = Category164::Residential;
  std::size_t part_count = 0;  // distinct parts
  std::size_t foundation_count = 0;
  std::size_t roof_count = 0;
  std::size_t supported_part_count = 0;
  std::size_t max_support_depth = 0;
  std::int64_t total_dead_load_milli_kn = 0;
  std::int64_t foundation_capacity_milli_kn = 0;
  std::int64_t load_ratio_permille = 0;
  std::int64_t integrity_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline BuildingEvaluation164 evaluate_building164(
    const State164& state, const std::string& building_id) {
  BuildingEvaluation164 evaluation;
  evaluation.building_id = building_id;
  const Building164* building = state.find_building(building_id);
  if (building == nullptr) {
    evaluation.status = detail::err164(
        "EvaluationWithheld",
        "building=" + building_id + ":reason=UnknownBuilding");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.category = building->category;
  evaluation.part_count = distinct_parts164(*building).size();
  evaluation.foundation_count =
      part_kind_count164(*building, PartKind164::Foundation);
  evaluation.roof_count =
      part_kind_count164(*building, PartKind164::Roof);
  evaluation.supported_part_count =
      supported_part_count164(*building);
  evaluation.max_support_depth =
      max_support_depth164(*building);
  evaluation.total_dead_load_milli_kn =
      total_dead_load_milli_kn164(*building);
  evaluation.foundation_capacity_milli_kn =
      foundation_capacity_milli_kn164(*building);
  evaluation.load_ratio_permille =
      load_ratio_permille164(*building);
  evaluation.integrity_permille =
      integrity_permille164(*building);
  const std::string reason =
      detail::withheld_reason164(state, building_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err164(
        "EvaluationWithheld",
        "building=" + building_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct BuildingRow164 {
  std::string building_id;
  std::string name;
  std::string category;
  std::int64_t floors = 0;
  std::int64_t footprint_milli_m2 = 0;
  std::int64_t height_milli_m = 0;
  std::size_t part_count = 0;
  std::int64_t integrity_permille = 0;
  std::int64_t load_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<BuildingRow164> building_rows164(
    const State164& state) {
  const std::vector<Diagnostic164> diagnostics =
      diagnostics164(state);
  std::vector<BuildingRow164> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.buildings.size(); ++i) {
    const Building164& building = state.buildings[i];
    BuildingRow164 row;
    row.building_id = building.id;
    row.name = building.name;
    row.category = category_name164(building.category);
    row.floors = building.floors;
    row.footprint_milli_m2 = building.footprint_milli_m2;
    row.height_milli_m = building.height_milli_m;
    row.part_count = distinct_parts164(building).size();
    row.integrity_permille = integrity_permille164(building);
    row.load_ratio_permille = load_ratio_permille164(building);
    row.status = "ok";
    for (const Diagnostic164& diagnostic : diagnostics) {
      if (diagnostic.subject == building.id &&
          diagnostic.index == i &&
          diagnostic.entity != "buildings") {
        row.status =
            diagnostic_kind_name164(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(building.id).second && row.status == "ok")
      row.status = "DuplicateBuildingId";
    rows.push_back(row);
  }
  return rows;
}

struct PartRow164 {
  std::string building_id;
  std::string part_id;
  std::string kind;
  std::string material;
  std::string support_id;
  std::int64_t level = 0;
  std::int64_t load_capacity_milli_kn = 0;
  std::int64_t dead_load_milli_kn = 0;
  std::size_t support_depth = 0;
  std::string status;
};

inline std::vector<PartRow164> part_rows164(
    const State164& state) {
  const std::vector<Diagnostic164> diagnostics =
      diagnostics164(state);
  std::vector<PartRow164> rows;
  std::set<std::string> seen_buildings;
  for (std::size_t i = 0; i < state.buildings.size(); ++i) {
    const Building164& building = state.buildings[i];
    const bool duplicate_building =
        !seen_buildings.insert(building.id).second;
    for (std::size_t s = 0; s < building.parts.size(); ++s) {
      const Part164& part = building.parts[s];
      PartRow164 row;
      row.building_id = building.id;
      row.part_id = part.id;
      row.kind = part_kind_name164(part.kind);
      row.material = material_name164(part.material);
      row.support_id = part.support_id;
      row.level = part.level;
      row.load_capacity_milli_kn =
          part.load_capacity_milli_kn;
      row.dead_load_milli_kn = part.dead_load_milli_kn;
      row.support_depth =
          support_depth164(building, part.id);
      row.status = duplicate_building ? "DuplicateBuildingId"
                                      : "ok";
      if (!duplicate_building) {
        for (const Diagnostic164& diagnostic : diagnostics) {
          if (diagnostic.entity == "part" &&
              diagnostic.subject == building.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name164(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary164 {
  std::size_t building_count = 0;
  std::size_t distinct_building_count = 0;
  std::size_t part_count = 0;  // distinct buildings/parts
  // Known contributions of distinct buildings (a
  // withheld building still contributes its
  // authored numbers here, as in vehicle163; the
  // per-building evaluation is what withholds).
  std::int64_t total_footprint_milli_m2 = 0;
  std::int64_t mean_height_milli_m = 0;
  std::int64_t total_dead_load_milli_kn = 0;
  std::size_t withheld_building_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t building_diag_count = 0;
  std::size_t part_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary164 summary164(const State164& state) {
  Summary164 summary;
  summary.building_count = state.buildings.size();
  std::int64_t height_sum = 0;
  std::set<std::string> seen;
  for (const Building164& building : state.buildings) {
    if (!seen.insert(building.id).second) continue;
    ++summary.distinct_building_count;
    summary.part_count += distinct_parts164(building).size();
    summary.total_footprint_milli_m2 +=
        building.footprint_milli_m2;
    height_sum += building.height_milli_m;
    summary.total_dead_load_milli_kn +=
        total_dead_load_milli_kn164(building);
    if (evaluate_building164(state, building.id).withheld)
      ++summary.withheld_building_count;
  }
  if (summary.distinct_building_count > 0)
    summary.mean_height_milli_m =
        height_sum / static_cast<std::int64_t>(
                         summary.distinct_building_count);
  const std::vector<Diagnostic164> diagnostics =
      diagnostics164(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic164& diagnostic : diagnostics) {
    if (diagnostic.kind ==
        DiagnosticKind164::CapacityExceeded)
      ++summary.capacity_count;
    else if (diagnostic.entity == "part")
      ++summary.part_diag_count;
    else
      ++summary.building_diag_count;
  }
  summary.status =
      diagnostics.empty() ? "ok" : "diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Eleven building rows / ten distinct, 68
// distinct parts, exactly six diagnostics:
// broken_hut authors zero height
// (ParameterOutOfRange); roofless_house has no
// roof part (NoRoof); floating_annex hangs its
// wall_a on an unknown support (SupportBroken);
// overloaded_shed authors a foundation capacity
// under its subtree dead load (LoadOverLimit);
// crowded_hall authors nine parts over the
// authored eight-part bound (CapacityExceeded);
// a duplicate cottage row stands last
// (DuplicateBuildingId). cottage, office,
// warehouse, watchtower and bridge_pier (no
// roof: infrastructure is exempt) are clean.
// Known total footprint 4680000 milli m^2, mean
// height 10450 milli m and total dead load
// 172500 milli kN over the ten distinct
// buildings; six evaluations are withheld by
// name. Healing clamps the height to the legal
// minimum, adds a placeholder roof, re-supports
// the floating wall on the foundation, raises
// the foundation capacity to its subtree load,
// raises the authored part bound and drops the
// duplicate row (all disclosed): summary ok,
// ten buildings, 69 parts, mean height 10550
// milli m, total dead load 175000 milli kN.
inline State164 make_demo_state164() {
  State164 state;
  state.capacity = 64;
  state.max_parts_per_building = 8;
  state.max_dead_load_per_building_milli_kn = 1000000;

  // Standard seven-part shell: foundation, two
  // walls, floor, door, window and roof. Dead
  // loads sum to 17600 milli kN; the foundation
  // capacity defaults to 100000 (load ratio 176
  // permille, integrity 912 permille).
  const auto shell = [](Building164* building,
                        Material164 wall_material,
                        Material164 window_material,
                        std::int64_t foundation_capacity,
                        bool with_roof) {
    building->parts.push_back(make_part164(
        "foundation", PartKind164::Foundation,
        Material164::Concrete, "", 0, 10000, 8000, 500,
        foundation_capacity, 5000, 900));
    building->parts.push_back(make_part164(
        "wall_a", PartKind164::Wall, wall_material,
        "foundation", 0, 10000, 300, 3000, 50000, 3000,
        850));
    building->parts.push_back(make_part164(
        "wall_b", PartKind164::Wall, wall_material,
        "foundation", 0, 8000, 300, 3000, 50000, 2800,
        850));
    building->parts.push_back(make_part164(
        "floor", PartKind164::Floor, Material164::Concrete,
        "wall_a", 1, 9800, 7800, 300, 40000, 4000, 880));
    building->parts.push_back(make_part164(
        "door", PartKind164::Door, Material164::Wood,
        "wall_a", 0, 1000, 100, 2100, 0, 200, 700));
    building->parts.push_back(make_part164(
        "window", PartKind164::Window, window_material,
        "wall_b", 0, 1200, 100, 1200, 0, 100, 600));
    if (with_roof)
      building->parts.push_back(make_part164(
          "roof", PartKind164::Roof, Material164::Brick,
          "wall_b", 1, 10400, 8400, 1500, 20000, 2500,
          820));
  };

  Building164 cottage = make_building164(
      "cottage", "Cottage", Category164::Residential, 2,
      80000, 7000);
  shell(&cottage, Material164::Brick, Material164::Glass,
        100000, true);

  Building164 office = make_building164(
      "office", "Office", Category164::Commercial, 5, 600000,
      18000);
  shell(&office, Material164::Concrete, Material164::Glass,
        100000, true);

  Building164 warehouse = make_building164(
      "warehouse", "Warehouse", Category164::Industrial, 2,
      2000000, 12000);
  shell(&warehouse, Material164::Steel, Material164::Glass,
        100000, true);

  // Defense: no glass or thatch anywhere, so the
  // window slot is a steel shutter.
  Building164 watchtower = make_building164(
      "watchtower", "Watchtower", Category164::Defense, 4,
      100000, 15000);
  shell(&watchtower, Material164::Stone, Material164::Steel,
        100000, true);

  // Infrastructure: pier, column, beam and deck;
  // no roof and no door are required.
  Building164 pier = make_building164(
      "bridge_pier", "Bridge pier",
      Category164::Infrastructure, 1, 500000, 20000);
  pier.parts.push_back(make_part164(
      "foundation", PartKind164::Foundation,
      Material164::Concrete, "", 0, 6000, 6000, 2000, 100000,
      5000, 950));
  pier.parts.push_back(make_part164(
      "column", PartKind164::Column, Material164::Concrete,
      "foundation", 0, 1500, 1500, 12000, 80000, 2000, 940));
  pier.parts.push_back(make_part164(
      "beam", PartKind164::Beam, Material164::Steel, "column",
      1, 12000, 1200, 1500, 60000, 1800, 930));
  pier.parts.push_back(make_part164(
      "floor", PartKind164::Floor, Material164::Concrete,
      "beam", 1, 14000, 5000, 400, 50000, 4000, 920));

  Building164 hut = make_building164(
      "broken_hut", "Broken hut", Category164::Residential,
      1, 60000, 0);
  shell(&hut, Material164::Wood, Material164::Glass, 100000,
        true);

  Building164 roofless = make_building164(
      "roofless_house", "Roofless house",
      Category164::Residential, 2, 90000, 6500);
  shell(&roofless, Material164::Brick, Material164::Glass,
        100000, false);

  Building164 annex = make_building164(
      "floating_annex", "Floating annex",
      Category164::Commercial, 2, 300000, 9000);
  shell(&annex, Material164::Concrete, Material164::Glass,
        100000, true);
  annex.parts[1].support_id = "missing_pier";

  Building164 shed = make_building164(
      "overloaded_shed", "Overloaded shed",
      Category164::Industrial, 1, 150000, 6000);
  shell(&shed, Material164::Steel, Material164::Glass, 10000,
        true);

  Building164 hall = make_building164(
      "crowded_hall", "Crowded hall",
      Category164::Commercial, 3, 800000, 11000);
  shell(&hall, Material164::Concrete, Material164::Glass,
        100000, true);
  hall.parts.push_back(make_part164(
      "column", PartKind164::Column, Material164::Concrete,
      "foundation", 0, 600, 600, 6000, 60000, 2000, 900));
  hall.parts.push_back(make_part164(
      "beam", PartKind164::Beam, Material164::Steel, "column",
      1, 9000, 400, 600, 50000, 1800, 890));

  state.buildings.push_back(cottage);
  state.buildings.push_back(office);
  state.buildings.push_back(warehouse);
  state.buildings.push_back(watchtower);
  state.buildings.push_back(pier);
  state.buildings.push_back(hut);
  state.buildings.push_back(roofless);
  state.buildings.push_back(annex);
  state.buildings.push_back(shed);
  state.buildings.push_back(hall);
  state.buildings.push_back(cottage);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte164(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text164(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (safe_byte164(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text164(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte164(static_cast<unsigned char>(c)))
        return false;
      decoded += c;
      ++i;
      continue;
    }
    if (i + 2 >= encoded.size()) return false;
    const auto hex_value = [](char h) -> int {
      if (h >= '0' && h <= '9') return h - '0';
      if (h >= 'A' && h <= 'F') return h - 'A' + 10;
      return -1;  // lowercase escape: non-canonical
    };
    const int hi = hex_value(encoded[i + 1]);
    const int lo = hex_value(encoded[i + 2]);
    if (hi < 0 || lo < 0) return false;
    const unsigned char byte =
        static_cast<unsigned char>(hi * 16 + lo);
    if (safe_byte164(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines164(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t begin = 0;
  while (begin < text.size()) {
    const std::size_t nl = text.find('\n', begin);
    if (nl == std::string::npos) {
      lines.push_back(text.substr(begin));
      break;
    }
    lines.push_back(text.substr(begin, nl - begin));
    begin = nl + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields164(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin <= line.size()) {
    const std::size_t space = line.find(' ', begin);
    if (space == std::string::npos) {
      fields.push_back(line.substr(begin));
      break;
    }
    fields.push_back(line.substr(begin, space - begin));
    begin = space + 1;
  }
  return fields;
}
inline bool field_value164(
    const std::vector<std::string>& fields, std::size_t at,
    const char* key, std::string* value) {
  if (at >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[at].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[at].substr(prefix.size());
  return true;
}
// Canonical unsigned decimal: no sign, no leading
// zeros, bounded digits.
inline bool parse_u64_164(const std::string& text,
                          std::uint64_t* out) {
  if (text.empty() || text.size() > 19) return false;
  std::uint64_t value = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    value = value * 10 + static_cast<std::uint64_t>(c - '0');
  }
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_i64_164(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_164(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag164(const std::string& text,
                          bool* out) {
  if (text == "0") {
    *out = false;
    return true;
  }
  if (text == "1") {
    *out = true;
    return true;
  }
  return false;
}
inline std::string malformed164(const std::string& where) {
  return err164("Malformed", where);
}
inline bool category_from164(const std::string& name,
                             Category164* out) {
  if (name == "residential") {
    *out = Category164::Residential;
    return true;
  }
  if (name == "commercial") {
    *out = Category164::Commercial;
    return true;
  }
  if (name == "industrial") {
    *out = Category164::Industrial;
    return true;
  }
  if (name == "defense") {
    *out = Category164::Defense;
    return true;
  }
  if (name == "infrastructure") {
    *out = Category164::Infrastructure;
    return true;
  }
  return false;
}
inline bool part_kind_from164(const std::string& name,
                              PartKind164* out) {
  if (name == "foundation") {
    *out = PartKind164::Foundation;
    return true;
  }
  if (name == "wall") {
    *out = PartKind164::Wall;
    return true;
  }
  if (name == "floor") {
    *out = PartKind164::Floor;
    return true;
  }
  if (name == "roof") {
    *out = PartKind164::Roof;
    return true;
  }
  if (name == "door") {
    *out = PartKind164::Door;
    return true;
  }
  if (name == "window") {
    *out = PartKind164::Window;
    return true;
  }
  if (name == "stair") {
    *out = PartKind164::Stair;
    return true;
  }
  if (name == "column") {
    *out = PartKind164::Column;
    return true;
  }
  if (name == "beam") {
    *out = PartKind164::Beam;
    return true;
  }
  return false;
}
inline bool material_from164(const std::string& name,
                             Material164* out) {
  if (name == "wood") {
    *out = Material164::Wood;
    return true;
  }
  if (name == "stone") {
    *out = Material164::Stone;
    return true;
  }
  if (name == "brick") {
    *out = Material164::Brick;
    return true;
  }
  if (name == "concrete") {
    *out = Material164::Concrete;
    return true;
  }
  if (name == "steel") {
    *out = Material164::Steel;
    return true;
  }
  if (name == "glass") {
    *out = Material164::Glass;
    return true;
  }
  if (name == "thatch") {
    *out = Material164::Thatch;
    return true;
  }
  return false;
}
inline bool parse_count_line164(const std::string& line,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (line.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed164(std::string(head) + "_count_line");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_164(line.substr(prefix.size()), &parsed)) {
    *error =
        malformed164(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed164(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize164(const State164& state) {
  std::string out = "weftforge-building164 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_parts_per_building=" +
         std::to_string(state.max_parts_per_building);
  out += " max_dead_load_per_building_milli_kn=" +
         std::to_string(
             state.max_dead_load_per_building_milli_kn);
  out += "\n";
  out += "buildings count=" +
         std::to_string(state.buildings.size()) + "\n";
  for (const Building164& building : state.buildings) {
    out += "building id=" + building.id;
    out += " name=" + detail::encode_text164(building.name);
    out += " category=";
    out += category_name164(building.category);
    out += " floors=" + std::to_string(building.floors);
    out += " footprint_milli_m2=" +
           std::to_string(building.footprint_milli_m2);
    out += " height_milli_m=" +
           std::to_string(building.height_milli_m);
    out += " parts=" + std::to_string(building.parts.size());
    out += "\n";
    for (const Part164& part : building.parts) {
      out += "part id=" + part.id;
      out += " kind=";
      out += part_kind_name164(part.kind);
      out += " material=";
      out += material_name164(part.material);
      out += " support_id=" +
             detail::encode_text164(part.support_id);
      out += " level=" + std::to_string(part.level);
      out += " width_milli_m=" +
             std::to_string(part.width_milli_m);
      out += " depth_milli_m=" +
             std::to_string(part.depth_milli_m);
      out += " height_milli_m=" +
             std::to_string(part.height_milli_m);
      out += " load_capacity_milli_kn=" +
             std::to_string(part.load_capacity_milli_kn);
      out += " dead_load_milli_kn=" +
             std::to_string(part.dead_load_milli_kn);
      out += " durability_permille=" +
             std::to_string(part.durability_permille);
      out += "\n";
    }
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, out-of-range parameters,
// part defects) round-trip as diagnostics.
inline std::string deserialize164(const std::string& text,
                                  State164* target) {
  if (target == nullptr)
    return detail::err164("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines164(text);
  std::size_t at = 0;
  const auto next = [&lines, &at]() -> std::string {
    return at < lines.size() ? lines[at++] : std::string();
  };
  if (next() != "weftforge-building164 1")
    return detail::malformed164("header");
  State164 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields164(next());
    std::string authored;
    std::string capacity;
    std::string max_parts;
    std::string max_dead_load;
    if (fields.size() != 5 || fields[0] != "settings" ||
        !detail::field_value164(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value164(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value164(fields, 3,
                                "max_parts_per_building",
                                &max_parts) ||
        !detail::field_value164(
            fields, 4, "max_dead_load_per_building_milli_kn",
            &max_dead_load))
      return detail::malformed164("settings");
    bool authored_only = false;
    if (!detail::parse_flag164(authored, &authored_only))
      return detail::malformed164("settings_authored_only");
    if (!authored_only)
      return detail::err164("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_164(capacity, &parsed) ||
        parsed > kMaxBuildings164)
      return detail::malformed164("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_164(max_parts, &parsed) ||
        parsed > kMaxPartsPerBuilding164)
      return detail::malformed164("settings_max_parts");
    candidate.max_parts_per_building =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_164(
            max_dead_load,
            &candidate.max_dead_load_per_building_milli_kn))
      return detail::malformed164("settings_max_dead_load");
  }
  std::size_t building_count = 0;
  {
    std::string error;
    if (!detail::parse_count_line164(next(), "buildings",
                                     kMaxBuildings164,
                                     &building_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < building_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields164(next());
    if (fields.size() != 8 || fields[0] != "building")
      return detail::malformed164("building_shape");
    Building164 building;
    std::string value;
    if (!detail::field_value164(fields, 1, "id", &building.id))
      return detail::malformed164("building_id_field");
    if (!detail::field_value164(fields, 2, "name", &value) ||
        !detail::decode_text164(value, &building.name))
      return detail::malformed164("building_name_escape");
    if (!detail::field_value164(fields, 3, "category",
                                &value) ||
        !detail::category_from164(value, &building.category))
      return detail::malformed164("building_category");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value164(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_164(value, out);
    };
    if (!number(4, "floors", &building.floors))
      return detail::malformed164("building_floors");
    if (!number(5, "footprint_milli_m2",
                &building.footprint_milli_m2))
      return detail::malformed164("building_footprint");
    if (!number(6, "height_milli_m", &building.height_milli_m))
      return detail::malformed164("building_height");
    std::uint64_t part_count = 0;
    if (!detail::field_value164(fields, 7, "parts", &value) ||
        !detail::parse_u64_164(value, &part_count) ||
        part_count > kMaxPartsPerBuilding164)
      return detail::malformed164("building_parts_count");
    for (std::uint64_t s = 0; s < part_count; ++s) {
      const std::vector<std::string> part_fields =
          detail::split_fields164(next());
      if (part_fields.size() != 12 ||
          part_fields[0] != "part")
        return detail::malformed164("part_shape");
      Part164 part;
      if (!detail::field_value164(part_fields, 1, "id",
                                  &part.id))
        return detail::malformed164("part_id_field");
      if (!detail::field_value164(part_fields, 2, "kind",
                                  &value) ||
          !detail::part_kind_from164(value, &part.kind))
        return detail::malformed164("part_kind");
      if (!detail::field_value164(part_fields, 3, "material",
                                  &value) ||
          !detail::material_from164(value, &part.material))
        return detail::malformed164("part_material");
      if (!detail::field_value164(part_fields, 4,
                                  "support_id", &value) ||
          !detail::decode_text164(value, &part.support_id))
        return detail::malformed164("part_support_escape");
      const auto part_number = [&part_fields, &value](
                                   std::size_t at_field,
                                   const char* key,
                                   std::int64_t* out) {
        return detail::field_value164(part_fields, at_field,
                                      key, &value) &&
               detail::parse_i64_164(value, out);
      };
      if (!part_number(5, "level", &part.level))
        return detail::malformed164("part_level");
      if (!part_number(6, "width_milli_m",
                       &part.width_milli_m))
        return detail::malformed164("part_width");
      if (!part_number(7, "depth_milli_m",
                       &part.depth_milli_m))
        return detail::malformed164("part_depth");
      if (!part_number(8, "height_milli_m",
                       &part.height_milli_m))
        return detail::malformed164("part_height");
      if (!part_number(9, "load_capacity_milli_kn",
                       &part.load_capacity_milli_kn))
        return detail::malformed164("part_load_capacity");
      if (!part_number(10, "dead_load_milli_kn",
                       &part.dead_load_milli_kn))
        return detail::malformed164("part_dead_load");
      if (!part_number(11, "durability_permille",
                       &part.durability_permille))
        return detail::malformed164("part_durability");
      building.parts.push_back(part);
    }
    candidate.buildings.push_back(building);
  }
  if (next() != "end")
    return detail::malformed164("missing_end");
  if (at != lines.size())
    return detail::malformed164("trailing");
  const std::string error = validate_state164(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity164(
    const Diagnostic164& diagnostic) {
  return std::string(
             diagnostic_kind_name164(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit164(State164* state,
                             State164 candidate) {
  const std::string error = validate_state164(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic164& diagnostic :
       diagnostics164(*state))
    ++before[diagnostic_identity164(diagnostic)];
  for (const Diagnostic164& diagnostic :
       diagnostics164(candidate)) {
    const std::string identity =
        diagnostic_identity164(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err164("EditCreatesDiagnostic",
                    diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Building164* mutable_building164(State164* state,
                                        const std::string& id) {
  for (Building164& building : state->buildings)
    if (building.id == id) return &building;
  return nullptr;
}
inline Part164* mutable_part164(Building164* building,
                                const std::string& part_id) {
  for (Part164& part : building->parts)
    if (part.id == part_id) return &part;
  return nullptr;
}
inline std::string building_unknown164(const std::string& id) {
  return err164("BuildingUnknown", "building=" + id);
}
inline std::string part_unknown164(const std::string& id,
                                   const std::string& part_id) {
  return err164("PartUnknown",
                "building=" + id + ":part=" + part_id);
}
}  // namespace detail

inline std::string add_building164(
    State164* state, const Building164& building) {
  if (state == nullptr)
    return detail::err164("NullTarget", "add_building");
  State164 candidate = *state;
  candidate.buildings.push_back(building);
  return detail::commit164(state, std::move(candidate));
}

inline std::string remove_building164(State164* state,
                                      const std::string& id) {
  if (state == nullptr)
    return detail::err164("NullTarget", "remove_building");
  if (state->find_building(id) == nullptr)
    return detail::building_unknown164(id);
  State164 candidate = *state;
  candidate.buildings.erase(
      std::remove_if(candidate.buildings.begin(),
                     candidate.buildings.end(),
                     [&id](const Building164& building) {
                       return building.id == id;
                     }),
      candidate.buildings.end());
  return detail::commit164(state, std::move(candidate));
}

inline std::string rename_building_id164(
    State164* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err164("NullTarget", "rename_building_id");
  if (state->find_building(id) == nullptr)
    return detail::building_unknown164(id);
  State164 candidate = *state;
  for (Building164& building : candidate.buildings)
    if (building.id == id) building.id = new_id;
  return detail::commit164(state, std::move(candidate));
}

inline std::string set_building_name164(
    State164* state, const std::string& id,
    const std::string& name) {
  if (state == nullptr)
    return detail::err164("NullTarget", "set_building_name");
  if (state->find_building(id) == nullptr)
    return detail::building_unknown164(id);
  State164 candidate = *state;
  detail::mutable_building164(&candidate, id)->name = name;
  return detail::commit164(state, std::move(candidate));
}

// Author category and every building parameter in
// one transaction, so moving between categories
// never creates an intermediate diagnostic.
inline std::string set_building_params164(
    State164* state, const std::string& id,
    Category164 category, std::int64_t floors,
    std::int64_t footprint_milli_m2,
    std::int64_t height_milli_m) {
  if (state == nullptr)
    return detail::err164("NullTarget",
                          "set_building_params");
  if (state->find_building(id) == nullptr)
    return detail::building_unknown164(id);
  State164 candidate = *state;
  Building164* building =
      detail::mutable_building164(&candidate, id);
  building->category = category;
  building->floors = floors;
  building->footprint_milli_m2 = footprint_milli_m2;
  building->height_milli_m = height_milli_m;
  return detail::commit164(state, std::move(candidate));
}

inline std::string add_part164(State164* state,
                               const std::string& id,
                               const Part164& part) {
  if (state == nullptr)
    return detail::err164("NullTarget", "add_part");
  if (state->find_building(id) == nullptr)
    return detail::building_unknown164(id);
  State164 candidate = *state;
  detail::mutable_building164(&candidate, id)
      ->parts.push_back(part);
  return detail::commit164(state, std::move(candidate));
}

inline std::string remove_part164(State164* state,
                                  const std::string& id,
                                  const std::string& part_id) {
  if (state == nullptr)
    return detail::err164("NullTarget", "remove_part");
  const Building164* building = state->find_building(id);
  if (building == nullptr)
    return detail::building_unknown164(id);
  if (building->find_part(part_id) == nullptr)
    return detail::part_unknown164(id, part_id);
  State164 candidate = *state;
  Building164* target =
      detail::mutable_building164(&candidate, id);
  target->parts.erase(
      std::remove_if(target->parts.begin(), target->parts.end(),
                     [&part_id](const Part164& part) {
                       return part.id == part_id;
                     }),
      target->parts.end());
  return detail::commit164(state, std::move(candidate));
}

// Renaming a part rewrites every support
// reference to it in the same transaction.
inline std::string rename_part_id164(
    State164* state, const std::string& id,
    const std::string& part_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err164("NullTarget", "rename_part_id");
  const Building164* building = state->find_building(id);
  if (building == nullptr)
    return detail::building_unknown164(id);
  if (building->find_part(part_id) == nullptr)
    return detail::part_unknown164(id, part_id);
  State164 candidate = *state;
  Building164* target =
      detail::mutable_building164(&candidate, id);
  for (Part164& part : target->parts) {
    if (part.id == part_id) part.id = new_id;
    if (part.support_id == part_id) part.support_id = new_id;
  }
  return detail::commit164(state, std::move(candidate));
}

// Author one part whole, so kind, material,
// support, level and parameters move together
// with no intermediate diagnostic.
inline std::string set_part164(State164* state,
                               const std::string& id,
                               const Part164& part) {
  if (state == nullptr)
    return detail::err164("NullTarget", "set_part");
  const Building164* building = state->find_building(id);
  if (building == nullptr)
    return detail::building_unknown164(id);
  if (building->find_part(part.id) == nullptr)
    return detail::part_unknown164(id, part.id);
  State164 candidate = *state;
  Building164* target =
      detail::mutable_building164(&candidate, id);
  *detail::mutable_part164(target, part.id) = part;
  return detail::commit164(state, std::move(candidate));
}

inline std::string swap_parts164(State164* state,
                                 const std::string& id,
                                 std::size_t first,
                                 std::size_t second) {
  if (state == nullptr)
    return detail::err164("NullTarget", "swap_parts");
  const Building164* building = state->find_building(id);
  if (building == nullptr)
    return detail::building_unknown164(id);
  if (first >= building->parts.size() ||
      second >= building->parts.size())
    return detail::err164(
        "PartUnknown",
        "building=" + id + ":part=" + std::to_string(first) +
            ":part=" + std::to_string(second));
  State164 candidate = *state;
  Building164* target =
      detail::mutable_building164(&candidate, id);
  std::swap(target->parts[first], target->parts[second]);
  return detail::commit164(state, std::move(candidate));
}

inline std::string set_capacity164(State164* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err164("NullTarget", "set_capacity");
  State164 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit164(state, std::move(candidate));
}

inline std::string set_limits164(
    State164* state, std::size_t capacity,
    std::size_t max_parts_per_building,
    std::int64_t max_dead_load_per_building_milli_kn) {
  if (state == nullptr)
    return detail::err164("NullTarget", "set_limits");
  State164 candidate = *state;
  candidate.capacity = capacity;
  candidate.max_parts_per_building = max_parts_per_building;
  candidate.max_dead_load_per_building_milli_kn =
      max_dead_load_per_building_milli_kn;
  return detail::commit164(state, std::move(candidate));
}

inline std::string load_demo164(State164* state) {
  if (state == nullptr)
    return detail::err164("NullTarget", "load_demo");
  State164 candidate = make_demo_state164();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear164(State164* state) {
  if (state == nullptr)
    return detail::err164("NullTarget", "clear");
  State164 candidate;
  candidate.capacity = state->capacity;
  candidate.max_parts_per_building =
      state->max_parts_per_building;
  candidate.max_dead_load_per_building_milli_kn =
      state->max_dead_load_per_building_milli_kn;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic; the candidate must
// strictly reduce the diagnostic count or it is
// refused byte-identical. Placeholder names,
// clamped parameters, category / part fixes,
// placeholder foundation / roof / door parts,
// re-authored support links, raised load
// capacities and raised limits are authored and
// disclosed through the healed line: an
// out-of-range parameter is clamped to its legal
// bound (disclosed, never silent).
namespace detail {
inline std::int64_t* building_field164(
    Building164* building, const std::string& field) {
  if (field == "floors") return &building->floors;
  if (field == "footprint_milli_m2")
    return &building->footprint_milli_m2;
  if (field == "height_milli_m")
    return &building->height_milli_m;
  return nullptr;
}
inline std::int64_t* part_field164(Part164* part,
                                   const std::string& field) {
  if (field == "level") return &part->level;
  if (field == "width_milli_m") return &part->width_milli_m;
  if (field == "depth_milli_m") return &part->depth_milli_m;
  if (field == "height_milli_m") return &part->height_milli_m;
  if (field == "load_capacity_milli_kn")
    return &part->load_capacity_milli_kn;
  if (field == "dead_load_milli_kn")
    return &part->dead_load_milli_kn;
  if (field == "durability_permille")
    return &part->durability_permille;
  return nullptr;
}
inline std::string unique_part_id164(
    const Building164& building, const std::string& stem) {
  if (building.find_part(stem) == nullptr) return stem;
  for (int n = 2;; ++n) {
    const std::string id = stem + "_" + std::to_string(n);
    if (building.find_part(id) == nullptr) return id;
  }
}
// Raise authored bounds in the same heal when a
// placeholder part would otherwise surface a
// capacity diagnostic in place of the healed
// one; the raise is disclosed in the action.
inline void raise_bounds_for_part164(State164* candidate,
                                     const Building164& building,
                                     std::string* action) {
  if (building.parts.size() >
      candidate->max_parts_per_building) {
    candidate->max_parts_per_building = building.parts.size();
    *action +=
        " and raised authored max parts per building to " +
        std::to_string(candidate->max_parts_per_building) +
        " (disclosed)";
  }
  const std::int64_t dead_load =
      total_dead_load_milli_kn164(building);
  if (dead_load >
      candidate->max_dead_load_per_building_milli_kn) {
    candidate->max_dead_load_per_building_milli_kn = dead_load;
    *action +=
        " and raised authored max dead load per building "
        "to " +
        std::to_string(
            candidate->max_dead_load_per_building_milli_kn) +
        " milli kN (disclosed)";
  }
}
// A placeholder part must not duplicate an
// existing part signature; widen it in authored
// steps until its signature is its own.
inline void uniquify_signature164(Building164* building,
                                  Part164* part) {
  for (int guard = 0; guard < 64; ++guard) {
    bool duplicate = false;
    for (const Part164& other : building->parts) {
      if (other.id == part->id) continue;
      if (other.kind == part->kind &&
          other.level == part->level &&
          other.support_id == part->support_id &&
          other.width_milli_m == part->width_milli_m &&
          other.depth_milli_m == part->depth_milli_m &&
          other.height_milli_m == part->height_milli_m)
        duplicate = true;
    }
    if (!duplicate) return;
    if (part->width_milli_m + 100 <= kMaxPartWidthMilliM164)
      part->width_milli_m += 100;
    else
      part->width_milli_m -= 100;
  }
}
// Support a placeholder part on the structural
// part with the most load headroom, raising that
// support's capacity in the same heal when the
// placeholder's dead load would overload it.
inline std::string placeholder_support164(
    Building164* building, std::int64_t dead_load,
    std::string* action) {
  const Part164* best = nullptr;
  std::int64_t best_headroom = 0;
  for (const Part164* part : distinct_parts164(*building)) {
    if (!part_can_support164(part->kind)) continue;
    const std::int64_t headroom =
        part->load_capacity_milli_kn -
        subtree_dead_load_milli_kn164(*building, part->id);
    if (best == nullptr || headroom > best_headroom) {
      best = part;
      best_headroom = headroom;
    }
  }
  if (best == nullptr) return "";
  const std::string support_id = best->id;
  if (best_headroom < dead_load) {
    Part164* support = mutable_part164(building, support_id);
    const std::int64_t raised =
        subtree_dead_load_milli_kn164(*building, support_id) +
        dead_load;
    support->load_capacity_milli_kn =
        std::min(raised, kMaxLoadMilliKn164);
    *action += " and raised load capacity of support " +
               support_id + " to " +
               std::to_string(support->load_capacity_milli_kn) +
               " milli kN (disclosed placeholder)";
  }
  return support_id;
}
}  // namespace detail

inline std::string heal_first164(State164* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err164("NullTarget", "heal_first");
  const std::vector<Diagnostic164> diagnostics =
      diagnostics164(*state);
  if (diagnostics.empty())
    return detail::err164("NoDiagnostic", "heal_first");
  const Diagnostic164 first = diagnostics.front();
  State164 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind164::CapacityExceeded: {
      if (first.subject == "buildings") {
        candidate.capacity = candidate.buildings.size();
        action = "raised authored building capacity to " +
                 std::to_string(candidate.capacity);
      } else if (first.index < candidate.buildings.size() &&
                 first.reference == "parts") {
        candidate.max_parts_per_building =
            candidate.buildings[first.index].parts.size();
        action =
            "raised authored max parts per building to " +
            std::to_string(candidate.max_parts_per_building);
      } else if (first.index < candidate.buildings.size()) {
        candidate.max_dead_load_per_building_milli_kn =
            total_dead_load_milli_kn164(
                candidate.buildings[first.index]);
        action =
            "raised authored max dead load per building to " +
            std::to_string(
                candidate
                    .max_dead_load_per_building_milli_kn) +
            " milli kN";
      }
      if (!action.empty()) action += " (disclosed)";
      break;
    }
    case DiagnosticKind164::DuplicateBuildingId: {
      if (first.index >= candidate.buildings.size()) break;
      candidate.buildings.erase(
          candidate.buildings.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      action = "dropped duplicate building row " +
               first.subject +
               " (first row kept, disclosed removal)";
      break;
    }
    case DiagnosticKind164::EmptyBuildingName: {
      if (first.index >= candidate.buildings.size()) break;
      Building164& building = candidate.buildings[first.index];
      building.name = building.id;
      action = "authored placeholder building name " +
               building.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind164::ParameterOutOfRange: {
      if (first.index >= candidate.buildings.size()) break;
      Building164& building = candidate.buildings[first.index];
      if (first.entity == "building") {
        std::int64_t* field = detail::building_field164(
            &building, first.reference);
        if (field == nullptr) break;
        for (const detail::ParamDomain164& domain :
             detail::building_domains164(building)) {
          if (first.reference != domain.field) continue;
          action = "clamped " + first.reference + " from " +
                   std::to_string(*field) +
                   " to legal bound " +
                   std::to_string(detail::clamp164(
                       *field, domain.lo, domain.hi)) +
                   " in " + building.id +
                   " (disclosed clamp)";
          *field =
              detail::clamp164(*field, domain.lo, domain.hi);
        }
      } else {
        if (first.sub_index >= building.parts.size()) break;
        Part164& part = building.parts[first.sub_index];
        const std::size_t colon = first.reference.rfind(':');
        if (colon == std::string::npos) break;
        const std::string field_name =
            first.reference.substr(colon + 1);
        std::int64_t* field =
            detail::part_field164(&part, field_name);
        if (field == nullptr) break;
        for (const detail::ParamDomain164& domain :
             detail::part_domains164(part)) {
          if (field_name != domain.field) continue;
          action = "clamped " + field_name + " from " +
                   std::to_string(*field) +
                   " to legal bound " +
                   std::to_string(detail::clamp164(
                       *field, domain.lo, domain.hi)) +
                   " in part " + part.id + " of " +
                   building.id + " (disclosed clamp)";
          *field =
              detail::clamp164(*field, domain.lo, domain.hi);
        }
        // Clamping a roof level up from below zero
        // lands on level 0, which is itself a part
        // conflict; author level 1 in the same
        // heal so no new diagnostic replaces it.
        if (part.kind == PartKind164::Roof && part.level == 0) {
          part.level = 1;
          action +=
              " and authored roof level 1 (disclosed "
              "placeholder)";
        }
        detail::uniquify_signature164(&building, &part);
      }
      break;
    }
    case DiagnosticKind164::CategoryConflict: {
      if (first.index >= candidate.buildings.size()) break;
      Building164& building = candidate.buildings[first.index];
      // Author placeholders for every category
      // rule the building breaks, in one heal, so
      // fixing the first named rule never surfaces
      // the second as a replacement.
      std::string fixes;
      const auto fix = [&fixes](const char* field,
                                std::int64_t* target,
                                std::int64_t placeholder) {
        if (!fixes.empty()) fixes += ", ";
        fixes += std::string(field) + " " +
                 std::to_string(placeholder) + " (was " +
                 std::to_string(*target) + ")";
        *target = placeholder;
      };
      const std::int64_t height_cap =
          height_cap_milli_m164(building.category);
      if (building.height_milli_m > height_cap)
        fix("height_milli_m", &building.height_milli_m,
            height_cap);
      const std::int64_t floor_cap =
          floors_cap164(building.category);
      if (building.floors > floor_cap)
        fix("floors", &building.floors, floor_cap);
      if (building.category == Category164::Industrial &&
          building.footprint_milli_m2 <
              kMinIndustrialFootprintMilliM2164)
        fix("footprint_milli_m2", &building.footprint_milli_m2,
            kMinIndustrialFootprintMilliM2164);
      if (building.category == Category164::Defense) {
        for (Part164& part : building.parts) {
          if (part.material != Material164::Glass &&
              part.material != Material164::Thatch)
            continue;
          const Material164 placeholder =
              (part.kind == PartKind164::Foundation ||
               part.kind == PartKind164::Beam ||
               part.kind == PartKind164::Column)
                  ? Material164::Concrete
                  : Material164::Steel;
          if (!fixes.empty()) fixes += ", ";
          fixes += "material of part " + part.id + " " +
                   material_name164(placeholder) + " (was " +
                   material_name164(part.material) + ")";
          part.material = placeholder;
        }
      }
      if (fixes.empty()) break;
      action = "authored placeholder " + fixes + " for " +
               std::string(category_name164(building.category)) +
               " building " + building.id +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind164::DuplicatePartId: {
      if (first.index >= candidate.buildings.size()) break;
      Building164& building = candidate.buildings[first.index];
      if (first.sub_index >= building.parts.size()) break;
      const std::string part_id =
          building.parts[first.sub_index].id;
      building.parts.erase(
          building.parts.begin() +
          static_cast<std::ptrdiff_t>(first.sub_index));
      action = "dropped duplicate part row " + part_id +
               " in " + building.id +
               " (first row kept, disclosed removal)";
      break;
    }
    case DiagnosticKind164::DuplicatePart: {
      if (first.index >= candidate.buildings.size()) break;
      Building164& building = candidate.buildings[first.index];
      if (first.sub_index >= building.parts.size()) break;
      Part164& part = building.parts[first.sub_index];
      const std::int64_t was = part.width_milli_m;
      part.width_milli_m =
          was + 100 <= kMaxPartWidthMilliM164 ? was + 100
                                              : was - 100;
      detail::uniquify_signature164(&building, &part);
      action = "authored placeholder width_milli_m " +
               std::to_string(part.width_milli_m) +
               " for duplicate part " + part.id + " in " +
               building.id + " (was " + std::to_string(was) +
               ", disclosed placeholder)";
      break;
    }
    case DiagnosticKind164::PartConflict: {
      if (first.index >= candidate.buildings.size()) break;
      Building164& building = candidate.buildings[first.index];
      if (first.sub_index >= building.parts.size()) break;
      Part164& part = building.parts[first.sub_index];
      // Fix every contradiction of the part at
      // once, disclosed.
      std::string fixes;
      const bool weak_material =
          part.material == Material164::Glass ||
          part.material == Material164::Thatch;
      if (weak_material &&
          (part.kind == PartKind164::Foundation ||
           part.kind == PartKind164::Beam ||
           part.kind == PartKind164::Column)) {
        fixes += "material concrete (was " +
                 std::string(material_name164(part.material)) +
                 ")";
        part.material = Material164::Concrete;
      }
      if ((part.kind == PartKind164::Door ||
           part.kind == PartKind164::Window) &&
          part.load_capacity_milli_kn != 0) {
        if (!fixes.empty()) fixes += ", ";
        fixes += "load_capacity_milli_kn 0 (was " +
                 std::to_string(part.load_capacity_milli_kn) +
                 ")";
        part.load_capacity_milli_kn = 0;
      }
      if (part.kind == PartKind164::Foundation &&
          part.level != 0) {
        if (!fixes.empty()) fixes += ", ";
        fixes += "level 0 (was " + std::to_string(part.level) +
                 ")";
        part.level = 0;
      }
      if (part.kind == PartKind164::Roof && part.level == 0) {
        const Part164* support =
            building.find_part(part.support_id);
        const std::int64_t level =
            support == nullptr
                ? 1
                : std::max<std::int64_t>(1, support->level);
        if (!fixes.empty()) fixes += ", ";
        fixes += "level " + std::to_string(level) + " (was 0)";
        part.level = level;
      }
      if (fixes.empty()) break;
      detail::uniquify_signature164(&building, &part);
      action = "authored placeholder " + fixes + " for part " +
               part.id + " in " + building.id +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind164::SupportBroken: {
      if (first.index >= candidate.buildings.size()) break;
      Building164& building = candidate.buildings[first.index];
      if (first.sub_index >= building.parts.size()) break;
      Part164& part = building.parts[first.sub_index];
      if (part.kind == PartKind164::Foundation) {
        action = "cleared support_id " + part.support_id +
                 " of foundation " + part.id + " in " +
                 building.id +
                 " (foundation rests on the ground, "
                 "disclosed placeholder)";
        part.support_id.clear();
        break;
      }
      std::string foundation_id;
      for (const Part164* entry :
           distinct_parts164(building)) {
        if (entry->kind == PartKind164::Foundation &&
            entry->id != part.id) {
          foundation_id = entry->id;
          break;
        }
      }
      if (foundation_id.empty()) {
        foundation_id =
            detail::unique_part_id164(building, "foundation");
        const std::int64_t capacity = std::min(
            kMaxLoadMilliKn164,
            std::max<std::int64_t>(
                100000,
                total_dead_load_milli_kn164(building) + 5000));
        building.parts.push_back(make_part164(
            foundation_id, PartKind164::Foundation,
            Material164::Concrete, "", 0, 10000, 8000, 500,
            capacity, 5000, 900));
        action = "added placeholder foundation " +
                 foundation_id + " to " + building.id +
                 " (disclosed placeholder)";
      }
      Part164& target = building.parts[first.sub_index];
      action += (action.empty() ? "" : " and ") +
                std::string("re-supported part ") + target.id +
                " on " + foundation_id + " in " + building.id +
                " (was support_id " +
                (target.support_id.empty()
                     ? std::string("empty")
                     : target.support_id) +
                ", disclosed placeholder)";
      target.support_id = foundation_id;
      detail::uniquify_signature164(&building, &target);
      detail::raise_bounds_for_part164(&candidate, building,
                                       &action);
      break;
    }
    case DiagnosticKind164::LoadOverLimit: {
      if (first.index >= candidate.buildings.size()) break;
      Building164& building = candidate.buildings[first.index];
      if (first.sub_index >= building.parts.size()) break;
      Part164& part = building.parts[first.sub_index];
      const std::int64_t subtree =
          subtree_dead_load_milli_kn164(building, part.id);
      const std::int64_t placeholder =
          std::min(subtree, kMaxLoadMilliKn164);
      action = "authored placeholder load_capacity_milli_kn " +
               std::to_string(placeholder) + " for part " +
               part.id + " in " + building.id + " (was " +
               std::to_string(part.load_capacity_milli_kn) +
               ", at its subtree dead load, disclosed "
               "placeholder)";
      part.load_capacity_milli_kn = placeholder;
      break;
    }
    case DiagnosticKind164::NoFoundation: {
      if (first.index >= candidate.buildings.size()) break;
      Building164& building = candidate.buildings[first.index];
      const std::string foundation_id =
          detail::unique_part_id164(building, "foundation");
      const std::int64_t capacity = std::min(
          kMaxLoadMilliKn164,
          std::max<std::int64_t>(
              100000,
              total_dead_load_milli_kn164(building) + 5000));
      building.parts.push_back(make_part164(
          foundation_id, PartKind164::Foundation,
          Material164::Concrete, "", 0, 10000, 8000, 500,
          capacity, 5000, 900));
      action = "added placeholder foundation " + foundation_id +
               " to " + building.id +
               " (disclosed placeholder)";
      detail::raise_bounds_for_part164(&candidate, building,
                                       &action);
      break;
    }
    case DiagnosticKind164::NoRoof: {
      if (first.index >= candidate.buildings.size()) break;
      Building164& building = candidate.buildings[first.index];
      std::string support_note;
      const std::string support_id =
          detail::placeholder_support164(&building, 2500,
                                         &support_note);
      if (support_id.empty()) break;
      const Part164* support = building.find_part(support_id);
      const std::int64_t level =
          std::max<std::int64_t>(1, support->level);
      const std::string roof_id =
          detail::unique_part_id164(building, "roof");
      Part164 roof = make_part164(
          roof_id, PartKind164::Roof, Material164::Brick,
          support_id, level, 10400, 8400, 1500, 20000, 2500,
          820);
      detail::uniquify_signature164(&building, &roof);
      building.parts.push_back(roof);
      action = "added placeholder roof " + roof_id + " on " +
               support_id + " to " + building.id +
               " (disclosed placeholder)" + support_note;
      detail::raise_bounds_for_part164(&candidate, building,
                                       &action);
      break;
    }
    case DiagnosticKind164::NoDoor: {
      if (first.index >= candidate.buildings.size()) break;
      Building164& building = candidate.buildings[first.index];
      std::string support_note;
      const std::string support_id =
          detail::placeholder_support164(&building, 200,
                                         &support_note);
      if (support_id.empty()) break;
      const Part164* support = building.find_part(support_id);
      const std::string door_id =
          detail::unique_part_id164(building, "door");
      Part164 door = make_part164(
          door_id, PartKind164::Door, Material164::Wood,
          support_id, support->level, 1000, 100, 2100, 0, 200,
          700);
      detail::uniquify_signature164(&building, &door);
      building.parts.push_back(door);
      action = "added placeholder door " + door_id + " on " +
               support_id + " to " + building.id +
               " (disclosed placeholder)" + support_note;
      detail::raise_bounds_for_part164(&candidate, building,
                                       &action);
      break;
    }
  }
  if (action.empty())
    return detail::err164("HealRefused", first.detail);
  const std::string error = validate_state164(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count164(candidate) >= diagnostics.size())
    return detail::err164(
        "HealNotReducing",
        first.detail + ":before=" +
            std::to_string(diagnostics.size()) + ":after=" +
            std::to_string(diagnostic_count164(candidate)));
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(
                  diagnostic_kind_name164(first.kind)) +
              ": " + action;
  return "";
}

// ---- Honest-gap claims -----------------------------
inline std::string claim_runtime_construction164() {
  return detail::err164(
      "RuntimeConstructionNotDone",
      "authored_data_only:no_part_placed:no_structural_"
      "physics_simulated:no_building_spawned:no_world_"
      "touched");
}
inline std::string claim_persistence164() {
  return detail::err164(
      "PersistenceNotDone",
      "serialize164=canonical_in_memory_text:not_a_saved_"
      "format");
}
inline std::string claim_real_window164() {
  return detail::err164(
      "RealWindowNotVerified",
      "headless_imgui_only:real_click=NOT_VERIFIED:gpu="
      "NOT_VERIFIED");
}

inline std::string describe164(const State164& state) {
  const Summary164 summary = summary164(state);
  std::string out = "building164";
  out += " buildings=" + std::to_string(summary.building_count);
  out += " distinct_buildings=" +
         std::to_string(summary.distinct_building_count);
  out += " parts=" + std::to_string(summary.part_count);
  out += " total_footprint_milli_m2=" +
         std::to_string(summary.total_footprint_milli_m2);
  out += " mean_height_milli_m=" +
         std::to_string(summary.mean_height_milli_m);
  out += " total_dead_load_milli_kn=" +
         std::to_string(summary.total_dead_load_milli_kn);
  out += " withheld_buildings=" +
         std::to_string(summary.withheld_building_count);
  out += " diagnostics=" +
         std::to_string(summary.diagnostic_count);
  out += " summary=" + summary.status;
  out += " capacity=" + std::to_string(state.capacity);
  out += " authored_only=";
  out += state.authored_only ? "true" : "false";
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " runtime_construction=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
struct Probe164 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t building_count = 0;
  std::size_t part_count = 0;
  std::int64_t total_footprint_milli_m2 = 0;
  std::int64_t mean_height_milli_m = 0;
  std::int64_t total_dead_load_milli_kn = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  Summary164 summary;
  std::vector<BuildingRow164> building_rows;
  std::vector<PartRow164> part_rows;
  std::vector<Diagnostic164> diagnostics;
};

struct SectionResult164 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t building_rows_shown = 0;
  std::size_t part_rows_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t integrity_bars_shown = 0;
  std::size_t part_strips_shown = 0;
};

namespace detail {
inline void apply_edit164(State164* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline void status_text164(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "%s", status.c_str());
  } else {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", status.c_str());
    ImGui::PopStyleColor();
  }
}
inline std::string unique_building_id164(
    const State164& state, const std::string& stem) {
  for (int n = 1;; ++n) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%02d", stem.c_str(),
                  n);
    if (state.find_building(buf) == nullptr) return buf;
  }
}
inline std::string withheld_note164(
    const BuildingEvaluation164& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateBuildingId";
  const std::size_t reason_at =
      evaluation.status.rfind(":reason=");
  return "withheld: " +
         (reason_at == std::string::npos
              ? evaluation.status
              : evaluation.status.substr(reason_at + 8));
}
}  // namespace detail

inline SectionResult164 render_section164(
    State164* state, Probe164* probe = nullptr) {
  SectionResult164 result;
  Probe164 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe164();
  if (state == nullptr) {
    result.error =
        detail::err164("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title =
      "Building definitions / parts & integrity (164)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Building definitions / parts & integrity (164)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Building below building65; "
      "authored_only, runtime construction NOT_DONE, "
      "real window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##164"))
    detail::apply_edit164(
        state, load_demo164(state),
        "loaded authored demo (11 building rows, 10 "
        "distinct, 68 parts, 6 named diagnostics; "
        "authored data only, nothing is built)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##164"))
    detail::apply_edit164(
        state, clear164(state),
        "cleared to no building definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##164")) {
    std::string healed;
    const std::string error = heal_first164(state, &healed);
    detail::apply_edit164(
        state, error,
        "healed " + healed +
            " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Building##164")) {
    const std::string id =
        detail::unique_building_id164(*state, "building");
    Building164 building = make_building164(
        id, id, Category164::Residential, 2, 80000, 7000);
    building.parts.push_back(make_part164(
        "foundation", PartKind164::Foundation,
        Material164::Concrete, "", 0, 10000, 8000, 500,
        100000, 5000, 900));
    building.parts.push_back(make_part164(
        "wall_a", PartKind164::Wall, Material164::Brick,
        "foundation", 0, 10000, 300, 3000, 50000, 3000,
        850));
    building.parts.push_back(make_part164(
        "door", PartKind164::Door, Material164::Wood,
        "wall_a", 0, 1000, 100, 2100, 0, 200, 700));
    building.parts.push_back(make_part164(
        "roof", PartKind164::Roof, Material164::Brick,
        "wall_a", 1, 10400, 8400, 1500, 20000, 2500, 820));
    detail::apply_edit164(
        state, add_building164(state, building),
        "added residential building " + id +
            " (foundation + wall + door + roof parts)");
  }

  const std::vector<BuildingRow164> building_rows =
      building_rows164(*state);
  const std::vector<PartRow164> part_rows =
      part_rows164(*state);
  const std::vector<Diagnostic164> diagnostics =
      diagnostics164(*state);
  const Summary164 summary = summary164(*state);
  probe->building_rows = building_rows;
  probe->part_rows = part_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->building_count = summary.building_count;
  probe->part_count = summary.part_count;
  probe->total_footprint_milli_m2 =
      summary.total_footprint_milli_m2;
  probe->mean_height_milli_m = summary.mean_height_milli_m;
  probe->total_dead_load_milli_kn =
      summary.total_dead_load_milli_kn;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu building definitions (%zu distinct, known "
      "total footprint %lld milli m2, mean height %lld "
      "milli m, %zu withheld), %zu parts, total dead "
      "load %lld milli kN, capacity %zu, %zu "
      "diagnostics (%zu building, %zu part, %zu "
      "capacity), summary %s",
      summary.building_count, summary.distinct_building_count,
      static_cast<long long>(
          summary.total_footprint_milli_m2),
      static_cast<long long>(summary.mean_height_milli_m),
      summary.withheld_building_count, summary.part_count,
      static_cast<long long>(summary.total_dead_load_milli_kn),
      state->capacity, summary.diagnostic_count,
      summary.building_diag_count, summary.part_diag_count,
      summary.capacity_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Integrity bars: integrity permille per
  // authored building row, load ratio as a marker.
  // Withheld rows are grey and named, never shown
  // as a value.
  if (!state->buildings.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h *
            static_cast<float>(state->buildings.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##building164_integrity", ImVec2(0.0f, canvas_h),
            true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float bar_x = origin.x + label_w;
      const float bar_w = std::max(
          80.0f, ImGui::GetContentRegionAvail().x - label_w -
                     500.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "building (category, floors, height)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "integrity permille (marker: load "
                    "ratio)");
      const ImU32 category_colors[5] = {
          IM_COL32(80, 140, 240, 255),
          IM_COL32(120, 170, 90, 255),
          IM_COL32(240, 170, 80, 255),
          IM_COL32(220, 90, 90, 255),
          IM_COL32(70, 190, 200, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->buildings.size();
           ++i) {
        const Building164& building = state->buildings[i];
        const bool duplicate =
            !seen.insert(building.id).second;
        const BuildingEvaluation164 evaluation =
            evaluate_building164(*state, building.id);
        const float y =
            origin.y + 26.0f +
            strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, %lld floors, height %lld)",
            building.id.c_str(),
            category_name164(building.category),
            static_cast<long long>(building.floors),
            static_cast<long long>(building.height_milli_m));
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 bar_min(bar_x, y + 4.0f);
        const ImVec2 bar_max(bar_x + bar_w,
                             y + strip_h - 6.0f);
        draw->AddRectFilled(bar_min, bar_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld) {
          const float fraction =
              static_cast<float>(
                  evaluation.integrity_permille) /
              1000.0f;
          const int color_index =
              static_cast<int>(building.category);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * std::min(fraction, 1.0f),
                     bar_max.y),
              category_colors[color_index]);
          const float ratio_fraction = std::min(
              1.0f,
              static_cast<float>(
                  evaluation.load_ratio_permille) /
                  1000.0f);
          const float ratio_x = bar_x + bar_w * ratio_fraction;
          draw->AddLine(ImVec2(ratio_x, bar_min.y),
                        ImVec2(ratio_x, bar_max.y),
                        IM_COL32(250, 210, 90, 255), 2.0f);
        }
        draw->AddRect(bar_min, bar_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0,
                      1.0f);
        std::string note_text;
        if (duplicate || evaluation.withheld) {
          note_text =
              detail::withheld_note164(evaluation, duplicate);
        } else {
          note_text =
              std::to_string(evaluation.integrity_permille) +
              " permille, load ratio " +
              std::to_string(evaluation.load_ratio_permille) +
              ", depth " +
              std::to_string(evaluation.max_support_depth) +
              ", " +
              std::to_string(evaluation.supported_part_count) +
              "/" + std::to_string(evaluation.part_count) +
              " supported";
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s",
                      note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.integrity_bars_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Integrity bars: authored rows only; withheld "
        "buildings are grey and named, nothing is "
        "built or simulated.");
  }

  // Part strips: one block per distinct part,
  // width by dead load, coloured by kind.
  // Withheld buildings are grey and named.
  if (!state->buildings.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h *
            static_cast<float>(state->buildings.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##building164_parts", ImVec2(0.0f, canvas_h),
            true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float plot_x = origin.x + label_w;
      const float plot_w = std::max(
          80.0f, ImGui::GetContentRegionAvail().x - label_w -
                     500.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "building (parts, foundations, roofs)");
      draw->AddText(ImVec2(plot_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "part blocks by kind, width = dead "
                    "load");
      const ImU32 kind_colors[9] = {
          IM_COL32(140, 145, 155, 255),
          IM_COL32(190, 140, 90, 255),
          IM_COL32(120, 170, 90, 255),
          IM_COL32(220, 90, 90, 255),
          IM_COL32(250, 210, 90, 255),
          IM_COL32(120, 200, 240, 255),
          IM_COL32(160, 90, 220, 255),
          IM_COL32(90, 120, 200, 255),
          IM_COL32(120, 200, 190, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->buildings.size();
           ++i) {
        const Building164& building = state->buildings[i];
        const bool duplicate =
            !seen.insert(building.id).second;
        const BuildingEvaluation164 evaluation =
            evaluate_building164(*state, building.id);
        const float y =
            origin.y + 26.0f +
            strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu parts, %zu foundations, %zu roofs)",
            building.id.c_str(), evaluation.part_count,
            evaluation.foundation_count,
            evaluation.roof_count);
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 plot_min(plot_x, y + 4.0f);
        const ImVec2 plot_max(plot_x + plot_w,
                              y + strip_h - 6.0f);
        draw->AddRectFilled(plot_min, plot_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld &&
            evaluation.total_dead_load_milli_kn > 0) {
          float cursor = plot_x;
          for (const Part164* part :
               distinct_parts164(building)) {
            const float block_w =
                plot_w *
                static_cast<float>(part->dead_load_milli_kn) /
                static_cast<float>(
                    evaluation.total_dead_load_milli_kn);
            const int color_index =
                static_cast<int>(part->kind);
            draw->AddRectFilled(
                ImVec2(cursor, plot_min.y),
                ImVec2(cursor + block_w, plot_max.y),
                kind_colors[color_index]);
            draw->AddRect(
                ImVec2(cursor, plot_min.y),
                ImVec2(cursor + block_w, plot_max.y),
                IM_COL32(20, 22, 28, 255), 0.0f, 0, 1.0f);
            if (block_w > 44.0f)
              draw->AddText(
                  ImVec2(cursor + 3.0f, y + 7.0f),
                  IM_COL32(20, 22, 28, 255), part->id.c_str());
            cursor += block_w;
          }
        }
        draw->AddRect(plot_min, plot_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0,
                      1.0f);
        std::string note_text;
        if (duplicate || evaluation.withheld) {
          note_text =
              detail::withheld_note164(evaluation, duplicate);
        } else {
          note_text =
              std::to_string(evaluation.part_count) +
              " parts, dead load " +
              std::to_string(
                  evaluation.total_dead_load_milli_kn) +
              " milli kN";
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s",
                      note_text.c_str());
        draw->AddText(ImVec2(plot_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.part_strips_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Part strips: authored parts only (foundation "
        "grey, wall tan, floor green, roof red, door "
        "yellow, window blue, stair purple, column "
        "slate, beam teal); withheld buildings are "
        "grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic164& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!building_rows.empty() &&
      ImGui::BeginTable("##building164_buildings_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Building", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Category", ImGuiTableColumnFlags_WidthFixed, 150.0f);
    ImGui::TableSetupColumn(
        "Floors / height", ImGuiTableColumnFlags_WidthFixed,
        190.0f);
    ImGui::TableSetupColumn(
        "Footprint", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Integrity", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Parts", ImGuiTableColumnFlags_WidthFixed, 110.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const BuildingRow164& row : building_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.building_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.category.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld floors, %lld milli m",
                  static_cast<long long>(row.floors),
                  static_cast<long long>(row.height_milli_m));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli m2",
          static_cast<long long>(row.footprint_milli_m2));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.integrity_permille),
          static_cast<long long>(row.load_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu parts", row.part_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text164(row.status);
      ++result.building_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!part_rows.empty() &&
      ImGui::BeginTable("##building164_parts_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Building", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Part", ImGuiTableColumnFlags_WidthFixed, 150.0f);
    ImGui::TableSetupColumn(
        "Kind / material", ImGuiTableColumnFlags_WidthFixed,
        190.0f);
    ImGui::TableSetupColumn(
        "Support / level", ImGuiTableColumnFlags_WidthFixed,
        190.0f);
    ImGui::TableSetupColumn(
        "Capacity / dead load",
        ImGuiTableColumnFlags_WidthFixed, 230.0f);
    ImGui::TableSetupColumn(
        "Depth", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const PartRow164& row : part_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.building_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.part_id.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%s / %s", row.kind.c_str(),
                  row.material.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%s / level %lld",
                  row.support_id.empty()
                      ? "(ground)"
                      : row.support_id.c_str(),
                  static_cast<long long>(row.level));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld / %lld milli kN",
          static_cast<long long>(row.load_capacity_milli_kn),
          static_cast<long long>(row.dead_load_milli_kn));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu", row.support_depth);
      ImGui::TableSetColumnIndex(6);
      detail::status_text164(row.status);
      ++result.part_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!state->last_error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.45f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", state->last_error.c_str());
    ImGui::PopStyleColor();
  } else if (!state->last_status.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImGui::GetStyleColorVec4(
                              ImGuiCol_TextDisabled));
    ImGui::TextWrapped("%s", state->last_status.c_str());
    ImGui::PopStyleColor();
  }
  probe->footer = describe164(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::building164
