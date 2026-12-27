#pragma once

// Shuttleforge editor, 173rd cut B group
// (2026-12-27): editor logistics / warehouse
// upgrade (warehouse definitions, node table with
// authored cargo definitions, transport-line
// link table and connectivity diagnostics
// data layer), mounted as a section of the
// existing Ecology panel (panels79 draw_ecology
// over ecology65, below the ecology65 species
// rows / distribution zones / zone map, the
// encounter157 section, the ecology165 biome
// definition section, the fisheries171
// site section and the mining172 section),
// not a new panel: warehouses store and move
// what the ecology / agriculture / fisheries /
// mining sections author, so the warehouse
// definitions live beside them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a warehouse; no node table, no cargo
// definition, no transport-line link and no
// goods balance exists in the editor):
//   - warehouse definitions: id / name / kind
//     (regional_hub, cross_dock, depot,
//     bulk_silo, hazmat, automated, bonded
//     or cold_chain) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- floor pressure in
//     milli kPa [100, 1000000], site area
//     in milli m2 [1, 400000000000],
//     refrigeration load in milli kW [0, 300000],
//     daily dispatch demand and authored daily throughput
//     capacity in milli t [0, 2000000000000],
//     goods inbound / goods outbound /
//     handling losses in milli t per day
//     [0, 2000000000000], automation share
//     in milli permille [0, 1000000] and ambient
//     temperature in milli deg C [-10000,
//     60000]. A parameter outside its legal
//     domain is a ParameterOutOfRange
//     diagnostic, never clamped silently; an
//     edit that would author one is refused by
//     name. The warehouse kind must also agree with
//     the numbers that define it (each kind
//     states a legal site-area / refrigeration_load
//     / automation-share / floor-pressure /
//     temperature window, see
//     warehouse_kind_range173: a cold_chain
//     warehouse authors ambient at most 5 deg C
//     and at least 60 kW refrigeration load, a
//     depot at least ten percent automation
//     share, a regional_hub floor pressure at
//     least 110 kPa), else
//     WarehouseKindConflict. Authored goods must
//     conserve exactly: goods inbound equals
//     goods outbound plus handling losses, else
//     InventoryImbalance; authored daily dispatch
//     demand over the authored daily throughput
//     capacity is CapacityExceeded;
//   - a node table per warehouse: node id, name,
//     kind (sort_hub / charge_bay / cold_room /
//     bulk_bay / hazmat_cell / dock /
//     pick_face / storage_rack), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], shelf_life_share
//     in milli permille [100, 1000000], flow
//     capacity in milli t/day [0, 1000000000],
//     signed net goods flow in milli t/day
//     [-1000000000, 1000000000] (positive =
//     dock supply or storage_rack release,
//     negative = pick_face draw or storage_rack
//     filling), stored stock and storage capacity
//     in milli t [0, 1000000000000], and an
//     authored cargo definition: cargo (empty /
//     general / high_value / perishable / frozen / hazmat
//     / bulk_liquid / oversize), turnover stage in
//     milli stages [0, 5000] (1000 received, 2000
//     putaway, 3000 stored, 4000 picking, 5000
//     dispatched), turnover need in milli
//     t/day [0, 20000], cold-chain need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a storage_rack authors a
//     non-empty cargo (with stage at least 1000
//     and positive turnover / cold-chain need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. A cargo
//     node whose shelf_life_share is below twenty
//     milli permille per milli t/day of turnover
//     need is SpoilageRisk; stored stock above
//     900 permille of storage capacity
//     (high_value cargo and automated warehouses
//     exempt) is OverstockRisk; an inverted temperature
//     window, or warehouse ambient temperature
//     outside the cargo window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a charge_bay with degree
//     above one or a sort_hub with degree below
//     two is TopologyConflict. Net goods flow must
//     agree with the node kind (a dock
//     never authors negative net goods flow, a
//     pick_face never positive, sort_hub /
//     charge_bay / cold_room / bulk_bay /
//     hazmat_cell author exactly zero, a
//     storage_rack may fill or release), else
//     TopologyConflict; net goods flow beyond the
//     authored line capacity is
//     CapacityExceeded. Only a storage_rack may
//     author stored stock or storage capacity,
//     stored stock over storage capacity is
//     CapacityExceeded, and a storage_rack flowing
//     with no storage capacity is
//     TopologyConflict;
//   - a transport-line link table per warehouse:
//     link id, name, kind (trunk_line /
//     feeder_line / connector_line / cold_chain_line /
//     bulk_transfer_line / spur_line), vehicle
//     (road_truck / conveyor_belt / forklift_lane /
//     rail_track / agv_lane / pipeline), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], checkpoint count in
//     milli checkpoints [1000, 20000], line section
//     in milli m2 [1000, 200000], surface rating
//     in milli kPa [0, 1000000], handling_loss share
//     in milli permille [0, 200000], flow and
//     line capacity in milli t/day
//     [0, 1000000000] and authored handling_loss in
//     milli t/day [0, 1000000000]. A from / to
//     naming no node in the warehouse is
//     DanglingNode; duplicate link ids and
//     duplicate link signatures (same
//     unordered nodes, kind, vehicle and
//     parameters) are named; kind / vehicle /
//     warehouse-kind contradictions (a feeder_line
//     outside a cross_dock / depot / bulk_silo
//     / bonded warehouse, an agv_lane vehicle outside
//     an automated / depot / bulk_silo warehouse
//     or a non-agv-lane vehicle inside an automated,
//     a hazmat link rated over 30000 or a
//     cold_chain link over 10000 milli kPa, a
//     automated handling_loss share over 40000 milli
//     permille, a fractional checkpoint count, a
//     self-loop, a surface rating under the
//     warehouse floor pressure, a cold_chain_line
//     touching no cold_room node, a bulk_transfer_line
//     touching no bulk_bay or hazmat_cell node)
//     are TopologyConflict; authored handling_loss
//     that disagrees with flow times handling_loss
//     share beyond ten percent plus 1000 milli
//     t/day is LossConflict; a link goods flow
//     over its authored line capacity is
//     CapacityExceeded; a warehouse whose touched
//     nodes split into more than one connected
//     component is DisconnectedComponent (one
//     diagnostic per warehouse);
//   - pure-function warehouse summary: node and
//     link totals, component count,
//     dock / pick_face / storage_rack node
//     counts, total signed net goods flow, total
//     stored stock and storage capacity, storage
//     fill in permille, mean turnover stage and
//     mean cold-chain need over cargo nodes, total
//     stock turnover need, total link length,
//     mean surface rating, total link goods flow
//     and line capacity, goods balance residual,
//     demand ratio in permille (daily dispatch
//     demand over authored daily throughput
//     capacity), distinct node-kind /
//     link-kind / vehicle counts and a
//     connectivity index in permille (link
//     richness plus node-kind, link-kind and
//     vehicle breadth, capped, divided by the
//     component count), plus a health figure
//     (connectivity minus half the demand ratio,
//     capped), withheld by name under a
//     diagnostic that makes the figure
//     untrustworthy, never guessed. An empty
//     name does not withhold a figure. This is
//     authored-data arithmetic, not a transport or
//     inventory simulation;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / shop158 /
//     craft159 / loot160 / buff161 / weather162
//     / vehicle163 / building164 / ecology165 /
//     water166 / road167 / power168 paradigm),
//     16 kinds: duplicate warehouse id, empty warehouse
//     name, parameter out of range, warehouse-kind
//     conflict, duplicate node id, duplicate
//     link, topology conflict, handling_loss
//     conflict, inventory imbalance, dangling node,
//     isolated node, disconnected component,
//     authored capacity exceeded (warehouse rows,
//     nodes per warehouse, links per warehouse, total
//     length per warehouse, link goods flow, daily
//     dispatch demand, node net goods flow,
//     stored stock),
//     spoilage risk, overstock and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed line;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize173).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; warehouse kind and
//     every warehouse parameter are authored
//     atomically, a node kind, cargo definition
//     and parameters are authored atomically and
//     a link kind, vehicle, nodes and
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
// Honest limits: runtime transport simulation
// NOT_DONE (nothing here moves a cargo, advances
// a turnover stage or touches a solver),
// inventory simulation NOT_DONE (no goods
// moves over time, no storage_rack fills or
// releases, no shelf_life_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize173 is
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

namespace wf::editor::logistics173 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeTransportSimulationDone = false;
inline constexpr bool kInventorySimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredLogisticsOnly = true;
inline constexpr std::size_t kAppPanelCount173 = 68;
inline constexpr std::size_t kI18nEntryCount173 = 114;
inline constexpr std::size_t kCjkMergeCount173 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxWarehouses173 = 256;
inline constexpr std::size_t kMaxNodesPerWarehouse173 = 1024;
inline constexpr std::size_t kMaxLinksPerWarehouse173 = 2048;
inline constexpr std::size_t kMaxIdLength173 = 64;
inline constexpr std::size_t kMaxNodeIdLength173 = 48;
inline constexpr std::size_t kMaxNameLength173 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinFloorPressureMilliKpa173 = 100;
inline constexpr std::int64_t kMaxFloorPressureMilliKpa173 =
    1000000;
inline constexpr std::int64_t kMaxSiteAreaMilliM2173 =
    400000000000LL;
inline constexpr std::int64_t kMaxRefrigerationLoadMilliKw173 = 300000;
inline constexpr std::int64_t kMaxDailyGoodsMilliT173 =
    2000000000000LL;
inline constexpr std::int64_t kMaxGoodsMilliTDay173 =
    2000000000000LL;
inline constexpr std::int64_t kMaxAutomationShareMilliPermille173 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC173 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC173 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM173 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliTDay173 =
    1000000000;
inline constexpr std::int64_t kMaxNetGoodsFlowMilliTDay173 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm173 = 10000000;
inline constexpr std::int64_t kMinCheckpointCountMilli173 = 1000;
inline constexpr std::int64_t kMaxCheckpointCountMilli173 = 20000;
inline constexpr std::int64_t kMinLaneSectionMilliM2173 = 1000;
inline constexpr std::int64_t kMaxLaneSectionMilliM2173 = 200000;
inline constexpr std::int64_t kMaxSurfaceRatingMilliKpa173 =
    1000000;
inline constexpr std::int64_t kMaxLossShareMilliPermille173 = 200000;
inline constexpr std::int64_t kMaxLinkHaulMilliTDay173 =
    1000000000;
inline constexpr std::int64_t kMaxHandlingLossMilliTDay173 = 1000000000;
inline constexpr std::int64_t
    kMaxStoredStockMilliT173 = 1000000000000LL;
inline constexpr std::int64_t kMaxHazmatSurfaceRatingMilliKpa173 = 30000;
inline constexpr std::int64_t kMaxColdChainSurfaceRatingMilliKpa173 =
    10000;
inline constexpr std::int64_t kMaxAutomatedLossShareMilliPermille173 =
    40000;
inline constexpr std::int64_t kMinShelfLifeShareMilliPermille173 = 100;
inline constexpr std::int64_t kMaxShelfLifeShareMilliPermille173 =
    1000000;
inline constexpr std::int64_t kMaxTurnoverStageMilli173 = 5000;
inline constexpr std::int64_t kMaxTurnoverNeedMilliTDay173 = 20000;
inline constexpr std::int64_t kMaxColdChainNeedMilliHoursDay173 = 24000;
// Low-grade threshold: shelf-life share (milli
// permille) below this factor times the cargo
// turnover need (milli t/day) is SpoilageRisk.
inline constexpr std::int64_t kSpoilagePerTurnoverNeed173 = 20;
inline constexpr std::int64_t
    kOverstockStoragePermille173 = 900;

enum class WarehouseKind173 {
  RegionalHub,
  CrossDock,
  Depot,
  BulkSilo,
  Hazmat,
  Automated,
  Bonded,
  ColdChain,
};

inline const char* warehouse_kind_name173(WarehouseKind173 warehouse_kind) {
  switch (warehouse_kind) {
    case WarehouseKind173::RegionalHub: return "regional_hub";
    case WarehouseKind173::CrossDock: return "cross_dock";
    case WarehouseKind173::Depot: return "depot";
    case WarehouseKind173::BulkSilo: return "bulk_silo";
    case WarehouseKind173::Hazmat: return "hazmat";
    case WarehouseKind173::Automated: return "automated";
    case WarehouseKind173::Bonded: return "bonded";
    case WarehouseKind173::ColdChain: return "cold_chain";
  }
  return "regional_hub";
}

// Window that defines a warehouse_kind. A warehouse
// authored outside its window is a
// WarehouseKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct WarehouseKindRange173 {
  std::int64_t area_lo;
  std::int64_t area_hi;
  std::int64_t refrigeration_load_lo;
  std::int64_t refrigeration_load_hi;
  std::int64_t automation_lo;
  std::int64_t automation_hi;
  std::int64_t pressure_lo;
  std::int64_t pressure_hi;
  std::int64_t temperature_lo;
  std::int64_t temperature_hi;
};

inline WarehouseKindRange173 warehouse_kind_range173(
    WarehouseKind173 warehouse_kind) {
  switch (warehouse_kind) {
    case WarehouseKind173::RegionalHub:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case WarehouseKind173::CrossDock:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case WarehouseKind173::Depot:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case WarehouseKind173::BulkSilo:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case WarehouseKind173::Hazmat:
      return {1, 100000000, 30000, 150000, 0, 1000000, 100,
              30000, -10000, 50000};
    case WarehouseKind173::Automated:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case WarehouseKind173::Bonded:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case WarehouseKind173::ColdChain:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind173 {
  SortHub,
  ChargeBay,
  ColdRoom,
  BulkBay,
  HazmatCell,
  Dock,
  PickFace,
  StorageRack,
};

inline const char* node_kind_name173(NodeKind173 kind) {
  switch (kind) {
    case NodeKind173::SortHub: return "sort_hub";
    case NodeKind173::ChargeBay: return "charge_bay";
    case NodeKind173::ColdRoom:
      return "cold_room";
    case NodeKind173::BulkBay: return "bulk_bay";
    case NodeKind173::HazmatCell: return "hazmat_cell";
    case NodeKind173::Dock: return "dock";
    case NodeKind173::PickFace: return "pick_face";
    case NodeKind173::StorageRack: return "storage_rack";
  }
  return "sort_hub";
}

enum class LinkKind173 {
  TrunkLine,
  FeederLine,
  ConnectorLine,
  ColdChainLine,
  BulkTransferLine,
  SpurLine,
};

inline const char* link_kind_name173(LinkKind173 kind) {
  switch (kind) {
    case LinkKind173::TrunkLine: return "trunk_line";
    case LinkKind173::FeederLine: return "feeder_line";
    case LinkKind173::ConnectorLine: return "connector_line";
    case LinkKind173::ColdChainLine:
      return "cold_chain_line";
    case LinkKind173::BulkTransferLine:
      return "bulk_transfer_line";
    case LinkKind173::SpurLine: return "spur_line";
  }
  return "trunk_line";
}

enum class Vehicle173 {
  RoadTruck,
  ConveyorBelt,
  ForkliftLane,
  RailTrack,
  AgvLane,
  Pipeline,
};

inline const char* vehicle_name173(Vehicle173 vehicle) {
  switch (vehicle) {
    case Vehicle173::RoadTruck: return "road_truck";
    case Vehicle173::ConveyorBelt: return "conveyor_belt";
    case Vehicle173::ForkliftLane: return "forklift_lane";
    case Vehicle173::RailTrack: return "rail_track";
    case Vehicle173::AgvLane: return "agv_lane";
    case Vehicle173::Pipeline: return "pipeline";
  }
  return "road_truck";
}

enum class Cargo173 {
  Empty,
  General,
  HighValue,
  Perishable,
  Frozen,
  HazmatCargo,
  BulkLiquid,
  Oversize,
};

inline const char* cargo_name173(Cargo173 cargo) {
  switch (cargo) {
    case Cargo173::Empty: return "empty";
    case Cargo173::General: return "general";
    case Cargo173::HighValue: return "high_value";
    case Cargo173::Perishable: return "perishable";
    case Cargo173::Frozen: return "frozen";
    case Cargo173::HazmatCargo: return "hazmat";
    case Cargo173::BulkLiquid: return "bulk_liquid";
    case Cargo173::Oversize: return "oversize";
  }
  return "empty";
}

enum class DiagnosticKind173 {
  DuplicateWarehouseId,
  EmptyWarehouseName,
  ParameterOutOfRange,
  WarehouseKindConflict,
  DuplicateNodeId,
  DuplicateLink,
  TopologyConflict,
  LossConflict,
  InventoryImbalance,
  DanglingNode,
  IsolatedNode,
  DisconnectedComponent,
  CapacityExceeded,
  SpoilageRisk,
  OverstockRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name173(
    DiagnosticKind173 kind) {
  switch (kind) {
    case DiagnosticKind173::DuplicateWarehouseId:
      return "DuplicateWarehouseId";
    case DiagnosticKind173::EmptyWarehouseName:
      return "EmptyWarehouseName";
    case DiagnosticKind173::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind173::WarehouseKindConflict:
      return "WarehouseKindConflict";
    case DiagnosticKind173::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind173::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind173::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind173::LossConflict:
      return "LossConflict";
    case DiagnosticKind173::InventoryImbalance:
      return "InventoryImbalance";
    case DiagnosticKind173::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind173::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind173::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind173::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind173::SpoilageRisk:
      return "SpoilageRisk";
    case DiagnosticKind173::OverstockRisk:
      return "OverstockRisk";
    case DiagnosticKind173::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err173(const char* name,
                          const std::string& detail) {
  return std::string("Logistics173") + name + ":" + detail;
}
inline bool valid_id173(const std::string& id,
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
inline bool blank173(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free173(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp173(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node173 {
  std::string id;
  std::string name;
  NodeKind173 kind = NodeKind173::SortHub;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t shelf_life_share_milli_permille = 10000;
  std::int64_t line_capacity_milli_t_day = 2000000;
  // Signed net goods flow: positive dock
  // supply or storage_rack release, negative cargo
  // uptake or storage_rack filling, zero for
  // passive node kinds.
  std::int64_t net_goods_flow_milli_t_day = 0;
  // StorageRack only: stored goods never above
  // storage_rack capacity (CapacityExceeded).
  std::int64_t stored_stock_milli_t = 0;
  std::int64_t storage_capacity_milli_t = 0;
  // Authored cargo definition. Only a storage_rack
  // authors a non-empty cargo; every other node
  // authors empty with zero stage and needs.
  Cargo173 cargo = Cargo173::Empty;
  std::int64_t turnover_stage_milli = 0;
  std::int64_t turnover_need_milli_t_day = 0;
  std::int64_t cold_chain_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node173& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           shelf_life_share_milli_permille == o.shelf_life_share_milli_permille &&
           line_capacity_milli_t_day ==
               o.line_capacity_milli_t_day &&
           net_goods_flow_milli_t_day == o.net_goods_flow_milli_t_day &&
           stored_stock_milli_t ==
               o.stored_stock_milli_t &&
           storage_capacity_milli_t ==
               o.storage_capacity_milli_t &&
           cargo == o.cargo &&
           turnover_stage_milli == o.turnover_stage_milli &&
           turnover_need_milli_t_day ==
               o.turnover_need_milli_t_day &&
           cold_chain_need_milli_hours_day ==
               o.cold_chain_need_milli_hours_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link173 {
  std::string id;
  std::string name;
  LinkKind173 kind = LinkKind173::TrunkLine;
  Vehicle173 vehicle = Vehicle173::RoadTruck;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t checkpoint_count_milli = 2000;
  std::int64_t lane_section_milli_m2 = 70000;
  std::int64_t surface_rating_milli_kpa = 35000;
  std::int64_t loss_share_milli_permille = 20000;
  std::int64_t goods_flow_milli_t_day = 1000000;
  std::int64_t line_capacity_milli_t_day = 2000000;
  std::int64_t handling_loss_milli_t_day = 20000;
  bool operator==(const Link173& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           vehicle == o.vehicle && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           checkpoint_count_milli == o.checkpoint_count_milli &&
           lane_section_milli_m2 == o.lane_section_milli_m2 &&
           surface_rating_milli_kpa == o.surface_rating_milli_kpa &&
           loss_share_milli_permille == o.loss_share_milli_permille &&
           goods_flow_milli_t_day == o.goods_flow_milli_t_day &&
           line_capacity_milli_t_day ==
               o.line_capacity_milli_t_day &&
           handling_loss_milli_t_day == o.handling_loss_milli_t_day;
  }
};

struct Warehouse173 {
  std::string id;
  std::string name;
  WarehouseKind173 kind = WarehouseKind173::CrossDock;
  std::int64_t floor_pressure_milli_kpa = 10000;
  std::int64_t site_area_milli_m2 = 5000000;
  std::int64_t refrigeration_load_milli_kw = 50000;
  std::int64_t daily_dispatch_demand_milli_t = 60000000;
  // Authored daily capacity, milli t per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_throughput_capacity_milli_t = 120000000;
  std::int64_t goods_inbound_milli_t_day = 70000000;
  std::int64_t goods_outbound_milli_t_day = 60000000;
  std::int64_t handling_losses_milli_t_day = 10000000;
  std::int64_t automation_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node173> nodes;
  std::vector<Link173> links;
  const Node173* find_node(const std::string& node_id) const {
    for (const Node173& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link173* find_link(
      const std::string& link_id) const {
    for (const Link173& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Warehouse173& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           floor_pressure_milli_kpa == o.floor_pressure_milli_kpa &&
           site_area_milli_m2 == o.site_area_milli_m2 &&
           refrigeration_load_milli_kw == o.refrigeration_load_milli_kw &&
           daily_dispatch_demand_milli_t ==
               o.daily_dispatch_demand_milli_t &&
           daily_throughput_capacity_milli_t ==
               o.daily_throughput_capacity_milli_t &&
           goods_inbound_milli_t_day ==
               o.goods_inbound_milli_t_day &&
           goods_outbound_milli_t_day ==
               o.goods_outbound_milli_t_day &&
           handling_losses_milli_t_day ==
               o.handling_losses_milli_t_day &&
           automation_share_milli_permille ==
               o.automation_share_milli_permille &&
           temperature_milli_c == o.temperature_milli_c &&
           nodes == o.nodes && links == o.links;
  }
};

struct State173 {
  std::size_t capacity = 64;  // authored warehouse rows
  // Authored node / link bounds per warehouse.
  std::size_t max_nodes_per_warehouse = 128;
  std::size_t max_links_per_warehouse = 256;
  // Authored total-length bound per warehouse, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_warehouse = 100000000;
  std::vector<Warehouse173> warehouses;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateWarehouseId diagnostic, never used.
  const Warehouse173* find_warehouse(const std::string& id) const {
    for (const Warehouse173& warehouse : warehouses)
      if (warehouse.id == id) return &warehouse;
    return nullptr;
  }
  bool operator==(const State173& o) const {
    return capacity == o.capacity &&
           max_nodes_per_warehouse == o.max_nodes_per_warehouse &&
           max_links_per_warehouse ==
               o.max_links_per_warehouse &&
           max_total_length_per_warehouse ==
               o.max_total_length_per_warehouse &&
           warehouses == o.warehouses &&
           authored_only == o.authored_only;
  }
};

inline State173 make_default_state173() { return State173(); }

inline Node173 make_node173(
    const std::string& id, const std::string& name,
    NodeKind173 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t shelf_life_share_milli_permille,
    std::int64_t line_capacity_milli_t_day,
    std::int64_t net_goods_flow_milli_t_day,
    std::int64_t stored_stock_milli_t = 0,
    std::int64_t storage_capacity_milli_t = 0) {
  Node173 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.shelf_life_share_milli_permille = shelf_life_share_milli_permille;
  node.line_capacity_milli_t_day = line_capacity_milli_t_day;
  node.net_goods_flow_milli_t_day = net_goods_flow_milli_t_day;
  node.stored_stock_milli_t = stored_stock_milli_t;
  node.storage_capacity_milli_t = storage_capacity_milli_t;
  if (kind == NodeKind173::StorageRack) {
    // Convenience cargo definition for a cargo
    // node; set_node173 authors it atomically
    // when a different cargo is wanted.
    node.cargo = Cargo173::General;
    node.turnover_stage_milli = 3000;
    node.turnover_need_milli_t_day = 5000;
    node.cold_chain_need_milli_hours_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link173 make_link173(
    const std::string& id, const std::string& name,
    LinkKind173 kind, Vehicle173 vehicle,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t checkpoint_count_milli, std::int64_t lane_section_milli_m2,
    std::int64_t surface_rating_milli_kpa,
    std::int64_t loss_share_milli_permille,
    std::int64_t goods_flow_milli_t_day,
    std::int64_t line_capacity_milli_t_day,
    std::int64_t handling_loss_milli_t_day) {
  Link173 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.vehicle = vehicle;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.checkpoint_count_milli = checkpoint_count_milli;
  link.lane_section_milli_m2 = lane_section_milli_m2;
  link.surface_rating_milli_kpa = surface_rating_milli_kpa;
  link.loss_share_milli_permille = loss_share_milli_permille;
  link.goods_flow_milli_t_day = goods_flow_milli_t_day;
  link.line_capacity_milli_t_day = line_capacity_milli_t_day;
  link.handling_loss_milli_t_day = handling_loss_milli_t_day;
  return link;
}

inline Warehouse173 make_warehouse173(
    const std::string& id, const std::string& name,
    WarehouseKind173 kind, std::int64_t floor_pressure_milli_kpa,
    std::int64_t site_area_milli_m2,
    std::int64_t refrigeration_load_milli_kw,
    std::int64_t daily_dispatch_demand_milli_t,
    std::int64_t daily_throughput_capacity_milli_t,
    std::int64_t goods_inbound_milli_t_day,
    std::int64_t goods_outbound_milli_t_day,
    std::int64_t handling_losses_milli_t_day,
    std::int64_t automation_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Warehouse173 warehouse;
  warehouse.id = id;
  warehouse.name = name;
  warehouse.kind = kind;
  warehouse.floor_pressure_milli_kpa = floor_pressure_milli_kpa;
  warehouse.site_area_milli_m2 = site_area_milli_m2;
  warehouse.refrigeration_load_milli_kw = refrigeration_load_milli_kw;
  warehouse.daily_dispatch_demand_milli_t =
      daily_dispatch_demand_milli_t;
  warehouse.daily_throughput_capacity_milli_t =
      daily_throughput_capacity_milli_t;
  warehouse.goods_inbound_milli_t_day = goods_inbound_milli_t_day;
  warehouse.goods_outbound_milli_t_day = goods_outbound_milli_t_day;
  warehouse.handling_losses_milli_t_day =
      handling_losses_milli_t_day;
  warehouse.automation_share_milli_permille =
      automation_share_milli_permille;
  warehouse.temperature_milli_c = temperature_milli_c;
  return warehouse;
}

// ---- Pure-function data layer ----------------------
// Pure functions of the authored rows. Distinct
// nodes / links are first rows per id;
// duplicate rows never contribute.
inline std::vector<const Node173*> distinct_nodes173(
    const Warehouse173& warehouse) {
  std::vector<const Node173*> out;
  std::set<std::string> seen;
  for (const Node173& node : warehouse.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link173*> distinct_links173(
    const Warehouse173& warehouse) {
  std::vector<const Link173*> out;
  std::set<std::string> seen;
  for (const Link173& link : warehouse.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree173(const Warehouse173& warehouse,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node173* node : distinct_nodes173(warehouse))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link173* link :
       distinct_links173(warehouse)) {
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
inline std::size_t component_count173(
    const Warehouse173& warehouse) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node173* node : distinct_nodes173(warehouse))
    node_ids.insert(node->id);
  for (const Link173* link :
       distinct_links173(warehouse)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::set<std::string> viwarehoused;
  std::size_t components = 0;
  for (const auto& entry : adjacency) {
    if (!viwarehoused.insert(entry.first).second) continue;
    ++components;
    std::vector<std::string> stack;
    stack.push_back(entry.first);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      for (const std::string& next : adjacency[at])
        if (viwarehoused.insert(next).second) stack.push_back(next);
    }
  }
  return components;
}

inline std::size_t node_kind_count173(const Warehouse173& warehouse,
                                      NodeKind173 kind) {
  std::size_t count = 0;
  for (const Node173* node : distinct_nodes173(warehouse))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count173(
    const Warehouse173& warehouse, LinkKind173 kind) {
  std::size_t count = 0;
  for (const Link173* link :
       distinct_links173(warehouse))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count173(
    const Warehouse173& warehouse) {
  std::set<int> seen;
  for (const Node173* node : distinct_nodes173(warehouse))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count173(
    const Warehouse173& warehouse) {
  std::set<int> seen;
  for (const Link173* link :
       distinct_links173(warehouse))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_vehicle_count173(
    const Warehouse173& warehouse) {
  std::set<int> seen;
  for (const Link173* link :
       distinct_links173(warehouse))
    seen.insert(static_cast<int>(link->vehicle));
  return seen.size();
}

inline std::int64_t total_length173(
    const Warehouse173& warehouse) {
  std::int64_t total = 0;
  for (const Link173* link :
       distinct_links173(warehouse))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_goods_flow173(
    const Warehouse173& warehouse) {
  std::int64_t total = 0;
  for (const Link173* link :
       distinct_links173(warehouse))
    total += link->goods_flow_milli_t_day;
  return total;
}

inline std::int64_t total_link_line_capacity173(
    const Warehouse173& warehouse) {
  std::int64_t total = 0;
  for (const Link173* link :
       distinct_links173(warehouse))
    total += link->line_capacity_milli_t_day;
  return total;
}

// Mean link surface rating, milli kPa; zero with
// no links.
inline std::int64_t mean_surface_rating173(
    const Warehouse173& warehouse) {
  const std::size_t count = distinct_links173(warehouse).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link173* link :
       distinct_links173(warehouse))
    total += link->surface_rating_milli_kpa;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_checkpoint_count173(
    const Warehouse173& warehouse) {
  const std::size_t count = distinct_links173(warehouse).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link173* link :
       distinct_links173(warehouse))
    total += link->checkpoint_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// Goods inbound minus goods outbound minus handling losses
// losses,
// milli t per day; zero is exact authored
// goods conservation.
inline std::int64_t inventory_residual173(
    const Warehouse173& warehouse) {
  return warehouse.goods_inbound_milli_t_day -
         warehouse.goods_outbound_milli_t_day -
         warehouse.handling_losses_milli_t_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille173(
    const Warehouse173& warehouse) {
  if (warehouse.daily_throughput_capacity_milli_t <= 0) return 0;
  return warehouse.daily_dispatch_demand_milli_t * 1000 /
         warehouse.daily_throughput_capacity_milli_t;
}

// Authored handling_loss at the authored flow and handling_loss
// share, milli t/day: goods_flow_milli_t_day *
// loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored handling_loss is returned so no
// handling_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_handling_loss173(const Link173& link) {
  if (link.goods_flow_milli_t_day < 0 ||
      link.goods_flow_milli_t_day > kMaxLinkHaulMilliTDay173 ||
      link.loss_share_milli_permille < 0 ||
      link.loss_share_milli_permille >
          kMaxLossShareMilliPermille173)
    return link.handling_loss_milli_t_day;
  return link.goods_flow_milli_t_day *
         link.loss_share_milli_permille / 1000000;
}

// Connectivity index in permille: link
// richness (20 per distinct link) plus
// node-kind breadth (60 per distinct node kind)
// plus link-kind breadth (60 per distinct
// link kind) plus vehicle breadth (40 per
// distinct vehicle), capped at 1000, divided by
// the connected-component count (a split warehouse
// is less connected). Authored arithmetic only,
// not a measured warehouse index.
inline std::int64_t connectivity_permille173(
    const Warehouse173& warehouse) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links173(warehouse).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count173(warehouse)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count173(warehouse)) *
          60 +
      static_cast<std::int64_t>(
          distinct_vehicle_count173(warehouse)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count173(warehouse);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille173(
    const Warehouse173& warehouse) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille173(warehouse) / 2);
  const std::int64_t score =
      connectivity_permille173(warehouse) - penalty;
  return score < 0 ? 0 : score;
}

// Mean turnover stage over distinct cargo nodes,
// milli stages; zero with no cargo node.
inline std::int64_t mean_turnover_stage173(
    const Warehouse173& warehouse) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node173* node : distinct_nodes173(warehouse))
    if (node->kind == NodeKind173::StorageRack) {
      total += node->turnover_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock turnover need over distinct
// cargo nodes, milli t/day.
inline std::int64_t total_turnover_need173(
    const Warehouse173& warehouse) {
  std::int64_t total = 0;
  for (const Node173* node : distinct_nodes173(warehouse))
    if (node->kind == NodeKind173::StorageRack)
      total += node->turnover_need_milli_t_day;
  return total;
}

// Mean cold-chain need over distinct cargo nodes,
// milli hours/day; zero with no cargo node.
inline std::int64_t mean_cold_chain_need173(
    const Warehouse173& warehouse) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node173* node : distinct_nodes173(warehouse))
    if (node->kind == NodeKind173::StorageRack) {
      total += node->cold_chain_need_milli_hours_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state173(const State173& state) {
  if (!state.authored_only)
    return detail::err173("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxWarehouses173)
    return detail::err173(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_warehouse < 1 ||
      state.max_nodes_per_warehouse > kMaxNodesPerWarehouse173)
    return detail::err173(
        "MaxNodesInvalid",
        "max_nodes_per_warehouse=" +
            std::to_string(state.max_nodes_per_warehouse));
  if (state.max_links_per_warehouse < 1 ||
      state.max_links_per_warehouse >
          kMaxLinksPerWarehouse173)
    return detail::err173(
        "MaxLinksInvalid",
        "max_links_per_warehouse=" +
            std::to_string(state.max_links_per_warehouse));
  if (state.max_total_length_per_warehouse < 1 ||
      state.max_total_length_per_warehouse > 4000000000000LL)
    return detail::err173(
        "MaxTotalLengthInvalid",
        "max_total_length_per_warehouse=" +
            std::to_string(state.max_total_length_per_warehouse));
  if (state.warehouses.size() > kMaxWarehouses173)
    return detail::err173(
        "WarehouseCountOverCap",
        "count=" + std::to_string(state.warehouses.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Warehouse173& warehouse : state.warehouses) {
    if (!detail::valid_id173(warehouse.id, kMaxIdLength173))
      return detail::err173("WarehouseIdInvalid",
                            "id=" + warehouse.id);
    if (warehouse.name.size() > kMaxNameLength173 ||
        !detail::control_free173(warehouse.name))
      return detail::err173("WarehouseNameInvalid",
                            "id=" + warehouse.id);
    if (!wide(warehouse.floor_pressure_milli_kpa) ||
        !wide(warehouse.site_area_milli_m2) ||
        !wide(warehouse.refrigeration_load_milli_kw) ||
        !wide(warehouse.daily_dispatch_demand_milli_t) ||
        !wide(warehouse.daily_throughput_capacity_milli_t) ||
        !wide(warehouse.goods_inbound_milli_t_day) ||
        !wide(warehouse.goods_outbound_milli_t_day) ||
        !wide(warehouse.handling_losses_milli_t_day) ||
        !wide(warehouse.automation_share_milli_permille) ||
        !wide(warehouse.temperature_milli_c))
      return detail::err173("WarehouseParameterInvalid",
                            "id=" + warehouse.id);
    if (warehouse.nodes.size() > kMaxNodesPerWarehouse173)
      return detail::err173(
          "NodeCountOverCap",
          "id=" + warehouse.id +
              ":count=" + std::to_string(warehouse.nodes.size()));
    for (const Node173& node : warehouse.nodes) {
      if (!detail::valid_id173(node.id, kMaxNodeIdLength173))
        return detail::err173(
            "NodeIdInvalid",
            "warehouse=" + warehouse.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength173 ||
          !detail::control_free173(node.name))
        return detail::err173(
            "NodeNameInvalid",
            "warehouse=" + warehouse.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.shelf_life_share_milli_permille) ||
          !wide(node.line_capacity_milli_t_day) ||
          !wide(node.net_goods_flow_milli_t_day) ||
          !wide(node.stored_stock_milli_t) ||
          !wide(node.storage_capacity_milli_t) ||
          !wide(node.turnover_stage_milli) ||
          !wide(node.turnover_need_milli_t_day) ||
          !wide(node.cold_chain_need_milli_hours_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err173(
            "NodeParameterInvalid",
            "warehouse=" + warehouse.id + ":node=" + node.id);
    }
    if (warehouse.links.size() > kMaxLinksPerWarehouse173)
      return detail::err173(
          "LinkCountOverCap",
          "id=" + warehouse.id + ":count=" +
              std::to_string(warehouse.links.size()));
    for (const Link173& link : warehouse.links) {
      if (!detail::valid_id173(link.id, kMaxNodeIdLength173))
        return detail::err173(
            "LinkIdInvalid",
            "warehouse=" + warehouse.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength173 ||
          !detail::control_free173(link.name))
        return detail::err173(
            "LinkNameInvalid",
            "warehouse=" + warehouse.id +
                ":link=" + link.id);
      if (!detail::valid_id173(link.from_node,
                               kMaxNodeIdLength173) ||
          !detail::valid_id173(link.to_node,
                               kMaxNodeIdLength173))
        return detail::err173(
            "LinkNodeInvalid",
            "warehouse=" + warehouse.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.checkpoint_count_milli) ||
          !wide(link.lane_section_milli_m2) ||
          !wide(link.surface_rating_milli_kpa) ||
          !wide(link.loss_share_milli_permille) ||
          !wide(link.goods_flow_milli_t_day) ||
          !wide(link.line_capacity_milli_t_day) ||
          !wide(link.handling_loss_milli_t_day))
        return detail::err173(
            "LinkParameterInvalid",
            "warehouse=" + warehouse.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic173 {
  DiagnosticKind173 kind =
      DiagnosticKind173::ParameterOutOfRange;
  std::string entity;     // warehouse / node / link / warehouses
  std::string subject;    // warehouse id (or warehouses)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // warehouse row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic173 make_diagnostic173(
    DiagnosticKind173 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic173 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err173(diagnostic_kind_name173(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain173 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain173> warehouse_domains173(
    const Warehouse173& warehouse) {
  std::vector<ParamDomain173> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain173 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("floor_pressure_milli_kpa", warehouse.floor_pressure_milli_kpa,
      kMinFloorPressureMilliKpa173, kMaxFloorPressureMilliKpa173);
  add("site_area_milli_m2", warehouse.site_area_milli_m2,
      1, kMaxSiteAreaMilliM2173);
  add("refrigeration_load_milli_kw", warehouse.refrigeration_load_milli_kw,
      0, kMaxRefrigerationLoadMilliKw173);
  add("daily_dispatch_demand_milli_t",
      warehouse.daily_dispatch_demand_milli_t, 0,
      kMaxDailyGoodsMilliT173);
  add("daily_throughput_capacity_milli_t",
      warehouse.daily_throughput_capacity_milli_t, 0,
      kMaxDailyGoodsMilliT173);
  add("goods_inbound_milli_t_day",
      warehouse.goods_inbound_milli_t_day, 0,
      kMaxGoodsMilliTDay173);
  add("goods_outbound_milli_t_day",
      warehouse.goods_outbound_milli_t_day, 0, kMaxGoodsMilliTDay173);
  add("handling_losses_milli_t_day",
      warehouse.handling_losses_milli_t_day, 0,
      kMaxGoodsMilliTDay173);
  add("automation_share_milli_permille",
      warehouse.automation_share_milli_permille, 0,
      kMaxAutomationShareMilliPermille173);
  add("temperature_milli_c", warehouse.temperature_milli_c,
      kMinTemperatureMilliC173, kMaxTemperatureMilliC173);
  return domains;
}
inline std::vector<ParamDomain173> node_domains173(
    const Node173& node) {
  std::vector<ParamDomain173> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain173 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM173,
      kMaxCoordinateMilliM173);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM173,
      kMaxCoordinateMilliM173);
  add("shelf_life_share_milli_permille",
      node.shelf_life_share_milli_permille,
      kMinShelfLifeShareMilliPermille173,
      kMaxShelfLifeShareMilliPermille173);
  add("line_capacity_milli_t_day", node.line_capacity_milli_t_day,
      0, kMaxNodeLineCapacityMilliTDay173);
  add("net_goods_flow_milli_t_day", node.net_goods_flow_milli_t_day,
      -kMaxNetGoodsFlowMilliTDay173, kMaxNetGoodsFlowMilliTDay173);
  add("stored_stock_milli_t", node.stored_stock_milli_t,
      0, kMaxStoredStockMilliT173);
  add("storage_capacity_milli_t",
      node.storage_capacity_milli_t, 0,
      kMaxStoredStockMilliT173);
  add("turnover_stage_milli", node.turnover_stage_milli, 0,
      kMaxTurnoverStageMilli173);
  add("turnover_need_milli_t_day",
      node.turnover_need_milli_t_day, 0,
      kMaxTurnoverNeedMilliTDay173);
  add("cold_chain_need_milli_hours_day",
      node.cold_chain_need_milli_hours_day, 0,
      kMaxColdChainNeedMilliHoursDay173);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC173, kMaxTemperatureMilliC173);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC173, kMaxTemperatureMilliC173);
  return domains;
}
inline std::vector<ParamDomain173> link_domains173(
    const Link173& link) {
  std::vector<ParamDomain173> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain173 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm173);
  add("checkpoint_count_milli", link.checkpoint_count_milli,
      kMinCheckpointCountMilli173, kMaxCheckpointCountMilli173);
  add("lane_section_milli_m2", link.lane_section_milli_m2, kMinLaneSectionMilliM2173,
      kMaxLaneSectionMilliM2173);
  add("surface_rating_milli_kpa", link.surface_rating_milli_kpa, 0,
      kMaxSurfaceRatingMilliKpa173);
  add("loss_share_milli_permille",
      link.loss_share_milli_permille, 0,
      kMaxLossShareMilliPermille173);
  add("goods_flow_milli_t_day", link.goods_flow_milli_t_day, 0,
      kMaxLinkHaulMilliTDay173);
  add("line_capacity_milli_t_day",
      link.line_capacity_milli_t_day, 0,
      kMaxLinkHaulMilliTDay173);
  add("handling_loss_milli_t_day", link.handling_loss_milli_t_day, 0,
      kMaxHandlingLossMilliTDay173);
  return domains;
}
// First warehouse_kind rule the warehouse breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string warehouse_kind_conflict173(
    const Warehouse173& warehouse, std::string* field) {
  const WarehouseKindRange173 range =
      warehouse_kind_range173(warehouse.kind);
  const auto check = [field](const char* name,
                             std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) -> std::string {
    if (value >= lo && value <= hi) return "";
    *field = name;
    return std::string(name) + "=" + std::to_string(value) +
           ":warehouse_kind_range=" + std::to_string(lo) + ".." +
           std::to_string(hi);
  };
  std::string conflict = check("site_area_milli_m2",
                               warehouse.site_area_milli_m2,
                               range.area_lo, range.area_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("refrigeration_load_milli_kw",
                   warehouse.refrigeration_load_milli_kw, range.refrigeration_load_lo,
                   range.refrigeration_load_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("automation_share_milli_permille",
                   warehouse.automation_share_milli_permille,
                   range.automation_lo, range.automation_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("floor_pressure_milli_kpa",
                   warehouse.floor_pressure_milli_kpa,
                   range.pressure_lo, range.pressure_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("temperature_milli_c",
                   warehouse.temperature_milli_c,
                   range.temperature_lo, range.temperature_hi);
  if (!conflict.empty()) return conflict;
  field->clear();
  return "";
}
// First topology contradiction of a link in its
// warehouse; empty when it agrees. Heal fixes every
// broken rule of the link at once. End node kinds
// are only judged when both nodes exist (a
// dangling node is its own diagnostic).
inline std::string link_conflict173(
    const Warehouse173& warehouse, const Link173& link,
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
  if (link.kind == LinkKind173::FeederLine &&
      warehouse.kind != WarehouseKind173::CrossDock &&
      warehouse.kind != WarehouseKind173::Depot &&
      warehouse.kind != WarehouseKind173::BulkSilo &&
      warehouse.kind != WarehouseKind173::Bonded)
    return conflict(
        "kind",
        std::string("kind=feeder_line:warehouse_kind=") +
            warehouse_kind_name173(warehouse.kind) +
            ":expected=cross_dock_or_depot_or_"
            "bulk_silo_or_bonded");
  if (link.vehicle == Vehicle173::AgvLane &&
      warehouse.kind != WarehouseKind173::Automated &&
      warehouse.kind != WarehouseKind173::Depot &&
      warehouse.kind != WarehouseKind173::BulkSilo)
    return conflict(
        "vehicle",
        std::string("vehicle=agv_lane:warehouse_kind=") +
            warehouse_kind_name173(warehouse.kind) +
            ":expected=automated_or_depot_or_"
            "bulk_silo");
  if (warehouse.kind == WarehouseKind173::Automated &&
      link.vehicle != Vehicle173::AgvLane)
    return conflict(
        "vehicle",
        std::string("vehicle=") +
            vehicle_name173(link.vehicle) +
            ":warehouse_kind=automated:expected=agv_lane");
  if (warehouse.kind == WarehouseKind173::Hazmat &&
      link.surface_rating_milli_kpa >
          kMaxHazmatSurfaceRatingMilliKpa173)
    return conflict(
        "surface_rating_milli_kpa",
        "warehouse_kind=hazmat:surface_rating_milli_kpa=" +
            std::to_string(link.surface_rating_milli_kpa) +
            ":expected<=" +
            std::to_string(kMaxHazmatSurfaceRatingMilliKpa173));
  if (warehouse.kind == WarehouseKind173::ColdChain &&
      link.surface_rating_milli_kpa >
          kMaxColdChainSurfaceRatingMilliKpa173)
    return conflict(
        "surface_rating_milli_kpa",
        "warehouse_kind=cold_chain:surface_rating_milli_kpa=" +
            std::to_string(link.surface_rating_milli_kpa) +
            ":expected<=" +
            std::to_string(kMaxColdChainSurfaceRatingMilliKpa173));
  if (warehouse.kind == WarehouseKind173::Automated &&
      link.loss_share_milli_permille >
          kMaxAutomatedLossShareMilliPermille173)
    return conflict(
        "loss_share_milli_permille",
        "warehouse_kind=automated:loss_share_milli_permille=" +
            std::to_string(link.loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxAutomatedLossShareMilliPermille173));
  if (link.surface_rating_milli_kpa >= 0 &&
      link.surface_rating_milli_kpa <
          warehouse.floor_pressure_milli_kpa &&
      warehouse.floor_pressure_milli_kpa >=
          kMinFloorPressureMilliKpa173 &&
      warehouse.floor_pressure_milli_kpa <=
          kMaxFloorPressureMilliKpa173)
    return conflict(
        "surface_rating_milli_kpa",
        "surface_rating_milli_kpa=" +
            std::to_string(link.surface_rating_milli_kpa) +
            ":floor_pressure_milli_kpa=" +
            std::to_string(warehouse.floor_pressure_milli_kpa) +
            ":expected=rating_at_least_nominal");
  if (link.checkpoint_count_milli % 1000 != 0)
    return conflict(
        "checkpoint_count_milli",
        "checkpoint_count_milli=" +
            std::to_string(link.checkpoint_count_milli) +
            ":expected=whole_checkpoints");
  const Node173* from = warehouse.find_node(link.from_node);
  const Node173* to = warehouse.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind173::ColdChainLine &&
        from->kind != NodeKind173::ColdRoom &&
        to->kind != NodeKind173::ColdRoom)
      return conflict(
          "kind",
          "kind=cold_chain_line:from_kind=" +
              std::string(node_kind_name173(from->kind)) +
              ":to_kind=" + node_kind_name173(to->kind) +
              ":expected=cold_room_node_at_an_end");
    if (link.kind == LinkKind173::BulkTransferLine &&
        from->kind != NodeKind173::BulkBay &&
        from->kind != NodeKind173::HazmatCell &&
        to->kind != NodeKind173::BulkBay &&
        to->kind != NodeKind173::HazmatCell)
      return conflict(
          "kind",
          "kind=bulk_transfer_line:from_kind=" +
              std::string(node_kind_name173(from->kind)) +
              ":to_kind=" + node_kind_name173(to->kind) +
              ":expected=bulk_bay_or_hazmat_cell_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored handling_loss disagrees with flow times
// handling_loss share; empty when it agrees within ten
// percent plus 1000 milli t/day.
inline std::string handling_loss_conflict173(
    const Link173& link, std::string* field) {
  const std::int64_t expected =
      expected_handling_loss173(link);
  const std::int64_t tolerance =
      1000 + (expected > 0 ? expected / 10 : 0);
  const std::int64_t delta =
      link.handling_loss_milli_t_day > expected
          ? link.handling_loss_milli_t_day - expected
          : expected - link.handling_loss_milli_t_day;
  if (delta <= tolerance) {
    field->clear();
    return "";
  }
  *field = "handling_loss_milli_t_day";
  return "handling_loss_milli_t_day=" +
         std::to_string(link.handling_loss_milli_t_day) +
         ":load_times_loss_share=" +
         std::to_string(expected) +
         ":tolerance=" + std::to_string(tolerance);
}
inline std::string link_signature173(
    const Link173& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name173(link.kind) + "|" +
         vehicle_name173(link.vehicle) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.checkpoint_count_milli) + "|" +
         std::to_string(link.lane_section_milli_m2) + "|" +
         std::to_string(link.surface_rating_milli_kpa) + "|" +
         std::to_string(link.loss_share_milli_permille) + "|" +
         std::to_string(link.goods_flow_milli_t_day) + "|" +
         std::to_string(link.line_capacity_milli_t_day) + "|" +
         std::to_string(link.handling_loss_milli_t_day);
}
}  // namespace detail

inline std::vector<Diagnostic173> diagnostics173(
    const State173& state) {
  std::vector<Diagnostic173> out;
  if (state.warehouses.size() > state.capacity) {
    out.push_back(detail::make_diagnostic173(
        DiagnosticKind173::CapacityExceeded, "warehouses",
        "warehouses", "capacity", state.warehouses.size(), 0,
        "warehouses=" + std::to_string(state.warehouses.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_warehouses;
  for (std::size_t i = 0; i < state.warehouses.size(); ++i) {
    const Warehouse173& warehouse = state.warehouses[i];
    if (!seen_warehouses.insert(warehouse.id).second) {
      out.push_back(detail::make_diagnostic173(
          DiagnosticKind173::DuplicateWarehouseId, "warehouse",
          warehouse.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank173(warehouse.name)) {
      out.push_back(detail::make_diagnostic173(
          DiagnosticKind173::EmptyWarehouseName, "warehouse",
          warehouse.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain173& domain :
         detail::warehouse_domains173(warehouse)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic173(
          DiagnosticKind173::ParameterOutOfRange, "warehouse",
          warehouse.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::warehouse_kind_conflict173(warehouse, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic173(
          DiagnosticKind173::WarehouseKindConflict, "warehouse",
          warehouse.id, conflict_field, i, 0,
          std::string("warehouse_kind=") +
              warehouse_kind_name173(warehouse.kind) + ":" +
              conflict));
    }
    if (inventory_residual173(warehouse) != 0) {
      out.push_back(detail::make_diagnostic173(
          DiagnosticKind173::InventoryImbalance, "warehouse",
          warehouse.id, "goods_inbound_milli_t_day", i, 0,
          "goods_inbound_milli_t_day=" +
              std::to_string(warehouse.goods_inbound_milli_t_day) +
              ":goods_outbound_milli_t_day=" +
              std::to_string(warehouse.goods_outbound_milli_t_day) +
              ":handling_losses_milli_t_day=" +
              std::to_string(
                  warehouse.handling_losses_milli_t_day) +
              ":residual=" +
              std::to_string(inventory_residual173(warehouse)) +
              ":expected=supply_equals_goods_outbound_plus_losses"));
    }
    if (warehouse.daily_dispatch_demand_milli_t >
        warehouse.daily_throughput_capacity_milli_t) {
      out.push_back(detail::make_diagnostic173(
          DiagnosticKind173::CapacityExceeded, "warehouse",
          warehouse.id, "daily_throughput_capacity_milli_t", i, 0,
          "daily_dispatch_demand_milli_t=" +
              std::to_string(
                  warehouse.daily_dispatch_demand_milli_t) +
              ":daily_throughput_capacity_milli_t=" +
              std::to_string(
                  warehouse.daily_throughput_capacity_milli_t)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node173& node : warehouse.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < warehouse.nodes.size(); ++s) {
      const Node173& node = warehouse.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::DuplicateNodeId, "node",
            warehouse.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain173& domain :
           detail::node_domains173(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::ParameterOutOfRange, "node",
            warehouse.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree173(warehouse, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::IsolatedNode, "node", warehouse.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name173(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind173::ChargeBay &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::TopologyConflict, "node",
            warehouse.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=charge_bay:degree=" +
                std::to_string(degree) +
                ":expected=charge_bay_degree_one"));
      } else if (node.kind == NodeKind173::SortHub &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::TopologyConflict, "node",
            warehouse.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=sort_hub:degree=" +
                std::to_string(degree) +
                ":expected=sort_hub_degree_at_least_two"));
      }
      // Net goods flow sign must agree with the node kind:
      // dock >= 0, pick_face <= 0, passive
      // exactly 0, storage_rack either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind173::Dock &&
          node.kind != NodeKind173::PickFace &&
          node.kind != NodeKind173::StorageRack;
      if ((node.kind == NodeKind173::Dock &&
           node.net_goods_flow_milli_t_day < 0) ||
          (node.kind == NodeKind173::PickFace &&
           node.net_goods_flow_milli_t_day > 0) ||
          (passive && node.net_goods_flow_milli_t_day != 0)) {
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::TopologyConflict, "node",
            warehouse.id, node.id + ":net_goods_flow_milli_t_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name173(node.kind) +
                ":net_goods_flow_milli_t_day=" +
                std::to_string(node.net_goods_flow_milli_t_day) +
                ":expected=net_flow_sign_matches_kind"));
      }
      if (node.net_goods_flow_milli_t_day >
              node.line_capacity_milli_t_day ||
          node.net_goods_flow_milli_t_day <
              -node.line_capacity_milli_t_day) {
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::CapacityExceeded, "node",
            warehouse.id, node.id + ":line_capacity_milli_t_day",
            i, s,
            "node=" + node.id + ":net_goods_flow_milli_t_day=" +
                std::to_string(node.net_goods_flow_milli_t_day) +
                ":line_capacity_milli_t_day=" +
                std::to_string(node.line_capacity_milli_t_day)));
      }
      if (node.kind != NodeKind173::StorageRack &&
          (node.stored_stock_milli_t != 0 ||
           node.storage_capacity_milli_t != 0)) {
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::TopologyConflict, "node",
            warehouse.id, node.id + ":stored_stock_milli_t",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name173(node.kind) +
                ":stored_stock_milli_t=" +
                std::to_string(node.stored_stock_milli_t) +
                ":storage_capacity_milli_t=" +
                std::to_string(
                    node.storage_capacity_milli_t) +
                ":expected=storage_rack_node_only"));
      }
      if (node.kind == NodeKind173::StorageRack &&
          node.net_goods_flow_milli_t_day != 0 &&
          node.storage_capacity_milli_t == 0) {
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::TopologyConflict, "node",
            warehouse.id, node.id + ":storage_capacity_milli_t",
            i, s,
            "node=" + node.id +
                ":kind=storage_rack:net_goods_flow_milli_t_day=" +
                std::to_string(node.net_goods_flow_milli_t_day) +
                ":storage_capacity_milli_t=0"
                ":expected=storage_capacity_for_net_flow"));
      }
      if (node.stored_stock_milli_t >
          node.storage_capacity_milli_t) {
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::CapacityExceeded, "node",
            warehouse.id, node.id + ":storage_capacity_milli_t",
            i, s,
            "node=" + node.id +
                ":stored_stock_milli_t=" +
                std::to_string(node.stored_stock_milli_t) +
                ":storage_capacity_milli_t=" +
                std::to_string(
                    node.storage_capacity_milli_t)));
      }
      // Cargo definition agreement, spoilage,
      // overstock and temperature window.
      const bool storage_rack =
          node.kind == NodeKind173::StorageRack;
      if ((storage_rack && node.cargo == Cargo173::Empty) ||
          (!storage_rack && node.cargo != Cargo173::Empty) ||
          (storage_rack &&
           (node.turnover_stage_milli < 1000 ||
            node.turnover_need_milli_t_day <= 0 ||
            node.cold_chain_need_milli_hours_day <= 0)) ||
          (!storage_rack &&
           (node.turnover_stage_milli != 0 ||
            node.turnover_need_milli_t_day != 0 ||
            node.cold_chain_need_milli_hours_day != 0))) {
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::TopologyConflict, "node",
            warehouse.id, node.id + ":cargo", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name173(node.kind) +
                ":cargo=" + cargo_name173(node.cargo) +
                ":turnover_stage_milli=" +
                std::to_string(node.turnover_stage_milli) +
                ":turnover_need_milli_t_day=" +
                std::to_string(
                    node.turnover_need_milli_t_day) +
                ":cold_chain_need_milli_hours_day=" +
                std::to_string(
                    node.cold_chain_need_milli_hours_day) +
                ":expected=cargo_definition_matches_kind"));
      }
      if (storage_rack && node.cargo != Cargo173::Empty &&
          node.turnover_need_milli_t_day > 0 &&
          node.shelf_life_share_milli_permille <
              node.turnover_need_milli_t_day *
                  kSpoilagePerTurnoverNeed173) {
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::SpoilageRisk, "node", warehouse.id,
            node.id + ":shelf_life_share_milli_permille", i, s,
            "node=" + node.id +
                ":cargo=" + cargo_name173(node.cargo) +
                ":shelf_life_share_milli_permille=" +
                std::to_string(
                    node.shelf_life_share_milli_permille) +
                ":turnover_need_milli_t_day=" +
                std::to_string(
                    node.turnover_need_milli_t_day) +
                ":expected=shelf_life_share_at_least_twenty_per_"
                "turnover_need"));
      }
      // Overstock: stored stock above 900 permille
      // of storage capacity; high_value cargo and
      // automated warehouses are exempt.
      if (storage_rack && node.cargo != Cargo173::Empty &&
          node.cargo != Cargo173::HighValue &&
          warehouse.kind != WarehouseKind173::Automated &&
          node.storage_capacity_milli_t > 0 &&
          node.stored_stock_milli_t * 1000 >
              kOverstockStoragePermille173 *
                  node.storage_capacity_milli_t) {
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::OverstockRisk, "node", warehouse.id,
            node.id + ":stored_stock_milli_t", i, s,
            "node=" + node.id +
                ":cargo=" + cargo_name173(node.cargo) +
                ":stored_stock_milli_t=" +
                std::to_string(node.stored_stock_milli_t) +
                ":storage_capacity_milli_t=" +
                std::to_string(
                    node.storage_capacity_milli_t) +
                ":expected=stored_at_most_900_permille_of_"
                "storage_capacity_or_high_value_or_"
                "automated_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (storage_rack && node.cargo != Cargo173::Empty &&
           (warehouse.temperature_milli_c <
                node.temp_min_milli_c ||
            warehouse.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::TemperatureConflict, "node",
            warehouse.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":cargo=" + cargo_name173(node.cargo) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":warehouse_temperature_milli_c=" +
                std::to_string(warehouse.temperature_milli_c) +
                ":expected=ambient_inside_cargo_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < warehouse.links.size(); ++s) {
      const Link173& link = warehouse.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::DuplicateLink, "link",
            warehouse.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature173(link))
               .second) {
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::DuplicateLink, "link",
            warehouse.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain173& domain :
           detail::link_domains173(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::ParameterOutOfRange, "link",
            warehouse.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict173(warehouse, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::TopologyConflict, "link",
            warehouse.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::handling_loss_conflict173(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::LossConflict, "link",
            warehouse.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.goods_flow_milli_t_day >
          link.line_capacity_milli_t_day) {
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::CapacityExceeded, "link",
            warehouse.id,
            link.id + ":line_capacity_milli_t_day", i, s,
            "link=" + link.id +
                ":goods_flow_milli_t_day=" +
                std::to_string(link.goods_flow_milli_t_day) +
                ":line_capacity_milli_t_day=" +
                std::to_string(
                    link.line_capacity_milli_t_day)));
      }
      const bool from_missing =
          node_ids.find(link.from_node) == node_ids.end();
      const bool to_missing =
          node_ids.find(link.to_node) == node_ids.end();
      if (from_missing || to_missing) {
        out.push_back(detail::make_diagnostic173(
            DiagnosticKind173::DanglingNode, "link",
            warehouse.id,
            link.id + ":" +
                (from_missing ? "from_node" : "to_node"),
            i, s,
            "link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node +
                ":expected=node_id_in_warehouse"));
      }
    }
    const std::size_t components = component_count173(warehouse);
    if (components > 1) {
      out.push_back(detail::make_diagnostic173(
          DiagnosticKind173::DisconnectedComponent, "warehouse",
          warehouse.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (warehouse.nodes.size() > state.max_nodes_per_warehouse) {
      out.push_back(detail::make_diagnostic173(
          DiagnosticKind173::CapacityExceeded, "warehouse",
          warehouse.id, "nodes", i, warehouse.nodes.size(),
          "nodes=" + std::to_string(warehouse.nodes.size()) +
              ":max_nodes_per_warehouse=" +
              std::to_string(state.max_nodes_per_warehouse)));
    }
    if (warehouse.links.size() >
        state.max_links_per_warehouse) {
      out.push_back(detail::make_diagnostic173(
          DiagnosticKind173::CapacityExceeded, "warehouse",
          warehouse.id, "links", i, warehouse.links.size(),
          "links=" +
              std::to_string(warehouse.links.size()) +
              ":max_links_per_warehouse=" +
              std::to_string(state.max_links_per_warehouse)));
    }
    const std::int64_t total = total_length173(warehouse);
    if (total > state.max_total_length_per_warehouse) {
      out.push_back(detail::make_diagnostic173(
          DiagnosticKind173::CapacityExceeded, "warehouse",
          warehouse.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_warehouse=" +
              std::to_string(state.max_total_length_per_warehouse)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count173(const State173& state) {
  return diagnostics173(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, warehouse_kind conflict, flow imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason173(
    const State173& state, const std::string& warehouse_id) {
  std::size_t rows = 0;
  for (const Warehouse173& row : state.warehouses)
    if (row.id == warehouse_id) ++rows;
  if (rows > 1) return "DuplicateWarehouseId";
  for (const Diagnostic173& diagnostic :
       diagnostics173(state)) {
    if (diagnostic.subject != warehouse_id) continue;
    if (diagnostic.kind == DiagnosticKind173::EmptyWarehouseName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind173::DuplicateWarehouseId)
      continue;
    return diagnostic_kind_name173(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct WarehouseEvaluation173 {
  std::string warehouse_id;
  bool known = false;
  bool withheld = true;
  WarehouseKind173 kind = WarehouseKind173::CrossDock;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t sort_hub_count = 0;
  std::size_t dock_count = 0;
  std::size_t pick_face_count = 0;
  std::size_t storage_rack_count = 0;
  std::int64_t total_net_goods_flow_milli_t_day = 0;
  std::int64_t total_stored_stock_milli_t = 0;
  std::int64_t total_storage_capacity_milli_t = 0;
  std::int64_t storage_fill_permille = 0;
  std::int64_t mean_turnover_stage_milli = 0;
  std::int64_t total_turnover_need_milli_t_day = 0;
  std::int64_t mean_cold_chain_need_milli_hours_day = 0;
  std::size_t distinct_node_kind_count = 0;
  std::size_t distinct_link_kind_count = 0;
  std::size_t distinct_vehicle_count = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_link_goods_flow_milli_t_day = 0;
  std::int64_t total_link_line_capacity_milli_t_day = 0;
  std::int64_t mean_surface_rating_milli_kpa = 0;
  std::int64_t mean_checkpoint_count_milli = 0;
  std::int64_t inventory_residual_milli_m3_day = 0;
  std::int64_t demand_ratio_permille = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t health_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline WarehouseEvaluation173 evaluate_warehouse173(
    const State173& state, const std::string& warehouse_id) {
  WarehouseEvaluation173 evaluation;
  evaluation.warehouse_id = warehouse_id;
  const Warehouse173* warehouse = state.find_warehouse(warehouse_id);
  if (warehouse == nullptr) {
    evaluation.status = detail::err173(
        "EvaluationWithheld",
        "warehouse=" + warehouse_id + ":reason=UnknownWarehouse");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = warehouse->kind;
  evaluation.node_count = distinct_nodes173(*warehouse).size();
  evaluation.link_count =
      distinct_links173(*warehouse).size();
  evaluation.component_count = component_count173(*warehouse);
  evaluation.sort_hub_count =
      node_kind_count173(*warehouse, NodeKind173::SortHub);
  evaluation.dock_count =
      node_kind_count173(*warehouse, NodeKind173::Dock);
  evaluation.pick_face_count =
      node_kind_count173(*warehouse, NodeKind173::PickFace);
  evaluation.storage_rack_count =
      node_kind_count173(*warehouse, NodeKind173::StorageRack);
  for (const Node173* node : distinct_nodes173(*warehouse)) {
    evaluation.total_net_goods_flow_milli_t_day +=
        node->net_goods_flow_milli_t_day;
    evaluation.total_stored_stock_milli_t +=
        node->stored_stock_milli_t;
    evaluation.total_storage_capacity_milli_t +=
        node->storage_capacity_milli_t;
  }
  if (evaluation.total_storage_capacity_milli_t > 0)
    evaluation.storage_fill_permille =
        evaluation.total_stored_stock_milli_t * 1000 /
        evaluation.total_storage_capacity_milli_t;
  evaluation.mean_turnover_stage_milli =
      mean_turnover_stage173(*warehouse);
  evaluation.total_turnover_need_milli_t_day =
      total_turnover_need173(*warehouse);
  evaluation.mean_cold_chain_need_milli_hours_day =
      mean_cold_chain_need173(*warehouse);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count173(*warehouse);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count173(*warehouse);
  evaluation.distinct_vehicle_count =
      distinct_vehicle_count173(*warehouse);
  evaluation.total_length_milli_km = total_length173(*warehouse);
  evaluation.total_link_goods_flow_milli_t_day =
      total_link_goods_flow173(*warehouse);
  evaluation.total_link_line_capacity_milli_t_day =
      total_link_line_capacity173(*warehouse);
  evaluation.mean_surface_rating_milli_kpa =
      mean_surface_rating173(*warehouse);
  evaluation.mean_checkpoint_count_milli =
      mean_checkpoint_count173(*warehouse);
  evaluation.inventory_residual_milli_m3_day =
      inventory_residual173(*warehouse);
  evaluation.demand_ratio_permille =
      demand_ratio_permille173(*warehouse);
  evaluation.connectivity_permille =
      connectivity_permille173(*warehouse);
  evaluation.health_permille = health_permille173(*warehouse);
  const std::string reason =
      detail::withheld_reason173(state, warehouse_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err173(
        "EvaluationWithheld",
        "warehouse=" + warehouse_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct WarehouseRow173 {
  std::string warehouse_id;
  std::string name;
  std::string kind;
  std::int64_t site_area_milli_m2 = 0;
  std::int64_t refrigeration_load_milli_kw = 0;
  std::int64_t daily_dispatch_demand_milli_t = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t pick_face_count = 0;
  std::int64_t mean_turnover_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<WarehouseRow173> warehouse_rows173(
    const State173& state) {
  const std::vector<Diagnostic173> diagnostics =
      diagnostics173(state);
  std::vector<WarehouseRow173> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.warehouses.size(); ++i) {
    const Warehouse173& warehouse = state.warehouses[i];
    WarehouseRow173 row;
    row.warehouse_id = warehouse.id;
    row.name = warehouse.name;
    row.kind = warehouse_kind_name173(warehouse.kind);
    row.site_area_milli_m2 = warehouse.site_area_milli_m2;
    row.refrigeration_load_milli_kw = warehouse.refrigeration_load_milli_kw;
    row.daily_dispatch_demand_milli_t =
        warehouse.daily_dispatch_demand_milli_t;
    row.node_count = distinct_nodes173(warehouse).size();
    row.link_count = distinct_links173(warehouse).size();
    row.pick_face_count =
        node_kind_count173(warehouse, NodeKind173::PickFace);
    row.mean_turnover_stage_milli =
        mean_turnover_stage173(warehouse);
    row.connectivity_permille =
        connectivity_permille173(warehouse);
    row.demand_ratio_permille =
        demand_ratio_permille173(warehouse);
    row.status = "ok";
    for (const Diagnostic173& diagnostic : diagnostics) {
      if (diagnostic.subject == warehouse.id &&
          diagnostic.index == i &&
          diagnostic.entity != "warehouses") {
        row.status = diagnostic_kind_name173(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(warehouse.id).second && row.status == "ok")
      row.status = "DuplicateWarehouseId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow173 {
  std::string warehouse_id;
  std::string link_id;
  std::string kind;
  std::string vehicle;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 0;
  std::int64_t surface_rating_milli_kpa = 0;
  std::int64_t goods_flow_milli_t_day = 0;
  std::string status;
};

inline std::vector<LinkRow173> link_rows173(
    const State173& state) {
  const std::vector<Diagnostic173> diagnostics =
      diagnostics173(state);
  std::vector<LinkRow173> rows;
  std::set<std::string> seen_warehouses;
  for (std::size_t i = 0; i < state.warehouses.size(); ++i) {
    const Warehouse173& warehouse = state.warehouses[i];
    const bool duplicate_warehouse =
        !seen_warehouses.insert(warehouse.id).second;
    for (std::size_t s = 0; s < warehouse.links.size(); ++s) {
      const Link173& link = warehouse.links[s];
      LinkRow173 row;
      row.warehouse_id = warehouse.id;
      row.link_id = link.id;
      row.kind = link_kind_name173(link.kind);
      row.vehicle = vehicle_name173(link.vehicle);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.surface_rating_milli_kpa = link.surface_rating_milli_kpa;
      row.goods_flow_milli_t_day = link.goods_flow_milli_t_day;
      row.status = duplicate_warehouse ? "DuplicateWarehouseId"
                                     : "ok";
      if (!duplicate_warehouse) {
        for (const Diagnostic173& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == warehouse.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name173(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow173 {
  std::string warehouse_id;
  std::string node_id;
  std::string kind;
  std::string cargo;
  std::int64_t turnover_stage_milli = 0;
  std::int64_t shelf_life_share_milli_permille = 0;
  std::int64_t turnover_need_milli_t_day = 0;
  std::int64_t cold_chain_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow173> node_rows173(
    const State173& state) {
  const std::vector<Diagnostic173> diagnostics =
      diagnostics173(state);
  std::vector<NodeRow173> rows;
  std::set<std::string> seen_warehouses;
  for (std::size_t i = 0; i < state.warehouses.size(); ++i) {
    const Warehouse173& warehouse = state.warehouses[i];
    const bool duplicate_warehouse =
        !seen_warehouses.insert(warehouse.id).second;
    for (std::size_t s = 0; s < warehouse.nodes.size(); ++s) {
      const Node173& node = warehouse.nodes[s];
      NodeRow173 row;
      row.warehouse_id = warehouse.id;
      row.node_id = node.id;
      row.kind = node_kind_name173(node.kind);
      row.cargo = cargo_name173(node.cargo);
      row.turnover_stage_milli = node.turnover_stage_milli;
      row.shelf_life_share_milli_permille =
          node.shelf_life_share_milli_permille;
      row.turnover_need_milli_t_day =
          node.turnover_need_milli_t_day;
      row.cold_chain_need_milli_hours_day =
          node.cold_chain_need_milli_hours_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_warehouse ? "DuplicateWarehouseId"
                                     : "ok";
      if (!duplicate_warehouse) {
        for (const Diagnostic173& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == warehouse.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name173(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary173 {
  std::size_t warehouse_count = 0;
  std::size_t distinct_warehouse_count = 0;
  std::size_t node_count = 0;     // distinct warehouses/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct warehouses (a
  // withheld warehouse still contributes its authored
  // numbers here, as in road167; the per-warehouse
  // evaluation is what withholds).
  std::int64_t total_daily_dispatch_demand_milli_t = 0;
  std::int64_t mean_daily_dispatch_demand_milli_t = 0;
  std::int64_t total_site_area_milli_m2 = 0;
  std::int64_t mean_site_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_goods_outbound_milli_t_day = 0;
  std::int64_t total_goods_inbound_milli_t_day = 0;
  std::int64_t total_handling_losses_milli_t_day = 0;
  std::int64_t total_stored_stock_milli_t = 0;
  std::int64_t total_storage_capacity_milli_t = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t pick_face_count = 0;
  std::size_t storage_rack_count = 0;
  std::int64_t mean_turnover_stage_milli = 0;
  std::int64_t total_turnover_need_milli_t_day = 0;
  std::size_t withheld_warehouse_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t warehouse_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary173 summary173(const State173& state) {
  Summary173 summary;
  summary.warehouse_count = state.warehouses.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t turnover_stage_sum = 0;
  std::set<std::string> seen;
  for (const Warehouse173& warehouse : state.warehouses) {
    if (!seen.insert(warehouse.id).second) continue;
    ++summary.distinct_warehouse_count;
    summary.node_count += distinct_nodes173(warehouse).size();
    summary.link_count +=
        distinct_links173(warehouse).size();
    summary.total_daily_dispatch_demand_milli_t +=
        warehouse.daily_dispatch_demand_milli_t;
    summary.total_site_area_milli_m2 +=
        warehouse.site_area_milli_m2;
    summary.total_length_milli_km += total_length173(warehouse);
    summary.total_goods_outbound_milli_t_day +=
        warehouse.goods_outbound_milli_t_day;
    summary.total_goods_inbound_milli_t_day +=
        warehouse.goods_inbound_milli_t_day;
    summary.total_handling_losses_milli_t_day +=
        warehouse.handling_losses_milli_t_day;
    for (const Node173* node : distinct_nodes173(warehouse)) {
      summary.total_stored_stock_milli_t +=
          node->stored_stock_milli_t;
      summary.total_storage_capacity_milli_t +=
          node->storage_capacity_milli_t;
    }
    temperature_sum += warehouse.temperature_milli_c;
    connectivity_sum += connectivity_permille173(warehouse);
    summary.pick_face_count +=
        node_kind_count173(warehouse, NodeKind173::PickFace);
    summary.storage_rack_count +=
        node_kind_count173(warehouse, NodeKind173::StorageRack);
    summary.total_turnover_need_milli_t_day +=
        total_turnover_need173(warehouse);
    for (const Node173* node : distinct_nodes173(warehouse))
      if (node->kind == NodeKind173::StorageRack)
        turnover_stage_sum += node->turnover_stage_milli;
    if (evaluate_warehouse173(state, warehouse.id).withheld)
      ++summary.withheld_warehouse_count;
  }
  if (summary.distinct_warehouse_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_warehouse_count);
    summary.mean_daily_dispatch_demand_milli_t =
        summary.total_daily_dispatch_demand_milli_t / distinct;
    summary.mean_site_area_milli_m2 =
        summary.total_site_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.storage_rack_count > 0)
    summary.mean_turnover_stage_milli =
        turnover_stage_sum /
        static_cast<std::int64_t>(summary.storage_rack_count);
  const std::vector<Diagnostic173> diagnostics =
      diagnostics173(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic173& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind173::CapacityExceeded)
      ++summary.capacity_count;
    else if (diagnostic.entity == "link")
      ++summary.link_diag_count;
    else if (diagnostic.entity == "node")
      ++summary.node_diag_count;
    else
      ++summary.warehouse_diag_count;
  }
  summary.status = diagnostics.empty() ? "ok" : "diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Eleven warehouse rows / ten distinct, 60 distinct
// nodes, 50 distinct links, exactly six
// diagnostics: broken_link authors a zero length
// on its trunk_line link (ParameterOutOfRange);
// automationless_depot authors a automation
// share under the depot window
// (WarehouseKindConflict); imbalanced_cross_dock
// authors goods inbound above goods outbound
// plus handling losses (InventoryImbalance);
// dangling_cross_dock authors a spur_line link
// into a node that does not
// exist (DanglingNode); disconnected_cross_dock
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_regional_hub row stands last
// (DuplicateWarehouseId). north_regional_hub,
// coastal_cross_dock, station_depot,
// village_bulk_silo and automated_hall are clean.
// Known total daily dispatch demand 380000000
// milli t, mean daily dispatch demand 38000000,
// total site area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct warehouses; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the automation share
// into the depot window, rebalances
// goods outbound to goods inbound minus handling losses
// losses, repoints the dangling spur_line at
// the dock node, authors a placeholder
// connector_line link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten warehouses, 60 nodes, 51 links,
// total length 219001 milli km, total
// goods outbound 390000000 milli t per day,
// mean connectivity 856 permille.
inline State173 make_demo_state173() {
  State173 state;
  state.capacity = 64;
  state.max_nodes_per_warehouse = 128;
  state.max_links_per_warehouse = 256;
  state.max_total_length_per_warehouse = 100000000;

  // Standard six-node / five-link warehouse:
  // dock, hazmat_cell, cold_room,
  // pick_face, storage_rack (general cargo,
  // stored turnover stage),
  // storage_rack and charge_bay nodes; trunk_line,
  // cold_chain_line, feeder_line (trunk_line outside
  // feeder_line warehouse kinds), connector and
  // spur_line links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, WarehouseKind173 kind,
                           std::int64_t pressure,
                           std::int64_t area,
                           std::int64_t refrigeration_load,
                           std::int64_t demand,
                           std::int64_t capacity,
                           std::int64_t inbound,
                           std::int64_t goods_outbound,
                           std::int64_t handling_losses,
                           std::int64_t automation,
                           std::int64_t temperature) {
    Warehouse173 warehouse = make_warehouse173(
        id, id, kind, pressure, area, refrigeration_load, demand,
        capacity, inbound, goods_outbound, handling_losses, automation,
        temperature);
    const bool feeder_line_ok =
        kind == WarehouseKind173::CrossDock ||
        kind == WarehouseKind173::Depot ||
        kind == WarehouseKind173::BulkSilo ||
        kind == WarehouseKind173::Bonded;
    const bool automated = kind == WarehouseKind173::Automated;
    const std::int64_t share = automated ? 10000 : 20000;
    const std::int64_t handling_loss = 1000000 * share / 1000000;
    const Vehicle173 main_vehicle =
        automated ? Vehicle173::AgvLane
             : (kind == WarehouseKind173::RegionalHub
                    ? Vehicle173::ForkliftLane
                    : Vehicle173::RoadTruck);
    const Vehicle173 connector_vehicle =
        automated ? Vehicle173::AgvLane : Vehicle173::ForkliftLane;
    warehouse.nodes.push_back(make_node173(
        "dock_node", "Dock", NodeKind173::Dock,
        -12000000, 0, pressure, 5000000, 4000000));
    warehouse.nodes.push_back(make_node173(
        "hazmat_cell_node", "Hazmat cell", NodeKind173::HazmatCell,
        -4000000, 0, pressure, 6000000, 0));
    warehouse.nodes.push_back(make_node173(
        "cold_room_node", "Cold room",
        NodeKind173::ColdRoom, 0, 0, pressure, 4000000, 0));
    warehouse.nodes.push_back(make_node173(
        "pick_face", "Pick face", NodeKind173::PickFace, 6000000, 0,
        pressure, 3000000, -2500000));
    warehouse.nodes.push_back(make_node173(
        "storage_rack_node", "Storage rack", NodeKind173::StorageRack,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    warehouse.nodes.push_back(make_node173(
        "charge_bay_node", "Charge bay", NodeKind173::ChargeBay, 10000000,
        0, pressure, 1000000, 0));
    warehouse.links.push_back(make_link173(
        "inbound_main", "Dock trunk line", LinkKind173::TrunkLine,
        main_vehicle, "dock_node", "hazmat_cell_node", 12000, 2000,
        70000, pressure, share, 1000000, 2000000, handling_loss));
    warehouse.links.push_back(make_link173(
        "cold_chain_line", "Cold chain line",
        LinkKind173::ColdChainLine,
        automated ? Vehicle173::AgvLane : Vehicle173::ConveyorBelt,
        "hazmat_cell_node", "cold_room_node", 2000, 2000, 70000, pressure,
        share, 1000000, 2000000, handling_loss));
    warehouse.links.push_back(make_link173(
        "pick_feed", "Pick feed",
        feeder_line_ok ? LinkKind173::FeederLine : LinkKind173::TrunkLine,
        main_vehicle, "cold_room_node", "pick_face", 5000, 2000,
        70000, pressure, share, 1000000, 2000000, handling_loss));
    warehouse.links.push_back(make_link173(
        "storage_rack_tie", "Storage rack connector", LinkKind173::ConnectorLine,
        connector_vehicle, "hazmat_cell_node", "storage_rack_node", 3000, 2000,
        70000, pressure, share, 1000000, 2000000, handling_loss));
    warehouse.links.push_back(make_link173(
        "charge_bay_spur", "Charge bay spur", LinkKind173::SpurLine,
        automated ? Vehicle173::AgvLane
             : (kind == WarehouseKind173::RegionalHub
                    ? Vehicle173::RailTrack
                    : Vehicle173::RoadTruck),
        "pick_face", "charge_bay_node", 1000, 2000, 70000, pressure,
        share, 1000000, 2000000, handling_loss));
    return warehouse;
  };

  Warehouse173 north = standard(
      "north_regional_hub", WarehouseKind173::RegionalHub, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Warehouse173 city = standard(
      "coastal_cross_dock", WarehouseKind173::CrossDock, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Warehouse173 campus = standard(
      "station_depot", WarehouseKind173::Depot, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Warehouse173 village = standard(
      "village_bulk_silo", WarehouseKind173::BulkSilo, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Warehouse173 automated_hall = standard(
      "automated_hall", WarehouseKind173::Automated, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Warehouse173 broken = standard(
      "broken_link", WarehouseKind173::CrossDock, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Warehouse173 automationless = standard(
      "automationless_depot", WarehouseKind173::Depot, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Warehouse173 imbalanced = standard(
      "imbalanced_cross_dock", WarehouseKind173::CrossDock,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Warehouse173 dangling = standard(
      "dangling_cross_dock", WarehouseKind173::CrossDock,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link173(
      "ghost_spur", "Ghost spur", LinkKind173::SpurLine,
      Vehicle173::RoadTruck, "hazmat_cell_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Warehouse173 split = standard(
      "disconnected_cross_dock", WarehouseKind173::CrossDock,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: dock/hazmat cell/cold_room and
  // pick_face/storage_rack/charge_bay (the
  // dangling warehouse carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "pick_face";
  split.links[2].to_node = "storage_rack_node";
  split.links[3].from_node = "storage_rack_node";
  split.links[3].to_node = "charge_bay_node";

  state.warehouses.push_back(north);
  state.warehouses.push_back(city);
  state.warehouses.push_back(campus);
  state.warehouses.push_back(village);
  state.warehouses.push_back(automated_hall);
  state.warehouses.push_back(broken);
  state.warehouses.push_back(automationless);
  state.warehouses.push_back(imbalanced);
  state.warehouses.push_back(dangling);
  state.warehouses.push_back(split);
  state.warehouses.push_back(north);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte173(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text173(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte173(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text173(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte173(static_cast<unsigned char>(c)))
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
    if (safe_byte173(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines173(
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
inline std::vector<std::string> split_fields173(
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
inline bool field_value173(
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
inline bool parse_u64_173(const std::string& text,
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
inline bool parse_i64_173(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_173(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag173(const std::string& text, bool* out) {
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
inline std::string malformed173(const std::string& where) {
  return err173("Malformed", where);
}
inline bool warehouse_kind_from173(const std::string& name,
                             WarehouseKind173* out) {
  const WarehouseKind173 all[] = {
      WarehouseKind173::RegionalHub,   WarehouseKind173::CrossDock,
      WarehouseKind173::Depot, WarehouseKind173::BulkSilo,
      WarehouseKind173::Hazmat,     WarehouseKind173::Automated,
      WarehouseKind173::Bonded,    WarehouseKind173::ColdChain};
  for (WarehouseKind173 value : all)
    if (name == warehouse_kind_name173(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from173(const std::string& name,
                              NodeKind173* out) {
  const NodeKind173 all[] = {
      NodeKind173::SortHub,    NodeKind173::ChargeBay,
      NodeKind173::ColdRoom,      NodeKind173::BulkBay,
      NodeKind173::HazmatCell, NodeKind173::Dock,
      NodeKind173::PickFace,      NodeKind173::StorageRack};
  for (NodeKind173 value : all)
    if (name == node_kind_name173(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from173(const std::string& name,
                                 LinkKind173* out) {
  const LinkKind173 all[] = {
      LinkKind173::TrunkLine, LinkKind173::FeederLine,
      LinkKind173::ConnectorLine, LinkKind173::ColdChainLine,
      LinkKind173::BulkTransferLine,   LinkKind173::SpurLine};
  for (LinkKind173 value : all)
    if (name == link_kind_name173(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool vehicle_from173(const std::string& name,
                            Vehicle173* out) {
  const Vehicle173 all[] = {
      Vehicle173::RoadTruck, Vehicle173::ConveyorBelt,
      Vehicle173::ForkliftLane,  Vehicle173::RailTrack,
      Vehicle173::AgvLane,    Vehicle173::Pipeline};
  for (Vehicle173 value : all)
    if (name == vehicle_name173(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool cargo_from173(const std::string& name,
                         Cargo173* out) {
  const Cargo173 all[] = {
      Cargo173::Empty,   Cargo173::General,
      Cargo173::HighValue,     Cargo173::Perishable,
      Cargo173::Frozen,  Cargo173::HazmatCargo,
      Cargo173::BulkLiquid, Cargo173::Oversize};
  for (Cargo173 value : all)
    if (name == cargo_name173(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link173(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed173(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_173(link.substr(prefix.size()), &parsed)) {
    *error = malformed173(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed173(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize173(const State173& state) {
  std::string out = "weftforge-logistics173 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_nodes_per_warehouse=" +
         std::to_string(state.max_nodes_per_warehouse);
  out += " max_links_per_warehouse=" +
         std::to_string(state.max_links_per_warehouse);
  out += " max_total_length_per_warehouse=" +
         std::to_string(state.max_total_length_per_warehouse);
  out += "\n";
  out += "warehouses count=" +
         std::to_string(state.warehouses.size()) + "\n";
  for (const Warehouse173& warehouse : state.warehouses) {
    out += "warehouse id=" + warehouse.id;
    out += " name=" + detail::encode_text173(warehouse.name);
    out += " warehouse_kind=";
    out += warehouse_kind_name173(warehouse.kind);
    out += " floor_pressure_milli_kpa=" +
           std::to_string(warehouse.floor_pressure_milli_kpa);
    out += " site_area_milli_m2=" +
           std::to_string(warehouse.site_area_milli_m2);
    out += " refrigeration_load_milli_kw=" +
           std::to_string(warehouse.refrigeration_load_milli_kw);
    out += " daily_dispatch_demand_milli_t=" +
           std::to_string(warehouse.daily_dispatch_demand_milli_t);
    out += " daily_throughput_capacity_milli_t=" +
           std::to_string(
               warehouse.daily_throughput_capacity_milli_t);
    out += " goods_inbound_milli_t_day=" +
           std::to_string(warehouse.goods_inbound_milli_t_day);
    out += " goods_outbound_milli_t_day=" +
           std::to_string(warehouse.goods_outbound_milli_t_day);
    out += " handling_losses_milli_t_day=" +
           std::to_string(warehouse.handling_losses_milli_t_day);
    out += " automation_share_milli_permille=" +
           std::to_string(warehouse.automation_share_milli_permille);
    out += " temperature_milli_c=" +
           std::to_string(warehouse.temperature_milli_c);
    out += " nodes=" + std::to_string(warehouse.nodes.size());
    out += " links=" +
           std::to_string(warehouse.links.size());
    out += "\n";
    for (const Node173& node : warehouse.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text173(node.name);
      out += " kind=";
      out += node_kind_name173(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " shelf_life_share_milli_permille=" +
             std::to_string(node.shelf_life_share_milli_permille);
      out += " line_capacity_milli_t_day=" +
             std::to_string(node.line_capacity_milli_t_day);
      out += " net_goods_flow_milli_t_day=" +
             std::to_string(node.net_goods_flow_milli_t_day);
      out += " stored_stock_milli_t=" +
             std::to_string(node.stored_stock_milli_t);
      out += " storage_capacity_milli_t=" +
             std::to_string(node.storage_capacity_milli_t);
      out += " cargo=";
      out += cargo_name173(node.cargo);
      out += " turnover_stage_milli=" +
             std::to_string(node.turnover_stage_milli);
      out += " turnover_need_milli_t_day=" +
             std::to_string(node.turnover_need_milli_t_day);
      out += " cold_chain_need_milli_hours_day=" +
             std::to_string(
                 node.cold_chain_need_milli_hours_day);
      out += " temp_min_milli_c=" +
             std::to_string(node.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(node.temp_max_milli_c);
      out += "\n";
    }
    for (const Link173& link : warehouse.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text173(link.name);
      out += " kind=";
      out += link_kind_name173(link.kind);
      out += " vehicle=";
      out += vehicle_name173(link.vehicle);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " checkpoint_count_milli=" +
             std::to_string(link.checkpoint_count_milli);
      out += " lane_section_milli_m2=" +
             std::to_string(link.lane_section_milli_m2);
      out += " surface_rating_milli_kpa=" +
             std::to_string(link.surface_rating_milli_kpa);
      out += " loss_share_milli_permille=" +
             std::to_string(link.loss_share_milli_permille);
      out += " goods_flow_milli_t_day=" +
             std::to_string(link.goods_flow_milli_t_day);
      out += " line_capacity_milli_t_day=" +
             std::to_string(link.line_capacity_milli_t_day);
      out += " handling_loss_milli_t_day=" +
             std::to_string(link.handling_loss_milli_t_day);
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
inline std::string deserialize173(const std::string& text,
                                  State173* target) {
  if (target == nullptr)
    return detail::err173("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines173(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-logistics173 1")
    return detail::malformed173("header");
  State173 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields173(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value173(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value173(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value173(fields, 3,
                                "max_nodes_per_warehouse",
                                &max_nodes) ||
        !detail::field_value173(fields, 4,
                                "max_links_per_warehouse",
                                &max_links) ||
        !detail::field_value173(
            fields, 5, "max_total_length_per_warehouse",
            &max_length))
      return detail::malformed173("settings");
    bool authored_only = false;
    if (!detail::parse_flag173(authored, &authored_only))
      return detail::malformed173("settings_authored_only");
    if (!authored_only)
      return detail::err173("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_173(capacity, &parsed) ||
        parsed > kMaxWarehouses173)
      return detail::malformed173("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_173(max_nodes, &parsed) ||
        parsed > kMaxNodesPerWarehouse173)
      return detail::malformed173("settings_max_nodes");
    candidate.max_nodes_per_warehouse =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_173(max_links, &parsed) ||
        parsed > kMaxLinksPerWarehouse173)
      return detail::malformed173("settings_max_links");
    candidate.max_links_per_warehouse =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_173(
            max_length, &candidate.max_total_length_per_warehouse))
      return detail::malformed173("settings_max_length");
  }
  std::size_t warehouse_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link173(next(), "warehouses",
                                     kMaxWarehouses173,
                                     &warehouse_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < warehouse_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields173(next());
    if (fields.size() != 16 || fields[0] != "warehouse")
      return detail::malformed173("warehouse_shape");
    Warehouse173 warehouse;
    std::string value;
    if (!detail::field_value173(fields, 1, "id", &warehouse.id))
      return detail::malformed173("warehouse_id_field");
    if (!detail::field_value173(fields, 2, "name", &value) ||
        !detail::decode_text173(value, &warehouse.name))
      return detail::malformed173("warehouse_name_escape");
    if (!detail::field_value173(fields, 3, "warehouse_kind",
                                &value) ||
        !detail::warehouse_kind_from173(value, &warehouse.kind))
      return detail::malformed173("warehouse_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value173(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_173(value, out);
    };
    if (!number(4, "floor_pressure_milli_kpa",
                &warehouse.floor_pressure_milli_kpa))
      return detail::malformed173("warehouse_floor_pressure");
    if (!number(5, "site_area_milli_m2",
                &warehouse.site_area_milli_m2))
      return detail::malformed173("warehouse_site_area");
    if (!number(6, "refrigeration_load_milli_kw",
                &warehouse.refrigeration_load_milli_kw))
      return detail::malformed173("warehouse_annual_refrigeration_load");
    if (!number(7, "daily_dispatch_demand_milli_t",
                &warehouse.daily_dispatch_demand_milli_t))
      return detail::malformed173("warehouse_daily_dispatch_demand");
    if (!number(8, "daily_throughput_capacity_milli_t",
                &warehouse.daily_throughput_capacity_milli_t))
      return detail::malformed173("warehouse_daily_throughput_capacity");
    if (!number(9, "goods_inbound_milli_t_day",
                &warehouse.goods_inbound_milli_t_day))
      return detail::malformed173("warehouse_goods_inbound");
    if (!number(10, "goods_outbound_milli_t_day",
                &warehouse.goods_outbound_milli_t_day))
      return detail::malformed173("warehouse_goods_outbound");
    if (!number(11, "handling_losses_milli_t_day",
                &warehouse.handling_losses_milli_t_day))
      return detail::malformed173("warehouse_handling_losses");
    if (!number(12, "automation_share_milli_permille",
                &warehouse.automation_share_milli_permille))
      return detail::malformed173("warehouse_automation_share");
    if (!number(13, "temperature_milli_c",
                &warehouse.temperature_milli_c))
      return detail::malformed173("warehouse_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value173(fields, 14, "nodes", &value) ||
        !detail::parse_u64_173(value, &node_count) ||
        node_count > kMaxNodesPerWarehouse173)
      return detail::malformed173("warehouse_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value173(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_173(value, &link_count) ||
        link_count > kMaxLinksPerWarehouse173)
      return detail::malformed173("warehouse_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields173(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed173("node_shape");
      Node173 node;
      if (!detail::field_value173(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed173("node_id_field");
      if (!detail::field_value173(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text173(value, &node.name))
        return detail::malformed173("node_name_escape");
      if (!detail::field_value173(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from173(value, &node.kind))
        return detail::malformed173("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value173(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_173(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed173("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed173("node_y");
      if (!node_number(6, "shelf_life_share_milli_permille",
                       &node.shelf_life_share_milli_permille))
        return detail::malformed173("node_shelf_life_share");
      if (!node_number(7, "line_capacity_milli_t_day",
                       &node.line_capacity_milli_t_day))
        return detail::malformed173("node_flow_capacity");
      if (!node_number(8, "net_goods_flow_milli_t_day",
                       &node.net_goods_flow_milli_t_day))
        return detail::malformed173("node_net_flow");
      if (!node_number(9, "stored_stock_milli_t",
                       &node.stored_stock_milli_t))
        return detail::malformed173("node_stored_stock");
      if (!node_number(10, "storage_capacity_milli_t",
                       &node.storage_capacity_milli_t))
        return detail::malformed173("node_storage_capacity");
      if (!detail::field_value173(node_fields, 11, "cargo",
                                  &value) ||
          !detail::cargo_from173(value, &node.cargo))
        return detail::malformed173("node_cargo");
      if (!node_number(12, "turnover_stage_milli",
                       &node.turnover_stage_milli))
        return detail::malformed173("node_turnover_stage");
      if (!node_number(13, "turnover_need_milli_t_day",
                       &node.turnover_need_milli_t_day))
        return detail::malformed173("node_turnover_need");
      if (!node_number(14, "cold_chain_need_milli_hours_day",
                       &node.cold_chain_need_milli_hours_day))
        return detail::malformed173("node_cold_chain_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed173("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed173("node_temp_max");
      warehouse.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields173(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed173("link_shape");
      Link173 link;
      if (!detail::field_value173(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed173("link_id_field");
      if (!detail::field_value173(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text173(value, &link.name))
        return detail::malformed173("link_name_escape");
      if (!detail::field_value173(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from173(value, &link.kind))
        return detail::malformed173("link_kind");
      if (!detail::field_value173(link_fields, 4, "vehicle",
                                  &value) ||
          !detail::vehicle_from173(value, &link.vehicle))
        return detail::malformed173("link_vehicle");
      if (!detail::field_value173(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed173("link_from_node_field");
      if (!detail::field_value173(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed173("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value173(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_173(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed173("link_length");
      if (!link_number(8, "checkpoint_count_milli",
                          &link.checkpoint_count_milli))
        return detail::malformed173("link_checkpoint_count");
      if (!link_number(9, "lane_section_milli_m2",
                          &link.lane_section_milli_m2))
        return detail::malformed173("link_section");
      if (!link_number(10, "surface_rating_milli_kpa",
                          &link.surface_rating_milli_kpa))
        return detail::malformed173("link_pressure_rating");
      if (!link_number(11, "loss_share_milli_permille",
                          &link.loss_share_milli_permille))
        return detail::malformed173("link_handling_loss_share");
      if (!link_number(12, "goods_flow_milli_t_day",
                          &link.goods_flow_milli_t_day))
        return detail::malformed173("link_flow");
      if (!link_number(13, "line_capacity_milli_t_day",
                          &link.line_capacity_milli_t_day))
        return detail::malformed173("link_flow_capacity");
      if (!link_number(14, "handling_loss_milli_t_day",
                          &link.handling_loss_milli_t_day))
        return detail::malformed173("link_handling_loss");
      warehouse.links.push_back(link);
    }
    candidate.warehouses.push_back(warehouse);
  }
  if (next() != "end") return detail::malformed173("missing_end");
  if (at != links.size()) return detail::malformed173("trailing");
  const std::string error = validate_state173(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity173(
    const Diagnostic173& diagnostic) {
  return std::string(diagnostic_kind_name173(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit173(State173* state,
                             State173 candidate) {
  const std::string error = validate_state173(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic173& diagnostic : diagnostics173(*state))
    ++before[diagnostic_identity173(diagnostic)];
  for (const Diagnostic173& diagnostic :
       diagnostics173(candidate)) {
    const std::string identity =
        diagnostic_identity173(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err173("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Warehouse173* mutable_warehouse173(State173* state,
                                      const std::string& id) {
  for (Warehouse173& warehouse : state->warehouses)
    if (warehouse.id == id) return &warehouse;
  return nullptr;
}
inline Node173* mutable_node173(Warehouse173* warehouse,
                                const std::string& node_id) {
  for (Node173& node : warehouse->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link173* mutable_link173(
    Warehouse173* warehouse, const std::string& link_id) {
  for (Link173& link : warehouse->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string warehouse_unknown173(const std::string& id) {
  return err173("WarehouseUnknown", "warehouse=" + id);
}
inline std::string node_unknown173(const std::string& id,
                                   const std::string& node_id) {
  return err173("NodeUnknown",
                "warehouse=" + id + ":node=" + node_id);
}
inline std::string link_unknown173(
    const std::string& id, const std::string& link_id) {
  return err173("LinkUnknown",
                "warehouse=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_warehouse173(State173* state,
                                  const Warehouse173& warehouse) {
  if (state == nullptr)
    return detail::err173("NullTarget", "add_warehouse");
  State173 candidate = *state;
  candidate.warehouses.push_back(warehouse);
  return detail::commit173(state, std::move(candidate));
}

inline std::string remove_warehouse173(State173* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err173("NullTarget", "remove_warehouse");
  if (state->find_warehouse(id) == nullptr)
    return detail::warehouse_unknown173(id);
  State173 candidate = *state;
  candidate.warehouses.erase(
      std::remove_if(candidate.warehouses.begin(),
                     candidate.warehouses.end(),
                     [&id](const Warehouse173& warehouse) {
                       return warehouse.id == id;
                     }),
      candidate.warehouses.end());
  return detail::commit173(state, std::move(candidate));
}

inline std::string rename_warehouse_id173(
    State173* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err173("NullTarget", "rename_warehouse_id");
  if (state->find_warehouse(id) == nullptr)
    return detail::warehouse_unknown173(id);
  State173 candidate = *state;
  detail::mutable_warehouse173(&candidate, id)->id = new_id;
  return detail::commit173(state, std::move(candidate));
}

inline std::string set_warehouse_name173(State173* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err173("NullTarget", "set_warehouse_name");
  if (state->find_warehouse(id) == nullptr)
    return detail::warehouse_unknown173(id);
  State173 candidate = *state;
  detail::mutable_warehouse173(&candidate, id)->name = name;
  return detail::commit173(state, std::move(candidate));
}

// Warehouse kind and every warehouse parameter atomically,
// so no intermediate WarehouseKindConflict or
// InventoryImbalance is created.
inline std::string set_warehouse_params173(
    State173* state, const std::string& id, WarehouseKind173 kind,
    std::int64_t floor_pressure_milli_kpa,
    std::int64_t site_area_milli_m2,
    std::int64_t refrigeration_load_milli_kw,
    std::int64_t daily_dispatch_demand_milli_t,
    std::int64_t daily_throughput_capacity_milli_t,
    std::int64_t goods_inbound_milli_t_day,
    std::int64_t goods_outbound_milli_t_day,
    std::int64_t handling_losses_milli_t_day,
    std::int64_t automation_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err173("NullTarget", "set_warehouse_params");
  if (state->find_warehouse(id) == nullptr)
    return detail::warehouse_unknown173(id);
  State173 candidate = *state;
  Warehouse173* warehouse = detail::mutable_warehouse173(&candidate, id);
  warehouse->kind = kind;
  warehouse->floor_pressure_milli_kpa = floor_pressure_milli_kpa;
  warehouse->site_area_milli_m2 = site_area_milli_m2;
  warehouse->refrigeration_load_milli_kw = refrigeration_load_milli_kw;
  warehouse->daily_dispatch_demand_milli_t =
      daily_dispatch_demand_milli_t;
  warehouse->daily_throughput_capacity_milli_t =
      daily_throughput_capacity_milli_t;
  warehouse->goods_inbound_milli_t_day = goods_inbound_milli_t_day;
  warehouse->goods_outbound_milli_t_day = goods_outbound_milli_t_day;
  warehouse->handling_losses_milli_t_day =
      handling_losses_milli_t_day;
  warehouse->automation_share_milli_permille =
      automation_share_milli_permille;
  warehouse->temperature_milli_c = temperature_milli_c;
  return detail::commit173(state, std::move(candidate));
}

inline std::string add_node173(State173* state,
                               const std::string& warehouse_id,
                               const Node173& node) {
  if (state == nullptr)
    return detail::err173("NullTarget", "add_node");
  if (state->find_warehouse(warehouse_id) == nullptr)
    return detail::warehouse_unknown173(warehouse_id);
  State173 candidate = *state;
  detail::mutable_warehouse173(&candidate, warehouse_id)
      ->nodes.push_back(node);
  return detail::commit173(state, std::move(candidate));
}

inline std::string remove_node173(State173* state,
                                  const std::string& warehouse_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err173("NullTarget", "remove_node");
  const Warehouse173* warehouse = state->find_warehouse(warehouse_id);
  if (warehouse == nullptr)
    return detail::warehouse_unknown173(warehouse_id);
  if (warehouse->find_node(node_id) == nullptr)
    return detail::node_unknown173(warehouse_id, node_id);
  State173 candidate = *state;
  Warehouse173* target =
      detail::mutable_warehouse173(&candidate, warehouse_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node173& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit173(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same warehouse, in the
// same candidate.
inline std::string rename_node_id173(
    State173* state, const std::string& warehouse_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err173("NullTarget", "rename_node_id");
  const Warehouse173* warehouse = state->find_warehouse(warehouse_id);
  if (warehouse == nullptr)
    return detail::warehouse_unknown173(warehouse_id);
  if (warehouse->find_node(node_id) == nullptr)
    return detail::node_unknown173(warehouse_id, node_id);
  State173 candidate = *state;
  Warehouse173* target =
      detail::mutable_warehouse173(&candidate, warehouse_id);
  detail::mutable_node173(target, node_id)->id = new_id;
  for (Link173& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit173(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node173(State173* state,
                               const std::string& warehouse_id,
                               const Node173& node) {
  if (state == nullptr)
    return detail::err173("NullTarget", "set_node");
  const Warehouse173* warehouse = state->find_warehouse(warehouse_id);
  if (warehouse == nullptr)
    return detail::warehouse_unknown173(warehouse_id);
  if (warehouse->find_node(node.id) == nullptr)
    return detail::node_unknown173(warehouse_id, node.id);
  State173 candidate = *state;
  *detail::mutable_node173(
      detail::mutable_warehouse173(&candidate, warehouse_id),
      node.id) = node;
  return detail::commit173(state, std::move(candidate));
}

inline std::string add_link173(State173* state,
                                  const std::string& warehouse_id,
                                  const Link173& link) {
  if (state == nullptr)
    return detail::err173("NullTarget", "add_link");
  if (state->find_warehouse(warehouse_id) == nullptr)
    return detail::warehouse_unknown173(warehouse_id);
  State173 candidate = *state;
  detail::mutable_warehouse173(&candidate, warehouse_id)
      ->links.push_back(link);
  return detail::commit173(state, std::move(candidate));
}

inline std::string remove_link173(
    State173* state, const std::string& warehouse_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err173("NullTarget", "remove_link");
  const Warehouse173* warehouse = state->find_warehouse(warehouse_id);
  if (warehouse == nullptr)
    return detail::warehouse_unknown173(warehouse_id);
  if (warehouse->find_link(link_id) == nullptr)
    return detail::link_unknown173(warehouse_id, link_id);
  State173 candidate = *state;
  Warehouse173* target =
      detail::mutable_warehouse173(&candidate, warehouse_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link173& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit173(state, std::move(candidate));
}

inline std::string rename_link_id173(
    State173* state, const std::string& warehouse_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err173("NullTarget", "rename_link_id");
  const Warehouse173* warehouse = state->find_warehouse(warehouse_id);
  if (warehouse == nullptr)
    return detail::warehouse_unknown173(warehouse_id);
  if (warehouse->find_link(link_id) == nullptr)
    return detail::link_unknown173(warehouse_id, link_id);
  State173 candidate = *state;
  detail::mutable_link173(
      detail::mutable_warehouse173(&candidate, warehouse_id),
      link_id)
      ->id = new_id;
  return detail::commit173(state, std::move(candidate));
}

// Kind, vehicle, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or LossConflict is
// created.
inline std::string set_link173(State173* state,
                                  const std::string& warehouse_id,
                                  const Link173& link) {
  if (state == nullptr)
    return detail::err173("NullTarget", "set_link");
  const Warehouse173* warehouse = state->find_warehouse(warehouse_id);
  if (warehouse == nullptr)
    return detail::warehouse_unknown173(warehouse_id);
  if (warehouse->find_link(link.id) == nullptr)
    return detail::link_unknown173(warehouse_id, link.id);
  State173 candidate = *state;
  *detail::mutable_link173(
      detail::mutable_warehouse173(&candidate, warehouse_id),
      link.id) = link;
  return detail::commit173(state, std::move(candidate));
}

inline std::string swap_link173(State173* state,
                                   const std::string& warehouse_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err173("NullTarget", "swap_link");
  const Warehouse173* warehouse = state->find_warehouse(warehouse_id);
  if (warehouse == nullptr)
    return detail::warehouse_unknown173(warehouse_id);
  if (warehouse->find_link(first_id) == nullptr)
    return detail::link_unknown173(warehouse_id, first_id);
  if (warehouse->find_link(second_id) == nullptr)
    return detail::link_unknown173(warehouse_id, second_id);
  State173 candidate = *state;
  Warehouse173* target =
      detail::mutable_warehouse173(&candidate, warehouse_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit173(state, std::move(candidate));
}

inline std::string set_capacity173(State173* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err173("NullTarget", "set_capacity");
  State173 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit173(state, std::move(candidate));
}

inline std::string set_limits173(
    State173* state, std::size_t max_nodes_per_warehouse,
    std::size_t max_links_per_warehouse,
    std::int64_t max_total_length_per_warehouse) {
  if (state == nullptr)
    return detail::err173("NullTarget", "set_limits");
  State173 candidate = *state;
  candidate.max_nodes_per_warehouse = max_nodes_per_warehouse;
  candidate.max_links_per_warehouse = max_links_per_warehouse;
  candidate.max_total_length_per_warehouse =
      max_total_length_per_warehouse;
  return detail::commit173(state, std::move(candidate));
}

inline std::string load_demo173(State173* state) {
  if (state == nullptr)
    return detail::err173("NullTarget", "load_demo");
  State173 candidate = make_demo_state173();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear173(State173* state) {
  if (state == nullptr)
    return detail::err173("NullTarget", "clear");
  State173 candidate = *state;
  candidate.warehouses.clear();
  return detail::commit173(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a warehouse_kind clamp unbalancing flow, a
// link clamp breaking loss time, a connector
// landing on a charge_bay) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* warehouse_field173(
    Warehouse173* warehouse, const std::string& field) {
  if (field == "floor_pressure_milli_kpa")
    return &warehouse->floor_pressure_milli_kpa;
  if (field == "site_area_milli_m2")
    return &warehouse->site_area_milli_m2;
  if (field == "refrigeration_load_milli_kw")
    return &warehouse->refrigeration_load_milli_kw;
  if (field == "daily_dispatch_demand_milli_t")
    return &warehouse->daily_dispatch_demand_milli_t;
  if (field == "daily_throughput_capacity_milli_t")
    return &warehouse->daily_throughput_capacity_milli_t;
  if (field == "goods_inbound_milli_t_day")
    return &warehouse->goods_inbound_milli_t_day;
  if (field == "goods_outbound_milli_t_day")
    return &warehouse->goods_outbound_milli_t_day;
  if (field == "handling_losses_milli_t_day")
    return &warehouse->handling_losses_milli_t_day;
  if (field == "automation_share_milli_permille")
    return &warehouse->automation_share_milli_permille;
  if (field == "temperature_milli_c")
    return &warehouse->temperature_milli_c;
  return nullptr;
}
inline std::int64_t* node_field173(Node173* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "shelf_life_share_milli_permille")
    return &node->shelf_life_share_milli_permille;
  if (field == "line_capacity_milli_t_day")
    return &node->line_capacity_milli_t_day;
  if (field == "net_goods_flow_milli_t_day")
    return &node->net_goods_flow_milli_t_day;
  if (field == "stored_stock_milli_t")
    return &node->stored_stock_milli_t;
  if (field == "storage_capacity_milli_t")
    return &node->storage_capacity_milli_t;
  if (field == "turnover_stage_milli")
    return &node->turnover_stage_milli;
  if (field == "turnover_need_milli_t_day")
    return &node->turnover_need_milli_t_day;
  if (field == "cold_chain_need_milli_hours_day")
    return &node->cold_chain_need_milli_hours_day;
  if (field == "temp_min_milli_c")
    return &node->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &node->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* link_field173(
    Link173* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "checkpoint_count_milli")
    return &link->checkpoint_count_milli;
  if (field == "lane_section_milli_m2") return &link->lane_section_milli_m2;
  if (field == "surface_rating_milli_kpa")
    return &link->surface_rating_milli_kpa;
  if (field == "loss_share_milli_permille")
    return &link->loss_share_milli_permille;
  if (field == "goods_flow_milli_t_day")
    return &link->goods_flow_milli_t_day;
  if (field == "line_capacity_milli_t_day")
    return &link->line_capacity_milli_t_day;
  if (field == "handling_loss_milli_t_day")
    return &link->handling_loss_milli_t_day;
  return nullptr;
}
// Rebalance authored goods exactly: goods outbound
// use takes goods inbound minus handling losses;
// handling losses above goods inbound are trimmed to
// goods inbound with zero goods outbound.
inline void rebalance_inventory173(Warehouse173* warehouse) {
  warehouse->goods_inbound_milli_t_day = clamp173(
      warehouse->goods_inbound_milli_t_day, 0,
      kMaxGoodsMilliTDay173);
  warehouse->handling_losses_milli_t_day = clamp173(
      warehouse->handling_losses_milli_t_day, 0,
      kMaxGoodsMilliTDay173);
  if (warehouse->handling_losses_milli_t_day >
      warehouse->goods_inbound_milli_t_day)
    warehouse->handling_losses_milli_t_day =
        warehouse->goods_inbound_milli_t_day;
  warehouse->goods_outbound_milli_t_day =
      warehouse->goods_inbound_milli_t_day -
      warehouse->handling_losses_milli_t_day;
}
// Clamp the warehouse_kind-window fields into the
// window, rebalance energy, raise daily capacity
// to the authored daily demand and raise link
// surface ratings to a raised transport-line
// pressure,
// so a warehouse heal creates no WarehouseKindConflict,
// InventoryImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_warehouse173(Warehouse173* warehouse) {
  const WarehouseKindRange173 range =
      warehouse_kind_range173(warehouse->kind);
  warehouse->site_area_milli_m2 = clamp173(
      warehouse->site_area_milli_m2, range.area_lo,
      range.area_hi);
  warehouse->refrigeration_load_milli_kw = clamp173(
      warehouse->refrigeration_load_milli_kw, range.refrigeration_load_lo,
      range.refrigeration_load_hi);
  warehouse->automation_share_milli_permille = clamp173(
      warehouse->automation_share_milli_permille, range.automation_lo,
      range.automation_hi);
  warehouse->floor_pressure_milli_kpa = clamp173(
      warehouse->floor_pressure_milli_kpa, range.pressure_lo,
      range.pressure_hi);
  warehouse->temperature_milli_c = clamp173(
      warehouse->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_inventory173(warehouse);
  if (warehouse->daily_dispatch_demand_milli_t >
      warehouse->daily_throughput_capacity_milli_t) {
    warehouse->daily_throughput_capacity_milli_t =
        std::min<std::int64_t>(
            kMaxDailyGoodsMilliT173,
            warehouse->daily_dispatch_demand_milli_t);
    if (warehouse->daily_dispatch_demand_milli_t >
        warehouse->daily_throughput_capacity_milli_t)
      warehouse->daily_dispatch_demand_milli_t =
          warehouse->daily_throughput_capacity_milli_t;
  }
  for (Link173& link : warehouse->links)
    if (link.surface_rating_milli_kpa >= 0 &&
        link.surface_rating_milli_kpa <
            warehouse->floor_pressure_milli_kpa)
      link.surface_rating_milli_kpa =
          warehouse->floor_pressure_milli_kpa;
  // Widen cargo temperature windows to the
  // settled ambient temperature so a warehouse heal
  // creates no TemperatureConflict.
  for (Node173& node : warehouse->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if (node.kind == NodeKind173::StorageRack &&
        node.cargo != Cargo173::Empty) {
      if (warehouse->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = warehouse->temperature_milli_c;
      if (warehouse->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = warehouse->temperature_milli_c;
    }
  }
}
// Settle a node net goods flow / storage_rack / cargo
// state: clamp domains, net goods flow sign matches
// the kind, net goods flow within line capacity,
// stored goods only on a storage_rack node and
// never above storage_rack capacity, cargo definition
// matches the kind, shelf_life_share settled out
// of spoilage and overstock, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// SpoilageRisk, OverstockRisk or
// TemperatureConflict.
inline void settle_node173(
    Node173* node,
    WarehouseKind173 warehouse_kind =
        WarehouseKind173::CrossDock) {
  node->x_milli_m = clamp173(node->x_milli_m,
                            -kMaxCoordinateMilliM173,
                            kMaxCoordinateMilliM173);
  node->y_milli_m = clamp173(node->y_milli_m,
                            -kMaxCoordinateMilliM173,
                            kMaxCoordinateMilliM173);
  node->shelf_life_share_milli_permille = clamp173(
      node->shelf_life_share_milli_permille,
      kMinShelfLifeShareMilliPermille173,
      kMaxShelfLifeShareMilliPermille173);
  node->line_capacity_milli_t_day = clamp173(
      node->line_capacity_milli_t_day, 0,
      kMaxNodeLineCapacityMilliTDay173);
  node->net_goods_flow_milli_t_day = clamp173(
      node->net_goods_flow_milli_t_day, -kMaxNetGoodsFlowMilliTDay173,
      kMaxNetGoodsFlowMilliTDay173);
  node->stored_stock_milli_t = clamp173(
      node->stored_stock_milli_t, 0,
      kMaxStoredStockMilliT173);
  node->storage_capacity_milli_t = clamp173(
      node->storage_capacity_milli_t, 0,
      kMaxStoredStockMilliT173);
  if (node->kind == NodeKind173::Dock &&
      node->net_goods_flow_milli_t_day < 0)
    node->net_goods_flow_milli_t_day = 0;
  if (node->kind == NodeKind173::PickFace &&
      node->net_goods_flow_milli_t_day > 0)
    node->net_goods_flow_milli_t_day = 0;
  if (node->kind != NodeKind173::Dock &&
      node->kind != NodeKind173::PickFace &&
      node->kind != NodeKind173::StorageRack)
    node->net_goods_flow_milli_t_day = 0;
  node->net_goods_flow_milli_t_day = clamp173(
      node->net_goods_flow_milli_t_day, -node->line_capacity_milli_t_day,
      node->line_capacity_milli_t_day);
  if (node->kind != NodeKind173::StorageRack) {
    node->stored_stock_milli_t = 0;
    node->storage_capacity_milli_t = 0;
  } else {
    if (node->storage_capacity_milli_t <
        node->stored_stock_milli_t)
      node->storage_capacity_milli_t =
          node->stored_stock_milli_t;
    if (node->net_goods_flow_milli_t_day != 0 &&
        node->storage_capacity_milli_t == 0)
      node->storage_capacity_milli_t =
          node->net_goods_flow_milli_t_day > 0
              ? node->net_goods_flow_milli_t_day
              : -node->net_goods_flow_milli_t_day;
  }
  node->turnover_stage_milli = clamp173(
      node->turnover_stage_milli, 0, kMaxTurnoverStageMilli173);
  node->turnover_need_milli_t_day = clamp173(
      node->turnover_need_milli_t_day, 0,
      kMaxTurnoverNeedMilliTDay173);
  node->cold_chain_need_milli_hours_day = clamp173(
      node->cold_chain_need_milli_hours_day, 0,
      kMaxColdChainNeedMilliHoursDay173);
  node->temp_min_milli_c = clamp173(
      node->temp_min_milli_c, kMinTemperatureMilliC173,
      kMaxTemperatureMilliC173);
  node->temp_max_milli_c = clamp173(
      node->temp_max_milli_c, kMinTemperatureMilliC173,
      kMaxTemperatureMilliC173);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind173::StorageRack) {
    if (node->cargo == Cargo173::Empty)
      node->cargo = Cargo173::General;
    if (node->turnover_stage_milli < 1000)
      node->turnover_stage_milli = 3000;
    if (node->turnover_need_milli_t_day <= 0)
      node->turnover_need_milli_t_day = 5000;
    if (node->cold_chain_need_milli_hours_day <= 0)
      node->cold_chain_need_milli_hours_day = 8000;
    const std::int64_t spoilage_floor =
        node->turnover_need_milli_t_day *
        kSpoilagePerTurnoverNeed173;
    if (node->shelf_life_share_milli_permille < spoilage_floor)
      node->shelf_life_share_milli_permille = spoilage_floor;
    if (node->cargo != Cargo173::HighValue &&
        warehouse_kind != WarehouseKind173::Automated &&
        node->storage_capacity_milli_t > 0 &&
        node->stored_stock_milli_t * 1000 >
            kOverstockStoragePermille173 *
                node->storage_capacity_milli_t)
      node->stored_stock_milli_t =
          kOverstockStoragePermille173 *
              node->storage_capacity_milli_t / 1000;
  } else {
    node->cargo = Cargo173::Empty;
    node->turnover_stage_milli = 0;
    node->turnover_need_milli_t_day = 0;
    node->cold_chain_need_milli_hours_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// charge_bay), excluding the given id; "" when none.
inline std::string anchor_node173(const Warehouse173& warehouse,
                                  const std::string& exclude) {
  for (const Node173* node : distinct_nodes173(warehouse))
    if (node->id != exclude &&
        node->kind != NodeKind173::ChargeBay)
      return node->id;
  return "";
}
inline std::string unique_link_id173(
    const Warehouse173& warehouse, const std::string& base) {
  if (warehouse.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (warehouse.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id173(
    const Warehouse173& warehouse, const std::string& base) {
  if (warehouse.find_node(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (warehouse.find_node(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / vehicle / warehouse_kind contradictions
// and settle handling_loss on flow times handling_loss
// share, so a
// link heal creates no TopologyConflict,
// LossConflict or CapacityExceeded.
inline void settle_link173(Warehouse173* warehouse, Link173* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node173(*warehouse, link->from_node);
    if (target.empty()) {
      for (const Node173* node : distinct_nodes173(*warehouse))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id173(*warehouse, "heal_meter");
      warehouse->nodes.push_back(make_node173(
          target, "Heal charge_bay", NodeKind173::ChargeBay, 0, 0,
          warehouse->floor_pressure_milli_kpa, 1000000, 0));
    } else {
      Node173* node = mutable_node173(warehouse, target);
      if (node != nullptr && node->kind == NodeKind173::ChargeBay &&
          node_degree173(*warehouse, target) >= 1) {
        node->kind = NodeKind173::SortHub;
        settle_node173(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind173::FeederLine &&
      warehouse->kind != WarehouseKind173::CrossDock &&
      warehouse->kind != WarehouseKind173::Depot &&
      warehouse->kind != WarehouseKind173::BulkSilo &&
      warehouse->kind != WarehouseKind173::Bonded)
    link->kind = LinkKind173::ConnectorLine;
  if (link->vehicle == Vehicle173::AgvLane &&
      warehouse->kind != WarehouseKind173::Automated &&
      warehouse->kind != WarehouseKind173::Depot &&
      warehouse->kind != WarehouseKind173::BulkSilo)
    link->vehicle = Vehicle173::RoadTruck;
  if (warehouse->kind == WarehouseKind173::Automated &&
      link->vehicle != Vehicle173::AgvLane)
    link->vehicle = Vehicle173::AgvLane;
  link->length_milli_km =
      clamp173(link->length_milli_km, 1, kMaxLengthMilliKm173);
  link->checkpoint_count_milli = clamp173(
      (link->checkpoint_count_milli + 500) / 1000 * 1000,
      kMinCheckpointCountMilli173, kMaxCheckpointCountMilli173);
  link->lane_section_milli_m2 = clamp173(
      link->lane_section_milli_m2,
      kMinLaneSectionMilliM2173,
      kMaxLaneSectionMilliM2173);
  link->surface_rating_milli_kpa = clamp173(
      link->surface_rating_milli_kpa, 0,
      kMaxSurfaceRatingMilliKpa173);
  std::int64_t rating_cap = kMaxSurfaceRatingMilliKpa173;
  if (warehouse->kind == WarehouseKind173::Hazmat)
    rating_cap = kMaxHazmatSurfaceRatingMilliKpa173;
  if (warehouse->kind == WarehouseKind173::ColdChain)
    rating_cap = kMaxColdChainSurfaceRatingMilliKpa173;
  if (link->surface_rating_milli_kpa > rating_cap)
    link->surface_rating_milli_kpa = rating_cap;
  if (link->surface_rating_milli_kpa <
          warehouse->floor_pressure_milli_kpa &&
      warehouse->floor_pressure_milli_kpa <= rating_cap &&
      warehouse->floor_pressure_milli_kpa >=
          kMinFloorPressureMilliKpa173)
    link->surface_rating_milli_kpa =
        warehouse->floor_pressure_milli_kpa;
  link->loss_share_milli_permille = clamp173(
      link->loss_share_milli_permille, 0,
      kMaxLossShareMilliPermille173);
  if (warehouse->kind == WarehouseKind173::Automated &&
      link->loss_share_milli_permille >
          kMaxAutomatedLossShareMilliPermille173)
    link->loss_share_milli_permille =
        kMaxAutomatedLossShareMilliPermille173;
  link->goods_flow_milli_t_day =
      clamp173(link->goods_flow_milli_t_day, 0, kMaxLinkHaulMilliTDay173);
  link->line_capacity_milli_t_day =
      clamp173(link->line_capacity_milli_t_day, 0, kMaxLinkHaulMilliTDay173);
  if (link->goods_flow_milli_t_day > link->line_capacity_milli_t_day)
    link->line_capacity_milli_t_day = link->goods_flow_milli_t_day;
  const Node173* from = warehouse->find_node(link->from_node);
  const Node173* to = warehouse->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind173::ColdChainLine &&
        from->kind != NodeKind173::ColdRoom &&
        to->kind != NodeKind173::ColdRoom)
      link->kind = LinkKind173::ConnectorLine;
    if (link->kind == LinkKind173::BulkTransferLine &&
        from->kind != NodeKind173::BulkBay &&
        from->kind != NodeKind173::HazmatCell &&
        to->kind != NodeKind173::BulkBay &&
        to->kind != NodeKind173::HazmatCell)
      link->kind = LinkKind173::ConnectorLine;
  }
  link->handling_loss_milli_t_day = clamp173(expected_handling_loss173(*link), 0,
                                 kMaxHandlingLossMilliTDay173);
}
// Placeholder connector_line link between two nodes, authored
// clean for the warehouse warehouse_kind (kind, vehicle,
// surface rating at floor pressure,
// handling_loss settled, flow
// under capacity, signature new in the warehouse).
inline Link173 placeholder_connector_link173(
    const Warehouse173& warehouse, const std::string& from,
    const std::string& to) {
  Vehicle173 vehicle = Vehicle173::RoadTruck;
  std::int64_t circuits = 2000;
  if (warehouse.kind == WarehouseKind173::Automated)
    vehicle = Vehicle173::AgvLane;
  if (warehouse.kind == WarehouseKind173::Hazmat) {
    vehicle = Vehicle173::RailTrack;
    circuits = 1000;
  }
  if (warehouse.kind == WarehouseKind173::ColdChain) {
    vehicle = Vehicle173::Pipeline;
    circuits = 1000;
  }
  const std::int64_t rating = clamp173(
      warehouse.floor_pressure_milli_kpa,
      kMinFloorPressureMilliKpa173,
      kMaxSurfaceRatingMilliKpa173);
  const std::int64_t share =
      warehouse.kind == WarehouseKind173::Automated ? 10000 : 20000;
  Link173 link = make_link173(
      unique_link_id173(warehouse, "heal_tie"), "Heal connector",
      LinkKind173::ConnectorLine, vehicle, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link173* existing : distinct_links173(warehouse))
    signatures.insert(link_signature173(*existing));
  while (signatures.find(link_signature173(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-charge_bay node per component where one
// exists), in node-table order.
inline std::vector<std::string> component_anchors173(
    const Warehouse173& warehouse) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node173* node : distinct_nodes173(warehouse))
    node_ids.insert(node->id);
  for (const Link173* link :
       distinct_links173(warehouse)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> viwarehoused;
  for (const Node173* node : distinct_nodes173(warehouse)) {
    if (adjacency.find(node->id) == adjacency.end()) continue;
    if (!viwarehoused.insert(node->id).second) continue;
    std::vector<std::string> members;
    std::vector<std::string> stack;
    stack.push_back(node->id);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      members.push_back(at);
      for (const std::string& next : adjacency[at])
        if (viwarehoused.insert(next).second) stack.push_back(next);
    }
    std::string anchor = members.front();
    for (const std::string& member : members) {
      const Node173* member_node = warehouse.find_node(member);
      if (member_node != nullptr &&
          member_node->kind != NodeKind173::ChargeBay) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first173(State173* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err173("NullTarget", "heal_first");
  const std::vector<Diagnostic173> diagnostics =
      diagnostics173(*state);
  if (diagnostics.empty())
    return detail::err173("NoDiagnostic", "heal_first");
  const Diagnostic173 first = diagnostics.front();
  State173 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind173::CapacityExceeded: {
      if (first.entity == "warehouses") {
        candidate.capacity = std::min<std::size_t>(
            kMaxWarehouses173, candidate.warehouses.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Warehouse173& warehouse = candidate.warehouses[first.index];
        Link173& link =
            warehouse.links[first.sub_index];
        const std::int64_t was =
            link.line_capacity_milli_t_day;
        detail::settle_link173(&warehouse, &link);
        action = "raised placeholder "
                 "line_capacity_milli_t_day to " +
                 std::to_string(
                     link.line_capacity_milli_t_day) +
                 " for link " + link.id + " in " +
                 warehouse.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Warehouse173& warehouse = candidate.warehouses[first.index];
        Node173& node = warehouse.nodes[first.sub_index];
        const std::int64_t was_net_flow =
            node.net_goods_flow_milli_t_day;
        const std::int64_t was_stored =
            node.stored_stock_milli_t;
        detail::settle_node173(&node);
        action = "settled placeholder net_goods_flow_milli_t_day " +
                 std::to_string(node.net_goods_flow_milli_t_day) +
                 " and stored_stock_milli_t " +
                 std::to_string(node.stored_stock_milli_t) +
                 " within authored capacity for node " +
                 node.id + " in " + warehouse.id + " (was net goods flow " +
                 std::to_string(was_net_flow) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_warehouse =
            std::min<std::size_t>(
                kMaxNodesPerWarehouse173,
                candidate.warehouses[first.index].nodes.size());
        action = "raised authored max_nodes_per_warehouse to " +
                 std::to_string(
                     candidate.max_nodes_per_warehouse) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_warehouse =
            std::min<std::size_t>(
                kMaxLinksPerWarehouse173,
                candidate.warehouses[first.index]
                    .links.size());
        action = "raised authored max_links_per_warehouse "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_warehouse) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length173(candidate.warehouses[first.index]);
        candidate.max_total_length_per_warehouse =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_warehouse to " +
            std::to_string(
                candidate.max_total_length_per_warehouse) +
            " (disclosed placeholder)";
      } else {
        Warehouse173& warehouse = candidate.warehouses[first.index];
        const std::int64_t was =
            warehouse.daily_throughput_capacity_milli_t;
        detail::settle_warehouse173(&warehouse);
        action = "raised placeholder "
                 "daily_throughput_capacity_milli_t to " +
                 std::to_string(
                     warehouse.daily_throughput_capacity_milli_t) +
                 " for " + warehouse.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind173::DuplicateWarehouseId: {
      action = "dropped duplicate warehouse row " + first.subject +
               " (disclosed placeholder)";
      candidate.warehouses.erase(
          candidate.warehouses.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind173::EmptyWarehouseName: {
      Warehouse173& warehouse = candidate.warehouses[first.index];
      warehouse.name = "Unnamed warehouse";
      action = "authored placeholder warehouse name for " +
               warehouse.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind173::ParameterOutOfRange: {
      Warehouse173& warehouse = candidate.warehouses[first.index];
      if (first.entity == "warehouse") {
        for (const detail::ParamDomain173& domain :
             detail::warehouse_domains173(warehouse)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::warehouse_field173(&warehouse, domain.field);
          const std::int64_t placeholder = detail::clamp173(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for " +
                   warehouse.id + " (was " +
                   std::to_string(domain.value) +
                   ", warehouse_kind window, goods balance and "
                   "capacity settled, disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_warehouse173(&warehouse);
      } else if (first.entity == "node") {
        Node173& node = warehouse.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain173& domain :
             detail::node_domains173(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field173(&node, domain.field);
          const std::int64_t placeholder = detail::clamp173(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + warehouse.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node173(&node);
      } else {
        Link173& link =
            warehouse.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain173& domain :
             detail::link_domains173(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field173(&link, domain.field);
          const std::int64_t placeholder = detail::clamp173(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) +
                   " for link " + link.id + " in " +
                   warehouse.id + " (was " +
                   std::to_string(domain.value) +
                   ", handling_loss settled, disclosed "
                   "placeholder)";
          *target = placeholder;
        }
        detail::settle_link173(&warehouse, &link);
      }
      break;
    }
    case DiagnosticKind173::WarehouseKindConflict: {
      Warehouse173& warehouse = candidate.warehouses[first.index];
      const WarehouseKindRange173 range =
          warehouse_kind_range173(warehouse.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp173(*target, lo, hi);
        if (placeholder == *target) return;
        if (!fixes.empty()) fixes += ", ";
        fixes += std::string(name) + " " +
                 std::to_string(placeholder) + " (was " +
                 std::to_string(*target) + ")";
        *target = placeholder;
      };
      fix("site_area_milli_m2",
          &warehouse.site_area_milli_m2, range.area_lo,
          range.area_hi);
      fix("refrigeration_load_milli_kw",
          &warehouse.refrigeration_load_milli_kw, range.refrigeration_load_lo,
          range.refrigeration_load_hi);
      fix("automation_share_milli_permille",
          &warehouse.automation_share_milli_permille, range.automation_lo,
          range.automation_hi);
      fix("floor_pressure_milli_kpa",
          &warehouse.floor_pressure_milli_kpa, range.pressure_lo,
          range.pressure_hi);
      fix("temperature_milli_c", &warehouse.temperature_milli_c,
          range.temperature_lo, range.temperature_hi);
      detail::settle_warehouse173(&warehouse);
      action = "authored placeholder " + fixes + " for " +
               warehouse.id + " warehouse_kind " +
               warehouse_kind_name173(warehouse.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind173::DuplicateNodeId: {
      Warehouse173& warehouse = candidate.warehouses[first.index];
      action = "dropped duplicate node row " +
               warehouse.nodes[first.sub_index].id + " in " +
               warehouse.id + " (disclosed placeholder)";
      warehouse.nodes.erase(warehouse.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind173::DuplicateLink: {
      Warehouse173& warehouse = candidate.warehouses[first.index];
      Link173& link = warehouse.links[first.sub_index];
      if (first.reference == link.id + ":id") {
        action = "dropped duplicate link row " + link.id +
                 " in " + warehouse.id +
                 " (disclosed placeholder)";
        warehouse.links.erase(warehouse.links.begin() +
                               static_cast<std::ptrdiff_t>(
                                   first.sub_index));
      } else {
        // Length is part of the signature; pick the
        // first length whose signature is new in this
        // warehouse, handling_loss settled.
        std::set<std::string> signatures;
        for (std::size_t s = 0; s < warehouse.links.size();
             ++s)
          if (s != first.sub_index)
            signatures.insert(detail::link_signature173(
                warehouse.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm173; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link173 probe = link;
          if (up <= kMaxLengthMilliKm173) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature173(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature173(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link173(&warehouse, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 warehouse.id + " (was " + std::to_string(was) +
                 ", handling_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind173::TopologyConflict:
    case DiagnosticKind173::LossConflict: {
      Warehouse173& warehouse = candidate.warehouses[first.index];
      if (first.entity == "node") {
        Node173& node = warehouse.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind173 was = node.kind;
          node.kind = was == NodeKind173::ChargeBay
                          ? NodeKind173::SortHub
                          : NodeKind173::ChargeBay;
          detail::settle_node173(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name173(node.kind)) +
                   " for node " + node.id + " in " + warehouse.id +
                   " (was " + node_kind_name173(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_flow =
              node.net_goods_flow_milli_t_day;
          detail::settle_node173(&node);
          action = "settled placeholder net-flow/storage_rack/cargo "
                   "for node " +
                   node.id + " in " + warehouse.id +
                   " (net_goods_flow_milli_t_day " +
                   std::to_string(node.net_goods_flow_milli_t_day) +
                   " was " + std::to_string(was_net_flow) +
                   ", stored_stock_milli_t " +
                   std::to_string(
                       node.stored_stock_milli_t) +
                   ", storage_capacity_milli_t " +
                   std::to_string(
                       node.storage_capacity_milli_t) +
                   ", disclosed placeholder)";
        }
      } else {
        Link173& link =
            warehouse.links[first.sub_index];
        detail::settle_link173(&warehouse, &link);
        action = "authored placeholder kind/vehicle/"
                 "rating/loss-share/circuit/loss settlement "
                 "for link " +
                 link.id + " in " + warehouse.id + " (kind " +
                 link_kind_name173(link.kind) +
                 ", vehicle " +
                 vehicle_name173(link.vehicle) +
                 ", handling_loss_milli_t_day " +
                 std::to_string(link.handling_loss_milli_t_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind173::InventoryImbalance: {
      Warehouse173& warehouse = candidate.warehouses[first.index];
      const std::int64_t was_consumption =
          warehouse.goods_outbound_milli_t_day;
      detail::rebalance_inventory173(&warehouse);
      action = "rebalanced placeholder "
               "goods_outbound_milli_t_day to " +
               std::to_string(warehouse.goods_outbound_milli_t_day) +
               " for " + warehouse.id + " (was " +
               std::to_string(was_consumption) +
               ", goods inbound equals goods outbound plus handling losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind173::DanglingNode: {
      Warehouse173& warehouse = candidate.warehouses[first.index];
      Link173& link = warehouse.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&warehouse](std::string* meter,
                                      const std::string& other) {
        if (warehouse.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node173(warehouse, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // charge_bay (degree one once attached).
          warehouse.nodes.push_back(make_node173(
              *meter, *meter, NodeKind173::ChargeBay, 0, 0,
              warehouse.floor_pressure_milli_kpa, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link173(&warehouse, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + warehouse.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind173::IsolatedNode: {
      Warehouse173& warehouse = candidate.warehouses[first.index];
      Node173& node = warehouse.nodes[first.sub_index];
      std::string target =
          detail::anchor_node173(warehouse, node.id);
      if (target.empty()) {
        for (const Node173* other : distinct_nodes173(warehouse))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id173(warehouse,
                                           "heal_meter");
        warehouse.nodes.push_back(make_node173(
            target, "Heal charge_bay", NodeKind173::ChargeBay, 0,
            0, warehouse.floor_pressure_milli_kpa, 1000000, 0));
      }
      const Link173 tie =
          detail::placeholder_connector_link173(warehouse, node.id,
                                           target);
      warehouse.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind173::SortHub) {
        node.kind = NodeKind173::ChargeBay;
        detail::settle_node173(&node);
        rekind = ", node rekinded sort_hub to charge_bay";
      }
      Node173* target_node =
          detail::mutable_node173(&warehouse, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind173::ChargeBay &&
          node_degree173(warehouse, target) > 1) {
        target_node->kind = NodeKind173::SortHub;
        detail::settle_node173(target_node);
        rekind += ", target rekinded charge_bay to sort_hub";
      }
      action = "authored placeholder connector_line link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + warehouse.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind173::DisconnectedComponent: {
      Warehouse173& warehouse = candidate.warehouses[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors173(warehouse);
      const Link173 tie =
          detail::placeholder_connector_link173(warehouse, anchors[0],
                                           anchors[1]);
      warehouse.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node173* anchor =
            detail::mutable_node173(&warehouse, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind173::ChargeBay &&
            node_degree173(warehouse, anchors[a]) > 1) {
          anchor->kind = NodeKind173::SortHub;
          detail::settle_node173(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded charge_bay to sort_hub";
        }
      }
      action = "authored placeholder connector_line link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               warehouse.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind173::SpoilageRisk:
    case DiagnosticKind173::OverstockRisk:
    case DiagnosticKind173::TemperatureConflict: {
      Warehouse173& warehouse = candidate.warehouses[first.index];
      Node173& node = warehouse.nodes[first.sub_index];
      const std::int64_t was_shelf_life_share =
          node.shelf_life_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node173(&node, warehouse.kind);
      if (node.kind == NodeKind173::StorageRack &&
          node.cargo != Cargo173::Empty) {
        if (warehouse.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = warehouse.temperature_milli_c;
        if (warehouse.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = warehouse.temperature_milli_c;
      }
      action =
          std::string("settled placeholder cargo "
                      "definition for node ") +
          node.id + " in " + warehouse.id +
          " (shelf_life_share_milli_permille " +
          std::to_string(
              node.shelf_life_share_milli_permille) +
          " was " + std::to_string(was_shelf_life_share) +
          ", temp window " +
          std::to_string(node.temp_min_milli_c) + ".." +
          std::to_string(node.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state173(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count173(candidate) >= diagnostics.size())
    return detail::err173(
        "HealNotReducing",
        std::string(diagnostic_kind_name173(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name173(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_transport_simulation173() {
  return detail::err173(
      "RuntimeTransportSimulationRefused",
      "authored_only=true:runtime_transport_simulation=NOT_DONE");
}
inline std::string claim_inventory_simulation173() {
  return detail::err173(
      "InventorySimulationRefused",
      "authored_only=true:inventory_simulation=NOT_DONE");
}
inline std::string claim_persistence173() {
  return detail::err173("PersistenceRefused",
                        "serialize173=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window173() {
  return detail::err173("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe173(const State173& state) {
  const Summary173 summary = summary173(state);
  return "Logistics173 warehouses=" +
         std::to_string(summary.warehouse_count) + " distinct=" +
         std::to_string(summary.distinct_warehouse_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_dispatch_demand_milli_t=" +
         std::to_string(
             summary.total_daily_dispatch_demand_milli_t) +
         " mean_daily_dispatch_demand_milli_t=" +
         std::to_string(
             summary.mean_daily_dispatch_demand_milli_t) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " storage_racks=" +
         std::to_string(summary.storage_rack_count) +
         " mean_turnover_stage_milli=" +
         std::to_string(summary.mean_turnover_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_transport_simulation=NOT_DONE "
         "inventory_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe173 {
  bool drawn = false;
  std::string title;
  std::vector<WarehouseRow173> warehouse_rows;
  std::vector<LinkRow173> link_rows;
  std::vector<NodeRow173> node_rows;
  std::vector<Diagnostic173> diagnostics;
  Summary173 summary;
  std::size_t warehouse_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_dispatch_demand_milli_t = 0;
  std::int64_t mean_daily_dispatch_demand_milli_t = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t pick_face_count = 0;
  std::int64_t mean_turnover_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult173 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t connectivity_bars_shown = 0;
  std::size_t link_strips_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t warehouse_rows_shown = 0;
  std::size_t link_rows_shown = 0;
  std::size_t node_rows_shown = 0;
};

namespace detail {
inline void apply_edit173(State173* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text173(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_warehouse_id173(
    const State173& state, const std::string& base) {
  if (state.find_warehouse(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_warehouse(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note173(
    const WarehouseEvaluation173& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateWarehouseId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult173 render_section173(
    State173* state, Probe173* probe = nullptr) {
  SectionResult173 result;
  Probe173 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe173();
  if (state == nullptr) {
    result.error = detail::err173("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Logistics / warehouses (173)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Logistics / warehouses (173)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "encounter157/ecology165/agriculture170/"
      "fisheries171/mining172; authored_only, "
      "runtime transport simulation NOT_DONE, "
      "inventory simulation NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##173"))
    detail::apply_edit173(
        state, load_demo173(state),
        "loaded authored demo (11 warehouse rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "transported or stored)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##173"))
    detail::apply_edit173(state, clear173(state),
                          "cleared to no warehouse "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##173")) {
    std::string healed;
    const std::string error = heal_first173(state, &healed);
    detail::apply_edit173(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Cross Dock##173")) {
    const std::string id =
        detail::unique_warehouse_id173(*state, "cross_dock");
    Warehouse173 warehouse = make_warehouse173(
        id, id, WarehouseKind173::CrossDock, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    warehouse.nodes.push_back(make_node173(
        "dock_node", "Dock", NodeKind173::Dock,
        -12000000, 0, 10000, 5000000, 4000000));
    warehouse.nodes.push_back(make_node173(
        "hazmat_cell_node", "Hazmat cell", NodeKind173::HazmatCell,
        0, 0, 10000, 6000000, 0));
    warehouse.nodes.push_back(make_node173(
        "pick_face", "Pick face", NodeKind173::PickFace, 10000000, 0,
        10000, 3000000, -2500000));
    warehouse.nodes.push_back(make_node173(
        "storage_rack_node", "Storage rack", NodeKind173::StorageRack, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    warehouse.links.push_back(make_link173(
        "inbound_main", "Dock trunk line", LinkKind173::TrunkLine,
        Vehicle173::RoadTruck, "dock_node", "hazmat_cell_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    warehouse.links.push_back(make_link173(
        "pick_feed", "Pick feed", LinkKind173::FeederLine,
        Vehicle173::RoadTruck, "hazmat_cell_node", "pick_face", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    warehouse.links.push_back(make_link173(
        "storage_rack_tie", "Storage rack connector", LinkKind173::ConnectorLine,
        Vehicle173::ForkliftLane, "hazmat_cell_node", "storage_rack_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit173(
        state, add_warehouse173(state, warehouse),
        "added cross_dock warehouse " + id +
            " (dock/hazmat_cell/pick_face/storage_rack nodes, "
            "trunk_line/feeder_line/connector_line links)");
  }

  const std::vector<WarehouseRow173> warehouse_rows =
      warehouse_rows173(*state);
  const std::vector<LinkRow173> link_rows =
      link_rows173(*state);
  const std::vector<NodeRow173> node_rows =
      node_rows173(*state);
  const std::vector<Diagnostic173> diagnostics =
      diagnostics173(*state);
  const Summary173 summary = summary173(*state);
  probe->warehouse_rows = warehouse_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->warehouse_count = summary.warehouse_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_dispatch_demand_milli_t =
      summary.total_daily_dispatch_demand_milli_t;
  probe->mean_daily_dispatch_demand_milli_t =
      summary.mean_daily_dispatch_demand_milli_t;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->pick_face_count = summary.pick_face_count;
  probe->mean_turnover_stage_milli =
      summary.mean_turnover_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu warehouse definitions (%zu distinct, known "
      "total daily dispatch demand %lld milli t, mean "
      "daily dispatch demand %lld, total site area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu cargo nodes, mean turnover stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu warehouse, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.warehouse_count, summary.distinct_warehouse_count,
      static_cast<long long>(
          summary.total_daily_dispatch_demand_milli_t),
      static_cast<long long>(
          summary.mean_daily_dispatch_demand_milli_t),
      static_cast<long long>(summary.total_site_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_warehouse_count, summary.node_count,
      summary.storage_rack_count,
      static_cast<long long>(
          summary.mean_turnover_stage_milli),
      summary.link_count, state->capacity,
      summary.diagnostic_count, summary.warehouse_diag_count,
      summary.node_diag_count, summary.link_diag_count,
      summary.capacity_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Connectivity bars: connectivity permille per
  // authored warehouse row, demand ratio as a marker.
  // Withheld rows are grey and named, never shown
  // as a value.
  if (!state->warehouses.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->warehouses.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##logistics173_connectivity", ImVec2(0.0f, canvas_h),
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
                    "warehouse (kind, site area, "
                    "refrigeration load)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "connectivity permille (marker: demand "
                    "ratio)");
      const ImU32 warehouse_kind_colors[8] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 190, 80, 255),
          IM_COL32(120, 200, 120, 255), IM_COL32(90, 180, 170, 255),
          IM_COL32(70, 170, 90, 255),   IM_COL32(170, 120, 220, 255),
          IM_COL32(80, 150, 230, 255),  IM_COL32(220, 220, 150, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->warehouses.size(); ++i) {
        const Warehouse173& warehouse = state->warehouses[i];
        const bool duplicate = !seen.insert(warehouse.id).second;
        const WarehouseEvaluation173 evaluation =
            evaluate_warehouse173(*state, warehouse.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, refrigeration_load %lld)",
            warehouse.id.c_str(),
            warehouse_kind_name173(warehouse.kind),
            static_cast<long long>(
                warehouse.site_area_milli_m2),
            static_cast<long long>(
                warehouse.refrigeration_load_milli_kw));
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
              static_cast<int>(warehouse.kind);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * std::min(fraction, 1.0f),
                     bar_max.y),
              warehouse_kind_colors[color_index]);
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
              detail::withheld_note173(evaluation, duplicate);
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
              std::to_string(evaluation.storage_rack_count) +
              " cargo nodes, mean turnover stage " +
              std::to_string(
                  evaluation.mean_turnover_stage_milli);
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
        "warehouses are grey and named, nothing is inbound.");
  }

  // Link strips: one block per distinct link,
  // width by length, coloured by kind. Withheld
  // warehouses are grey and named.
  if (!state->warehouses.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->warehouses.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##logistics173_links", ImVec2(0.0f, canvas_h), true,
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
                    "warehouse (nodes, links, components)");
      draw->AddText(ImVec2(node_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "link blocks by kind, width = length");
      const ImU32 kind_colors[6] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 210, 90, 255),
          IM_COL32(90, 180, 230, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->warehouses.size(); ++i) {
        const Warehouse173& warehouse = state->warehouses[i];
        const bool duplicate = !seen.insert(warehouse.id).second;
        const WarehouseEvaluation173 evaluation =
            evaluate_warehouse173(*state, warehouse.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu nodes, %zu links, %zu components)",
            warehouse.id.c_str(), evaluation.node_count,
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
          for (const Link173* link :
               distinct_links173(warehouse)) {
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
              detail::withheld_note173(evaluation, duplicate);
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
        "(trunk_line orange, feeder_line yellow, "
        "connector_line blue, cold_chain_line grey, "
        "bulk_transfer_line purple, spur_line red); "
        "withheld warehouses are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic173& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!warehouse_rows.empty() &&
      ImGui::BeginTable("##logistics173_warehouses_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Warehouse",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Kind",
                            ImGuiTableColumnFlags_WidthFixed,
                            130.0f);
    ImGui::TableSetupColumn("Area / refrigeration load",
                            ImGuiTableColumnFlags_WidthFixed,
                            240.0f);
    ImGui::TableSetupColumn("Daily goods demand",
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
    for (const WarehouseRow173& row : warehouse_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.warehouse_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.kind.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld milli m2, %lld milli kW",
                  static_cast<long long>(
                      row.site_area_milli_m2),
                  static_cast<long long>(
                      row.refrigeration_load_milli_kw));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli t",
          static_cast<long long>(
              row.daily_dispatch_demand_milli_t));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text173(row.status);
      ++result.warehouse_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##logistics173_links_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Warehouse",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Link",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Kind / vehicle",
                            ImGuiTableColumnFlags_WidthFixed,
                            200.0f);
    ImGui::TableSetupColumn("From -> to",
                            ImGuiTableColumnFlags_WidthFixed,
                            260.0f);
    ImGui::TableSetupColumn("Length",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Vehicle rating / goods flow",
                            ImGuiTableColumnFlags_WidthFixed,
                            230.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LinkRow173& row : link_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.warehouse_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.link_id.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%s / %s", row.kind.c_str(),
                  row.vehicle.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%s -> %s", row.from_node.c_str(),
                  row.to_node.c_str());
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld milli km",
                  static_cast<long long>(row.length_milli_km));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text(
          "%lld milli kPa / %lld milli t/day",
          static_cast<long long>(row.surface_rating_milli_kpa),
          static_cast<long long>(row.goods_flow_milli_t_day));
      ImGui::TableSetColumnIndex(6);
      detail::status_text173(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Storage-rack table: authored cargo definitions
  // (cargo, turnover stage, shelf-life share, turnover /
  // cold-chain need, temperature window) per cargo
  // node; empty nodes are in the node rows.
  {
    std::size_t cargo_rows = 0;
    for (const NodeRow173& row : node_rows)
      if (row.kind == "storage_rack") ++cargo_rows;
    if (cargo_rows > 0 &&
        ImGui::BeginTable("##logistics173_storage_racks_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Warehouse",
                              ImGuiTableColumnFlags_WidthFixed,
                              190.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("Cargo",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / shelf-life share",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Turnover / cold-chain need",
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
      for (const NodeRow173& row : node_rows) {
        if (row.kind != "storage_rack") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.warehouse_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.cargo.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.turnover_stage_milli),
            static_cast<long long>(
                row.shelf_life_share_milli_permille));
        ImGui::TableSetColumnIndex(4);
        ImGui::Text(
            "%lld milli t/day, %lld milli h/day",
            static_cast<long long>(
                row.turnover_need_milli_t_day),
            static_cast<long long>(
                row.cold_chain_need_milli_hours_day));
        ImGui::TableSetColumnIndex(5);
        ImGui::Text(
            "%lld..%lld milli C",
            static_cast<long long>(row.temp_min_milli_c),
            static_cast<long long>(row.temp_max_milli_c));
        ImGui::TableSetColumnIndex(6);
        ImGui::TextUnformatted(row.kind.c_str());
        ImGui::TableSetColumnIndex(7);
        detail::status_text173(row.status);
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
  probe->footer = describe173(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::logistics173
