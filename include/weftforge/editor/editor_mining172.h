#pragma once

// Shuttleforge editor, 172nd cut B group
// (2026-12-27): editor mining / resource-point
// upgrade (mine definitions, node table with
// authored mineral definitions, haulage-drift
// link table and connectivity diagnostics
// data layer), mounted as a section of the
// existing Ecology panel (panels79 draw_ecology
// over ecology65, below the ecology65 species
// rows / distribution zones / zone map, the
// encounter157 section, the ecology165 biome
// definition section and the fisheries171
// site section), not a new panel: mines
// are the extractive side of the ecology the
// panel already authors, so the mine
// definitions live beside the species and
// zones. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a mine; no node table, no mineral
// definition, no haulage-drift link and no
// ore balance exists in the editor):
//   - mine definitions: id / name / kind
//     (underground, open_pit, placer,
//     quarry, drilling_field, deep_shaft, block_cave
//     or solution_mine) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- ventilation pressure in
//     milli kPa [100, 1000000], lease area
//     in milli ha [1, 400000000000], annual
//     inflow in milli cm [0, 300000], daily
//     ore demand and authored daily hoist
//     capacity in milli t [0, 2000000000000],
//     ore extracted / ore shipped / tailings
//     losses in milli t per day
//     [0, 2000000000000], backfill share
//     in milli permille [0, 1000000] and ambient
//     temperature in milli deg C [-10000,
//     60000]. A parameter outside its legal
//     domain is a ParameterOutOfRange
//     diagnostic, never clamped silently; an
//     edit that would author one is refused by
//     name. The mine kind must also agree with
//     the numbers that define it (each kind
//     states a legal lease-area / inflow
//     / backfill-share / haulage-drift-pressure /
//     temperature window, see
//     mine_kind_range172: an deep_shaft authors
//     annual inflow exactly 0, a placer
//     mine at least ten percent backfill share,
//     an underground mine at least 110 kPa), else
//     MineKindConflict. Authored ore must
//     conserve exactly: ore extracted equals
//     ore shipped plus tailings losses, else
//     OreImbalance; authored daily ore
//     demand over the authored daily hoist
//     capacity is CapacityExceeded;
//   - a node table per mine: node id, name,
//     kind (haulage_junction / weighbridge / vent_gate /
//     pump_station / crusher_hub / shaft_head /
//     extraction_face / stockpile), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], ore_grade
//     in milli permille [100, 1000000], flow
//     capacity in milli t/day [0, 1000000000],
//     signed net ore flow in milli t/day
//     [-1000000000, 1000000000] (positive =
//     shaft head supply or stockpile release,
//     negative = mineral uptake or stockpile
//     filling), stockpiled ore and stockpile capacity
//     in milli t [0, 1000000000000], and an
//     authored mineral definition: mineral (barren /
//     iron_ore / native_copper / gold_ore / coal / bauxite
//     / lithium_ore / aggregate), extraction stage in
//     milli stages [0, 5000] (1000 proven, 2000
//     development, 3000 extracting, 4000 depleting,
//     5000 exhausted), extraction need in milli
//     mm/day [0, 20000], ventilation need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only an extraction_face authors a
//     non-barren mineral (with stage at least 1000
//     and positive extraction / ventilation need); every
//     other node authors barren with zero stage
//     and needs, else TopologyConflict. A mineral
//     node whose ore_grade is below twenty
//     milli permille per milli t/day of extraction
//     need is LowGradeRisk; above 900000 milli
//     permille (native_copper and solution_mine mines exempt) is
//     GradeAnomalyRisk; an inverted temperature
//     window, or mine ambient temperature
//     outside the mineral window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a weighbridge with degree
//     above one or a haulage_junction with degree below
//     two is TopologyConflict. Net ore flow must
//     agree with the node kind (a shaft_head
//     never authors negative net ore flow, a
//     extraction_face never positive, haulage_junction /
//     weighbridge / vent_gate / pump_station /
//     crusher_hub author exactly zero, a
//     stockpile may fill or release), else
//     TopologyConflict; net ore flow beyond the
//     authored haul capacity is
//     CapacityExceeded. Only a stockpile may
//     author stockpiled ore or stockpile capacity,
//     stockpiled ore over stockpile capacity is
//     CapacityExceeded, and a stockpile flowing
//     with no stockpile capacity is
//     TopologyConflict;
//   - a haulage-drift link table per mine:
//     link id, name, kind (main_drift /
//     lateral_drift / connector / vent_link /
//     conveyor_link / spur_drift), support
//     (concrete / steel_arch / timber_set /
//     rail_track / conveyor_belt / vent_duct), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], door count in
//     milli doors [1000, 20000], drift section
//     in milli m2 [1000, 200000], support rating
//     in milli kPa [0, 1000000], haulage_loss share
//     in milli permille [0, 200000], flow and
//     haul capacity in milli t/day
//     [0, 1000000000] and authored haulage_loss in
//     milli t/day [0, 1000000000]. A from / to
//     naming no node in the mine is
//     DanglingNode; duplicate link ids and
//     duplicate link signatures (same
//     unordered nodes, kind, support and
//     parameters) are named; kind / support /
//     mine-kind contradictions (a lateral_drift
//     outside a open_pit / placer / quarry
//     / block_cave mine, a conveyor_belt support outside
//     an deep_shaft / placer / quarry mine
//     or a non-conveyor-belt support inside an deep_shaft,
//     a drilling_field link rated over 30000 or a
//     solution_mine link over 10000 milli kPa, a
//     deep_shaft haulage_loss share over 40000 milli
//     permille, a fractional door count, a
//     self-loop, a support rating under the
//     mine ventilation pressure, a vent_link
//     touching no vent_gate node, a conveyor_link
//     touching no pump_station or crusher_hub node)
//     are TopologyConflict; authored haulage_loss
//     that disagrees with flow times haulage_loss
//     share beyond ten percent plus 1000 milli
//     t/day is HaulageLossConflict; a link ore flow
//     over its authored haul capacity is
//     CapacityExceeded; a mine whose touched
//     nodes split into more than one connected
//     component is DisconnectedComponent (one
//     diagnostic per mine);
//   - pure-function mine summary: node and
//     link totals, component count,
//     shaft_head / extraction_face / stockpile node
//     counts, total signed net ore flow, total
//     stockpiled ore and stockpile capacity, stockpile
//     fill in permille, mean extraction stage and
//     mean ventilation need over mineral nodes, total
//     stock extraction need, total link length,
//     mean support rating, total link ore flow
//     and haul capacity, ore balance residual,
//     demand ratio in permille (daily ore
//     demand over authored daily hoist
//     capacity), distinct node-kind /
//     link-kind / support counts and a
//     connectivity index in permille (link
//     richness plus node-kind, link-kind and
//     support breadth, capped, divided by the
//     component count), plus a health figure
//     (connectivity minus half the demand ratio,
//     capped), withheld by name under a
//     diagnostic that makes the figure
//     untrustworthy, never guessed. An empty
//     name does not withhold a figure. This is
//     authored-data arithmetic, not an extraction or
//     haulage simulation;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / shop158 /
//     craft159 / loot160 / buff161 / weather162
//     / vehicle163 / building164 / ecology165 /
//     water166 / road167 / power168 paradigm),
//     16 kinds: duplicate mine id, empty mine
//     name, parameter out of range, mine-kind
//     conflict, duplicate node id, duplicate
//     link, topology conflict, haulage_loss
//     conflict, ore imbalance, dangling node,
//     isolated node, disconnected component,
//     authored capacity exceeded (mine rows,
//     nodes per mine, links per mine, total
//     length per mine, link ore flow, daily ore
//     demand, node net ore flow, stockpiled ore),
//     low-grade risk, grade-anomaly and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed line;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize172).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; mine kind and
//     every mine parameter are authored
//     atomically, a node kind, mineral definition
//     and parameters are authored atomically and
//     a link kind, support, nodes and
//     parameters are authored atomically, so no
//     intermediate diagnostic is created.
//     Renaming a node rewrites link node
//     references to it in the same candidate;
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings
//     / count / shape / enum / number / range /
//     escape / missing-end / trailing text is
//     refused by name.
//
// Honest limits: runtime extraction simulation
// NOT_DONE (nothing here extracts a mineral, advances
// an extraction stage or touches a solver),
// haulage simulation NOT_DONE (no ore
// moves over time, no stockpile fills or
// releases, no ore_grade changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize172 is
// canonical in-memory text, not a saved format),
// real window / real click / GPU NOT_VERIFIED.
// A3 unauthorized, no AiPolicy widened, no claim
// of surpassing UE.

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

namespace wf::editor::mining172 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeExtractionSimulationDone = false;
inline constexpr bool kHaulageSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredMiningOnly = true;
inline constexpr std::size_t kAppPanelCount172 = 68;
inline constexpr std::size_t kI18nEntryCount172 = 114;
inline constexpr std::size_t kCjkMergeCount172 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxMines172 = 256;
inline constexpr std::size_t kMaxNodesPerMine172 = 1024;
inline constexpr std::size_t kMaxLinksPerMine172 = 2048;
inline constexpr std::size_t kMaxIdLength172 = 64;
inline constexpr std::size_t kMaxNodeIdLength172 = 48;
inline constexpr std::size_t kMaxNameLength172 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinVentilationPressureMilliKpa172 = 100;
inline constexpr std::int64_t kMaxVentilationPressureMilliKpa172 =
    1000000;
inline constexpr std::int64_t kMaxLeaseAreaMilliHa172 =
    400000000000LL;
inline constexpr std::int64_t kMaxAnnualInflowMilliCm172 = 300000;
inline constexpr std::int64_t kMaxDailyOreMilliT172 =
    2000000000000LL;
inline constexpr std::int64_t kMaxOreMilliTDay172 =
    2000000000000LL;
inline constexpr std::int64_t kMaxBackfillShareMilliPermille172 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC172 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC172 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM172 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeHaulCapacityMilliTDay172 =
    1000000000;
inline constexpr std::int64_t kMaxNetOreFlowMilliTDay172 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm172 = 10000000;
inline constexpr std::int64_t kMinDoorCountMilli172 = 1000;
inline constexpr std::int64_t kMaxDoorCountMilli172 = 20000;
inline constexpr std::int64_t kMinDriftSectionMilliM2172 = 1000;
inline constexpr std::int64_t kMaxDriftSectionMilliM2172 = 200000;
inline constexpr std::int64_t kMaxSupportRatingMilliKpa172 =
    1000000;
inline constexpr std::int64_t kMaxLossShareMilliPermille172 = 200000;
inline constexpr std::int64_t kMaxLinkHaulMilliTDay172 =
    1000000000;
inline constexpr std::int64_t kMaxHaulageLossMilliTDay172 = 1000000000;
inline constexpr std::int64_t
    kMaxStockpiledOreMilliT172 = 1000000000000LL;
inline constexpr std::int64_t kMaxDrillingFieldSupportRatingMilliKpa172 = 30000;
inline constexpr std::int64_t kMaxSolutionMineSupportRatingMilliKpa172 =
    10000;
inline constexpr std::int64_t kMaxDeepShaftLossShareMilliPermille172 =
    40000;
inline constexpr std::int64_t kMinOreGradeMilliPermille172 = 100;
inline constexpr std::int64_t kMaxOreGradeMilliPermille172 =
    1000000;
inline constexpr std::int64_t kMaxExtractionStageMilli172 = 5000;
inline constexpr std::int64_t kMaxExtractionNeedMilliTDay172 = 20000;
inline constexpr std::int64_t kMaxVentilationNeedMilliHoursDay172 = 24000;
// Low-grade threshold: ore grade (milli
// permille) below this factor times the mineral
// extraction need (milli t/day) is LowGradeRisk.
inline constexpr std::int64_t kLowGradePerExtractionNeed172 = 20;
inline constexpr std::int64_t
    kGradeAnomalyOreGradeMilliPermille172 = 900000;

enum class MineKind172 {
  Underground,
  OpenPit,
  Placer,
  Quarry,
  DrillingField,
  DeepShaft,
  BlockCave,
  SolutionMine,
};

inline const char* mine_kind_name172(MineKind172 mine_kind) {
  switch (mine_kind) {
    case MineKind172::Underground: return "underground";
    case MineKind172::OpenPit: return "open_pit";
    case MineKind172::Placer: return "placer";
    case MineKind172::Quarry: return "quarry";
    case MineKind172::DrillingField: return "drilling_field";
    case MineKind172::DeepShaft: return "deep_shaft";
    case MineKind172::BlockCave: return "block_cave";
    case MineKind172::SolutionMine: return "solution_mine";
  }
  return "underground";
}

// Window that defines a mine_kind. A mine
// authored outside its window is a
// MineKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct MineKindRange172 {
  std::int64_t area_lo;
  std::int64_t area_hi;
  std::int64_t inflow_lo;
  std::int64_t inflow_hi;
  std::int64_t backfill_lo;
  std::int64_t backfill_hi;
  std::int64_t pressure_lo;
  std::int64_t pressure_hi;
  std::int64_t temperature_lo;
  std::int64_t temperature_hi;
};

inline MineKindRange172 mine_kind_range172(
    MineKind172 mine_kind) {
  switch (mine_kind) {
    case MineKind172::Underground:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case MineKind172::OpenPit:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case MineKind172::Placer:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case MineKind172::Quarry:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case MineKind172::DrillingField:
      return {1, 100000000, 30000, 150000, 0, 1000000, 100,
              30000, -10000, 50000};
    case MineKind172::DeepShaft:
      return {10000, 500000000, 0, 0, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case MineKind172::BlockCave:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case MineKind172::SolutionMine:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, 10000, 45000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind172 {
  HaulageJunction,
  Weighbridge,
  VentGate,
  PumpStation,
  CrusherHub,
  ShaftHead,
  ExtractionFace,
  Stockpile,
};

inline const char* node_kind_name172(NodeKind172 kind) {
  switch (kind) {
    case NodeKind172::HaulageJunction: return "haulage_junction";
    case NodeKind172::Weighbridge: return "weighbridge";
    case NodeKind172::VentGate:
      return "vent_gate";
    case NodeKind172::PumpStation: return "pump_station";
    case NodeKind172::CrusherHub: return "crusher_hub";
    case NodeKind172::ShaftHead: return "shaft_head";
    case NodeKind172::ExtractionFace: return "extraction_face";
    case NodeKind172::Stockpile: return "stockpile";
  }
  return "haulage_junction";
}

enum class LinkKind172 {
  MainDrift,
  LateralDrift,
  ConnectorDrift,
  VentLink,
  ConveyorLink,
  SpurDrift,
};

inline const char* link_kind_name172(LinkKind172 kind) {
  switch (kind) {
    case LinkKind172::MainDrift: return "main_drift";
    case LinkKind172::LateralDrift: return "lateral_drift";
    case LinkKind172::ConnectorDrift: return "connector_drift";
    case LinkKind172::VentLink:
      return "vent_link";
    case LinkKind172::ConveyorLink:
      return "conveyor_link";
    case LinkKind172::SpurDrift: return "spur_drift";
  }
  return "main_drift";
}

enum class Support172 {
  Concrete,
  SteelArch,
  TimberSet,
  RailTrack,
  ConveyorBelt,
  VentDuct,
};

inline const char* support_name172(Support172 support) {
  switch (support) {
    case Support172::Concrete: return "concrete";
    case Support172::SteelArch: return "steel_arch";
    case Support172::TimberSet: return "timber_set";
    case Support172::RailTrack: return "rail_track";
    case Support172::ConveyorBelt: return "conveyor_belt";
    case Support172::VentDuct: return "vent_duct";
  }
  return "concrete";
}

enum class Mineral172 {
  Barren,
  IronOre,
  NativeCopper,
  GoldOre,
  Coal,
  Bauxite,
  LithiumOre,
  Aggregate,
};

inline const char* mineral_name172(Mineral172 mineral) {
  switch (mineral) {
    case Mineral172::Barren: return "barren";
    case Mineral172::IronOre: return "iron_ore";
    case Mineral172::NativeCopper: return "native_copper";
    case Mineral172::GoldOre: return "gold_ore";
    case Mineral172::Coal: return "coal";
    case Mineral172::Bauxite: return "bauxite";
    case Mineral172::LithiumOre: return "lithium_ore";
    case Mineral172::Aggregate: return "aggregate";
  }
  return "barren";
}

enum class DiagnosticKind172 {
  DuplicateMineId,
  EmptyMineName,
  ParameterOutOfRange,
  MineKindConflict,
  DuplicateNodeId,
  DuplicateLink,
  TopologyConflict,
  HaulageLossConflict,
  OreImbalance,
  DanglingNode,
  IsolatedNode,
  DisconnectedComponent,
  CapacityExceeded,
  LowGradeRisk,
  GradeAnomalyRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name172(
    DiagnosticKind172 kind) {
  switch (kind) {
    case DiagnosticKind172::DuplicateMineId:
      return "DuplicateMineId";
    case DiagnosticKind172::EmptyMineName:
      return "EmptyMineName";
    case DiagnosticKind172::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind172::MineKindConflict:
      return "MineKindConflict";
    case DiagnosticKind172::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind172::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind172::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind172::HaulageLossConflict:
      return "HaulageLossConflict";
    case DiagnosticKind172::OreImbalance:
      return "OreImbalance";
    case DiagnosticKind172::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind172::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind172::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind172::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind172::LowGradeRisk:
      return "LowGradeRisk";
    case DiagnosticKind172::GradeAnomalyRisk:
      return "GradeAnomalyRisk";
    case DiagnosticKind172::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err172(const char* name,
                          const std::string& detail) {
  return std::string("Mining172") + name + ":" + detail;
}
inline bool valid_id172(const std::string& id,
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
inline bool blank172(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free172(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp172(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node172 {
  std::string id;
  std::string name;
  NodeKind172 kind = NodeKind172::HaulageJunction;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t ore_grade_milli_permille = 10000;
  std::int64_t haul_capacity_milli_t_day = 2000000;
  // Signed net ore flow: positive shaft-head
  // supply or stockpile release, negative mineral
  // uptake or stockpile filling, zero for
  // passive node kinds.
  std::int64_t net_ore_flow_milli_t_day = 0;
  // Stockpile only: stockpiled ore never above
  // stockpile capacity (CapacityExceeded).
  std::int64_t stockpiled_ore_milli_t = 0;
  std::int64_t stockpile_capacity_milli_t = 0;
  // Authored mineral definition. Only an extraction_face
  // authors a non-barren mineral; every other node
  // authors barren with zero stage and needs.
  Mineral172 mineral = Mineral172::Barren;
  std::int64_t extraction_stage_milli = 0;
  std::int64_t extraction_need_milli_t_day = 0;
  std::int64_t ventilation_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node172& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           ore_grade_milli_permille == o.ore_grade_milli_permille &&
           haul_capacity_milli_t_day ==
               o.haul_capacity_milli_t_day &&
           net_ore_flow_milli_t_day == o.net_ore_flow_milli_t_day &&
           stockpiled_ore_milli_t ==
               o.stockpiled_ore_milli_t &&
           stockpile_capacity_milli_t ==
               o.stockpile_capacity_milli_t &&
           mineral == o.mineral &&
           extraction_stage_milli == o.extraction_stage_milli &&
           extraction_need_milli_t_day ==
               o.extraction_need_milli_t_day &&
           ventilation_need_milli_hours_day ==
               o.ventilation_need_milli_hours_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link172 {
  std::string id;
  std::string name;
  LinkKind172 kind = LinkKind172::MainDrift;
  Support172 support = Support172::Concrete;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t door_count_milli = 2000;
  std::int64_t drift_section_milli_m2 = 70000;
  std::int64_t support_rating_milli_kpa = 35000;
  std::int64_t loss_share_milli_permille = 20000;
  std::int64_t ore_flow_milli_t_day = 1000000;
  std::int64_t haul_capacity_milli_t_day = 2000000;
  std::int64_t haulage_loss_milli_t_day = 20000;
  bool operator==(const Link172& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           support == o.support && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           door_count_milli == o.door_count_milli &&
           drift_section_milli_m2 == o.drift_section_milli_m2 &&
           support_rating_milli_kpa == o.support_rating_milli_kpa &&
           loss_share_milli_permille == o.loss_share_milli_permille &&
           ore_flow_milli_t_day == o.ore_flow_milli_t_day &&
           haul_capacity_milli_t_day ==
               o.haul_capacity_milli_t_day &&
           haulage_loss_milli_t_day == o.haulage_loss_milli_t_day;
  }
};

struct Mine172 {
  std::string id;
  std::string name;
  MineKind172 kind = MineKind172::OpenPit;
  std::int64_t ventilation_pressure_milli_kpa = 10000;
  std::int64_t lease_area_milli_ha = 5000000;
  std::int64_t annual_inflow_milli_cm = 50000;
  std::int64_t daily_ore_demand_milli_t = 60000000;
  // Authored daily capacity, milli t per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_hoist_capacity_milli_t = 120000000;
  std::int64_t ore_extracted_milli_t_day = 70000000;
  std::int64_t ore_shipped_milli_t_day = 60000000;
  std::int64_t tailings_losses_milli_t_day = 10000000;
  std::int64_t backfill_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node172> nodes;
  std::vector<Link172> links;
  const Node172* find_node(const std::string& node_id) const {
    for (const Node172& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link172* find_link(
      const std::string& link_id) const {
    for (const Link172& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Mine172& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           ventilation_pressure_milli_kpa == o.ventilation_pressure_milli_kpa &&
           lease_area_milli_ha == o.lease_area_milli_ha &&
           annual_inflow_milli_cm == o.annual_inflow_milli_cm &&
           daily_ore_demand_milli_t ==
               o.daily_ore_demand_milli_t &&
           daily_hoist_capacity_milli_t ==
               o.daily_hoist_capacity_milli_t &&
           ore_extracted_milli_t_day ==
               o.ore_extracted_milli_t_day &&
           ore_shipped_milli_t_day ==
               o.ore_shipped_milli_t_day &&
           tailings_losses_milli_t_day ==
               o.tailings_losses_milli_t_day &&
           backfill_share_milli_permille ==
               o.backfill_share_milli_permille &&
           temperature_milli_c == o.temperature_milli_c &&
           nodes == o.nodes && links == o.links;
  }
};

struct State172 {
  std::size_t capacity = 64;  // authored mine rows
  // Authored node / link bounds per mine.
  std::size_t max_nodes_per_mine = 128;
  std::size_t max_links_per_mine = 256;
  // Authored total-length bound per mine, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_mine = 100000000;
  std::vector<Mine172> mines;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateMineId diagnostic, never used.
  const Mine172* find_mine(const std::string& id) const {
    for (const Mine172& mine : mines)
      if (mine.id == id) return &mine;
    return nullptr;
  }
  bool operator==(const State172& o) const {
    return capacity == o.capacity &&
           max_nodes_per_mine == o.max_nodes_per_mine &&
           max_links_per_mine ==
               o.max_links_per_mine &&
           max_total_length_per_mine ==
               o.max_total_length_per_mine &&
           mines == o.mines &&
           authored_only == o.authored_only;
  }
};

inline State172 make_default_state172() { return State172(); }

inline Node172 make_node172(
    const std::string& id, const std::string& name,
    NodeKind172 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t ore_grade_milli_permille,
    std::int64_t haul_capacity_milli_t_day,
    std::int64_t net_ore_flow_milli_t_day,
    std::int64_t stockpiled_ore_milli_t = 0,
    std::int64_t stockpile_capacity_milli_t = 0) {
  Node172 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.ore_grade_milli_permille = ore_grade_milli_permille;
  node.haul_capacity_milli_t_day = haul_capacity_milli_t_day;
  node.net_ore_flow_milli_t_day = net_ore_flow_milli_t_day;
  node.stockpiled_ore_milli_t = stockpiled_ore_milli_t;
  node.stockpile_capacity_milli_t = stockpile_capacity_milli_t;
  if (kind == NodeKind172::ExtractionFace) {
    // Convenience mineral definition for a mineral
    // node; set_node172 authors it atomically
    // when a different mineral is wanted.
    node.mineral = Mineral172::IronOre;
    node.extraction_stage_milli = 3000;
    node.extraction_need_milli_t_day = 5000;
    node.ventilation_need_milli_hours_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link172 make_link172(
    const std::string& id, const std::string& name,
    LinkKind172 kind, Support172 support,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t door_count_milli, std::int64_t drift_section_milli_m2,
    std::int64_t support_rating_milli_kpa,
    std::int64_t loss_share_milli_permille,
    std::int64_t ore_flow_milli_t_day,
    std::int64_t haul_capacity_milli_t_day,
    std::int64_t haulage_loss_milli_t_day) {
  Link172 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.support = support;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.door_count_milli = door_count_milli;
  link.drift_section_milli_m2 = drift_section_milli_m2;
  link.support_rating_milli_kpa = support_rating_milli_kpa;
  link.loss_share_milli_permille = loss_share_milli_permille;
  link.ore_flow_milli_t_day = ore_flow_milli_t_day;
  link.haul_capacity_milli_t_day = haul_capacity_milli_t_day;
  link.haulage_loss_milli_t_day = haulage_loss_milli_t_day;
  return link;
}

inline Mine172 make_mine172(
    const std::string& id, const std::string& name,
    MineKind172 kind, std::int64_t ventilation_pressure_milli_kpa,
    std::int64_t lease_area_milli_ha,
    std::int64_t annual_inflow_milli_cm,
    std::int64_t daily_ore_demand_milli_t,
    std::int64_t daily_hoist_capacity_milli_t,
    std::int64_t ore_extracted_milli_t_day,
    std::int64_t ore_shipped_milli_t_day,
    std::int64_t tailings_losses_milli_t_day,
    std::int64_t backfill_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Mine172 mine;
  mine.id = id;
  mine.name = name;
  mine.kind = kind;
  mine.ventilation_pressure_milli_kpa = ventilation_pressure_milli_kpa;
  mine.lease_area_milli_ha = lease_area_milli_ha;
  mine.annual_inflow_milli_cm = annual_inflow_milli_cm;
  mine.daily_ore_demand_milli_t =
      daily_ore_demand_milli_t;
  mine.daily_hoist_capacity_milli_t =
      daily_hoist_capacity_milli_t;
  mine.ore_extracted_milli_t_day = ore_extracted_milli_t_day;
  mine.ore_shipped_milli_t_day = ore_shipped_milli_t_day;
  mine.tailings_losses_milli_t_day =
      tailings_losses_milli_t_day;
  mine.backfill_share_milli_permille =
      backfill_share_milli_permille;
  mine.temperature_milli_c = temperature_milli_c;
  return mine;
}

// ---- Pure-function data layer ----------------------
// Pure functions of the authored rows. Distinct
// nodes / links are first rows per id;
// duplicate rows never contribute.
inline std::vector<const Node172*> distinct_nodes172(
    const Mine172& mine) {
  std::vector<const Node172*> out;
  std::set<std::string> seen;
  for (const Node172& node : mine.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link172*> distinct_links172(
    const Mine172& mine) {
  std::vector<const Link172*> out;
  std::set<std::string> seen;
  for (const Link172& link : mine.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree172(const Mine172& mine,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node172* node : distinct_nodes172(mine))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link172* link :
       distinct_links172(mine)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    if (link->from_node == node_id) ++degree;
    if (link->to_node == node_id) ++degree;
  }
  return degree;
}

// Connected components over touched nodes (degree
// above zero); isolated nodes are their own
// diagnostic and never inflate this count. Zero
// when no link touches a node.
inline std::size_t component_count172(
    const Mine172& mine) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node172* node : distinct_nodes172(mine))
    node_ids.insert(node->id);
  for (const Link172* link :
       distinct_links172(mine)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::set<std::string> vimined;
  std::size_t components = 0;
  for (const auto& entry : adjacency) {
    if (!vimined.insert(entry.first).second) continue;
    ++components;
    std::vector<std::string> stack;
    stack.push_back(entry.first);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      for (const std::string& next : adjacency[at])
        if (vimined.insert(next).second) stack.push_back(next);
    }
  }
  return components;
}

inline std::size_t node_kind_count172(const Mine172& mine,
                                      NodeKind172 kind) {
  std::size_t count = 0;
  for (const Node172* node : distinct_nodes172(mine))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count172(
    const Mine172& mine, LinkKind172 kind) {
  std::size_t count = 0;
  for (const Link172* link :
       distinct_links172(mine))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count172(
    const Mine172& mine) {
  std::set<int> seen;
  for (const Node172* node : distinct_nodes172(mine))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count172(
    const Mine172& mine) {
  std::set<int> seen;
  for (const Link172* link :
       distinct_links172(mine))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_support_count172(
    const Mine172& mine) {
  std::set<int> seen;
  for (const Link172* link :
       distinct_links172(mine))
    seen.insert(static_cast<int>(link->support));
  return seen.size();
}

inline std::int64_t total_length172(
    const Mine172& mine) {
  std::int64_t total = 0;
  for (const Link172* link :
       distinct_links172(mine))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_ore_flow172(
    const Mine172& mine) {
  std::int64_t total = 0;
  for (const Link172* link :
       distinct_links172(mine))
    total += link->ore_flow_milli_t_day;
  return total;
}

inline std::int64_t total_link_haul_capacity172(
    const Mine172& mine) {
  std::int64_t total = 0;
  for (const Link172* link :
       distinct_links172(mine))
    total += link->haul_capacity_milli_t_day;
  return total;
}

// Mean link support rating, milli kPa; zero with
// no links.
inline std::int64_t mean_support_rating172(
    const Mine172& mine) {
  const std::size_t count = distinct_links172(mine).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link172* link :
       distinct_links172(mine))
    total += link->support_rating_milli_kpa;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_door_count172(
    const Mine172& mine) {
  const std::size_t count = distinct_links172(mine).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link172* link :
       distinct_links172(mine))
    total += link->door_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// Ore extracted minus ore shipped minus tailings
// losses,
// milli t per day; zero is exact authored
// ore conservation.
inline std::int64_t ore_residual172(
    const Mine172& mine) {
  return mine.ore_extracted_milli_t_day -
         mine.ore_shipped_milli_t_day -
         mine.tailings_losses_milli_t_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille172(
    const Mine172& mine) {
  if (mine.daily_hoist_capacity_milli_t <= 0) return 0;
  return mine.daily_ore_demand_milli_t * 1000 /
         mine.daily_hoist_capacity_milli_t;
}

// Authored haulage_loss at the authored flow and haulage_loss
// share, milli t/day: ore_flow_milli_t_day *
// loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored haulage_loss is returned so no
// haulage_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_haulage_loss172(const Link172& link) {
  if (link.ore_flow_milli_t_day < 0 ||
      link.ore_flow_milli_t_day > kMaxLinkHaulMilliTDay172 ||
      link.loss_share_milli_permille < 0 ||
      link.loss_share_milli_permille >
          kMaxLossShareMilliPermille172)
    return link.haulage_loss_milli_t_day;
  return link.ore_flow_milli_t_day *
         link.loss_share_milli_permille / 1000000;
}

// Connectivity index in permille: link
// richness (20 per distinct link) plus
// node-kind breadth (60 per distinct node kind)
// plus link-kind breadth (60 per distinct
// link kind) plus support breadth (40 per
// distinct support), capped at 1000, divided by
// the connected-component count (a split mine
// is less connected). Authored arithmetic only,
// not a measured mine index.
inline std::int64_t connectivity_permille172(
    const Mine172& mine) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links172(mine).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count172(mine)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count172(mine)) *
          60 +
      static_cast<std::int64_t>(
          distinct_support_count172(mine)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count172(mine);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille172(
    const Mine172& mine) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille172(mine) / 2);
  const std::int64_t score =
      connectivity_permille172(mine) - penalty;
  return score < 0 ? 0 : score;
}

// Mean extraction stage over distinct mineral nodes,
// milli stages; zero with no mineral node.
inline std::int64_t mean_extraction_stage172(
    const Mine172& mine) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node172* node : distinct_nodes172(mine))
    if (node->kind == NodeKind172::ExtractionFace) {
      total += node->extraction_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock extraction need over distinct
// mineral nodes, milli t/day.
inline std::int64_t total_extraction_need172(
    const Mine172& mine) {
  std::int64_t total = 0;
  for (const Node172* node : distinct_nodes172(mine))
    if (node->kind == NodeKind172::ExtractionFace)
      total += node->extraction_need_milli_t_day;
  return total;
}

// Mean ventilation need over distinct mineral nodes,
// milli hours/day; zero with no mineral node.
inline std::int64_t mean_ventilation_need172(
    const Mine172& mine) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node172* node : distinct_nodes172(mine))
    if (node->kind == NodeKind172::ExtractionFace) {
      total += node->ventilation_need_milli_hours_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state172(const State172& state) {
  if (!state.authored_only)
    return detail::err172("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxMines172)
    return detail::err172(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_mine < 1 ||
      state.max_nodes_per_mine > kMaxNodesPerMine172)
    return detail::err172(
        "MaxNodesInvalid",
        "max_nodes_per_mine=" +
            std::to_string(state.max_nodes_per_mine));
  if (state.max_links_per_mine < 1 ||
      state.max_links_per_mine >
          kMaxLinksPerMine172)
    return detail::err172(
        "MaxLinksInvalid",
        "max_links_per_mine=" +
            std::to_string(state.max_links_per_mine));
  if (state.max_total_length_per_mine < 1 ||
      state.max_total_length_per_mine > 4000000000000LL)
    return detail::err172(
        "MaxTotalLengthInvalid",
        "max_total_length_per_mine=" +
            std::to_string(state.max_total_length_per_mine));
  if (state.mines.size() > kMaxMines172)
    return detail::err172(
        "MineCountOverCap",
        "count=" + std::to_string(state.mines.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Mine172& mine : state.mines) {
    if (!detail::valid_id172(mine.id, kMaxIdLength172))
      return detail::err172("MineIdInvalid",
                            "id=" + mine.id);
    if (mine.name.size() > kMaxNameLength172 ||
        !detail::control_free172(mine.name))
      return detail::err172("MineNameInvalid",
                            "id=" + mine.id);
    if (!wide(mine.ventilation_pressure_milli_kpa) ||
        !wide(mine.lease_area_milli_ha) ||
        !wide(mine.annual_inflow_milli_cm) ||
        !wide(mine.daily_ore_demand_milli_t) ||
        !wide(mine.daily_hoist_capacity_milli_t) ||
        !wide(mine.ore_extracted_milli_t_day) ||
        !wide(mine.ore_shipped_milli_t_day) ||
        !wide(mine.tailings_losses_milli_t_day) ||
        !wide(mine.backfill_share_milli_permille) ||
        !wide(mine.temperature_milli_c))
      return detail::err172("MineParameterInvalid",
                            "id=" + mine.id);
    if (mine.nodes.size() > kMaxNodesPerMine172)
      return detail::err172(
          "NodeCountOverCap",
          "id=" + mine.id +
              ":count=" + std::to_string(mine.nodes.size()));
    for (const Node172& node : mine.nodes) {
      if (!detail::valid_id172(node.id, kMaxNodeIdLength172))
        return detail::err172(
            "NodeIdInvalid",
            "mine=" + mine.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength172 ||
          !detail::control_free172(node.name))
        return detail::err172(
            "NodeNameInvalid",
            "mine=" + mine.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.ore_grade_milli_permille) ||
          !wide(node.haul_capacity_milli_t_day) ||
          !wide(node.net_ore_flow_milli_t_day) ||
          !wide(node.stockpiled_ore_milli_t) ||
          !wide(node.stockpile_capacity_milli_t) ||
          !wide(node.extraction_stage_milli) ||
          !wide(node.extraction_need_milli_t_day) ||
          !wide(node.ventilation_need_milli_hours_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err172(
            "NodeParameterInvalid",
            "mine=" + mine.id + ":node=" + node.id);
    }
    if (mine.links.size() > kMaxLinksPerMine172)
      return detail::err172(
          "LinkCountOverCap",
          "id=" + mine.id + ":count=" +
              std::to_string(mine.links.size()));
    for (const Link172& link : mine.links) {
      if (!detail::valid_id172(link.id, kMaxNodeIdLength172))
        return detail::err172(
            "LinkIdInvalid",
            "mine=" + mine.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength172 ||
          !detail::control_free172(link.name))
        return detail::err172(
            "LinkNameInvalid",
            "mine=" + mine.id +
                ":link=" + link.id);
      if (!detail::valid_id172(link.from_node,
                               kMaxNodeIdLength172) ||
          !detail::valid_id172(link.to_node,
                               kMaxNodeIdLength172))
        return detail::err172(
            "LinkNodeInvalid",
            "mine=" + mine.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.door_count_milli) ||
          !wide(link.drift_section_milli_m2) ||
          !wide(link.support_rating_milli_kpa) ||
          !wide(link.loss_share_milli_permille) ||
          !wide(link.ore_flow_milli_t_day) ||
          !wide(link.haul_capacity_milli_t_day) ||
          !wide(link.haulage_loss_milli_t_day))
        return detail::err172(
            "LinkParameterInvalid",
            "mine=" + mine.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic172 {
  DiagnosticKind172 kind =
      DiagnosticKind172::ParameterOutOfRange;
  std::string entity;     // mine / node / link / mines
  std::string subject;    // mine id (or mines)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // mine row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic172 make_diagnostic172(
    DiagnosticKind172 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic172 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err172(diagnostic_kind_name172(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain172 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain172> mine_domains172(
    const Mine172& mine) {
  std::vector<ParamDomain172> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain172 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("ventilation_pressure_milli_kpa", mine.ventilation_pressure_milli_kpa,
      kMinVentilationPressureMilliKpa172, kMaxVentilationPressureMilliKpa172);
  add("lease_area_milli_ha", mine.lease_area_milli_ha,
      1, kMaxLeaseAreaMilliHa172);
  add("annual_inflow_milli_cm", mine.annual_inflow_milli_cm,
      0, kMaxAnnualInflowMilliCm172);
  add("daily_ore_demand_milli_t",
      mine.daily_ore_demand_milli_t, 0,
      kMaxDailyOreMilliT172);
  add("daily_hoist_capacity_milli_t",
      mine.daily_hoist_capacity_milli_t, 0,
      kMaxDailyOreMilliT172);
  add("ore_extracted_milli_t_day",
      mine.ore_extracted_milli_t_day, 0,
      kMaxOreMilliTDay172);
  add("ore_shipped_milli_t_day",
      mine.ore_shipped_milli_t_day, 0, kMaxOreMilliTDay172);
  add("tailings_losses_milli_t_day",
      mine.tailings_losses_milli_t_day, 0,
      kMaxOreMilliTDay172);
  add("backfill_share_milli_permille",
      mine.backfill_share_milli_permille, 0,
      kMaxBackfillShareMilliPermille172);
  add("temperature_milli_c", mine.temperature_milli_c,
      kMinTemperatureMilliC172, kMaxTemperatureMilliC172);
  return domains;
}
inline std::vector<ParamDomain172> node_domains172(
    const Node172& node) {
  std::vector<ParamDomain172> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain172 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM172,
      kMaxCoordinateMilliM172);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM172,
      kMaxCoordinateMilliM172);
  add("ore_grade_milli_permille",
      node.ore_grade_milli_permille,
      kMinOreGradeMilliPermille172,
      kMaxOreGradeMilliPermille172);
  add("haul_capacity_milli_t_day", node.haul_capacity_milli_t_day,
      0, kMaxNodeHaulCapacityMilliTDay172);
  add("net_ore_flow_milli_t_day", node.net_ore_flow_milli_t_day,
      -kMaxNetOreFlowMilliTDay172, kMaxNetOreFlowMilliTDay172);
  add("stockpiled_ore_milli_t", node.stockpiled_ore_milli_t,
      0, kMaxStockpiledOreMilliT172);
  add("stockpile_capacity_milli_t",
      node.stockpile_capacity_milli_t, 0,
      kMaxStockpiledOreMilliT172);
  add("extraction_stage_milli", node.extraction_stage_milli, 0,
      kMaxExtractionStageMilli172);
  add("extraction_need_milli_t_day",
      node.extraction_need_milli_t_day, 0,
      kMaxExtractionNeedMilliTDay172);
  add("ventilation_need_milli_hours_day",
      node.ventilation_need_milli_hours_day, 0,
      kMaxVentilationNeedMilliHoursDay172);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC172, kMaxTemperatureMilliC172);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC172, kMaxTemperatureMilliC172);
  return domains;
}
inline std::vector<ParamDomain172> link_domains172(
    const Link172& link) {
  std::vector<ParamDomain172> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain172 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm172);
  add("door_count_milli", link.door_count_milli,
      kMinDoorCountMilli172, kMaxDoorCountMilli172);
  add("drift_section_milli_m2", link.drift_section_milli_m2, kMinDriftSectionMilliM2172,
      kMaxDriftSectionMilliM2172);
  add("support_rating_milli_kpa", link.support_rating_milli_kpa, 0,
      kMaxSupportRatingMilliKpa172);
  add("loss_share_milli_permille",
      link.loss_share_milli_permille, 0,
      kMaxLossShareMilliPermille172);
  add("ore_flow_milli_t_day", link.ore_flow_milli_t_day, 0,
      kMaxLinkHaulMilliTDay172);
  add("haul_capacity_milli_t_day",
      link.haul_capacity_milli_t_day, 0,
      kMaxLinkHaulMilliTDay172);
  add("haulage_loss_milli_t_day", link.haulage_loss_milli_t_day, 0,
      kMaxHaulageLossMilliTDay172);
  return domains;
}
// First mine_kind rule the mine breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string mine_kind_conflict172(
    const Mine172& mine, std::string* field) {
  const MineKindRange172 range =
      mine_kind_range172(mine.kind);
  const auto check = [field](const char* name,
                             std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) -> std::string {
    if (value >= lo && value <= hi) return "";
    *field = name;
    return std::string(name) + "=" + std::to_string(value) +
           ":mine_kind_range=" + std::to_string(lo) + ".." +
           std::to_string(hi);
  };
  std::string conflict = check("lease_area_milli_ha",
                               mine.lease_area_milli_ha,
                               range.area_lo, range.area_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("annual_inflow_milli_cm",
                   mine.annual_inflow_milli_cm, range.inflow_lo,
                   range.inflow_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("backfill_share_milli_permille",
                   mine.backfill_share_milli_permille,
                   range.backfill_lo, range.backfill_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("ventilation_pressure_milli_kpa",
                   mine.ventilation_pressure_milli_kpa,
                   range.pressure_lo, range.pressure_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("temperature_milli_c",
                   mine.temperature_milli_c,
                   range.temperature_lo, range.temperature_hi);
  if (!conflict.empty()) return conflict;
  field->clear();
  return "";
}
// First topology contradiction of a link in its
// mine; empty when it agrees. Heal fixes every
// broken rule of the link at once. End node kinds
// are only judged when both nodes exist (a
// dangling node is its own diagnostic).
inline std::string link_conflict172(
    const Mine172& mine, const Link172& link,
    std::string* field) {
  const auto conflict = [field](const char* name,
                                const std::string& extra) {
    *field = name;
    return extra;
  };
  if (link.from_node == link.to_node)
    return conflict("to_node",
                    "from_node=" + link.from_node +
                        ":to_node=" + link.to_node +
                        ":expected=distinct_nodes");
  if (link.kind == LinkKind172::LateralDrift &&
      mine.kind != MineKind172::OpenPit &&
      mine.kind != MineKind172::Placer &&
      mine.kind != MineKind172::Quarry &&
      mine.kind != MineKind172::BlockCave)
    return conflict(
        "kind",
        std::string("kind=lateral_drift:mine_kind=") +
            mine_kind_name172(mine.kind) +
            ":expected=open_pit_or_placer_or_"
            "quarry_or_block_cave");
  if (link.support == Support172::ConveyorBelt &&
      mine.kind != MineKind172::DeepShaft &&
      mine.kind != MineKind172::Placer &&
      mine.kind != MineKind172::Quarry)
    return conflict(
        "support",
        std::string("support=conveyor_belt:mine_kind=") +
            mine_kind_name172(mine.kind) +
            ":expected=deep_shaft_or_placer_or_"
            "quarry");
  if (mine.kind == MineKind172::DeepShaft &&
      link.support != Support172::ConveyorBelt)
    return conflict(
        "support",
        std::string("support=") +
            support_name172(link.support) +
            ":mine_kind=deep_shaft:expected=conveyor_belt");
  if (mine.kind == MineKind172::DrillingField &&
      link.support_rating_milli_kpa >
          kMaxDrillingFieldSupportRatingMilliKpa172)
    return conflict(
        "support_rating_milli_kpa",
        "mine_kind=drilling_field:support_rating_milli_kpa=" +
            std::to_string(link.support_rating_milli_kpa) +
            ":expected<=" +
            std::to_string(kMaxDrillingFieldSupportRatingMilliKpa172));
  if (mine.kind == MineKind172::SolutionMine &&
      link.support_rating_milli_kpa >
          kMaxSolutionMineSupportRatingMilliKpa172)
    return conflict(
        "support_rating_milli_kpa",
        "mine_kind=solution_mine:support_rating_milli_kpa=" +
            std::to_string(link.support_rating_milli_kpa) +
            ":expected<=" +
            std::to_string(kMaxSolutionMineSupportRatingMilliKpa172));
  if (mine.kind == MineKind172::DeepShaft &&
      link.loss_share_milli_permille >
          kMaxDeepShaftLossShareMilliPermille172)
    return conflict(
        "loss_share_milli_permille",
        "mine_kind=deep_shaft:loss_share_milli_permille=" +
            std::to_string(link.loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxDeepShaftLossShareMilliPermille172));
  if (link.support_rating_milli_kpa >= 0 &&
      link.support_rating_milli_kpa <
          mine.ventilation_pressure_milli_kpa &&
      mine.ventilation_pressure_milli_kpa >=
          kMinVentilationPressureMilliKpa172 &&
      mine.ventilation_pressure_milli_kpa <=
          kMaxVentilationPressureMilliKpa172)
    return conflict(
        "support_rating_milli_kpa",
        "support_rating_milli_kpa=" +
            std::to_string(link.support_rating_milli_kpa) +
            ":ventilation_pressure_milli_kpa=" +
            std::to_string(mine.ventilation_pressure_milli_kpa) +
            ":expected=rating_at_least_nominal");
  if (link.door_count_milli % 1000 != 0)
    return conflict(
        "door_count_milli",
        "door_count_milli=" +
            std::to_string(link.door_count_milli) +
            ":expected=whole_doors");
  const Node172* from = mine.find_node(link.from_node);
  const Node172* to = mine.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind172::VentLink &&
        from->kind != NodeKind172::VentGate &&
        to->kind != NodeKind172::VentGate)
      return conflict(
          "kind",
          "kind=vent_link:from_kind=" +
              std::string(node_kind_name172(from->kind)) +
              ":to_kind=" + node_kind_name172(to->kind) +
              ":expected=vent_gate_node_at_an_end");
    if (link.kind == LinkKind172::ConveyorLink &&
        from->kind != NodeKind172::PumpStation &&
        from->kind != NodeKind172::CrusherHub &&
        to->kind != NodeKind172::PumpStation &&
        to->kind != NodeKind172::CrusherHub)
      return conflict(
          "kind",
          "kind=conveyor_link:from_kind=" +
              std::string(node_kind_name172(from->kind)) +
              ":to_kind=" + node_kind_name172(to->kind) +
              ":expected=pump_station_or_crusher_hub_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored haulage_loss disagrees with flow times
// haulage_loss share; empty when it agrees within ten
// percent plus 1000 milli t/day.
inline std::string haulage_loss_conflict172(
    const Link172& link, std::string* field) {
  const std::int64_t expected =
      expected_haulage_loss172(link);
  const std::int64_t tolerance =
      1000 + (expected > 0 ? expected / 10 : 0);
  const std::int64_t delta =
      link.haulage_loss_milli_t_day > expected
          ? link.haulage_loss_milli_t_day - expected
          : expected - link.haulage_loss_milli_t_day;
  if (delta <= tolerance) {
    field->clear();
    return "";
  }
  *field = "haulage_loss_milli_t_day";
  return "haulage_loss_milli_t_day=" +
         std::to_string(link.haulage_loss_milli_t_day) +
         ":load_times_loss_share=" +
         std::to_string(expected) +
         ":tolerance=" + std::to_string(tolerance);
}
inline std::string link_signature172(
    const Link172& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name172(link.kind) + "|" +
         support_name172(link.support) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.door_count_milli) + "|" +
         std::to_string(link.drift_section_milli_m2) + "|" +
         std::to_string(link.support_rating_milli_kpa) + "|" +
         std::to_string(link.loss_share_milli_permille) + "|" +
         std::to_string(link.ore_flow_milli_t_day) + "|" +
         std::to_string(link.haul_capacity_milli_t_day) + "|" +
         std::to_string(link.haulage_loss_milli_t_day);
}
}  // namespace detail

inline std::vector<Diagnostic172> diagnostics172(
    const State172& state) {
  std::vector<Diagnostic172> out;
  if (state.mines.size() > state.capacity) {
    out.push_back(detail::make_diagnostic172(
        DiagnosticKind172::CapacityExceeded, "mines",
        "mines", "capacity", state.mines.size(), 0,
        "mines=" + std::to_string(state.mines.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_mines;
  for (std::size_t i = 0; i < state.mines.size(); ++i) {
    const Mine172& mine = state.mines[i];
    if (!seen_mines.insert(mine.id).second) {
      out.push_back(detail::make_diagnostic172(
          DiagnosticKind172::DuplicateMineId, "mine",
          mine.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank172(mine.name)) {
      out.push_back(detail::make_diagnostic172(
          DiagnosticKind172::EmptyMineName, "mine",
          mine.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain172& domain :
         detail::mine_domains172(mine)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic172(
          DiagnosticKind172::ParameterOutOfRange, "mine",
          mine.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::mine_kind_conflict172(mine, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic172(
          DiagnosticKind172::MineKindConflict, "mine",
          mine.id, conflict_field, i, 0,
          std::string("mine_kind=") +
              mine_kind_name172(mine.kind) + ":" +
              conflict));
    }
    if (ore_residual172(mine) != 0) {
      out.push_back(detail::make_diagnostic172(
          DiagnosticKind172::OreImbalance, "mine",
          mine.id, "ore_extracted_milli_t_day", i, 0,
          "ore_extracted_milli_t_day=" +
              std::to_string(mine.ore_extracted_milli_t_day) +
              ":ore_shipped_milli_t_day=" +
              std::to_string(mine.ore_shipped_milli_t_day) +
              ":tailings_losses_milli_t_day=" +
              std::to_string(
                  mine.tailings_losses_milli_t_day) +
              ":residual=" +
              std::to_string(ore_residual172(mine)) +
              ":expected=supply_equals_ore_shipped_plus_losses"));
    }
    if (mine.daily_ore_demand_milli_t >
        mine.daily_hoist_capacity_milli_t) {
      out.push_back(detail::make_diagnostic172(
          DiagnosticKind172::CapacityExceeded, "mine",
          mine.id, "daily_hoist_capacity_milli_t", i, 0,
          "daily_ore_demand_milli_t=" +
              std::to_string(
                  mine.daily_ore_demand_milli_t) +
              ":daily_hoist_capacity_milli_t=" +
              std::to_string(
                  mine.daily_hoist_capacity_milli_t)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node172& node : mine.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < mine.nodes.size(); ++s) {
      const Node172& node = mine.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::DuplicateNodeId, "node",
            mine.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain172& domain :
           detail::node_domains172(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::ParameterOutOfRange, "node",
            mine.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree172(mine, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::IsolatedNode, "node", mine.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name172(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind172::Weighbridge &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::TopologyConflict, "node",
            mine.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=weighbridge:degree=" +
                std::to_string(degree) +
                ":expected=weighbridge_degree_one"));
      } else if (node.kind == NodeKind172::HaulageJunction &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::TopologyConflict, "node",
            mine.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=haulage_junction:degree=" +
                std::to_string(degree) +
                ":expected=haulage_junction_degree_at_least_two"));
      }
      // Net ore flow sign must agree with the node kind:
      // shaft_head >= 0, extraction_face <= 0, passive
      // exactly 0, stockpile either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind172::ShaftHead &&
          node.kind != NodeKind172::ExtractionFace &&
          node.kind != NodeKind172::Stockpile;
      if ((node.kind == NodeKind172::ShaftHead &&
           node.net_ore_flow_milli_t_day < 0) ||
          (node.kind == NodeKind172::ExtractionFace &&
           node.net_ore_flow_milli_t_day > 0) ||
          (passive && node.net_ore_flow_milli_t_day != 0)) {
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::TopologyConflict, "node",
            mine.id, node.id + ":net_ore_flow_milli_t_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name172(node.kind) +
                ":net_ore_flow_milli_t_day=" +
                std::to_string(node.net_ore_flow_milli_t_day) +
                ":expected=net_flow_sign_matches_kind"));
      }
      if (node.net_ore_flow_milli_t_day >
              node.haul_capacity_milli_t_day ||
          node.net_ore_flow_milli_t_day <
              -node.haul_capacity_milli_t_day) {
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::CapacityExceeded, "node",
            mine.id, node.id + ":haul_capacity_milli_t_day",
            i, s,
            "node=" + node.id + ":net_ore_flow_milli_t_day=" +
                std::to_string(node.net_ore_flow_milli_t_day) +
                ":haul_capacity_milli_t_day=" +
                std::to_string(node.haul_capacity_milli_t_day)));
      }
      if (node.kind != NodeKind172::Stockpile &&
          (node.stockpiled_ore_milli_t != 0 ||
           node.stockpile_capacity_milli_t != 0)) {
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::TopologyConflict, "node",
            mine.id, node.id + ":stockpiled_ore_milli_t",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name172(node.kind) +
                ":stockpiled_ore_milli_t=" +
                std::to_string(node.stockpiled_ore_milli_t) +
                ":stockpile_capacity_milli_t=" +
                std::to_string(
                    node.stockpile_capacity_milli_t) +
                ":expected=stockpile_node_only"));
      }
      if (node.kind == NodeKind172::Stockpile &&
          node.net_ore_flow_milli_t_day != 0 &&
          node.stockpile_capacity_milli_t == 0) {
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::TopologyConflict, "node",
            mine.id, node.id + ":stockpile_capacity_milli_t",
            i, s,
            "node=" + node.id +
                ":kind=stockpile:net_ore_flow_milli_t_day=" +
                std::to_string(node.net_ore_flow_milli_t_day) +
                ":stockpile_capacity_milli_t=0"
                ":expected=stockpile_capacity_for_net_flow"));
      }
      if (node.stockpiled_ore_milli_t >
          node.stockpile_capacity_milli_t) {
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::CapacityExceeded, "node",
            mine.id, node.id + ":stockpile_capacity_milli_t",
            i, s,
            "node=" + node.id +
                ":stockpiled_ore_milli_t=" +
                std::to_string(node.stockpiled_ore_milli_t) +
                ":stockpile_capacity_milli_t=" +
                std::to_string(
                    node.stockpile_capacity_milli_t)));
      }
      // Mineral definition agreement, low-grade,
      // grade-anomaly and temperature window.
      const bool extraction_face =
          node.kind == NodeKind172::ExtractionFace;
      if ((extraction_face && node.mineral == Mineral172::Barren) ||
          (!extraction_face && node.mineral != Mineral172::Barren) ||
          (extraction_face &&
           (node.extraction_stage_milli < 1000 ||
            node.extraction_need_milli_t_day <= 0 ||
            node.ventilation_need_milli_hours_day <= 0)) ||
          (!extraction_face &&
           (node.extraction_stage_milli != 0 ||
            node.extraction_need_milli_t_day != 0 ||
            node.ventilation_need_milli_hours_day != 0))) {
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::TopologyConflict, "node",
            mine.id, node.id + ":mineral", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name172(node.kind) +
                ":mineral=" + mineral_name172(node.mineral) +
                ":extraction_stage_milli=" +
                std::to_string(node.extraction_stage_milli) +
                ":extraction_need_milli_t_day=" +
                std::to_string(
                    node.extraction_need_milli_t_day) +
                ":ventilation_need_milli_hours_day=" +
                std::to_string(
                    node.ventilation_need_milli_hours_day) +
                ":expected=mineral_definition_matches_kind"));
      }
      if (extraction_face && node.mineral != Mineral172::Barren &&
          node.extraction_need_milli_t_day > 0 &&
          node.ore_grade_milli_permille <
              node.extraction_need_milli_t_day *
                  kLowGradePerExtractionNeed172) {
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::LowGradeRisk, "node", mine.id,
            node.id + ":ore_grade_milli_permille", i, s,
            "node=" + node.id +
                ":mineral=" + mineral_name172(node.mineral) +
                ":ore_grade_milli_permille=" +
                std::to_string(
                    node.ore_grade_milli_permille) +
                ":extraction_need_milli_t_day=" +
                std::to_string(
                    node.extraction_need_milli_t_day) +
                ":expected=ore_grade_at_least_twenty_per_"
                "extraction_need"));
      }
      if (extraction_face && node.mineral != Mineral172::Barren &&
          node.mineral != Mineral172::NativeCopper &&
          mine.kind != MineKind172::SolutionMine &&
          node.ore_grade_milli_permille >
              kGradeAnomalyOreGradeMilliPermille172) {
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::GradeAnomalyRisk, "node", mine.id,
            node.id + ":ore_grade_milli_permille", i, s,
            "node=" + node.id +
                ":mineral=" + mineral_name172(node.mineral) +
                ":ore_grade_milli_permille=" +
                std::to_string(
                    node.ore_grade_milli_permille) +
                ":expected=ore_grade_at_most_900000"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (extraction_face && node.mineral != Mineral172::Barren &&
           (mine.temperature_milli_c <
                node.temp_min_milli_c ||
            mine.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::TemperatureConflict, "node",
            mine.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":mineral=" + mineral_name172(node.mineral) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":mine_temperature_milli_c=" +
                std::to_string(mine.temperature_milli_c) +
                ":expected=ambient_inside_mineral_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < mine.links.size(); ++s) {
      const Link172& link = mine.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::DuplicateLink, "link",
            mine.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature172(link))
               .second) {
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::DuplicateLink, "link",
            mine.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain172& domain :
           detail::link_domains172(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::ParameterOutOfRange, "link",
            mine.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict172(mine, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::TopologyConflict, "link",
            mine.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::haulage_loss_conflict172(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::HaulageLossConflict, "link",
            mine.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.ore_flow_milli_t_day >
          link.haul_capacity_milli_t_day) {
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::CapacityExceeded, "link",
            mine.id,
            link.id + ":haul_capacity_milli_t_day", i, s,
            "link=" + link.id +
                ":ore_flow_milli_t_day=" +
                std::to_string(link.ore_flow_milli_t_day) +
                ":haul_capacity_milli_t_day=" +
                std::to_string(
                    link.haul_capacity_milli_t_day)));
      }
      const bool from_missing =
          node_ids.find(link.from_node) == node_ids.end();
      const bool to_missing =
          node_ids.find(link.to_node) == node_ids.end();
      if (from_missing || to_missing) {
        out.push_back(detail::make_diagnostic172(
            DiagnosticKind172::DanglingNode, "link",
            mine.id,
            link.id + ":" +
                (from_missing ? "from_node" : "to_node"),
            i, s,
            "link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node +
                ":expected=node_id_in_mine"));
      }
    }
    const std::size_t components = component_count172(mine);
    if (components > 1) {
      out.push_back(detail::make_diagnostic172(
          DiagnosticKind172::DisconnectedComponent, "mine",
          mine.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (mine.nodes.size() > state.max_nodes_per_mine) {
      out.push_back(detail::make_diagnostic172(
          DiagnosticKind172::CapacityExceeded, "mine",
          mine.id, "nodes", i, mine.nodes.size(),
          "nodes=" + std::to_string(mine.nodes.size()) +
              ":max_nodes_per_mine=" +
              std::to_string(state.max_nodes_per_mine)));
    }
    if (mine.links.size() >
        state.max_links_per_mine) {
      out.push_back(detail::make_diagnostic172(
          DiagnosticKind172::CapacityExceeded, "mine",
          mine.id, "links", i, mine.links.size(),
          "links=" +
              std::to_string(mine.links.size()) +
              ":max_links_per_mine=" +
              std::to_string(state.max_links_per_mine)));
    }
    const std::int64_t total = total_length172(mine);
    if (total > state.max_total_length_per_mine) {
      out.push_back(detail::make_diagnostic172(
          DiagnosticKind172::CapacityExceeded, "mine",
          mine.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_mine=" +
              std::to_string(state.max_total_length_per_mine)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count172(const State172& state) {
  return diagnostics172(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, mine_kind conflict, flow imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason172(
    const State172& state, const std::string& mine_id) {
  std::size_t rows = 0;
  for (const Mine172& row : state.mines)
    if (row.id == mine_id) ++rows;
  if (rows > 1) return "DuplicateMineId";
  for (const Diagnostic172& diagnostic :
       diagnostics172(state)) {
    if (diagnostic.subject != mine_id) continue;
    if (diagnostic.kind == DiagnosticKind172::EmptyMineName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind172::DuplicateMineId)
      continue;
    return diagnostic_kind_name172(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct MineEvaluation172 {
  std::string mine_id;
  bool known = false;
  bool withheld = true;
  MineKind172 kind = MineKind172::OpenPit;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t haulage_junction_count = 0;
  std::size_t shaft_head_count = 0;
  std::size_t extraction_face_count = 0;
  std::size_t stockpile_count = 0;
  std::int64_t total_net_ore_flow_milli_t_day = 0;
  std::int64_t total_stockpiled_ore_milli_t = 0;
  std::int64_t total_stockpile_capacity_milli_t = 0;
  std::int64_t stockpile_fill_permille = 0;
  std::int64_t mean_extraction_stage_milli = 0;
  std::int64_t total_extraction_need_milli_t_day = 0;
  std::int64_t mean_ventilation_need_milli_hours_day = 0;
  std::size_t distinct_node_kind_count = 0;
  std::size_t distinct_link_kind_count = 0;
  std::size_t distinct_support_count = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_link_ore_flow_milli_t_day = 0;
  std::int64_t total_link_haul_capacity_milli_t_day = 0;
  std::int64_t mean_support_rating_milli_kpa = 0;
  std::int64_t mean_door_count_milli = 0;
  std::int64_t ore_residual_milli_m3_day = 0;
  std::int64_t demand_ratio_permille = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t health_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline MineEvaluation172 evaluate_mine172(
    const State172& state, const std::string& mine_id) {
  MineEvaluation172 evaluation;
  evaluation.mine_id = mine_id;
  const Mine172* mine = state.find_mine(mine_id);
  if (mine == nullptr) {
    evaluation.status = detail::err172(
        "EvaluationWithheld",
        "mine=" + mine_id + ":reason=UnknownMine");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = mine->kind;
  evaluation.node_count = distinct_nodes172(*mine).size();
  evaluation.link_count =
      distinct_links172(*mine).size();
  evaluation.component_count = component_count172(*mine);
  evaluation.haulage_junction_count =
      node_kind_count172(*mine, NodeKind172::HaulageJunction);
  evaluation.shaft_head_count =
      node_kind_count172(*mine, NodeKind172::ShaftHead);
  evaluation.extraction_face_count =
      node_kind_count172(*mine, NodeKind172::ExtractionFace);
  evaluation.stockpile_count =
      node_kind_count172(*mine, NodeKind172::Stockpile);
  for (const Node172* node : distinct_nodes172(*mine)) {
    evaluation.total_net_ore_flow_milli_t_day +=
        node->net_ore_flow_milli_t_day;
    evaluation.total_stockpiled_ore_milli_t +=
        node->stockpiled_ore_milli_t;
    evaluation.total_stockpile_capacity_milli_t +=
        node->stockpile_capacity_milli_t;
  }
  if (evaluation.total_stockpile_capacity_milli_t > 0)
    evaluation.stockpile_fill_permille =
        evaluation.total_stockpiled_ore_milli_t * 1000 /
        evaluation.total_stockpile_capacity_milli_t;
  evaluation.mean_extraction_stage_milli =
      mean_extraction_stage172(*mine);
  evaluation.total_extraction_need_milli_t_day =
      total_extraction_need172(*mine);
  evaluation.mean_ventilation_need_milli_hours_day =
      mean_ventilation_need172(*mine);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count172(*mine);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count172(*mine);
  evaluation.distinct_support_count =
      distinct_support_count172(*mine);
  evaluation.total_length_milli_km = total_length172(*mine);
  evaluation.total_link_ore_flow_milli_t_day =
      total_link_ore_flow172(*mine);
  evaluation.total_link_haul_capacity_milli_t_day =
      total_link_haul_capacity172(*mine);
  evaluation.mean_support_rating_milli_kpa =
      mean_support_rating172(*mine);
  evaluation.mean_door_count_milli =
      mean_door_count172(*mine);
  evaluation.ore_residual_milli_m3_day =
      ore_residual172(*mine);
  evaluation.demand_ratio_permille =
      demand_ratio_permille172(*mine);
  evaluation.connectivity_permille =
      connectivity_permille172(*mine);
  evaluation.health_permille = health_permille172(*mine);
  const std::string reason =
      detail::withheld_reason172(state, mine_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err172(
        "EvaluationWithheld",
        "mine=" + mine_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct MineRow172 {
  std::string mine_id;
  std::string name;
  std::string kind;
  std::int64_t lease_area_milli_ha = 0;
  std::int64_t annual_inflow_milli_cm = 0;
  std::int64_t daily_ore_demand_milli_t = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t extraction_face_count = 0;
  std::int64_t mean_extraction_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<MineRow172> mine_rows172(
    const State172& state) {
  const std::vector<Diagnostic172> diagnostics =
      diagnostics172(state);
  std::vector<MineRow172> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.mines.size(); ++i) {
    const Mine172& mine = state.mines[i];
    MineRow172 row;
    row.mine_id = mine.id;
    row.name = mine.name;
    row.kind = mine_kind_name172(mine.kind);
    row.lease_area_milli_ha = mine.lease_area_milli_ha;
    row.annual_inflow_milli_cm = mine.annual_inflow_milli_cm;
    row.daily_ore_demand_milli_t =
        mine.daily_ore_demand_milli_t;
    row.node_count = distinct_nodes172(mine).size();
    row.link_count = distinct_links172(mine).size();
    row.extraction_face_count =
        node_kind_count172(mine, NodeKind172::ExtractionFace);
    row.mean_extraction_stage_milli =
        mean_extraction_stage172(mine);
    row.connectivity_permille =
        connectivity_permille172(mine);
    row.demand_ratio_permille =
        demand_ratio_permille172(mine);
    row.status = "ok";
    for (const Diagnostic172& diagnostic : diagnostics) {
      if (diagnostic.subject == mine.id &&
          diagnostic.index == i &&
          diagnostic.entity != "mines") {
        row.status = diagnostic_kind_name172(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(mine.id).second && row.status == "ok")
      row.status = "DuplicateMineId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow172 {
  std::string mine_id;
  std::string link_id;
  std::string kind;
  std::string support;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 0;
  std::int64_t support_rating_milli_kpa = 0;
  std::int64_t ore_flow_milli_t_day = 0;
  std::string status;
};

inline std::vector<LinkRow172> link_rows172(
    const State172& state) {
  const std::vector<Diagnostic172> diagnostics =
      diagnostics172(state);
  std::vector<LinkRow172> rows;
  std::set<std::string> seen_mines;
  for (std::size_t i = 0; i < state.mines.size(); ++i) {
    const Mine172& mine = state.mines[i];
    const bool duplicate_mine =
        !seen_mines.insert(mine.id).second;
    for (std::size_t s = 0; s < mine.links.size(); ++s) {
      const Link172& link = mine.links[s];
      LinkRow172 row;
      row.mine_id = mine.id;
      row.link_id = link.id;
      row.kind = link_kind_name172(link.kind);
      row.support = support_name172(link.support);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.support_rating_milli_kpa = link.support_rating_milli_kpa;
      row.ore_flow_milli_t_day = link.ore_flow_milli_t_day;
      row.status = duplicate_mine ? "DuplicateMineId"
                                     : "ok";
      if (!duplicate_mine) {
        for (const Diagnostic172& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == mine.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name172(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow172 {
  std::string mine_id;
  std::string node_id;
  std::string kind;
  std::string mineral;
  std::int64_t extraction_stage_milli = 0;
  std::int64_t ore_grade_milli_permille = 0;
  std::int64_t extraction_need_milli_t_day = 0;
  std::int64_t ventilation_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow172> node_rows172(
    const State172& state) {
  const std::vector<Diagnostic172> diagnostics =
      diagnostics172(state);
  std::vector<NodeRow172> rows;
  std::set<std::string> seen_mines;
  for (std::size_t i = 0; i < state.mines.size(); ++i) {
    const Mine172& mine = state.mines[i];
    const bool duplicate_mine =
        !seen_mines.insert(mine.id).second;
    for (std::size_t s = 0; s < mine.nodes.size(); ++s) {
      const Node172& node = mine.nodes[s];
      NodeRow172 row;
      row.mine_id = mine.id;
      row.node_id = node.id;
      row.kind = node_kind_name172(node.kind);
      row.mineral = mineral_name172(node.mineral);
      row.extraction_stage_milli = node.extraction_stage_milli;
      row.ore_grade_milli_permille =
          node.ore_grade_milli_permille;
      row.extraction_need_milli_t_day =
          node.extraction_need_milli_t_day;
      row.ventilation_need_milli_hours_day =
          node.ventilation_need_milli_hours_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_mine ? "DuplicateMineId"
                                     : "ok";
      if (!duplicate_mine) {
        for (const Diagnostic172& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == mine.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name172(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary172 {
  std::size_t mine_count = 0;
  std::size_t distinct_mine_count = 0;
  std::size_t node_count = 0;     // distinct mines/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct mines (a
  // withheld mine still contributes its authored
  // numbers here, as in road167; the per-mine
  // evaluation is what withholds).
  std::int64_t total_daily_ore_demand_milli_t = 0;
  std::int64_t mean_daily_ore_demand_milli_t = 0;
  std::int64_t total_lease_area_milli_ha = 0;
  std::int64_t mean_lease_area_milli_ha = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_ore_shipped_milli_t_day = 0;
  std::int64_t total_ore_extracted_milli_t_day = 0;
  std::int64_t total_tailings_losses_milli_t_day = 0;
  std::int64_t total_stockpiled_ore_milli_t = 0;
  std::int64_t total_stockpile_capacity_milli_t = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t extraction_face_count = 0;
  std::int64_t mean_extraction_stage_milli = 0;
  std::int64_t total_extraction_need_milli_t_day = 0;
  std::size_t withheld_mine_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t mine_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary172 summary172(const State172& state) {
  Summary172 summary;
  summary.mine_count = state.mines.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t extraction_stage_sum = 0;
  std::set<std::string> seen;
  for (const Mine172& mine : state.mines) {
    if (!seen.insert(mine.id).second) continue;
    ++summary.distinct_mine_count;
    summary.node_count += distinct_nodes172(mine).size();
    summary.link_count +=
        distinct_links172(mine).size();
    summary.total_daily_ore_demand_milli_t +=
        mine.daily_ore_demand_milli_t;
    summary.total_lease_area_milli_ha +=
        mine.lease_area_milli_ha;
    summary.total_length_milli_km += total_length172(mine);
    summary.total_ore_shipped_milli_t_day +=
        mine.ore_shipped_milli_t_day;
    summary.total_ore_extracted_milli_t_day +=
        mine.ore_extracted_milli_t_day;
    summary.total_tailings_losses_milli_t_day +=
        mine.tailings_losses_milli_t_day;
    for (const Node172* node : distinct_nodes172(mine)) {
      summary.total_stockpiled_ore_milli_t +=
          node->stockpiled_ore_milli_t;
      summary.total_stockpile_capacity_milli_t +=
          node->stockpile_capacity_milli_t;
    }
    temperature_sum += mine.temperature_milli_c;
    connectivity_sum += connectivity_permille172(mine);
    summary.extraction_face_count +=
        node_kind_count172(mine, NodeKind172::ExtractionFace);
    summary.total_extraction_need_milli_t_day +=
        total_extraction_need172(mine);
    for (const Node172* node : distinct_nodes172(mine))
      if (node->kind == NodeKind172::ExtractionFace)
        extraction_stage_sum += node->extraction_stage_milli;
    if (evaluate_mine172(state, mine.id).withheld)
      ++summary.withheld_mine_count;
  }
  if (summary.distinct_mine_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_mine_count);
    summary.mean_daily_ore_demand_milli_t =
        summary.total_daily_ore_demand_milli_t / distinct;
    summary.mean_lease_area_milli_ha =
        summary.total_lease_area_milli_ha / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.extraction_face_count > 0)
    summary.mean_extraction_stage_milli =
        extraction_stage_sum /
        static_cast<std::int64_t>(summary.extraction_face_count);
  const std::vector<Diagnostic172> diagnostics =
      diagnostics172(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic172& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind172::CapacityExceeded)
      ++summary.capacity_count;
    else if (diagnostic.entity == "link")
      ++summary.link_diag_count;
    else if (diagnostic.entity == "node")
      ++summary.node_diag_count;
    else
      ++summary.mine_diag_count;
  }
  summary.status = diagnostics.empty() ? "ok" : "diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Eleven mine rows / ten distinct, 60 distinct
// nodes, 50 distinct links, exactly six
// diagnostics: broken_link authors a zero length
// on its main_drift link (ParameterOutOfRange);
// backfillless_placer authors a backfill
// share under the placer window
// (MineKindConflict); imbalanced_open_pit
// authors ore extracted above ore shipped
// plus tailings losses (OreImbalance);
// dangling_open_pit authors a spur_drift link
// into a node that does not
// exist (DanglingNode); disconnected_open_pit
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_underground row stands last
// (DuplicateMineId). north_underground,
// coastal_open_pit, station_placer,
// village_quarry and deep_shaft_hall are clean.
// Known total daily ore demand 380000000
// milli t, mean daily ore demand 38000000,
// total lease area 41450000 milli ha,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct mines; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the backfill share
// into the placer window, rebalances
// ore shipped to ore extracted minus tailings
// losses, repoints the dangling spur_drift at
// the shaft_head node, authors a placeholder
// connector_drift link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten mines, 60 nodes, 51 links,
// total length 219001 milli km, total
// ore shipped 390000000 milli t per day,
// mean connectivity 856 permille.
inline State172 make_demo_state172() {
  State172 state;
  state.capacity = 64;
  state.max_nodes_per_mine = 128;
  state.max_links_per_mine = 256;
  state.max_total_length_per_mine = 100000000;

  // Standard six-node / five-link mine:
  // shaft_head, crusher_hub, vent_gate,
  // extraction_face (iron_ore, extracting stage),
  // stockpile and weighbridge nodes; main_drift,
  // vent_link, lateral_drift (main_drift outside
  // lateral_drift mine kinds), connector and
  // spur_drift links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, MineKind172 kind,
                           std::int64_t pressure,
                           std::int64_t area,
                           std::int64_t inflow,
                           std::int64_t demand,
                           std::int64_t capacity,
                           std::int64_t extracted,
                           std::int64_t ore_shipped,
                           std::int64_t tailings_losses,
                           std::int64_t backfill,
                           std::int64_t temperature) {
    Mine172 mine = make_mine172(
        id, id, kind, pressure, area, inflow, demand,
        capacity, extracted, ore_shipped, tailings_losses, backfill,
        temperature);
    const bool lateral_drift_ok =
        kind == MineKind172::OpenPit ||
        kind == MineKind172::Placer ||
        kind == MineKind172::Quarry ||
        kind == MineKind172::BlockCave;
    const bool deep_shaft = kind == MineKind172::DeepShaft;
    const std::int64_t share = deep_shaft ? 10000 : 20000;
    const std::int64_t haulage_loss = 1000000 * share / 1000000;
    const Support172 main_support =
        deep_shaft ? Support172::ConveyorBelt
             : (kind == MineKind172::Underground
                    ? Support172::TimberSet
                    : Support172::Concrete);
    const Support172 connector_support =
        deep_shaft ? Support172::ConveyorBelt : Support172::TimberSet;
    mine.nodes.push_back(make_node172(
        "shaft_head_node", "Shaft head", NodeKind172::ShaftHead,
        -12000000, 0, pressure, 5000000, 4000000));
    mine.nodes.push_back(make_node172(
        "crusher_node", "Crusher hub", NodeKind172::CrusherHub,
        -4000000, 0, pressure, 6000000, 0));
    mine.nodes.push_back(make_node172(
        "vent_gate_node", "Vent gate",
        NodeKind172::VentGate, 0, 0, pressure, 4000000, 0));
    mine.nodes.push_back(make_node172(
        "extraction_face", "Extraction face", NodeKind172::ExtractionFace, 6000000, 0,
        350000, 3000000, -2500000));
    mine.nodes.push_back(make_node172(
        "stockpile_node", "Stockpile", NodeKind172::Stockpile,
        -4000000, 6000000, pressure, 1000000, -500000, 2000000,
        4000000));
    mine.nodes.push_back(make_node172(
        "weighbridge_node", "Weighbridge", NodeKind172::Weighbridge, 10000000,
        0, pressure, 1000000, 0));
    mine.links.push_back(make_link172(
        "source_main", "Shaft-head main drift", LinkKind172::MainDrift,
        main_support, "shaft_head_node", "crusher_node", 12000, 2000,
        70000, pressure, share, 1000000, 2000000, haulage_loss));
    mine.links.push_back(make_link172(
        "vent_link", "Vent link",
        LinkKind172::VentLink,
        deep_shaft ? Support172::ConveyorBelt : Support172::SteelArch,
        "crusher_node", "vent_gate_node", 2000, 2000, 70000, pressure,
        share, 1000000, 2000000, haulage_loss));
    mine.links.push_back(make_link172(
        "face_haul", "Face haul",
        lateral_drift_ok ? LinkKind172::LateralDrift : LinkKind172::MainDrift,
        main_support, "vent_gate_node", "extraction_face", 5000, 2000,
        70000, pressure, share, 1000000, 2000000, haulage_loss));
    mine.links.push_back(make_link172(
        "stockpile_tie", "Stockpile connector", LinkKind172::ConnectorDrift,
        connector_support, "crusher_node", "stockpile_node", 3000, 2000,
        70000, pressure, share, 1000000, 2000000, haulage_loss));
    mine.links.push_back(make_link172(
        "weighbridge_spur", "Weighbridge spur", LinkKind172::SpurDrift,
        deep_shaft ? Support172::ConveyorBelt
             : (kind == MineKind172::Underground
                    ? Support172::RailTrack
                    : Support172::Concrete),
        "extraction_face", "weighbridge_node", 1000, 2000, 70000, pressure,
        share, 1000000, 2000000, haulage_loss));
    return mine;
  };

  Mine172 north = standard(
      "north_underground", MineKind172::Underground, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Mine172 city = standard(
      "coastal_open_pit", MineKind172::OpenPit, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Mine172 campus = standard(
      "station_placer", MineKind172::Placer, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Mine172 village = standard(
      "village_quarry", MineKind172::Quarry, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Mine172 deep_shaft_hall = standard(
      "deep_shaft_hall", MineKind172::DeepShaft, 500000, 400000, 0,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Mine172 broken = standard(
      "broken_link", MineKind172::OpenPit, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Mine172 backfillless = standard(
      "backfillless_placer", MineKind172::Placer, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Mine172 imbalanced = standard(
      "imbalanced_open_pit", MineKind172::OpenPit,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Mine172 dangling = standard(
      "dangling_open_pit", MineKind172::OpenPit,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link172(
      "ghost_spur", "Ghost spur", LinkKind172::SpurDrift,
      Support172::Concrete, "crusher_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Mine172 split = standard(
      "disconnected_open_pit", MineKind172::OpenPit,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: shaft-head/crusher/vent-gate and
  // mineral/stockpile/meter (the
  // dangling mine carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "extraction_face";
  split.links[2].to_node = "stockpile_node";
  split.links[3].from_node = "stockpile_node";
  split.links[3].to_node = "weighbridge_node";

  state.mines.push_back(north);
  state.mines.push_back(city);
  state.mines.push_back(campus);
  state.mines.push_back(village);
  state.mines.push_back(deep_shaft_hall);
  state.mines.push_back(broken);
  state.mines.push_back(backfillless);
  state.mines.push_back(imbalanced);
  state.mines.push_back(dangling);
  state.mines.push_back(split);
  state.mines.push_back(north);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte172(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text172(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte172(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text172(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte172(static_cast<unsigned char>(c)))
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
    if (safe_byte172(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines172(
    const std::string& text) {
  std::vector<std::string> links;
  std::size_t begin = 0;
  while (begin < text.size()) {
    const std::size_t nl = text.find('\n', begin);
    if (nl == std::string::npos) {
      links.push_back(text.substr(begin));
      break;
    }
    links.push_back(text.substr(begin, nl - begin));
    begin = nl + 1;
  }
  return links;
}
inline std::vector<std::string> split_fields172(
    const std::string& link) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin <= link.size()) {
    const std::size_t space = link.find(' ', begin);
    if (space == std::string::npos) {
      fields.push_back(link.substr(begin));
      break;
    }
    fields.push_back(link.substr(begin, space - begin));
    begin = space + 1;
  }
  return fields;
}
inline bool field_value172(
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
inline bool parse_u64_172(const std::string& text,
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
inline bool parse_i64_172(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_172(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag172(const std::string& text, bool* out) {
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
inline std::string malformed172(const std::string& where) {
  return err172("Malformed", where);
}
inline bool mine_kind_from172(const std::string& name,
                             MineKind172* out) {
  const MineKind172 all[] = {
      MineKind172::Underground,   MineKind172::OpenPit,
      MineKind172::Placer, MineKind172::Quarry,
      MineKind172::DrillingField,     MineKind172::DeepShaft,
      MineKind172::BlockCave,    MineKind172::SolutionMine};
  for (MineKind172 value : all)
    if (name == mine_kind_name172(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from172(const std::string& name,
                              NodeKind172* out) {
  const NodeKind172 all[] = {
      NodeKind172::HaulageJunction,    NodeKind172::Weighbridge,
      NodeKind172::VentGate,      NodeKind172::PumpStation,
      NodeKind172::CrusherHub, NodeKind172::ShaftHead,
      NodeKind172::ExtractionFace,      NodeKind172::Stockpile};
  for (NodeKind172 value : all)
    if (name == node_kind_name172(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from172(const std::string& name,
                                 LinkKind172* out) {
  const LinkKind172 all[] = {
      LinkKind172::MainDrift, LinkKind172::LateralDrift,
      LinkKind172::ConnectorDrift, LinkKind172::VentLink,
      LinkKind172::ConveyorLink,   LinkKind172::SpurDrift};
  for (LinkKind172 value : all)
    if (name == link_kind_name172(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool support_from172(const std::string& name,
                            Support172* out) {
  const Support172 all[] = {
      Support172::Concrete, Support172::SteelArch,
      Support172::TimberSet,  Support172::RailTrack,
      Support172::ConveyorBelt,    Support172::VentDuct};
  for (Support172 value : all)
    if (name == support_name172(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool mineral_from172(const std::string& name,
                         Mineral172* out) {
  const Mineral172 all[] = {
      Mineral172::Barren,   Mineral172::IronOre,
      Mineral172::NativeCopper,     Mineral172::GoldOre,
      Mineral172::Coal,  Mineral172::Bauxite,
      Mineral172::LithiumOre, Mineral172::Aggregate};
  for (Mineral172 value : all)
    if (name == mineral_name172(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link172(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed172(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_172(link.substr(prefix.size()), &parsed)) {
    *error = malformed172(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed172(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize172(const State172& state) {
  std::string out = "weftforge-mining172 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_nodes_per_mine=" +
         std::to_string(state.max_nodes_per_mine);
  out += " max_links_per_mine=" +
         std::to_string(state.max_links_per_mine);
  out += " max_total_length_per_mine=" +
         std::to_string(state.max_total_length_per_mine);
  out += "\n";
  out += "mines count=" +
         std::to_string(state.mines.size()) + "\n";
  for (const Mine172& mine : state.mines) {
    out += "mine id=" + mine.id;
    out += " name=" + detail::encode_text172(mine.name);
    out += " mine_kind=";
    out += mine_kind_name172(mine.kind);
    out += " ventilation_pressure_milli_kpa=" +
           std::to_string(mine.ventilation_pressure_milli_kpa);
    out += " lease_area_milli_ha=" +
           std::to_string(mine.lease_area_milli_ha);
    out += " annual_inflow_milli_cm=" +
           std::to_string(mine.annual_inflow_milli_cm);
    out += " daily_ore_demand_milli_t=" +
           std::to_string(mine.daily_ore_demand_milli_t);
    out += " daily_hoist_capacity_milli_t=" +
           std::to_string(
               mine.daily_hoist_capacity_milli_t);
    out += " ore_extracted_milli_t_day=" +
           std::to_string(mine.ore_extracted_milli_t_day);
    out += " ore_shipped_milli_t_day=" +
           std::to_string(mine.ore_shipped_milli_t_day);
    out += " tailings_losses_milli_t_day=" +
           std::to_string(mine.tailings_losses_milli_t_day);
    out += " backfill_share_milli_permille=" +
           std::to_string(mine.backfill_share_milli_permille);
    out += " temperature_milli_c=" +
           std::to_string(mine.temperature_milli_c);
    out += " nodes=" + std::to_string(mine.nodes.size());
    out += " links=" +
           std::to_string(mine.links.size());
    out += "\n";
    for (const Node172& node : mine.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text172(node.name);
      out += " kind=";
      out += node_kind_name172(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " ore_grade_milli_permille=" +
             std::to_string(node.ore_grade_milli_permille);
      out += " haul_capacity_milli_t_day=" +
             std::to_string(node.haul_capacity_milli_t_day);
      out += " net_ore_flow_milli_t_day=" +
             std::to_string(node.net_ore_flow_milli_t_day);
      out += " stockpiled_ore_milli_t=" +
             std::to_string(node.stockpiled_ore_milli_t);
      out += " stockpile_capacity_milli_t=" +
             std::to_string(node.stockpile_capacity_milli_t);
      out += " mineral=";
      out += mineral_name172(node.mineral);
      out += " extraction_stage_milli=" +
             std::to_string(node.extraction_stage_milli);
      out += " extraction_need_milli_t_day=" +
             std::to_string(node.extraction_need_milli_t_day);
      out += " ventilation_need_milli_hours_day=" +
             std::to_string(
                 node.ventilation_need_milli_hours_day);
      out += " temp_min_milli_c=" +
             std::to_string(node.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(node.temp_max_milli_c);
      out += "\n";
    }
    for (const Link172& link : mine.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text172(link.name);
      out += " kind=";
      out += link_kind_name172(link.kind);
      out += " support=";
      out += support_name172(link.support);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " door_count_milli=" +
             std::to_string(link.door_count_milli);
      out += " drift_section_milli_m2=" +
             std::to_string(link.drift_section_milli_m2);
      out += " support_rating_milli_kpa=" +
             std::to_string(link.support_rating_milli_kpa);
      out += " loss_share_milli_permille=" +
             std::to_string(link.loss_share_milli_permille);
      out += " ore_flow_milli_t_day=" +
             std::to_string(link.ore_flow_milli_t_day);
      out += " haul_capacity_milli_t_day=" +
             std::to_string(link.haul_capacity_milli_t_day);
      out += " haulage_loss_milli_t_day=" +
             std::to_string(link.haulage_loss_milli_t_day);
      out += "\n";
    }
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, out-of-range parameters,
// node / link defects) round-trip as
// diagnostics.
inline std::string deserialize172(const std::string& text,
                                  State172* target) {
  if (target == nullptr)
    return detail::err172("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines172(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-mining172 1")
    return detail::malformed172("header");
  State172 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields172(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value172(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value172(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value172(fields, 3,
                                "max_nodes_per_mine",
                                &max_nodes) ||
        !detail::field_value172(fields, 4,
                                "max_links_per_mine",
                                &max_links) ||
        !detail::field_value172(
            fields, 5, "max_total_length_per_mine",
            &max_length))
      return detail::malformed172("settings");
    bool authored_only = false;
    if (!detail::parse_flag172(authored, &authored_only))
      return detail::malformed172("settings_authored_only");
    if (!authored_only)
      return detail::err172("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_172(capacity, &parsed) ||
        parsed > kMaxMines172)
      return detail::malformed172("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_172(max_nodes, &parsed) ||
        parsed > kMaxNodesPerMine172)
      return detail::malformed172("settings_max_nodes");
    candidate.max_nodes_per_mine =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_172(max_links, &parsed) ||
        parsed > kMaxLinksPerMine172)
      return detail::malformed172("settings_max_links");
    candidate.max_links_per_mine =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_172(
            max_length, &candidate.max_total_length_per_mine))
      return detail::malformed172("settings_max_length");
  }
  std::size_t mine_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link172(next(), "mines",
                                     kMaxMines172,
                                     &mine_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < mine_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields172(next());
    if (fields.size() != 16 || fields[0] != "mine")
      return detail::malformed172("mine_shape");
    Mine172 mine;
    std::string value;
    if (!detail::field_value172(fields, 1, "id", &mine.id))
      return detail::malformed172("mine_id_field");
    if (!detail::field_value172(fields, 2, "name", &value) ||
        !detail::decode_text172(value, &mine.name))
      return detail::malformed172("mine_name_escape");
    if (!detail::field_value172(fields, 3, "mine_kind",
                                &value) ||
        !detail::mine_kind_from172(value, &mine.kind))
      return detail::malformed172("mine_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value172(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_172(value, out);
    };
    if (!number(4, "ventilation_pressure_milli_kpa",
                &mine.ventilation_pressure_milli_kpa))
      return detail::malformed172("mine_ventilation_pressure");
    if (!number(5, "lease_area_milli_ha",
                &mine.lease_area_milli_ha))
      return detail::malformed172("mine_lease_area");
    if (!number(6, "annual_inflow_milli_cm",
                &mine.annual_inflow_milli_cm))
      return detail::malformed172("mine_annual_inflow");
    if (!number(7, "daily_ore_demand_milli_t",
                &mine.daily_ore_demand_milli_t))
      return detail::malformed172("mine_daily_ore_demand");
    if (!number(8, "daily_hoist_capacity_milli_t",
                &mine.daily_hoist_capacity_milli_t))
      return detail::malformed172("mine_daily_hoist_capacity");
    if (!number(9, "ore_extracted_milli_t_day",
                &mine.ore_extracted_milli_t_day))
      return detail::malformed172("mine_ore_extracted");
    if (!number(10, "ore_shipped_milli_t_day",
                &mine.ore_shipped_milli_t_day))
      return detail::malformed172("mine_ore_shipped");
    if (!number(11, "tailings_losses_milli_t_day",
                &mine.tailings_losses_milli_t_day))
      return detail::malformed172("mine_tailings_losses");
    if (!number(12, "backfill_share_milli_permille",
                &mine.backfill_share_milli_permille))
      return detail::malformed172("mine_backfill_share");
    if (!number(13, "temperature_milli_c",
                &mine.temperature_milli_c))
      return detail::malformed172("mine_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value172(fields, 14, "nodes", &value) ||
        !detail::parse_u64_172(value, &node_count) ||
        node_count > kMaxNodesPerMine172)
      return detail::malformed172("mine_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value172(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_172(value, &link_count) ||
        link_count > kMaxLinksPerMine172)
      return detail::malformed172("mine_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields172(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed172("node_shape");
      Node172 node;
      if (!detail::field_value172(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed172("node_id_field");
      if (!detail::field_value172(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text172(value, &node.name))
        return detail::malformed172("node_name_escape");
      if (!detail::field_value172(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from172(value, &node.kind))
        return detail::malformed172("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value172(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_172(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed172("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed172("node_y");
      if (!node_number(6, "ore_grade_milli_permille",
                       &node.ore_grade_milli_permille))
        return detail::malformed172("node_ore_grade");
      if (!node_number(7, "haul_capacity_milli_t_day",
                       &node.haul_capacity_milli_t_day))
        return detail::malformed172("node_flow_capacity");
      if (!node_number(8, "net_ore_flow_milli_t_day",
                       &node.net_ore_flow_milli_t_day))
        return detail::malformed172("node_net_flow");
      if (!node_number(9, "stockpiled_ore_milli_t",
                       &node.stockpiled_ore_milli_t))
        return detail::malformed172("node_stockpiled_ore");
      if (!node_number(10, "stockpile_capacity_milli_t",
                       &node.stockpile_capacity_milli_t))
        return detail::malformed172("node_stockpile_capacity");
      if (!detail::field_value172(node_fields, 11, "mineral",
                                  &value) ||
          !detail::mineral_from172(value, &node.mineral))
        return detail::malformed172("node_mineral");
      if (!node_number(12, "extraction_stage_milli",
                       &node.extraction_stage_milli))
        return detail::malformed172("node_extraction_stage");
      if (!node_number(13, "extraction_need_milli_t_day",
                       &node.extraction_need_milli_t_day))
        return detail::malformed172("node_extraction_need");
      if (!node_number(14, "ventilation_need_milli_hours_day",
                       &node.ventilation_need_milli_hours_day))
        return detail::malformed172("node_ventilation_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed172("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed172("node_temp_max");
      mine.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields172(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed172("link_shape");
      Link172 link;
      if (!detail::field_value172(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed172("link_id_field");
      if (!detail::field_value172(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text172(value, &link.name))
        return detail::malformed172("link_name_escape");
      if (!detail::field_value172(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from172(value, &link.kind))
        return detail::malformed172("link_kind");
      if (!detail::field_value172(link_fields, 4, "support",
                                  &value) ||
          !detail::support_from172(value, &link.support))
        return detail::malformed172("link_support");
      if (!detail::field_value172(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed172("link_from_node_field");
      if (!detail::field_value172(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed172("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value172(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_172(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed172("link_length");
      if (!link_number(8, "door_count_milli",
                          &link.door_count_milli))
        return detail::malformed172("link_door_count");
      if (!link_number(9, "drift_section_milli_m2",
                          &link.drift_section_milli_m2))
        return detail::malformed172("link_section");
      if (!link_number(10, "support_rating_milli_kpa",
                          &link.support_rating_milli_kpa))
        return detail::malformed172("link_pressure_rating");
      if (!link_number(11, "loss_share_milli_permille",
                          &link.loss_share_milli_permille))
        return detail::malformed172("link_haulage_loss_share");
      if (!link_number(12, "ore_flow_milli_t_day",
                          &link.ore_flow_milli_t_day))
        return detail::malformed172("link_flow");
      if (!link_number(13, "haul_capacity_milli_t_day",
                          &link.haul_capacity_milli_t_day))
        return detail::malformed172("link_flow_capacity");
      if (!link_number(14, "haulage_loss_milli_t_day",
                          &link.haulage_loss_milli_t_day))
        return detail::malformed172("link_haulage_loss");
      mine.links.push_back(link);
    }
    candidate.mines.push_back(mine);
  }
  if (next() != "end") return detail::malformed172("missing_end");
  if (at != links.size()) return detail::malformed172("trailing");
  const std::string error = validate_state172(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity172(
    const Diagnostic172& diagnostic) {
  return std::string(diagnostic_kind_name172(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit172(State172* state,
                             State172 candidate) {
  const std::string error = validate_state172(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic172& diagnostic : diagnostics172(*state))
    ++before[diagnostic_identity172(diagnostic)];
  for (const Diagnostic172& diagnostic :
       diagnostics172(candidate)) {
    const std::string identity =
        diagnostic_identity172(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err172("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Mine172* mutable_mine172(State172* state,
                                      const std::string& id) {
  for (Mine172& mine : state->mines)
    if (mine.id == id) return &mine;
  return nullptr;
}
inline Node172* mutable_node172(Mine172* mine,
                                const std::string& node_id) {
  for (Node172& node : mine->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link172* mutable_link172(
    Mine172* mine, const std::string& link_id) {
  for (Link172& link : mine->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string mine_unknown172(const std::string& id) {
  return err172("MineUnknown", "mine=" + id);
}
inline std::string node_unknown172(const std::string& id,
                                   const std::string& node_id) {
  return err172("NodeUnknown",
                "mine=" + id + ":node=" + node_id);
}
inline std::string link_unknown172(
    const std::string& id, const std::string& link_id) {
  return err172("LinkUnknown",
                "mine=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_mine172(State172* state,
                                  const Mine172& mine) {
  if (state == nullptr)
    return detail::err172("NullTarget", "add_mine");
  State172 candidate = *state;
  candidate.mines.push_back(mine);
  return detail::commit172(state, std::move(candidate));
}

inline std::string remove_mine172(State172* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err172("NullTarget", "remove_mine");
  if (state->find_mine(id) == nullptr)
    return detail::mine_unknown172(id);
  State172 candidate = *state;
  candidate.mines.erase(
      std::remove_if(candidate.mines.begin(),
                     candidate.mines.end(),
                     [&id](const Mine172& mine) {
                       return mine.id == id;
                     }),
      candidate.mines.end());
  return detail::commit172(state, std::move(candidate));
}

inline std::string rename_mine_id172(
    State172* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err172("NullTarget", "rename_mine_id");
  if (state->find_mine(id) == nullptr)
    return detail::mine_unknown172(id);
  State172 candidate = *state;
  detail::mutable_mine172(&candidate, id)->id = new_id;
  return detail::commit172(state, std::move(candidate));
}

inline std::string set_mine_name172(State172* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err172("NullTarget", "set_mine_name");
  if (state->find_mine(id) == nullptr)
    return detail::mine_unknown172(id);
  State172 candidate = *state;
  detail::mutable_mine172(&candidate, id)->name = name;
  return detail::commit172(state, std::move(candidate));
}

// Mine kind and every mine parameter atomically,
// so no intermediate MineKindConflict or
// OreImbalance is created.
inline std::string set_mine_params172(
    State172* state, const std::string& id, MineKind172 kind,
    std::int64_t ventilation_pressure_milli_kpa,
    std::int64_t lease_area_milli_ha,
    std::int64_t annual_inflow_milli_cm,
    std::int64_t daily_ore_demand_milli_t,
    std::int64_t daily_hoist_capacity_milli_t,
    std::int64_t ore_extracted_milli_t_day,
    std::int64_t ore_shipped_milli_t_day,
    std::int64_t tailings_losses_milli_t_day,
    std::int64_t backfill_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err172("NullTarget", "set_mine_params");
  if (state->find_mine(id) == nullptr)
    return detail::mine_unknown172(id);
  State172 candidate = *state;
  Mine172* mine = detail::mutable_mine172(&candidate, id);
  mine->kind = kind;
  mine->ventilation_pressure_milli_kpa = ventilation_pressure_milli_kpa;
  mine->lease_area_milli_ha = lease_area_milli_ha;
  mine->annual_inflow_milli_cm = annual_inflow_milli_cm;
  mine->daily_ore_demand_milli_t =
      daily_ore_demand_milli_t;
  mine->daily_hoist_capacity_milli_t =
      daily_hoist_capacity_milli_t;
  mine->ore_extracted_milli_t_day = ore_extracted_milli_t_day;
  mine->ore_shipped_milli_t_day = ore_shipped_milli_t_day;
  mine->tailings_losses_milli_t_day =
      tailings_losses_milli_t_day;
  mine->backfill_share_milli_permille =
      backfill_share_milli_permille;
  mine->temperature_milli_c = temperature_milli_c;
  return detail::commit172(state, std::move(candidate));
}

inline std::string add_node172(State172* state,
                               const std::string& mine_id,
                               const Node172& node) {
  if (state == nullptr)
    return detail::err172("NullTarget", "add_node");
  if (state->find_mine(mine_id) == nullptr)
    return detail::mine_unknown172(mine_id);
  State172 candidate = *state;
  detail::mutable_mine172(&candidate, mine_id)
      ->nodes.push_back(node);
  return detail::commit172(state, std::move(candidate));
}

inline std::string remove_node172(State172* state,
                                  const std::string& mine_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err172("NullTarget", "remove_node");
  const Mine172* mine = state->find_mine(mine_id);
  if (mine == nullptr)
    return detail::mine_unknown172(mine_id);
  if (mine->find_node(node_id) == nullptr)
    return detail::node_unknown172(mine_id, node_id);
  State172 candidate = *state;
  Mine172* target =
      detail::mutable_mine172(&candidate, mine_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node172& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit172(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same mine, in the
// same candidate.
inline std::string rename_node_id172(
    State172* state, const std::string& mine_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err172("NullTarget", "rename_node_id");
  const Mine172* mine = state->find_mine(mine_id);
  if (mine == nullptr)
    return detail::mine_unknown172(mine_id);
  if (mine->find_node(node_id) == nullptr)
    return detail::node_unknown172(mine_id, node_id);
  State172 candidate = *state;
  Mine172* target =
      detail::mutable_mine172(&candidate, mine_id);
  detail::mutable_node172(target, node_id)->id = new_id;
  for (Link172& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit172(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node172(State172* state,
                               const std::string& mine_id,
                               const Node172& node) {
  if (state == nullptr)
    return detail::err172("NullTarget", "set_node");
  const Mine172* mine = state->find_mine(mine_id);
  if (mine == nullptr)
    return detail::mine_unknown172(mine_id);
  if (mine->find_node(node.id) == nullptr)
    return detail::node_unknown172(mine_id, node.id);
  State172 candidate = *state;
  *detail::mutable_node172(
      detail::mutable_mine172(&candidate, mine_id),
      node.id) = node;
  return detail::commit172(state, std::move(candidate));
}

inline std::string add_link172(State172* state,
                                  const std::string& mine_id,
                                  const Link172& link) {
  if (state == nullptr)
    return detail::err172("NullTarget", "add_link");
  if (state->find_mine(mine_id) == nullptr)
    return detail::mine_unknown172(mine_id);
  State172 candidate = *state;
  detail::mutable_mine172(&candidate, mine_id)
      ->links.push_back(link);
  return detail::commit172(state, std::move(candidate));
}

inline std::string remove_link172(
    State172* state, const std::string& mine_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err172("NullTarget", "remove_link");
  const Mine172* mine = state->find_mine(mine_id);
  if (mine == nullptr)
    return detail::mine_unknown172(mine_id);
  if (mine->find_link(link_id) == nullptr)
    return detail::link_unknown172(mine_id, link_id);
  State172 candidate = *state;
  Mine172* target =
      detail::mutable_mine172(&candidate, mine_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link172& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit172(state, std::move(candidate));
}

inline std::string rename_link_id172(
    State172* state, const std::string& mine_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err172("NullTarget", "rename_link_id");
  const Mine172* mine = state->find_mine(mine_id);
  if (mine == nullptr)
    return detail::mine_unknown172(mine_id);
  if (mine->find_link(link_id) == nullptr)
    return detail::link_unknown172(mine_id, link_id);
  State172 candidate = *state;
  detail::mutable_link172(
      detail::mutable_mine172(&candidate, mine_id),
      link_id)
      ->id = new_id;
  return detail::commit172(state, std::move(candidate));
}

// Kind, support, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or HaulageLossConflict is
// created.
inline std::string set_link172(State172* state,
                                  const std::string& mine_id,
                                  const Link172& link) {
  if (state == nullptr)
    return detail::err172("NullTarget", "set_link");
  const Mine172* mine = state->find_mine(mine_id);
  if (mine == nullptr)
    return detail::mine_unknown172(mine_id);
  if (mine->find_link(link.id) == nullptr)
    return detail::link_unknown172(mine_id, link.id);
  State172 candidate = *state;
  *detail::mutable_link172(
      detail::mutable_mine172(&candidate, mine_id),
      link.id) = link;
  return detail::commit172(state, std::move(candidate));
}

inline std::string swap_link172(State172* state,
                                   const std::string& mine_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err172("NullTarget", "swap_link");
  const Mine172* mine = state->find_mine(mine_id);
  if (mine == nullptr)
    return detail::mine_unknown172(mine_id);
  if (mine->find_link(first_id) == nullptr)
    return detail::link_unknown172(mine_id, first_id);
  if (mine->find_link(second_id) == nullptr)
    return detail::link_unknown172(mine_id, second_id);
  State172 candidate = *state;
  Mine172* target =
      detail::mutable_mine172(&candidate, mine_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit172(state, std::move(candidate));
}

inline std::string set_capacity172(State172* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err172("NullTarget", "set_capacity");
  State172 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit172(state, std::move(candidate));
}

inline std::string set_limits172(
    State172* state, std::size_t max_nodes_per_mine,
    std::size_t max_links_per_mine,
    std::int64_t max_total_length_per_mine) {
  if (state == nullptr)
    return detail::err172("NullTarget", "set_limits");
  State172 candidate = *state;
  candidate.max_nodes_per_mine = max_nodes_per_mine;
  candidate.max_links_per_mine = max_links_per_mine;
  candidate.max_total_length_per_mine =
      max_total_length_per_mine;
  return detail::commit172(state, std::move(candidate));
}

inline std::string load_demo172(State172* state) {
  if (state == nullptr)
    return detail::err172("NullTarget", "load_demo");
  State172 candidate = make_demo_state172();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear172(State172* state) {
  if (state == nullptr)
    return detail::err172("NullTarget", "clear");
  State172 candidate = *state;
  candidate.mines.clear();
  return detail::commit172(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a mine_kind clamp unbalancing flow, a
// link clamp breaking loss time, a connector
// landing on a weighbridge) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* mine_field172(
    Mine172* mine, const std::string& field) {
  if (field == "ventilation_pressure_milli_kpa")
    return &mine->ventilation_pressure_milli_kpa;
  if (field == "lease_area_milli_ha")
    return &mine->lease_area_milli_ha;
  if (field == "annual_inflow_milli_cm")
    return &mine->annual_inflow_milli_cm;
  if (field == "daily_ore_demand_milli_t")
    return &mine->daily_ore_demand_milli_t;
  if (field == "daily_hoist_capacity_milli_t")
    return &mine->daily_hoist_capacity_milli_t;
  if (field == "ore_extracted_milli_t_day")
    return &mine->ore_extracted_milli_t_day;
  if (field == "ore_shipped_milli_t_day")
    return &mine->ore_shipped_milli_t_day;
  if (field == "tailings_losses_milli_t_day")
    return &mine->tailings_losses_milli_t_day;
  if (field == "backfill_share_milli_permille")
    return &mine->backfill_share_milli_permille;
  if (field == "temperature_milli_c")
    return &mine->temperature_milli_c;
  return nullptr;
}
inline std::int64_t* node_field172(Node172* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "ore_grade_milli_permille")
    return &node->ore_grade_milli_permille;
  if (field == "haul_capacity_milli_t_day")
    return &node->haul_capacity_milli_t_day;
  if (field == "net_ore_flow_milli_t_day")
    return &node->net_ore_flow_milli_t_day;
  if (field == "stockpiled_ore_milli_t")
    return &node->stockpiled_ore_milli_t;
  if (field == "stockpile_capacity_milli_t")
    return &node->stockpile_capacity_milli_t;
  if (field == "extraction_stage_milli")
    return &node->extraction_stage_milli;
  if (field == "extraction_need_milli_t_day")
    return &node->extraction_need_milli_t_day;
  if (field == "ventilation_need_milli_hours_day")
    return &node->ventilation_need_milli_hours_day;
  if (field == "temp_min_milli_c")
    return &node->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &node->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* link_field172(
    Link172* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "door_count_milli")
    return &link->door_count_milli;
  if (field == "drift_section_milli_m2") return &link->drift_section_milli_m2;
  if (field == "support_rating_milli_kpa")
    return &link->support_rating_milli_kpa;
  if (field == "loss_share_milli_permille")
    return &link->loss_share_milli_permille;
  if (field == "ore_flow_milli_t_day")
    return &link->ore_flow_milli_t_day;
  if (field == "haul_capacity_milli_t_day")
    return &link->haul_capacity_milli_t_day;
  if (field == "haulage_loss_milli_t_day")
    return &link->haulage_loss_milli_t_day;
  return nullptr;
}
// Rebalance authored ore exactly: ore shipped
// use takes ore extracted minus tailings losses;
// tailings losses above ore extracted are trimmed to
// ore extracted with zero ore shipped.
inline void rebalance_ore172(Mine172* mine) {
  mine->ore_extracted_milli_t_day = clamp172(
      mine->ore_extracted_milli_t_day, 0,
      kMaxOreMilliTDay172);
  mine->tailings_losses_milli_t_day = clamp172(
      mine->tailings_losses_milli_t_day, 0,
      kMaxOreMilliTDay172);
  if (mine->tailings_losses_milli_t_day >
      mine->ore_extracted_milli_t_day)
    mine->tailings_losses_milli_t_day =
        mine->ore_extracted_milli_t_day;
  mine->ore_shipped_milli_t_day =
      mine->ore_extracted_milli_t_day -
      mine->tailings_losses_milli_t_day;
}
// Clamp the mine_kind-window fields into the
// window, rebalance energy, raise daily capacity
// to the authored daily demand and raise link
// support ratings to a raised haulage-drift
// pressure,
// so a mine heal creates no MineKindConflict,
// OreImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_mine172(Mine172* mine) {
  const MineKindRange172 range =
      mine_kind_range172(mine->kind);
  mine->lease_area_milli_ha = clamp172(
      mine->lease_area_milli_ha, range.area_lo,
      range.area_hi);
  mine->annual_inflow_milli_cm = clamp172(
      mine->annual_inflow_milli_cm, range.inflow_lo,
      range.inflow_hi);
  mine->backfill_share_milli_permille = clamp172(
      mine->backfill_share_milli_permille, range.backfill_lo,
      range.backfill_hi);
  mine->ventilation_pressure_milli_kpa = clamp172(
      mine->ventilation_pressure_milli_kpa, range.pressure_lo,
      range.pressure_hi);
  mine->temperature_milli_c = clamp172(
      mine->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_ore172(mine);
  if (mine->daily_ore_demand_milli_t >
      mine->daily_hoist_capacity_milli_t) {
    mine->daily_hoist_capacity_milli_t =
        std::min<std::int64_t>(
            kMaxDailyOreMilliT172,
            mine->daily_ore_demand_milli_t);
    if (mine->daily_ore_demand_milli_t >
        mine->daily_hoist_capacity_milli_t)
      mine->daily_ore_demand_milli_t =
          mine->daily_hoist_capacity_milli_t;
  }
  for (Link172& link : mine->links)
    if (link.support_rating_milli_kpa >= 0 &&
        link.support_rating_milli_kpa <
            mine->ventilation_pressure_milli_kpa)
      link.support_rating_milli_kpa =
          mine->ventilation_pressure_milli_kpa;
  // Widen mineral temperature windows to the
  // settled ambient temperature so a mine heal
  // creates no TemperatureConflict.
  for (Node172& node : mine->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if (node.kind == NodeKind172::ExtractionFace &&
        node.mineral != Mineral172::Barren) {
      if (mine->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = mine->temperature_milli_c;
      if (mine->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = mine->temperature_milli_c;
    }
  }
}
// Settle a node net ore flow / stockpile / mineral
// state: clamp domains, net ore flow sign matches
// the kind, net ore flow within haul capacity,
// stockpiled ore only on a stockpile node and
// never above stockpile capacity, mineral definition
// matches the kind, ore_grade settled out
// of low-grade and grade-anomaly, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// LowGradeRisk, GradeAnomalyRisk or
// TemperatureConflict.
inline void settle_node172(Node172* node) {
  node->x_milli_m = clamp172(node->x_milli_m,
                            -kMaxCoordinateMilliM172,
                            kMaxCoordinateMilliM172);
  node->y_milli_m = clamp172(node->y_milli_m,
                            -kMaxCoordinateMilliM172,
                            kMaxCoordinateMilliM172);
  node->ore_grade_milli_permille = clamp172(
      node->ore_grade_milli_permille,
      kMinOreGradeMilliPermille172,
      kMaxOreGradeMilliPermille172);
  node->haul_capacity_milli_t_day = clamp172(
      node->haul_capacity_milli_t_day, 0,
      kMaxNodeHaulCapacityMilliTDay172);
  node->net_ore_flow_milli_t_day = clamp172(
      node->net_ore_flow_milli_t_day, -kMaxNetOreFlowMilliTDay172,
      kMaxNetOreFlowMilliTDay172);
  node->stockpiled_ore_milli_t = clamp172(
      node->stockpiled_ore_milli_t, 0,
      kMaxStockpiledOreMilliT172);
  node->stockpile_capacity_milli_t = clamp172(
      node->stockpile_capacity_milli_t, 0,
      kMaxStockpiledOreMilliT172);
  if (node->kind == NodeKind172::ShaftHead &&
      node->net_ore_flow_milli_t_day < 0)
    node->net_ore_flow_milli_t_day = 0;
  if (node->kind == NodeKind172::ExtractionFace &&
      node->net_ore_flow_milli_t_day > 0)
    node->net_ore_flow_milli_t_day = 0;
  if (node->kind != NodeKind172::ShaftHead &&
      node->kind != NodeKind172::ExtractionFace &&
      node->kind != NodeKind172::Stockpile)
    node->net_ore_flow_milli_t_day = 0;
  node->net_ore_flow_milli_t_day = clamp172(
      node->net_ore_flow_milli_t_day, -node->haul_capacity_milli_t_day,
      node->haul_capacity_milli_t_day);
  if (node->kind != NodeKind172::Stockpile) {
    node->stockpiled_ore_milli_t = 0;
    node->stockpile_capacity_milli_t = 0;
  } else {
    if (node->stockpile_capacity_milli_t <
        node->stockpiled_ore_milli_t)
      node->stockpile_capacity_milli_t =
          node->stockpiled_ore_milli_t;
    if (node->net_ore_flow_milli_t_day != 0 &&
        node->stockpile_capacity_milli_t == 0)
      node->stockpile_capacity_milli_t =
          node->net_ore_flow_milli_t_day > 0
              ? node->net_ore_flow_milli_t_day
              : -node->net_ore_flow_milli_t_day;
  }
  node->extraction_stage_milli = clamp172(
      node->extraction_stage_milli, 0, kMaxExtractionStageMilli172);
  node->extraction_need_milli_t_day = clamp172(
      node->extraction_need_milli_t_day, 0,
      kMaxExtractionNeedMilliTDay172);
  node->ventilation_need_milli_hours_day = clamp172(
      node->ventilation_need_milli_hours_day, 0,
      kMaxVentilationNeedMilliHoursDay172);
  node->temp_min_milli_c = clamp172(
      node->temp_min_milli_c, kMinTemperatureMilliC172,
      kMaxTemperatureMilliC172);
  node->temp_max_milli_c = clamp172(
      node->temp_max_milli_c, kMinTemperatureMilliC172,
      kMaxTemperatureMilliC172);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind172::ExtractionFace) {
    if (node->mineral == Mineral172::Barren)
      node->mineral = Mineral172::IronOre;
    if (node->extraction_stage_milli < 1000)
      node->extraction_stage_milli = 3000;
    if (node->extraction_need_milli_t_day <= 0)
      node->extraction_need_milli_t_day = 5000;
    if (node->ventilation_need_milli_hours_day <= 0)
      node->ventilation_need_milli_hours_day = 8000;
    const std::int64_t low_grade_floor =
        node->extraction_need_milli_t_day *
        kLowGradePerExtractionNeed172;
    if (node->ore_grade_milli_permille < low_grade_floor)
      node->ore_grade_milli_permille = low_grade_floor;
    if (node->mineral != Mineral172::NativeCopper &&
        node->ore_grade_milli_permille >
            kGradeAnomalyOreGradeMilliPermille172)
      node->ore_grade_milli_permille =
          kGradeAnomalyOreGradeMilliPermille172;
  } else {
    node->mineral = Mineral172::Barren;
    node->extraction_stage_milli = 0;
    node->extraction_need_milli_t_day = 0;
    node->ventilation_need_milli_hours_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// weighbridge), excluding the given id; "" when none.
inline std::string anchor_node172(const Mine172& mine,
                                  const std::string& exclude) {
  for (const Node172* node : distinct_nodes172(mine))
    if (node->id != exclude &&
        node->kind != NodeKind172::Weighbridge)
      return node->id;
  return "";
}
inline std::string unique_link_id172(
    const Mine172& mine, const std::string& base) {
  if (mine.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (mine.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id172(
    const Mine172& mine, const std::string& base) {
  if (mine.find_node(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (mine.find_node(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / support / mine_kind contradictions
// and settle haulage_loss on flow times haulage_loss
// share, so a
// link heal creates no TopologyConflict,
// HaulageLossConflict or CapacityExceeded.
inline void settle_link172(Mine172* mine, Link172* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node172(*mine, link->from_node);
    if (target.empty()) {
      for (const Node172* node : distinct_nodes172(*mine))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id172(*mine, "heal_meter");
      mine->nodes.push_back(make_node172(
          target, "Heal weighbridge", NodeKind172::Weighbridge, 0, 0,
          mine->ventilation_pressure_milli_kpa, 1000000, 0));
    } else {
      Node172* node = mutable_node172(mine, target);
      if (node != nullptr && node->kind == NodeKind172::Weighbridge &&
          node_degree172(*mine, target) >= 1) {
        node->kind = NodeKind172::HaulageJunction;
        settle_node172(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind172::LateralDrift &&
      mine->kind != MineKind172::OpenPit &&
      mine->kind != MineKind172::Placer &&
      mine->kind != MineKind172::Quarry &&
      mine->kind != MineKind172::BlockCave)
    link->kind = LinkKind172::ConnectorDrift;
  if (link->support == Support172::ConveyorBelt &&
      mine->kind != MineKind172::DeepShaft &&
      mine->kind != MineKind172::Placer &&
      mine->kind != MineKind172::Quarry)
    link->support = Support172::Concrete;
  if (mine->kind == MineKind172::DeepShaft &&
      link->support != Support172::ConveyorBelt)
    link->support = Support172::ConveyorBelt;
  link->length_milli_km =
      clamp172(link->length_milli_km, 1, kMaxLengthMilliKm172);
  link->door_count_milli = clamp172(
      (link->door_count_milli + 500) / 1000 * 1000,
      kMinDoorCountMilli172, kMaxDoorCountMilli172);
  link->drift_section_milli_m2 = clamp172(
      link->drift_section_milli_m2,
      kMinDriftSectionMilliM2172,
      kMaxDriftSectionMilliM2172);
  link->support_rating_milli_kpa = clamp172(
      link->support_rating_milli_kpa, 0,
      kMaxSupportRatingMilliKpa172);
  std::int64_t rating_cap = kMaxSupportRatingMilliKpa172;
  if (mine->kind == MineKind172::DrillingField)
    rating_cap = kMaxDrillingFieldSupportRatingMilliKpa172;
  if (mine->kind == MineKind172::SolutionMine)
    rating_cap = kMaxSolutionMineSupportRatingMilliKpa172;
  if (link->support_rating_milli_kpa > rating_cap)
    link->support_rating_milli_kpa = rating_cap;
  if (link->support_rating_milli_kpa <
          mine->ventilation_pressure_milli_kpa &&
      mine->ventilation_pressure_milli_kpa <= rating_cap &&
      mine->ventilation_pressure_milli_kpa >=
          kMinVentilationPressureMilliKpa172)
    link->support_rating_milli_kpa =
        mine->ventilation_pressure_milli_kpa;
  link->loss_share_milli_permille = clamp172(
      link->loss_share_milli_permille, 0,
      kMaxLossShareMilliPermille172);
  if (mine->kind == MineKind172::DeepShaft &&
      link->loss_share_milli_permille >
          kMaxDeepShaftLossShareMilliPermille172)
    link->loss_share_milli_permille =
        kMaxDeepShaftLossShareMilliPermille172;
  link->ore_flow_milli_t_day =
      clamp172(link->ore_flow_milli_t_day, 0, kMaxLinkHaulMilliTDay172);
  link->haul_capacity_milli_t_day =
      clamp172(link->haul_capacity_milli_t_day, 0, kMaxLinkHaulMilliTDay172);
  if (link->ore_flow_milli_t_day > link->haul_capacity_milli_t_day)
    link->haul_capacity_milli_t_day = link->ore_flow_milli_t_day;
  const Node172* from = mine->find_node(link->from_node);
  const Node172* to = mine->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind172::VentLink &&
        from->kind != NodeKind172::VentGate &&
        to->kind != NodeKind172::VentGate)
      link->kind = LinkKind172::ConnectorDrift;
    if (link->kind == LinkKind172::ConveyorLink &&
        from->kind != NodeKind172::PumpStation &&
        from->kind != NodeKind172::CrusherHub &&
        to->kind != NodeKind172::PumpStation &&
        to->kind != NodeKind172::CrusherHub)
      link->kind = LinkKind172::ConnectorDrift;
  }
  link->haulage_loss_milli_t_day = clamp172(expected_haulage_loss172(*link), 0,
                                 kMaxHaulageLossMilliTDay172);
}
// Placeholder connector_drift link between two nodes, authored
// clean for the mine mine_kind (kind, support,
// support rating at ventilation pressure,
// haulage_loss settled, flow
// under capacity, signature new in the mine).
inline Link172 placeholder_connector_link172(
    const Mine172& mine, const std::string& from,
    const std::string& to) {
  Support172 support = Support172::Concrete;
  std::int64_t circuits = 2000;
  if (mine.kind == MineKind172::DeepShaft)
    support = Support172::ConveyorBelt;
  if (mine.kind == MineKind172::DrillingField) {
    support = Support172::RailTrack;
    circuits = 1000;
  }
  if (mine.kind == MineKind172::SolutionMine) {
    support = Support172::VentDuct;
    circuits = 1000;
  }
  const std::int64_t rating = clamp172(
      mine.ventilation_pressure_milli_kpa,
      kMinVentilationPressureMilliKpa172,
      kMaxSupportRatingMilliKpa172);
  const std::int64_t share =
      mine.kind == MineKind172::DeepShaft ? 10000 : 20000;
  Link172 link = make_link172(
      unique_link_id172(mine, "heal_tie"), "Heal connector",
      LinkKind172::ConnectorDrift, support, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link172* existing : distinct_links172(mine))
    signatures.insert(link_signature172(*existing));
  while (signatures.find(link_signature172(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-weighbridge node per component where one
// exists), in node-table order.
inline std::vector<std::string> component_anchors172(
    const Mine172& mine) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node172* node : distinct_nodes172(mine))
    node_ids.insert(node->id);
  for (const Link172* link :
       distinct_links172(mine)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> vimined;
  for (const Node172* node : distinct_nodes172(mine)) {
    if (adjacency.find(node->id) == adjacency.end()) continue;
    if (!vimined.insert(node->id).second) continue;
    std::vector<std::string> members;
    std::vector<std::string> stack;
    stack.push_back(node->id);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      members.push_back(at);
      for (const std::string& next : adjacency[at])
        if (vimined.insert(next).second) stack.push_back(next);
    }
    std::string anchor = members.front();
    for (const std::string& member : members) {
      const Node172* member_node = mine.find_node(member);
      if (member_node != nullptr &&
          member_node->kind != NodeKind172::Weighbridge) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first172(State172* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err172("NullTarget", "heal_first");
  const std::vector<Diagnostic172> diagnostics =
      diagnostics172(*state);
  if (diagnostics.empty())
    return detail::err172("NoDiagnostic", "heal_first");
  const Diagnostic172 first = diagnostics.front();
  State172 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind172::CapacityExceeded: {
      if (first.entity == "mines") {
        candidate.capacity = std::min<std::size_t>(
            kMaxMines172, candidate.mines.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Mine172& mine = candidate.mines[first.index];
        Link172& link =
            mine.links[first.sub_index];
        const std::int64_t was =
            link.haul_capacity_milli_t_day;
        detail::settle_link172(&mine, &link);
        action = "raised placeholder "
                 "haul_capacity_milli_t_day to " +
                 std::to_string(
                     link.haul_capacity_milli_t_day) +
                 " for link " + link.id + " in " +
                 mine.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Mine172& mine = candidate.mines[first.index];
        Node172& node = mine.nodes[first.sub_index];
        const std::int64_t was_net_flow =
            node.net_ore_flow_milli_t_day;
        const std::int64_t was_stockpiled =
            node.stockpiled_ore_milli_t;
        detail::settle_node172(&node);
        action = "settled placeholder net_ore_flow_milli_t_day " +
                 std::to_string(node.net_ore_flow_milli_t_day) +
                 " and stockpiled_ore_milli_t " +
                 std::to_string(node.stockpiled_ore_milli_t) +
                 " within authored capacity for node " +
                 node.id + " in " + mine.id + " (was net ore flow " +
                 std::to_string(was_net_flow) + ", stockpiled " +
                 std::to_string(was_stockpiled) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_mine =
            std::min<std::size_t>(
                kMaxNodesPerMine172,
                candidate.mines[first.index].nodes.size());
        action = "raised authored max_nodes_per_mine to " +
                 std::to_string(
                     candidate.max_nodes_per_mine) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_mine =
            std::min<std::size_t>(
                kMaxLinksPerMine172,
                candidate.mines[first.index]
                    .links.size());
        action = "raised authored max_links_per_mine "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_mine) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length172(candidate.mines[first.index]);
        candidate.max_total_length_per_mine =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_mine to " +
            std::to_string(
                candidate.max_total_length_per_mine) +
            " (disclosed placeholder)";
      } else {
        Mine172& mine = candidate.mines[first.index];
        const std::int64_t was =
            mine.daily_hoist_capacity_milli_t;
        detail::settle_mine172(&mine);
        action = "raised placeholder "
                 "daily_hoist_capacity_milli_t to " +
                 std::to_string(
                     mine.daily_hoist_capacity_milli_t) +
                 " for " + mine.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind172::DuplicateMineId: {
      action = "dropped duplicate mine row " + first.subject +
               " (disclosed placeholder)";
      candidate.mines.erase(
          candidate.mines.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind172::EmptyMineName: {
      Mine172& mine = candidate.mines[first.index];
      mine.name = "Unnamed mine";
      action = "authored placeholder mine name for " +
               mine.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind172::ParameterOutOfRange: {
      Mine172& mine = candidate.mines[first.index];
      if (first.entity == "mine") {
        for (const detail::ParamDomain172& domain :
             detail::mine_domains172(mine)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::mine_field172(&mine, domain.field);
          const std::int64_t placeholder = detail::clamp172(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for " +
                   mine.id + " (was " +
                   std::to_string(domain.value) +
                   ", mine_kind window, ore balance and "
                   "capacity settled, disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_mine172(&mine);
      } else if (first.entity == "node") {
        Node172& node = mine.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain172& domain :
             detail::node_domains172(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field172(&node, domain.field);
          const std::int64_t placeholder = detail::clamp172(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + mine.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node172(&node);
      } else {
        Link172& link =
            mine.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain172& domain :
             detail::link_domains172(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field172(&link, domain.field);
          const std::int64_t placeholder = detail::clamp172(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) +
                   " for link " + link.id + " in " +
                   mine.id + " (was " +
                   std::to_string(domain.value) +
                   ", haulage_loss settled, disclosed "
                   "placeholder)";
          *target = placeholder;
        }
        detail::settle_link172(&mine, &link);
      }
      break;
    }
    case DiagnosticKind172::MineKindConflict: {
      Mine172& mine = candidate.mines[first.index];
      const MineKindRange172 range =
          mine_kind_range172(mine.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp172(*target, lo, hi);
        if (placeholder == *target) return;
        if (!fixes.empty()) fixes += ", ";
        fixes += std::string(name) + " " +
                 std::to_string(placeholder) + " (was " +
                 std::to_string(*target) + ")";
        *target = placeholder;
      };
      fix("lease_area_milli_ha",
          &mine.lease_area_milli_ha, range.area_lo,
          range.area_hi);
      fix("annual_inflow_milli_cm",
          &mine.annual_inflow_milli_cm, range.inflow_lo,
          range.inflow_hi);
      fix("backfill_share_milli_permille",
          &mine.backfill_share_milli_permille, range.backfill_lo,
          range.backfill_hi);
      fix("ventilation_pressure_milli_kpa",
          &mine.ventilation_pressure_milli_kpa, range.pressure_lo,
          range.pressure_hi);
      fix("temperature_milli_c", &mine.temperature_milli_c,
          range.temperature_lo, range.temperature_hi);
      detail::settle_mine172(&mine);
      action = "authored placeholder " + fixes + " for " +
               mine.id + " mine_kind " +
               mine_kind_name172(mine.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind172::DuplicateNodeId: {
      Mine172& mine = candidate.mines[first.index];
      action = "dropped duplicate node row " +
               mine.nodes[first.sub_index].id + " in " +
               mine.id + " (disclosed placeholder)";
      mine.nodes.erase(mine.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind172::DuplicateLink: {
      Mine172& mine = candidate.mines[first.index];
      Link172& link = mine.links[first.sub_index];
      if (first.reference == link.id + ":id") {
        action = "dropped duplicate link row " + link.id +
                 " in " + mine.id +
                 " (disclosed placeholder)";
        mine.links.erase(mine.links.begin() +
                               static_cast<std::ptrdiff_t>(
                                   first.sub_index));
      } else {
        // Length is part of the signature; pick the
        // first length whose signature is new in this
        // mine, haulage_loss settled.
        std::set<std::string> signatures;
        for (std::size_t s = 0; s < mine.links.size();
             ++s)
          if (s != first.sub_index)
            signatures.insert(detail::link_signature172(
                mine.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm172; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link172 probe = link;
          if (up <= kMaxLengthMilliKm172) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature172(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature172(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link172(&mine, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 mine.id + " (was " + std::to_string(was) +
                 ", haulage_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind172::TopologyConflict:
    case DiagnosticKind172::HaulageLossConflict: {
      Mine172& mine = candidate.mines[first.index];
      if (first.entity == "node") {
        Node172& node = mine.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind172 was = node.kind;
          node.kind = was == NodeKind172::Weighbridge
                          ? NodeKind172::HaulageJunction
                          : NodeKind172::Weighbridge;
          detail::settle_node172(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name172(node.kind)) +
                   " for node " + node.id + " in " + mine.id +
                   " (was " + node_kind_name172(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_flow =
              node.net_ore_flow_milli_t_day;
          detail::settle_node172(&node);
          action = "settled placeholder net-flow/stockpile/mineral "
                   "for node " +
                   node.id + " in " + mine.id +
                   " (net_ore_flow_milli_t_day " +
                   std::to_string(node.net_ore_flow_milli_t_day) +
                   " was " + std::to_string(was_net_flow) +
                   ", stockpiled_ore_milli_t " +
                   std::to_string(
                       node.stockpiled_ore_milli_t) +
                   ", stockpile_capacity_milli_t " +
                   std::to_string(
                       node.stockpile_capacity_milli_t) +
                   ", disclosed placeholder)";
        }
      } else {
        Link172& link =
            mine.links[first.sub_index];
        detail::settle_link172(&mine, &link);
        action = "authored placeholder kind/support/"
                 "rating/loss-share/circuit/loss settlement "
                 "for link " +
                 link.id + " in " + mine.id + " (kind " +
                 link_kind_name172(link.kind) +
                 ", support " +
                 support_name172(link.support) +
                 ", haulage_loss_milli_t_day " +
                 std::to_string(link.haulage_loss_milli_t_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind172::OreImbalance: {
      Mine172& mine = candidate.mines[first.index];
      const std::int64_t was_consumption =
          mine.ore_shipped_milli_t_day;
      detail::rebalance_ore172(&mine);
      action = "rebalanced placeholder "
               "ore_shipped_milli_t_day to " +
               std::to_string(mine.ore_shipped_milli_t_day) +
               " for " + mine.id + " (was " +
               std::to_string(was_consumption) +
               ", ore extracted equals ore shipped plus tailings losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind172::DanglingNode: {
      Mine172& mine = candidate.mines[first.index];
      Link172& link = mine.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&mine](std::string* meter,
                                      const std::string& other) {
        if (mine.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node172(mine, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // weighbridge (degree one once attached).
          mine.nodes.push_back(make_node172(
              *meter, *meter, NodeKind172::Weighbridge, 0, 0,
              mine.ventilation_pressure_milli_kpa, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link172(&mine, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + mine.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind172::IsolatedNode: {
      Mine172& mine = candidate.mines[first.index];
      Node172& node = mine.nodes[first.sub_index];
      std::string target =
          detail::anchor_node172(mine, node.id);
      if (target.empty()) {
        for (const Node172* other : distinct_nodes172(mine))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id172(mine,
                                           "heal_meter");
        mine.nodes.push_back(make_node172(
            target, "Heal weighbridge", NodeKind172::Weighbridge, 0,
            0, mine.ventilation_pressure_milli_kpa, 1000000, 0));
      }
      const Link172 tie =
          detail::placeholder_connector_link172(mine, node.id,
                                           target);
      mine.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind172::HaulageJunction) {
        node.kind = NodeKind172::Weighbridge;
        detail::settle_node172(&node);
        rekind = ", node rekinded haulage_junction to weighbridge";
      }
      Node172* target_node =
          detail::mutable_node172(&mine, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind172::Weighbridge &&
          node_degree172(mine, target) > 1) {
        target_node->kind = NodeKind172::HaulageJunction;
        detail::settle_node172(target_node);
        rekind += ", target rekinded weighbridge to haulage_junction";
      }
      action = "authored placeholder connector_drift link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + mine.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind172::DisconnectedComponent: {
      Mine172& mine = candidate.mines[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors172(mine);
      const Link172 tie =
          detail::placeholder_connector_link172(mine, anchors[0],
                                           anchors[1]);
      mine.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node172* anchor =
            detail::mutable_node172(&mine, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind172::Weighbridge &&
            node_degree172(mine, anchors[a]) > 1) {
          anchor->kind = NodeKind172::HaulageJunction;
          detail::settle_node172(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded weighbridge to haulage_junction";
        }
      }
      action = "authored placeholder connector_drift link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               mine.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind172::LowGradeRisk:
    case DiagnosticKind172::GradeAnomalyRisk:
    case DiagnosticKind172::TemperatureConflict: {
      Mine172& mine = candidate.mines[first.index];
      Node172& node = mine.nodes[first.sub_index];
      const std::int64_t was_ore_grade =
          node.ore_grade_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node172(&node);
      if (node.kind == NodeKind172::ExtractionFace &&
          node.mineral != Mineral172::Barren) {
        if (mine.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = mine.temperature_milli_c;
        if (mine.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = mine.temperature_milli_c;
      }
      action =
          std::string("settled placeholder mineral "
                      "definition for node ") +
          node.id + " in " + mine.id +
          " (ore_grade_milli_permille " +
          std::to_string(
              node.ore_grade_milli_permille) +
          " was " + std::to_string(was_ore_grade) +
          ", temp window " +
          std::to_string(node.temp_min_milli_c) + ".." +
          std::to_string(node.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state172(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count172(candidate) >= diagnostics.size())
    return detail::err172(
        "HealNotReducing",
        std::string(diagnostic_kind_name172(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name172(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_extraction_simulation172() {
  return detail::err172(
      "RuntimeExtractionSimulationRefused",
      "authored_only=true:runtime_extraction_simulation=NOT_DONE");
}
inline std::string claim_haulage_simulation172() {
  return detail::err172(
      "HaulageSimulationRefused",
      "authored_only=true:haulage_simulation=NOT_DONE");
}
inline std::string claim_persistence172() {
  return detail::err172("PersistenceRefused",
                        "serialize172=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window172() {
  return detail::err172("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe172(const State172& state) {
  const Summary172 summary = summary172(state);
  return "Mining172 mines=" +
         std::to_string(summary.mine_count) + " distinct=" +
         std::to_string(summary.distinct_mine_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_ore_demand_milli_t=" +
         std::to_string(
             summary.total_daily_ore_demand_milli_t) +
         " mean_daily_ore_demand_milli_t=" +
         std::to_string(
             summary.mean_daily_ore_demand_milli_t) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " extraction_faces=" +
         std::to_string(summary.extraction_face_count) +
         " mean_extraction_stage_milli=" +
         std::to_string(summary.mean_extraction_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_extraction_simulation=NOT_DONE "
         "haulage_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe172 {
  bool drawn = false;
  std::string title;
  std::vector<MineRow172> mine_rows;
  std::vector<LinkRow172> link_rows;
  std::vector<NodeRow172> node_rows;
  std::vector<Diagnostic172> diagnostics;
  Summary172 summary;
  std::size_t mine_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_ore_demand_milli_t = 0;
  std::int64_t mean_daily_ore_demand_milli_t = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t extraction_face_count = 0;
  std::int64_t mean_extraction_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult172 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t connectivity_bars_shown = 0;
  std::size_t link_strips_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t mine_rows_shown = 0;
  std::size_t link_rows_shown = 0;
  std::size_t node_rows_shown = 0;
};

namespace detail {
inline void apply_edit172(State172* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text172(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_mine_id172(
    const State172& state, const std::string& base) {
  if (state.find_mine(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_mine(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note172(
    const MineEvaluation172& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateMineId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult172 render_section172(
    State172* state, Probe172* probe = nullptr) {
  SectionResult172 result;
  Probe172 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe172();
  if (state == nullptr) {
    result.error = detail::err172("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Mines / resource points (172)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Mines / resource points (172)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "encounter157/ecology165/fisheries171; authored_only, "
      "runtime extraction simulation NOT_DONE, "
      "haulage simulation NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##172"))
    detail::apply_edit172(
        state, load_demo172(state),
        "loaded authored demo (11 mine rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "extracted or hauled)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##172"))
    detail::apply_edit172(state, clear172(state),
                          "cleared to no mine "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##172")) {
    std::string healed;
    const std::string error = heal_first172(state, &healed);
    detail::apply_edit172(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Open Pit##172")) {
    const std::string id =
        detail::unique_mine_id172(*state, "open_pit");
    Mine172 mine = make_mine172(
        id, id, MineKind172::OpenPit, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    mine.nodes.push_back(make_node172(
        "shaft_head_node", "Shaft head", NodeKind172::ShaftHead,
        -12000000, 0, 10000, 5000000, 4000000));
    mine.nodes.push_back(make_node172(
        "crusher_node", "Crusher hub", NodeKind172::CrusherHub,
        0, 0, 10000, 6000000, 0));
    mine.nodes.push_back(make_node172(
        "extraction_face", "Extraction face", NodeKind172::ExtractionFace, 10000000, 0,
        350000, 3000000, -2500000));
    mine.nodes.push_back(make_node172(
        "stockpile_node", "Stockpile", NodeKind172::Stockpile, 0,
        6000000, 10000, 1000000, -500000, 2000000, 4000000));
    mine.links.push_back(make_link172(
        "source_main", "Shaft-head main drift", LinkKind172::MainDrift,
        Support172::Concrete, "shaft_head_node", "crusher_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    mine.links.push_back(make_link172(
        "face_haul", "Face haul", LinkKind172::LateralDrift,
        Support172::Concrete, "crusher_node", "extraction_face", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    mine.links.push_back(make_link172(
        "stockpile_tie", "Stockpile connector", LinkKind172::ConnectorDrift,
        Support172::TimberSet, "crusher_node", "stockpile_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit172(
        state, add_mine172(state, mine),
        "added open_pit mine " + id +
            " (shaft_head/crusher_hub/extraction_face/stockpile nodes, "
            "main_drift/lateral_drift/connector_drift links)");
  }

  const std::vector<MineRow172> mine_rows =
      mine_rows172(*state);
  const std::vector<LinkRow172> link_rows =
      link_rows172(*state);
  const std::vector<NodeRow172> node_rows =
      node_rows172(*state);
  const std::vector<Diagnostic172> diagnostics =
      diagnostics172(*state);
  const Summary172 summary = summary172(*state);
  probe->mine_rows = mine_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->mine_count = summary.mine_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_ore_demand_milli_t =
      summary.total_daily_ore_demand_milli_t;
  probe->mean_daily_ore_demand_milli_t =
      summary.mean_daily_ore_demand_milli_t;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->extraction_face_count = summary.extraction_face_count;
  probe->mean_extraction_stage_milli =
      summary.mean_extraction_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu mine definitions (%zu distinct, known "
      "total daily ore demand %lld milli t, mean "
      "daily ore demand %lld, total lease area "
      "%lld milli ha, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu mineral nodes, mean extraction stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu mine, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.mine_count, summary.distinct_mine_count,
      static_cast<long long>(
          summary.total_daily_ore_demand_milli_t),
      static_cast<long long>(
          summary.mean_daily_ore_demand_milli_t),
      static_cast<long long>(summary.total_lease_area_milli_ha),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_mine_count, summary.node_count,
      summary.extraction_face_count,
      static_cast<long long>(
          summary.mean_extraction_stage_milli),
      summary.link_count, state->capacity,
      summary.diagnostic_count, summary.mine_diag_count,
      summary.node_diag_count, summary.link_diag_count,
      summary.capacity_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Connectivity bars: connectivity permille per
  // authored mine row, demand ratio as a marker.
  // Withheld rows are grey and named, never shown
  // as a value.
  if (!state->mines.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->mines.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##mining172_connectivity", ImVec2(0.0f, canvas_h),
            true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float bar_x = origin.x + label_w;
      const float bar_w = std::max(
          80.0f,
          ImGui::GetContentRegionAvail().x - label_w - 500.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "mine (kind, lease area, "
                    "annual inflow)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "connectivity permille (marker: demand "
                    "ratio)");
      const ImU32 mine_kind_colors[8] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 190, 80, 255),
          IM_COL32(120, 200, 120, 255), IM_COL32(90, 180, 170, 255),
          IM_COL32(70, 170, 90, 255),   IM_COL32(170, 120, 220, 255),
          IM_COL32(80, 150, 230, 255),  IM_COL32(220, 220, 150, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->mines.size(); ++i) {
        const Mine172& mine = state->mines[i];
        const bool duplicate = !seen.insert(mine.id).second;
        const MineEvaluation172 evaluation =
            evaluate_mine172(*state, mine.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, inflow %lld)",
            mine.id.c_str(),
            mine_kind_name172(mine.kind),
            static_cast<long long>(
                mine.lease_area_milli_ha),
            static_cast<long long>(
                mine.annual_inflow_milli_cm));
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 bar_min(bar_x, y + 4.0f);
        const ImVec2 bar_max(bar_x + bar_w, y + strip_h - 6.0f);
        draw->AddRectFilled(bar_min, bar_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld) {
          const float fraction =
              static_cast<float>(evaluation.connectivity_permille) /
              1000.0f;
          const int color_index =
              static_cast<int>(mine.kind);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * std::min(fraction, 1.0f),
                     bar_max.y),
              mine_kind_colors[color_index]);
          const float ratio_fraction = std::min(
              1.0f, static_cast<float>(
                        evaluation.demand_ratio_permille) /
                        1000.0f);
          const float ratio_x = bar_x + bar_w * ratio_fraction;
          draw->AddLine(ImVec2(ratio_x, bar_min.y),
                        ImVec2(ratio_x, bar_max.y),
                        IM_COL32(250, 210, 90, 255), 2.0f);
        }
        draw->AddRect(bar_min, bar_max, IM_COL32(20, 22, 28, 255),
                      0.0f, 0, 1.0f);
        std::string note_text;
        if (duplicate || evaluation.withheld) {
          note_text =
              detail::withheld_note172(evaluation, duplicate);
        } else {
          note_text =
              std::to_string(evaluation.connectivity_permille) +
              " permille, demand ratio " +
              std::to_string(evaluation.demand_ratio_permille) +
              ", health " +
              std::to_string(evaluation.health_permille) + ", " +
              std::to_string(evaluation.link_count) +
              " links, " +
              std::to_string(evaluation.component_count) +
              " component, " +
              std::to_string(evaluation.extraction_face_count) +
              " mineral nodes, mean extraction stage " +
              std::to_string(
                  evaluation.mean_extraction_stage_milli);
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s", note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.connectivity_bars_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Connectivity bars: authored rows only; withheld "
        "mines are grey and named, nothing is extracted.");
  }

  // Link strips: one block per distinct link,
  // width by length, coloured by kind. Withheld
  // mines are grey and named.
  if (!state->mines.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->mines.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##mining172_links", ImVec2(0.0f, canvas_h), true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float node_x = origin.x + label_w;
      const float node_w = std::max(
          80.0f,
          ImGui::GetContentRegionAvail().x - label_w - 500.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "mine (nodes, links, components)");
      draw->AddText(ImVec2(node_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "link blocks by kind, width = length");
      const ImU32 kind_colors[6] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 210, 90, 255),
          IM_COL32(90, 180, 230, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->mines.size(); ++i) {
        const Mine172& mine = state->mines[i];
        const bool duplicate = !seen.insert(mine.id).second;
        const MineEvaluation172 evaluation =
            evaluate_mine172(*state, mine.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu nodes, %zu links, %zu components)",
            mine.id.c_str(), evaluation.node_count,
            evaluation.link_count, evaluation.component_count);
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 node_min(node_x, y + 4.0f);
        const ImVec2 node_max(node_x + node_w, y + strip_h - 6.0f);
        draw->AddRectFilled(node_min, node_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld &&
            evaluation.total_length_milli_km > 0) {
          float cursor = node_x;
          for (const Link172* link :
               distinct_links172(mine)) {
            const float block_w =
                node_w *
                static_cast<float>(link->length_milli_km) /
                static_cast<float>(
                    evaluation.total_length_milli_km);
            const int color_index =
                static_cast<int>(link->kind);
            draw->AddRectFilled(
                ImVec2(cursor, node_min.y),
                ImVec2(cursor + block_w, node_max.y),
                kind_colors[color_index]);
            draw->AddRect(ImVec2(cursor, node_min.y),
                          ImVec2(cursor + block_w, node_max.y),
                          IM_COL32(20, 22, 28, 255), 0.0f, 0, 1.0f);
            if (block_w > 44.0f)
              draw->AddText(ImVec2(cursor + 3.0f, y + 7.0f),
                            IM_COL32(20, 22, 28, 255),
                            link->id.c_str());
            cursor += block_w;
          }
        }
        draw->AddRect(node_min, node_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0, 1.0f);
        std::string note_text;
        if (duplicate || evaluation.withheld) {
          note_text =
              detail::withheld_note172(evaluation, duplicate);
        } else {
          note_text = std::to_string(evaluation.link_count) +
                      " links, total length " +
                      std::to_string(
                          evaluation.total_length_milli_km) +
                      " milli km";
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s", note_text.c_str());
        draw->AddText(ImVec2(node_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.link_strips_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Link strips: authored links only "
        "(main_drift orange, lateral_drift yellow, "
        "connector_drift blue, vent_link grey, "
        "conveyor_link purple, spur_drift red); "
        "withheld mines are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic172& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!mine_rows.empty() &&
      ImGui::BeginTable("##mining172_mines_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Mine",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Kind",
                            ImGuiTableColumnFlags_WidthFixed,
                            130.0f);
    ImGui::TableSetupColumn("Area / annual inflow",
                            ImGuiTableColumnFlags_WidthFixed,
                            240.0f);
    ImGui::TableSetupColumn("Daily ore demand",
                            ImGuiTableColumnFlags_WidthFixed,
                            210.0f);
    ImGui::TableSetupColumn("Connectivity",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Nodes / links",
                            ImGuiTableColumnFlags_WidthFixed,
                            150.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const MineRow172& row : mine_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.mine_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.kind.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld milli ha, %lld milli cm",
                  static_cast<long long>(
                      row.lease_area_milli_ha),
                  static_cast<long long>(
                      row.annual_inflow_milli_cm));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli t",
          static_cast<long long>(
              row.daily_ore_demand_milli_t));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text172(row.status);
      ++result.mine_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##mining172_links_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Mine",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Link",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Kind / support",
                            ImGuiTableColumnFlags_WidthFixed,
                            200.0f);
    ImGui::TableSetupColumn("From -> to",
                            ImGuiTableColumnFlags_WidthFixed,
                            260.0f);
    ImGui::TableSetupColumn("Length",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Support rating / ore flow",
                            ImGuiTableColumnFlags_WidthFixed,
                            230.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LinkRow172& row : link_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.mine_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.link_id.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%s / %s", row.kind.c_str(),
                  row.support.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%s -> %s", row.from_node.c_str(),
                  row.to_node.c_str());
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld milli km",
                  static_cast<long long>(row.length_milli_km));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text(
          "%lld milli kPa / %lld milli t/day",
          static_cast<long long>(row.support_rating_milli_kpa),
          static_cast<long long>(row.ore_flow_milli_t_day));
      ImGui::TableSetColumnIndex(6);
      detail::status_text172(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Extraction-face table: authored mineral definitions
  // (mineral, extraction stage, ore grade, extraction /
  // ventilation need, temperature window) per mineral
  // node; barren nodes are in the node rows.
  {
    std::size_t mineral_rows = 0;
    for (const NodeRow172& row : node_rows)
      if (row.kind == "extraction_face") ++mineral_rows;
    if (mineral_rows > 0 &&
        ImGui::BeginTable("##mining172_extraction_faces_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Mine",
                              ImGuiTableColumnFlags_WidthFixed,
                              190.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("Mineral",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / ore grade",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Extraction / ventilation need",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Temp window",
                              ImGuiTableColumnFlags_WidthFixed,
                              200.0f);
      ImGui::TableSetupColumn("Kind",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Status",
                              ImGuiTableColumnFlags_WidthStretch);
      ImGui::TableHeadersRow();
      for (const NodeRow172& row : node_rows) {
        if (row.kind != "extraction_face") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.mine_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.mineral.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.extraction_stage_milli),
            static_cast<long long>(
                row.ore_grade_milli_permille));
        ImGui::TableSetColumnIndex(4);
        ImGui::Text(
            "%lld milli t/day, %lld milli h/day",
            static_cast<long long>(
                row.extraction_need_milli_t_day),
            static_cast<long long>(
                row.ventilation_need_milli_hours_day));
        ImGui::TableSetColumnIndex(5);
        ImGui::Text(
            "%lld..%lld milli C",
            static_cast<long long>(row.temp_min_milli_c),
            static_cast<long long>(row.temp_max_milli_c));
        ImGui::TableSetColumnIndex(6);
        ImGui::TextUnformatted(row.kind.c_str());
        ImGui::TableSetColumnIndex(7);
        detail::status_text172(row.status);
        ++result.node_rows_shown;
        ++result.rows_shown;
      }
      ImGui::EndTable();
    }
  }

  if (!state->last_error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.45f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", state->last_error.c_str());
    ImGui::PopStyleColor();
  } else if (!state->last_status.empty()) {
    ImGui::PushStyleColor(
        ImGuiCol_Text,
        ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::TextWrapped("%s", state->last_status.c_str());
    ImGui::PopStyleColor();
  }
  probe->footer = describe172(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::mining172
