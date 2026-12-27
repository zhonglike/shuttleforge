#pragma once

// Shuttleforge editor, 175th cut B group
// (2026-12-27): editor railway / track
// upgrade (rail network definitions, node table with
// authored freight definitions, railway
// link table and connectivity diagnostics
// data layer), mounted as a section of the
// existing Ecology panel (panels79 draw_ecology
// over ecology65, below the ecology65 species
// rows / distribution zones / zone map, the
// encounter157 section, the ecology165 biome
// definition section, the agriculture170 farm
// section, the fisheries171 site section, the
// mining172 section, the logistics173
// warehouse section and the port174 shipping
// section), not a new panel: rail networks
// carry what the ecology / agriculture
// / fisheries / mining / logistics / port
// sections author, so the rail definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a network; no node table, no freight
// definition, no railway link and no
// freight balance exists in the editor):
//   - network definitions: id / name / kind
//     (mainline, branch, metro,
//     freight_yard, industrial_spur, high_speed, depot_line
//     or mountain_line) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- network length in
//     milli km [100, 1000000], corridor area
//     in milli m2 [1, 400000000000],
//     firefighting capacity in milli kW [0, 300000],
//     daily traffic demand and authored daily line
//     capacity in milli t [0, 2000000000000],
//     freight inbound / freight outbound /
//     freight losses in milli t per day
//     [0, 2000000000000], service-window share
//     in milli permille [0, 1000000] and ambient
//     temperature in milli deg C [-10000,
//     60000]. A parameter outside its legal
//     domain is a ParameterOutOfRange
//     diagnostic, never clamped silently; an
//     edit that would author one is refused by
//     name. The network kind must also agree with
//     the numbers that define it (each kind
//     states a legal corridor-area / firefighting_capacity
//     / service-window-share / network-length /
//     temperature window, see
//     rail_kind_range175: an industrial_spur
//     authors network length at least 10000 milli km
//     (10 km) and firefighting capacity at least
//     30000 milli kW, a metro network length at
//     most 35000 milli km (35 km urban
//     window) and at least ten percent service-window
//     share, a mountain_line ambient at most
//     5 deg C, a mainline network length at
//     least 110000 milli km (110 km)), else
//     RailKindConflict. Authored freight must
//     conserve exactly: freight inbound equals
//     freight outbound plus freight losses, else
//     FreightImbalance; authored daily traffic
//     demand over the authored daily line
//     capacity is CapacityExceeded;
//   - a node table per network: node id, name,
//     kind (signal_box / turntable / platform /
//     siding / fuel_point / station /
//     freight_terminal / depot), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], schedule_share
//     in milli permille [100, 1000000], flow
//     capacity in milli t/day [0, 1000000000],
//     signed net freight flow in milli t/day
//     [-1000000000, 1000000000] (positive =
//     station supply or depot release,
//     negative = freight_terminal draw or depot
//     filling), stored freight and storage capacity
//     in milli t [0, 1000000000000], and an
//     authored freight definition: freight (empty /
//     general / high_value / perishable / frozen / hazmat
//     / bulk_liquid / oversize), handling stage in
//     milli stages [0, 5000] (1000 arrived, 2000
//     unloading, 3000 stored, 4000 loading, 5000
//     departed), handling need in milli
//     t/day [0, 20000], reefer need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a depot authors a
//     non-empty freight (with stage at least 1000
//     and positive handling / reefer need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. A freight
//     node whose schedule_share is below twenty
//     milli permille per milli t/day of handling
//     need is DwellRisk; stored freight above
//     900 permille of storage capacity
//     (high_value freight and high_speed networks
//     exempt) is OverstockRisk; an inverted temperature
//     window, or network ambient temperature
//     outside the freight window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a turntable with degree
//     above one or a signal_box with degree below
//     two is TopologyConflict. Net freight flow must
//     agree with the node kind (a station
//     never authors negative net freight flow, a
//     freight_terminal never positive, signal_box /
//     turntable / platform / siding /
//     fuel_point author exactly zero, a
//     depot may fill or release), else
//     TopologyConflict; net freight flow beyond the
//     authored line capacity is
//     CapacityExceeded. Only a depot may
//     author stored freight or storage capacity,
//     stored freight over storage capacity is
//     CapacityExceeded, and a depot flowing
//     with no storage capacity is
//     TopologyConflict;
//   - a railway link table per network:
//     link id, name, kind (trunk_line /
//     feeder_line / connector / passenger_line /
//     fuel_line / running_line), train
//     (freight_train / shunter / banking_locomotive /
//     passenger_train / express_train / works_train), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], signal count in
//     milli signals [1000, 20000], formation section
//     in milli m2 [1000, 200000], signalling coverage
//     in milli km [0, 1000000], transit_loss share
//     in milli permille [0, 200000], flow and
//     line capacity in milli t/day
//     [0, 1000000000] and authored transit_loss in
//     milli t/day [0, 1000000000]. A from / to
//     naming no node in the network is
//     DanglingNode; duplicate link ids and
//     duplicate link signatures (same
//     unordered nodes, kind, train and
//     parameters) are named; kind / train /
//     network-kind contradictions (a feeder_line
//     outside a branch / metro / freight_yard
//     / depot_line network, an express_train outside
//     a high_speed / metro / freight_yard network
//     or a non-express train inside a high_speed,
//     an industrial_spur link coverage over 30000 or a
//     mountain_line link over 10000 milli km, a
//     high_speed transit_loss share over 40000 milli
//     permille, a fractional signal count, a
//     self-loop, a signalling coverage under the
//     network length, a passenger_line
//     touching no platform node, a fuel_line
//     touching no siding or fuel_point node)
//     are TopologyConflict; authored transit_loss
//     that disagrees with flow times transit_loss
//     share beyond ten percent plus 1000 milli
//     t/day is TransitLossConflict; a link freight flow
//     over its authored line capacity is
//     CapacityExceeded; a network whose touched
//     nodes split into more than one connected
//     component is DisconnectedComponent (one
//     diagnostic per network);
//   - pure-function network summary: node and
//     link totals, component count,
//     station / freight_terminal / depot node
//     counts, total signed net freight flow, total
//     stored freight and storage capacity, storage
//     fill in permille, mean handling stage and
//     mean reefer need over freight nodes, total
//     stock handling need, total link length,
//     mean signalling coverage, total link freight flow
//     and line capacity, freight balance residual,
//     demand ratio in permille (daily freight
//     demand over authored daily station
//     capacity), distinct node-kind /
//     link-kind / train counts and a
//     connectivity index in permille (link
//     richness plus node-kind, link-kind and
//     train breadth, capped, divided by the
//     component count), plus a health figure
//     (connectivity minus half the demand ratio,
//     capped), withheld by name under a
//     diagnostic that makes the figure
//     untrustworthy, never guessed. An empty
//     name does not withhold a figure. This is
//     authored-data arithmetic, not a railway or
//     inventory simulation;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / shop158 /
//     craft159 / loot160 / buff161 / weather162
//     / vehicle163 / building164 / ecology165 /
//     water166 / road167 / power168 paradigm),
//     16 kinds: duplicate network id, empty network
//     name, parameter out of range, network-kind
//     conflict, duplicate node id, duplicate
//     link, topology conflict, transit_loss
//     conflict, freight imbalance, dangling node,
//     isolated node, disconnected component,
//     authored capacity exceeded (network rows,
//     nodes per network, links per network, total
//     length per network, link freight flow, daily
//     freight demand, node net freight flow,
//     stored freight),
//     dwell risk, overstock and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed line;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize175).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; network kind and
//     every network parameter are authored
//     atomically, a node kind, freight definition
//     and parameters are authored atomically and
//     a link kind, train, nodes and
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
// Honest limits: runtime train simulation
// NOT_DONE (nothing here moves a freight, advances
// a handling stage or touches a solver),
// inventory simulation NOT_DONE (no freight
// moves over time, no depot fills or
// releases, no schedule_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize175 is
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

namespace wf::editor::rail175 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeTrainSimulationDone = false;
inline constexpr bool kInventorySimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredRailOnly = true;
inline constexpr std::size_t kAppPanelCount175 = 68;
inline constexpr std::size_t kI18nEntryCount175 = 114;
inline constexpr std::size_t kCjkMergeCount175 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxNetworks175 = 256;
inline constexpr std::size_t kMaxNodesPerRail175 = 1024;
inline constexpr std::size_t kMaxLinksPerRail175 = 2048;
inline constexpr std::size_t kMaxIdLength175 = 64;
inline constexpr std::size_t kMaxNodeIdLength175 = 48;
inline constexpr std::size_t kMaxNameLength175 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinNetworkLengthMilliKm175 = 100;
inline constexpr std::int64_t kMaxNetworkLengthMilliKm175 =
    1000000;
inline constexpr std::int64_t kMaxCorridorAreaMilliM2175 =
    400000000000LL;
inline constexpr std::int64_t kMaxFirefightingCapacityMilliKw175 = 300000;
inline constexpr std::int64_t kMaxDailyTrafficMilliT175 =
    2000000000000LL;
inline constexpr std::int64_t kMaxFreightMilliTDay175 =
    2000000000000LL;
inline constexpr std::int64_t kMaxServiceWindowShareMilliPermille175 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC175 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC175 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM175 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliTDay175 =
    1000000000;
inline constexpr std::int64_t kMaxNetFreightFlowMilliTDay175 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm175 = 10000000;
inline constexpr std::int64_t kMinSignalCountMilli175 = 1000;
inline constexpr std::int64_t kMaxSignalCountMilli175 = 20000;
inline constexpr std::int64_t kMinFormationSectionMilliM2175 = 1000;
inline constexpr std::int64_t kMaxFormationSectionMilliM2175 = 200000;
inline constexpr std::int64_t kMaxSignallingCoverageMilliDm175 =
    1000000;
inline constexpr std::int64_t kMaxLossShareMilliPermille175 = 200000;
inline constexpr std::int64_t kMaxLinkHaulMilliTDay175 =
    1000000000;
inline constexpr std::int64_t kMaxTransitLossMilliTDay175 = 1000000000;
inline constexpr std::int64_t
    kMaxStoredFreightMilliT175 = 1000000000000LL;
inline constexpr std::int64_t kMaxIndustrialSpurSignallingCoverageMilliDm175 = 30000;
inline constexpr std::int64_t kMaxMountainLineSignallingCoverageMilliDm175 =
    10000;
inline constexpr std::int64_t kMaxHighSpeedLossShareMilliPermille175 =
    40000;
inline constexpr std::int64_t kMinScheduleShareMilliPermille175 = 100;
inline constexpr std::int64_t kMaxScheduleShareMilliPermille175 =
    1000000;
inline constexpr std::int64_t kMaxHandlingStageMilli175 = 5000;
inline constexpr std::int64_t kMaxHandlingNeedMilliTDay175 = 20000;
inline constexpr std::int64_t kMaxReeferNeedMilliHoursDay175 = 24000;
// Low-grade threshold: schedule share (milli
// permille) below this factor times the freight
// handling need (milli t/day) is DwellRisk.
inline constexpr std::int64_t kDwellPerHandlingNeed175 = 20;
inline constexpr std::int64_t
    kOverstockStoragePermille175 = 900;

enum class RailKind175 {
  Mainline,
  Branch,
  Metro,
  FreightYard,
  IndustrialSpur,
  HighSpeed,
  DepotLine,
  MountainLine,
};

inline const char* rail_kind_name175(RailKind175 rail_kind) {
  switch (rail_kind) {
    case RailKind175::Mainline: return "mainline";
    case RailKind175::Branch: return "branch";
    case RailKind175::Metro: return "metro";
    case RailKind175::FreightYard: return "freight_yard";
    case RailKind175::IndustrialSpur: return "industrial_spur";
    case RailKind175::HighSpeed: return "high_speed";
    case RailKind175::DepotLine: return "depot_line";
    case RailKind175::MountainLine: return "mountain_line";
  }
  return "mainline";
}

// Window that defines a rail_kind. A network
// authored outside its window is a
// RailKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct RailKindRange175 {
  std::int64_t area_lo;
  std::int64_t area_hi;
  std::int64_t firefighting_capacity_lo;
  std::int64_t firefighting_capacity_hi;
  std::int64_t service_window_lo;
  std::int64_t service_window_hi;
  std::int64_t length_lo;
  std::int64_t length_hi;
  std::int64_t temperature_lo;
  std::int64_t temperature_hi;
};

inline RailKindRange175 rail_kind_range175(
    RailKind175 rail_kind) {
  switch (rail_kind) {
    case RailKind175::Mainline:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case RailKind175::Branch:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case RailKind175::Metro:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case RailKind175::FreightYard:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case RailKind175::IndustrialSpur:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case RailKind175::HighSpeed:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case RailKind175::DepotLine:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case RailKind175::MountainLine:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind175 {
  SignalBox,
  Turntable,
  Platform,
  Siding,
  FuelPoint,
  Station,
  FreightTerminal,
  Depot,
};

inline const char* node_kind_name175(NodeKind175 kind) {
  switch (kind) {
    case NodeKind175::SignalBox: return "signal_box";
    case NodeKind175::Turntable: return "turntable";
    case NodeKind175::Platform:
      return "platform";
    case NodeKind175::Siding: return "siding";
    case NodeKind175::FuelPoint: return "fuel_point";
    case NodeKind175::Station: return "station";
    case NodeKind175::FreightTerminal: return "freight_terminal";
    case NodeKind175::Depot: return "depot";
  }
  return "signal_box";
}

enum class LinkKind175 {
  TrunkLine,
  FeederLine,
  Connector,
  PassengerLine,
  FuelLine,
  RunningLine,
};

inline const char* link_kind_name175(LinkKind175 kind) {
  switch (kind) {
    case LinkKind175::TrunkLine: return "trunk_line";
    case LinkKind175::FeederLine: return "feeder_line";
    case LinkKind175::Connector: return "connector";
    case LinkKind175::PassengerLine:
      return "passenger_line";
    case LinkKind175::FuelLine:
      return "fuel_line";
    case LinkKind175::RunningLine: return "running_line";
  }
  return "trunk_line";
}

enum class Train175 {
  FreightTrain,
  Shunter,
  BankingLocomotive,
  PassengerTrain,
  ExpressTrain,
  WorksTrain,
};

inline const char* train_name175(Train175 train) {
  switch (train) {
    case Train175::FreightTrain: return "freight_train";
    case Train175::Shunter: return "shunter";
    case Train175::BankingLocomotive: return "banking_locomotive";
    case Train175::PassengerTrain: return "passenger_train";
    case Train175::ExpressTrain: return "express_train";
    case Train175::WorksTrain: return "works_train";
  }
  return "freight_train";
}

enum class Freight175 {
  Empty,
  General,
  HighValue,
  Perishable,
  Frozen,
  HazmatFreight,
  BulkLiquid,
  Oversize,
};

inline const char* freight_name175(Freight175 freight) {
  switch (freight) {
    case Freight175::Empty: return "empty";
    case Freight175::General: return "general";
    case Freight175::HighValue: return "high_value";
    case Freight175::Perishable: return "perishable";
    case Freight175::Frozen: return "frozen";
    case Freight175::HazmatFreight: return "hazmat";
    case Freight175::BulkLiquid: return "bulk_liquid";
    case Freight175::Oversize: return "oversize";
  }
  return "empty";
}

enum class DiagnosticKind175 {
  DuplicateNetworkId,
  EmptyNetworkName,
  ParameterOutOfRange,
  RailKindConflict,
  DuplicateNodeId,
  DuplicateLink,
  TopologyConflict,
  TransitLossConflict,
  FreightImbalance,
  DanglingNode,
  IsolatedNode,
  DisconnectedComponent,
  CapacityExceeded,
  DwellRisk,
  OverstockRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name175(
    DiagnosticKind175 kind) {
  switch (kind) {
    case DiagnosticKind175::DuplicateNetworkId:
      return "DuplicateNetworkId";
    case DiagnosticKind175::EmptyNetworkName:
      return "EmptyNetworkName";
    case DiagnosticKind175::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind175::RailKindConflict:
      return "RailKindConflict";
    case DiagnosticKind175::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind175::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind175::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind175::TransitLossConflict:
      return "TransitLossConflict";
    case DiagnosticKind175::FreightImbalance:
      return "FreightImbalance";
    case DiagnosticKind175::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind175::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind175::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind175::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind175::DwellRisk:
      return "DwellRisk";
    case DiagnosticKind175::OverstockRisk:
      return "OverstockRisk";
    case DiagnosticKind175::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err175(const char* name,
                          const std::string& detail) {
  return std::string("Rail175") + name + ":" + detail;
}
inline bool valid_id175(const std::string& id,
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
inline bool blank175(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free175(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp175(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node175 {
  std::string id;
  std::string name;
  NodeKind175 kind = NodeKind175::SignalBox;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t schedule_share_milli_permille = 10000;
  std::int64_t line_capacity_milli_t_day = 2000000;
  // Signed net freight flow: positive station
  // supply or depot release, negative freight
  // uptake or depot filling, zero for
  // passive node kinds.
  std::int64_t net_freight_flow_milli_t_day = 0;
  // Depot only: stored freight never above
  // depot capacity (CapacityExceeded).
  std::int64_t stored_freight_milli_t = 0;
  std::int64_t storage_capacity_milli_t = 0;
  // Authored freight definition. Only a depot
  // authors a non-empty freight; every other node
  // authors empty with zero stage and needs.
  Freight175 freight = Freight175::Empty;
  std::int64_t handling_stage_milli = 0;
  std::int64_t handling_need_milli_t_day = 0;
  std::int64_t reefer_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node175& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           schedule_share_milli_permille == o.schedule_share_milli_permille &&
           line_capacity_milli_t_day ==
               o.line_capacity_milli_t_day &&
           net_freight_flow_milli_t_day == o.net_freight_flow_milli_t_day &&
           stored_freight_milli_t ==
               o.stored_freight_milli_t &&
           storage_capacity_milli_t ==
               o.storage_capacity_milli_t &&
           freight == o.freight &&
           handling_stage_milli == o.handling_stage_milli &&
           handling_need_milli_t_day ==
               o.handling_need_milli_t_day &&
           reefer_need_milli_hours_day ==
               o.reefer_need_milli_hours_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link175 {
  std::string id;
  std::string name;
  LinkKind175 kind = LinkKind175::TrunkLine;
  Train175 train = Train175::FreightTrain;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t signal_count_milli = 2000;
  std::int64_t formation_section_milli_m2 = 70000;
  std::int64_t signalling_coverage_milli_km = 35000;
  std::int64_t loss_share_milli_permille = 20000;
  std::int64_t freight_flow_milli_t_day = 1000000;
  std::int64_t line_capacity_milli_t_day = 2000000;
  std::int64_t transit_loss_milli_t_day = 20000;
  bool operator==(const Link175& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           train == o.train && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           signal_count_milli == o.signal_count_milli &&
           formation_section_milli_m2 == o.formation_section_milli_m2 &&
           signalling_coverage_milli_km == o.signalling_coverage_milli_km &&
           loss_share_milli_permille == o.loss_share_milli_permille &&
           freight_flow_milli_t_day == o.freight_flow_milli_t_day &&
           line_capacity_milli_t_day ==
               o.line_capacity_milli_t_day &&
           transit_loss_milli_t_day == o.transit_loss_milli_t_day;
  }
};

struct Rail175 {
  std::string id;
  std::string name;
  RailKind175 kind = RailKind175::Branch;
  std::int64_t network_length_milli_km = 10000;
  std::int64_t corridor_area_milli_m2 = 5000000;
  std::int64_t firefighting_capacity_milli_kw = 50000;
  std::int64_t daily_traffic_demand_milli_t = 60000000;
  // Authored daily capacity, milli t per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_line_capacity_milli_t = 120000000;
  std::int64_t freight_inbound_milli_t_day = 70000000;
  std::int64_t freight_outbound_milli_t_day = 60000000;
  std::int64_t freight_losses_milli_t_day = 10000000;
  std::int64_t service_window_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node175> nodes;
  std::vector<Link175> links;
  const Node175* find_node(const std::string& node_id) const {
    for (const Node175& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link175* find_link(
      const std::string& link_id) const {
    for (const Link175& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Rail175& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           network_length_milli_km == o.network_length_milli_km &&
           corridor_area_milli_m2 == o.corridor_area_milli_m2 &&
           firefighting_capacity_milli_kw == o.firefighting_capacity_milli_kw &&
           daily_traffic_demand_milli_t ==
               o.daily_traffic_demand_milli_t &&
           daily_line_capacity_milli_t ==
               o.daily_line_capacity_milli_t &&
           freight_inbound_milli_t_day ==
               o.freight_inbound_milli_t_day &&
           freight_outbound_milli_t_day ==
               o.freight_outbound_milli_t_day &&
           freight_losses_milli_t_day ==
               o.freight_losses_milli_t_day &&
           service_window_share_milli_permille ==
               o.service_window_share_milli_permille &&
           temperature_milli_c == o.temperature_milli_c &&
           nodes == o.nodes && links == o.links;
  }
};

struct State175 {
  std::size_t capacity = 64;  // authored network rows
  // Authored node / link bounds per network.
  std::size_t max_nodes_per_network = 128;
  std::size_t max_links_per_network = 256;
  // Authored total-length bound per network, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_network = 100000000;
  std::vector<Rail175> networks;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateNetworkId diagnostic, never used.
  const Rail175* find_network(const std::string& id) const {
    for (const Rail175& network : networks)
      if (network.id == id) return &network;
    return nullptr;
  }
  bool operator==(const State175& o) const {
    return capacity == o.capacity &&
           max_nodes_per_network == o.max_nodes_per_network &&
           max_links_per_network ==
               o.max_links_per_network &&
           max_total_length_per_network ==
               o.max_total_length_per_network &&
           networks == o.networks &&
           authored_only == o.authored_only;
  }
};

inline State175 make_default_state175() { return State175(); }

inline Node175 make_node175(
    const std::string& id, const std::string& name,
    NodeKind175 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t schedule_share_milli_permille,
    std::int64_t line_capacity_milli_t_day,
    std::int64_t net_freight_flow_milli_t_day,
    std::int64_t stored_freight_milli_t = 0,
    std::int64_t storage_capacity_milli_t = 0) {
  Node175 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.schedule_share_milli_permille = schedule_share_milli_permille;
  node.line_capacity_milli_t_day = line_capacity_milli_t_day;
  node.net_freight_flow_milli_t_day = net_freight_flow_milli_t_day;
  node.stored_freight_milli_t = stored_freight_milli_t;
  node.storage_capacity_milli_t = storage_capacity_milli_t;
  if (kind == NodeKind175::Depot) {
    // Convenience freight definition for a freight
    // node; set_node175 authors it atomically
    // when a different freight is wanted.
    node.freight = Freight175::General;
    node.handling_stage_milli = 3000;
    node.handling_need_milli_t_day = 5000;
    node.reefer_need_milli_hours_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link175 make_link175(
    const std::string& id, const std::string& name,
    LinkKind175 kind, Train175 train,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t signal_count_milli, std::int64_t formation_section_milli_m2,
    std::int64_t signalling_coverage_milli_km,
    std::int64_t loss_share_milli_permille,
    std::int64_t freight_flow_milli_t_day,
    std::int64_t line_capacity_milli_t_day,
    std::int64_t transit_loss_milli_t_day) {
  Link175 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.train = train;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.signal_count_milli = signal_count_milli;
  link.formation_section_milli_m2 = formation_section_milli_m2;
  link.signalling_coverage_milli_km = signalling_coverage_milli_km;
  link.loss_share_milli_permille = loss_share_milli_permille;
  link.freight_flow_milli_t_day = freight_flow_milli_t_day;
  link.line_capacity_milli_t_day = line_capacity_milli_t_day;
  link.transit_loss_milli_t_day = transit_loss_milli_t_day;
  return link;
}

inline Rail175 make_rail175(
    const std::string& id, const std::string& name,
    RailKind175 kind, std::int64_t network_length_milli_km,
    std::int64_t corridor_area_milli_m2,
    std::int64_t firefighting_capacity_milli_kw,
    std::int64_t daily_traffic_demand_milli_t,
    std::int64_t daily_line_capacity_milli_t,
    std::int64_t freight_inbound_milli_t_day,
    std::int64_t freight_outbound_milli_t_day,
    std::int64_t freight_losses_milli_t_day,
    std::int64_t service_window_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Rail175 network;
  network.id = id;
  network.name = name;
  network.kind = kind;
  network.network_length_milli_km = network_length_milli_km;
  network.corridor_area_milli_m2 = corridor_area_milli_m2;
  network.firefighting_capacity_milli_kw = firefighting_capacity_milli_kw;
  network.daily_traffic_demand_milli_t =
      daily_traffic_demand_milli_t;
  network.daily_line_capacity_milli_t =
      daily_line_capacity_milli_t;
  network.freight_inbound_milli_t_day = freight_inbound_milli_t_day;
  network.freight_outbound_milli_t_day = freight_outbound_milli_t_day;
  network.freight_losses_milli_t_day =
      freight_losses_milli_t_day;
  network.service_window_share_milli_permille =
      service_window_share_milli_permille;
  network.temperature_milli_c = temperature_milli_c;
  return network;
}

// ---- Pure-function data layer ----------------------
// Pure functions of the authored rows. Distinct
// nodes / links are first rows per id;
// duplicate rows never contribute.
inline std::vector<const Node175*> distinct_nodes175(
    const Rail175& network) {
  std::vector<const Node175*> out;
  std::set<std::string> seen;
  for (const Node175& node : network.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link175*> distinct_links175(
    const Rail175& network) {
  std::vector<const Link175*> out;
  std::set<std::string> seen;
  for (const Link175& link : network.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree175(const Rail175& network,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node175* node : distinct_nodes175(network))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link175* link :
       distinct_links175(network)) {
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
inline std::size_t component_count175(
    const Rail175& network) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node175* node : distinct_nodes175(network))
    node_ids.insert(node->id);
  for (const Link175* link :
       distinct_links175(network)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::set<std::string> vinetworkd;
  std::size_t components = 0;
  for (const auto& entry : adjacency) {
    if (!vinetworkd.insert(entry.first).second) continue;
    ++components;
    std::vector<std::string> stack;
    stack.push_back(entry.first);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      for (const std::string& next : adjacency[at])
        if (vinetworkd.insert(next).second) stack.push_back(next);
    }
  }
  return components;
}

inline std::size_t node_kind_count175(const Rail175& network,
                                      NodeKind175 kind) {
  std::size_t count = 0;
  for (const Node175* node : distinct_nodes175(network))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count175(
    const Rail175& network, LinkKind175 kind) {
  std::size_t count = 0;
  for (const Link175* link :
       distinct_links175(network))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count175(
    const Rail175& network) {
  std::set<int> seen;
  for (const Node175* node : distinct_nodes175(network))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count175(
    const Rail175& network) {
  std::set<int> seen;
  for (const Link175* link :
       distinct_links175(network))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_train_count175(
    const Rail175& network) {
  std::set<int> seen;
  for (const Link175* link :
       distinct_links175(network))
    seen.insert(static_cast<int>(link->train));
  return seen.size();
}

inline std::int64_t total_length175(
    const Rail175& network) {
  std::int64_t total = 0;
  for (const Link175* link :
       distinct_links175(network))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_freight_flow175(
    const Rail175& network) {
  std::int64_t total = 0;
  for (const Link175* link :
       distinct_links175(network))
    total += link->freight_flow_milli_t_day;
  return total;
}

inline std::int64_t total_link_line_capacity175(
    const Rail175& network) {
  std::int64_t total = 0;
  for (const Link175* link :
       distinct_links175(network))
    total += link->line_capacity_milli_t_day;
  return total;
}

// Mean link signalling coverage, milli km; zero with
// no links.
inline std::int64_t mean_signalling_coverage175(
    const Rail175& network) {
  const std::size_t count = distinct_links175(network).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link175* link :
       distinct_links175(network))
    total += link->signalling_coverage_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_signal_count175(
    const Rail175& network) {
  const std::size_t count = distinct_links175(network).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link175* link :
       distinct_links175(network))
    total += link->signal_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// Freight inbound minus freight outbound minus freight losses
// losses,
// milli t per day; zero is exact authored
// freight conservation.
inline std::int64_t freight_residual175(
    const Rail175& network) {
  return network.freight_inbound_milli_t_day -
         network.freight_outbound_milli_t_day -
         network.freight_losses_milli_t_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille175(
    const Rail175& network) {
  if (network.daily_line_capacity_milli_t <= 0) return 0;
  return network.daily_traffic_demand_milli_t * 1000 /
         network.daily_line_capacity_milli_t;
}

// Authored transit_loss at the authored flow and transit_loss
// share, milli t/day: freight_flow_milli_t_day *
// loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored transit_loss is returned so no
// transit_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_transit_loss175(const Link175& link) {
  if (link.freight_flow_milli_t_day < 0 ||
      link.freight_flow_milli_t_day > kMaxLinkHaulMilliTDay175 ||
      link.loss_share_milli_permille < 0 ||
      link.loss_share_milli_permille >
          kMaxLossShareMilliPermille175)
    return link.transit_loss_milli_t_day;
  return link.freight_flow_milli_t_day *
         link.loss_share_milli_permille / 1000000;
}

// Connectivity index in permille: link
// richness (20 per distinct link) plus
// node-kind breadth (60 per distinct node kind)
// plus link-kind breadth (60 per distinct
// link kind) plus train breadth (40 per
// distinct train), capped at 1000, divided by
// the connected-component count (a split network
// is less connected). Authored arithmetic only,
// not a measured network index.
inline std::int64_t connectivity_permille175(
    const Rail175& network) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links175(network).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count175(network)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count175(network)) *
          60 +
      static_cast<std::int64_t>(
          distinct_train_count175(network)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count175(network);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille175(
    const Rail175& network) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille175(network) / 2);
  const std::int64_t score =
      connectivity_permille175(network) - penalty;
  return score < 0 ? 0 : score;
}

// Mean handling stage over distinct freight nodes,
// milli stages; zero with no freight node.
inline std::int64_t mean_handling_stage175(
    const Rail175& network) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node175* node : distinct_nodes175(network))
    if (node->kind == NodeKind175::Depot) {
      total += node->handling_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock handling need over distinct
// freight nodes, milli t/day.
inline std::int64_t total_handling_need175(
    const Rail175& network) {
  std::int64_t total = 0;
  for (const Node175* node : distinct_nodes175(network))
    if (node->kind == NodeKind175::Depot)
      total += node->handling_need_milli_t_day;
  return total;
}

// Mean reefer need over distinct freight nodes,
// milli hours/day; zero with no freight node.
inline std::int64_t mean_reefer_need175(
    const Rail175& network) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node175* node : distinct_nodes175(network))
    if (node->kind == NodeKind175::Depot) {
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
inline std::string validate_state175(const State175& state) {
  if (!state.authored_only)
    return detail::err175("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxNetworks175)
    return detail::err175(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_network < 1 ||
      state.max_nodes_per_network > kMaxNodesPerRail175)
    return detail::err175(
        "MaxNodesInvalid",
        "max_nodes_per_network=" +
            std::to_string(state.max_nodes_per_network));
  if (state.max_links_per_network < 1 ||
      state.max_links_per_network >
          kMaxLinksPerRail175)
    return detail::err175(
        "MaxLinksInvalid",
        "max_links_per_network=" +
            std::to_string(state.max_links_per_network));
  if (state.max_total_length_per_network < 1 ||
      state.max_total_length_per_network > 4000000000000LL)
    return detail::err175(
        "MaxTotalLengthInvalid",
        "max_total_length_per_network=" +
            std::to_string(state.max_total_length_per_network));
  if (state.networks.size() > kMaxNetworks175)
    return detail::err175(
        "NetworkCountOverCap",
        "count=" + std::to_string(state.networks.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Rail175& network : state.networks) {
    if (!detail::valid_id175(network.id, kMaxIdLength175))
      return detail::err175("NetworkIdInvalid",
                            "id=" + network.id);
    if (network.name.size() > kMaxNameLength175 ||
        !detail::control_free175(network.name))
      return detail::err175("NetworkNameInvalid",
                            "id=" + network.id);
    if (!wide(network.network_length_milli_km) ||
        !wide(network.corridor_area_milli_m2) ||
        !wide(network.firefighting_capacity_milli_kw) ||
        !wide(network.daily_traffic_demand_milli_t) ||
        !wide(network.daily_line_capacity_milli_t) ||
        !wide(network.freight_inbound_milli_t_day) ||
        !wide(network.freight_outbound_milli_t_day) ||
        !wide(network.freight_losses_milli_t_day) ||
        !wide(network.service_window_share_milli_permille) ||
        !wide(network.temperature_milli_c))
      return detail::err175("NetworkParameterInvalid",
                            "id=" + network.id);
    if (network.nodes.size() > kMaxNodesPerRail175)
      return detail::err175(
          "NodeCountOverCap",
          "id=" + network.id +
              ":count=" + std::to_string(network.nodes.size()));
    for (const Node175& node : network.nodes) {
      if (!detail::valid_id175(node.id, kMaxNodeIdLength175))
        return detail::err175(
            "NodeIdInvalid",
            "network=" + network.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength175 ||
          !detail::control_free175(node.name))
        return detail::err175(
            "NodeNameInvalid",
            "network=" + network.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.schedule_share_milli_permille) ||
          !wide(node.line_capacity_milli_t_day) ||
          !wide(node.net_freight_flow_milli_t_day) ||
          !wide(node.stored_freight_milli_t) ||
          !wide(node.storage_capacity_milli_t) ||
          !wide(node.handling_stage_milli) ||
          !wide(node.handling_need_milli_t_day) ||
          !wide(node.reefer_need_milli_hours_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err175(
            "NodeParameterInvalid",
            "network=" + network.id + ":node=" + node.id);
    }
    if (network.links.size() > kMaxLinksPerRail175)
      return detail::err175(
          "LinkCountOverCap",
          "id=" + network.id + ":count=" +
              std::to_string(network.links.size()));
    for (const Link175& link : network.links) {
      if (!detail::valid_id175(link.id, kMaxNodeIdLength175))
        return detail::err175(
            "LinkIdInvalid",
            "network=" + network.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength175 ||
          !detail::control_free175(link.name))
        return detail::err175(
            "LinkNameInvalid",
            "network=" + network.id +
                ":link=" + link.id);
      if (!detail::valid_id175(link.from_node,
                               kMaxNodeIdLength175) ||
          !detail::valid_id175(link.to_node,
                               kMaxNodeIdLength175))
        return detail::err175(
            "LinkNodeInvalid",
            "network=" + network.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.signal_count_milli) ||
          !wide(link.formation_section_milli_m2) ||
          !wide(link.signalling_coverage_milli_km) ||
          !wide(link.loss_share_milli_permille) ||
          !wide(link.freight_flow_milli_t_day) ||
          !wide(link.line_capacity_milli_t_day) ||
          !wide(link.transit_loss_milli_t_day))
        return detail::err175(
            "LinkParameterInvalid",
            "network=" + network.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic175 {
  DiagnosticKind175 kind =
      DiagnosticKind175::ParameterOutOfRange;
  std::string entity;     // network / node / link / networks
  std::string subject;    // network id (or networks)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // network row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic175 make_diagnostic175(
    DiagnosticKind175 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic175 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err175(diagnostic_kind_name175(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain175 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain175> network_domains175(
    const Rail175& network) {
  std::vector<ParamDomain175> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain175 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("network_length_milli_km", network.network_length_milli_km,
      kMinNetworkLengthMilliKm175, kMaxNetworkLengthMilliKm175);
  add("corridor_area_milli_m2", network.corridor_area_milli_m2,
      1, kMaxCorridorAreaMilliM2175);
  add("firefighting_capacity_milli_kw", network.firefighting_capacity_milli_kw,
      0, kMaxFirefightingCapacityMilliKw175);
  add("daily_traffic_demand_milli_t",
      network.daily_traffic_demand_milli_t, 0,
      kMaxDailyTrafficMilliT175);
  add("daily_line_capacity_milli_t",
      network.daily_line_capacity_milli_t, 0,
      kMaxDailyTrafficMilliT175);
  add("freight_inbound_milli_t_day",
      network.freight_inbound_milli_t_day, 0,
      kMaxFreightMilliTDay175);
  add("freight_outbound_milli_t_day",
      network.freight_outbound_milli_t_day, 0, kMaxFreightMilliTDay175);
  add("freight_losses_milli_t_day",
      network.freight_losses_milli_t_day, 0,
      kMaxFreightMilliTDay175);
  add("service_window_share_milli_permille",
      network.service_window_share_milli_permille, 0,
      kMaxServiceWindowShareMilliPermille175);
  add("temperature_milli_c", network.temperature_milli_c,
      kMinTemperatureMilliC175, kMaxTemperatureMilliC175);
  return domains;
}
inline std::vector<ParamDomain175> node_domains175(
    const Node175& node) {
  std::vector<ParamDomain175> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain175 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM175,
      kMaxCoordinateMilliM175);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM175,
      kMaxCoordinateMilliM175);
  add("schedule_share_milli_permille",
      node.schedule_share_milli_permille,
      kMinScheduleShareMilliPermille175,
      kMaxScheduleShareMilliPermille175);
  add("line_capacity_milli_t_day", node.line_capacity_milli_t_day,
      0, kMaxNodeLineCapacityMilliTDay175);
  add("net_freight_flow_milli_t_day", node.net_freight_flow_milli_t_day,
      -kMaxNetFreightFlowMilliTDay175, kMaxNetFreightFlowMilliTDay175);
  add("stored_freight_milli_t", node.stored_freight_milli_t,
      0, kMaxStoredFreightMilliT175);
  add("storage_capacity_milli_t",
      node.storage_capacity_milli_t, 0,
      kMaxStoredFreightMilliT175);
  add("handling_stage_milli", node.handling_stage_milli, 0,
      kMaxHandlingStageMilli175);
  add("handling_need_milli_t_day",
      node.handling_need_milli_t_day, 0,
      kMaxHandlingNeedMilliTDay175);
  add("reefer_need_milli_hours_day",
      node.reefer_need_milli_hours_day, 0,
      kMaxReeferNeedMilliHoursDay175);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC175, kMaxTemperatureMilliC175);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC175, kMaxTemperatureMilliC175);
  return domains;
}
inline std::vector<ParamDomain175> link_domains175(
    const Link175& link) {
  std::vector<ParamDomain175> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain175 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm175);
  add("signal_count_milli", link.signal_count_milli,
      kMinSignalCountMilli175, kMaxSignalCountMilli175);
  add("formation_section_milli_m2", link.formation_section_milli_m2, kMinFormationSectionMilliM2175,
      kMaxFormationSectionMilliM2175);
  add("signalling_coverage_milli_km", link.signalling_coverage_milli_km, 0,
      kMaxSignallingCoverageMilliDm175);
  add("loss_share_milli_permille",
      link.loss_share_milli_permille, 0,
      kMaxLossShareMilliPermille175);
  add("freight_flow_milli_t_day", link.freight_flow_milli_t_day, 0,
      kMaxLinkHaulMilliTDay175);
  add("line_capacity_milli_t_day",
      link.line_capacity_milli_t_day, 0,
      kMaxLinkHaulMilliTDay175);
  add("transit_loss_milli_t_day", link.transit_loss_milli_t_day, 0,
      kMaxTransitLossMilliTDay175);
  return domains;
}
// First rail_kind rule the network breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string rail_kind_conflict175(
    const Rail175& network, std::string* field) {
  const RailKindRange175 range =
      rail_kind_range175(network.kind);
  const auto check = [field](const char* name,
                             std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) -> std::string {
    if (value >= lo && value <= hi) return "";
    *field = name;
    return std::string(name) + "=" + std::to_string(value) +
           ":rail_kind_range=" + std::to_string(lo) + ".." +
           std::to_string(hi);
  };
  std::string conflict = check("corridor_area_milli_m2",
                               network.corridor_area_milli_m2,
                               range.area_lo, range.area_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("firefighting_capacity_milli_kw",
                   network.firefighting_capacity_milli_kw, range.firefighting_capacity_lo,
                   range.firefighting_capacity_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("service_window_share_milli_permille",
                   network.service_window_share_milli_permille,
                   range.service_window_lo, range.service_window_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("network_length_milli_km",
                   network.network_length_milli_km,
                   range.length_lo, range.length_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("temperature_milli_c",
                   network.temperature_milli_c,
                   range.temperature_lo, range.temperature_hi);
  if (!conflict.empty()) return conflict;
  field->clear();
  return "";
}
// First topology contradiction of a link in its
// network; empty when it agrees. Heal fixes every
// broken rule of the link at once. End node kinds
// are only judged when both nodes exist (a
// dangling node is its own diagnostic).
inline std::string link_conflict175(
    const Rail175& network, const Link175& link,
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
  if (link.kind == LinkKind175::FeederLine &&
      network.kind != RailKind175::Branch &&
      network.kind != RailKind175::Metro &&
      network.kind != RailKind175::FreightYard &&
      network.kind != RailKind175::DepotLine)
    return conflict(
        "kind",
        std::string("kind=feeder_line:rail_kind=") +
            rail_kind_name175(network.kind) +
            ":expected=branch_or_metro_or_"
            "freight_yard_or_depot_line");
  if (link.train == Train175::ExpressTrain &&
      network.kind != RailKind175::HighSpeed &&
      network.kind != RailKind175::Metro &&
      network.kind != RailKind175::FreightYard)
    return conflict(
        "train",
        std::string("train=express_train:rail_kind=") +
            rail_kind_name175(network.kind) +
            ":expected=high_speed_or_metro_or_"
            "freight_yard");
  if (network.kind == RailKind175::HighSpeed &&
      link.train != Train175::ExpressTrain)
    return conflict(
        "train",
        std::string("train=") +
            train_name175(link.train) +
            ":rail_kind=high_speed:expected=express_train");
  if (network.kind == RailKind175::IndustrialSpur &&
      link.signalling_coverage_milli_km >
          kMaxIndustrialSpurSignallingCoverageMilliDm175)
    return conflict(
        "signalling_coverage_milli_km",
        "rail_kind=industrial_spur:signalling_coverage_milli_km=" +
            std::to_string(link.signalling_coverage_milli_km) +
            ":expected<=" +
            std::to_string(kMaxIndustrialSpurSignallingCoverageMilliDm175));
  if (network.kind == RailKind175::MountainLine &&
      link.signalling_coverage_milli_km >
          kMaxMountainLineSignallingCoverageMilliDm175)
    return conflict(
        "signalling_coverage_milli_km",
        "rail_kind=mountain_line:signalling_coverage_milli_km=" +
            std::to_string(link.signalling_coverage_milli_km) +
            ":expected<=" +
            std::to_string(kMaxMountainLineSignallingCoverageMilliDm175));
  if (network.kind == RailKind175::HighSpeed &&
      link.loss_share_milli_permille >
          kMaxHighSpeedLossShareMilliPermille175)
    return conflict(
        "loss_share_milli_permille",
        "rail_kind=high_speed:loss_share_milli_permille=" +
            std::to_string(link.loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxHighSpeedLossShareMilliPermille175));
  if (link.signalling_coverage_milli_km >= 0 &&
      link.signalling_coverage_milli_km <
          network.network_length_milli_km &&
      network.network_length_milli_km >=
          kMinNetworkLengthMilliKm175 &&
      network.network_length_milli_km <=
          kMaxNetworkLengthMilliKm175)
    return conflict(
        "signalling_coverage_milli_km",
        "signalling_coverage_milli_km=" +
            std::to_string(link.signalling_coverage_milli_km) +
            ":network_length_milli_km=" +
            std::to_string(network.network_length_milli_km) +
            ":expected=rating_at_least_nominal");
  if (link.signal_count_milli % 1000 != 0)
    return conflict(
        "signal_count_milli",
        "signal_count_milli=" +
            std::to_string(link.signal_count_milli) +
            ":expected=whole_signals");
  const Node175* from = network.find_node(link.from_node);
  const Node175* to = network.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind175::PassengerLine &&
        from->kind != NodeKind175::Platform &&
        to->kind != NodeKind175::Platform)
      return conflict(
          "kind",
          "kind=passenger_line:from_kind=" +
              std::string(node_kind_name175(from->kind)) +
              ":to_kind=" + node_kind_name175(to->kind) +
              ":expected=platform_node_at_an_end");
    if (link.kind == LinkKind175::FuelLine &&
        from->kind != NodeKind175::Siding &&
        from->kind != NodeKind175::FuelPoint &&
        to->kind != NodeKind175::Siding &&
        to->kind != NodeKind175::FuelPoint)
      return conflict(
          "kind",
          "kind=fuel_line:from_kind=" +
              std::string(node_kind_name175(from->kind)) +
              ":to_kind=" + node_kind_name175(to->kind) +
              ":expected=siding_or_fuel_point_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored transit_loss disagrees with flow times
// transit_loss share; empty when it agrees within ten
// percent plus 1000 milli t/day.
inline std::string transit_loss_conflict175(
    const Link175& link, std::string* field) {
  const std::int64_t expected =
      expected_transit_loss175(link);
  const std::int64_t tolerance =
      1000 + (expected > 0 ? expected / 10 : 0);
  const std::int64_t delta =
      link.transit_loss_milli_t_day > expected
          ? link.transit_loss_milli_t_day - expected
          : expected - link.transit_loss_milli_t_day;
  if (delta <= tolerance) {
    field->clear();
    return "";
  }
  *field = "transit_loss_milli_t_day";
  return "transit_loss_milli_t_day=" +
         std::to_string(link.transit_loss_milli_t_day) +
         ":load_times_loss_share=" +
         std::to_string(expected) +
         ":tolerance=" + std::to_string(tolerance);
}
inline std::string link_signature175(
    const Link175& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name175(link.kind) + "|" +
         train_name175(link.train) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.signal_count_milli) + "|" +
         std::to_string(link.formation_section_milli_m2) + "|" +
         std::to_string(link.signalling_coverage_milli_km) + "|" +
         std::to_string(link.loss_share_milli_permille) + "|" +
         std::to_string(link.freight_flow_milli_t_day) + "|" +
         std::to_string(link.line_capacity_milli_t_day) + "|" +
         std::to_string(link.transit_loss_milli_t_day);
}
}  // namespace detail

inline std::vector<Diagnostic175> diagnostics175(
    const State175& state) {
  std::vector<Diagnostic175> out;
  if (state.networks.size() > state.capacity) {
    out.push_back(detail::make_diagnostic175(
        DiagnosticKind175::CapacityExceeded, "networks",
        "networks", "capacity", state.networks.size(), 0,
        "networks=" + std::to_string(state.networks.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_networks;
  for (std::size_t i = 0; i < state.networks.size(); ++i) {
    const Rail175& network = state.networks[i];
    if (!seen_networks.insert(network.id).second) {
      out.push_back(detail::make_diagnostic175(
          DiagnosticKind175::DuplicateNetworkId, "network",
          network.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank175(network.name)) {
      out.push_back(detail::make_diagnostic175(
          DiagnosticKind175::EmptyNetworkName, "network",
          network.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain175& domain :
         detail::network_domains175(network)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic175(
          DiagnosticKind175::ParameterOutOfRange, "network",
          network.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::rail_kind_conflict175(network, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic175(
          DiagnosticKind175::RailKindConflict, "network",
          network.id, conflict_field, i, 0,
          std::string("rail_kind=") +
              rail_kind_name175(network.kind) + ":" +
              conflict));
    }
    if (freight_residual175(network) != 0) {
      out.push_back(detail::make_diagnostic175(
          DiagnosticKind175::FreightImbalance, "network",
          network.id, "freight_inbound_milli_t_day", i, 0,
          "freight_inbound_milli_t_day=" +
              std::to_string(network.freight_inbound_milli_t_day) +
              ":freight_outbound_milli_t_day=" +
              std::to_string(network.freight_outbound_milli_t_day) +
              ":freight_losses_milli_t_day=" +
              std::to_string(
                  network.freight_losses_milli_t_day) +
              ":residual=" +
              std::to_string(freight_residual175(network)) +
              ":expected=supply_equals_freight_outbound_plus_losses"));
    }
    if (network.daily_traffic_demand_milli_t >
        network.daily_line_capacity_milli_t) {
      out.push_back(detail::make_diagnostic175(
          DiagnosticKind175::CapacityExceeded, "network",
          network.id, "daily_line_capacity_milli_t", i, 0,
          "daily_traffic_demand_milli_t=" +
              std::to_string(
                  network.daily_traffic_demand_milli_t) +
              ":daily_line_capacity_milli_t=" +
              std::to_string(
                  network.daily_line_capacity_milli_t)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node175& node : network.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < network.nodes.size(); ++s) {
      const Node175& node = network.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::DuplicateNodeId, "node",
            network.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain175& domain :
           detail::node_domains175(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::ParameterOutOfRange, "node",
            network.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree175(network, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::IsolatedNode, "node", network.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name175(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind175::Turntable &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::TopologyConflict, "node",
            network.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=turntable:degree=" +
                std::to_string(degree) +
                ":expected=turntable_degree_one"));
      } else if (node.kind == NodeKind175::SignalBox &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::TopologyConflict, "node",
            network.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=signal_box:degree=" +
                std::to_string(degree) +
                ":expected=signal_box_degree_at_least_two"));
      }
      // Net freight flow sign must agree with the node kind:
      // station >= 0, freight_terminal <= 0, passive
      // exactly 0, depot either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind175::Station &&
          node.kind != NodeKind175::FreightTerminal &&
          node.kind != NodeKind175::Depot;
      if ((node.kind == NodeKind175::Station &&
           node.net_freight_flow_milli_t_day < 0) ||
          (node.kind == NodeKind175::FreightTerminal &&
           node.net_freight_flow_milli_t_day > 0) ||
          (passive && node.net_freight_flow_milli_t_day != 0)) {
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::TopologyConflict, "node",
            network.id, node.id + ":net_freight_flow_milli_t_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name175(node.kind) +
                ":net_freight_flow_milli_t_day=" +
                std::to_string(node.net_freight_flow_milli_t_day) +
                ":expected=net_flow_sign_matches_kind"));
      }
      if (node.net_freight_flow_milli_t_day >
              node.line_capacity_milli_t_day ||
          node.net_freight_flow_milli_t_day <
              -node.line_capacity_milli_t_day) {
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::CapacityExceeded, "node",
            network.id, node.id + ":line_capacity_milli_t_day",
            i, s,
            "node=" + node.id + ":net_freight_flow_milli_t_day=" +
                std::to_string(node.net_freight_flow_milli_t_day) +
                ":line_capacity_milli_t_day=" +
                std::to_string(node.line_capacity_milli_t_day)));
      }
      if (node.kind != NodeKind175::Depot &&
          (node.stored_freight_milli_t != 0 ||
           node.storage_capacity_milli_t != 0)) {
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::TopologyConflict, "node",
            network.id, node.id + ":stored_freight_milli_t",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name175(node.kind) +
                ":stored_freight_milli_t=" +
                std::to_string(node.stored_freight_milli_t) +
                ":storage_capacity_milli_t=" +
                std::to_string(
                    node.storage_capacity_milli_t) +
                ":expected=depot_node_only"));
      }
      if (node.kind == NodeKind175::Depot &&
          node.net_freight_flow_milli_t_day != 0 &&
          node.storage_capacity_milli_t == 0) {
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::TopologyConflict, "node",
            network.id, node.id + ":storage_capacity_milli_t",
            i, s,
            "node=" + node.id +
                ":kind=depot:net_freight_flow_milli_t_day=" +
                std::to_string(node.net_freight_flow_milli_t_day) +
                ":storage_capacity_milli_t=0"
                ":expected=storage_capacity_for_net_flow"));
      }
      if (node.stored_freight_milli_t >
          node.storage_capacity_milli_t) {
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::CapacityExceeded, "node",
            network.id, node.id + ":storage_capacity_milli_t",
            i, s,
            "node=" + node.id +
                ":stored_freight_milli_t=" +
                std::to_string(node.stored_freight_milli_t) +
                ":storage_capacity_milli_t=" +
                std::to_string(
                    node.storage_capacity_milli_t)));
      }
      // Freight definition agreement, dwell,
      // overstock and temperature window.
      const bool depot =
          node.kind == NodeKind175::Depot;
      if ((depot && node.freight == Freight175::Empty) ||
          (!depot && node.freight != Freight175::Empty) ||
          (depot &&
           (node.handling_stage_milli < 1000 ||
            node.handling_need_milli_t_day <= 0 ||
            node.reefer_need_milli_hours_day <= 0)) ||
          (!depot &&
           (node.handling_stage_milli != 0 ||
            node.handling_need_milli_t_day != 0 ||
            node.reefer_need_milli_hours_day != 0))) {
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::TopologyConflict, "node",
            network.id, node.id + ":freight", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name175(node.kind) +
                ":freight=" + freight_name175(node.freight) +
                ":handling_stage_milli=" +
                std::to_string(node.handling_stage_milli) +
                ":handling_need_milli_t_day=" +
                std::to_string(
                    node.handling_need_milli_t_day) +
                ":reefer_need_milli_hours_day=" +
                std::to_string(
                    node.reefer_need_milli_hours_day) +
                ":expected=freight_definition_matches_kind"));
      }
      if (depot && node.freight != Freight175::Empty &&
          node.handling_need_milli_t_day > 0 &&
          node.schedule_share_milli_permille <
              node.handling_need_milli_t_day *
                  kDwellPerHandlingNeed175) {
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::DwellRisk, "node", network.id,
            node.id + ":schedule_share_milli_permille", i, s,
            "node=" + node.id +
                ":freight=" + freight_name175(node.freight) +
                ":schedule_share_milli_permille=" +
                std::to_string(
                    node.schedule_share_milli_permille) +
                ":handling_need_milli_t_day=" +
                std::to_string(
                    node.handling_need_milli_t_day) +
                ":expected=schedule_share_at_least_twenty_per_"
                "handling_need"));
      }
      // Overstock: stored freight above 900 permille
      // of storage capacity; high_value freight and
      // high_speed networks are exempt.
      if (depot && node.freight != Freight175::Empty &&
          node.freight != Freight175::HighValue &&
          network.kind != RailKind175::HighSpeed &&
          node.storage_capacity_milli_t > 0 &&
          node.stored_freight_milli_t * 1000 >
              kOverstockStoragePermille175 *
                  node.storage_capacity_milli_t) {
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::OverstockRisk, "node", network.id,
            node.id + ":stored_freight_milli_t", i, s,
            "node=" + node.id +
                ":freight=" + freight_name175(node.freight) +
                ":stored_freight_milli_t=" +
                std::to_string(node.stored_freight_milli_t) +
                ":storage_capacity_milli_t=" +
                std::to_string(
                    node.storage_capacity_milli_t) +
                ":expected=stored_at_most_900_permille_of_"
                "storage_capacity_or_high_value_or_"
                "high_speed_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (depot && node.freight != Freight175::Empty &&
           (network.temperature_milli_c <
                node.temp_min_milli_c ||
            network.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::TemperatureConflict, "node",
            network.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":freight=" + freight_name175(node.freight) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":network_temperature_milli_c=" +
                std::to_string(network.temperature_milli_c) +
                ":expected=ambient_inside_freight_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < network.links.size(); ++s) {
      const Link175& link = network.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::DuplicateLink, "link",
            network.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature175(link))
               .second) {
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::DuplicateLink, "link",
            network.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain175& domain :
           detail::link_domains175(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::ParameterOutOfRange, "link",
            network.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict175(network, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::TopologyConflict, "link",
            network.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::transit_loss_conflict175(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::TransitLossConflict, "link",
            network.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.freight_flow_milli_t_day >
          link.line_capacity_milli_t_day) {
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::CapacityExceeded, "link",
            network.id,
            link.id + ":line_capacity_milli_t_day", i, s,
            "link=" + link.id +
                ":freight_flow_milli_t_day=" +
                std::to_string(link.freight_flow_milli_t_day) +
                ":line_capacity_milli_t_day=" +
                std::to_string(
                    link.line_capacity_milli_t_day)));
      }
      const bool from_missing =
          node_ids.find(link.from_node) == node_ids.end();
      const bool to_missing =
          node_ids.find(link.to_node) == node_ids.end();
      if (from_missing || to_missing) {
        out.push_back(detail::make_diagnostic175(
            DiagnosticKind175::DanglingNode, "link",
            network.id,
            link.id + ":" +
                (from_missing ? "from_node" : "to_node"),
            i, s,
            "link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node +
                ":expected=node_id_in_network"));
      }
    }
    const std::size_t components = component_count175(network);
    if (components > 1) {
      out.push_back(detail::make_diagnostic175(
          DiagnosticKind175::DisconnectedComponent, "network",
          network.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (network.nodes.size() > state.max_nodes_per_network) {
      out.push_back(detail::make_diagnostic175(
          DiagnosticKind175::CapacityExceeded, "network",
          network.id, "nodes", i, network.nodes.size(),
          "nodes=" + std::to_string(network.nodes.size()) +
              ":max_nodes_per_network=" +
              std::to_string(state.max_nodes_per_network)));
    }
    if (network.links.size() >
        state.max_links_per_network) {
      out.push_back(detail::make_diagnostic175(
          DiagnosticKind175::CapacityExceeded, "network",
          network.id, "links", i, network.links.size(),
          "links=" +
              std::to_string(network.links.size()) +
              ":max_links_per_network=" +
              std::to_string(state.max_links_per_network)));
    }
    const std::int64_t total = total_length175(network);
    if (total > state.max_total_length_per_network) {
      out.push_back(detail::make_diagnostic175(
          DiagnosticKind175::CapacityExceeded, "network",
          network.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_network=" +
              std::to_string(state.max_total_length_per_network)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count175(const State175& state) {
  return diagnostics175(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, rail_kind conflict, flow imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason175(
    const State175& state, const std::string& network_id) {
  std::size_t rows = 0;
  for (const Rail175& row : state.networks)
    if (row.id == network_id) ++rows;
  if (rows > 1) return "DuplicateNetworkId";
  for (const Diagnostic175& diagnostic :
       diagnostics175(state)) {
    if (diagnostic.subject != network_id) continue;
    if (diagnostic.kind == DiagnosticKind175::EmptyNetworkName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind175::DuplicateNetworkId)
      continue;
    return diagnostic_kind_name175(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct NetworkEvaluation175 {
  std::string network_id;
  bool known = false;
  bool withheld = true;
  RailKind175 kind = RailKind175::Branch;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t signal_box_count = 0;
  std::size_t station_count = 0;
  std::size_t freight_terminal_count = 0;
  std::size_t depot_count = 0;
  std::int64_t total_net_freight_flow_milli_t_day = 0;
  std::int64_t total_stored_freight_milli_t = 0;
  std::int64_t total_storage_capacity_milli_t = 0;
  std::int64_t storage_fill_permille = 0;
  std::int64_t mean_handling_stage_milli = 0;
  std::int64_t total_handling_need_milli_t_day = 0;
  std::int64_t mean_reefer_need_milli_hours_day = 0;
  std::size_t distinct_node_kind_count = 0;
  std::size_t distinct_link_kind_count = 0;
  std::size_t distinct_train_count = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_link_freight_flow_milli_t_day = 0;
  std::int64_t total_link_line_capacity_milli_t_day = 0;
  std::int64_t mean_signalling_coverage_milli_km = 0;
  std::int64_t mean_signal_count_milli = 0;
  std::int64_t freight_residual_milli_t_day = 0;
  std::int64_t demand_ratio_permille = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t health_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline NetworkEvaluation175 evaluate_rail175(
    const State175& state, const std::string& network_id) {
  NetworkEvaluation175 evaluation;
  evaluation.network_id = network_id;
  const Rail175* network = state.find_network(network_id);
  if (network == nullptr) {
    evaluation.status = detail::err175(
        "EvaluationWithheld",
        "network=" + network_id + ":reason=UnknownNetwork");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = network->kind;
  evaluation.node_count = distinct_nodes175(*network).size();
  evaluation.link_count =
      distinct_links175(*network).size();
  evaluation.component_count = component_count175(*network);
  evaluation.signal_box_count =
      node_kind_count175(*network, NodeKind175::SignalBox);
  evaluation.station_count =
      node_kind_count175(*network, NodeKind175::Station);
  evaluation.freight_terminal_count =
      node_kind_count175(*network, NodeKind175::FreightTerminal);
  evaluation.depot_count =
      node_kind_count175(*network, NodeKind175::Depot);
  for (const Node175* node : distinct_nodes175(*network)) {
    evaluation.total_net_freight_flow_milli_t_day +=
        node->net_freight_flow_milli_t_day;
    evaluation.total_stored_freight_milli_t +=
        node->stored_freight_milli_t;
    evaluation.total_storage_capacity_milli_t +=
        node->storage_capacity_milli_t;
  }
  if (evaluation.total_storage_capacity_milli_t > 0)
    evaluation.storage_fill_permille =
        evaluation.total_stored_freight_milli_t * 1000 /
        evaluation.total_storage_capacity_milli_t;
  evaluation.mean_handling_stage_milli =
      mean_handling_stage175(*network);
  evaluation.total_handling_need_milli_t_day =
      total_handling_need175(*network);
  evaluation.mean_reefer_need_milli_hours_day =
      mean_reefer_need175(*network);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count175(*network);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count175(*network);
  evaluation.distinct_train_count =
      distinct_train_count175(*network);
  evaluation.total_length_milli_km = total_length175(*network);
  evaluation.total_link_freight_flow_milli_t_day =
      total_link_freight_flow175(*network);
  evaluation.total_link_line_capacity_milli_t_day =
      total_link_line_capacity175(*network);
  evaluation.mean_signalling_coverage_milli_km =
      mean_signalling_coverage175(*network);
  evaluation.mean_signal_count_milli =
      mean_signal_count175(*network);
  evaluation.freight_residual_milli_t_day =
      freight_residual175(*network);
  evaluation.demand_ratio_permille =
      demand_ratio_permille175(*network);
  evaluation.connectivity_permille =
      connectivity_permille175(*network);
  evaluation.health_permille = health_permille175(*network);
  const std::string reason =
      detail::withheld_reason175(state, network_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err175(
        "EvaluationWithheld",
        "network=" + network_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct NetworkRow175 {
  std::string network_id;
  std::string name;
  std::string kind;
  std::int64_t corridor_area_milli_m2 = 0;
  std::int64_t firefighting_capacity_milli_kw = 0;
  std::int64_t daily_traffic_demand_milli_t = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t freight_terminal_count = 0;
  std::int64_t mean_handling_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<NetworkRow175> network_rows175(
    const State175& state) {
  const std::vector<Diagnostic175> diagnostics =
      diagnostics175(state);
  std::vector<NetworkRow175> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.networks.size(); ++i) {
    const Rail175& network = state.networks[i];
    NetworkRow175 row;
    row.network_id = network.id;
    row.name = network.name;
    row.kind = rail_kind_name175(network.kind);
    row.corridor_area_milli_m2 = network.corridor_area_milli_m2;
    row.firefighting_capacity_milli_kw = network.firefighting_capacity_milli_kw;
    row.daily_traffic_demand_milli_t =
        network.daily_traffic_demand_milli_t;
    row.node_count = distinct_nodes175(network).size();
    row.link_count = distinct_links175(network).size();
    row.freight_terminal_count =
        node_kind_count175(network, NodeKind175::FreightTerminal);
    row.mean_handling_stage_milli =
        mean_handling_stage175(network);
    row.connectivity_permille =
        connectivity_permille175(network);
    row.demand_ratio_permille =
        demand_ratio_permille175(network);
    row.status = "ok";
    for (const Diagnostic175& diagnostic : diagnostics) {
      if (diagnostic.subject == network.id &&
          diagnostic.index == i &&
          diagnostic.entity != "networks") {
        row.status = diagnostic_kind_name175(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(network.id).second && row.status == "ok")
      row.status = "DuplicateNetworkId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow175 {
  std::string network_id;
  std::string link_id;
  std::string kind;
  std::string train;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 0;
  std::int64_t signalling_coverage_milli_km = 0;
  std::int64_t freight_flow_milli_t_day = 0;
  std::string status;
};

inline std::vector<LinkRow175> link_rows175(
    const State175& state) {
  const std::vector<Diagnostic175> diagnostics =
      diagnostics175(state);
  std::vector<LinkRow175> rows;
  std::set<std::string> seen_networks;
  for (std::size_t i = 0; i < state.networks.size(); ++i) {
    const Rail175& network = state.networks[i];
    const bool duplicate_network =
        !seen_networks.insert(network.id).second;
    for (std::size_t s = 0; s < network.links.size(); ++s) {
      const Link175& link = network.links[s];
      LinkRow175 row;
      row.network_id = network.id;
      row.link_id = link.id;
      row.kind = link_kind_name175(link.kind);
      row.train = train_name175(link.train);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.signalling_coverage_milli_km = link.signalling_coverage_milli_km;
      row.freight_flow_milli_t_day = link.freight_flow_milli_t_day;
      row.status = duplicate_network ? "DuplicateNetworkId"
                                     : "ok";
      if (!duplicate_network) {
        for (const Diagnostic175& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == network.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name175(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow175 {
  std::string network_id;
  std::string node_id;
  std::string kind;
  std::string freight;
  std::int64_t handling_stage_milli = 0;
  std::int64_t schedule_share_milli_permille = 0;
  std::int64_t handling_need_milli_t_day = 0;
  std::int64_t reefer_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow175> node_rows175(
    const State175& state) {
  const std::vector<Diagnostic175> diagnostics =
      diagnostics175(state);
  std::vector<NodeRow175> rows;
  std::set<std::string> seen_networks;
  for (std::size_t i = 0; i < state.networks.size(); ++i) {
    const Rail175& network = state.networks[i];
    const bool duplicate_network =
        !seen_networks.insert(network.id).second;
    for (std::size_t s = 0; s < network.nodes.size(); ++s) {
      const Node175& node = network.nodes[s];
      NodeRow175 row;
      row.network_id = network.id;
      row.node_id = node.id;
      row.kind = node_kind_name175(node.kind);
      row.freight = freight_name175(node.freight);
      row.handling_stage_milli = node.handling_stage_milli;
      row.schedule_share_milli_permille =
          node.schedule_share_milli_permille;
      row.handling_need_milli_t_day =
          node.handling_need_milli_t_day;
      row.reefer_need_milli_hours_day =
          node.reefer_need_milli_hours_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_network ? "DuplicateNetworkId"
                                     : "ok";
      if (!duplicate_network) {
        for (const Diagnostic175& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == network.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name175(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary175 {
  std::size_t network_count = 0;
  std::size_t distinct_network_count = 0;
  std::size_t node_count = 0;     // distinct networks/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct networks (a
  // withheld network still contributes its authored
  // numbers here, as in road167; the per-network
  // evaluation is what withholds).
  std::int64_t total_daily_traffic_demand_milli_t = 0;
  std::int64_t mean_daily_traffic_demand_milli_t = 0;
  std::int64_t total_corridor_area_milli_m2 = 0;
  std::int64_t mean_corridor_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_freight_outbound_milli_t_day = 0;
  std::int64_t total_freight_inbound_milli_t_day = 0;
  std::int64_t total_freight_losses_milli_t_day = 0;
  std::int64_t total_stored_freight_milli_t = 0;
  std::int64_t total_storage_capacity_milli_t = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t freight_terminal_count = 0;
  std::size_t depot_count = 0;
  std::int64_t mean_handling_stage_milli = 0;
  std::int64_t total_handling_need_milli_t_day = 0;
  std::size_t withheld_network_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t network_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary175 summary175(const State175& state) {
  Summary175 summary;
  summary.network_count = state.networks.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t handling_stage_sum = 0;
  std::set<std::string> seen;
  for (const Rail175& network : state.networks) {
    if (!seen.insert(network.id).second) continue;
    ++summary.distinct_network_count;
    summary.node_count += distinct_nodes175(network).size();
    summary.link_count +=
        distinct_links175(network).size();
    summary.total_daily_traffic_demand_milli_t +=
        network.daily_traffic_demand_milli_t;
    summary.total_corridor_area_milli_m2 +=
        network.corridor_area_milli_m2;
    summary.total_length_milli_km += total_length175(network);
    summary.total_freight_outbound_milli_t_day +=
        network.freight_outbound_milli_t_day;
    summary.total_freight_inbound_milli_t_day +=
        network.freight_inbound_milli_t_day;
    summary.total_freight_losses_milli_t_day +=
        network.freight_losses_milli_t_day;
    for (const Node175* node : distinct_nodes175(network)) {
      summary.total_stored_freight_milli_t +=
          node->stored_freight_milli_t;
      summary.total_storage_capacity_milli_t +=
          node->storage_capacity_milli_t;
    }
    temperature_sum += network.temperature_milli_c;
    connectivity_sum += connectivity_permille175(network);
    summary.freight_terminal_count +=
        node_kind_count175(network, NodeKind175::FreightTerminal);
    summary.depot_count +=
        node_kind_count175(network, NodeKind175::Depot);
    summary.total_handling_need_milli_t_day +=
        total_handling_need175(network);
    for (const Node175* node : distinct_nodes175(network))
      if (node->kind == NodeKind175::Depot)
        handling_stage_sum += node->handling_stage_milli;
    if (evaluate_rail175(state, network.id).withheld)
      ++summary.withheld_network_count;
  }
  if (summary.distinct_network_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_network_count);
    summary.mean_daily_traffic_demand_milli_t =
        summary.total_daily_traffic_demand_milli_t / distinct;
    summary.mean_corridor_area_milli_m2 =
        summary.total_corridor_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.depot_count > 0)
    summary.mean_handling_stage_milli =
        handling_stage_sum /
        static_cast<std::int64_t>(summary.depot_count);
  const std::vector<Diagnostic175> diagnostics =
      diagnostics175(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic175& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind175::CapacityExceeded)
      ++summary.capacity_count;
    else if (diagnostic.entity == "link")
      ++summary.link_diag_count;
    else if (diagnostic.entity == "node")
      ++summary.node_diag_count;
    else
      ++summary.network_diag_count;
  }
  summary.status = diagnostics.empty() ? "ok" : "diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Eleven network rows / ten distinct, 60 distinct
// nodes, 50 distinct links, exactly six
// diagnostics: broken_link authors a zero length
// on its trunk_line link (ParameterOutOfRange);
// windowless_metro authors a service-window
// share under the metro window
// (RailKindConflict); imbalanced_branch
// authors freight inbound above freight outbound
// plus freight losses (FreightImbalance);
// dangling_branch authors a running_line link
// into a node that does not
// exist (DanglingNode); disconnected_branch
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_mainline row stands last
// (DuplicateNetworkId). north_mainline,
// coastal_branch, station_metro,
// river_freight_yard and high_speed_network are clean.
// Known total daily traffic demand 380000000
// milli t, mean daily freight demand 38000000,
// total corridor area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct networks; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the service-window share
// into the metro window, rebalances
// freight outbound to freight inbound minus freight losses
// losses, repoints the dangling running_line at
// the station node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten networks, 60 nodes, 51 links,
// total length 219001 milli km, total
// freight outbound 390000000 milli t per day,
// mean connectivity 856 permille.
inline State175 make_demo_state175() {
  State175 state;
  state.capacity = 64;
  state.max_nodes_per_network = 128;
  state.max_links_per_network = 256;
  state.max_total_length_per_network = 100000000;

  // Standard six-node / five-link network:
  // station, fuel_point, platform,
  // freight_terminal, depot (general freight,
  // stored handling stage),
  // depot and turntable nodes; trunk_line,
  // passenger_line, feeder_line (trunk_line outside
  // feeder_line network kinds), connector and
  // running_line links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, RailKind175 kind,
                           std::int64_t network_length,
                           std::int64_t area,
                           std::int64_t firefighting_capacity,
                           std::int64_t demand,
                           std::int64_t capacity,
                           std::int64_t inbound,
                           std::int64_t freight_outbound,
                           std::int64_t freight_losses,
                           std::int64_t service_window,
                           std::int64_t temperature) {
    Rail175 network = make_rail175(
        id, id, kind, network_length, area, firefighting_capacity, demand,
        capacity, inbound, freight_outbound, freight_losses, service_window,
        temperature);
    const bool feeder_line_ok =
        kind == RailKind175::Branch ||
        kind == RailKind175::Metro ||
        kind == RailKind175::FreightYard ||
        kind == RailKind175::DepotLine;
    const bool high_speed = kind == RailKind175::HighSpeed;
    const std::int64_t share = high_speed ? 10000 : 20000;
    const std::int64_t transit_loss = 1000000 * share / 1000000;
    const Train175 main_train =
        high_speed ? Train175::ExpressTrain
             : (kind == RailKind175::Mainline
                    ? Train175::BankingLocomotive
                    : Train175::FreightTrain);
    const Train175 connector_train =
        high_speed ? Train175::ExpressTrain : Train175::BankingLocomotive;
    network.nodes.push_back(make_node175(
        "station_node", "Station", NodeKind175::Station,
        -12000000, 0, network_length, 5000000, 4000000));
    network.nodes.push_back(make_node175(
        "fuel_point_node", "Fuel point", NodeKind175::FuelPoint,
        -4000000, 0, network_length, 6000000, 0));
    network.nodes.push_back(make_node175(
        "platform_node", "Platform",
        NodeKind175::Platform, 0, 0, network_length, 4000000, 0));
    network.nodes.push_back(make_node175(
        "freight_terminal", "Freight terminal", NodeKind175::FreightTerminal, 6000000, 0,
        network_length, 3000000, -2500000));
    network.nodes.push_back(make_node175(
        "depot_node", "Depot", NodeKind175::Depot,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    network.nodes.push_back(make_node175(
        "turntable_node", "Turntable", NodeKind175::Turntable, 10000000,
        0, network_length, 1000000, 0));
    network.links.push_back(make_link175(
        "inbound_main", "Station trunk line", LinkKind175::TrunkLine,
        main_train, "station_node", "fuel_point_node", 12000, 2000,
        70000, network_length, share, 1000000, 2000000, transit_loss));
    network.links.push_back(make_link175(
        "passenger_line", "Passenger line",
        LinkKind175::PassengerLine,
        high_speed ? Train175::ExpressTrain : Train175::Shunter,
        "fuel_point_node", "platform_node", 2000, 2000, 70000, network_length,
        share, 1000000, 2000000, transit_loss));
    network.links.push_back(make_link175(
        "freight_terminal_feed", "Freight terminal feed",
        feeder_line_ok ? LinkKind175::FeederLine : LinkKind175::TrunkLine,
        main_train, "platform_node", "freight_terminal", 5000, 2000,
        70000, network_length, share, 1000000, 2000000, transit_loss));
    network.links.push_back(make_link175(
        "depot_tie", "Depot connector", LinkKind175::Connector,
        connector_train, "fuel_point_node", "depot_node", 3000, 2000,
        70000, network_length, share, 1000000, 2000000, transit_loss));
    network.links.push_back(make_link175(
        "turntable_running_line", "Turntable running line", LinkKind175::RunningLine,
        high_speed ? Train175::ExpressTrain
             : (kind == RailKind175::Mainline
                    ? Train175::PassengerTrain
                    : Train175::FreightTrain),
        "freight_terminal", "turntable_node", 1000, 2000, 70000, network_length,
        share, 1000000, 2000000, transit_loss));
    return network;
  };

  Rail175 north = standard(
      "north_mainline", RailKind175::Mainline, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Rail175 city = standard(
      "coastal_branch", RailKind175::Branch, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Rail175 campus = standard(
      "station_metro", RailKind175::Metro, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Rail175 village = standard(
      "river_freight_yard", RailKind175::FreightYard, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Rail175 high_speed_network = standard(
      "high_speed_network", RailKind175::HighSpeed, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Rail175 broken = standard(
      "broken_link", RailKind175::Branch, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Rail175 windowless = standard(
      "windowless_metro", RailKind175::Metro, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Rail175 imbalanced = standard(
      "imbalanced_branch", RailKind175::Branch,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Rail175 dangling = standard(
      "dangling_branch", RailKind175::Branch,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link175(
      "ghost_running_line", "Ghost running line", LinkKind175::RunningLine,
      Train175::FreightTrain, "fuel_point_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Rail175 split = standard(
      "disconnected_branch", RailKind175::Branch,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: station/fuel_point/platform and
  // freight_terminal/depot/turntable (the
  // dangling network carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "freight_terminal";
  split.links[2].to_node = "depot_node";
  split.links[3].from_node = "depot_node";
  split.links[3].to_node = "turntable_node";

  state.networks.push_back(north);
  state.networks.push_back(city);
  state.networks.push_back(campus);
  state.networks.push_back(village);
  state.networks.push_back(high_speed_network);
  state.networks.push_back(broken);
  state.networks.push_back(windowless);
  state.networks.push_back(imbalanced);
  state.networks.push_back(dangling);
  state.networks.push_back(split);
  state.networks.push_back(north);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte175(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text175(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte175(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text175(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte175(static_cast<unsigned char>(c)))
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
    if (safe_byte175(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines175(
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
inline std::vector<std::string> split_fields175(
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
inline bool field_value175(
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
inline bool parse_u64_175(const std::string& text,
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
inline bool parse_i64_175(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_175(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag175(const std::string& text, bool* out) {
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
inline std::string malformed175(const std::string& where) {
  return err175("Malformed", where);
}
inline bool rail_kind_from175(const std::string& name,
                             RailKind175* out) {
  const RailKind175 all[] = {
      RailKind175::Mainline,   RailKind175::Branch,
      RailKind175::Metro, RailKind175::FreightYard,
      RailKind175::IndustrialSpur,     RailKind175::HighSpeed,
      RailKind175::DepotLine,    RailKind175::MountainLine};
  for (RailKind175 value : all)
    if (name == rail_kind_name175(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from175(const std::string& name,
                              NodeKind175* out) {
  const NodeKind175 all[] = {
      NodeKind175::SignalBox,    NodeKind175::Turntable,
      NodeKind175::Platform,      NodeKind175::Siding,
      NodeKind175::FuelPoint, NodeKind175::Station,
      NodeKind175::FreightTerminal,      NodeKind175::Depot};
  for (NodeKind175 value : all)
    if (name == node_kind_name175(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from175(const std::string& name,
                                 LinkKind175* out) {
  const LinkKind175 all[] = {
      LinkKind175::TrunkLine, LinkKind175::FeederLine,
      LinkKind175::Connector, LinkKind175::PassengerLine,
      LinkKind175::FuelLine,   LinkKind175::RunningLine};
  for (LinkKind175 value : all)
    if (name == link_kind_name175(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool train_from175(const std::string& name,
                            Train175* out) {
  const Train175 all[] = {
      Train175::FreightTrain, Train175::Shunter,
      Train175::BankingLocomotive,  Train175::PassengerTrain,
      Train175::ExpressTrain,    Train175::WorksTrain};
  for (Train175 value : all)
    if (name == train_name175(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool freight_from175(const std::string& name,
                         Freight175* out) {
  const Freight175 all[] = {
      Freight175::Empty,   Freight175::General,
      Freight175::HighValue,     Freight175::Perishable,
      Freight175::Frozen,  Freight175::HazmatFreight,
      Freight175::BulkLiquid, Freight175::Oversize};
  for (Freight175 value : all)
    if (name == freight_name175(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link175(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed175(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_175(link.substr(prefix.size()), &parsed)) {
    *error = malformed175(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed175(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize175(const State175& state) {
  std::string out = "weftforge-rail175 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_nodes_per_network=" +
         std::to_string(state.max_nodes_per_network);
  out += " max_links_per_network=" +
         std::to_string(state.max_links_per_network);
  out += " max_total_length_per_network=" +
         std::to_string(state.max_total_length_per_network);
  out += "\n";
  out += "networks count=" +
         std::to_string(state.networks.size()) + "\n";
  for (const Rail175& network : state.networks) {
    out += "network id=" + network.id;
    out += " name=" + detail::encode_text175(network.name);
    out += " rail_kind=";
    out += rail_kind_name175(network.kind);
    out += " network_length_milli_km=" +
           std::to_string(network.network_length_milli_km);
    out += " corridor_area_milli_m2=" +
           std::to_string(network.corridor_area_milli_m2);
    out += " firefighting_capacity_milli_kw=" +
           std::to_string(network.firefighting_capacity_milli_kw);
    out += " daily_traffic_demand_milli_t=" +
           std::to_string(network.daily_traffic_demand_milli_t);
    out += " daily_line_capacity_milli_t=" +
           std::to_string(
               network.daily_line_capacity_milli_t);
    out += " freight_inbound_milli_t_day=" +
           std::to_string(network.freight_inbound_milli_t_day);
    out += " freight_outbound_milli_t_day=" +
           std::to_string(network.freight_outbound_milli_t_day);
    out += " freight_losses_milli_t_day=" +
           std::to_string(network.freight_losses_milli_t_day);
    out += " service_window_share_milli_permille=" +
           std::to_string(network.service_window_share_milli_permille);
    out += " temperature_milli_c=" +
           std::to_string(network.temperature_milli_c);
    out += " nodes=" + std::to_string(network.nodes.size());
    out += " links=" +
           std::to_string(network.links.size());
    out += "\n";
    for (const Node175& node : network.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text175(node.name);
      out += " kind=";
      out += node_kind_name175(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " schedule_share_milli_permille=" +
             std::to_string(node.schedule_share_milli_permille);
      out += " line_capacity_milli_t_day=" +
             std::to_string(node.line_capacity_milli_t_day);
      out += " net_freight_flow_milli_t_day=" +
             std::to_string(node.net_freight_flow_milli_t_day);
      out += " stored_freight_milli_t=" +
             std::to_string(node.stored_freight_milli_t);
      out += " storage_capacity_milli_t=" +
             std::to_string(node.storage_capacity_milli_t);
      out += " freight=";
      out += freight_name175(node.freight);
      out += " handling_stage_milli=" +
             std::to_string(node.handling_stage_milli);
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
    for (const Link175& link : network.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text175(link.name);
      out += " kind=";
      out += link_kind_name175(link.kind);
      out += " train=";
      out += train_name175(link.train);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " signal_count_milli=" +
             std::to_string(link.signal_count_milli);
      out += " formation_section_milli_m2=" +
             std::to_string(link.formation_section_milli_m2);
      out += " signalling_coverage_milli_km=" +
             std::to_string(link.signalling_coverage_milli_km);
      out += " loss_share_milli_permille=" +
             std::to_string(link.loss_share_milli_permille);
      out += " freight_flow_milli_t_day=" +
             std::to_string(link.freight_flow_milli_t_day);
      out += " line_capacity_milli_t_day=" +
             std::to_string(link.line_capacity_milli_t_day);
      out += " transit_loss_milli_t_day=" +
             std::to_string(link.transit_loss_milli_t_day);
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
inline std::string deserialize175(const std::string& text,
                                  State175* target) {
  if (target == nullptr)
    return detail::err175("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines175(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-rail175 1")
    return detail::malformed175("header");
  State175 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields175(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value175(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value175(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value175(fields, 3,
                                "max_nodes_per_network",
                                &max_nodes) ||
        !detail::field_value175(fields, 4,
                                "max_links_per_network",
                                &max_links) ||
        !detail::field_value175(
            fields, 5, "max_total_length_per_network",
            &max_length))
      return detail::malformed175("settings");
    bool authored_only = false;
    if (!detail::parse_flag175(authored, &authored_only))
      return detail::malformed175("settings_authored_only");
    if (!authored_only)
      return detail::err175("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_175(capacity, &parsed) ||
        parsed > kMaxNetworks175)
      return detail::malformed175("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_175(max_nodes, &parsed) ||
        parsed > kMaxNodesPerRail175)
      return detail::malformed175("settings_max_nodes");
    candidate.max_nodes_per_network =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_175(max_links, &parsed) ||
        parsed > kMaxLinksPerRail175)
      return detail::malformed175("settings_max_links");
    candidate.max_links_per_network =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_175(
            max_length, &candidate.max_total_length_per_network))
      return detail::malformed175("settings_max_length");
  }
  std::size_t network_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link175(next(), "networks",
                                     kMaxNetworks175,
                                     &network_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < network_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields175(next());
    if (fields.size() != 16 || fields[0] != "network")
      return detail::malformed175("network_shape");
    Rail175 network;
    std::string value;
    if (!detail::field_value175(fields, 1, "id", &network.id))
      return detail::malformed175("network_id_field");
    if (!detail::field_value175(fields, 2, "name", &value) ||
        !detail::decode_text175(value, &network.name))
      return detail::malformed175("network_name_escape");
    if (!detail::field_value175(fields, 3, "rail_kind",
                                &value) ||
        !detail::rail_kind_from175(value, &network.kind))
      return detail::malformed175("rail_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value175(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_175(value, out);
    };
    if (!number(4, "network_length_milli_km",
                &network.network_length_milli_km))
      return detail::malformed175("network_network_length");
    if (!number(5, "corridor_area_milli_m2",
                &network.corridor_area_milli_m2))
      return detail::malformed175("network_site_area");
    if (!number(6, "firefighting_capacity_milli_kw",
                &network.firefighting_capacity_milli_kw))
      return detail::malformed175("network_annual_firefighting_capacity");
    if (!number(7, "daily_traffic_demand_milli_t",
                &network.daily_traffic_demand_milli_t))
      return detail::malformed175("network_daily_traffic_demand");
    if (!number(8, "daily_line_capacity_milli_t",
                &network.daily_line_capacity_milli_t))
      return detail::malformed175("network_daily_line_capacity");
    if (!number(9, "freight_inbound_milli_t_day",
                &network.freight_inbound_milli_t_day))
      return detail::malformed175("network_freight_inbound");
    if (!number(10, "freight_outbound_milli_t_day",
                &network.freight_outbound_milli_t_day))
      return detail::malformed175("network_freight_outbound");
    if (!number(11, "freight_losses_milli_t_day",
                &network.freight_losses_milli_t_day))
      return detail::malformed175("network_freight_losses");
    if (!number(12, "service_window_share_milli_permille",
                &network.service_window_share_milli_permille))
      return detail::malformed175("network_service_window_share");
    if (!number(13, "temperature_milli_c",
                &network.temperature_milli_c))
      return detail::malformed175("network_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value175(fields, 14, "nodes", &value) ||
        !detail::parse_u64_175(value, &node_count) ||
        node_count > kMaxNodesPerRail175)
      return detail::malformed175("network_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value175(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_175(value, &link_count) ||
        link_count > kMaxLinksPerRail175)
      return detail::malformed175("network_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields175(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed175("node_shape");
      Node175 node;
      if (!detail::field_value175(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed175("node_id_field");
      if (!detail::field_value175(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text175(value, &node.name))
        return detail::malformed175("node_name_escape");
      if (!detail::field_value175(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from175(value, &node.kind))
        return detail::malformed175("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value175(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_175(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed175("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed175("node_y");
      if (!node_number(6, "schedule_share_milli_permille",
                       &node.schedule_share_milli_permille))
        return detail::malformed175("node_schedule_share");
      if (!node_number(7, "line_capacity_milli_t_day",
                       &node.line_capacity_milli_t_day))
        return detail::malformed175("node_flow_capacity");
      if (!node_number(8, "net_freight_flow_milli_t_day",
                       &node.net_freight_flow_milli_t_day))
        return detail::malformed175("node_net_flow");
      if (!node_number(9, "stored_freight_milli_t",
                       &node.stored_freight_milli_t))
        return detail::malformed175("node_stored_freight");
      if (!node_number(10, "storage_capacity_milli_t",
                       &node.storage_capacity_milli_t))
        return detail::malformed175("node_storage_capacity");
      if (!detail::field_value175(node_fields, 11, "freight",
                                  &value) ||
          !detail::freight_from175(value, &node.freight))
        return detail::malformed175("node_freight");
      if (!node_number(12, "handling_stage_milli",
                       &node.handling_stage_milli))
        return detail::malformed175("node_handling_stage");
      if (!node_number(13, "handling_need_milli_t_day",
                       &node.handling_need_milli_t_day))
        return detail::malformed175("node_handling_need");
      if (!node_number(14, "reefer_need_milli_hours_day",
                       &node.reefer_need_milli_hours_day))
        return detail::malformed175("node_reefer_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed175("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed175("node_temp_max");
      network.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields175(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed175("link_shape");
      Link175 link;
      if (!detail::field_value175(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed175("link_id_field");
      if (!detail::field_value175(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text175(value, &link.name))
        return detail::malformed175("link_name_escape");
      if (!detail::field_value175(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from175(value, &link.kind))
        return detail::malformed175("link_kind");
      if (!detail::field_value175(link_fields, 4, "train",
                                  &value) ||
          !detail::train_from175(value, &link.train))
        return detail::malformed175("link_train");
      if (!detail::field_value175(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed175("link_from_node_field");
      if (!detail::field_value175(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed175("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value175(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_175(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed175("link_length");
      if (!link_number(8, "signal_count_milli",
                          &link.signal_count_milli))
        return detail::malformed175("link_signal_count");
      if (!link_number(9, "formation_section_milli_m2",
                          &link.formation_section_milli_m2))
        return detail::malformed175("link_section");
      if (!link_number(10, "signalling_coverage_milli_km",
                          &link.signalling_coverage_milli_km))
        return detail::malformed175("link_pressure_rating");
      if (!link_number(11, "loss_share_milli_permille",
                          &link.loss_share_milli_permille))
        return detail::malformed175("link_transit_loss_share");
      if (!link_number(12, "freight_flow_milli_t_day",
                          &link.freight_flow_milli_t_day))
        return detail::malformed175("link_flow");
      if (!link_number(13, "line_capacity_milli_t_day",
                          &link.line_capacity_milli_t_day))
        return detail::malformed175("link_flow_capacity");
      if (!link_number(14, "transit_loss_milli_t_day",
                          &link.transit_loss_milli_t_day))
        return detail::malformed175("link_transit_loss");
      network.links.push_back(link);
    }
    candidate.networks.push_back(network);
  }
  if (next() != "end") return detail::malformed175("missing_end");
  if (at != links.size()) return detail::malformed175("trailing");
  const std::string error = validate_state175(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity175(
    const Diagnostic175& diagnostic) {
  return std::string(diagnostic_kind_name175(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit175(State175* state,
                             State175 candidate) {
  const std::string error = validate_state175(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic175& diagnostic : diagnostics175(*state))
    ++before[diagnostic_identity175(diagnostic)];
  for (const Diagnostic175& diagnostic :
       diagnostics175(candidate)) {
    const std::string identity =
        diagnostic_identity175(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err175("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Rail175* mutable_rail175(State175* state,
                                      const std::string& id) {
  for (Rail175& network : state->networks)
    if (network.id == id) return &network;
  return nullptr;
}
inline Node175* mutable_node175(Rail175* network,
                                const std::string& node_id) {
  for (Node175& node : network->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link175* mutable_link175(
    Rail175* network, const std::string& link_id) {
  for (Link175& link : network->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string network_unknown175(const std::string& id) {
  return err175("NetworkUnknown", "network=" + id);
}
inline std::string node_unknown175(const std::string& id,
                                   const std::string& node_id) {
  return err175("NodeUnknown",
                "network=" + id + ":node=" + node_id);
}
inline std::string link_unknown175(
    const std::string& id, const std::string& link_id) {
  return err175("LinkUnknown",
                "network=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_rail175(State175* state,
                                  const Rail175& network) {
  if (state == nullptr)
    return detail::err175("NullTarget", "add_network");
  State175 candidate = *state;
  candidate.networks.push_back(network);
  return detail::commit175(state, std::move(candidate));
}

inline std::string remove_rail175(State175* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err175("NullTarget", "remove_network");
  if (state->find_network(id) == nullptr)
    return detail::network_unknown175(id);
  State175 candidate = *state;
  candidate.networks.erase(
      std::remove_if(candidate.networks.begin(),
                     candidate.networks.end(),
                     [&id](const Rail175& network) {
                       return network.id == id;
                     }),
      candidate.networks.end());
  return detail::commit175(state, std::move(candidate));
}

inline std::string rename_network_id175(
    State175* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err175("NullTarget", "rename_network_id");
  if (state->find_network(id) == nullptr)
    return detail::network_unknown175(id);
  State175 candidate = *state;
  detail::mutable_rail175(&candidate, id)->id = new_id;
  return detail::commit175(state, std::move(candidate));
}

inline std::string set_network_name175(State175* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err175("NullTarget", "set_network_name");
  if (state->find_network(id) == nullptr)
    return detail::network_unknown175(id);
  State175 candidate = *state;
  detail::mutable_rail175(&candidate, id)->name = name;
  return detail::commit175(state, std::move(candidate));
}

// Network kind and every network parameter atomically,
// so no intermediate RailKindConflict or
// FreightImbalance is created.
inline std::string set_network_params175(
    State175* state, const std::string& id, RailKind175 kind,
    std::int64_t network_length_milli_km,
    std::int64_t corridor_area_milli_m2,
    std::int64_t firefighting_capacity_milli_kw,
    std::int64_t daily_traffic_demand_milli_t,
    std::int64_t daily_line_capacity_milli_t,
    std::int64_t freight_inbound_milli_t_day,
    std::int64_t freight_outbound_milli_t_day,
    std::int64_t freight_losses_milli_t_day,
    std::int64_t service_window_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err175("NullTarget", "set_network_params");
  if (state->find_network(id) == nullptr)
    return detail::network_unknown175(id);
  State175 candidate = *state;
  Rail175* network = detail::mutable_rail175(&candidate, id);
  network->kind = kind;
  network->network_length_milli_km = network_length_milli_km;
  network->corridor_area_milli_m2 = corridor_area_milli_m2;
  network->firefighting_capacity_milli_kw = firefighting_capacity_milli_kw;
  network->daily_traffic_demand_milli_t =
      daily_traffic_demand_milli_t;
  network->daily_line_capacity_milli_t =
      daily_line_capacity_milli_t;
  network->freight_inbound_milli_t_day = freight_inbound_milli_t_day;
  network->freight_outbound_milli_t_day = freight_outbound_milli_t_day;
  network->freight_losses_milli_t_day =
      freight_losses_milli_t_day;
  network->service_window_share_milli_permille =
      service_window_share_milli_permille;
  network->temperature_milli_c = temperature_milli_c;
  return detail::commit175(state, std::move(candidate));
}

inline std::string add_node175(State175* state,
                               const std::string& network_id,
                               const Node175& node) {
  if (state == nullptr)
    return detail::err175("NullTarget", "add_node");
  if (state->find_network(network_id) == nullptr)
    return detail::network_unknown175(network_id);
  State175 candidate = *state;
  detail::mutable_rail175(&candidate, network_id)
      ->nodes.push_back(node);
  return detail::commit175(state, std::move(candidate));
}

inline std::string remove_node175(State175* state,
                                  const std::string& network_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err175("NullTarget", "remove_node");
  const Rail175* network = state->find_network(network_id);
  if (network == nullptr)
    return detail::network_unknown175(network_id);
  if (network->find_node(node_id) == nullptr)
    return detail::node_unknown175(network_id, node_id);
  State175 candidate = *state;
  Rail175* target =
      detail::mutable_rail175(&candidate, network_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node175& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit175(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same network, in the
// same candidate.
inline std::string rename_node_id175(
    State175* state, const std::string& network_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err175("NullTarget", "rename_node_id");
  const Rail175* network = state->find_network(network_id);
  if (network == nullptr)
    return detail::network_unknown175(network_id);
  if (network->find_node(node_id) == nullptr)
    return detail::node_unknown175(network_id, node_id);
  State175 candidate = *state;
  Rail175* target =
      detail::mutable_rail175(&candidate, network_id);
  detail::mutable_node175(target, node_id)->id = new_id;
  for (Link175& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit175(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node175(State175* state,
                               const std::string& network_id,
                               const Node175& node) {
  if (state == nullptr)
    return detail::err175("NullTarget", "set_node");
  const Rail175* network = state->find_network(network_id);
  if (network == nullptr)
    return detail::network_unknown175(network_id);
  if (network->find_node(node.id) == nullptr)
    return detail::node_unknown175(network_id, node.id);
  State175 candidate = *state;
  *detail::mutable_node175(
      detail::mutable_rail175(&candidate, network_id),
      node.id) = node;
  return detail::commit175(state, std::move(candidate));
}

inline std::string add_link175(State175* state,
                                  const std::string& network_id,
                                  const Link175& link) {
  if (state == nullptr)
    return detail::err175("NullTarget", "add_link");
  if (state->find_network(network_id) == nullptr)
    return detail::network_unknown175(network_id);
  State175 candidate = *state;
  detail::mutable_rail175(&candidate, network_id)
      ->links.push_back(link);
  return detail::commit175(state, std::move(candidate));
}

inline std::string remove_link175(
    State175* state, const std::string& network_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err175("NullTarget", "remove_link");
  const Rail175* network = state->find_network(network_id);
  if (network == nullptr)
    return detail::network_unknown175(network_id);
  if (network->find_link(link_id) == nullptr)
    return detail::link_unknown175(network_id, link_id);
  State175 candidate = *state;
  Rail175* target =
      detail::mutable_rail175(&candidate, network_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link175& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit175(state, std::move(candidate));
}

inline std::string rename_link_id175(
    State175* state, const std::string& network_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err175("NullTarget", "rename_link_id");
  const Rail175* network = state->find_network(network_id);
  if (network == nullptr)
    return detail::network_unknown175(network_id);
  if (network->find_link(link_id) == nullptr)
    return detail::link_unknown175(network_id, link_id);
  State175 candidate = *state;
  detail::mutable_link175(
      detail::mutable_rail175(&candidate, network_id),
      link_id)
      ->id = new_id;
  return detail::commit175(state, std::move(candidate));
}

// Kind, train, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or TransitLossConflict is
// created.
inline std::string set_link175(State175* state,
                                  const std::string& network_id,
                                  const Link175& link) {
  if (state == nullptr)
    return detail::err175("NullTarget", "set_link");
  const Rail175* network = state->find_network(network_id);
  if (network == nullptr)
    return detail::network_unknown175(network_id);
  if (network->find_link(link.id) == nullptr)
    return detail::link_unknown175(network_id, link.id);
  State175 candidate = *state;
  *detail::mutable_link175(
      detail::mutable_rail175(&candidate, network_id),
      link.id) = link;
  return detail::commit175(state, std::move(candidate));
}

inline std::string swap_link175(State175* state,
                                   const std::string& network_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err175("NullTarget", "swap_link");
  const Rail175* network = state->find_network(network_id);
  if (network == nullptr)
    return detail::network_unknown175(network_id);
  if (network->find_link(first_id) == nullptr)
    return detail::link_unknown175(network_id, first_id);
  if (network->find_link(second_id) == nullptr)
    return detail::link_unknown175(network_id, second_id);
  State175 candidate = *state;
  Rail175* target =
      detail::mutable_rail175(&candidate, network_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit175(state, std::move(candidate));
}

inline std::string set_capacity175(State175* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err175("NullTarget", "set_capacity");
  State175 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit175(state, std::move(candidate));
}

inline std::string set_limits175(
    State175* state, std::size_t max_nodes_per_network,
    std::size_t max_links_per_network,
    std::int64_t max_total_length_per_network) {
  if (state == nullptr)
    return detail::err175("NullTarget", "set_limits");
  State175 candidate = *state;
  candidate.max_nodes_per_network = max_nodes_per_network;
  candidate.max_links_per_network = max_links_per_network;
  candidate.max_total_length_per_network =
      max_total_length_per_network;
  return detail::commit175(state, std::move(candidate));
}

inline std::string load_demo175(State175* state) {
  if (state == nullptr)
    return detail::err175("NullTarget", "load_demo");
  State175 candidate = make_demo_state175();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear175(State175* state) {
  if (state == nullptr)
    return detail::err175("NullTarget", "clear");
  State175 candidate = *state;
  candidate.networks.clear();
  return detail::commit175(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a rail_kind clamp unbalancing flow, a
// link clamp breaking loss time, a connector
// landing on a turntable) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* network_field175(
    Rail175* network, const std::string& field) {
  if (field == "network_length_milli_km")
    return &network->network_length_milli_km;
  if (field == "corridor_area_milli_m2")
    return &network->corridor_area_milli_m2;
  if (field == "firefighting_capacity_milli_kw")
    return &network->firefighting_capacity_milli_kw;
  if (field == "daily_traffic_demand_milli_t")
    return &network->daily_traffic_demand_milli_t;
  if (field == "daily_line_capacity_milli_t")
    return &network->daily_line_capacity_milli_t;
  if (field == "freight_inbound_milli_t_day")
    return &network->freight_inbound_milli_t_day;
  if (field == "freight_outbound_milli_t_day")
    return &network->freight_outbound_milli_t_day;
  if (field == "freight_losses_milli_t_day")
    return &network->freight_losses_milli_t_day;
  if (field == "service_window_share_milli_permille")
    return &network->service_window_share_milli_permille;
  if (field == "temperature_milli_c")
    return &network->temperature_milli_c;
  return nullptr;
}
inline std::int64_t* node_field175(Node175* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "schedule_share_milli_permille")
    return &node->schedule_share_milli_permille;
  if (field == "line_capacity_milli_t_day")
    return &node->line_capacity_milli_t_day;
  if (field == "net_freight_flow_milli_t_day")
    return &node->net_freight_flow_milli_t_day;
  if (field == "stored_freight_milli_t")
    return &node->stored_freight_milli_t;
  if (field == "storage_capacity_milli_t")
    return &node->storage_capacity_milli_t;
  if (field == "handling_stage_milli")
    return &node->handling_stage_milli;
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
inline std::int64_t* link_field175(
    Link175* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "signal_count_milli")
    return &link->signal_count_milli;
  if (field == "formation_section_milli_m2") return &link->formation_section_milli_m2;
  if (field == "signalling_coverage_milli_km")
    return &link->signalling_coverage_milli_km;
  if (field == "loss_share_milli_permille")
    return &link->loss_share_milli_permille;
  if (field == "freight_flow_milli_t_day")
    return &link->freight_flow_milli_t_day;
  if (field == "line_capacity_milli_t_day")
    return &link->line_capacity_milli_t_day;
  if (field == "transit_loss_milli_t_day")
    return &link->transit_loss_milli_t_day;
  return nullptr;
}
// Rebalance authored freight exactly: freight outbound
// use takes freight inbound minus freight losses;
// freight losses above freight inbound are trimmed to
// freight inbound with zero freight outbound.
inline void rebalance_freight175(Rail175* network) {
  network->freight_inbound_milli_t_day = clamp175(
      network->freight_inbound_milli_t_day, 0,
      kMaxFreightMilliTDay175);
  network->freight_losses_milli_t_day = clamp175(
      network->freight_losses_milli_t_day, 0,
      kMaxFreightMilliTDay175);
  if (network->freight_losses_milli_t_day >
      network->freight_inbound_milli_t_day)
    network->freight_losses_milli_t_day =
        network->freight_inbound_milli_t_day;
  network->freight_outbound_milli_t_day =
      network->freight_inbound_milli_t_day -
      network->freight_losses_milli_t_day;
}
// Clamp the rail_kind-window fields into the
// window, rebalance freight, raise daily capacity
// to the authored daily demand and raise link
// signalling coverages to a raised network
// length,
// so a network heal creates no RailKindConflict,
// FreightImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_rail175(Rail175* network) {
  const RailKindRange175 range =
      rail_kind_range175(network->kind);
  network->corridor_area_milli_m2 = clamp175(
      network->corridor_area_milli_m2, range.area_lo,
      range.area_hi);
  network->firefighting_capacity_milli_kw = clamp175(
      network->firefighting_capacity_milli_kw, range.firefighting_capacity_lo,
      range.firefighting_capacity_hi);
  network->service_window_share_milli_permille = clamp175(
      network->service_window_share_milli_permille, range.service_window_lo,
      range.service_window_hi);
  network->network_length_milli_km = clamp175(
      network->network_length_milli_km, range.length_lo,
      range.length_hi);
  network->temperature_milli_c = clamp175(
      network->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_freight175(network);
  if (network->daily_traffic_demand_milli_t >
      network->daily_line_capacity_milli_t) {
    network->daily_line_capacity_milli_t =
        std::min<std::int64_t>(
            kMaxDailyTrafficMilliT175,
            network->daily_traffic_demand_milli_t);
    if (network->daily_traffic_demand_milli_t >
        network->daily_line_capacity_milli_t)
      network->daily_traffic_demand_milli_t =
          network->daily_line_capacity_milli_t;
  }
  for (Link175& link : network->links)
    if (link.signalling_coverage_milli_km >= 0 &&
        link.signalling_coverage_milli_km <
            network->network_length_milli_km)
      link.signalling_coverage_milli_km =
          network->network_length_milli_km;
  // Widen freight temperature windows to the
  // settled ambient temperature so a network heal
  // creates no TemperatureConflict.
  for (Node175& node : network->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if (node.kind == NodeKind175::Depot &&
        node.freight != Freight175::Empty) {
      if (network->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = network->temperature_milli_c;
      if (network->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = network->temperature_milli_c;
    }
  }
}
// Settle a node net freight flow / depot / freight
// state: clamp domains, net freight flow sign matches
// the kind, net freight flow within route capacity,
// stored freight only on a depot node and
// never above depot capacity, freight definition
// matches the kind, schedule_share settled out
// of dwell and overstock, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// DwellRisk, OverstockRisk or
// TemperatureConflict.
inline void settle_node175(
    Node175* node,
    RailKind175 rail_kind =
        RailKind175::Branch) {
  node->x_milli_m = clamp175(node->x_milli_m,
                            -kMaxCoordinateMilliM175,
                            kMaxCoordinateMilliM175);
  node->y_milli_m = clamp175(node->y_milli_m,
                            -kMaxCoordinateMilliM175,
                            kMaxCoordinateMilliM175);
  node->schedule_share_milli_permille = clamp175(
      node->schedule_share_milli_permille,
      kMinScheduleShareMilliPermille175,
      kMaxScheduleShareMilliPermille175);
  node->line_capacity_milli_t_day = clamp175(
      node->line_capacity_milli_t_day, 0,
      kMaxNodeLineCapacityMilliTDay175);
  node->net_freight_flow_milli_t_day = clamp175(
      node->net_freight_flow_milli_t_day, -kMaxNetFreightFlowMilliTDay175,
      kMaxNetFreightFlowMilliTDay175);
  node->stored_freight_milli_t = clamp175(
      node->stored_freight_milli_t, 0,
      kMaxStoredFreightMilliT175);
  node->storage_capacity_milli_t = clamp175(
      node->storage_capacity_milli_t, 0,
      kMaxStoredFreightMilliT175);
  if (node->kind == NodeKind175::Station &&
      node->net_freight_flow_milli_t_day < 0)
    node->net_freight_flow_milli_t_day = 0;
  if (node->kind == NodeKind175::FreightTerminal &&
      node->net_freight_flow_milli_t_day > 0)
    node->net_freight_flow_milli_t_day = 0;
  if (node->kind != NodeKind175::Station &&
      node->kind != NodeKind175::FreightTerminal &&
      node->kind != NodeKind175::Depot)
    node->net_freight_flow_milli_t_day = 0;
  node->net_freight_flow_milli_t_day = clamp175(
      node->net_freight_flow_milli_t_day, -node->line_capacity_milli_t_day,
      node->line_capacity_milli_t_day);
  if (node->kind != NodeKind175::Depot) {
    node->stored_freight_milli_t = 0;
    node->storage_capacity_milli_t = 0;
  } else {
    if (node->storage_capacity_milli_t <
        node->stored_freight_milli_t)
      node->storage_capacity_milli_t =
          node->stored_freight_milli_t;
    if (node->net_freight_flow_milli_t_day != 0 &&
        node->storage_capacity_milli_t == 0)
      node->storage_capacity_milli_t =
          node->net_freight_flow_milli_t_day > 0
              ? node->net_freight_flow_milli_t_day
              : -node->net_freight_flow_milli_t_day;
  }
  node->handling_stage_milli = clamp175(
      node->handling_stage_milli, 0, kMaxHandlingStageMilli175);
  node->handling_need_milli_t_day = clamp175(
      node->handling_need_milli_t_day, 0,
      kMaxHandlingNeedMilliTDay175);
  node->reefer_need_milli_hours_day = clamp175(
      node->reefer_need_milli_hours_day, 0,
      kMaxReeferNeedMilliHoursDay175);
  node->temp_min_milli_c = clamp175(
      node->temp_min_milli_c, kMinTemperatureMilliC175,
      kMaxTemperatureMilliC175);
  node->temp_max_milli_c = clamp175(
      node->temp_max_milli_c, kMinTemperatureMilliC175,
      kMaxTemperatureMilliC175);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind175::Depot) {
    if (node->freight == Freight175::Empty)
      node->freight = Freight175::General;
    if (node->handling_stage_milli < 1000)
      node->handling_stage_milli = 3000;
    if (node->handling_need_milli_t_day <= 0)
      node->handling_need_milli_t_day = 5000;
    if (node->reefer_need_milli_hours_day <= 0)
      node->reefer_need_milli_hours_day = 8000;
    const std::int64_t dwell_floor =
        node->handling_need_milli_t_day *
        kDwellPerHandlingNeed175;
    if (node->schedule_share_milli_permille < dwell_floor)
      node->schedule_share_milli_permille = dwell_floor;
    if (node->freight != Freight175::HighValue &&
        rail_kind != RailKind175::HighSpeed &&
        node->storage_capacity_milli_t > 0 &&
        node->stored_freight_milli_t * 1000 >
            kOverstockStoragePermille175 *
                node->storage_capacity_milli_t)
      node->stored_freight_milli_t =
          kOverstockStoragePermille175 *
              node->storage_capacity_milli_t / 1000;
  } else {
    node->freight = Freight175::Empty;
    node->handling_stage_milli = 0;
    node->handling_need_milli_t_day = 0;
    node->reefer_need_milli_hours_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// turntable), excluding the given id; "" when none.
inline std::string anchor_node175(const Rail175& network,
                                  const std::string& exclude) {
  for (const Node175* node : distinct_nodes175(network))
    if (node->id != exclude &&
        node->kind != NodeKind175::Turntable)
      return node->id;
  return "";
}
inline std::string unique_link_id175(
    const Rail175& network, const std::string& base) {
  if (network.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (network.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id175(
    const Rail175& network, const std::string& base) {
  if (network.find_node(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (network.find_node(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / train / rail_kind contradictions
// and settle transit_loss on flow times transit_loss
// share, so a
// link heal creates no TopologyConflict,
// TransitLossConflict or CapacityExceeded.
inline void settle_link175(Rail175* network, Link175* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node175(*network, link->from_node);
    if (target.empty()) {
      for (const Node175* node : distinct_nodes175(*network))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id175(*network, "heal_meter");
      network->nodes.push_back(make_node175(
          target, "Heal turntable", NodeKind175::Turntable, 0, 0,
          network->network_length_milli_km, 1000000, 0));
    } else {
      Node175* node = mutable_node175(network, target);
      if (node != nullptr && node->kind == NodeKind175::Turntable &&
          node_degree175(*network, target) >= 1) {
        node->kind = NodeKind175::SignalBox;
        settle_node175(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind175::FeederLine &&
      network->kind != RailKind175::Branch &&
      network->kind != RailKind175::Metro &&
      network->kind != RailKind175::FreightYard &&
      network->kind != RailKind175::DepotLine)
    link->kind = LinkKind175::Connector;
  if (link->train == Train175::ExpressTrain &&
      network->kind != RailKind175::HighSpeed &&
      network->kind != RailKind175::Metro &&
      network->kind != RailKind175::FreightYard)
    link->train = Train175::FreightTrain;
  if (network->kind == RailKind175::HighSpeed &&
      link->train != Train175::ExpressTrain)
    link->train = Train175::ExpressTrain;
  link->length_milli_km =
      clamp175(link->length_milli_km, 1, kMaxLengthMilliKm175);
  link->signal_count_milli = clamp175(
      (link->signal_count_milli + 500) / 1000 * 1000,
      kMinSignalCountMilli175, kMaxSignalCountMilli175);
  link->formation_section_milli_m2 = clamp175(
      link->formation_section_milli_m2,
      kMinFormationSectionMilliM2175,
      kMaxFormationSectionMilliM2175);
  link->signalling_coverage_milli_km = clamp175(
      link->signalling_coverage_milli_km, 0,
      kMaxSignallingCoverageMilliDm175);
  std::int64_t rating_cap = kMaxSignallingCoverageMilliDm175;
  if (network->kind == RailKind175::IndustrialSpur)
    rating_cap = kMaxIndustrialSpurSignallingCoverageMilliDm175;
  if (network->kind == RailKind175::MountainLine)
    rating_cap = kMaxMountainLineSignallingCoverageMilliDm175;
  if (link->signalling_coverage_milli_km > rating_cap)
    link->signalling_coverage_milli_km = rating_cap;
  if (link->signalling_coverage_milli_km <
          network->network_length_milli_km &&
      network->network_length_milli_km <= rating_cap &&
      network->network_length_milli_km >=
          kMinNetworkLengthMilliKm175)
    link->signalling_coverage_milli_km =
        network->network_length_milli_km;
  link->loss_share_milli_permille = clamp175(
      link->loss_share_milli_permille, 0,
      kMaxLossShareMilliPermille175);
  if (network->kind == RailKind175::HighSpeed &&
      link->loss_share_milli_permille >
          kMaxHighSpeedLossShareMilliPermille175)
    link->loss_share_milli_permille =
        kMaxHighSpeedLossShareMilliPermille175;
  link->freight_flow_milli_t_day =
      clamp175(link->freight_flow_milli_t_day, 0, kMaxLinkHaulMilliTDay175);
  link->line_capacity_milli_t_day =
      clamp175(link->line_capacity_milli_t_day, 0, kMaxLinkHaulMilliTDay175);
  if (link->freight_flow_milli_t_day > link->line_capacity_milli_t_day)
    link->line_capacity_milli_t_day = link->freight_flow_milli_t_day;
  const Node175* from = network->find_node(link->from_node);
  const Node175* to = network->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind175::PassengerLine &&
        from->kind != NodeKind175::Platform &&
        to->kind != NodeKind175::Platform)
      link->kind = LinkKind175::Connector;
    if (link->kind == LinkKind175::FuelLine &&
        from->kind != NodeKind175::Siding &&
        from->kind != NodeKind175::FuelPoint &&
        to->kind != NodeKind175::Siding &&
        to->kind != NodeKind175::FuelPoint)
      link->kind = LinkKind175::Connector;
  }
  link->transit_loss_milli_t_day = clamp175(expected_transit_loss175(*link), 0,
                                 kMaxTransitLossMilliTDay175);
}
// Placeholder connector link between two nodes, authored
// clean for the network rail_kind (kind, train,
// signalling coverage at network length,
// transit_loss settled, flow
// under capacity, signature new in the network).
inline Link175 placeholder_connector_link175(
    const Rail175& network, const std::string& from,
    const std::string& to) {
  Train175 train = Train175::FreightTrain;
  std::int64_t circuits = 2000;
  if (network.kind == RailKind175::HighSpeed)
    train = Train175::ExpressTrain;
  if (network.kind == RailKind175::IndustrialSpur) {
    train = Train175::PassengerTrain;
    circuits = 1000;
  }
  if (network.kind == RailKind175::MountainLine) {
    train = Train175::WorksTrain;
    circuits = 1000;
  }
  const std::int64_t rating = clamp175(
      network.network_length_milli_km,
      kMinNetworkLengthMilliKm175,
      kMaxSignallingCoverageMilliDm175);
  const std::int64_t share =
      network.kind == RailKind175::HighSpeed ? 10000 : 20000;
  Link175 link = make_link175(
      unique_link_id175(network, "heal_tie"), "Heal connector",
      LinkKind175::Connector, train, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link175* existing : distinct_links175(network))
    signatures.insert(link_signature175(*existing));
  while (signatures.find(link_signature175(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-turntable node per component where one
// exists), in node-table order.
inline std::vector<std::string> component_anchors175(
    const Rail175& network) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node175* node : distinct_nodes175(network))
    node_ids.insert(node->id);
  for (const Link175* link :
       distinct_links175(network)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> vinetworkd;
  for (const Node175* node : distinct_nodes175(network)) {
    if (adjacency.find(node->id) == adjacency.end()) continue;
    if (!vinetworkd.insert(node->id).second) continue;
    std::vector<std::string> members;
    std::vector<std::string> stack;
    stack.push_back(node->id);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      members.push_back(at);
      for (const std::string& next : adjacency[at])
        if (vinetworkd.insert(next).second) stack.push_back(next);
    }
    std::string anchor = members.front();
    for (const std::string& member : members) {
      const Node175* member_node = network.find_node(member);
      if (member_node != nullptr &&
          member_node->kind != NodeKind175::Turntable) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first175(State175* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err175("NullTarget", "heal_first");
  const std::vector<Diagnostic175> diagnostics =
      diagnostics175(*state);
  if (diagnostics.empty())
    return detail::err175("NoDiagnostic", "heal_first");
  const Diagnostic175 first = diagnostics.front();
  State175 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind175::CapacityExceeded: {
      if (first.entity == "networks") {
        candidate.capacity = std::min<std::size_t>(
            kMaxNetworks175, candidate.networks.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Rail175& network = candidate.networks[first.index];
        Link175& link =
            network.links[first.sub_index];
        const std::int64_t was =
            link.line_capacity_milli_t_day;
        detail::settle_link175(&network, &link);
        action = "raised placeholder "
                 "line_capacity_milli_t_day to " +
                 std::to_string(
                     link.line_capacity_milli_t_day) +
                 " for link " + link.id + " in " +
                 network.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Rail175& network = candidate.networks[first.index];
        Node175& node = network.nodes[first.sub_index];
        const std::int64_t was_net_flow =
            node.net_freight_flow_milli_t_day;
        const std::int64_t was_stored =
            node.stored_freight_milli_t;
        detail::settle_node175(&node);
        action = "settled placeholder net_freight_flow_milli_t_day " +
                 std::to_string(node.net_freight_flow_milli_t_day) +
                 " and stored_freight_milli_t " +
                 std::to_string(node.stored_freight_milli_t) +
                 " within authored capacity for node " +
                 node.id + " in " + network.id + " (was net freight flow " +
                 std::to_string(was_net_flow) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_network =
            std::min<std::size_t>(
                kMaxNodesPerRail175,
                candidate.networks[first.index].nodes.size());
        action = "raised authored max_nodes_per_network to " +
                 std::to_string(
                     candidate.max_nodes_per_network) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_network =
            std::min<std::size_t>(
                kMaxLinksPerRail175,
                candidate.networks[first.index]
                    .links.size());
        action = "raised authored max_links_per_network "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_network) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length175(candidate.networks[first.index]);
        candidate.max_total_length_per_network =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_network to " +
            std::to_string(
                candidate.max_total_length_per_network) +
            " (disclosed placeholder)";
      } else {
        Rail175& network = candidate.networks[first.index];
        const std::int64_t was =
            network.daily_line_capacity_milli_t;
        detail::settle_rail175(&network);
        action = "raised placeholder "
                 "daily_line_capacity_milli_t to " +
                 std::to_string(
                     network.daily_line_capacity_milli_t) +
                 " for " + network.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind175::DuplicateNetworkId: {
      action = "dropped duplicate network row " + first.subject +
               " (disclosed placeholder)";
      candidate.networks.erase(
          candidate.networks.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind175::EmptyNetworkName: {
      Rail175& network = candidate.networks[first.index];
      network.name = "Unnamed network";
      action = "authored placeholder network name for " +
               network.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind175::ParameterOutOfRange: {
      Rail175& network = candidate.networks[first.index];
      if (first.entity == "network") {
        for (const detail::ParamDomain175& domain :
             detail::network_domains175(network)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::network_field175(&network, domain.field);
          const std::int64_t placeholder = detail::clamp175(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for " +
                   network.id + " (was " +
                   std::to_string(domain.value) +
                   ", rail_kind window, freight balance and "
                   "capacity settled, disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_rail175(&network);
      } else if (first.entity == "node") {
        Node175& node = network.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain175& domain :
             detail::node_domains175(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field175(&node, domain.field);
          const std::int64_t placeholder = detail::clamp175(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + network.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node175(&node);
      } else {
        Link175& link =
            network.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain175& domain :
             detail::link_domains175(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field175(&link, domain.field);
          const std::int64_t placeholder = detail::clamp175(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) +
                   " for link " + link.id + " in " +
                   network.id + " (was " +
                   std::to_string(domain.value) +
                   ", transit_loss settled, disclosed "
                   "placeholder)";
          *target = placeholder;
        }
        detail::settle_link175(&network, &link);
      }
      break;
    }
    case DiagnosticKind175::RailKindConflict: {
      Rail175& network = candidate.networks[first.index];
      const RailKindRange175 range =
          rail_kind_range175(network.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp175(*target, lo, hi);
        if (placeholder == *target) return;
        if (!fixes.empty()) fixes += ", ";
        fixes += std::string(name) + " " +
                 std::to_string(placeholder) + " (was " +
                 std::to_string(*target) + ")";
        *target = placeholder;
      };
      fix("corridor_area_milli_m2",
          &network.corridor_area_milli_m2, range.area_lo,
          range.area_hi);
      fix("firefighting_capacity_milli_kw",
          &network.firefighting_capacity_milli_kw, range.firefighting_capacity_lo,
          range.firefighting_capacity_hi);
      fix("service_window_share_milli_permille",
          &network.service_window_share_milli_permille, range.service_window_lo,
          range.service_window_hi);
      fix("network_length_milli_km",
          &network.network_length_milli_km, range.length_lo,
          range.length_hi);
      fix("temperature_milli_c", &network.temperature_milli_c,
          range.temperature_lo, range.temperature_hi);
      detail::settle_rail175(&network);
      action = "authored placeholder " + fixes + " for " +
               network.id + " rail_kind " +
               rail_kind_name175(network.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind175::DuplicateNodeId: {
      Rail175& network = candidate.networks[first.index];
      action = "dropped duplicate node row " +
               network.nodes[first.sub_index].id + " in " +
               network.id + " (disclosed placeholder)";
      network.nodes.erase(network.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind175::DuplicateLink: {
      Rail175& network = candidate.networks[first.index];
      Link175& link = network.links[first.sub_index];
      if (first.reference == link.id + ":id") {
        action = "dropped duplicate link row " + link.id +
                 " in " + network.id +
                 " (disclosed placeholder)";
        network.links.erase(network.links.begin() +
                               static_cast<std::ptrdiff_t>(
                                   first.sub_index));
      } else {
        // Length is part of the signature; pick the
        // first length whose signature is new in this
        // network, transit_loss settled.
        std::set<std::string> signatures;
        for (std::size_t s = 0; s < network.links.size();
             ++s)
          if (s != first.sub_index)
            signatures.insert(detail::link_signature175(
                network.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm175; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link175 probe = link;
          if (up <= kMaxLengthMilliKm175) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature175(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature175(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link175(&network, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 network.id + " (was " + std::to_string(was) +
                 ", transit_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind175::TopologyConflict:
    case DiagnosticKind175::TransitLossConflict: {
      Rail175& network = candidate.networks[first.index];
      if (first.entity == "node") {
        Node175& node = network.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind175 was = node.kind;
          node.kind = was == NodeKind175::Turntable
                          ? NodeKind175::SignalBox
                          : NodeKind175::Turntable;
          detail::settle_node175(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name175(node.kind)) +
                   " for node " + node.id + " in " + network.id +
                   " (was " + node_kind_name175(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_flow =
              node.net_freight_flow_milli_t_day;
          detail::settle_node175(&node);
          action = "settled placeholder net-flow/depot/freight "
                   "for node " +
                   node.id + " in " + network.id +
                   " (net_freight_flow_milli_t_day " +
                   std::to_string(node.net_freight_flow_milli_t_day) +
                   " was " + std::to_string(was_net_flow) +
                   ", stored_freight_milli_t " +
                   std::to_string(
                       node.stored_freight_milli_t) +
                   ", storage_capacity_milli_t " +
                   std::to_string(
                       node.storage_capacity_milli_t) +
                   ", disclosed placeholder)";
        }
      } else {
        Link175& link =
            network.links[first.sub_index];
        detail::settle_link175(&network, &link);
        action = "authored placeholder kind/train/"
                 "rating/loss-share/circuit/loss settlement "
                 "for link " +
                 link.id + " in " + network.id + " (kind " +
                 link_kind_name175(link.kind) +
                 ", train " +
                 train_name175(link.train) +
                 ", transit_loss_milli_t_day " +
                 std::to_string(link.transit_loss_milli_t_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind175::FreightImbalance: {
      Rail175& network = candidate.networks[first.index];
      const std::int64_t was_consumption =
          network.freight_outbound_milli_t_day;
      detail::rebalance_freight175(&network);
      action = "rebalanced placeholder "
               "freight_outbound_milli_t_day to " +
               std::to_string(network.freight_outbound_milli_t_day) +
               " for " + network.id + " (was " +
               std::to_string(was_consumption) +
               ", freight inbound equals freight outbound plus freight losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind175::DanglingNode: {
      Rail175& network = candidate.networks[first.index];
      Link175& link = network.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&network](std::string* meter,
                                      const std::string& other) {
        if (network.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node175(network, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // turntable (degree one once attached).
          network.nodes.push_back(make_node175(
              *meter, *meter, NodeKind175::Turntable, 0, 0,
              network.network_length_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link175(&network, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + network.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind175::IsolatedNode: {
      Rail175& network = candidate.networks[first.index];
      Node175& node = network.nodes[first.sub_index];
      std::string target =
          detail::anchor_node175(network, node.id);
      if (target.empty()) {
        for (const Node175* other : distinct_nodes175(network))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id175(network,
                                           "heal_meter");
        network.nodes.push_back(make_node175(
            target, "Heal turntable", NodeKind175::Turntable, 0,
            0, network.network_length_milli_km, 1000000, 0));
      }
      const Link175 tie =
          detail::placeholder_connector_link175(network, node.id,
                                           target);
      network.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind175::SignalBox) {
        node.kind = NodeKind175::Turntable;
        detail::settle_node175(&node);
        rekind = ", node rekinded signal_box to turntable";
      }
      Node175* target_node =
          detail::mutable_node175(&network, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind175::Turntable &&
          node_degree175(network, target) > 1) {
        target_node->kind = NodeKind175::SignalBox;
        detail::settle_node175(target_node);
        rekind += ", target rekinded turntable to signal_box";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + network.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind175::DisconnectedComponent: {
      Rail175& network = candidate.networks[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors175(network);
      const Link175 tie =
          detail::placeholder_connector_link175(network, anchors[0],
                                           anchors[1]);
      network.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node175* anchor =
            detail::mutable_node175(&network, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind175::Turntable &&
            node_degree175(network, anchors[a]) > 1) {
          anchor->kind = NodeKind175::SignalBox;
          detail::settle_node175(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded turntable to signal_box";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               network.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind175::DwellRisk:
    case DiagnosticKind175::OverstockRisk:
    case DiagnosticKind175::TemperatureConflict: {
      Rail175& network = candidate.networks[first.index];
      Node175& node = network.nodes[first.sub_index];
      const std::int64_t was_schedule_share =
          node.schedule_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node175(&node, network.kind);
      if (node.kind == NodeKind175::Depot &&
          node.freight != Freight175::Empty) {
        if (network.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = network.temperature_milli_c;
        if (network.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = network.temperature_milli_c;
      }
      action =
          std::string("settled placeholder freight "
                      "definition for node ") +
          node.id + " in " + network.id +
          " (schedule_share_milli_permille " +
          std::to_string(
              node.schedule_share_milli_permille) +
          " was " + std::to_string(was_schedule_share) +
          ", temp window " +
          std::to_string(node.temp_min_milli_c) + ".." +
          std::to_string(node.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state175(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count175(candidate) >= diagnostics.size())
    return detail::err175(
        "HealNotReducing",
        std::string(diagnostic_kind_name175(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name175(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_train_simulation175() {
  return detail::err175(
      "RuntimeTransnetworkSimulationRefused",
      "authored_only=true:runtime_train_simulation=NOT_DONE");
}
inline std::string claim_inventory_simulation175() {
  return detail::err175(
      "InventorySimulationRefused",
      "authored_only=true:inventory_simulation=NOT_DONE");
}
inline std::string claim_persistence175() {
  return detail::err175("PersistenceRefused",
                        "serialize175=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window175() {
  return detail::err175("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe175(const State175& state) {
  const Summary175 summary = summary175(state);
  return "Rail175 networks=" +
         std::to_string(summary.network_count) + " distinct=" +
         std::to_string(summary.distinct_network_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_traffic_demand_milli_t=" +
         std::to_string(
             summary.total_daily_traffic_demand_milli_t) +
         " mean_daily_traffic_demand_milli_t=" +
         std::to_string(
             summary.mean_daily_traffic_demand_milli_t) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " depots=" +
         std::to_string(summary.depot_count) +
         " mean_handling_stage_milli=" +
         std::to_string(summary.mean_handling_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_train_simulation=NOT_DONE "
         "inventory_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe175 {
  bool drawn = false;
  std::string title;
  std::vector<NetworkRow175> network_rows;
  std::vector<LinkRow175> link_rows;
  std::vector<NodeRow175> node_rows;
  std::vector<Diagnostic175> diagnostics;
  Summary175 summary;
  std::size_t network_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_traffic_demand_milli_t = 0;
  std::int64_t mean_daily_traffic_demand_milli_t = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t freight_terminal_count = 0;
  std::int64_t mean_handling_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult175 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t connectivity_bars_shown = 0;
  std::size_t link_strips_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t network_rows_shown = 0;
  std::size_t link_rows_shown = 0;
  std::size_t node_rows_shown = 0;
};

namespace detail {
inline void apply_edit175(State175* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text175(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_network_id175(
    const State175& state, const std::string& base) {
  if (state.find_network(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_network(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note175(
    const NetworkEvaluation175& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateNetworkId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult175 render_section175(
    State175* state, Probe175* probe = nullptr) {
  SectionResult175 result;
  Probe175 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe175();
  if (state == nullptr) {
    result.error = detail::err175("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Railway / rail networks (175)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Railway / rail networks (175)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "encounter157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174; authored_only, "
      "runtime train simulation NOT_DONE, "
      "inventory simulation NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##175"))
    detail::apply_edit175(
        state, load_demo175(state),
        "loaded authored demo (11 network rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or stored)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##175"))
    detail::apply_edit175(state, clear175(state),
                          "cleared to no network "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##175")) {
    std::string healed;
    const std::string error = heal_first175(state, &healed);
    detail::apply_edit175(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Branch Network##175")) {
    const std::string id =
        detail::unique_network_id175(*state, "branch");
    Rail175 network = make_rail175(
        id, id, RailKind175::Branch, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    network.nodes.push_back(make_node175(
        "station_node", "Station", NodeKind175::Station,
        -12000000, 0, 10000, 5000000, 4000000));
    network.nodes.push_back(make_node175(
        "fuel_point_node", "Fuel point", NodeKind175::FuelPoint,
        0, 0, 10000, 6000000, 0));
    network.nodes.push_back(make_node175(
        "freight_terminal", "Freight terminal", NodeKind175::FreightTerminal, 10000000, 0,
        10000, 3000000, -2500000));
    network.nodes.push_back(make_node175(
        "depot_node", "Depot", NodeKind175::Depot, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    network.links.push_back(make_link175(
        "inbound_main", "Station trunk line", LinkKind175::TrunkLine,
        Train175::FreightTrain, "station_node", "fuel_point_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    network.links.push_back(make_link175(
        "freight_terminal_feed", "Freight terminal feed", LinkKind175::FeederLine,
        Train175::FreightTrain, "fuel_point_node", "freight_terminal", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    network.links.push_back(make_link175(
        "depot_tie", "Depot connector", LinkKind175::Connector,
        Train175::BankingLocomotive, "fuel_point_node", "depot_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit175(
        state, add_rail175(state, network),
        "added branch network " + id +
            " (station/fuel_point/freight_terminal/depot nodes, "
            "trunk_line/feeder_line/connector links)");
  }

  const std::vector<NetworkRow175> network_rows =
      network_rows175(*state);
  const std::vector<LinkRow175> link_rows =
      link_rows175(*state);
  const std::vector<NodeRow175> node_rows =
      node_rows175(*state);
  const std::vector<Diagnostic175> diagnostics =
      diagnostics175(*state);
  const Summary175 summary = summary175(*state);
  probe->network_rows = network_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->network_count = summary.network_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_traffic_demand_milli_t =
      summary.total_daily_traffic_demand_milli_t;
  probe->mean_daily_traffic_demand_milli_t =
      summary.mean_daily_traffic_demand_milli_t;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->freight_terminal_count = summary.freight_terminal_count;
  probe->mean_handling_stage_milli =
      summary.mean_handling_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu network definitions (%zu distinct, known "
      "total daily traffic demand %lld milli t, mean "
      "daily traffic demand %lld, total corridor area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu freight nodes, mean handling stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu network, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.network_count, summary.distinct_network_count,
      static_cast<long long>(
          summary.total_daily_traffic_demand_milli_t),
      static_cast<long long>(
          summary.mean_daily_traffic_demand_milli_t),
      static_cast<long long>(summary.total_corridor_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_network_count, summary.node_count,
      summary.depot_count,
      static_cast<long long>(
          summary.mean_handling_stage_milli),
      summary.link_count, state->capacity,
      summary.diagnostic_count, summary.network_diag_count,
      summary.node_diag_count, summary.link_diag_count,
      summary.capacity_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Connectivity bars: connectivity permille per
  // authored network row, demand ratio as a marker.
  // Withheld rows are grey and named, never shown
  // as a value.
  if (!state->networks.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->networks.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##rail175_connectivity", ImVec2(0.0f, canvas_h),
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
                    "network (kind, corridor area, "
                    "firefighting capacity)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "connectivity permille (marker: demand "
                    "ratio)");
      const ImU32 rail_kind_colors[8] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 190, 80, 255),
          IM_COL32(120, 200, 120, 255), IM_COL32(90, 180, 170, 255),
          IM_COL32(70, 170, 90, 255),   IM_COL32(170, 120, 220, 255),
          IM_COL32(80, 150, 230, 255),  IM_COL32(220, 220, 150, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->networks.size(); ++i) {
        const Rail175& network = state->networks[i];
        const bool duplicate = !seen.insert(network.id).second;
        const NetworkEvaluation175 evaluation =
            evaluate_rail175(*state, network.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, firefighting_capacity %lld)",
            network.id.c_str(),
            rail_kind_name175(network.kind),
            static_cast<long long>(
                network.corridor_area_milli_m2),
            static_cast<long long>(
                network.firefighting_capacity_milli_kw));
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
              static_cast<int>(network.kind);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * std::min(fraction, 1.0f),
                     bar_max.y),
              rail_kind_colors[color_index]);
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
              detail::withheld_note175(evaluation, duplicate);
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
              std::to_string(evaluation.depot_count) +
              " freight nodes, mean handling stage " +
              std::to_string(
                  evaluation.mean_handling_stage_milli);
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
        "networks are grey and named, no train runs.");
  }

  // Link strips: one block per distinct link,
  // width by length, coloured by kind. Withheld
  // networks are grey and named.
  if (!state->networks.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->networks.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##rail175_links", ImVec2(0.0f, canvas_h), true,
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
                    "network (nodes, links, components)");
      draw->AddText(ImVec2(node_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "link blocks by kind, width = length");
      const ImU32 kind_colors[6] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 210, 90, 255),
          IM_COL32(90, 180, 230, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->networks.size(); ++i) {
        const Rail175& network = state->networks[i];
        const bool duplicate = !seen.insert(network.id).second;
        const NetworkEvaluation175 evaluation =
            evaluate_rail175(*state, network.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu nodes, %zu links, %zu components)",
            network.id.c_str(), evaluation.node_count,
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
          for (const Link175* link :
               distinct_links175(network)) {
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
              detail::withheld_note175(evaluation, duplicate);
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
        "connector blue, passenger_line grey, "
        "fuel_line purple, running_line red); "
        "withheld networks are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic175& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!network_rows.empty() &&
      ImGui::BeginTable("##rail175_networks_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Network",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Kind",
                            ImGuiTableColumnFlags_WidthFixed,
                            130.0f);
    ImGui::TableSetupColumn("Area / firefighting capacity",
                            ImGuiTableColumnFlags_WidthFixed,
                            240.0f);
    ImGui::TableSetupColumn("Daily traffic demand",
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
    for (const NetworkRow175& row : network_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.network_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.kind.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld milli m2, %lld milli kW",
                  static_cast<long long>(
                      row.corridor_area_milli_m2),
                  static_cast<long long>(
                      row.firefighting_capacity_milli_kw));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli t",
          static_cast<long long>(
              row.daily_traffic_demand_milli_t));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text175(row.status);
      ++result.network_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##rail175_links_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Network",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Link",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Kind / train",
                            ImGuiTableColumnFlags_WidthFixed,
                            200.0f);
    ImGui::TableSetupColumn("From -> to",
                            ImGuiTableColumnFlags_WidthFixed,
                            260.0f);
    ImGui::TableSetupColumn("Length",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Coverage / freight flow",
                            ImGuiTableColumnFlags_WidthFixed,
                            230.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LinkRow175& row : link_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.network_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.link_id.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%s / %s", row.kind.c_str(),
                  row.train.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%s -> %s", row.from_node.c_str(),
                  row.to_node.c_str());
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld milli km",
                  static_cast<long long>(row.length_milli_km));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text(
          "%lld milli km / %lld milli t/day",
          static_cast<long long>(row.signalling_coverage_milli_km),
          static_cast<long long>(row.freight_flow_milli_t_day));
      ImGui::TableSetColumnIndex(6);
      detail::status_text175(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Storage-rack table: authored freight definitions
  // (freight, handling stage, schedule share, dwell /
  // reefer need, temperature window) per freight
  // node; empty nodes are in the node rows.
  {
    std::size_t freight_rows = 0;
    for (const NodeRow175& row : node_rows)
      if (row.kind == "depot") ++freight_rows;
    if (freight_rows > 0 &&
        ImGui::BeginTable("##rail175_depots_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Network",
                              ImGuiTableColumnFlags_WidthFixed,
                              190.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("Freight",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / schedule share",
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
      for (const NodeRow175& row : node_rows) {
        if (row.kind != "depot") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.network_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.freight.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.handling_stage_milli),
            static_cast<long long>(
                row.schedule_share_milli_permille));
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
        detail::status_text175(row.status);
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
  probe->footer = describe175(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::rail175
