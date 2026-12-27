#pragma once

// Shuttleforge editor, 174th cut B group
// (2026-12-27): editor port / shipping
// upgrade (port definitions, node table with
// authored cargo definitions, shipping-route
// link table and connectivity diagnostics
// data layer), mounted as a section of the
// existing Ecology panel (panels79 draw_ecology
// over ecology65, below the ecology65 species
// rows / distribution zones / zone map, the
// encounter157 section, the ecology165 biome
// definition section, the agriculture170 farm
// section, the fisheries171 site section, the
// mining172 section and the logistics173
// warehouse section), not a new panel: ports
// berth and ship what the ecology / agriculture
// / fisheries / mining / logistics sections
// author, so the port definitions live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a port; no node table, no cargo
// definition, no shipping-route link and no
// cargo balance exists in the editor):
//   - port definitions: id / name / kind
//     (container_terminal, inland_port, ferry_port,
//     bulk_terminal, oil_terminal, naval_base, cruise_terminal
//     or fishing_harbor) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- water depth in
//     milli dm [100, 1000000], harbor area
//     in milli m2 [1, 400000000000],
//     firefighting capacity in milli kW [0, 300000],
//     daily cargo demand and authored daily berth
//     capacity in milli t [0, 2000000000000],
//     cargo inbound / cargo outbound /
//     cargo losses in milli t per day
//     [0, 2000000000000], tide-window share
//     in milli permille [0, 1000000] and ambient
//     temperature in milli deg C [-10000,
//     60000]. A parameter outside its legal
//     domain is a ParameterOutOfRange
//     diagnostic, never clamped silently; an
//     edit that would author one is refused by
//     name. The port kind must also agree with
//     the numbers that define it (each kind
//     states a legal harbor-area / firefighting_capacity
//     / tide-window-share / water-depth /
//     temperature window, see
//     port_kind_range174: an oil_terminal
//     authors water depth at least 10000 milli dm
//     (1 m) and firefighting capacity at least
//     30000 milli kW, a ferry_port water depth at
//     most 35000 milli dm (3.5 m shallow-draft
//     window) and at least ten percent tide-window
//     share, a fishing_harbor ambient at most
//     5 deg C, a container_terminal water depth at
//     least 110000 milli dm (11 m)), else
//     PortKindConflict. Authored cargo must
//     conserve exactly: cargo inbound equals
//     cargo outbound plus cargo losses, else
//     CargoImbalance; authored daily cargo
//     demand over the authored daily berth
//     capacity is CapacityExceeded;
//   - a node table per port: node id, name,
//     kind (crane_yard / repair_dock / passenger_terminal /
//     anchorage / fuel_dock / berth /
//     customs / storage_yard), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], laytime_share
//     in milli permille [100, 1000000], flow
//     capacity in milli t/day [0, 1000000000],
//     signed net cargo flow in milli t/day
//     [-1000000000, 1000000000] (positive =
//     berth supply or storage_yard release,
//     negative = customs draw or storage_yard
//     filling), stored cargo and storage capacity
//     in milli t [0, 1000000000000], and an
//     authored cargo definition: cargo (empty /
//     general / high_value / perishable / frozen / hazmat
//     / bulk_liquid / oversize), dwell stage in
//     milli stages [0, 5000] (1000 berthed, 2000
//     unloading, 3000 stored, 4000 loading, 5000
//     departed), handling need in milli
//     t/day [0, 20000], reefer need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a storage_yard authors a
//     non-empty cargo (with stage at least 1000
//     and positive handling / reefer need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. A cargo
//     node whose laytime_share is below twenty
//     milli permille per milli t/day of handling
//     need is DwellRisk; stored cargo above
//     900 permille of storage capacity
//     (high_value cargo and naval_base ports
//     exempt) is OverstorageRisk; an inverted temperature
//     window, or port ambient temperature
//     outside the cargo window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a repair_dock with degree
//     above one or a crane_yard with degree below
//     two is TopologyConflict. Net cargo flow must
//     agree with the node kind (a berth
//     never authors negative net cargo flow, a
//     customs never positive, crane_yard /
//     repair_dock / passenger_terminal / anchorage /
//     fuel_dock author exactly zero, a
//     storage_yard may fill or release), else
//     TopologyConflict; net cargo flow beyond the
//     authored route capacity is
//     CapacityExceeded. Only a storage_yard may
//     author stored cargo or storage capacity,
//     stored cargo over storage capacity is
//     CapacityExceeded, and a storage_yard flowing
//     with no storage capacity is
//     TopologyConflict;
//   - a shipping-route link table per port:
//     link id, name, kind (trunk_route /
//     feeder_route / connector / ferry_route /
//     tanker_route / channel), vessel
//     (container_ship / barge / tug_assist /
//     rail_ferry / naval_vessel / pipeline), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], waypoint count in
//     milli waypoints [1000, 20000], channel section
//     in milli m2 [1000, 200000], channel depth rating
//     in milli dm [0, 1000000], route_loss share
//     in milli permille [0, 200000], flow and
//     route capacity in milli t/day
//     [0, 1000000000] and authored route_loss in
//     milli t/day [0, 1000000000]. A from / to
//     naming no node in the port is
//     DanglingNode; duplicate link ids and
//     duplicate link signatures (same
//     unordered nodes, kind, vessel and
//     parameters) are named; kind / vessel /
//     port-kind contradictions (a feeder_route
//     outside an inland_port / ferry_port / bulk_terminal
//     / cruise_terminal port, a naval_vessel vessel outside
//     a naval_base / ferry_port / bulk_terminal port
//     or a non-naval-vessel vessel inside a naval_base,
//     an oil_terminal route rated over 30000 or a
//     fishing_harbor link over 10000 milli dm, a
//     naval_base route_loss share over 40000 milli
//     permille, a fractional waypoint count, a
//     self-loop, a channel depth rating under the
//     port water depth, a ferry_route
//     touching no passenger_terminal node, a tanker_route
//     touching no anchorage or fuel_dock node)
//     are TopologyConflict; authored route_loss
//     that disagrees with flow times route_loss
//     share beyond ten percent plus 1000 milli
//     t/day is RouteLossConflict; a link cargo flow
//     over its authored route capacity is
//     CapacityExceeded; a port whose touched
//     nodes split into more than one connected
//     component is DisconnectedComponent (one
//     diagnostic per port);
//   - pure-function port summary: node and
//     link totals, component count,
//     berth / customs / storage_yard node
//     counts, total signed net cargo flow, total
//     stored cargo and storage capacity, storage
//     fill in permille, mean dwell stage and
//     mean reefer need over cargo nodes, total
//     stock handling need, total link length,
//     mean channel depth rating, total link cargo flow
//     and route capacity, cargo balance residual,
//     demand ratio in permille (daily cargo
//     demand over authored daily berth
//     capacity), distinct node-kind /
//     link-kind / vessel counts and a
//     connectivity index in permille (link
//     richness plus node-kind, link-kind and
//     vessel breadth, capped, divided by the
//     component count), plus a health figure
//     (connectivity minus half the demand ratio,
//     capped), withheld by name under a
//     diagnostic that makes the figure
//     untrustworthy, never guessed. An empty
//     name does not withhold a figure. This is
//     authored-data arithmetic, not a shipping or
//     inventory simulation;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / shop158 /
//     craft159 / loot160 / buff161 / weather162
//     / vehicle163 / building164 / ecology165 /
//     water166 / road167 / power168 paradigm),
//     16 kinds: duplicate port id, empty port
//     name, parameter out of range, port-kind
//     conflict, duplicate node id, duplicate
//     link, topology conflict, route_loss
//     conflict, cargo imbalance, dangling node,
//     isolated node, disconnected component,
//     authored capacity exceeded (port rows,
//     nodes per port, links per port, total
//     length per port, link cargo flow, daily
//     cargo demand, node net cargo flow,
//     stored cargo),
//     dwell risk, overstorage and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed line;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize174).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; port kind and
//     every port parameter are authored
//     atomically, a node kind, cargo definition
//     and parameters are authored atomically and
//     a link kind, vessel, nodes and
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
// Honest limits: runtime shipping simulation
// NOT_DONE (nothing here moves a cargo, advances
// a dwell stage or touches a solver),
// inventory simulation NOT_DONE (no cargo
// moves over time, no storage_yard fills or
// releases, no laytime_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize174 is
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

namespace wf::editor::port174 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeShippingSimulationDone = false;
inline constexpr bool kInventorySimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredPortOnly = true;
inline constexpr std::size_t kAppPanelCount174 = 68;
inline constexpr std::size_t kI18nEntryCount174 = 114;
inline constexpr std::size_t kCjkMergeCount174 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxPorts174 = 256;
inline constexpr std::size_t kMaxNodesPerPort174 = 1024;
inline constexpr std::size_t kMaxLinksPerPort174 = 2048;
inline constexpr std::size_t kMaxIdLength174 = 64;
inline constexpr std::size_t kMaxNodeIdLength174 = 48;
inline constexpr std::size_t kMaxNameLength174 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinWaterDepthMilliDm174 = 100;
inline constexpr std::int64_t kMaxWaterDepthMilliDm174 =
    1000000;
inline constexpr std::int64_t kMaxHarborAreaMilliM2174 =
    400000000000LL;
inline constexpr std::int64_t kMaxFirefightingCapacityMilliKw174 = 300000;
inline constexpr std::int64_t kMaxDailyCargoMilliT174 =
    2000000000000LL;
inline constexpr std::int64_t kMaxCargoMilliTDay174 =
    2000000000000LL;
inline constexpr std::int64_t kMaxTideWindowShareMilliPermille174 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC174 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC174 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM174 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeRouteCapacityMilliTDay174 =
    1000000000;
inline constexpr std::int64_t kMaxNetCargoFlowMilliTDay174 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm174 = 10000000;
inline constexpr std::int64_t kMinWaypointCountMilli174 = 1000;
inline constexpr std::int64_t kMaxWaypointCountMilli174 = 20000;
inline constexpr std::int64_t kMinChannelSectionMilliM2174 = 1000;
inline constexpr std::int64_t kMaxChannelSectionMilliM2174 = 200000;
inline constexpr std::int64_t kMaxChannelDepthRatingMilliDm174 =
    1000000;
inline constexpr std::int64_t kMaxLossShareMilliPermille174 = 200000;
inline constexpr std::int64_t kMaxLinkHaulMilliTDay174 =
    1000000000;
inline constexpr std::int64_t kMaxRouteLossMilliTDay174 = 1000000000;
inline constexpr std::int64_t
    kMaxStoredCargoMilliT174 = 1000000000000LL;
inline constexpr std::int64_t kMaxOilTerminalChannelDepthRatingMilliDm174 = 30000;
inline constexpr std::int64_t kMaxFishingHarborChannelDepthRatingMilliDm174 =
    10000;
inline constexpr std::int64_t kMaxNavalBaseLossShareMilliPermille174 =
    40000;
inline constexpr std::int64_t kMinLaytimeShareMilliPermille174 = 100;
inline constexpr std::int64_t kMaxLaytimeShareMilliPermille174 =
    1000000;
inline constexpr std::int64_t kMaxDwellStageMilli174 = 5000;
inline constexpr std::int64_t kMaxHandlingNeedMilliTDay174 = 20000;
inline constexpr std::int64_t kMaxReeferNeedMilliHoursDay174 = 24000;
// Low-grade threshold: laytime share (milli
// permille) below this factor times the cargo
// handling need (milli t/day) is DwellRisk.
inline constexpr std::int64_t kDwellPerHandlingNeed174 = 20;
inline constexpr std::int64_t
    kOverstorageStoragePermille174 = 900;

enum class PortKind174 {
  ContainerTerminal,
  InlandPort,
  FerryPort,
  BulkTerminal,
  OilTerminal,
  NavalBase,
  CruiseTerminal,
  FishingHarbor,
};

inline const char* port_kind_name174(PortKind174 port_kind) {
  switch (port_kind) {
    case PortKind174::ContainerTerminal: return "container_terminal";
    case PortKind174::InlandPort: return "inland_port";
    case PortKind174::FerryPort: return "ferry_port";
    case PortKind174::BulkTerminal: return "bulk_terminal";
    case PortKind174::OilTerminal: return "oil_terminal";
    case PortKind174::NavalBase: return "naval_base";
    case PortKind174::CruiseTerminal: return "cruise_terminal";
    case PortKind174::FishingHarbor: return "fishing_harbor";
  }
  return "container_terminal";
}

// Window that defines a port_kind. A port
// authored outside its window is a
// PortKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct PortKindRange174 {
  std::int64_t area_lo;
  std::int64_t area_hi;
  std::int64_t firefighting_capacity_lo;
  std::int64_t firefighting_capacity_hi;
  std::int64_t tide_window_lo;
  std::int64_t tide_window_hi;
  std::int64_t depth_lo;
  std::int64_t depth_hi;
  std::int64_t temperature_lo;
  std::int64_t temperature_hi;
};

inline PortKindRange174 port_kind_range174(
    PortKind174 port_kind) {
  switch (port_kind) {
    case PortKind174::ContainerTerminal:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case PortKind174::InlandPort:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case PortKind174::FerryPort:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case PortKind174::BulkTerminal:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case PortKind174::OilTerminal:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case PortKind174::NavalBase:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case PortKind174::CruiseTerminal:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case PortKind174::FishingHarbor:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind174 {
  CraneYard,
  RepairDock,
  PassengerTerminal,
  Anchorage,
  FuelDock,
  Berth,
  Customs,
  StorageYard,
};

inline const char* node_kind_name174(NodeKind174 kind) {
  switch (kind) {
    case NodeKind174::CraneYard: return "crane_yard";
    case NodeKind174::RepairDock: return "repair_dock";
    case NodeKind174::PassengerTerminal:
      return "passenger_terminal";
    case NodeKind174::Anchorage: return "anchorage";
    case NodeKind174::FuelDock: return "fuel_dock";
    case NodeKind174::Berth: return "berth";
    case NodeKind174::Customs: return "customs";
    case NodeKind174::StorageYard: return "storage_yard";
  }
  return "crane_yard";
}

enum class LinkKind174 {
  TrunkRoute,
  FeederRoute,
  Connector,
  FerryRoute,
  TankerRoute,
  Channel,
};

inline const char* link_kind_name174(LinkKind174 kind) {
  switch (kind) {
    case LinkKind174::TrunkRoute: return "trunk_route";
    case LinkKind174::FeederRoute: return "feeder_route";
    case LinkKind174::Connector: return "connector";
    case LinkKind174::FerryRoute:
      return "ferry_route";
    case LinkKind174::TankerRoute:
      return "tanker_route";
    case LinkKind174::Channel: return "channel";
  }
  return "trunk_route";
}

enum class Vessel174 {
  ContainerShip,
  Barge,
  TugAssist,
  RailFerry,
  NavalVessel,
  Pipeline,
};

inline const char* vessel_name174(Vessel174 vessel) {
  switch (vessel) {
    case Vessel174::ContainerShip: return "container_ship";
    case Vessel174::Barge: return "barge";
    case Vessel174::TugAssist: return "tug_assist";
    case Vessel174::RailFerry: return "rail_ferry";
    case Vessel174::NavalVessel: return "naval_vessel";
    case Vessel174::Pipeline: return "pipeline";
  }
  return "container_ship";
}

enum class Cargo174 {
  Empty,
  General,
  HighValue,
  Perishable,
  Frozen,
  HazmatCargo,
  BulkLiquid,
  Oversize,
};

inline const char* cargo_name174(Cargo174 cargo) {
  switch (cargo) {
    case Cargo174::Empty: return "empty";
    case Cargo174::General: return "general";
    case Cargo174::HighValue: return "high_value";
    case Cargo174::Perishable: return "perishable";
    case Cargo174::Frozen: return "frozen";
    case Cargo174::HazmatCargo: return "hazmat";
    case Cargo174::BulkLiquid: return "bulk_liquid";
    case Cargo174::Oversize: return "oversize";
  }
  return "empty";
}

enum class DiagnosticKind174 {
  DuplicatePortId,
  EmptyPortName,
  ParameterOutOfRange,
  PortKindConflict,
  DuplicateNodeId,
  DuplicateLink,
  TopologyConflict,
  RouteLossConflict,
  CargoImbalance,
  DanglingNode,
  IsolatedNode,
  DisconnectedComponent,
  CapacityExceeded,
  DwellRisk,
  OverstorageRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name174(
    DiagnosticKind174 kind) {
  switch (kind) {
    case DiagnosticKind174::DuplicatePortId:
      return "DuplicatePortId";
    case DiagnosticKind174::EmptyPortName:
      return "EmptyPortName";
    case DiagnosticKind174::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind174::PortKindConflict:
      return "PortKindConflict";
    case DiagnosticKind174::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind174::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind174::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind174::RouteLossConflict:
      return "RouteLossConflict";
    case DiagnosticKind174::CargoImbalance:
      return "CargoImbalance";
    case DiagnosticKind174::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind174::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind174::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind174::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind174::DwellRisk:
      return "DwellRisk";
    case DiagnosticKind174::OverstorageRisk:
      return "OverstorageRisk";
    case DiagnosticKind174::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err174(const char* name,
                          const std::string& detail) {
  return std::string("Port174") + name + ":" + detail;
}
inline bool valid_id174(const std::string& id,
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
inline bool blank174(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free174(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp174(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node174 {
  std::string id;
  std::string name;
  NodeKind174 kind = NodeKind174::CraneYard;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t laytime_share_milli_permille = 10000;
  std::int64_t route_capacity_milli_t_day = 2000000;
  // Signed net cargo flow: positive berth
  // supply or storage_yard release, negative cargo
  // uptake or storage_yard filling, zero for
  // passive node kinds.
  std::int64_t net_cargo_flow_milli_t_day = 0;
  // StorageYard only: stored cargo never above
  // storage_yard capacity (CapacityExceeded).
  std::int64_t stored_cargo_milli_t = 0;
  std::int64_t storage_capacity_milli_t = 0;
  // Authored cargo definition. Only a storage_yard
  // authors a non-empty cargo; every other node
  // authors empty with zero stage and needs.
  Cargo174 cargo = Cargo174::Empty;
  std::int64_t dwell_stage_milli = 0;
  std::int64_t handling_need_milli_t_day = 0;
  std::int64_t reefer_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node174& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           laytime_share_milli_permille == o.laytime_share_milli_permille &&
           route_capacity_milli_t_day ==
               o.route_capacity_milli_t_day &&
           net_cargo_flow_milli_t_day == o.net_cargo_flow_milli_t_day &&
           stored_cargo_milli_t ==
               o.stored_cargo_milli_t &&
           storage_capacity_milli_t ==
               o.storage_capacity_milli_t &&
           cargo == o.cargo &&
           dwell_stage_milli == o.dwell_stage_milli &&
           handling_need_milli_t_day ==
               o.handling_need_milli_t_day &&
           reefer_need_milli_hours_day ==
               o.reefer_need_milli_hours_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link174 {
  std::string id;
  std::string name;
  LinkKind174 kind = LinkKind174::TrunkRoute;
  Vessel174 vessel = Vessel174::ContainerShip;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t waypoint_count_milli = 2000;
  std::int64_t channel_section_milli_m2 = 70000;
  std::int64_t channel_depth_rating_milli_dm = 35000;
  std::int64_t loss_share_milli_permille = 20000;
  std::int64_t cargo_flow_milli_t_day = 1000000;
  std::int64_t route_capacity_milli_t_day = 2000000;
  std::int64_t route_loss_milli_t_day = 20000;
  bool operator==(const Link174& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           vessel == o.vessel && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           waypoint_count_milli == o.waypoint_count_milli &&
           channel_section_milli_m2 == o.channel_section_milli_m2 &&
           channel_depth_rating_milli_dm == o.channel_depth_rating_milli_dm &&
           loss_share_milli_permille == o.loss_share_milli_permille &&
           cargo_flow_milli_t_day == o.cargo_flow_milli_t_day &&
           route_capacity_milli_t_day ==
               o.route_capacity_milli_t_day &&
           route_loss_milli_t_day == o.route_loss_milli_t_day;
  }
};

struct Port174 {
  std::string id;
  std::string name;
  PortKind174 kind = PortKind174::InlandPort;
  std::int64_t water_depth_milli_dm = 10000;
  std::int64_t harbor_area_milli_m2 = 5000000;
  std::int64_t firefighting_capacity_milli_kw = 50000;
  std::int64_t daily_cargo_demand_milli_t = 60000000;
  // Authored daily capacity, milli t per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_berth_capacity_milli_t = 120000000;
  std::int64_t cargo_inbound_milli_t_day = 70000000;
  std::int64_t cargo_outbound_milli_t_day = 60000000;
  std::int64_t cargo_losses_milli_t_day = 10000000;
  std::int64_t tide_window_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node174> nodes;
  std::vector<Link174> links;
  const Node174* find_node(const std::string& node_id) const {
    for (const Node174& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link174* find_link(
      const std::string& link_id) const {
    for (const Link174& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Port174& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           water_depth_milli_dm == o.water_depth_milli_dm &&
           harbor_area_milli_m2 == o.harbor_area_milli_m2 &&
           firefighting_capacity_milli_kw == o.firefighting_capacity_milli_kw &&
           daily_cargo_demand_milli_t ==
               o.daily_cargo_demand_milli_t &&
           daily_berth_capacity_milli_t ==
               o.daily_berth_capacity_milli_t &&
           cargo_inbound_milli_t_day ==
               o.cargo_inbound_milli_t_day &&
           cargo_outbound_milli_t_day ==
               o.cargo_outbound_milli_t_day &&
           cargo_losses_milli_t_day ==
               o.cargo_losses_milli_t_day &&
           tide_window_share_milli_permille ==
               o.tide_window_share_milli_permille &&
           temperature_milli_c == o.temperature_milli_c &&
           nodes == o.nodes && links == o.links;
  }
};

struct State174 {
  std::size_t capacity = 64;  // authored port rows
  // Authored node / link bounds per port.
  std::size_t max_nodes_per_port = 128;
  std::size_t max_links_per_port = 256;
  // Authored total-length bound per port, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_port = 100000000;
  std::vector<Port174> ports;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicatePortId diagnostic, never used.
  const Port174* find_port(const std::string& id) const {
    for (const Port174& port : ports)
      if (port.id == id) return &port;
    return nullptr;
  }
  bool operator==(const State174& o) const {
    return capacity == o.capacity &&
           max_nodes_per_port == o.max_nodes_per_port &&
           max_links_per_port ==
               o.max_links_per_port &&
           max_total_length_per_port ==
               o.max_total_length_per_port &&
           ports == o.ports &&
           authored_only == o.authored_only;
  }
};

inline State174 make_default_state174() { return State174(); }

inline Node174 make_node174(
    const std::string& id, const std::string& name,
    NodeKind174 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t laytime_share_milli_permille,
    std::int64_t route_capacity_milli_t_day,
    std::int64_t net_cargo_flow_milli_t_day,
    std::int64_t stored_cargo_milli_t = 0,
    std::int64_t storage_capacity_milli_t = 0) {
  Node174 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.laytime_share_milli_permille = laytime_share_milli_permille;
  node.route_capacity_milli_t_day = route_capacity_milli_t_day;
  node.net_cargo_flow_milli_t_day = net_cargo_flow_milli_t_day;
  node.stored_cargo_milli_t = stored_cargo_milli_t;
  node.storage_capacity_milli_t = storage_capacity_milli_t;
  if (kind == NodeKind174::StorageYard) {
    // Convenience cargo definition for a cargo
    // node; set_node174 authors it atomically
    // when a different cargo is wanted.
    node.cargo = Cargo174::General;
    node.dwell_stage_milli = 3000;
    node.handling_need_milli_t_day = 5000;
    node.reefer_need_milli_hours_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link174 make_link174(
    const std::string& id, const std::string& name,
    LinkKind174 kind, Vessel174 vessel,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t waypoint_count_milli, std::int64_t channel_section_milli_m2,
    std::int64_t channel_depth_rating_milli_dm,
    std::int64_t loss_share_milli_permille,
    std::int64_t cargo_flow_milli_t_day,
    std::int64_t route_capacity_milli_t_day,
    std::int64_t route_loss_milli_t_day) {
  Link174 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.vessel = vessel;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.waypoint_count_milli = waypoint_count_milli;
  link.channel_section_milli_m2 = channel_section_milli_m2;
  link.channel_depth_rating_milli_dm = channel_depth_rating_milli_dm;
  link.loss_share_milli_permille = loss_share_milli_permille;
  link.cargo_flow_milli_t_day = cargo_flow_milli_t_day;
  link.route_capacity_milli_t_day = route_capacity_milli_t_day;
  link.route_loss_milli_t_day = route_loss_milli_t_day;
  return link;
}

inline Port174 make_port174(
    const std::string& id, const std::string& name,
    PortKind174 kind, std::int64_t water_depth_milli_dm,
    std::int64_t harbor_area_milli_m2,
    std::int64_t firefighting_capacity_milli_kw,
    std::int64_t daily_cargo_demand_milli_t,
    std::int64_t daily_berth_capacity_milli_t,
    std::int64_t cargo_inbound_milli_t_day,
    std::int64_t cargo_outbound_milli_t_day,
    std::int64_t cargo_losses_milli_t_day,
    std::int64_t tide_window_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Port174 port;
  port.id = id;
  port.name = name;
  port.kind = kind;
  port.water_depth_milli_dm = water_depth_milli_dm;
  port.harbor_area_milli_m2 = harbor_area_milli_m2;
  port.firefighting_capacity_milli_kw = firefighting_capacity_milli_kw;
  port.daily_cargo_demand_milli_t =
      daily_cargo_demand_milli_t;
  port.daily_berth_capacity_milli_t =
      daily_berth_capacity_milli_t;
  port.cargo_inbound_milli_t_day = cargo_inbound_milli_t_day;
  port.cargo_outbound_milli_t_day = cargo_outbound_milli_t_day;
  port.cargo_losses_milli_t_day =
      cargo_losses_milli_t_day;
  port.tide_window_share_milli_permille =
      tide_window_share_milli_permille;
  port.temperature_milli_c = temperature_milli_c;
  return port;
}

// ---- Pure-function data layer ----------------------
// Pure functions of the authored rows. Distinct
// nodes / links are first rows per id;
// duplicate rows never contribute.
inline std::vector<const Node174*> distinct_nodes174(
    const Port174& port) {
  std::vector<const Node174*> out;
  std::set<std::string> seen;
  for (const Node174& node : port.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link174*> distinct_links174(
    const Port174& port) {
  std::vector<const Link174*> out;
  std::set<std::string> seen;
  for (const Link174& link : port.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree174(const Port174& port,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node174* node : distinct_nodes174(port))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link174* link :
       distinct_links174(port)) {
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
inline std::size_t component_count174(
    const Port174& port) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node174* node : distinct_nodes174(port))
    node_ids.insert(node->id);
  for (const Link174* link :
       distinct_links174(port)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::set<std::string> viportd;
  std::size_t components = 0;
  for (const auto& entry : adjacency) {
    if (!viportd.insert(entry.first).second) continue;
    ++components;
    std::vector<std::string> stack;
    stack.push_back(entry.first);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      for (const std::string& next : adjacency[at])
        if (viportd.insert(next).second) stack.push_back(next);
    }
  }
  return components;
}

inline std::size_t node_kind_count174(const Port174& port,
                                      NodeKind174 kind) {
  std::size_t count = 0;
  for (const Node174* node : distinct_nodes174(port))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count174(
    const Port174& port, LinkKind174 kind) {
  std::size_t count = 0;
  for (const Link174* link :
       distinct_links174(port))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count174(
    const Port174& port) {
  std::set<int> seen;
  for (const Node174* node : distinct_nodes174(port))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count174(
    const Port174& port) {
  std::set<int> seen;
  for (const Link174* link :
       distinct_links174(port))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_vessel_count174(
    const Port174& port) {
  std::set<int> seen;
  for (const Link174* link :
       distinct_links174(port))
    seen.insert(static_cast<int>(link->vessel));
  return seen.size();
}

inline std::int64_t total_length174(
    const Port174& port) {
  std::int64_t total = 0;
  for (const Link174* link :
       distinct_links174(port))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_cargo_flow174(
    const Port174& port) {
  std::int64_t total = 0;
  for (const Link174* link :
       distinct_links174(port))
    total += link->cargo_flow_milli_t_day;
  return total;
}

inline std::int64_t total_link_route_capacity174(
    const Port174& port) {
  std::int64_t total = 0;
  for (const Link174* link :
       distinct_links174(port))
    total += link->route_capacity_milli_t_day;
  return total;
}

// Mean link channel depth rating, milli dm; zero with
// no links.
inline std::int64_t mean_channel_depth_rating174(
    const Port174& port) {
  const std::size_t count = distinct_links174(port).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link174* link :
       distinct_links174(port))
    total += link->channel_depth_rating_milli_dm;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_waypoint_count174(
    const Port174& port) {
  const std::size_t count = distinct_links174(port).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link174* link :
       distinct_links174(port))
    total += link->waypoint_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// Cargo inbound minus cargo outbound minus cargo losses
// losses,
// milli t per day; zero is exact authored
// cargo conservation.
inline std::int64_t inventory_residual174(
    const Port174& port) {
  return port.cargo_inbound_milli_t_day -
         port.cargo_outbound_milli_t_day -
         port.cargo_losses_milli_t_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille174(
    const Port174& port) {
  if (port.daily_berth_capacity_milli_t <= 0) return 0;
  return port.daily_cargo_demand_milli_t * 1000 /
         port.daily_berth_capacity_milli_t;
}

// Authored route_loss at the authored flow and route_loss
// share, milli t/day: cargo_flow_milli_t_day *
// loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored route_loss is returned so no
// route_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_route_loss174(const Link174& link) {
  if (link.cargo_flow_milli_t_day < 0 ||
      link.cargo_flow_milli_t_day > kMaxLinkHaulMilliTDay174 ||
      link.loss_share_milli_permille < 0 ||
      link.loss_share_milli_permille >
          kMaxLossShareMilliPermille174)
    return link.route_loss_milli_t_day;
  return link.cargo_flow_milli_t_day *
         link.loss_share_milli_permille / 1000000;
}

// Connectivity index in permille: link
// richness (20 per distinct link) plus
// node-kind breadth (60 per distinct node kind)
// plus link-kind breadth (60 per distinct
// link kind) plus vessel breadth (40 per
// distinct vessel), capped at 1000, divided by
// the connected-component count (a split port
// is less connected). Authored arithmetic only,
// not a measured port index.
inline std::int64_t connectivity_permille174(
    const Port174& port) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links174(port).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count174(port)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count174(port)) *
          60 +
      static_cast<std::int64_t>(
          distinct_vessel_count174(port)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count174(port);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille174(
    const Port174& port) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille174(port) / 2);
  const std::int64_t score =
      connectivity_permille174(port) - penalty;
  return score < 0 ? 0 : score;
}

// Mean dwell stage over distinct cargo nodes,
// milli stages; zero with no cargo node.
inline std::int64_t mean_dwell_stage174(
    const Port174& port) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node174* node : distinct_nodes174(port))
    if (node->kind == NodeKind174::StorageYard) {
      total += node->dwell_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock handling need over distinct
// cargo nodes, milli t/day.
inline std::int64_t total_handling_need174(
    const Port174& port) {
  std::int64_t total = 0;
  for (const Node174* node : distinct_nodes174(port))
    if (node->kind == NodeKind174::StorageYard)
      total += node->handling_need_milli_t_day;
  return total;
}

// Mean reefer need over distinct cargo nodes,
// milli hours/day; zero with no cargo node.
inline std::int64_t mean_reefer_need174(
    const Port174& port) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node174* node : distinct_nodes174(port))
    if (node->kind == NodeKind174::StorageYard) {
      total += node->reefer_need_milli_hours_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state174(const State174& state) {
  if (!state.authored_only)
    return detail::err174("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxPorts174)
    return detail::err174(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_port < 1 ||
      state.max_nodes_per_port > kMaxNodesPerPort174)
    return detail::err174(
        "MaxNodesInvalid",
        "max_nodes_per_port=" +
            std::to_string(state.max_nodes_per_port));
  if (state.max_links_per_port < 1 ||
      state.max_links_per_port >
          kMaxLinksPerPort174)
    return detail::err174(
        "MaxLinksInvalid",
        "max_links_per_port=" +
            std::to_string(state.max_links_per_port));
  if (state.max_total_length_per_port < 1 ||
      state.max_total_length_per_port > 4000000000000LL)
    return detail::err174(
        "MaxTotalLengthInvalid",
        "max_total_length_per_port=" +
            std::to_string(state.max_total_length_per_port));
  if (state.ports.size() > kMaxPorts174)
    return detail::err174(
        "PortCountOverCap",
        "count=" + std::to_string(state.ports.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Port174& port : state.ports) {
    if (!detail::valid_id174(port.id, kMaxIdLength174))
      return detail::err174("PortIdInvalid",
                            "id=" + port.id);
    if (port.name.size() > kMaxNameLength174 ||
        !detail::control_free174(port.name))
      return detail::err174("PortNameInvalid",
                            "id=" + port.id);
    if (!wide(port.water_depth_milli_dm) ||
        !wide(port.harbor_area_milli_m2) ||
        !wide(port.firefighting_capacity_milli_kw) ||
        !wide(port.daily_cargo_demand_milli_t) ||
        !wide(port.daily_berth_capacity_milli_t) ||
        !wide(port.cargo_inbound_milli_t_day) ||
        !wide(port.cargo_outbound_milli_t_day) ||
        !wide(port.cargo_losses_milli_t_day) ||
        !wide(port.tide_window_share_milli_permille) ||
        !wide(port.temperature_milli_c))
      return detail::err174("PortParameterInvalid",
                            "id=" + port.id);
    if (port.nodes.size() > kMaxNodesPerPort174)
      return detail::err174(
          "NodeCountOverCap",
          "id=" + port.id +
              ":count=" + std::to_string(port.nodes.size()));
    for (const Node174& node : port.nodes) {
      if (!detail::valid_id174(node.id, kMaxNodeIdLength174))
        return detail::err174(
            "NodeIdInvalid",
            "port=" + port.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength174 ||
          !detail::control_free174(node.name))
        return detail::err174(
            "NodeNameInvalid",
            "port=" + port.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.laytime_share_milli_permille) ||
          !wide(node.route_capacity_milli_t_day) ||
          !wide(node.net_cargo_flow_milli_t_day) ||
          !wide(node.stored_cargo_milli_t) ||
          !wide(node.storage_capacity_milli_t) ||
          !wide(node.dwell_stage_milli) ||
          !wide(node.handling_need_milli_t_day) ||
          !wide(node.reefer_need_milli_hours_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err174(
            "NodeParameterInvalid",
            "port=" + port.id + ":node=" + node.id);
    }
    if (port.links.size() > kMaxLinksPerPort174)
      return detail::err174(
          "LinkCountOverCap",
          "id=" + port.id + ":count=" +
              std::to_string(port.links.size()));
    for (const Link174& link : port.links) {
      if (!detail::valid_id174(link.id, kMaxNodeIdLength174))
        return detail::err174(
            "LinkIdInvalid",
            "port=" + port.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength174 ||
          !detail::control_free174(link.name))
        return detail::err174(
            "LinkNameInvalid",
            "port=" + port.id +
                ":link=" + link.id);
      if (!detail::valid_id174(link.from_node,
                               kMaxNodeIdLength174) ||
          !detail::valid_id174(link.to_node,
                               kMaxNodeIdLength174))
        return detail::err174(
            "LinkNodeInvalid",
            "port=" + port.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.waypoint_count_milli) ||
          !wide(link.channel_section_milli_m2) ||
          !wide(link.channel_depth_rating_milli_dm) ||
          !wide(link.loss_share_milli_permille) ||
          !wide(link.cargo_flow_milli_t_day) ||
          !wide(link.route_capacity_milli_t_day) ||
          !wide(link.route_loss_milli_t_day))
        return detail::err174(
            "LinkParameterInvalid",
            "port=" + port.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic174 {
  DiagnosticKind174 kind =
      DiagnosticKind174::ParameterOutOfRange;
  std::string entity;     // port / node / link / ports
  std::string subject;    // port id (or ports)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // port row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic174 make_diagnostic174(
    DiagnosticKind174 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic174 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err174(diagnostic_kind_name174(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain174 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain174> port_domains174(
    const Port174& port) {
  std::vector<ParamDomain174> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain174 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("water_depth_milli_dm", port.water_depth_milli_dm,
      kMinWaterDepthMilliDm174, kMaxWaterDepthMilliDm174);
  add("harbor_area_milli_m2", port.harbor_area_milli_m2,
      1, kMaxHarborAreaMilliM2174);
  add("firefighting_capacity_milli_kw", port.firefighting_capacity_milli_kw,
      0, kMaxFirefightingCapacityMilliKw174);
  add("daily_cargo_demand_milli_t",
      port.daily_cargo_demand_milli_t, 0,
      kMaxDailyCargoMilliT174);
  add("daily_berth_capacity_milli_t",
      port.daily_berth_capacity_milli_t, 0,
      kMaxDailyCargoMilliT174);
  add("cargo_inbound_milli_t_day",
      port.cargo_inbound_milli_t_day, 0,
      kMaxCargoMilliTDay174);
  add("cargo_outbound_milli_t_day",
      port.cargo_outbound_milli_t_day, 0, kMaxCargoMilliTDay174);
  add("cargo_losses_milli_t_day",
      port.cargo_losses_milli_t_day, 0,
      kMaxCargoMilliTDay174);
  add("tide_window_share_milli_permille",
      port.tide_window_share_milli_permille, 0,
      kMaxTideWindowShareMilliPermille174);
  add("temperature_milli_c", port.temperature_milli_c,
      kMinTemperatureMilliC174, kMaxTemperatureMilliC174);
  return domains;
}
inline std::vector<ParamDomain174> node_domains174(
    const Node174& node) {
  std::vector<ParamDomain174> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain174 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM174,
      kMaxCoordinateMilliM174);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM174,
      kMaxCoordinateMilliM174);
  add("laytime_share_milli_permille",
      node.laytime_share_milli_permille,
      kMinLaytimeShareMilliPermille174,
      kMaxLaytimeShareMilliPermille174);
  add("route_capacity_milli_t_day", node.route_capacity_milli_t_day,
      0, kMaxNodeRouteCapacityMilliTDay174);
  add("net_cargo_flow_milli_t_day", node.net_cargo_flow_milli_t_day,
      -kMaxNetCargoFlowMilliTDay174, kMaxNetCargoFlowMilliTDay174);
  add("stored_cargo_milli_t", node.stored_cargo_milli_t,
      0, kMaxStoredCargoMilliT174);
  add("storage_capacity_milli_t",
      node.storage_capacity_milli_t, 0,
      kMaxStoredCargoMilliT174);
  add("dwell_stage_milli", node.dwell_stage_milli, 0,
      kMaxDwellStageMilli174);
  add("handling_need_milli_t_day",
      node.handling_need_milli_t_day, 0,
      kMaxHandlingNeedMilliTDay174);
  add("reefer_need_milli_hours_day",
      node.reefer_need_milli_hours_day, 0,
      kMaxReeferNeedMilliHoursDay174);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC174, kMaxTemperatureMilliC174);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC174, kMaxTemperatureMilliC174);
  return domains;
}
inline std::vector<ParamDomain174> link_domains174(
    const Link174& link) {
  std::vector<ParamDomain174> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain174 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm174);
  add("waypoint_count_milli", link.waypoint_count_milli,
      kMinWaypointCountMilli174, kMaxWaypointCountMilli174);
  add("channel_section_milli_m2", link.channel_section_milli_m2, kMinChannelSectionMilliM2174,
      kMaxChannelSectionMilliM2174);
  add("channel_depth_rating_milli_dm", link.channel_depth_rating_milli_dm, 0,
      kMaxChannelDepthRatingMilliDm174);
  add("loss_share_milli_permille",
      link.loss_share_milli_permille, 0,
      kMaxLossShareMilliPermille174);
  add("cargo_flow_milli_t_day", link.cargo_flow_milli_t_day, 0,
      kMaxLinkHaulMilliTDay174);
  add("route_capacity_milli_t_day",
      link.route_capacity_milli_t_day, 0,
      kMaxLinkHaulMilliTDay174);
  add("route_loss_milli_t_day", link.route_loss_milli_t_day, 0,
      kMaxRouteLossMilliTDay174);
  return domains;
}
// First port_kind rule the port breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string port_kind_conflict174(
    const Port174& port, std::string* field) {
  const PortKindRange174 range =
      port_kind_range174(port.kind);
  const auto check = [field](const char* name,
                             std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) -> std::string {
    if (value >= lo && value <= hi) return "";
    *field = name;
    return std::string(name) + "=" + std::to_string(value) +
           ":port_kind_range=" + std::to_string(lo) + ".." +
           std::to_string(hi);
  };
  std::string conflict = check("harbor_area_milli_m2",
                               port.harbor_area_milli_m2,
                               range.area_lo, range.area_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("firefighting_capacity_milli_kw",
                   port.firefighting_capacity_milli_kw, range.firefighting_capacity_lo,
                   range.firefighting_capacity_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("tide_window_share_milli_permille",
                   port.tide_window_share_milli_permille,
                   range.tide_window_lo, range.tide_window_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("water_depth_milli_dm",
                   port.water_depth_milli_dm,
                   range.depth_lo, range.depth_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("temperature_milli_c",
                   port.temperature_milli_c,
                   range.temperature_lo, range.temperature_hi);
  if (!conflict.empty()) return conflict;
  field->clear();
  return "";
}
// First topology contradiction of a link in its
// port; empty when it agrees. Heal fixes every
// broken rule of the link at once. End node kinds
// are only judged when both nodes exist (a
// dangling node is its own diagnostic).
inline std::string link_conflict174(
    const Port174& port, const Link174& link,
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
  if (link.kind == LinkKind174::FeederRoute &&
      port.kind != PortKind174::InlandPort &&
      port.kind != PortKind174::FerryPort &&
      port.kind != PortKind174::BulkTerminal &&
      port.kind != PortKind174::CruiseTerminal)
    return conflict(
        "kind",
        std::string("kind=feeder_route:port_kind=") +
            port_kind_name174(port.kind) +
            ":expected=inland_port_or_ferry_port_or_"
            "bulk_terminal_or_cruise_terminal");
  if (link.vessel == Vessel174::NavalVessel &&
      port.kind != PortKind174::NavalBase &&
      port.kind != PortKind174::FerryPort &&
      port.kind != PortKind174::BulkTerminal)
    return conflict(
        "vessel",
        std::string("vessel=naval_vessel:port_kind=") +
            port_kind_name174(port.kind) +
            ":expected=naval_base_or_ferry_port_or_"
            "bulk_terminal");
  if (port.kind == PortKind174::NavalBase &&
      link.vessel != Vessel174::NavalVessel)
    return conflict(
        "vessel",
        std::string("vessel=") +
            vessel_name174(link.vessel) +
            ":port_kind=naval_base:expected=naval_vessel");
  if (port.kind == PortKind174::OilTerminal &&
      link.channel_depth_rating_milli_dm >
          kMaxOilTerminalChannelDepthRatingMilliDm174)
    return conflict(
        "channel_depth_rating_milli_dm",
        "port_kind=oil_terminal:channel_depth_rating_milli_dm=" +
            std::to_string(link.channel_depth_rating_milli_dm) +
            ":expected<=" +
            std::to_string(kMaxOilTerminalChannelDepthRatingMilliDm174));
  if (port.kind == PortKind174::FishingHarbor &&
      link.channel_depth_rating_milli_dm >
          kMaxFishingHarborChannelDepthRatingMilliDm174)
    return conflict(
        "channel_depth_rating_milli_dm",
        "port_kind=fishing_harbor:channel_depth_rating_milli_dm=" +
            std::to_string(link.channel_depth_rating_milli_dm) +
            ":expected<=" +
            std::to_string(kMaxFishingHarborChannelDepthRatingMilliDm174));
  if (port.kind == PortKind174::NavalBase &&
      link.loss_share_milli_permille >
          kMaxNavalBaseLossShareMilliPermille174)
    return conflict(
        "loss_share_milli_permille",
        "port_kind=naval_base:loss_share_milli_permille=" +
            std::to_string(link.loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxNavalBaseLossShareMilliPermille174));
  if (link.channel_depth_rating_milli_dm >= 0 &&
      link.channel_depth_rating_milli_dm <
          port.water_depth_milli_dm &&
      port.water_depth_milli_dm >=
          kMinWaterDepthMilliDm174 &&
      port.water_depth_milli_dm <=
          kMaxWaterDepthMilliDm174)
    return conflict(
        "channel_depth_rating_milli_dm",
        "channel_depth_rating_milli_dm=" +
            std::to_string(link.channel_depth_rating_milli_dm) +
            ":water_depth_milli_dm=" +
            std::to_string(port.water_depth_milli_dm) +
            ":expected=rating_at_least_nominal");
  if (link.waypoint_count_milli % 1000 != 0)
    return conflict(
        "waypoint_count_milli",
        "waypoint_count_milli=" +
            std::to_string(link.waypoint_count_milli) +
            ":expected=whole_waypoints");
  const Node174* from = port.find_node(link.from_node);
  const Node174* to = port.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind174::FerryRoute &&
        from->kind != NodeKind174::PassengerTerminal &&
        to->kind != NodeKind174::PassengerTerminal)
      return conflict(
          "kind",
          "kind=ferry_route:from_kind=" +
              std::string(node_kind_name174(from->kind)) +
              ":to_kind=" + node_kind_name174(to->kind) +
              ":expected=passenger_terminal_node_at_an_end");
    if (link.kind == LinkKind174::TankerRoute &&
        from->kind != NodeKind174::Anchorage &&
        from->kind != NodeKind174::FuelDock &&
        to->kind != NodeKind174::Anchorage &&
        to->kind != NodeKind174::FuelDock)
      return conflict(
          "kind",
          "kind=tanker_route:from_kind=" +
              std::string(node_kind_name174(from->kind)) +
              ":to_kind=" + node_kind_name174(to->kind) +
              ":expected=anchorage_or_fuel_dock_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored route_loss disagrees with flow times
// route_loss share; empty when it agrees within ten
// percent plus 1000 milli t/day.
inline std::string route_loss_conflict174(
    const Link174& link, std::string* field) {
  const std::int64_t expected =
      expected_route_loss174(link);
  const std::int64_t tolerance =
      1000 + (expected > 0 ? expected / 10 : 0);
  const std::int64_t delta =
      link.route_loss_milli_t_day > expected
          ? link.route_loss_milli_t_day - expected
          : expected - link.route_loss_milli_t_day;
  if (delta <= tolerance) {
    field->clear();
    return "";
  }
  *field = "route_loss_milli_t_day";
  return "route_loss_milli_t_day=" +
         std::to_string(link.route_loss_milli_t_day) +
         ":load_times_loss_share=" +
         std::to_string(expected) +
         ":tolerance=" + std::to_string(tolerance);
}
inline std::string link_signature174(
    const Link174& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name174(link.kind) + "|" +
         vessel_name174(link.vessel) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.waypoint_count_milli) + "|" +
         std::to_string(link.channel_section_milli_m2) + "|" +
         std::to_string(link.channel_depth_rating_milli_dm) + "|" +
         std::to_string(link.loss_share_milli_permille) + "|" +
         std::to_string(link.cargo_flow_milli_t_day) + "|" +
         std::to_string(link.route_capacity_milli_t_day) + "|" +
         std::to_string(link.route_loss_milli_t_day);
}
}  // namespace detail

inline std::vector<Diagnostic174> diagnostics174(
    const State174& state) {
  std::vector<Diagnostic174> out;
  if (state.ports.size() > state.capacity) {
    out.push_back(detail::make_diagnostic174(
        DiagnosticKind174::CapacityExceeded, "ports",
        "ports", "capacity", state.ports.size(), 0,
        "ports=" + std::to_string(state.ports.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_ports;
  for (std::size_t i = 0; i < state.ports.size(); ++i) {
    const Port174& port = state.ports[i];
    if (!seen_ports.insert(port.id).second) {
      out.push_back(detail::make_diagnostic174(
          DiagnosticKind174::DuplicatePortId, "port",
          port.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank174(port.name)) {
      out.push_back(detail::make_diagnostic174(
          DiagnosticKind174::EmptyPortName, "port",
          port.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain174& domain :
         detail::port_domains174(port)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic174(
          DiagnosticKind174::ParameterOutOfRange, "port",
          port.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::port_kind_conflict174(port, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic174(
          DiagnosticKind174::PortKindConflict, "port",
          port.id, conflict_field, i, 0,
          std::string("port_kind=") +
              port_kind_name174(port.kind) + ":" +
              conflict));
    }
    if (inventory_residual174(port) != 0) {
      out.push_back(detail::make_diagnostic174(
          DiagnosticKind174::CargoImbalance, "port",
          port.id, "cargo_inbound_milli_t_day", i, 0,
          "cargo_inbound_milli_t_day=" +
              std::to_string(port.cargo_inbound_milli_t_day) +
              ":cargo_outbound_milli_t_day=" +
              std::to_string(port.cargo_outbound_milli_t_day) +
              ":cargo_losses_milli_t_day=" +
              std::to_string(
                  port.cargo_losses_milli_t_day) +
              ":residual=" +
              std::to_string(inventory_residual174(port)) +
              ":expected=supply_equals_cargo_outbound_plus_losses"));
    }
    if (port.daily_cargo_demand_milli_t >
        port.daily_berth_capacity_milli_t) {
      out.push_back(detail::make_diagnostic174(
          DiagnosticKind174::CapacityExceeded, "port",
          port.id, "daily_berth_capacity_milli_t", i, 0,
          "daily_cargo_demand_milli_t=" +
              std::to_string(
                  port.daily_cargo_demand_milli_t) +
              ":daily_berth_capacity_milli_t=" +
              std::to_string(
                  port.daily_berth_capacity_milli_t)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node174& node : port.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < port.nodes.size(); ++s) {
      const Node174& node = port.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::DuplicateNodeId, "node",
            port.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain174& domain :
           detail::node_domains174(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::ParameterOutOfRange, "node",
            port.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree174(port, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::IsolatedNode, "node", port.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name174(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind174::RepairDock &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::TopologyConflict, "node",
            port.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=repair_dock:degree=" +
                std::to_string(degree) +
                ":expected=repair_dock_degree_one"));
      } else if (node.kind == NodeKind174::CraneYard &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::TopologyConflict, "node",
            port.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=crane_yard:degree=" +
                std::to_string(degree) +
                ":expected=crane_yard_degree_at_least_two"));
      }
      // Net cargo flow sign must agree with the node kind:
      // berth >= 0, customs <= 0, passive
      // exactly 0, storage_yard either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind174::Berth &&
          node.kind != NodeKind174::Customs &&
          node.kind != NodeKind174::StorageYard;
      if ((node.kind == NodeKind174::Berth &&
           node.net_cargo_flow_milli_t_day < 0) ||
          (node.kind == NodeKind174::Customs &&
           node.net_cargo_flow_milli_t_day > 0) ||
          (passive && node.net_cargo_flow_milli_t_day != 0)) {
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::TopologyConflict, "node",
            port.id, node.id + ":net_cargo_flow_milli_t_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name174(node.kind) +
                ":net_cargo_flow_milli_t_day=" +
                std::to_string(node.net_cargo_flow_milli_t_day) +
                ":expected=net_flow_sign_matches_kind"));
      }
      if (node.net_cargo_flow_milli_t_day >
              node.route_capacity_milli_t_day ||
          node.net_cargo_flow_milli_t_day <
              -node.route_capacity_milli_t_day) {
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::CapacityExceeded, "node",
            port.id, node.id + ":route_capacity_milli_t_day",
            i, s,
            "node=" + node.id + ":net_cargo_flow_milli_t_day=" +
                std::to_string(node.net_cargo_flow_milli_t_day) +
                ":route_capacity_milli_t_day=" +
                std::to_string(node.route_capacity_milli_t_day)));
      }
      if (node.kind != NodeKind174::StorageYard &&
          (node.stored_cargo_milli_t != 0 ||
           node.storage_capacity_milli_t != 0)) {
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::TopologyConflict, "node",
            port.id, node.id + ":stored_cargo_milli_t",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name174(node.kind) +
                ":stored_cargo_milli_t=" +
                std::to_string(node.stored_cargo_milli_t) +
                ":storage_capacity_milli_t=" +
                std::to_string(
                    node.storage_capacity_milli_t) +
                ":expected=storage_yard_node_only"));
      }
      if (node.kind == NodeKind174::StorageYard &&
          node.net_cargo_flow_milli_t_day != 0 &&
          node.storage_capacity_milli_t == 0) {
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::TopologyConflict, "node",
            port.id, node.id + ":storage_capacity_milli_t",
            i, s,
            "node=" + node.id +
                ":kind=storage_yard:net_cargo_flow_milli_t_day=" +
                std::to_string(node.net_cargo_flow_milli_t_day) +
                ":storage_capacity_milli_t=0"
                ":expected=storage_capacity_for_net_flow"));
      }
      if (node.stored_cargo_milli_t >
          node.storage_capacity_milli_t) {
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::CapacityExceeded, "node",
            port.id, node.id + ":storage_capacity_milli_t",
            i, s,
            "node=" + node.id +
                ":stored_cargo_milli_t=" +
                std::to_string(node.stored_cargo_milli_t) +
                ":storage_capacity_milli_t=" +
                std::to_string(
                    node.storage_capacity_milli_t)));
      }
      // Cargo definition agreement, dwell,
      // overstorage and temperature window.
      const bool storage_yard =
          node.kind == NodeKind174::StorageYard;
      if ((storage_yard && node.cargo == Cargo174::Empty) ||
          (!storage_yard && node.cargo != Cargo174::Empty) ||
          (storage_yard &&
           (node.dwell_stage_milli < 1000 ||
            node.handling_need_milli_t_day <= 0 ||
            node.reefer_need_milli_hours_day <= 0)) ||
          (!storage_yard &&
           (node.dwell_stage_milli != 0 ||
            node.handling_need_milli_t_day != 0 ||
            node.reefer_need_milli_hours_day != 0))) {
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::TopologyConflict, "node",
            port.id, node.id + ":cargo", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name174(node.kind) +
                ":cargo=" + cargo_name174(node.cargo) +
                ":dwell_stage_milli=" +
                std::to_string(node.dwell_stage_milli) +
                ":handling_need_milli_t_day=" +
                std::to_string(
                    node.handling_need_milli_t_day) +
                ":reefer_need_milli_hours_day=" +
                std::to_string(
                    node.reefer_need_milli_hours_day) +
                ":expected=cargo_definition_matches_kind"));
      }
      if (storage_yard && node.cargo != Cargo174::Empty &&
          node.handling_need_milli_t_day > 0 &&
          node.laytime_share_milli_permille <
              node.handling_need_milli_t_day *
                  kDwellPerHandlingNeed174) {
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::DwellRisk, "node", port.id,
            node.id + ":laytime_share_milli_permille", i, s,
            "node=" + node.id +
                ":cargo=" + cargo_name174(node.cargo) +
                ":laytime_share_milli_permille=" +
                std::to_string(
                    node.laytime_share_milli_permille) +
                ":handling_need_milli_t_day=" +
                std::to_string(
                    node.handling_need_milli_t_day) +
                ":expected=laytime_share_at_least_twenty_per_"
                "handling_need"));
      }
      // Overstorage: stored cargo above 900 permille
      // of storage capacity; high_value cargo and
      // naval_base ports are exempt.
      if (storage_yard && node.cargo != Cargo174::Empty &&
          node.cargo != Cargo174::HighValue &&
          port.kind != PortKind174::NavalBase &&
          node.storage_capacity_milli_t > 0 &&
          node.stored_cargo_milli_t * 1000 >
              kOverstorageStoragePermille174 *
                  node.storage_capacity_milli_t) {
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::OverstorageRisk, "node", port.id,
            node.id + ":stored_cargo_milli_t", i, s,
            "node=" + node.id +
                ":cargo=" + cargo_name174(node.cargo) +
                ":stored_cargo_milli_t=" +
                std::to_string(node.stored_cargo_milli_t) +
                ":storage_capacity_milli_t=" +
                std::to_string(
                    node.storage_capacity_milli_t) +
                ":expected=stored_at_most_900_permille_of_"
                "storage_capacity_or_high_value_or_"
                "naval_base_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (storage_yard && node.cargo != Cargo174::Empty &&
           (port.temperature_milli_c <
                node.temp_min_milli_c ||
            port.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::TemperatureConflict, "node",
            port.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":cargo=" + cargo_name174(node.cargo) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":port_temperature_milli_c=" +
                std::to_string(port.temperature_milli_c) +
                ":expected=ambient_inside_cargo_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < port.links.size(); ++s) {
      const Link174& link = port.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::DuplicateLink, "link",
            port.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature174(link))
               .second) {
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::DuplicateLink, "link",
            port.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain174& domain :
           detail::link_domains174(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::ParameterOutOfRange, "link",
            port.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict174(port, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::TopologyConflict, "link",
            port.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::route_loss_conflict174(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::RouteLossConflict, "link",
            port.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.cargo_flow_milli_t_day >
          link.route_capacity_milli_t_day) {
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::CapacityExceeded, "link",
            port.id,
            link.id + ":route_capacity_milli_t_day", i, s,
            "link=" + link.id +
                ":cargo_flow_milli_t_day=" +
                std::to_string(link.cargo_flow_milli_t_day) +
                ":route_capacity_milli_t_day=" +
                std::to_string(
                    link.route_capacity_milli_t_day)));
      }
      const bool from_missing =
          node_ids.find(link.from_node) == node_ids.end();
      const bool to_missing =
          node_ids.find(link.to_node) == node_ids.end();
      if (from_missing || to_missing) {
        out.push_back(detail::make_diagnostic174(
            DiagnosticKind174::DanglingNode, "link",
            port.id,
            link.id + ":" +
                (from_missing ? "from_node" : "to_node"),
            i, s,
            "link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node +
                ":expected=node_id_in_port"));
      }
    }
    const std::size_t components = component_count174(port);
    if (components > 1) {
      out.push_back(detail::make_diagnostic174(
          DiagnosticKind174::DisconnectedComponent, "port",
          port.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (port.nodes.size() > state.max_nodes_per_port) {
      out.push_back(detail::make_diagnostic174(
          DiagnosticKind174::CapacityExceeded, "port",
          port.id, "nodes", i, port.nodes.size(),
          "nodes=" + std::to_string(port.nodes.size()) +
              ":max_nodes_per_port=" +
              std::to_string(state.max_nodes_per_port)));
    }
    if (port.links.size() >
        state.max_links_per_port) {
      out.push_back(detail::make_diagnostic174(
          DiagnosticKind174::CapacityExceeded, "port",
          port.id, "links", i, port.links.size(),
          "links=" +
              std::to_string(port.links.size()) +
              ":max_links_per_port=" +
              std::to_string(state.max_links_per_port)));
    }
    const std::int64_t total = total_length174(port);
    if (total > state.max_total_length_per_port) {
      out.push_back(detail::make_diagnostic174(
          DiagnosticKind174::CapacityExceeded, "port",
          port.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_port=" +
              std::to_string(state.max_total_length_per_port)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count174(const State174& state) {
  return diagnostics174(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, port_kind conflict, flow imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason174(
    const State174& state, const std::string& port_id) {
  std::size_t rows = 0;
  for (const Port174& row : state.ports)
    if (row.id == port_id) ++rows;
  if (rows > 1) return "DuplicatePortId";
  for (const Diagnostic174& diagnostic :
       diagnostics174(state)) {
    if (diagnostic.subject != port_id) continue;
    if (diagnostic.kind == DiagnosticKind174::EmptyPortName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind174::DuplicatePortId)
      continue;
    return diagnostic_kind_name174(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct PortEvaluation174 {
  std::string port_id;
  bool known = false;
  bool withheld = true;
  PortKind174 kind = PortKind174::InlandPort;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t crane_yard_count = 0;
  std::size_t berth_count = 0;
  std::size_t customs_count = 0;
  std::size_t storage_yard_count = 0;
  std::int64_t total_net_cargo_flow_milli_t_day = 0;
  std::int64_t total_stored_cargo_milli_t = 0;
  std::int64_t total_storage_capacity_milli_t = 0;
  std::int64_t storage_fill_permille = 0;
  std::int64_t mean_dwell_stage_milli = 0;
  std::int64_t total_handling_need_milli_t_day = 0;
  std::int64_t mean_reefer_need_milli_hours_day = 0;
  std::size_t distinct_node_kind_count = 0;
  std::size_t distinct_link_kind_count = 0;
  std::size_t distinct_vessel_count = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_link_cargo_flow_milli_t_day = 0;
  std::int64_t total_link_route_capacity_milli_t_day = 0;
  std::int64_t mean_channel_depth_rating_milli_dm = 0;
  std::int64_t mean_waypoint_count_milli = 0;
  std::int64_t inventory_residual_milli_m3_day = 0;
  std::int64_t demand_ratio_permille = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t health_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline PortEvaluation174 evaluate_port174(
    const State174& state, const std::string& port_id) {
  PortEvaluation174 evaluation;
  evaluation.port_id = port_id;
  const Port174* port = state.find_port(port_id);
  if (port == nullptr) {
    evaluation.status = detail::err174(
        "EvaluationWithheld",
        "port=" + port_id + ":reason=UnknownPort");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = port->kind;
  evaluation.node_count = distinct_nodes174(*port).size();
  evaluation.link_count =
      distinct_links174(*port).size();
  evaluation.component_count = component_count174(*port);
  evaluation.crane_yard_count =
      node_kind_count174(*port, NodeKind174::CraneYard);
  evaluation.berth_count =
      node_kind_count174(*port, NodeKind174::Berth);
  evaluation.customs_count =
      node_kind_count174(*port, NodeKind174::Customs);
  evaluation.storage_yard_count =
      node_kind_count174(*port, NodeKind174::StorageYard);
  for (const Node174* node : distinct_nodes174(*port)) {
    evaluation.total_net_cargo_flow_milli_t_day +=
        node->net_cargo_flow_milli_t_day;
    evaluation.total_stored_cargo_milli_t +=
        node->stored_cargo_milli_t;
    evaluation.total_storage_capacity_milli_t +=
        node->storage_capacity_milli_t;
  }
  if (evaluation.total_storage_capacity_milli_t > 0)
    evaluation.storage_fill_permille =
        evaluation.total_stored_cargo_milli_t * 1000 /
        evaluation.total_storage_capacity_milli_t;
  evaluation.mean_dwell_stage_milli =
      mean_dwell_stage174(*port);
  evaluation.total_handling_need_milli_t_day =
      total_handling_need174(*port);
  evaluation.mean_reefer_need_milli_hours_day =
      mean_reefer_need174(*port);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count174(*port);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count174(*port);
  evaluation.distinct_vessel_count =
      distinct_vessel_count174(*port);
  evaluation.total_length_milli_km = total_length174(*port);
  evaluation.total_link_cargo_flow_milli_t_day =
      total_link_cargo_flow174(*port);
  evaluation.total_link_route_capacity_milli_t_day =
      total_link_route_capacity174(*port);
  evaluation.mean_channel_depth_rating_milli_dm =
      mean_channel_depth_rating174(*port);
  evaluation.mean_waypoint_count_milli =
      mean_waypoint_count174(*port);
  evaluation.inventory_residual_milli_m3_day =
      inventory_residual174(*port);
  evaluation.demand_ratio_permille =
      demand_ratio_permille174(*port);
  evaluation.connectivity_permille =
      connectivity_permille174(*port);
  evaluation.health_permille = health_permille174(*port);
  const std::string reason =
      detail::withheld_reason174(state, port_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err174(
        "EvaluationWithheld",
        "port=" + port_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct PortRow174 {
  std::string port_id;
  std::string name;
  std::string kind;
  std::int64_t harbor_area_milli_m2 = 0;
  std::int64_t firefighting_capacity_milli_kw = 0;
  std::int64_t daily_cargo_demand_milli_t = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t customs_count = 0;
  std::int64_t mean_dwell_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<PortRow174> port_rows174(
    const State174& state) {
  const std::vector<Diagnostic174> diagnostics =
      diagnostics174(state);
  std::vector<PortRow174> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.ports.size(); ++i) {
    const Port174& port = state.ports[i];
    PortRow174 row;
    row.port_id = port.id;
    row.name = port.name;
    row.kind = port_kind_name174(port.kind);
    row.harbor_area_milli_m2 = port.harbor_area_milli_m2;
    row.firefighting_capacity_milli_kw = port.firefighting_capacity_milli_kw;
    row.daily_cargo_demand_milli_t =
        port.daily_cargo_demand_milli_t;
    row.node_count = distinct_nodes174(port).size();
    row.link_count = distinct_links174(port).size();
    row.customs_count =
        node_kind_count174(port, NodeKind174::Customs);
    row.mean_dwell_stage_milli =
        mean_dwell_stage174(port);
    row.connectivity_permille =
        connectivity_permille174(port);
    row.demand_ratio_permille =
        demand_ratio_permille174(port);
    row.status = "ok";
    for (const Diagnostic174& diagnostic : diagnostics) {
      if (diagnostic.subject == port.id &&
          diagnostic.index == i &&
          diagnostic.entity != "ports") {
        row.status = diagnostic_kind_name174(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(port.id).second && row.status == "ok")
      row.status = "DuplicatePortId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow174 {
  std::string port_id;
  std::string link_id;
  std::string kind;
  std::string vessel;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 0;
  std::int64_t channel_depth_rating_milli_dm = 0;
  std::int64_t cargo_flow_milli_t_day = 0;
  std::string status;
};

inline std::vector<LinkRow174> link_rows174(
    const State174& state) {
  const std::vector<Diagnostic174> diagnostics =
      diagnostics174(state);
  std::vector<LinkRow174> rows;
  std::set<std::string> seen_ports;
  for (std::size_t i = 0; i < state.ports.size(); ++i) {
    const Port174& port = state.ports[i];
    const bool duplicate_port =
        !seen_ports.insert(port.id).second;
    for (std::size_t s = 0; s < port.links.size(); ++s) {
      const Link174& link = port.links[s];
      LinkRow174 row;
      row.port_id = port.id;
      row.link_id = link.id;
      row.kind = link_kind_name174(link.kind);
      row.vessel = vessel_name174(link.vessel);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.channel_depth_rating_milli_dm = link.channel_depth_rating_milli_dm;
      row.cargo_flow_milli_t_day = link.cargo_flow_milli_t_day;
      row.status = duplicate_port ? "DuplicatePortId"
                                     : "ok";
      if (!duplicate_port) {
        for (const Diagnostic174& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == port.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name174(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow174 {
  std::string port_id;
  std::string node_id;
  std::string kind;
  std::string cargo;
  std::int64_t dwell_stage_milli = 0;
  std::int64_t laytime_share_milli_permille = 0;
  std::int64_t handling_need_milli_t_day = 0;
  std::int64_t reefer_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow174> node_rows174(
    const State174& state) {
  const std::vector<Diagnostic174> diagnostics =
      diagnostics174(state);
  std::vector<NodeRow174> rows;
  std::set<std::string> seen_ports;
  for (std::size_t i = 0; i < state.ports.size(); ++i) {
    const Port174& port = state.ports[i];
    const bool duplicate_port =
        !seen_ports.insert(port.id).second;
    for (std::size_t s = 0; s < port.nodes.size(); ++s) {
      const Node174& node = port.nodes[s];
      NodeRow174 row;
      row.port_id = port.id;
      row.node_id = node.id;
      row.kind = node_kind_name174(node.kind);
      row.cargo = cargo_name174(node.cargo);
      row.dwell_stage_milli = node.dwell_stage_milli;
      row.laytime_share_milli_permille =
          node.laytime_share_milli_permille;
      row.handling_need_milli_t_day =
          node.handling_need_milli_t_day;
      row.reefer_need_milli_hours_day =
          node.reefer_need_milli_hours_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_port ? "DuplicatePortId"
                                     : "ok";
      if (!duplicate_port) {
        for (const Diagnostic174& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == port.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name174(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary174 {
  std::size_t port_count = 0;
  std::size_t distinct_port_count = 0;
  std::size_t node_count = 0;     // distinct ports/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct ports (a
  // withheld port still contributes its authored
  // numbers here, as in road167; the per-port
  // evaluation is what withholds).
  std::int64_t total_daily_cargo_demand_milli_t = 0;
  std::int64_t mean_daily_cargo_demand_milli_t = 0;
  std::int64_t total_harbor_area_milli_m2 = 0;
  std::int64_t mean_harbor_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_cargo_outbound_milli_t_day = 0;
  std::int64_t total_cargo_inbound_milli_t_day = 0;
  std::int64_t total_cargo_losses_milli_t_day = 0;
  std::int64_t total_stored_cargo_milli_t = 0;
  std::int64_t total_storage_capacity_milli_t = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t customs_count = 0;
  std::size_t storage_yard_count = 0;
  std::int64_t mean_dwell_stage_milli = 0;
  std::int64_t total_handling_need_milli_t_day = 0;
  std::size_t withheld_port_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t port_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary174 summary174(const State174& state) {
  Summary174 summary;
  summary.port_count = state.ports.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t dwell_stage_sum = 0;
  std::set<std::string> seen;
  for (const Port174& port : state.ports) {
    if (!seen.insert(port.id).second) continue;
    ++summary.distinct_port_count;
    summary.node_count += distinct_nodes174(port).size();
    summary.link_count +=
        distinct_links174(port).size();
    summary.total_daily_cargo_demand_milli_t +=
        port.daily_cargo_demand_milli_t;
    summary.total_harbor_area_milli_m2 +=
        port.harbor_area_milli_m2;
    summary.total_length_milli_km += total_length174(port);
    summary.total_cargo_outbound_milli_t_day +=
        port.cargo_outbound_milli_t_day;
    summary.total_cargo_inbound_milli_t_day +=
        port.cargo_inbound_milli_t_day;
    summary.total_cargo_losses_milli_t_day +=
        port.cargo_losses_milli_t_day;
    for (const Node174* node : distinct_nodes174(port)) {
      summary.total_stored_cargo_milli_t +=
          node->stored_cargo_milli_t;
      summary.total_storage_capacity_milli_t +=
          node->storage_capacity_milli_t;
    }
    temperature_sum += port.temperature_milli_c;
    connectivity_sum += connectivity_permille174(port);
    summary.customs_count +=
        node_kind_count174(port, NodeKind174::Customs);
    summary.storage_yard_count +=
        node_kind_count174(port, NodeKind174::StorageYard);
    summary.total_handling_need_milli_t_day +=
        total_handling_need174(port);
    for (const Node174* node : distinct_nodes174(port))
      if (node->kind == NodeKind174::StorageYard)
        dwell_stage_sum += node->dwell_stage_milli;
    if (evaluate_port174(state, port.id).withheld)
      ++summary.withheld_port_count;
  }
  if (summary.distinct_port_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_port_count);
    summary.mean_daily_cargo_demand_milli_t =
        summary.total_daily_cargo_demand_milli_t / distinct;
    summary.mean_harbor_area_milli_m2 =
        summary.total_harbor_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.storage_yard_count > 0)
    summary.mean_dwell_stage_milli =
        dwell_stage_sum /
        static_cast<std::int64_t>(summary.storage_yard_count);
  const std::vector<Diagnostic174> diagnostics =
      diagnostics174(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic174& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind174::CapacityExceeded)
      ++summary.capacity_count;
    else if (diagnostic.entity == "link")
      ++summary.link_diag_count;
    else if (diagnostic.entity == "node")
      ++summary.node_diag_count;
    else
      ++summary.port_diag_count;
  }
  summary.status = diagnostics.empty() ? "ok" : "diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Eleven port rows / ten distinct, 60 distinct
// nodes, 50 distinct links, exactly six
// diagnostics: broken_link authors a zero length
// on its trunk_route link (ParameterOutOfRange);
// tidewindowless_ferry_port authors a tide-window
// share under the ferry_port window
// (PortKindConflict); imbalanced_inland_port
// authors cargo inbound above cargo outbound
// plus cargo losses (CargoImbalance);
// dangling_inland_port authors a channel link
// into a node that does not
// exist (DanglingNode); disconnected_inland_port
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_container_terminal row stands last
// (DuplicatePortId). north_container_terminal,
// coastal_inland_port, station_ferry_port,
// river_bulk_terminal and naval_base_port are clean.
// Known total daily cargo demand 380000000
// milli t, mean daily cargo demand 38000000,
// total harbor area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct ports; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the tide-window share
// into the ferry_port window, rebalances
// cargo outbound to cargo inbound minus cargo losses
// losses, repoints the dangling channel at
// the berth node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten ports, 60 nodes, 51 links,
// total length 219001 milli km, total
// cargo outbound 390000000 milli t per day,
// mean connectivity 856 permille.
inline State174 make_demo_state174() {
  State174 state;
  state.capacity = 64;
  state.max_nodes_per_port = 128;
  state.max_links_per_port = 256;
  state.max_total_length_per_port = 100000000;

  // Standard six-node / five-link port:
  // berth, fuel_dock, passenger_terminal,
  // customs, storage_yard (general cargo,
  // stored dwell stage),
  // storage_yard and repair_dock nodes; trunk_route,
  // ferry_route, feeder_route (trunk_route outside
  // feeder_route port kinds), connector and
  // channel links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, PortKind174 kind,
                           std::int64_t depth,
                           std::int64_t area,
                           std::int64_t firefighting_capacity,
                           std::int64_t demand,
                           std::int64_t capacity,
                           std::int64_t inbound,
                           std::int64_t cargo_outbound,
                           std::int64_t cargo_losses,
                           std::int64_t tide_window,
                           std::int64_t temperature) {
    Port174 port = make_port174(
        id, id, kind, depth, area, firefighting_capacity, demand,
        capacity, inbound, cargo_outbound, cargo_losses, tide_window,
        temperature);
    const bool feeder_route_ok =
        kind == PortKind174::InlandPort ||
        kind == PortKind174::FerryPort ||
        kind == PortKind174::BulkTerminal ||
        kind == PortKind174::CruiseTerminal;
    const bool naval_base = kind == PortKind174::NavalBase;
    const std::int64_t share = naval_base ? 10000 : 20000;
    const std::int64_t route_loss = 1000000 * share / 1000000;
    const Vessel174 main_vessel =
        naval_base ? Vessel174::NavalVessel
             : (kind == PortKind174::ContainerTerminal
                    ? Vessel174::TugAssist
                    : Vessel174::ContainerShip);
    const Vessel174 connector_vessel =
        naval_base ? Vessel174::NavalVessel : Vessel174::TugAssist;
    port.nodes.push_back(make_node174(
        "berth_node", "Berth", NodeKind174::Berth,
        -12000000, 0, depth, 5000000, 4000000));
    port.nodes.push_back(make_node174(
        "fuel_dock_node", "Fuel dock", NodeKind174::FuelDock,
        -4000000, 0, depth, 6000000, 0));
    port.nodes.push_back(make_node174(
        "passenger_terminal_node", "Passenger terminal",
        NodeKind174::PassengerTerminal, 0, 0, depth, 4000000, 0));
    port.nodes.push_back(make_node174(
        "customs", "Customs", NodeKind174::Customs, 6000000, 0,
        depth, 3000000, -2500000));
    port.nodes.push_back(make_node174(
        "storage_yard_node", "Storage yard", NodeKind174::StorageYard,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    port.nodes.push_back(make_node174(
        "repair_dock_node", "Repair dock", NodeKind174::RepairDock, 10000000,
        0, depth, 1000000, 0));
    port.links.push_back(make_link174(
        "inbound_main", "Berth trunk route", LinkKind174::TrunkRoute,
        main_vessel, "berth_node", "fuel_dock_node", 12000, 2000,
        70000, depth, share, 1000000, 2000000, route_loss));
    port.links.push_back(make_link174(
        "ferry_route", "Ferry route",
        LinkKind174::FerryRoute,
        naval_base ? Vessel174::NavalVessel : Vessel174::Barge,
        "fuel_dock_node", "passenger_terminal_node", 2000, 2000, 70000, depth,
        share, 1000000, 2000000, route_loss));
    port.links.push_back(make_link174(
        "customs_feed", "Customs feed",
        feeder_route_ok ? LinkKind174::FeederRoute : LinkKind174::TrunkRoute,
        main_vessel, "passenger_terminal_node", "customs", 5000, 2000,
        70000, depth, share, 1000000, 2000000, route_loss));
    port.links.push_back(make_link174(
        "storage_yard_tie", "Storage yard connector", LinkKind174::Connector,
        connector_vessel, "fuel_dock_node", "storage_yard_node", 3000, 2000,
        70000, depth, share, 1000000, 2000000, route_loss));
    port.links.push_back(make_link174(
        "repair_dock_channel", "Repair dock channel", LinkKind174::Channel,
        naval_base ? Vessel174::NavalVessel
             : (kind == PortKind174::ContainerTerminal
                    ? Vessel174::RailFerry
                    : Vessel174::ContainerShip),
        "customs", "repair_dock_node", 1000, 2000, 70000, depth,
        share, 1000000, 2000000, route_loss));
    return port;
  };

  Port174 north = standard(
      "north_container_terminal", PortKind174::ContainerTerminal, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Port174 city = standard(
      "coastal_inland_port", PortKind174::InlandPort, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Port174 campus = standard(
      "station_ferry_port", PortKind174::FerryPort, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Port174 village = standard(
      "river_bulk_terminal", PortKind174::BulkTerminal, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Port174 naval_base_port = standard(
      "naval_base_port", PortKind174::NavalBase, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Port174 broken = standard(
      "broken_link", PortKind174::InlandPort, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Port174 tidewindowless = standard(
      "tidewindowless_ferry_port", PortKind174::FerryPort, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Port174 imbalanced = standard(
      "imbalanced_inland_port", PortKind174::InlandPort,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Port174 dangling = standard(
      "dangling_inland_port", PortKind174::InlandPort,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link174(
      "ghost_channel", "Ghost channel", LinkKind174::Channel,
      Vessel174::ContainerShip, "fuel_dock_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Port174 split = standard(
      "disconnected_inland_port", PortKind174::InlandPort,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: berth/fuel_dock/passenger_terminal and
  // customs/storage_yard/repair_dock (the
  // dangling port carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "customs";
  split.links[2].to_node = "storage_yard_node";
  split.links[3].from_node = "storage_yard_node";
  split.links[3].to_node = "repair_dock_node";

  state.ports.push_back(north);
  state.ports.push_back(city);
  state.ports.push_back(campus);
  state.ports.push_back(village);
  state.ports.push_back(naval_base_port);
  state.ports.push_back(broken);
  state.ports.push_back(tidewindowless);
  state.ports.push_back(imbalanced);
  state.ports.push_back(dangling);
  state.ports.push_back(split);
  state.ports.push_back(north);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte174(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text174(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte174(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text174(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte174(static_cast<unsigned char>(c)))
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
    if (safe_byte174(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines174(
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
inline std::vector<std::string> split_fields174(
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
inline bool field_value174(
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
inline bool parse_u64_174(const std::string& text,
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
inline bool parse_i64_174(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_174(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag174(const std::string& text, bool* out) {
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
inline std::string malformed174(const std::string& where) {
  return err174("Malformed", where);
}
inline bool port_kind_from174(const std::string& name,
                             PortKind174* out) {
  const PortKind174 all[] = {
      PortKind174::ContainerTerminal,   PortKind174::InlandPort,
      PortKind174::FerryPort, PortKind174::BulkTerminal,
      PortKind174::OilTerminal,     PortKind174::NavalBase,
      PortKind174::CruiseTerminal,    PortKind174::FishingHarbor};
  for (PortKind174 value : all)
    if (name == port_kind_name174(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from174(const std::string& name,
                              NodeKind174* out) {
  const NodeKind174 all[] = {
      NodeKind174::CraneYard,    NodeKind174::RepairDock,
      NodeKind174::PassengerTerminal,      NodeKind174::Anchorage,
      NodeKind174::FuelDock, NodeKind174::Berth,
      NodeKind174::Customs,      NodeKind174::StorageYard};
  for (NodeKind174 value : all)
    if (name == node_kind_name174(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from174(const std::string& name,
                                 LinkKind174* out) {
  const LinkKind174 all[] = {
      LinkKind174::TrunkRoute, LinkKind174::FeederRoute,
      LinkKind174::Connector, LinkKind174::FerryRoute,
      LinkKind174::TankerRoute,   LinkKind174::Channel};
  for (LinkKind174 value : all)
    if (name == link_kind_name174(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool vessel_from174(const std::string& name,
                            Vessel174* out) {
  const Vessel174 all[] = {
      Vessel174::ContainerShip, Vessel174::Barge,
      Vessel174::TugAssist,  Vessel174::RailFerry,
      Vessel174::NavalVessel,    Vessel174::Pipeline};
  for (Vessel174 value : all)
    if (name == vessel_name174(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool cargo_from174(const std::string& name,
                         Cargo174* out) {
  const Cargo174 all[] = {
      Cargo174::Empty,   Cargo174::General,
      Cargo174::HighValue,     Cargo174::Perishable,
      Cargo174::Frozen,  Cargo174::HazmatCargo,
      Cargo174::BulkLiquid, Cargo174::Oversize};
  for (Cargo174 value : all)
    if (name == cargo_name174(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link174(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed174(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_174(link.substr(prefix.size()), &parsed)) {
    *error = malformed174(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed174(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize174(const State174& state) {
  std::string out = "weftforge-port174 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_nodes_per_port=" +
         std::to_string(state.max_nodes_per_port);
  out += " max_links_per_port=" +
         std::to_string(state.max_links_per_port);
  out += " max_total_length_per_port=" +
         std::to_string(state.max_total_length_per_port);
  out += "\n";
  out += "ports count=" +
         std::to_string(state.ports.size()) + "\n";
  for (const Port174& port : state.ports) {
    out += "port id=" + port.id;
    out += " name=" + detail::encode_text174(port.name);
    out += " port_kind=";
    out += port_kind_name174(port.kind);
    out += " water_depth_milli_dm=" +
           std::to_string(port.water_depth_milli_dm);
    out += " harbor_area_milli_m2=" +
           std::to_string(port.harbor_area_milli_m2);
    out += " firefighting_capacity_milli_kw=" +
           std::to_string(port.firefighting_capacity_milli_kw);
    out += " daily_cargo_demand_milli_t=" +
           std::to_string(port.daily_cargo_demand_milli_t);
    out += " daily_berth_capacity_milli_t=" +
           std::to_string(
               port.daily_berth_capacity_milli_t);
    out += " cargo_inbound_milli_t_day=" +
           std::to_string(port.cargo_inbound_milli_t_day);
    out += " cargo_outbound_milli_t_day=" +
           std::to_string(port.cargo_outbound_milli_t_day);
    out += " cargo_losses_milli_t_day=" +
           std::to_string(port.cargo_losses_milli_t_day);
    out += " tide_window_share_milli_permille=" +
           std::to_string(port.tide_window_share_milli_permille);
    out += " temperature_milli_c=" +
           std::to_string(port.temperature_milli_c);
    out += " nodes=" + std::to_string(port.nodes.size());
    out += " links=" +
           std::to_string(port.links.size());
    out += "\n";
    for (const Node174& node : port.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text174(node.name);
      out += " kind=";
      out += node_kind_name174(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " laytime_share_milli_permille=" +
             std::to_string(node.laytime_share_milli_permille);
      out += " route_capacity_milli_t_day=" +
             std::to_string(node.route_capacity_milli_t_day);
      out += " net_cargo_flow_milli_t_day=" +
             std::to_string(node.net_cargo_flow_milli_t_day);
      out += " stored_cargo_milli_t=" +
             std::to_string(node.stored_cargo_milli_t);
      out += " storage_capacity_milli_t=" +
             std::to_string(node.storage_capacity_milli_t);
      out += " cargo=";
      out += cargo_name174(node.cargo);
      out += " dwell_stage_milli=" +
             std::to_string(node.dwell_stage_milli);
      out += " handling_need_milli_t_day=" +
             std::to_string(node.handling_need_milli_t_day);
      out += " reefer_need_milli_hours_day=" +
             std::to_string(
                 node.reefer_need_milli_hours_day);
      out += " temp_min_milli_c=" +
             std::to_string(node.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(node.temp_max_milli_c);
      out += "\n";
    }
    for (const Link174& link : port.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text174(link.name);
      out += " kind=";
      out += link_kind_name174(link.kind);
      out += " vessel=";
      out += vessel_name174(link.vessel);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " waypoint_count_milli=" +
             std::to_string(link.waypoint_count_milli);
      out += " channel_section_milli_m2=" +
             std::to_string(link.channel_section_milli_m2);
      out += " channel_depth_rating_milli_dm=" +
             std::to_string(link.channel_depth_rating_milli_dm);
      out += " loss_share_milli_permille=" +
             std::to_string(link.loss_share_milli_permille);
      out += " cargo_flow_milli_t_day=" +
             std::to_string(link.cargo_flow_milli_t_day);
      out += " route_capacity_milli_t_day=" +
             std::to_string(link.route_capacity_milli_t_day);
      out += " route_loss_milli_t_day=" +
             std::to_string(link.route_loss_milli_t_day);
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
inline std::string deserialize174(const std::string& text,
                                  State174* target) {
  if (target == nullptr)
    return detail::err174("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines174(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-port174 1")
    return detail::malformed174("header");
  State174 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields174(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value174(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value174(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value174(fields, 3,
                                "max_nodes_per_port",
                                &max_nodes) ||
        !detail::field_value174(fields, 4,
                                "max_links_per_port",
                                &max_links) ||
        !detail::field_value174(
            fields, 5, "max_total_length_per_port",
            &max_length))
      return detail::malformed174("settings");
    bool authored_only = false;
    if (!detail::parse_flag174(authored, &authored_only))
      return detail::malformed174("settings_authored_only");
    if (!authored_only)
      return detail::err174("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_174(capacity, &parsed) ||
        parsed > kMaxPorts174)
      return detail::malformed174("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_174(max_nodes, &parsed) ||
        parsed > kMaxNodesPerPort174)
      return detail::malformed174("settings_max_nodes");
    candidate.max_nodes_per_port =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_174(max_links, &parsed) ||
        parsed > kMaxLinksPerPort174)
      return detail::malformed174("settings_max_links");
    candidate.max_links_per_port =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_174(
            max_length, &candidate.max_total_length_per_port))
      return detail::malformed174("settings_max_length");
  }
  std::size_t port_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link174(next(), "ports",
                                     kMaxPorts174,
                                     &port_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < port_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields174(next());
    if (fields.size() != 16 || fields[0] != "port")
      return detail::malformed174("port_shape");
    Port174 port;
    std::string value;
    if (!detail::field_value174(fields, 1, "id", &port.id))
      return detail::malformed174("port_id_field");
    if (!detail::field_value174(fields, 2, "name", &value) ||
        !detail::decode_text174(value, &port.name))
      return detail::malformed174("port_name_escape");
    if (!detail::field_value174(fields, 3, "port_kind",
                                &value) ||
        !detail::port_kind_from174(value, &port.kind))
      return detail::malformed174("port_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value174(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_174(value, out);
    };
    if (!number(4, "water_depth_milli_dm",
                &port.water_depth_milli_dm))
      return detail::malformed174("port_water_depth");
    if (!number(5, "harbor_area_milli_m2",
                &port.harbor_area_milli_m2))
      return detail::malformed174("port_site_area");
    if (!number(6, "firefighting_capacity_milli_kw",
                &port.firefighting_capacity_milli_kw))
      return detail::malformed174("port_annual_firefighting_capacity");
    if (!number(7, "daily_cargo_demand_milli_t",
                &port.daily_cargo_demand_milli_t))
      return detail::malformed174("port_daily_cargo_demand");
    if (!number(8, "daily_berth_capacity_milli_t",
                &port.daily_berth_capacity_milli_t))
      return detail::malformed174("port_daily_berth_capacity");
    if (!number(9, "cargo_inbound_milli_t_day",
                &port.cargo_inbound_milli_t_day))
      return detail::malformed174("port_cargo_inbound");
    if (!number(10, "cargo_outbound_milli_t_day",
                &port.cargo_outbound_milli_t_day))
      return detail::malformed174("port_cargo_outbound");
    if (!number(11, "cargo_losses_milli_t_day",
                &port.cargo_losses_milli_t_day))
      return detail::malformed174("port_cargo_losses");
    if (!number(12, "tide_window_share_milli_permille",
                &port.tide_window_share_milli_permille))
      return detail::malformed174("port_tide_window_share");
    if (!number(13, "temperature_milli_c",
                &port.temperature_milli_c))
      return detail::malformed174("port_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value174(fields, 14, "nodes", &value) ||
        !detail::parse_u64_174(value, &node_count) ||
        node_count > kMaxNodesPerPort174)
      return detail::malformed174("port_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value174(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_174(value, &link_count) ||
        link_count > kMaxLinksPerPort174)
      return detail::malformed174("port_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields174(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed174("node_shape");
      Node174 node;
      if (!detail::field_value174(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed174("node_id_field");
      if (!detail::field_value174(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text174(value, &node.name))
        return detail::malformed174("node_name_escape");
      if (!detail::field_value174(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from174(value, &node.kind))
        return detail::malformed174("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value174(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_174(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed174("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed174("node_y");
      if (!node_number(6, "laytime_share_milli_permille",
                       &node.laytime_share_milli_permille))
        return detail::malformed174("node_laytime_share");
      if (!node_number(7, "route_capacity_milli_t_day",
                       &node.route_capacity_milli_t_day))
        return detail::malformed174("node_flow_capacity");
      if (!node_number(8, "net_cargo_flow_milli_t_day",
                       &node.net_cargo_flow_milli_t_day))
        return detail::malformed174("node_net_flow");
      if (!node_number(9, "stored_cargo_milli_t",
                       &node.stored_cargo_milli_t))
        return detail::malformed174("node_stored_cargo");
      if (!node_number(10, "storage_capacity_milli_t",
                       &node.storage_capacity_milli_t))
        return detail::malformed174("node_storage_capacity");
      if (!detail::field_value174(node_fields, 11, "cargo",
                                  &value) ||
          !detail::cargo_from174(value, &node.cargo))
        return detail::malformed174("node_cargo");
      if (!node_number(12, "dwell_stage_milli",
                       &node.dwell_stage_milli))
        return detail::malformed174("node_dwell_stage");
      if (!node_number(13, "handling_need_milli_t_day",
                       &node.handling_need_milli_t_day))
        return detail::malformed174("node_handling_need");
      if (!node_number(14, "reefer_need_milli_hours_day",
                       &node.reefer_need_milli_hours_day))
        return detail::malformed174("node_reefer_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed174("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed174("node_temp_max");
      port.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields174(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed174("link_shape");
      Link174 link;
      if (!detail::field_value174(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed174("link_id_field");
      if (!detail::field_value174(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text174(value, &link.name))
        return detail::malformed174("link_name_escape");
      if (!detail::field_value174(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from174(value, &link.kind))
        return detail::malformed174("link_kind");
      if (!detail::field_value174(link_fields, 4, "vessel",
                                  &value) ||
          !detail::vessel_from174(value, &link.vessel))
        return detail::malformed174("link_vessel");
      if (!detail::field_value174(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed174("link_from_node_field");
      if (!detail::field_value174(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed174("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value174(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_174(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed174("link_length");
      if (!link_number(8, "waypoint_count_milli",
                          &link.waypoint_count_milli))
        return detail::malformed174("link_waypoint_count");
      if (!link_number(9, "channel_section_milli_m2",
                          &link.channel_section_milli_m2))
        return detail::malformed174("link_section");
      if (!link_number(10, "channel_depth_rating_milli_dm",
                          &link.channel_depth_rating_milli_dm))
        return detail::malformed174("link_pressure_rating");
      if (!link_number(11, "loss_share_milli_permille",
                          &link.loss_share_milli_permille))
        return detail::malformed174("link_route_loss_share");
      if (!link_number(12, "cargo_flow_milli_t_day",
                          &link.cargo_flow_milli_t_day))
        return detail::malformed174("link_flow");
      if (!link_number(13, "route_capacity_milli_t_day",
                          &link.route_capacity_milli_t_day))
        return detail::malformed174("link_flow_capacity");
      if (!link_number(14, "route_loss_milli_t_day",
                          &link.route_loss_milli_t_day))
        return detail::malformed174("link_route_loss");
      port.links.push_back(link);
    }
    candidate.ports.push_back(port);
  }
  if (next() != "end") return detail::malformed174("missing_end");
  if (at != links.size()) return detail::malformed174("trailing");
  const std::string error = validate_state174(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity174(
    const Diagnostic174& diagnostic) {
  return std::string(diagnostic_kind_name174(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit174(State174* state,
                             State174 candidate) {
  const std::string error = validate_state174(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic174& diagnostic : diagnostics174(*state))
    ++before[diagnostic_identity174(diagnostic)];
  for (const Diagnostic174& diagnostic :
       diagnostics174(candidate)) {
    const std::string identity =
        diagnostic_identity174(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err174("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Port174* mutable_port174(State174* state,
                                      const std::string& id) {
  for (Port174& port : state->ports)
    if (port.id == id) return &port;
  return nullptr;
}
inline Node174* mutable_node174(Port174* port,
                                const std::string& node_id) {
  for (Node174& node : port->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link174* mutable_link174(
    Port174* port, const std::string& link_id) {
  for (Link174& link : port->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string port_unknown174(const std::string& id) {
  return err174("PortUnknown", "port=" + id);
}
inline std::string node_unknown174(const std::string& id,
                                   const std::string& node_id) {
  return err174("NodeUnknown",
                "port=" + id + ":node=" + node_id);
}
inline std::string link_unknown174(
    const std::string& id, const std::string& link_id) {
  return err174("LinkUnknown",
                "port=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_port174(State174* state,
                                  const Port174& port) {
  if (state == nullptr)
    return detail::err174("NullTarget", "add_port");
  State174 candidate = *state;
  candidate.ports.push_back(port);
  return detail::commit174(state, std::move(candidate));
}

inline std::string remove_port174(State174* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err174("NullTarget", "remove_port");
  if (state->find_port(id) == nullptr)
    return detail::port_unknown174(id);
  State174 candidate = *state;
  candidate.ports.erase(
      std::remove_if(candidate.ports.begin(),
                     candidate.ports.end(),
                     [&id](const Port174& port) {
                       return port.id == id;
                     }),
      candidate.ports.end());
  return detail::commit174(state, std::move(candidate));
}

inline std::string rename_port_id174(
    State174* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err174("NullTarget", "rename_port_id");
  if (state->find_port(id) == nullptr)
    return detail::port_unknown174(id);
  State174 candidate = *state;
  detail::mutable_port174(&candidate, id)->id = new_id;
  return detail::commit174(state, std::move(candidate));
}

inline std::string set_port_name174(State174* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err174("NullTarget", "set_port_name");
  if (state->find_port(id) == nullptr)
    return detail::port_unknown174(id);
  State174 candidate = *state;
  detail::mutable_port174(&candidate, id)->name = name;
  return detail::commit174(state, std::move(candidate));
}

// Port kind and every port parameter atomically,
// so no intermediate PortKindConflict or
// CargoImbalance is created.
inline std::string set_port_params174(
    State174* state, const std::string& id, PortKind174 kind,
    std::int64_t water_depth_milli_dm,
    std::int64_t harbor_area_milli_m2,
    std::int64_t firefighting_capacity_milli_kw,
    std::int64_t daily_cargo_demand_milli_t,
    std::int64_t daily_berth_capacity_milli_t,
    std::int64_t cargo_inbound_milli_t_day,
    std::int64_t cargo_outbound_milli_t_day,
    std::int64_t cargo_losses_milli_t_day,
    std::int64_t tide_window_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err174("NullTarget", "set_port_params");
  if (state->find_port(id) == nullptr)
    return detail::port_unknown174(id);
  State174 candidate = *state;
  Port174* port = detail::mutable_port174(&candidate, id);
  port->kind = kind;
  port->water_depth_milli_dm = water_depth_milli_dm;
  port->harbor_area_milli_m2 = harbor_area_milli_m2;
  port->firefighting_capacity_milli_kw = firefighting_capacity_milli_kw;
  port->daily_cargo_demand_milli_t =
      daily_cargo_demand_milli_t;
  port->daily_berth_capacity_milli_t =
      daily_berth_capacity_milli_t;
  port->cargo_inbound_milli_t_day = cargo_inbound_milli_t_day;
  port->cargo_outbound_milli_t_day = cargo_outbound_milli_t_day;
  port->cargo_losses_milli_t_day =
      cargo_losses_milli_t_day;
  port->tide_window_share_milli_permille =
      tide_window_share_milli_permille;
  port->temperature_milli_c = temperature_milli_c;
  return detail::commit174(state, std::move(candidate));
}

inline std::string add_node174(State174* state,
                               const std::string& port_id,
                               const Node174& node) {
  if (state == nullptr)
    return detail::err174("NullTarget", "add_node");
  if (state->find_port(port_id) == nullptr)
    return detail::port_unknown174(port_id);
  State174 candidate = *state;
  detail::mutable_port174(&candidate, port_id)
      ->nodes.push_back(node);
  return detail::commit174(state, std::move(candidate));
}

inline std::string remove_node174(State174* state,
                                  const std::string& port_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err174("NullTarget", "remove_node");
  const Port174* port = state->find_port(port_id);
  if (port == nullptr)
    return detail::port_unknown174(port_id);
  if (port->find_node(node_id) == nullptr)
    return detail::node_unknown174(port_id, node_id);
  State174 candidate = *state;
  Port174* target =
      detail::mutable_port174(&candidate, port_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node174& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit174(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same port, in the
// same candidate.
inline std::string rename_node_id174(
    State174* state, const std::string& port_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err174("NullTarget", "rename_node_id");
  const Port174* port = state->find_port(port_id);
  if (port == nullptr)
    return detail::port_unknown174(port_id);
  if (port->find_node(node_id) == nullptr)
    return detail::node_unknown174(port_id, node_id);
  State174 candidate = *state;
  Port174* target =
      detail::mutable_port174(&candidate, port_id);
  detail::mutable_node174(target, node_id)->id = new_id;
  for (Link174& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit174(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node174(State174* state,
                               const std::string& port_id,
                               const Node174& node) {
  if (state == nullptr)
    return detail::err174("NullTarget", "set_node");
  const Port174* port = state->find_port(port_id);
  if (port == nullptr)
    return detail::port_unknown174(port_id);
  if (port->find_node(node.id) == nullptr)
    return detail::node_unknown174(port_id, node.id);
  State174 candidate = *state;
  *detail::mutable_node174(
      detail::mutable_port174(&candidate, port_id),
      node.id) = node;
  return detail::commit174(state, std::move(candidate));
}

inline std::string add_link174(State174* state,
                                  const std::string& port_id,
                                  const Link174& link) {
  if (state == nullptr)
    return detail::err174("NullTarget", "add_link");
  if (state->find_port(port_id) == nullptr)
    return detail::port_unknown174(port_id);
  State174 candidate = *state;
  detail::mutable_port174(&candidate, port_id)
      ->links.push_back(link);
  return detail::commit174(state, std::move(candidate));
}

inline std::string remove_link174(
    State174* state, const std::string& port_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err174("NullTarget", "remove_link");
  const Port174* port = state->find_port(port_id);
  if (port == nullptr)
    return detail::port_unknown174(port_id);
  if (port->find_link(link_id) == nullptr)
    return detail::link_unknown174(port_id, link_id);
  State174 candidate = *state;
  Port174* target =
      detail::mutable_port174(&candidate, port_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link174& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit174(state, std::move(candidate));
}

inline std::string rename_link_id174(
    State174* state, const std::string& port_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err174("NullTarget", "rename_link_id");
  const Port174* port = state->find_port(port_id);
  if (port == nullptr)
    return detail::port_unknown174(port_id);
  if (port->find_link(link_id) == nullptr)
    return detail::link_unknown174(port_id, link_id);
  State174 candidate = *state;
  detail::mutable_link174(
      detail::mutable_port174(&candidate, port_id),
      link_id)
      ->id = new_id;
  return detail::commit174(state, std::move(candidate));
}

// Kind, vessel, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or RouteLossConflict is
// created.
inline std::string set_link174(State174* state,
                                  const std::string& port_id,
                                  const Link174& link) {
  if (state == nullptr)
    return detail::err174("NullTarget", "set_link");
  const Port174* port = state->find_port(port_id);
  if (port == nullptr)
    return detail::port_unknown174(port_id);
  if (port->find_link(link.id) == nullptr)
    return detail::link_unknown174(port_id, link.id);
  State174 candidate = *state;
  *detail::mutable_link174(
      detail::mutable_port174(&candidate, port_id),
      link.id) = link;
  return detail::commit174(state, std::move(candidate));
}

inline std::string swap_link174(State174* state,
                                   const std::string& port_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err174("NullTarget", "swap_link");
  const Port174* port = state->find_port(port_id);
  if (port == nullptr)
    return detail::port_unknown174(port_id);
  if (port->find_link(first_id) == nullptr)
    return detail::link_unknown174(port_id, first_id);
  if (port->find_link(second_id) == nullptr)
    return detail::link_unknown174(port_id, second_id);
  State174 candidate = *state;
  Port174* target =
      detail::mutable_port174(&candidate, port_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit174(state, std::move(candidate));
}

inline std::string set_capacity174(State174* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err174("NullTarget", "set_capacity");
  State174 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit174(state, std::move(candidate));
}

inline std::string set_limits174(
    State174* state, std::size_t max_nodes_per_port,
    std::size_t max_links_per_port,
    std::int64_t max_total_length_per_port) {
  if (state == nullptr)
    return detail::err174("NullTarget", "set_limits");
  State174 candidate = *state;
  candidate.max_nodes_per_port = max_nodes_per_port;
  candidate.max_links_per_port = max_links_per_port;
  candidate.max_total_length_per_port =
      max_total_length_per_port;
  return detail::commit174(state, std::move(candidate));
}

inline std::string load_demo174(State174* state) {
  if (state == nullptr)
    return detail::err174("NullTarget", "load_demo");
  State174 candidate = make_demo_state174();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear174(State174* state) {
  if (state == nullptr)
    return detail::err174("NullTarget", "clear");
  State174 candidate = *state;
  candidate.ports.clear();
  return detail::commit174(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a port_kind clamp unbalancing flow, a
// link clamp breaking loss time, a connector
// landing on a repair_dock) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* port_field174(
    Port174* port, const std::string& field) {
  if (field == "water_depth_milli_dm")
    return &port->water_depth_milli_dm;
  if (field == "harbor_area_milli_m2")
    return &port->harbor_area_milli_m2;
  if (field == "firefighting_capacity_milli_kw")
    return &port->firefighting_capacity_milli_kw;
  if (field == "daily_cargo_demand_milli_t")
    return &port->daily_cargo_demand_milli_t;
  if (field == "daily_berth_capacity_milli_t")
    return &port->daily_berth_capacity_milli_t;
  if (field == "cargo_inbound_milli_t_day")
    return &port->cargo_inbound_milli_t_day;
  if (field == "cargo_outbound_milli_t_day")
    return &port->cargo_outbound_milli_t_day;
  if (field == "cargo_losses_milli_t_day")
    return &port->cargo_losses_milli_t_day;
  if (field == "tide_window_share_milli_permille")
    return &port->tide_window_share_milli_permille;
  if (field == "temperature_milli_c")
    return &port->temperature_milli_c;
  return nullptr;
}
inline std::int64_t* node_field174(Node174* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "laytime_share_milli_permille")
    return &node->laytime_share_milli_permille;
  if (field == "route_capacity_milli_t_day")
    return &node->route_capacity_milli_t_day;
  if (field == "net_cargo_flow_milli_t_day")
    return &node->net_cargo_flow_milli_t_day;
  if (field == "stored_cargo_milli_t")
    return &node->stored_cargo_milli_t;
  if (field == "storage_capacity_milli_t")
    return &node->storage_capacity_milli_t;
  if (field == "dwell_stage_milli")
    return &node->dwell_stage_milli;
  if (field == "handling_need_milli_t_day")
    return &node->handling_need_milli_t_day;
  if (field == "reefer_need_milli_hours_day")
    return &node->reefer_need_milli_hours_day;
  if (field == "temp_min_milli_c")
    return &node->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &node->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* link_field174(
    Link174* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "waypoint_count_milli")
    return &link->waypoint_count_milli;
  if (field == "channel_section_milli_m2") return &link->channel_section_milli_m2;
  if (field == "channel_depth_rating_milli_dm")
    return &link->channel_depth_rating_milli_dm;
  if (field == "loss_share_milli_permille")
    return &link->loss_share_milli_permille;
  if (field == "cargo_flow_milli_t_day")
    return &link->cargo_flow_milli_t_day;
  if (field == "route_capacity_milli_t_day")
    return &link->route_capacity_milli_t_day;
  if (field == "route_loss_milli_t_day")
    return &link->route_loss_milli_t_day;
  return nullptr;
}
// Rebalance authored cargo exactly: cargo outbound
// use takes cargo inbound minus cargo losses;
// cargo losses above cargo inbound are trimmed to
// cargo inbound with zero cargo outbound.
inline void rebalance_inventory174(Port174* port) {
  port->cargo_inbound_milli_t_day = clamp174(
      port->cargo_inbound_milli_t_day, 0,
      kMaxCargoMilliTDay174);
  port->cargo_losses_milli_t_day = clamp174(
      port->cargo_losses_milli_t_day, 0,
      kMaxCargoMilliTDay174);
  if (port->cargo_losses_milli_t_day >
      port->cargo_inbound_milli_t_day)
    port->cargo_losses_milli_t_day =
        port->cargo_inbound_milli_t_day;
  port->cargo_outbound_milli_t_day =
      port->cargo_inbound_milli_t_day -
      port->cargo_losses_milli_t_day;
}
// Clamp the port_kind-window fields into the
// window, rebalance energy, raise daily capacity
// to the authored daily demand and raise link
// channel depth ratings to a raised shipping-route
// depth,
// so a port heal creates no PortKindConflict,
// CargoImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_port174(Port174* port) {
  const PortKindRange174 range =
      port_kind_range174(port->kind);
  port->harbor_area_milli_m2 = clamp174(
      port->harbor_area_milli_m2, range.area_lo,
      range.area_hi);
  port->firefighting_capacity_milli_kw = clamp174(
      port->firefighting_capacity_milli_kw, range.firefighting_capacity_lo,
      range.firefighting_capacity_hi);
  port->tide_window_share_milli_permille = clamp174(
      port->tide_window_share_milli_permille, range.tide_window_lo,
      range.tide_window_hi);
  port->water_depth_milli_dm = clamp174(
      port->water_depth_milli_dm, range.depth_lo,
      range.depth_hi);
  port->temperature_milli_c = clamp174(
      port->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_inventory174(port);
  if (port->daily_cargo_demand_milli_t >
      port->daily_berth_capacity_milli_t) {
    port->daily_berth_capacity_milli_t =
        std::min<std::int64_t>(
            kMaxDailyCargoMilliT174,
            port->daily_cargo_demand_milli_t);
    if (port->daily_cargo_demand_milli_t >
        port->daily_berth_capacity_milli_t)
      port->daily_cargo_demand_milli_t =
          port->daily_berth_capacity_milli_t;
  }
  for (Link174& link : port->links)
    if (link.channel_depth_rating_milli_dm >= 0 &&
        link.channel_depth_rating_milli_dm <
            port->water_depth_milli_dm)
      link.channel_depth_rating_milli_dm =
          port->water_depth_milli_dm;
  // Widen cargo temperature windows to the
  // settled ambient temperature so a port heal
  // creates no TemperatureConflict.
  for (Node174& node : port->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if (node.kind == NodeKind174::StorageYard &&
        node.cargo != Cargo174::Empty) {
      if (port->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = port->temperature_milli_c;
      if (port->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = port->temperature_milli_c;
    }
  }
}
// Settle a node net cargo flow / storage_yard / cargo
// state: clamp domains, net cargo flow sign matches
// the kind, net cargo flow within route capacity,
// stored cargo only on a storage_yard node and
// never above storage_yard capacity, cargo definition
// matches the kind, laytime_share settled out
// of dwell and overstorage, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// DwellRisk, OverstorageRisk or
// TemperatureConflict.
inline void settle_node174(
    Node174* node,
    PortKind174 port_kind =
        PortKind174::InlandPort) {
  node->x_milli_m = clamp174(node->x_milli_m,
                            -kMaxCoordinateMilliM174,
                            kMaxCoordinateMilliM174);
  node->y_milli_m = clamp174(node->y_milli_m,
                            -kMaxCoordinateMilliM174,
                            kMaxCoordinateMilliM174);
  node->laytime_share_milli_permille = clamp174(
      node->laytime_share_milli_permille,
      kMinLaytimeShareMilliPermille174,
      kMaxLaytimeShareMilliPermille174);
  node->route_capacity_milli_t_day = clamp174(
      node->route_capacity_milli_t_day, 0,
      kMaxNodeRouteCapacityMilliTDay174);
  node->net_cargo_flow_milli_t_day = clamp174(
      node->net_cargo_flow_milli_t_day, -kMaxNetCargoFlowMilliTDay174,
      kMaxNetCargoFlowMilliTDay174);
  node->stored_cargo_milli_t = clamp174(
      node->stored_cargo_milli_t, 0,
      kMaxStoredCargoMilliT174);
  node->storage_capacity_milli_t = clamp174(
      node->storage_capacity_milli_t, 0,
      kMaxStoredCargoMilliT174);
  if (node->kind == NodeKind174::Berth &&
      node->net_cargo_flow_milli_t_day < 0)
    node->net_cargo_flow_milli_t_day = 0;
  if (node->kind == NodeKind174::Customs &&
      node->net_cargo_flow_milli_t_day > 0)
    node->net_cargo_flow_milli_t_day = 0;
  if (node->kind != NodeKind174::Berth &&
      node->kind != NodeKind174::Customs &&
      node->kind != NodeKind174::StorageYard)
    node->net_cargo_flow_milli_t_day = 0;
  node->net_cargo_flow_milli_t_day = clamp174(
      node->net_cargo_flow_milli_t_day, -node->route_capacity_milli_t_day,
      node->route_capacity_milli_t_day);
  if (node->kind != NodeKind174::StorageYard) {
    node->stored_cargo_milli_t = 0;
    node->storage_capacity_milli_t = 0;
  } else {
    if (node->storage_capacity_milli_t <
        node->stored_cargo_milli_t)
      node->storage_capacity_milli_t =
          node->stored_cargo_milli_t;
    if (node->net_cargo_flow_milli_t_day != 0 &&
        node->storage_capacity_milli_t == 0)
      node->storage_capacity_milli_t =
          node->net_cargo_flow_milli_t_day > 0
              ? node->net_cargo_flow_milli_t_day
              : -node->net_cargo_flow_milli_t_day;
  }
  node->dwell_stage_milli = clamp174(
      node->dwell_stage_milli, 0, kMaxDwellStageMilli174);
  node->handling_need_milli_t_day = clamp174(
      node->handling_need_milli_t_day, 0,
      kMaxHandlingNeedMilliTDay174);
  node->reefer_need_milli_hours_day = clamp174(
      node->reefer_need_milli_hours_day, 0,
      kMaxReeferNeedMilliHoursDay174);
  node->temp_min_milli_c = clamp174(
      node->temp_min_milli_c, kMinTemperatureMilliC174,
      kMaxTemperatureMilliC174);
  node->temp_max_milli_c = clamp174(
      node->temp_max_milli_c, kMinTemperatureMilliC174,
      kMaxTemperatureMilliC174);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind174::StorageYard) {
    if (node->cargo == Cargo174::Empty)
      node->cargo = Cargo174::General;
    if (node->dwell_stage_milli < 1000)
      node->dwell_stage_milli = 3000;
    if (node->handling_need_milli_t_day <= 0)
      node->handling_need_milli_t_day = 5000;
    if (node->reefer_need_milli_hours_day <= 0)
      node->reefer_need_milli_hours_day = 8000;
    const std::int64_t dwell_floor =
        node->handling_need_milli_t_day *
        kDwellPerHandlingNeed174;
    if (node->laytime_share_milli_permille < dwell_floor)
      node->laytime_share_milli_permille = dwell_floor;
    if (node->cargo != Cargo174::HighValue &&
        port_kind != PortKind174::NavalBase &&
        node->storage_capacity_milli_t > 0 &&
        node->stored_cargo_milli_t * 1000 >
            kOverstorageStoragePermille174 *
                node->storage_capacity_milli_t)
      node->stored_cargo_milli_t =
          kOverstorageStoragePermille174 *
              node->storage_capacity_milli_t / 1000;
  } else {
    node->cargo = Cargo174::Empty;
    node->dwell_stage_milli = 0;
    node->handling_need_milli_t_day = 0;
    node->reefer_need_milli_hours_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// repair_dock), excluding the given id; "" when none.
inline std::string anchor_node174(const Port174& port,
                                  const std::string& exclude) {
  for (const Node174* node : distinct_nodes174(port))
    if (node->id != exclude &&
        node->kind != NodeKind174::RepairDock)
      return node->id;
  return "";
}
inline std::string unique_link_id174(
    const Port174& port, const std::string& base) {
  if (port.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (port.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id174(
    const Port174& port, const std::string& base) {
  if (port.find_node(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (port.find_node(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / vessel / port_kind contradictions
// and settle route_loss on flow times route_loss
// share, so a
// link heal creates no TopologyConflict,
// RouteLossConflict or CapacityExceeded.
inline void settle_link174(Port174* port, Link174* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node174(*port, link->from_node);
    if (target.empty()) {
      for (const Node174* node : distinct_nodes174(*port))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id174(*port, "heal_meter");
      port->nodes.push_back(make_node174(
          target, "Heal repair_dock", NodeKind174::RepairDock, 0, 0,
          port->water_depth_milli_dm, 1000000, 0));
    } else {
      Node174* node = mutable_node174(port, target);
      if (node != nullptr && node->kind == NodeKind174::RepairDock &&
          node_degree174(*port, target) >= 1) {
        node->kind = NodeKind174::CraneYard;
        settle_node174(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind174::FeederRoute &&
      port->kind != PortKind174::InlandPort &&
      port->kind != PortKind174::FerryPort &&
      port->kind != PortKind174::BulkTerminal &&
      port->kind != PortKind174::CruiseTerminal)
    link->kind = LinkKind174::Connector;
  if (link->vessel == Vessel174::NavalVessel &&
      port->kind != PortKind174::NavalBase &&
      port->kind != PortKind174::FerryPort &&
      port->kind != PortKind174::BulkTerminal)
    link->vessel = Vessel174::ContainerShip;
  if (port->kind == PortKind174::NavalBase &&
      link->vessel != Vessel174::NavalVessel)
    link->vessel = Vessel174::NavalVessel;
  link->length_milli_km =
      clamp174(link->length_milli_km, 1, kMaxLengthMilliKm174);
  link->waypoint_count_milli = clamp174(
      (link->waypoint_count_milli + 500) / 1000 * 1000,
      kMinWaypointCountMilli174, kMaxWaypointCountMilli174);
  link->channel_section_milli_m2 = clamp174(
      link->channel_section_milli_m2,
      kMinChannelSectionMilliM2174,
      kMaxChannelSectionMilliM2174);
  link->channel_depth_rating_milli_dm = clamp174(
      link->channel_depth_rating_milli_dm, 0,
      kMaxChannelDepthRatingMilliDm174);
  std::int64_t rating_cap = kMaxChannelDepthRatingMilliDm174;
  if (port->kind == PortKind174::OilTerminal)
    rating_cap = kMaxOilTerminalChannelDepthRatingMilliDm174;
  if (port->kind == PortKind174::FishingHarbor)
    rating_cap = kMaxFishingHarborChannelDepthRatingMilliDm174;
  if (link->channel_depth_rating_milli_dm > rating_cap)
    link->channel_depth_rating_milli_dm = rating_cap;
  if (link->channel_depth_rating_milli_dm <
          port->water_depth_milli_dm &&
      port->water_depth_milli_dm <= rating_cap &&
      port->water_depth_milli_dm >=
          kMinWaterDepthMilliDm174)
    link->channel_depth_rating_milli_dm =
        port->water_depth_milli_dm;
  link->loss_share_milli_permille = clamp174(
      link->loss_share_milli_permille, 0,
      kMaxLossShareMilliPermille174);
  if (port->kind == PortKind174::NavalBase &&
      link->loss_share_milli_permille >
          kMaxNavalBaseLossShareMilliPermille174)
    link->loss_share_milli_permille =
        kMaxNavalBaseLossShareMilliPermille174;
  link->cargo_flow_milli_t_day =
      clamp174(link->cargo_flow_milli_t_day, 0, kMaxLinkHaulMilliTDay174);
  link->route_capacity_milli_t_day =
      clamp174(link->route_capacity_milli_t_day, 0, kMaxLinkHaulMilliTDay174);
  if (link->cargo_flow_milli_t_day > link->route_capacity_milli_t_day)
    link->route_capacity_milli_t_day = link->cargo_flow_milli_t_day;
  const Node174* from = port->find_node(link->from_node);
  const Node174* to = port->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind174::FerryRoute &&
        from->kind != NodeKind174::PassengerTerminal &&
        to->kind != NodeKind174::PassengerTerminal)
      link->kind = LinkKind174::Connector;
    if (link->kind == LinkKind174::TankerRoute &&
        from->kind != NodeKind174::Anchorage &&
        from->kind != NodeKind174::FuelDock &&
        to->kind != NodeKind174::Anchorage &&
        to->kind != NodeKind174::FuelDock)
      link->kind = LinkKind174::Connector;
  }
  link->route_loss_milli_t_day = clamp174(expected_route_loss174(*link), 0,
                                 kMaxRouteLossMilliTDay174);
}
// Placeholder connector link between two nodes, authored
// clean for the port port_kind (kind, vessel,
// channel depth rating at water depth,
// route_loss settled, flow
// under capacity, signature new in the port).
inline Link174 placeholder_connector_link174(
    const Port174& port, const std::string& from,
    const std::string& to) {
  Vessel174 vessel = Vessel174::ContainerShip;
  std::int64_t circuits = 2000;
  if (port.kind == PortKind174::NavalBase)
    vessel = Vessel174::NavalVessel;
  if (port.kind == PortKind174::OilTerminal) {
    vessel = Vessel174::RailFerry;
    circuits = 1000;
  }
  if (port.kind == PortKind174::FishingHarbor) {
    vessel = Vessel174::Pipeline;
    circuits = 1000;
  }
  const std::int64_t rating = clamp174(
      port.water_depth_milli_dm,
      kMinWaterDepthMilliDm174,
      kMaxChannelDepthRatingMilliDm174);
  const std::int64_t share =
      port.kind == PortKind174::NavalBase ? 10000 : 20000;
  Link174 link = make_link174(
      unique_link_id174(port, "heal_tie"), "Heal connector",
      LinkKind174::Connector, vessel, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link174* existing : distinct_links174(port))
    signatures.insert(link_signature174(*existing));
  while (signatures.find(link_signature174(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-repair_dock node per component where one
// exists), in node-table order.
inline std::vector<std::string> component_anchors174(
    const Port174& port) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node174* node : distinct_nodes174(port))
    node_ids.insert(node->id);
  for (const Link174* link :
       distinct_links174(port)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> viportd;
  for (const Node174* node : distinct_nodes174(port)) {
    if (adjacency.find(node->id) == adjacency.end()) continue;
    if (!viportd.insert(node->id).second) continue;
    std::vector<std::string> members;
    std::vector<std::string> stack;
    stack.push_back(node->id);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      members.push_back(at);
      for (const std::string& next : adjacency[at])
        if (viportd.insert(next).second) stack.push_back(next);
    }
    std::string anchor = members.front();
    for (const std::string& member : members) {
      const Node174* member_node = port.find_node(member);
      if (member_node != nullptr &&
          member_node->kind != NodeKind174::RepairDock) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first174(State174* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err174("NullTarget", "heal_first");
  const std::vector<Diagnostic174> diagnostics =
      diagnostics174(*state);
  if (diagnostics.empty())
    return detail::err174("NoDiagnostic", "heal_first");
  const Diagnostic174 first = diagnostics.front();
  State174 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind174::CapacityExceeded: {
      if (first.entity == "ports") {
        candidate.capacity = std::min<std::size_t>(
            kMaxPorts174, candidate.ports.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Port174& port = candidate.ports[first.index];
        Link174& link =
            port.links[first.sub_index];
        const std::int64_t was =
            link.route_capacity_milli_t_day;
        detail::settle_link174(&port, &link);
        action = "raised placeholder "
                 "route_capacity_milli_t_day to " +
                 std::to_string(
                     link.route_capacity_milli_t_day) +
                 " for link " + link.id + " in " +
                 port.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Port174& port = candidate.ports[first.index];
        Node174& node = port.nodes[first.sub_index];
        const std::int64_t was_net_flow =
            node.net_cargo_flow_milli_t_day;
        const std::int64_t was_stored =
            node.stored_cargo_milli_t;
        detail::settle_node174(&node);
        action = "settled placeholder net_cargo_flow_milli_t_day " +
                 std::to_string(node.net_cargo_flow_milli_t_day) +
                 " and stored_cargo_milli_t " +
                 std::to_string(node.stored_cargo_milli_t) +
                 " within authored capacity for node " +
                 node.id + " in " + port.id + " (was net cargo flow " +
                 std::to_string(was_net_flow) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_port =
            std::min<std::size_t>(
                kMaxNodesPerPort174,
                candidate.ports[first.index].nodes.size());
        action = "raised authored max_nodes_per_port to " +
                 std::to_string(
                     candidate.max_nodes_per_port) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_port =
            std::min<std::size_t>(
                kMaxLinksPerPort174,
                candidate.ports[first.index]
                    .links.size());
        action = "raised authored max_links_per_port "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_port) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length174(candidate.ports[first.index]);
        candidate.max_total_length_per_port =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_port to " +
            std::to_string(
                candidate.max_total_length_per_port) +
            " (disclosed placeholder)";
      } else {
        Port174& port = candidate.ports[first.index];
        const std::int64_t was =
            port.daily_berth_capacity_milli_t;
        detail::settle_port174(&port);
        action = "raised placeholder "
                 "daily_berth_capacity_milli_t to " +
                 std::to_string(
                     port.daily_berth_capacity_milli_t) +
                 " for " + port.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind174::DuplicatePortId: {
      action = "dropped duplicate port row " + first.subject +
               " (disclosed placeholder)";
      candidate.ports.erase(
          candidate.ports.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind174::EmptyPortName: {
      Port174& port = candidate.ports[first.index];
      port.name = "Unnamed port";
      action = "authored placeholder port name for " +
               port.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind174::ParameterOutOfRange: {
      Port174& port = candidate.ports[first.index];
      if (first.entity == "port") {
        for (const detail::ParamDomain174& domain :
             detail::port_domains174(port)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::port_field174(&port, domain.field);
          const std::int64_t placeholder = detail::clamp174(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for " +
                   port.id + " (was " +
                   std::to_string(domain.value) +
                   ", port_kind window, cargo balance and "
                   "capacity settled, disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_port174(&port);
      } else if (first.entity == "node") {
        Node174& node = port.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain174& domain :
             detail::node_domains174(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field174(&node, domain.field);
          const std::int64_t placeholder = detail::clamp174(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + port.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node174(&node);
      } else {
        Link174& link =
            port.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain174& domain :
             detail::link_domains174(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field174(&link, domain.field);
          const std::int64_t placeholder = detail::clamp174(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) +
                   " for link " + link.id + " in " +
                   port.id + " (was " +
                   std::to_string(domain.value) +
                   ", route_loss settled, disclosed "
                   "placeholder)";
          *target = placeholder;
        }
        detail::settle_link174(&port, &link);
      }
      break;
    }
    case DiagnosticKind174::PortKindConflict: {
      Port174& port = candidate.ports[first.index];
      const PortKindRange174 range =
          port_kind_range174(port.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp174(*target, lo, hi);
        if (placeholder == *target) return;
        if (!fixes.empty()) fixes += ", ";
        fixes += std::string(name) + " " +
                 std::to_string(placeholder) + " (was " +
                 std::to_string(*target) + ")";
        *target = placeholder;
      };
      fix("harbor_area_milli_m2",
          &port.harbor_area_milli_m2, range.area_lo,
          range.area_hi);
      fix("firefighting_capacity_milli_kw",
          &port.firefighting_capacity_milli_kw, range.firefighting_capacity_lo,
          range.firefighting_capacity_hi);
      fix("tide_window_share_milli_permille",
          &port.tide_window_share_milli_permille, range.tide_window_lo,
          range.tide_window_hi);
      fix("water_depth_milli_dm",
          &port.water_depth_milli_dm, range.depth_lo,
          range.depth_hi);
      fix("temperature_milli_c", &port.temperature_milli_c,
          range.temperature_lo, range.temperature_hi);
      detail::settle_port174(&port);
      action = "authored placeholder " + fixes + " for " +
               port.id + " port_kind " +
               port_kind_name174(port.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind174::DuplicateNodeId: {
      Port174& port = candidate.ports[first.index];
      action = "dropped duplicate node row " +
               port.nodes[first.sub_index].id + " in " +
               port.id + " (disclosed placeholder)";
      port.nodes.erase(port.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind174::DuplicateLink: {
      Port174& port = candidate.ports[first.index];
      Link174& link = port.links[first.sub_index];
      if (first.reference == link.id + ":id") {
        action = "dropped duplicate link row " + link.id +
                 " in " + port.id +
                 " (disclosed placeholder)";
        port.links.erase(port.links.begin() +
                               static_cast<std::ptrdiff_t>(
                                   first.sub_index));
      } else {
        // Length is part of the signature; pick the
        // first length whose signature is new in this
        // port, route_loss settled.
        std::set<std::string> signatures;
        for (std::size_t s = 0; s < port.links.size();
             ++s)
          if (s != first.sub_index)
            signatures.insert(detail::link_signature174(
                port.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm174; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link174 probe = link;
          if (up <= kMaxLengthMilliKm174) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature174(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature174(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link174(&port, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 port.id + " (was " + std::to_string(was) +
                 ", route_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind174::TopologyConflict:
    case DiagnosticKind174::RouteLossConflict: {
      Port174& port = candidate.ports[first.index];
      if (first.entity == "node") {
        Node174& node = port.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind174 was = node.kind;
          node.kind = was == NodeKind174::RepairDock
                          ? NodeKind174::CraneYard
                          : NodeKind174::RepairDock;
          detail::settle_node174(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name174(node.kind)) +
                   " for node " + node.id + " in " + port.id +
                   " (was " + node_kind_name174(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_flow =
              node.net_cargo_flow_milli_t_day;
          detail::settle_node174(&node);
          action = "settled placeholder net-flow/storage_yard/cargo "
                   "for node " +
                   node.id + " in " + port.id +
                   " (net_cargo_flow_milli_t_day " +
                   std::to_string(node.net_cargo_flow_milli_t_day) +
                   " was " + std::to_string(was_net_flow) +
                   ", stored_cargo_milli_t " +
                   std::to_string(
                       node.stored_cargo_milli_t) +
                   ", storage_capacity_milli_t " +
                   std::to_string(
                       node.storage_capacity_milli_t) +
                   ", disclosed placeholder)";
        }
      } else {
        Link174& link =
            port.links[first.sub_index];
        detail::settle_link174(&port, &link);
        action = "authored placeholder kind/vessel/"
                 "rating/loss-share/circuit/loss settlement "
                 "for link " +
                 link.id + " in " + port.id + " (kind " +
                 link_kind_name174(link.kind) +
                 ", vessel " +
                 vessel_name174(link.vessel) +
                 ", route_loss_milli_t_day " +
                 std::to_string(link.route_loss_milli_t_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind174::CargoImbalance: {
      Port174& port = candidate.ports[first.index];
      const std::int64_t was_consumption =
          port.cargo_outbound_milli_t_day;
      detail::rebalance_inventory174(&port);
      action = "rebalanced placeholder "
               "cargo_outbound_milli_t_day to " +
               std::to_string(port.cargo_outbound_milli_t_day) +
               " for " + port.id + " (was " +
               std::to_string(was_consumption) +
               ", cargo inbound equals cargo outbound plus cargo losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind174::DanglingNode: {
      Port174& port = candidate.ports[first.index];
      Link174& link = port.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&port](std::string* meter,
                                      const std::string& other) {
        if (port.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node174(port, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // repair_dock (degree one once attached).
          port.nodes.push_back(make_node174(
              *meter, *meter, NodeKind174::RepairDock, 0, 0,
              port.water_depth_milli_dm, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link174(&port, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + port.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind174::IsolatedNode: {
      Port174& port = candidate.ports[first.index];
      Node174& node = port.nodes[first.sub_index];
      std::string target =
          detail::anchor_node174(port, node.id);
      if (target.empty()) {
        for (const Node174* other : distinct_nodes174(port))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id174(port,
                                           "heal_meter");
        port.nodes.push_back(make_node174(
            target, "Heal repair_dock", NodeKind174::RepairDock, 0,
            0, port.water_depth_milli_dm, 1000000, 0));
      }
      const Link174 tie =
          detail::placeholder_connector_link174(port, node.id,
                                           target);
      port.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind174::CraneYard) {
        node.kind = NodeKind174::RepairDock;
        detail::settle_node174(&node);
        rekind = ", node rekinded crane_yard to repair_dock";
      }
      Node174* target_node =
          detail::mutable_node174(&port, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind174::RepairDock &&
          node_degree174(port, target) > 1) {
        target_node->kind = NodeKind174::CraneYard;
        detail::settle_node174(target_node);
        rekind += ", target rekinded repair_dock to crane_yard";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + port.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind174::DisconnectedComponent: {
      Port174& port = candidate.ports[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors174(port);
      const Link174 tie =
          detail::placeholder_connector_link174(port, anchors[0],
                                           anchors[1]);
      port.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node174* anchor =
            detail::mutable_node174(&port, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind174::RepairDock &&
            node_degree174(port, anchors[a]) > 1) {
          anchor->kind = NodeKind174::CraneYard;
          detail::settle_node174(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded repair_dock to crane_yard";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               port.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind174::DwellRisk:
    case DiagnosticKind174::OverstorageRisk:
    case DiagnosticKind174::TemperatureConflict: {
      Port174& port = candidate.ports[first.index];
      Node174& node = port.nodes[first.sub_index];
      const std::int64_t was_laytime_share =
          node.laytime_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node174(&node, port.kind);
      if (node.kind == NodeKind174::StorageYard &&
          node.cargo != Cargo174::Empty) {
        if (port.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = port.temperature_milli_c;
        if (port.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = port.temperature_milli_c;
      }
      action =
          std::string("settled placeholder cargo "
                      "definition for node ") +
          node.id + " in " + port.id +
          " (laytime_share_milli_permille " +
          std::to_string(
              node.laytime_share_milli_permille) +
          " was " + std::to_string(was_laytime_share) +
          ", temp window " +
          std::to_string(node.temp_min_milli_c) + ".." +
          std::to_string(node.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state174(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count174(candidate) >= diagnostics.size())
    return detail::err174(
        "HealNotReducing",
        std::string(diagnostic_kind_name174(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name174(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_shipping_simulation174() {
  return detail::err174(
      "RuntimeTransportSimulationRefused",
      "authored_only=true:runtime_shipping_simulation=NOT_DONE");
}
inline std::string claim_inventory_simulation174() {
  return detail::err174(
      "InventorySimulationRefused",
      "authored_only=true:inventory_simulation=NOT_DONE");
}
inline std::string claim_persistence174() {
  return detail::err174("PersistenceRefused",
                        "serialize174=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window174() {
  return detail::err174("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe174(const State174& state) {
  const Summary174 summary = summary174(state);
  return "Port174 ports=" +
         std::to_string(summary.port_count) + " distinct=" +
         std::to_string(summary.distinct_port_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_cargo_demand_milli_t=" +
         std::to_string(
             summary.total_daily_cargo_demand_milli_t) +
         " mean_daily_cargo_demand_milli_t=" +
         std::to_string(
             summary.mean_daily_cargo_demand_milli_t) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " storage_yards=" +
         std::to_string(summary.storage_yard_count) +
         " mean_dwell_stage_milli=" +
         std::to_string(summary.mean_dwell_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_shipping_simulation=NOT_DONE "
         "inventory_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe174 {
  bool drawn = false;
  std::string title;
  std::vector<PortRow174> port_rows;
  std::vector<LinkRow174> link_rows;
  std::vector<NodeRow174> node_rows;
  std::vector<Diagnostic174> diagnostics;
  Summary174 summary;
  std::size_t port_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_cargo_demand_milli_t = 0;
  std::int64_t mean_daily_cargo_demand_milli_t = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t customs_count = 0;
  std::int64_t mean_dwell_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult174 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t connectivity_bars_shown = 0;
  std::size_t link_strips_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t port_rows_shown = 0;
  std::size_t link_rows_shown = 0;
  std::size_t node_rows_shown = 0;
};

namespace detail {
inline void apply_edit174(State174* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text174(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_port_id174(
    const State174& state, const std::string& base) {
  if (state.find_port(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_port(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note174(
    const PortEvaluation174& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicatePortId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult174 render_section174(
    State174* state, Probe174* probe = nullptr) {
  SectionResult174 result;
  Probe174 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe174();
  if (state == nullptr) {
    result.error = detail::err174("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Port / ports (174)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Port / ports (174)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "encounter157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173; authored_only, "
      "runtime shipping simulation NOT_DONE, "
      "inventory simulation NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##174"))
    detail::apply_edit174(
        state, load_demo174(state),
        "loaded authored demo (11 port rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "shipped or stored)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##174"))
    detail::apply_edit174(state, clear174(state),
                          "cleared to no port "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##174")) {
    std::string healed;
    const std::string error = heal_first174(state, &healed);
    detail::apply_edit174(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Inland Port##174")) {
    const std::string id =
        detail::unique_port_id174(*state, "inland_port");
    Port174 port = make_port174(
        id, id, PortKind174::InlandPort, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    port.nodes.push_back(make_node174(
        "berth_node", "Berth", NodeKind174::Berth,
        -12000000, 0, 10000, 5000000, 4000000));
    port.nodes.push_back(make_node174(
        "fuel_dock_node", "Fuel dock", NodeKind174::FuelDock,
        0, 0, 10000, 6000000, 0));
    port.nodes.push_back(make_node174(
        "customs", "Customs", NodeKind174::Customs, 10000000, 0,
        10000, 3000000, -2500000));
    port.nodes.push_back(make_node174(
        "storage_yard_node", "Storage yard", NodeKind174::StorageYard, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    port.links.push_back(make_link174(
        "inbound_main", "Berth trunk route", LinkKind174::TrunkRoute,
        Vessel174::ContainerShip, "berth_node", "fuel_dock_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    port.links.push_back(make_link174(
        "customs_feed", "Customs feed", LinkKind174::FeederRoute,
        Vessel174::ContainerShip, "fuel_dock_node", "customs", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    port.links.push_back(make_link174(
        "storage_yard_tie", "Storage yard connector", LinkKind174::Connector,
        Vessel174::TugAssist, "fuel_dock_node", "storage_yard_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit174(
        state, add_port174(state, port),
        "added inland_port port " + id +
            " (berth/fuel_dock/customs/storage_yard nodes, "
            "trunk_route/feeder_route/connector links)");
  }

  const std::vector<PortRow174> port_rows =
      port_rows174(*state);
  const std::vector<LinkRow174> link_rows =
      link_rows174(*state);
  const std::vector<NodeRow174> node_rows =
      node_rows174(*state);
  const std::vector<Diagnostic174> diagnostics =
      diagnostics174(*state);
  const Summary174 summary = summary174(*state);
  probe->port_rows = port_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->port_count = summary.port_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_cargo_demand_milli_t =
      summary.total_daily_cargo_demand_milli_t;
  probe->mean_daily_cargo_demand_milli_t =
      summary.mean_daily_cargo_demand_milli_t;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->customs_count = summary.customs_count;
  probe->mean_dwell_stage_milli =
      summary.mean_dwell_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu port definitions (%zu distinct, known "
      "total daily cargo demand %lld milli t, mean "
      "daily cargo demand %lld, total harbor area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu cargo nodes, mean dwell stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu port, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.port_count, summary.distinct_port_count,
      static_cast<long long>(
          summary.total_daily_cargo_demand_milli_t),
      static_cast<long long>(
          summary.mean_daily_cargo_demand_milli_t),
      static_cast<long long>(summary.total_harbor_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_port_count, summary.node_count,
      summary.storage_yard_count,
      static_cast<long long>(
          summary.mean_dwell_stage_milli),
      summary.link_count, state->capacity,
      summary.diagnostic_count, summary.port_diag_count,
      summary.node_diag_count, summary.link_diag_count,
      summary.capacity_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Connectivity bars: connectivity permille per
  // authored port row, demand ratio as a marker.
  // Withheld rows are grey and named, never shown
  // as a value.
  if (!state->ports.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->ports.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##port174_connectivity", ImVec2(0.0f, canvas_h),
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
                    "port (kind, harbor area, "
                    "firefighting capacity)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "connectivity permille (marker: demand "
                    "ratio)");
      const ImU32 port_kind_colors[8] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 190, 80, 255),
          IM_COL32(120, 200, 120, 255), IM_COL32(90, 180, 170, 255),
          IM_COL32(70, 170, 90, 255),   IM_COL32(170, 120, 220, 255),
          IM_COL32(80, 150, 230, 255),  IM_COL32(220, 220, 150, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->ports.size(); ++i) {
        const Port174& port = state->ports[i];
        const bool duplicate = !seen.insert(port.id).second;
        const PortEvaluation174 evaluation =
            evaluate_port174(*state, port.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, firefighting_capacity %lld)",
            port.id.c_str(),
            port_kind_name174(port.kind),
            static_cast<long long>(
                port.harbor_area_milli_m2),
            static_cast<long long>(
                port.firefighting_capacity_milli_kw));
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
              static_cast<int>(port.kind);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * std::min(fraction, 1.0f),
                     bar_max.y),
              port_kind_colors[color_index]);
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
              detail::withheld_note174(evaluation, duplicate);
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
              std::to_string(evaluation.storage_yard_count) +
              " cargo nodes, mean dwell stage " +
              std::to_string(
                  evaluation.mean_dwell_stage_milli);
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
        "ports are grey and named, nothing is inbound.");
  }

  // Link strips: one block per distinct link,
  // width by length, coloured by kind. Withheld
  // ports are grey and named.
  if (!state->ports.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->ports.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##port174_links", ImVec2(0.0f, canvas_h), true,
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
                    "port (nodes, links, components)");
      draw->AddText(ImVec2(node_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "link blocks by kind, width = length");
      const ImU32 kind_colors[6] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 210, 90, 255),
          IM_COL32(90, 180, 230, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->ports.size(); ++i) {
        const Port174& port = state->ports[i];
        const bool duplicate = !seen.insert(port.id).second;
        const PortEvaluation174 evaluation =
            evaluate_port174(*state, port.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu nodes, %zu links, %zu components)",
            port.id.c_str(), evaluation.node_count,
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
          for (const Link174* link :
               distinct_links174(port)) {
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
              detail::withheld_note174(evaluation, duplicate);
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
        "(trunk_route orange, feeder_route yellow, "
        "connector blue, ferry_route grey, "
        "tanker_route purple, channel red); "
        "withheld ports are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic174& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!port_rows.empty() &&
      ImGui::BeginTable("##port174_ports_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Port",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Kind",
                            ImGuiTableColumnFlags_WidthFixed,
                            130.0f);
    ImGui::TableSetupColumn("Area / firefighting capacity",
                            ImGuiTableColumnFlags_WidthFixed,
                            240.0f);
    ImGui::TableSetupColumn("Daily cargo demand",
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
    for (const PortRow174& row : port_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.port_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.kind.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld milli m2, %lld milli kW",
                  static_cast<long long>(
                      row.harbor_area_milli_m2),
                  static_cast<long long>(
                      row.firefighting_capacity_milli_kw));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli t",
          static_cast<long long>(
              row.daily_cargo_demand_milli_t));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text174(row.status);
      ++result.port_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##port174_links_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Port",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Link",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Kind / vessel",
                            ImGuiTableColumnFlags_WidthFixed,
                            200.0f);
    ImGui::TableSetupColumn("From -> to",
                            ImGuiTableColumnFlags_WidthFixed,
                            260.0f);
    ImGui::TableSetupColumn("Length",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Vessel rating / cargo flow",
                            ImGuiTableColumnFlags_WidthFixed,
                            230.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LinkRow174& row : link_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.port_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.link_id.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%s / %s", row.kind.c_str(),
                  row.vessel.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%s -> %s", row.from_node.c_str(),
                  row.to_node.c_str());
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld milli km",
                  static_cast<long long>(row.length_milli_km));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text(
          "%lld milli dm / %lld milli t/day",
          static_cast<long long>(row.channel_depth_rating_milli_dm),
          static_cast<long long>(row.cargo_flow_milli_t_day));
      ImGui::TableSetColumnIndex(6);
      detail::status_text174(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Storage-rack table: authored cargo definitions
  // (cargo, dwell stage, laytime share, dwell /
  // reefer need, temperature window) per cargo
  // node; empty nodes are in the node rows.
  {
    std::size_t cargo_rows = 0;
    for (const NodeRow174& row : node_rows)
      if (row.kind == "storage_yard") ++cargo_rows;
    if (cargo_rows > 0 &&
        ImGui::BeginTable("##port174_storage_yards_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Port",
                              ImGuiTableColumnFlags_WidthFixed,
                              190.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("Cargo",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / laytime share",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Handling / reefer need",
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
      for (const NodeRow174& row : node_rows) {
        if (row.kind != "storage_yard") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.port_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.cargo.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.dwell_stage_milli),
            static_cast<long long>(
                row.laytime_share_milli_permille));
        ImGui::TableSetColumnIndex(4);
        ImGui::Text(
            "%lld milli t/day, %lld milli h/day",
            static_cast<long long>(
                row.handling_need_milli_t_day),
            static_cast<long long>(
                row.reefer_need_milli_hours_day));
        ImGui::TableSetColumnIndex(5);
        ImGui::Text(
            "%lld..%lld milli C",
            static_cast<long long>(row.temp_min_milli_c),
            static_cast<long long>(row.temp_max_milli_c));
        ImGui::TableSetColumnIndex(6);
        ImGui::TextUnformatted(row.kind.c_str());
        ImGui::TableSetColumnIndex(7);
        detail::status_text174(row.status);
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
  probe->footer = describe174(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::port174
