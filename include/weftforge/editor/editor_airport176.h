#pragma once

// Shuttleforge editor, 176th cut B group
// (2026-12-27): editor airport / aviation
// upgrade (airport network definitions, node table with
// authored cargo definitions, air-route
// link table and connectivity diagnostics
// data layer), mounted as a section of the
// existing Ecology panel (panels79 draw_ecology
// over ecology65, below the ecology65 species
// rows / distribution zones / zone map, the
// encounter157 section, the ecology165 biome
// definition section, the agriculture170 farm
// section, the fisheries171 site section, the
// mining172 section, the logistics173
// warehouse section, the port174 shipping
// section and the rail175 railway section), not a new panel: airports
// carry what the ecology / agriculture
// / fisheries / mining / logistics / port
// sections author, so the airport definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never an airport; no node table, no cargo
// definition, no air-route link and no
// cargo balance exists in the editor):
//   - airport definitions: id / name / kind
//     (international, domestic, regional,
//     cargo_hub, military, express_hub, seaplane
//     or mountain_airfield) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- service span in
//     milli km [100, 1000000], airfield area
//     in milli m2 [1, 400000000000],
//     firefighting capacity in milli kW [0, 300000],
//     daily payload demand and authored daily runway
//     capacity in milli t [0, 2000000000000],
//     cargo inbound / cargo outbound /
//     cargo losses in milli t per day
//     [0, 2000000000000], operating-window share
//     in milli permille [0, 1000000] and ambient
//     temperature in milli deg C [-10000,
//     60000]. A parameter outside its legal
//     domain is a ParameterOutOfRange
//     diagnostic, never clamped silently; an
//     edit that would author one is refused by
//     name. The airport kind must also agree with
//     the numbers that define it (each kind
//     states a legal airfield-area / firefighting_capacity
//     / operating-window-share / service-span /
//     temperature window, see
//     airport_kind_range176: a military
//     authors service span at least 10000 milli km
//     (10 km) and firefighting capacity at least
//     30000 milli kW, a regional service span at
//     most 35000 milli km (35 km urban
//     window) and at least ten percent service-window
//     share, a mountain_airfield ambient at most
//     5 deg C, a international service span at
//     least 110000 milli km (110 km)), else
//     AirportKindConflict. Authored cargo must
//     conserve exactly: cargo inbound equals
//     cargo outbound plus cargo losses, else
//     CargoImbalance; authored daily payload
//     demand over the authored daily runway
//     capacity is CapacityExceeded;
//   - a node table per airport: node id, name,
//     kind (tower / taxiway / terminal /
//     apron / fuel_farm / runway /
//     cargo_terminal / hangar), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], slot_share
//     in milli permille [100, 1000000], flow
//     capacity in milli t/day [0, 1000000000],
//     signed net cargo flow in milli t/day
//     [-1000000000, 1000000000] (positive =
//     runway supply or hangar release,
//     negative = cargo_terminal draw or hangar
//     filling), stored cargo and storage capacity
//     in milli t [0, 1000000000000], and an
//     authored cargo definition: cargo (empty /
//     general / high_value / perishable / frozen / hazmat
//     / bulk_liquid / oversize), handling stage in
//     milli stages [0, 5000] (1000 arrived, 2000
//     unloading, 3000 stored, 4000 loading, 5000
//     departed), handling need in milli
//     t/day [0, 20000], reefer need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a hangar authors a
//     non-empty cargo (with stage at least 1000
//     and positive handling / reefer need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. A cargo
//     node whose slot_share is below twenty
//     milli permille per milli t/day of handling
//     need is DwellRisk; stored cargo above
//     900 permille of storage capacity
//     (high_value cargo and express_hub airports
//     exempt) is OverstockRisk; an inverted temperature
//     window, or airport ambient temperature
//     outside the cargo window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a taxiway with degree
//     above one or a tower with degree below
//     two is TopologyConflict. Net cargo flow must
//     agree with the node kind (a runway
//     never authors negative net cargo flow, a
//     cargo_terminal never positive, tower /
//     taxiway / terminal / apron /
//     fuel_farm author exactly zero, a
//     hangar may fill or release), else
//     TopologyConflict; net cargo flow beyond the
//     authored throughput capacity is
//     CapacityExceeded. Only a hangar may
//     author stored cargo or storage capacity,
//     stored cargo over storage capacity is
//     CapacityExceeded, and a hangar flowing
//     with no storage capacity is
//     TopologyConflict;
//   - a air-route link table per airport:
//     link id, name, kind (trunk_route /
//     feeder_route / connector / passenger_route /
//     fuel_route / air_route), aircraft
//     (freighter / tug_aircraft / tanker_aircraft /
//     airliner / express_aircraft / utility_aircraft), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], checkpoint count in
//     milli checkpoints [1000, 20000], airfield section
//     in milli m2 [1000, 200000], radar coverage
//     in milli km [0, 1000000], transfer_loss share
//     in milli permille [0, 200000], flow and
//     throughput capacity in milli t/day
//     [0, 1000000000] and authored transfer_loss in
//     milli t/day [0, 1000000000]. A from / to
//     naming no node in the airport is
//     DanglingNode; duplicate link ids and
//     duplicate link signatures (same
//     unordered nodes, kind, aircraft and
//     parameters) are named; kind / aircraft /
//     airport-kind contradictions (a feeder_route
//     outside a domestic / regional / cargo_hub
//     / seaplane airport, an express_aircraft outside
//     a express_hub / regional / cargo_hub airport
//     or a non-express aircraft inside a express_hub,
//     a military link coverage over 30000 or a
//     mountain_airfield link over 10000 milli km, a
//     express_hub transfer_loss share over 40000 milli
//     permille, a fractional checkpoint count, a
//     self-loop, a radar coverage under the
//     service span, a passenger_route
//     touching no terminal node, a fuel_route
//     touching no apron or fuel_farm node)
//     are TopologyConflict; authored transfer_loss
//     that disagrees with flow times transfer_loss
//     share beyond ten percent plus 1000 milli
//     t/day is TransferLossConflict; a link cargo flow
//     over its authored throughput capacity is
//     CapacityExceeded; a airport whose touched
//     nodes split into more than one connected
//     component is DisconnectedComponent (one
//     diagnostic per airport);
//   - pure-function airport summary: node and
//     link totals, component count,
//     runway / cargo_terminal / hangar node
//     counts, total signed net cargo flow, total
//     stored cargo and storage capacity, storage
//     fill in permille, mean handling stage and
//     mean reefer need over cargo nodes, total
//     stock handling need, total link length,
//     mean radar coverage, total link cargo flow
//     and throughput capacity, cargo balance residual,
//     demand ratio in permille (daily cargo
//     demand over authored daily runway
//     capacity), distinct node-kind /
//     link-kind / aircraft counts and a
//     connectivity index in permille (link
//     richness plus node-kind, link-kind and
//     aircraft breadth, capped, divided by the
//     component count), plus a health figure
//     (connectivity minus half the demand ratio,
//     capped), withheld by name under a
//     diagnostic that makes the figure
//     untrustworthy, never guessed. An empty
//     name does not withhold a figure. This is
//     authored-data arithmetic, not an aviation or
//     inventory simulation;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / shop158 /
//     craft159 / loot160 / buff161 / weather162
//     / vehicle163 / building164 / ecology165 /
//     water166 / road167 / power168 paradigm),
//     16 kinds: duplicate airport id, empty airport
//     name, parameter out of range, airport-kind
//     conflict, duplicate node id, duplicate
//     link, topology conflict, transfer_loss
//     conflict, cargo imbalance, dangling node,
//     isolated node, disconnected component,
//     authored capacity exceeded (airport rows,
//     nodes per airport, links per airport, total
//     length per airport, link cargo flow, daily
//     cargo demand, node net cargo flow,
//     stored cargo),
//     dwell risk, overstock and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed route;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize176).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; airport kind and
//     every airport parameter are authored
//     atomically, a node kind, cargo definition
//     and parameters are authored atomically and
//     a link kind, aircraft, nodes and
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
// Honest limits: runtime flight simulation
// NOT_DONE (nothing here moves a cargo, advances
// a handling stage or touches a solver),
// inventory simulation NOT_DONE (no cargo
// moves over time, no hangar fills or
// releases, no slot_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize176 is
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

namespace wf::editor::airport176 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeFlightSimulationDone = false;
inline constexpr bool kInventorySimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredAirportOnly = true;
inline constexpr std::size_t kAppPanelCount176 = 68;
inline constexpr std::size_t kI18nEntryCount176 = 114;
inline constexpr std::size_t kCjkMergeCount176 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxAirports176 = 256;
inline constexpr std::size_t kMaxNodesPerAirport176 = 1024;
inline constexpr std::size_t kMaxLinksPerAirport176 = 2048;
inline constexpr std::size_t kMaxIdLength176 = 64;
inline constexpr std::size_t kMaxNodeIdLength176 = 48;
inline constexpr std::size_t kMaxNameLength176 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinAirportLengthMilliKm176 = 100;
inline constexpr std::int64_t kMaxAirportLengthMilliKm176 =
    1000000;
inline constexpr std::int64_t kMaxCorridorAreaMilliM2176 =
    400000000000LL;
inline constexpr std::int64_t kMaxFirefightingCapacityMilliKw176 = 300000;
inline constexpr std::int64_t kMaxDailyTrafficMilliT176 =
    2000000000000LL;
inline constexpr std::int64_t kMaxCargoMilliTDay176 =
    2000000000000LL;
inline constexpr std::int64_t kMaxServiceWindowShareMilliPermille176 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC176 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC176 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM176 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliTDay176 =
    1000000000;
inline constexpr std::int64_t kMaxNetCargoFlowMilliTDay176 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm176 = 10000000;
inline constexpr std::int64_t kMinCheckpointCountMilli176 = 1000;
inline constexpr std::int64_t kMaxCheckpointCountMilli176 = 20000;
inline constexpr std::int64_t kMinFormationSectionMilliM2176 = 1000;
inline constexpr std::int64_t kMaxFormationSectionMilliM2176 = 200000;
inline constexpr std::int64_t kMaxRadarCoverageMilliDm176 =
    1000000;
inline constexpr std::int64_t kMaxLossShareMilliPermille176 = 200000;
inline constexpr std::int64_t kMaxLinkHaulMilliTDay176 =
    1000000000;
inline constexpr std::int64_t kMaxTransitLossMilliTDay176 = 1000000000;
inline constexpr std::int64_t
    kMaxStoredCargoMilliT176 = 1000000000000LL;
inline constexpr std::int64_t kMaxMilitaryRadarCoverageMilliDm176 = 30000;
inline constexpr std::int64_t kMaxMountainAirfieldRadarCoverageMilliDm176 =
    10000;
inline constexpr std::int64_t kMaxExpressHubLossShareMilliPermille176 =
    40000;
inline constexpr std::int64_t kMinScheduleShareMilliPermille176 = 100;
inline constexpr std::int64_t kMaxScheduleShareMilliPermille176 =
    1000000;
inline constexpr std::int64_t kMaxHandlingStageMilli176 = 5000;
inline constexpr std::int64_t kMaxHandlingNeedMilliTDay176 = 20000;
inline constexpr std::int64_t kMaxReeferNeedMilliHoursDay176 = 24000;
// Low-grade threshold: slot share (milli
// permille) below this factor times the cargo
// handling need (milli t/day) is DwellRisk.
inline constexpr std::int64_t kDwellPerHandlingNeed176 = 20;
inline constexpr std::int64_t
    kOverstockStoragePermille176 = 900;

enum class AirportKind176 {
  International,
  Domestic,
  Regional,
  CargoHub,
  Military,
  ExpressHub,
  Seaplane,
  MountainAirfield,
};

inline const char* airport_kind_name176(AirportKind176 airport_kind) {
  switch (airport_kind) {
    case AirportKind176::International: return "international";
    case AirportKind176::Domestic: return "domestic";
    case AirportKind176::Regional: return "regional";
    case AirportKind176::CargoHub: return "cargo_hub";
    case AirportKind176::Military: return "military";
    case AirportKind176::ExpressHub: return "express_hub";
    case AirportKind176::Seaplane: return "seaplane";
    case AirportKind176::MountainAirfield: return "mountain_airfield";
  }
  return "international";
}

// Window that defines a airport_kind. A airport
// authored outside its window is a
// AirportKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct AirportKindRange176 {
  std::int64_t area_lo;
  std::int64_t area_hi;
  std::int64_t firefighting_capacity_lo;
  std::int64_t firefighting_capacity_hi;
  std::int64_t operating_window_lo;
  std::int64_t operating_window_hi;
  std::int64_t length_lo;
  std::int64_t length_hi;
  std::int64_t temperature_lo;
  std::int64_t temperature_hi;
};

inline AirportKindRange176 airport_kind_range176(
    AirportKind176 airport_kind) {
  switch (airport_kind) {
    case AirportKind176::International:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case AirportKind176::Domestic:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case AirportKind176::Regional:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case AirportKind176::CargoHub:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case AirportKind176::Military:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case AirportKind176::ExpressHub:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case AirportKind176::Seaplane:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case AirportKind176::MountainAirfield:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind176 {
  Tower,
  Taxiway,
  Terminal,
  Apron,
  FuelFarm,
  Runway,
  CargoTerminal,
  Hangar,
};

inline const char* node_kind_name176(NodeKind176 kind) {
  switch (kind) {
    case NodeKind176::Tower: return "tower";
    case NodeKind176::Taxiway: return "taxiway";
    case NodeKind176::Terminal:
      return "terminal";
    case NodeKind176::Apron: return "apron";
    case NodeKind176::FuelFarm: return "fuel_farm";
    case NodeKind176::Runway: return "runway";
    case NodeKind176::CargoTerminal: return "cargo_terminal";
    case NodeKind176::Hangar: return "hangar";
  }
  return "tower";
}

enum class LinkKind176 {
  TrunkRoute,
  FeederRoute,
  Connector,
  PassengerRoute,
  FuelRoute,
  AirRoute,
};

inline const char* link_kind_name176(LinkKind176 kind) {
  switch (kind) {
    case LinkKind176::TrunkRoute: return "trunk_route";
    case LinkKind176::FeederRoute: return "feeder_route";
    case LinkKind176::Connector: return "connector";
    case LinkKind176::PassengerRoute:
      return "passenger_route";
    case LinkKind176::FuelRoute:
      return "fuel_route";
    case LinkKind176::AirRoute: return "air_route";
  }
  return "trunk_route";
}

enum class Aircraft176 {
  Freighter,
  TugAircraft,
  TankerAircraft,
  Airliner,
  ExpressAircraft,
  UtilityAircraft,
};

inline const char* aircraft_name176(Aircraft176 aircraft) {
  switch (aircraft) {
    case Aircraft176::Freighter: return "freighter";
    case Aircraft176::TugAircraft: return "tug_aircraft";
    case Aircraft176::TankerAircraft: return "tanker_aircraft";
    case Aircraft176::Airliner: return "airliner";
    case Aircraft176::ExpressAircraft: return "express_aircraft";
    case Aircraft176::UtilityAircraft: return "utility_aircraft";
  }
  return "freighter";
}

enum class Cargo176 {
  Empty,
  General,
  HighValue,
  Perishable,
  Frozen,
  HazmatCargo,
  BulkLiquid,
  Oversize,
};

inline const char* cargo_name176(Cargo176 cargo) {
  switch (cargo) {
    case Cargo176::Empty: return "empty";
    case Cargo176::General: return "general";
    case Cargo176::HighValue: return "high_value";
    case Cargo176::Perishable: return "perishable";
    case Cargo176::Frozen: return "frozen";
    case Cargo176::HazmatCargo: return "hazmat";
    case Cargo176::BulkLiquid: return "bulk_liquid";
    case Cargo176::Oversize: return "oversize";
  }
  return "empty";
}

enum class DiagnosticKind176 {
  DuplicateAirportId,
  EmptyAirportName,
  ParameterOutOfRange,
  AirportKindConflict,
  DuplicateNodeId,
  DuplicateLink,
  TopologyConflict,
  TransferLossConflict,
  CargoImbalance,
  DanglingNode,
  IsolatedNode,
  DisconnectedComponent,
  CapacityExceeded,
  DwellRisk,
  OverstockRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name176(
    DiagnosticKind176 kind) {
  switch (kind) {
    case DiagnosticKind176::DuplicateAirportId:
      return "DuplicateAirportId";
    case DiagnosticKind176::EmptyAirportName:
      return "EmptyAirportName";
    case DiagnosticKind176::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind176::AirportKindConflict:
      return "AirportKindConflict";
    case DiagnosticKind176::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind176::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind176::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind176::TransferLossConflict:
      return "TransferLossConflict";
    case DiagnosticKind176::CargoImbalance:
      return "CargoImbalance";
    case DiagnosticKind176::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind176::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind176::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind176::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind176::DwellRisk:
      return "DwellRisk";
    case DiagnosticKind176::OverstockRisk:
      return "OverstockRisk";
    case DiagnosticKind176::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err176(const char* name,
                          const std::string& detail) {
  return std::string("Airport176") + name + ":" + detail;
}
inline bool valid_id176(const std::string& id,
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
inline bool blank176(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free176(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp176(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node176 {
  std::string id;
  std::string name;
  NodeKind176 kind = NodeKind176::Tower;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t slot_share_milli_permille = 10000;
  std::int64_t throughput_capacity_milli_t_day = 2000000;
  // Signed net cargo flow: positive runway
  // supply or hangar release, negative cargo
  // uptake or hangar filling, zero for
  // passive node kinds.
  std::int64_t net_cargo_flow_milli_t_day = 0;
  // Hangar only: stored cargo never above
  // hangar capacity (CapacityExceeded).
  std::int64_t stored_cargo_milli_t = 0;
  std::int64_t storage_capacity_milli_t = 0;
  // Authored cargo definition. Only a hangar
  // authors a non-empty cargo; every other node
  // authors empty with zero stage and needs.
  Cargo176 cargo = Cargo176::Empty;
  std::int64_t handling_stage_milli = 0;
  std::int64_t handling_need_milli_t_day = 0;
  std::int64_t reefer_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node176& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           slot_share_milli_permille == o.slot_share_milli_permille &&
           throughput_capacity_milli_t_day ==
               o.throughput_capacity_milli_t_day &&
           net_cargo_flow_milli_t_day == o.net_cargo_flow_milli_t_day &&
           stored_cargo_milli_t ==
               o.stored_cargo_milli_t &&
           storage_capacity_milli_t ==
               o.storage_capacity_milli_t &&
           cargo == o.cargo &&
           handling_stage_milli == o.handling_stage_milli &&
           handling_need_milli_t_day ==
               o.handling_need_milli_t_day &&
           reefer_need_milli_hours_day ==
               o.reefer_need_milli_hours_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link176 {
  std::string id;
  std::string name;
  LinkKind176 kind = LinkKind176::TrunkRoute;
  Aircraft176 aircraft = Aircraft176::Freighter;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t checkpoint_count_milli = 2000;
  std::int64_t airfield_section_milli_m2 = 70000;
  std::int64_t radar_coverage_milli_km = 35000;
  std::int64_t loss_share_milli_permille = 20000;
  std::int64_t cargo_flow_milli_t_day = 1000000;
  std::int64_t throughput_capacity_milli_t_day = 2000000;
  std::int64_t transfer_loss_milli_t_day = 20000;
  bool operator==(const Link176& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           aircraft == o.aircraft && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           checkpoint_count_milli == o.checkpoint_count_milli &&
           airfield_section_milli_m2 == o.airfield_section_milli_m2 &&
           radar_coverage_milli_km == o.radar_coverage_milli_km &&
           loss_share_milli_permille == o.loss_share_milli_permille &&
           cargo_flow_milli_t_day == o.cargo_flow_milli_t_day &&
           throughput_capacity_milli_t_day ==
               o.throughput_capacity_milli_t_day &&
           transfer_loss_milli_t_day == o.transfer_loss_milli_t_day;
  }
};

struct Airport176 {
  std::string id;
  std::string name;
  AirportKind176 kind = AirportKind176::Domestic;
  std::int64_t service_span_milli_km = 10000;
  std::int64_t airfield_area_milli_m2 = 5000000;
  std::int64_t firefighting_capacity_milli_kw = 50000;
  std::int64_t daily_payload_demand_milli_t = 60000000;
  // Authored daily capacity, milli t per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_runway_capacity_milli_t = 120000000;
  std::int64_t cargo_inbound_milli_t_day = 70000000;
  std::int64_t cargo_outbound_milli_t_day = 60000000;
  std::int64_t cargo_losses_milli_t_day = 10000000;
  std::int64_t operating_window_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node176> nodes;
  std::vector<Link176> links;
  const Node176* find_node(const std::string& node_id) const {
    for (const Node176& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link176* find_link(
      const std::string& link_id) const {
    for (const Link176& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Airport176& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           service_span_milli_km == o.service_span_milli_km &&
           airfield_area_milli_m2 == o.airfield_area_milli_m2 &&
           firefighting_capacity_milli_kw == o.firefighting_capacity_milli_kw &&
           daily_payload_demand_milli_t ==
               o.daily_payload_demand_milli_t &&
           daily_runway_capacity_milli_t ==
               o.daily_runway_capacity_milli_t &&
           cargo_inbound_milli_t_day ==
               o.cargo_inbound_milli_t_day &&
           cargo_outbound_milli_t_day ==
               o.cargo_outbound_milli_t_day &&
           cargo_losses_milli_t_day ==
               o.cargo_losses_milli_t_day &&
           operating_window_share_milli_permille ==
               o.operating_window_share_milli_permille &&
           temperature_milli_c == o.temperature_milli_c &&
           nodes == o.nodes && links == o.links;
  }
};

struct State176 {
  std::size_t capacity = 64;  // authored airport rows
  // Authored node / link bounds per airport.
  std::size_t max_nodes_per_airport = 128;
  std::size_t max_links_per_airport = 256;
  // Authored total-length bound per airport, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_airport = 100000000;
  std::vector<Airport176> airports;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateAirportId diagnostic, never used.
  const Airport176* find_airport(const std::string& id) const {
    for (const Airport176& airport : airports)
      if (airport.id == id) return &airport;
    return nullptr;
  }
  bool operator==(const State176& o) const {
    return capacity == o.capacity &&
           max_nodes_per_airport == o.max_nodes_per_airport &&
           max_links_per_airport ==
               o.max_links_per_airport &&
           max_total_length_per_airport ==
               o.max_total_length_per_airport &&
           airports == o.airports &&
           authored_only == o.authored_only;
  }
};

inline State176 make_default_state176() { return State176(); }

inline Node176 make_node176(
    const std::string& id, const std::string& name,
    NodeKind176 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t slot_share_milli_permille,
    std::int64_t throughput_capacity_milli_t_day,
    std::int64_t net_cargo_flow_milli_t_day,
    std::int64_t stored_cargo_milli_t = 0,
    std::int64_t storage_capacity_milli_t = 0) {
  Node176 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.slot_share_milli_permille = slot_share_milli_permille;
  node.throughput_capacity_milli_t_day = throughput_capacity_milli_t_day;
  node.net_cargo_flow_milli_t_day = net_cargo_flow_milli_t_day;
  node.stored_cargo_milli_t = stored_cargo_milli_t;
  node.storage_capacity_milli_t = storage_capacity_milli_t;
  if (kind == NodeKind176::Hangar) {
    // Convenience cargo definition for a cargo
    // node; set_node176 authors it atomically
    // when a different cargo is wanted.
    node.cargo = Cargo176::General;
    node.handling_stage_milli = 3000;
    node.handling_need_milli_t_day = 5000;
    node.reefer_need_milli_hours_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link176 make_link176(
    const std::string& id, const std::string& name,
    LinkKind176 kind, Aircraft176 aircraft,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t checkpoint_count_milli, std::int64_t airfield_section_milli_m2,
    std::int64_t radar_coverage_milli_km,
    std::int64_t loss_share_milli_permille,
    std::int64_t cargo_flow_milli_t_day,
    std::int64_t throughput_capacity_milli_t_day,
    std::int64_t transfer_loss_milli_t_day) {
  Link176 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.aircraft = aircraft;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.checkpoint_count_milli = checkpoint_count_milli;
  link.airfield_section_milli_m2 = airfield_section_milli_m2;
  link.radar_coverage_milli_km = radar_coverage_milli_km;
  link.loss_share_milli_permille = loss_share_milli_permille;
  link.cargo_flow_milli_t_day = cargo_flow_milli_t_day;
  link.throughput_capacity_milli_t_day = throughput_capacity_milli_t_day;
  link.transfer_loss_milli_t_day = transfer_loss_milli_t_day;
  return link;
}

inline Airport176 make_airport176(
    const std::string& id, const std::string& name,
    AirportKind176 kind, std::int64_t service_span_milli_km,
    std::int64_t airfield_area_milli_m2,
    std::int64_t firefighting_capacity_milli_kw,
    std::int64_t daily_payload_demand_milli_t,
    std::int64_t daily_runway_capacity_milli_t,
    std::int64_t cargo_inbound_milli_t_day,
    std::int64_t cargo_outbound_milli_t_day,
    std::int64_t cargo_losses_milli_t_day,
    std::int64_t operating_window_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Airport176 airport;
  airport.id = id;
  airport.name = name;
  airport.kind = kind;
  airport.service_span_milli_km = service_span_milli_km;
  airport.airfield_area_milli_m2 = airfield_area_milli_m2;
  airport.firefighting_capacity_milli_kw = firefighting_capacity_milli_kw;
  airport.daily_payload_demand_milli_t =
      daily_payload_demand_milli_t;
  airport.daily_runway_capacity_milli_t =
      daily_runway_capacity_milli_t;
  airport.cargo_inbound_milli_t_day = cargo_inbound_milli_t_day;
  airport.cargo_outbound_milli_t_day = cargo_outbound_milli_t_day;
  airport.cargo_losses_milli_t_day =
      cargo_losses_milli_t_day;
  airport.operating_window_share_milli_permille =
      operating_window_share_milli_permille;
  airport.temperature_milli_c = temperature_milli_c;
  return airport;
}

// ---- Pure-function data layer ----------------------
// Pure functions of the authored rows. Distinct
// nodes / links are first rows per id;
// duplicate rows never contribute.
inline std::vector<const Node176*> distinct_nodes176(
    const Airport176& airport) {
  std::vector<const Node176*> out;
  std::set<std::string> seen;
  for (const Node176& node : airport.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link176*> distinct_links176(
    const Airport176& airport) {
  std::vector<const Link176*> out;
  std::set<std::string> seen;
  for (const Link176& link : airport.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree176(const Airport176& airport,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node176* node : distinct_nodes176(airport))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link176* link :
       distinct_links176(airport)) {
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
inline std::size_t component_count176(
    const Airport176& airport) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node176* node : distinct_nodes176(airport))
    node_ids.insert(node->id);
  for (const Link176* link :
       distinct_links176(airport)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::set<std::string> viairportd;
  std::size_t components = 0;
  for (const auto& entry : adjacency) {
    if (!viairportd.insert(entry.first).second) continue;
    ++components;
    std::vector<std::string> stack;
    stack.push_back(entry.first);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      for (const std::string& next : adjacency[at])
        if (viairportd.insert(next).second) stack.push_back(next);
    }
  }
  return components;
}

inline std::size_t node_kind_count176(const Airport176& airport,
                                      NodeKind176 kind) {
  std::size_t count = 0;
  for (const Node176* node : distinct_nodes176(airport))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count176(
    const Airport176& airport, LinkKind176 kind) {
  std::size_t count = 0;
  for (const Link176* link :
       distinct_links176(airport))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count176(
    const Airport176& airport) {
  std::set<int> seen;
  for (const Node176* node : distinct_nodes176(airport))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count176(
    const Airport176& airport) {
  std::set<int> seen;
  for (const Link176* link :
       distinct_links176(airport))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_aircraft_count176(
    const Airport176& airport) {
  std::set<int> seen;
  for (const Link176* link :
       distinct_links176(airport))
    seen.insert(static_cast<int>(link->aircraft));
  return seen.size();
}

inline std::int64_t total_length176(
    const Airport176& airport) {
  std::int64_t total = 0;
  for (const Link176* link :
       distinct_links176(airport))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_cargo_flow176(
    const Airport176& airport) {
  std::int64_t total = 0;
  for (const Link176* link :
       distinct_links176(airport))
    total += link->cargo_flow_milli_t_day;
  return total;
}

inline std::int64_t total_link_throughput_capacity176(
    const Airport176& airport) {
  std::int64_t total = 0;
  for (const Link176* link :
       distinct_links176(airport))
    total += link->throughput_capacity_milli_t_day;
  return total;
}

// Mean link radar coverage, milli km; zero with
// no links.
inline std::int64_t mean_radar_coverage176(
    const Airport176& airport) {
  const std::size_t count = distinct_links176(airport).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link176* link :
       distinct_links176(airport))
    total += link->radar_coverage_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_checkpoint_count176(
    const Airport176& airport) {
  const std::size_t count = distinct_links176(airport).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link176* link :
       distinct_links176(airport))
    total += link->checkpoint_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// Cargo inbound minus cargo outbound minus cargo losses
// losses,
// milli t per day; zero is exact authored
// cargo conservation.
inline std::int64_t cargo_residual176(
    const Airport176& airport) {
  return airport.cargo_inbound_milli_t_day -
         airport.cargo_outbound_milli_t_day -
         airport.cargo_losses_milli_t_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille176(
    const Airport176& airport) {
  if (airport.daily_runway_capacity_milli_t <= 0) return 0;
  return airport.daily_payload_demand_milli_t * 1000 /
         airport.daily_runway_capacity_milli_t;
}

// Authored transfer_loss at the authored flow and transfer_loss
// share, milli t/day: cargo_flow_milli_t_day *
// loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored transfer_loss is returned so no
// transfer_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_transfer_loss176(const Link176& link) {
  if (link.cargo_flow_milli_t_day < 0 ||
      link.cargo_flow_milli_t_day > kMaxLinkHaulMilliTDay176 ||
      link.loss_share_milli_permille < 0 ||
      link.loss_share_milli_permille >
          kMaxLossShareMilliPermille176)
    return link.transfer_loss_milli_t_day;
  return link.cargo_flow_milli_t_day *
         link.loss_share_milli_permille / 1000000;
}

// Connectivity index in permille: link
// richness (20 per distinct link) plus
// node-kind breadth (60 per distinct node kind)
// plus link-kind breadth (60 per distinct
// link kind) plus aircraft breadth (40 per
// distinct aircraft), capped at 1000, divided by
// the connected-component count (a split airport
// is less connected). Authored arithmetic only,
// not a measured airport index.
inline std::int64_t connectivity_permille176(
    const Airport176& airport) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links176(airport).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count176(airport)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count176(airport)) *
          60 +
      static_cast<std::int64_t>(
          distinct_aircraft_count176(airport)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count176(airport);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille176(
    const Airport176& airport) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille176(airport) / 2);
  const std::int64_t score =
      connectivity_permille176(airport) - penalty;
  return score < 0 ? 0 : score;
}

// Mean handling stage over distinct cargo nodes,
// milli stages; zero with no cargo node.
inline std::int64_t mean_handling_stage176(
    const Airport176& airport) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node176* node : distinct_nodes176(airport))
    if (node->kind == NodeKind176::Hangar) {
      total += node->handling_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock handling need over distinct
// cargo nodes, milli t/day.
inline std::int64_t total_handling_need176(
    const Airport176& airport) {
  std::int64_t total = 0;
  for (const Node176* node : distinct_nodes176(airport))
    if (node->kind == NodeKind176::Hangar)
      total += node->handling_need_milli_t_day;
  return total;
}

// Mean reefer need over distinct cargo nodes,
// milli hours/day; zero with no cargo node.
inline std::int64_t mean_reefer_need176(
    const Airport176& airport) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node176* node : distinct_nodes176(airport))
    if (node->kind == NodeKind176::Hangar) {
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
inline std::string validate_state176(const State176& state) {
  if (!state.authored_only)
    return detail::err176("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxAirports176)
    return detail::err176(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_airport < 1 ||
      state.max_nodes_per_airport > kMaxNodesPerAirport176)
    return detail::err176(
        "MaxNodesInvalid",
        "max_nodes_per_airport=" +
            std::to_string(state.max_nodes_per_airport));
  if (state.max_links_per_airport < 1 ||
      state.max_links_per_airport >
          kMaxLinksPerAirport176)
    return detail::err176(
        "MaxLinksInvalid",
        "max_links_per_airport=" +
            std::to_string(state.max_links_per_airport));
  if (state.max_total_length_per_airport < 1 ||
      state.max_total_length_per_airport > 4000000000000LL)
    return detail::err176(
        "MaxTotalLengthInvalid",
        "max_total_length_per_airport=" +
            std::to_string(state.max_total_length_per_airport));
  if (state.airports.size() > kMaxAirports176)
    return detail::err176(
        "AirportCountOverCap",
        "count=" + std::to_string(state.airports.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Airport176& airport : state.airports) {
    if (!detail::valid_id176(airport.id, kMaxIdLength176))
      return detail::err176("AirportIdInvalid",
                            "id=" + airport.id);
    if (airport.name.size() > kMaxNameLength176 ||
        !detail::control_free176(airport.name))
      return detail::err176("AirportNameInvalid",
                            "id=" + airport.id);
    if (!wide(airport.service_span_milli_km) ||
        !wide(airport.airfield_area_milli_m2) ||
        !wide(airport.firefighting_capacity_milli_kw) ||
        !wide(airport.daily_payload_demand_milli_t) ||
        !wide(airport.daily_runway_capacity_milli_t) ||
        !wide(airport.cargo_inbound_milli_t_day) ||
        !wide(airport.cargo_outbound_milli_t_day) ||
        !wide(airport.cargo_losses_milli_t_day) ||
        !wide(airport.operating_window_share_milli_permille) ||
        !wide(airport.temperature_milli_c))
      return detail::err176("AirportParameterInvalid",
                            "id=" + airport.id);
    if (airport.nodes.size() > kMaxNodesPerAirport176)
      return detail::err176(
          "NodeCountOverCap",
          "id=" + airport.id +
              ":count=" + std::to_string(airport.nodes.size()));
    for (const Node176& node : airport.nodes) {
      if (!detail::valid_id176(node.id, kMaxNodeIdLength176))
        return detail::err176(
            "NodeIdInvalid",
            "airport=" + airport.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength176 ||
          !detail::control_free176(node.name))
        return detail::err176(
            "NodeNameInvalid",
            "airport=" + airport.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.slot_share_milli_permille) ||
          !wide(node.throughput_capacity_milli_t_day) ||
          !wide(node.net_cargo_flow_milli_t_day) ||
          !wide(node.stored_cargo_milli_t) ||
          !wide(node.storage_capacity_milli_t) ||
          !wide(node.handling_stage_milli) ||
          !wide(node.handling_need_milli_t_day) ||
          !wide(node.reefer_need_milli_hours_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err176(
            "NodeParameterInvalid",
            "airport=" + airport.id + ":node=" + node.id);
    }
    if (airport.links.size() > kMaxLinksPerAirport176)
      return detail::err176(
          "LinkCountOverCap",
          "id=" + airport.id + ":count=" +
              std::to_string(airport.links.size()));
    for (const Link176& link : airport.links) {
      if (!detail::valid_id176(link.id, kMaxNodeIdLength176))
        return detail::err176(
            "LinkIdInvalid",
            "airport=" + airport.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength176 ||
          !detail::control_free176(link.name))
        return detail::err176(
            "LinkNameInvalid",
            "airport=" + airport.id +
                ":link=" + link.id);
      if (!detail::valid_id176(link.from_node,
                               kMaxNodeIdLength176) ||
          !detail::valid_id176(link.to_node,
                               kMaxNodeIdLength176))
        return detail::err176(
            "LinkNodeInvalid",
            "airport=" + airport.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.checkpoint_count_milli) ||
          !wide(link.airfield_section_milli_m2) ||
          !wide(link.radar_coverage_milli_km) ||
          !wide(link.loss_share_milli_permille) ||
          !wide(link.cargo_flow_milli_t_day) ||
          !wide(link.throughput_capacity_milli_t_day) ||
          !wide(link.transfer_loss_milli_t_day))
        return detail::err176(
            "LinkParameterInvalid",
            "airport=" + airport.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic176 {
  DiagnosticKind176 kind =
      DiagnosticKind176::ParameterOutOfRange;
  std::string entity;     // airport / node / link / airports
  std::string subject;    // airport id (or airports)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // airport row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic176 make_diagnostic176(
    DiagnosticKind176 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic176 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err176(diagnostic_kind_name176(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain176 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain176> airport_domains176(
    const Airport176& airport) {
  std::vector<ParamDomain176> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain176 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("service_span_milli_km", airport.service_span_milli_km,
      kMinAirportLengthMilliKm176, kMaxAirportLengthMilliKm176);
  add("airfield_area_milli_m2", airport.airfield_area_milli_m2,
      1, kMaxCorridorAreaMilliM2176);
  add("firefighting_capacity_milli_kw", airport.firefighting_capacity_milli_kw,
      0, kMaxFirefightingCapacityMilliKw176);
  add("daily_payload_demand_milli_t",
      airport.daily_payload_demand_milli_t, 0,
      kMaxDailyTrafficMilliT176);
  add("daily_runway_capacity_milli_t",
      airport.daily_runway_capacity_milli_t, 0,
      kMaxDailyTrafficMilliT176);
  add("cargo_inbound_milli_t_day",
      airport.cargo_inbound_milli_t_day, 0,
      kMaxCargoMilliTDay176);
  add("cargo_outbound_milli_t_day",
      airport.cargo_outbound_milli_t_day, 0, kMaxCargoMilliTDay176);
  add("cargo_losses_milli_t_day",
      airport.cargo_losses_milli_t_day, 0,
      kMaxCargoMilliTDay176);
  add("operating_window_share_milli_permille",
      airport.operating_window_share_milli_permille, 0,
      kMaxServiceWindowShareMilliPermille176);
  add("temperature_milli_c", airport.temperature_milli_c,
      kMinTemperatureMilliC176, kMaxTemperatureMilliC176);
  return domains;
}
inline std::vector<ParamDomain176> node_domains176(
    const Node176& node) {
  std::vector<ParamDomain176> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain176 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM176,
      kMaxCoordinateMilliM176);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM176,
      kMaxCoordinateMilliM176);
  add("slot_share_milli_permille",
      node.slot_share_milli_permille,
      kMinScheduleShareMilliPermille176,
      kMaxScheduleShareMilliPermille176);
  add("throughput_capacity_milli_t_day", node.throughput_capacity_milli_t_day,
      0, kMaxNodeLineCapacityMilliTDay176);
  add("net_cargo_flow_milli_t_day", node.net_cargo_flow_milli_t_day,
      -kMaxNetCargoFlowMilliTDay176, kMaxNetCargoFlowMilliTDay176);
  add("stored_cargo_milli_t", node.stored_cargo_milli_t,
      0, kMaxStoredCargoMilliT176);
  add("storage_capacity_milli_t",
      node.storage_capacity_milli_t, 0,
      kMaxStoredCargoMilliT176);
  add("handling_stage_milli", node.handling_stage_milli, 0,
      kMaxHandlingStageMilli176);
  add("handling_need_milli_t_day",
      node.handling_need_milli_t_day, 0,
      kMaxHandlingNeedMilliTDay176);
  add("reefer_need_milli_hours_day",
      node.reefer_need_milli_hours_day, 0,
      kMaxReeferNeedMilliHoursDay176);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC176, kMaxTemperatureMilliC176);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC176, kMaxTemperatureMilliC176);
  return domains;
}
inline std::vector<ParamDomain176> link_domains176(
    const Link176& link) {
  std::vector<ParamDomain176> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain176 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm176);
  add("checkpoint_count_milli", link.checkpoint_count_milli,
      kMinCheckpointCountMilli176, kMaxCheckpointCountMilli176);
  add("airfield_section_milli_m2", link.airfield_section_milli_m2, kMinFormationSectionMilliM2176,
      kMaxFormationSectionMilliM2176);
  add("radar_coverage_milli_km", link.radar_coverage_milli_km, 0,
      kMaxRadarCoverageMilliDm176);
  add("loss_share_milli_permille",
      link.loss_share_milli_permille, 0,
      kMaxLossShareMilliPermille176);
  add("cargo_flow_milli_t_day", link.cargo_flow_milli_t_day, 0,
      kMaxLinkHaulMilliTDay176);
  add("throughput_capacity_milli_t_day",
      link.throughput_capacity_milli_t_day, 0,
      kMaxLinkHaulMilliTDay176);
  add("transfer_loss_milli_t_day", link.transfer_loss_milli_t_day, 0,
      kMaxTransitLossMilliTDay176);
  return domains;
}
// First airport_kind rule the airport breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string airport_kind_conflict176(
    const Airport176& airport, std::string* field) {
  const AirportKindRange176 range =
      airport_kind_range176(airport.kind);
  const auto check = [field](const char* name,
                             std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) -> std::string {
    if (value >= lo && value <= hi) return "";
    *field = name;
    return std::string(name) + "=" + std::to_string(value) +
           ":airport_kind_range=" + std::to_string(lo) + ".." +
           std::to_string(hi);
  };
  std::string conflict = check("airfield_area_milli_m2",
                               airport.airfield_area_milli_m2,
                               range.area_lo, range.area_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("firefighting_capacity_milli_kw",
                   airport.firefighting_capacity_milli_kw, range.firefighting_capacity_lo,
                   range.firefighting_capacity_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("operating_window_share_milli_permille",
                   airport.operating_window_share_milli_permille,
                   range.operating_window_lo, range.operating_window_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("service_span_milli_km",
                   airport.service_span_milli_km,
                   range.length_lo, range.length_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("temperature_milli_c",
                   airport.temperature_milli_c,
                   range.temperature_lo, range.temperature_hi);
  if (!conflict.empty()) return conflict;
  field->clear();
  return "";
}
// First topology contradiction of a link in its
// airport; empty when it agrees. Heal fixes every
// broken rule of the link at once. End node kinds
// are only judged when both nodes exist (a
// dangling node is its own diagnostic).
inline std::string link_conflict176(
    const Airport176& airport, const Link176& link,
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
  if (link.kind == LinkKind176::FeederRoute &&
      airport.kind != AirportKind176::Domestic &&
      airport.kind != AirportKind176::Regional &&
      airport.kind != AirportKind176::CargoHub &&
      airport.kind != AirportKind176::Seaplane)
    return conflict(
        "kind",
        std::string("kind=feeder_route:airport_kind=") +
            airport_kind_name176(airport.kind) +
            ":expected=domestic_or_regional_or_"
            "cargo_hub_or_seaplane");
  if (link.aircraft == Aircraft176::ExpressAircraft &&
      airport.kind != AirportKind176::ExpressHub &&
      airport.kind != AirportKind176::Regional &&
      airport.kind != AirportKind176::CargoHub)
    return conflict(
        "aircraft",
        std::string("aircraft=express_aircraft:airport_kind=") +
            airport_kind_name176(airport.kind) +
            ":expected=express_hub_or_regional_or_"
            "cargo_hub");
  if (airport.kind == AirportKind176::ExpressHub &&
      link.aircraft != Aircraft176::ExpressAircraft)
    return conflict(
        "aircraft",
        std::string("aircraft=") +
            aircraft_name176(link.aircraft) +
            ":airport_kind=express_hub:expected=express_aircraft");
  if (airport.kind == AirportKind176::Military &&
      link.radar_coverage_milli_km >
          kMaxMilitaryRadarCoverageMilliDm176)
    return conflict(
        "radar_coverage_milli_km",
        "airport_kind=military:radar_coverage_milli_km=" +
            std::to_string(link.radar_coverage_milli_km) +
            ":expected<=" +
            std::to_string(kMaxMilitaryRadarCoverageMilliDm176));
  if (airport.kind == AirportKind176::MountainAirfield &&
      link.radar_coverage_milli_km >
          kMaxMountainAirfieldRadarCoverageMilliDm176)
    return conflict(
        "radar_coverage_milli_km",
        "airport_kind=mountain_airfield:radar_coverage_milli_km=" +
            std::to_string(link.radar_coverage_milli_km) +
            ":expected<=" +
            std::to_string(kMaxMountainAirfieldRadarCoverageMilliDm176));
  if (airport.kind == AirportKind176::ExpressHub &&
      link.loss_share_milli_permille >
          kMaxExpressHubLossShareMilliPermille176)
    return conflict(
        "loss_share_milli_permille",
        "airport_kind=express_hub:loss_share_milli_permille=" +
            std::to_string(link.loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxExpressHubLossShareMilliPermille176));
  if (link.radar_coverage_milli_km >= 0 &&
      link.radar_coverage_milli_km <
          airport.service_span_milli_km &&
      airport.service_span_milli_km >=
          kMinAirportLengthMilliKm176 &&
      airport.service_span_milli_km <=
          kMaxAirportLengthMilliKm176)
    return conflict(
        "radar_coverage_milli_km",
        "radar_coverage_milli_km=" +
            std::to_string(link.radar_coverage_milli_km) +
            ":service_span_milli_km=" +
            std::to_string(airport.service_span_milli_km) +
            ":expected=rating_at_least_nominal");
  if (link.checkpoint_count_milli % 1000 != 0)
    return conflict(
        "checkpoint_count_milli",
        "checkpoint_count_milli=" +
            std::to_string(link.checkpoint_count_milli) +
            ":expected=whole_checkpoints");
  const Node176* from = airport.find_node(link.from_node);
  const Node176* to = airport.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind176::PassengerRoute &&
        from->kind != NodeKind176::Terminal &&
        to->kind != NodeKind176::Terminal)
      return conflict(
          "kind",
          "kind=passenger_route:from_kind=" +
              std::string(node_kind_name176(from->kind)) +
              ":to_kind=" + node_kind_name176(to->kind) +
              ":expected=terminal_node_at_an_end");
    if (link.kind == LinkKind176::FuelRoute &&
        from->kind != NodeKind176::Apron &&
        from->kind != NodeKind176::FuelFarm &&
        to->kind != NodeKind176::Apron &&
        to->kind != NodeKind176::FuelFarm)
      return conflict(
          "kind",
          "kind=fuel_route:from_kind=" +
              std::string(node_kind_name176(from->kind)) +
              ":to_kind=" + node_kind_name176(to->kind) +
              ":expected=apron_or_fuel_farm_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored transfer_loss disagrees with flow times
// transfer_loss share; empty when it agrees within ten
// percent plus 1000 milli t/day.
inline std::string transfer_loss_conflict176(
    const Link176& link, std::string* field) {
  const std::int64_t expected =
      expected_transfer_loss176(link);
  const std::int64_t tolerance =
      1000 + (expected > 0 ? expected / 10 : 0);
  const std::int64_t delta =
      link.transfer_loss_milli_t_day > expected
          ? link.transfer_loss_milli_t_day - expected
          : expected - link.transfer_loss_milli_t_day;
  if (delta <= tolerance) {
    field->clear();
    return "";
  }
  *field = "transfer_loss_milli_t_day";
  return "transfer_loss_milli_t_day=" +
         std::to_string(link.transfer_loss_milli_t_day) +
         ":load_times_loss_share=" +
         std::to_string(expected) +
         ":tolerance=" + std::to_string(tolerance);
}
inline std::string link_signature176(
    const Link176& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name176(link.kind) + "|" +
         aircraft_name176(link.aircraft) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.checkpoint_count_milli) + "|" +
         std::to_string(link.airfield_section_milli_m2) + "|" +
         std::to_string(link.radar_coverage_milli_km) + "|" +
         std::to_string(link.loss_share_milli_permille) + "|" +
         std::to_string(link.cargo_flow_milli_t_day) + "|" +
         std::to_string(link.throughput_capacity_milli_t_day) + "|" +
         std::to_string(link.transfer_loss_milli_t_day);
}
}  // namespace detail

inline std::vector<Diagnostic176> diagnostics176(
    const State176& state) {
  std::vector<Diagnostic176> out;
  if (state.airports.size() > state.capacity) {
    out.push_back(detail::make_diagnostic176(
        DiagnosticKind176::CapacityExceeded, "airports",
        "airports", "capacity", state.airports.size(), 0,
        "airports=" + std::to_string(state.airports.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_airports;
  for (std::size_t i = 0; i < state.airports.size(); ++i) {
    const Airport176& airport = state.airports[i];
    if (!seen_airports.insert(airport.id).second) {
      out.push_back(detail::make_diagnostic176(
          DiagnosticKind176::DuplicateAirportId, "airport",
          airport.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank176(airport.name)) {
      out.push_back(detail::make_diagnostic176(
          DiagnosticKind176::EmptyAirportName, "airport",
          airport.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain176& domain :
         detail::airport_domains176(airport)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic176(
          DiagnosticKind176::ParameterOutOfRange, "airport",
          airport.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::airport_kind_conflict176(airport, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic176(
          DiagnosticKind176::AirportKindConflict, "airport",
          airport.id, conflict_field, i, 0,
          std::string("airport_kind=") +
              airport_kind_name176(airport.kind) + ":" +
              conflict));
    }
    if (cargo_residual176(airport) != 0) {
      out.push_back(detail::make_diagnostic176(
          DiagnosticKind176::CargoImbalance, "airport",
          airport.id, "cargo_inbound_milli_t_day", i, 0,
          "cargo_inbound_milli_t_day=" +
              std::to_string(airport.cargo_inbound_milli_t_day) +
              ":cargo_outbound_milli_t_day=" +
              std::to_string(airport.cargo_outbound_milli_t_day) +
              ":cargo_losses_milli_t_day=" +
              std::to_string(
                  airport.cargo_losses_milli_t_day) +
              ":residual=" +
              std::to_string(cargo_residual176(airport)) +
              ":expected=supply_equals_cargo_outbound_plus_losses"));
    }
    if (airport.daily_payload_demand_milli_t >
        airport.daily_runway_capacity_milli_t) {
      out.push_back(detail::make_diagnostic176(
          DiagnosticKind176::CapacityExceeded, "airport",
          airport.id, "daily_runway_capacity_milli_t", i, 0,
          "daily_payload_demand_milli_t=" +
              std::to_string(
                  airport.daily_payload_demand_milli_t) +
              ":daily_runway_capacity_milli_t=" +
              std::to_string(
                  airport.daily_runway_capacity_milli_t)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node176& node : airport.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < airport.nodes.size(); ++s) {
      const Node176& node = airport.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::DuplicateNodeId, "node",
            airport.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain176& domain :
           detail::node_domains176(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::ParameterOutOfRange, "node",
            airport.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree176(airport, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::IsolatedNode, "node", airport.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name176(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind176::Taxiway &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::TopologyConflict, "node",
            airport.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=taxiway:degree=" +
                std::to_string(degree) +
                ":expected=taxiway_degree_one"));
      } else if (node.kind == NodeKind176::Tower &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::TopologyConflict, "node",
            airport.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=tower:degree=" +
                std::to_string(degree) +
                ":expected=tower_degree_at_least_two"));
      }
      // Net cargo flow sign must agree with the node kind:
      // runway >= 0, cargo_terminal <= 0, passive
      // exactly 0, hangar either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind176::Runway &&
          node.kind != NodeKind176::CargoTerminal &&
          node.kind != NodeKind176::Hangar;
      if ((node.kind == NodeKind176::Runway &&
           node.net_cargo_flow_milli_t_day < 0) ||
          (node.kind == NodeKind176::CargoTerminal &&
           node.net_cargo_flow_milli_t_day > 0) ||
          (passive && node.net_cargo_flow_milli_t_day != 0)) {
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::TopologyConflict, "node",
            airport.id, node.id + ":net_cargo_flow_milli_t_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name176(node.kind) +
                ":net_cargo_flow_milli_t_day=" +
                std::to_string(node.net_cargo_flow_milli_t_day) +
                ":expected=net_flow_sign_matches_kind"));
      }
      if (node.net_cargo_flow_milli_t_day >
              node.throughput_capacity_milli_t_day ||
          node.net_cargo_flow_milli_t_day <
              -node.throughput_capacity_milli_t_day) {
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::CapacityExceeded, "node",
            airport.id, node.id + ":throughput_capacity_milli_t_day",
            i, s,
            "node=" + node.id + ":net_cargo_flow_milli_t_day=" +
                std::to_string(node.net_cargo_flow_milli_t_day) +
                ":throughput_capacity_milli_t_day=" +
                std::to_string(node.throughput_capacity_milli_t_day)));
      }
      if (node.kind != NodeKind176::Hangar &&
          (node.stored_cargo_milli_t != 0 ||
           node.storage_capacity_milli_t != 0)) {
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::TopologyConflict, "node",
            airport.id, node.id + ":stored_cargo_milli_t",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name176(node.kind) +
                ":stored_cargo_milli_t=" +
                std::to_string(node.stored_cargo_milli_t) +
                ":storage_capacity_milli_t=" +
                std::to_string(
                    node.storage_capacity_milli_t) +
                ":expected=hangar_node_only"));
      }
      if (node.kind == NodeKind176::Hangar &&
          node.net_cargo_flow_milli_t_day != 0 &&
          node.storage_capacity_milli_t == 0) {
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::TopologyConflict, "node",
            airport.id, node.id + ":storage_capacity_milli_t",
            i, s,
            "node=" + node.id +
                ":kind=hangar:net_cargo_flow_milli_t_day=" +
                std::to_string(node.net_cargo_flow_milli_t_day) +
                ":storage_capacity_milli_t=0"
                ":expected=storage_capacity_for_net_flow"));
      }
      if (node.stored_cargo_milli_t >
          node.storage_capacity_milli_t) {
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::CapacityExceeded, "node",
            airport.id, node.id + ":storage_capacity_milli_t",
            i, s,
            "node=" + node.id +
                ":stored_cargo_milli_t=" +
                std::to_string(node.stored_cargo_milli_t) +
                ":storage_capacity_milli_t=" +
                std::to_string(
                    node.storage_capacity_milli_t)));
      }
      // Cargo definition agreement, dwell,
      // overstock and temperature window.
      const bool hangar =
          node.kind == NodeKind176::Hangar;
      if ((hangar && node.cargo == Cargo176::Empty) ||
          (!hangar && node.cargo != Cargo176::Empty) ||
          (hangar &&
           (node.handling_stage_milli < 1000 ||
            node.handling_need_milli_t_day <= 0 ||
            node.reefer_need_milli_hours_day <= 0)) ||
          (!hangar &&
           (node.handling_stage_milli != 0 ||
            node.handling_need_milli_t_day != 0 ||
            node.reefer_need_milli_hours_day != 0))) {
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::TopologyConflict, "node",
            airport.id, node.id + ":cargo", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name176(node.kind) +
                ":cargo=" + cargo_name176(node.cargo) +
                ":handling_stage_milli=" +
                std::to_string(node.handling_stage_milli) +
                ":handling_need_milli_t_day=" +
                std::to_string(
                    node.handling_need_milli_t_day) +
                ":reefer_need_milli_hours_day=" +
                std::to_string(
                    node.reefer_need_milli_hours_day) +
                ":expected=cargo_definition_matches_kind"));
      }
      if (hangar && node.cargo != Cargo176::Empty &&
          node.handling_need_milli_t_day > 0 &&
          node.slot_share_milli_permille <
              node.handling_need_milli_t_day *
                  kDwellPerHandlingNeed176) {
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::DwellRisk, "node", airport.id,
            node.id + ":slot_share_milli_permille", i, s,
            "node=" + node.id +
                ":cargo=" + cargo_name176(node.cargo) +
                ":slot_share_milli_permille=" +
                std::to_string(
                    node.slot_share_milli_permille) +
                ":handling_need_milli_t_day=" +
                std::to_string(
                    node.handling_need_milli_t_day) +
                ":expected=slot_share_at_least_twenty_per_"
                "handling_need"));
      }
      // Overstock: stored cargo above 900 permille
      // of storage capacity; high_value cargo and
      // express_hub airports are exempt.
      if (hangar && node.cargo != Cargo176::Empty &&
          node.cargo != Cargo176::HighValue &&
          airport.kind != AirportKind176::ExpressHub &&
          node.storage_capacity_milli_t > 0 &&
          node.stored_cargo_milli_t * 1000 >
              kOverstockStoragePermille176 *
                  node.storage_capacity_milli_t) {
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::OverstockRisk, "node", airport.id,
            node.id + ":stored_cargo_milli_t", i, s,
            "node=" + node.id +
                ":cargo=" + cargo_name176(node.cargo) +
                ":stored_cargo_milli_t=" +
                std::to_string(node.stored_cargo_milli_t) +
                ":storage_capacity_milli_t=" +
                std::to_string(
                    node.storage_capacity_milli_t) +
                ":expected=stored_at_most_900_permille_of_"
                "storage_capacity_or_high_value_or_"
                "express_hub_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (hangar && node.cargo != Cargo176::Empty &&
           (airport.temperature_milli_c <
                node.temp_min_milli_c ||
            airport.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::TemperatureConflict, "node",
            airport.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":cargo=" + cargo_name176(node.cargo) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":airport_temperature_milli_c=" +
                std::to_string(airport.temperature_milli_c) +
                ":expected=ambient_inside_cargo_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < airport.links.size(); ++s) {
      const Link176& link = airport.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::DuplicateLink, "link",
            airport.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature176(link))
               .second) {
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::DuplicateLink, "link",
            airport.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain176& domain :
           detail::link_domains176(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::ParameterOutOfRange, "link",
            airport.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict176(airport, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::TopologyConflict, "link",
            airport.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::transfer_loss_conflict176(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::TransferLossConflict, "link",
            airport.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.cargo_flow_milli_t_day >
          link.throughput_capacity_milli_t_day) {
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::CapacityExceeded, "link",
            airport.id,
            link.id + ":throughput_capacity_milli_t_day", i, s,
            "link=" + link.id +
                ":cargo_flow_milli_t_day=" +
                std::to_string(link.cargo_flow_milli_t_day) +
                ":throughput_capacity_milli_t_day=" +
                std::to_string(
                    link.throughput_capacity_milli_t_day)));
      }
      const bool from_missing =
          node_ids.find(link.from_node) == node_ids.end();
      const bool to_missing =
          node_ids.find(link.to_node) == node_ids.end();
      if (from_missing || to_missing) {
        out.push_back(detail::make_diagnostic176(
            DiagnosticKind176::DanglingNode, "link",
            airport.id,
            link.id + ":" +
                (from_missing ? "from_node" : "to_node"),
            i, s,
            "link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node +
                ":expected=node_id_in_airport"));
      }
    }
    const std::size_t components = component_count176(airport);
    if (components > 1) {
      out.push_back(detail::make_diagnostic176(
          DiagnosticKind176::DisconnectedComponent, "airport",
          airport.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (airport.nodes.size() > state.max_nodes_per_airport) {
      out.push_back(detail::make_diagnostic176(
          DiagnosticKind176::CapacityExceeded, "airport",
          airport.id, "nodes", i, airport.nodes.size(),
          "nodes=" + std::to_string(airport.nodes.size()) +
              ":max_nodes_per_airport=" +
              std::to_string(state.max_nodes_per_airport)));
    }
    if (airport.links.size() >
        state.max_links_per_airport) {
      out.push_back(detail::make_diagnostic176(
          DiagnosticKind176::CapacityExceeded, "airport",
          airport.id, "links", i, airport.links.size(),
          "links=" +
              std::to_string(airport.links.size()) +
              ":max_links_per_airport=" +
              std::to_string(state.max_links_per_airport)));
    }
    const std::int64_t total = total_length176(airport);
    if (total > state.max_total_length_per_airport) {
      out.push_back(detail::make_diagnostic176(
          DiagnosticKind176::CapacityExceeded, "airport",
          airport.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_airport=" +
              std::to_string(state.max_total_length_per_airport)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count176(const State176& state) {
  return diagnostics176(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, airport_kind conflict, flow imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason176(
    const State176& state, const std::string& airport_id) {
  std::size_t rows = 0;
  for (const Airport176& row : state.airports)
    if (row.id == airport_id) ++rows;
  if (rows > 1) return "DuplicateAirportId";
  for (const Diagnostic176& diagnostic :
       diagnostics176(state)) {
    if (diagnostic.subject != airport_id) continue;
    if (diagnostic.kind == DiagnosticKind176::EmptyAirportName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind176::DuplicateAirportId)
      continue;
    return diagnostic_kind_name176(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct AirportEvaluation176 {
  std::string airport_id;
  bool known = false;
  bool withheld = true;
  AirportKind176 kind = AirportKind176::Domestic;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t tower_count = 0;
  std::size_t runway_count = 0;
  std::size_t cargo_terminal_count = 0;
  std::size_t hangar_count = 0;
  std::int64_t total_net_cargo_flow_milli_t_day = 0;
  std::int64_t total_stored_cargo_milli_t = 0;
  std::int64_t total_storage_capacity_milli_t = 0;
  std::int64_t storage_fill_permille = 0;
  std::int64_t mean_handling_stage_milli = 0;
  std::int64_t total_handling_need_milli_t_day = 0;
  std::int64_t mean_reefer_need_milli_hours_day = 0;
  std::size_t distinct_node_kind_count = 0;
  std::size_t distinct_link_kind_count = 0;
  std::size_t distinct_aircraft_count = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_link_cargo_flow_milli_t_day = 0;
  std::int64_t total_link_throughput_capacity_milli_t_day = 0;
  std::int64_t mean_radar_coverage_milli_km = 0;
  std::int64_t mean_checkpoint_count_milli = 0;
  std::int64_t cargo_residual_milli_t_day = 0;
  std::int64_t demand_ratio_permille = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t health_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline AirportEvaluation176 evaluate_airport176(
    const State176& state, const std::string& airport_id) {
  AirportEvaluation176 evaluation;
  evaluation.airport_id = airport_id;
  const Airport176* airport = state.find_airport(airport_id);
  if (airport == nullptr) {
    evaluation.status = detail::err176(
        "EvaluationWithheld",
        "airport=" + airport_id + ":reason=UnknownAirport");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = airport->kind;
  evaluation.node_count = distinct_nodes176(*airport).size();
  evaluation.link_count =
      distinct_links176(*airport).size();
  evaluation.component_count = component_count176(*airport);
  evaluation.tower_count =
      node_kind_count176(*airport, NodeKind176::Tower);
  evaluation.runway_count =
      node_kind_count176(*airport, NodeKind176::Runway);
  evaluation.cargo_terminal_count =
      node_kind_count176(*airport, NodeKind176::CargoTerminal);
  evaluation.hangar_count =
      node_kind_count176(*airport, NodeKind176::Hangar);
  for (const Node176* node : distinct_nodes176(*airport)) {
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
  evaluation.mean_handling_stage_milli =
      mean_handling_stage176(*airport);
  evaluation.total_handling_need_milli_t_day =
      total_handling_need176(*airport);
  evaluation.mean_reefer_need_milli_hours_day =
      mean_reefer_need176(*airport);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count176(*airport);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count176(*airport);
  evaluation.distinct_aircraft_count =
      distinct_aircraft_count176(*airport);
  evaluation.total_length_milli_km = total_length176(*airport);
  evaluation.total_link_cargo_flow_milli_t_day =
      total_link_cargo_flow176(*airport);
  evaluation.total_link_throughput_capacity_milli_t_day =
      total_link_throughput_capacity176(*airport);
  evaluation.mean_radar_coverage_milli_km =
      mean_radar_coverage176(*airport);
  evaluation.mean_checkpoint_count_milli =
      mean_checkpoint_count176(*airport);
  evaluation.cargo_residual_milli_t_day =
      cargo_residual176(*airport);
  evaluation.demand_ratio_permille =
      demand_ratio_permille176(*airport);
  evaluation.connectivity_permille =
      connectivity_permille176(*airport);
  evaluation.health_permille = health_permille176(*airport);
  const std::string reason =
      detail::withheld_reason176(state, airport_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err176(
        "EvaluationWithheld",
        "airport=" + airport_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct AirportRow176 {
  std::string airport_id;
  std::string name;
  std::string kind;
  std::int64_t airfield_area_milli_m2 = 0;
  std::int64_t firefighting_capacity_milli_kw = 0;
  std::int64_t daily_payload_demand_milli_t = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t cargo_terminal_count = 0;
  std::int64_t mean_handling_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<AirportRow176> airport_rows176(
    const State176& state) {
  const std::vector<Diagnostic176> diagnostics =
      diagnostics176(state);
  std::vector<AirportRow176> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.airports.size(); ++i) {
    const Airport176& airport = state.airports[i];
    AirportRow176 row;
    row.airport_id = airport.id;
    row.name = airport.name;
    row.kind = airport_kind_name176(airport.kind);
    row.airfield_area_milli_m2 = airport.airfield_area_milli_m2;
    row.firefighting_capacity_milli_kw = airport.firefighting_capacity_milli_kw;
    row.daily_payload_demand_milli_t =
        airport.daily_payload_demand_milli_t;
    row.node_count = distinct_nodes176(airport).size();
    row.link_count = distinct_links176(airport).size();
    row.cargo_terminal_count =
        node_kind_count176(airport, NodeKind176::CargoTerminal);
    row.mean_handling_stage_milli =
        mean_handling_stage176(airport);
    row.connectivity_permille =
        connectivity_permille176(airport);
    row.demand_ratio_permille =
        demand_ratio_permille176(airport);
    row.status = "ok";
    for (const Diagnostic176& diagnostic : diagnostics) {
      if (diagnostic.subject == airport.id &&
          diagnostic.index == i &&
          diagnostic.entity != "airports") {
        row.status = diagnostic_kind_name176(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(airport.id).second && row.status == "ok")
      row.status = "DuplicateAirportId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow176 {
  std::string airport_id;
  std::string link_id;
  std::string kind;
  std::string aircraft;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 0;
  std::int64_t radar_coverage_milli_km = 0;
  std::int64_t cargo_flow_milli_t_day = 0;
  std::string status;
};

inline std::vector<LinkRow176> link_rows176(
    const State176& state) {
  const std::vector<Diagnostic176> diagnostics =
      diagnostics176(state);
  std::vector<LinkRow176> rows;
  std::set<std::string> seen_airports;
  for (std::size_t i = 0; i < state.airports.size(); ++i) {
    const Airport176& airport = state.airports[i];
    const bool duplicate_airport =
        !seen_airports.insert(airport.id).second;
    for (std::size_t s = 0; s < airport.links.size(); ++s) {
      const Link176& link = airport.links[s];
      LinkRow176 row;
      row.airport_id = airport.id;
      row.link_id = link.id;
      row.kind = link_kind_name176(link.kind);
      row.aircraft = aircraft_name176(link.aircraft);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.radar_coverage_milli_km = link.radar_coverage_milli_km;
      row.cargo_flow_milli_t_day = link.cargo_flow_milli_t_day;
      row.status = duplicate_airport ? "DuplicateAirportId"
                                     : "ok";
      if (!duplicate_airport) {
        for (const Diagnostic176& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == airport.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name176(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow176 {
  std::string airport_id;
  std::string node_id;
  std::string kind;
  std::string cargo;
  std::int64_t handling_stage_milli = 0;
  std::int64_t slot_share_milli_permille = 0;
  std::int64_t handling_need_milli_t_day = 0;
  std::int64_t reefer_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow176> node_rows176(
    const State176& state) {
  const std::vector<Diagnostic176> diagnostics =
      diagnostics176(state);
  std::vector<NodeRow176> rows;
  std::set<std::string> seen_airports;
  for (std::size_t i = 0; i < state.airports.size(); ++i) {
    const Airport176& airport = state.airports[i];
    const bool duplicate_airport =
        !seen_airports.insert(airport.id).second;
    for (std::size_t s = 0; s < airport.nodes.size(); ++s) {
      const Node176& node = airport.nodes[s];
      NodeRow176 row;
      row.airport_id = airport.id;
      row.node_id = node.id;
      row.kind = node_kind_name176(node.kind);
      row.cargo = cargo_name176(node.cargo);
      row.handling_stage_milli = node.handling_stage_milli;
      row.slot_share_milli_permille =
          node.slot_share_milli_permille;
      row.handling_need_milli_t_day =
          node.handling_need_milli_t_day;
      row.reefer_need_milli_hours_day =
          node.reefer_need_milli_hours_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_airport ? "DuplicateAirportId"
                                     : "ok";
      if (!duplicate_airport) {
        for (const Diagnostic176& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == airport.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name176(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary176 {
  std::size_t airport_count = 0;
  std::size_t distinct_airport_count = 0;
  std::size_t node_count = 0;     // distinct airports/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct airports (a
  // withheld airport still contributes its authored
  // numbers here, as in road167; the per-airport
  // evaluation is what withholds).
  std::int64_t total_daily_payload_demand_milli_t = 0;
  std::int64_t mean_daily_payload_demand_milli_t = 0;
  std::int64_t total_airfield_area_milli_m2 = 0;
  std::int64_t mean_airfield_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_cargo_outbound_milli_t_day = 0;
  std::int64_t total_cargo_inbound_milli_t_day = 0;
  std::int64_t total_cargo_losses_milli_t_day = 0;
  std::int64_t total_stored_cargo_milli_t = 0;
  std::int64_t total_storage_capacity_milli_t = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t cargo_terminal_count = 0;
  std::size_t hangar_count = 0;
  std::int64_t mean_handling_stage_milli = 0;
  std::int64_t total_handling_need_milli_t_day = 0;
  std::size_t withheld_airport_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t airport_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary176 summary176(const State176& state) {
  Summary176 summary;
  summary.airport_count = state.airports.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t handling_stage_sum = 0;
  std::set<std::string> seen;
  for (const Airport176& airport : state.airports) {
    if (!seen.insert(airport.id).second) continue;
    ++summary.distinct_airport_count;
    summary.node_count += distinct_nodes176(airport).size();
    summary.link_count +=
        distinct_links176(airport).size();
    summary.total_daily_payload_demand_milli_t +=
        airport.daily_payload_demand_milli_t;
    summary.total_airfield_area_milli_m2 +=
        airport.airfield_area_milli_m2;
    summary.total_length_milli_km += total_length176(airport);
    summary.total_cargo_outbound_milli_t_day +=
        airport.cargo_outbound_milli_t_day;
    summary.total_cargo_inbound_milli_t_day +=
        airport.cargo_inbound_milli_t_day;
    summary.total_cargo_losses_milli_t_day +=
        airport.cargo_losses_milli_t_day;
    for (const Node176* node : distinct_nodes176(airport)) {
      summary.total_stored_cargo_milli_t +=
          node->stored_cargo_milli_t;
      summary.total_storage_capacity_milli_t +=
          node->storage_capacity_milli_t;
    }
    temperature_sum += airport.temperature_milli_c;
    connectivity_sum += connectivity_permille176(airport);
    summary.cargo_terminal_count +=
        node_kind_count176(airport, NodeKind176::CargoTerminal);
    summary.hangar_count +=
        node_kind_count176(airport, NodeKind176::Hangar);
    summary.total_handling_need_milli_t_day +=
        total_handling_need176(airport);
    for (const Node176* node : distinct_nodes176(airport))
      if (node->kind == NodeKind176::Hangar)
        handling_stage_sum += node->handling_stage_milli;
    if (evaluate_airport176(state, airport.id).withheld)
      ++summary.withheld_airport_count;
  }
  if (summary.distinct_airport_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_airport_count);
    summary.mean_daily_payload_demand_milli_t =
        summary.total_daily_payload_demand_milli_t / distinct;
    summary.mean_airfield_area_milli_m2 =
        summary.total_airfield_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.hangar_count > 0)
    summary.mean_handling_stage_milli =
        handling_stage_sum /
        static_cast<std::int64_t>(summary.hangar_count);
  const std::vector<Diagnostic176> diagnostics =
      diagnostics176(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic176& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind176::CapacityExceeded)
      ++summary.capacity_count;
    else if (diagnostic.entity == "link")
      ++summary.link_diag_count;
    else if (diagnostic.entity == "node")
      ++summary.node_diag_count;
    else
      ++summary.airport_diag_count;
  }
  summary.status = diagnostics.empty() ? "ok" : "diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Eleven airport rows / ten distinct, 60 distinct
// nodes, 50 distinct links, exactly six
// diagnostics: broken_link authors a zero length
// on its trunk_route link (ParameterOutOfRange);
// windowless_regional authors a service-window
// share under the regional window
// (AirportKindConflict); imbalanced_domestic
// authors cargo inbound above cargo outbound
// plus cargo losses (CargoImbalance);
// dangling_domestic authors a air_route link
// into a node that does not
// exist (DanglingNode); disconnected_domestic
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_international row stands last
// (DuplicateAirportId). north_international,
// coastal_domestic, harbor_regional,
// river_cargo_hub and express_hub_field are clean.
// Known total daily payload demand 380000000
// milli t, mean daily cargo demand 38000000,
// total airfield area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct airports; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the operating-window share
// into the regional window, rebalances
// cargo outbound to cargo inbound minus cargo losses
// losses, repoints the dangling air_route at
// the runway node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten airports, 60 nodes, 51 links,
// total length 219001 milli km, total
// cargo outbound 390000000 milli t per day,
// mean connectivity 856 permille.
inline State176 make_demo_state176() {
  State176 state;
  state.capacity = 64;
  state.max_nodes_per_airport = 128;
  state.max_links_per_airport = 256;
  state.max_total_length_per_airport = 100000000;

  // Standard six-node / five-link airport:
  // runway, fuel_farm, terminal,
  // cargo_terminal, hangar (general cargo,
  // stored handling stage),
  // hangar and taxiway nodes; trunk_route,
  // passenger_route, feeder_route (trunk_route outside
  // feeder_route airport kinds), connector and
  // air_route links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, AirportKind176 kind,
                           std::int64_t service_span,
                           std::int64_t area,
                           std::int64_t firefighting_capacity,
                           std::int64_t demand,
                           std::int64_t capacity,
                           std::int64_t inbound,
                           std::int64_t cargo_outbound,
                           std::int64_t cargo_losses,
                           std::int64_t operating_window,
                           std::int64_t temperature) {
    Airport176 airport = make_airport176(
        id, id, kind, service_span, area, firefighting_capacity, demand,
        capacity, inbound, cargo_outbound, cargo_losses, operating_window,
        temperature);
    const bool feeder_route_ok =
        kind == AirportKind176::Domestic ||
        kind == AirportKind176::Regional ||
        kind == AirportKind176::CargoHub ||
        kind == AirportKind176::Seaplane;
    const bool express_hub = kind == AirportKind176::ExpressHub;
    const std::int64_t share = express_hub ? 10000 : 20000;
    const std::int64_t transfer_loss = 1000000 * share / 1000000;
    const Aircraft176 main_aircraft =
        express_hub ? Aircraft176::ExpressAircraft
             : (kind == AirportKind176::International
                    ? Aircraft176::TankerAircraft
                    : Aircraft176::Freighter);
    const Aircraft176 connector_aircraft =
        express_hub ? Aircraft176::ExpressAircraft : Aircraft176::TankerAircraft;
    airport.nodes.push_back(make_node176(
        "runway_node", "Runway", NodeKind176::Runway,
        -12000000, 0, service_span, 5000000, 4000000));
    airport.nodes.push_back(make_node176(
        "fuel_farm_node", "Fuel farm", NodeKind176::FuelFarm,
        -4000000, 0, service_span, 6000000, 0));
    airport.nodes.push_back(make_node176(
        "terminal_node", "Terminal",
        NodeKind176::Terminal, 0, 0, service_span, 4000000, 0));
    airport.nodes.push_back(make_node176(
        "cargo_terminal", "Cargo terminal", NodeKind176::CargoTerminal, 6000000, 0,
        service_span, 3000000, -2500000));
    airport.nodes.push_back(make_node176(
        "hangar_node", "Hangar", NodeKind176::Hangar,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    airport.nodes.push_back(make_node176(
        "taxiway_node", "Taxiway", NodeKind176::Taxiway, 10000000,
        0, service_span, 1000000, 0));
    airport.links.push_back(make_link176(
        "inbound_trunk", "Runway trunk route", LinkKind176::TrunkRoute,
        main_aircraft, "runway_node", "fuel_farm_node", 12000, 2000,
        70000, service_span, share, 1000000, 2000000, transfer_loss));
    airport.links.push_back(make_link176(
        "passenger_route", "Passenger route",
        LinkKind176::PassengerRoute,
        express_hub ? Aircraft176::ExpressAircraft : Aircraft176::TugAircraft,
        "fuel_farm_node", "terminal_node", 2000, 2000, 70000, service_span,
        share, 1000000, 2000000, transfer_loss));
    airport.links.push_back(make_link176(
        "cargo_terminal_feed", "Cargo terminal feed",
        feeder_route_ok ? LinkKind176::FeederRoute : LinkKind176::TrunkRoute,
        main_aircraft, "terminal_node", "cargo_terminal", 5000, 2000,
        70000, service_span, share, 1000000, 2000000, transfer_loss));
    airport.links.push_back(make_link176(
        "hangar_tie", "Hangar connector", LinkKind176::Connector,
        connector_aircraft, "fuel_farm_node", "hangar_node", 3000, 2000,
        70000, service_span, share, 1000000, 2000000, transfer_loss));
    airport.links.push_back(make_link176(
        "taxiway_air_route", "Taxiway air route", LinkKind176::AirRoute,
        express_hub ? Aircraft176::ExpressAircraft
             : (kind == AirportKind176::International
                    ? Aircraft176::Airliner
                    : Aircraft176::Freighter),
        "cargo_terminal", "taxiway_node", 1000, 2000, 70000, service_span,
        share, 1000000, 2000000, transfer_loss));
    return airport;
  };

  Airport176 north = standard(
      "north_international", AirportKind176::International, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Airport176 city = standard(
      "coastal_domestic", AirportKind176::Domestic, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Airport176 campus = standard(
      "harbor_regional", AirportKind176::Regional, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Airport176 village = standard(
      "river_cargo_hub", AirportKind176::CargoHub, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Airport176 express_hub_field = standard(
      "express_hub_field", AirportKind176::ExpressHub, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Airport176 broken = standard(
      "broken_link", AirportKind176::Domestic, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Airport176 windowless = standard(
      "windowless_regional", AirportKind176::Regional, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Airport176 imbalanced = standard(
      "imbalanced_domestic", AirportKind176::Domestic,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Airport176 dangling = standard(
      "dangling_domestic", AirportKind176::Domestic,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link176(
      "ghost_air_route", "Ghost air route", LinkKind176::AirRoute,
      Aircraft176::Freighter, "fuel_farm_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Airport176 split = standard(
      "disconnected_domestic", AirportKind176::Domestic,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: runway/fuel_farm/terminal and
  // cargo_terminal/hangar/taxiway (the
  // dangling airport carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "cargo_terminal";
  split.links[2].to_node = "hangar_node";
  split.links[3].from_node = "hangar_node";
  split.links[3].to_node = "taxiway_node";

  state.airports.push_back(north);
  state.airports.push_back(city);
  state.airports.push_back(campus);
  state.airports.push_back(village);
  state.airports.push_back(express_hub_field);
  state.airports.push_back(broken);
  state.airports.push_back(windowless);
  state.airports.push_back(imbalanced);
  state.airports.push_back(dangling);
  state.airports.push_back(split);
  state.airports.push_back(north);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte176(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text176(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte176(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text176(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte176(static_cast<unsigned char>(c)))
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
    if (safe_byte176(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines176(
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
inline std::vector<std::string> split_fields176(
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
inline bool field_value176(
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
inline bool parse_u64_176(const std::string& text,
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
inline bool parse_i64_176(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_176(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag176(const std::string& text, bool* out) {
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
inline std::string malformed176(const std::string& where) {
  return err176("Malformed", where);
}
inline bool airport_kind_from176(const std::string& name,
                             AirportKind176* out) {
  const AirportKind176 all[] = {
      AirportKind176::International,   AirportKind176::Domestic,
      AirportKind176::Regional, AirportKind176::CargoHub,
      AirportKind176::Military,     AirportKind176::ExpressHub,
      AirportKind176::Seaplane,    AirportKind176::MountainAirfield};
  for (AirportKind176 value : all)
    if (name == airport_kind_name176(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from176(const std::string& name,
                              NodeKind176* out) {
  const NodeKind176 all[] = {
      NodeKind176::Tower,    NodeKind176::Taxiway,
      NodeKind176::Terminal,      NodeKind176::Apron,
      NodeKind176::FuelFarm, NodeKind176::Runway,
      NodeKind176::CargoTerminal,      NodeKind176::Hangar};
  for (NodeKind176 value : all)
    if (name == node_kind_name176(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from176(const std::string& name,
                                 LinkKind176* out) {
  const LinkKind176 all[] = {
      LinkKind176::TrunkRoute, LinkKind176::FeederRoute,
      LinkKind176::Connector, LinkKind176::PassengerRoute,
      LinkKind176::FuelRoute,   LinkKind176::AirRoute};
  for (LinkKind176 value : all)
    if (name == link_kind_name176(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool aircraft_from176(const std::string& name,
                            Aircraft176* out) {
  const Aircraft176 all[] = {
      Aircraft176::Freighter, Aircraft176::TugAircraft,
      Aircraft176::TankerAircraft,  Aircraft176::Airliner,
      Aircraft176::ExpressAircraft,    Aircraft176::UtilityAircraft};
  for (Aircraft176 value : all)
    if (name == aircraft_name176(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool cargo_from176(const std::string& name,
                         Cargo176* out) {
  const Cargo176 all[] = {
      Cargo176::Empty,   Cargo176::General,
      Cargo176::HighValue,     Cargo176::Perishable,
      Cargo176::Frozen,  Cargo176::HazmatCargo,
      Cargo176::BulkLiquid, Cargo176::Oversize};
  for (Cargo176 value : all)
    if (name == cargo_name176(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link176(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed176(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_176(link.substr(prefix.size()), &parsed)) {
    *error = malformed176(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed176(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize176(const State176& state) {
  std::string out = "weftforge-airport176 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_nodes_per_airport=" +
         std::to_string(state.max_nodes_per_airport);
  out += " max_links_per_airport=" +
         std::to_string(state.max_links_per_airport);
  out += " max_total_length_per_airport=" +
         std::to_string(state.max_total_length_per_airport);
  out += "\n";
  out += "airports count=" +
         std::to_string(state.airports.size()) + "\n";
  for (const Airport176& airport : state.airports) {
    out += "airport id=" + airport.id;
    out += " name=" + detail::encode_text176(airport.name);
    out += " airport_kind=";
    out += airport_kind_name176(airport.kind);
    out += " service_span_milli_km=" +
           std::to_string(airport.service_span_milli_km);
    out += " airfield_area_milli_m2=" +
           std::to_string(airport.airfield_area_milli_m2);
    out += " firefighting_capacity_milli_kw=" +
           std::to_string(airport.firefighting_capacity_milli_kw);
    out += " daily_payload_demand_milli_t=" +
           std::to_string(airport.daily_payload_demand_milli_t);
    out += " daily_runway_capacity_milli_t=" +
           std::to_string(
               airport.daily_runway_capacity_milli_t);
    out += " cargo_inbound_milli_t_day=" +
           std::to_string(airport.cargo_inbound_milli_t_day);
    out += " cargo_outbound_milli_t_day=" +
           std::to_string(airport.cargo_outbound_milli_t_day);
    out += " cargo_losses_milli_t_day=" +
           std::to_string(airport.cargo_losses_milli_t_day);
    out += " operating_window_share_milli_permille=" +
           std::to_string(airport.operating_window_share_milli_permille);
    out += " temperature_milli_c=" +
           std::to_string(airport.temperature_milli_c);
    out += " nodes=" + std::to_string(airport.nodes.size());
    out += " links=" +
           std::to_string(airport.links.size());
    out += "\n";
    for (const Node176& node : airport.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text176(node.name);
      out += " kind=";
      out += node_kind_name176(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " slot_share_milli_permille=" +
             std::to_string(node.slot_share_milli_permille);
      out += " throughput_capacity_milli_t_day=" +
             std::to_string(node.throughput_capacity_milli_t_day);
      out += " net_cargo_flow_milli_t_day=" +
             std::to_string(node.net_cargo_flow_milli_t_day);
      out += " stored_cargo_milli_t=" +
             std::to_string(node.stored_cargo_milli_t);
      out += " storage_capacity_milli_t=" +
             std::to_string(node.storage_capacity_milli_t);
      out += " cargo=";
      out += cargo_name176(node.cargo);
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
    for (const Link176& link : airport.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text176(link.name);
      out += " kind=";
      out += link_kind_name176(link.kind);
      out += " aircraft=";
      out += aircraft_name176(link.aircraft);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " checkpoint_count_milli=" +
             std::to_string(link.checkpoint_count_milli);
      out += " airfield_section_milli_m2=" +
             std::to_string(link.airfield_section_milli_m2);
      out += " radar_coverage_milli_km=" +
             std::to_string(link.radar_coverage_milli_km);
      out += " loss_share_milli_permille=" +
             std::to_string(link.loss_share_milli_permille);
      out += " cargo_flow_milli_t_day=" +
             std::to_string(link.cargo_flow_milli_t_day);
      out += " throughput_capacity_milli_t_day=" +
             std::to_string(link.throughput_capacity_milli_t_day);
      out += " transfer_loss_milli_t_day=" +
             std::to_string(link.transfer_loss_milli_t_day);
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
inline std::string deserialize176(const std::string& text,
                                  State176* target) {
  if (target == nullptr)
    return detail::err176("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines176(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-airport176 1")
    return detail::malformed176("header");
  State176 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields176(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value176(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value176(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value176(fields, 3,
                                "max_nodes_per_airport",
                                &max_nodes) ||
        !detail::field_value176(fields, 4,
                                "max_links_per_airport",
                                &max_links) ||
        !detail::field_value176(
            fields, 5, "max_total_length_per_airport",
            &max_length))
      return detail::malformed176("settings");
    bool authored_only = false;
    if (!detail::parse_flag176(authored, &authored_only))
      return detail::malformed176("settings_authored_only");
    if (!authored_only)
      return detail::err176("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_176(capacity, &parsed) ||
        parsed > kMaxAirports176)
      return detail::malformed176("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_176(max_nodes, &parsed) ||
        parsed > kMaxNodesPerAirport176)
      return detail::malformed176("settings_max_nodes");
    candidate.max_nodes_per_airport =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_176(max_links, &parsed) ||
        parsed > kMaxLinksPerAirport176)
      return detail::malformed176("settings_max_links");
    candidate.max_links_per_airport =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_176(
            max_length, &candidate.max_total_length_per_airport))
      return detail::malformed176("settings_max_length");
  }
  std::size_t airport_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link176(next(), "airports",
                                     kMaxAirports176,
                                     &airport_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < airport_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields176(next());
    if (fields.size() != 16 || fields[0] != "airport")
      return detail::malformed176("airport_shape");
    Airport176 airport;
    std::string value;
    if (!detail::field_value176(fields, 1, "id", &airport.id))
      return detail::malformed176("airport_id_field");
    if (!detail::field_value176(fields, 2, "name", &value) ||
        !detail::decode_text176(value, &airport.name))
      return detail::malformed176("airport_name_escape");
    if (!detail::field_value176(fields, 3, "airport_kind",
                                &value) ||
        !detail::airport_kind_from176(value, &airport.kind))
      return detail::malformed176("airport_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value176(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_176(value, out);
    };
    if (!number(4, "service_span_milli_km",
                &airport.service_span_milli_km))
      return detail::malformed176("airport_service_span");
    if (!number(5, "airfield_area_milli_m2",
                &airport.airfield_area_milli_m2))
      return detail::malformed176("airport_site_area");
    if (!number(6, "firefighting_capacity_milli_kw",
                &airport.firefighting_capacity_milli_kw))
      return detail::malformed176("airport_annual_firefighting_capacity");
    if (!number(7, "daily_payload_demand_milli_t",
                &airport.daily_payload_demand_milli_t))
      return detail::malformed176("airport_daily_payload_demand");
    if (!number(8, "daily_runway_capacity_milli_t",
                &airport.daily_runway_capacity_milli_t))
      return detail::malformed176("airport_daily_runway_capacity");
    if (!number(9, "cargo_inbound_milli_t_day",
                &airport.cargo_inbound_milli_t_day))
      return detail::malformed176("airport_cargo_inbound");
    if (!number(10, "cargo_outbound_milli_t_day",
                &airport.cargo_outbound_milli_t_day))
      return detail::malformed176("airport_cargo_outbound");
    if (!number(11, "cargo_losses_milli_t_day",
                &airport.cargo_losses_milli_t_day))
      return detail::malformed176("airport_cargo_losses");
    if (!number(12, "operating_window_share_milli_permille",
                &airport.operating_window_share_milli_permille))
      return detail::malformed176("airport_operating_window_share");
    if (!number(13, "temperature_milli_c",
                &airport.temperature_milli_c))
      return detail::malformed176("airport_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value176(fields, 14, "nodes", &value) ||
        !detail::parse_u64_176(value, &node_count) ||
        node_count > kMaxNodesPerAirport176)
      return detail::malformed176("airport_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value176(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_176(value, &link_count) ||
        link_count > kMaxLinksPerAirport176)
      return detail::malformed176("airport_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields176(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed176("node_shape");
      Node176 node;
      if (!detail::field_value176(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed176("node_id_field");
      if (!detail::field_value176(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text176(value, &node.name))
        return detail::malformed176("node_name_escape");
      if (!detail::field_value176(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from176(value, &node.kind))
        return detail::malformed176("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value176(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_176(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed176("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed176("node_y");
      if (!node_number(6, "slot_share_milli_permille",
                       &node.slot_share_milli_permille))
        return detail::malformed176("node_slot_share");
      if (!node_number(7, "throughput_capacity_milli_t_day",
                       &node.throughput_capacity_milli_t_day))
        return detail::malformed176("node_flow_capacity");
      if (!node_number(8, "net_cargo_flow_milli_t_day",
                       &node.net_cargo_flow_milli_t_day))
        return detail::malformed176("node_net_flow");
      if (!node_number(9, "stored_cargo_milli_t",
                       &node.stored_cargo_milli_t))
        return detail::malformed176("node_stored_cargo");
      if (!node_number(10, "storage_capacity_milli_t",
                       &node.storage_capacity_milli_t))
        return detail::malformed176("node_storage_capacity");
      if (!detail::field_value176(node_fields, 11, "cargo",
                                  &value) ||
          !detail::cargo_from176(value, &node.cargo))
        return detail::malformed176("node_cargo");
      if (!node_number(12, "handling_stage_milli",
                       &node.handling_stage_milli))
        return detail::malformed176("node_handling_stage");
      if (!node_number(13, "handling_need_milli_t_day",
                       &node.handling_need_milli_t_day))
        return detail::malformed176("node_handling_need");
      if (!node_number(14, "reefer_need_milli_hours_day",
                       &node.reefer_need_milli_hours_day))
        return detail::malformed176("node_reefer_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed176("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed176("node_temp_max");
      airport.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields176(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed176("link_shape");
      Link176 link;
      if (!detail::field_value176(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed176("link_id_field");
      if (!detail::field_value176(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text176(value, &link.name))
        return detail::malformed176("link_name_escape");
      if (!detail::field_value176(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from176(value, &link.kind))
        return detail::malformed176("link_kind");
      if (!detail::field_value176(link_fields, 4, "aircraft",
                                  &value) ||
          !detail::aircraft_from176(value, &link.aircraft))
        return detail::malformed176("link_aircraft");
      if (!detail::field_value176(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed176("link_from_node_field");
      if (!detail::field_value176(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed176("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value176(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_176(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed176("link_length");
      if (!link_number(8, "checkpoint_count_milli",
                          &link.checkpoint_count_milli))
        return detail::malformed176("link_checkpoint_count");
      if (!link_number(9, "airfield_section_milli_m2",
                          &link.airfield_section_milli_m2))
        return detail::malformed176("link_section");
      if (!link_number(10, "radar_coverage_milli_km",
                          &link.radar_coverage_milli_km))
        return detail::malformed176("link_pressure_rating");
      if (!link_number(11, "loss_share_milli_permille",
                          &link.loss_share_milli_permille))
        return detail::malformed176("link_transfer_loss_share");
      if (!link_number(12, "cargo_flow_milli_t_day",
                          &link.cargo_flow_milli_t_day))
        return detail::malformed176("link_flow");
      if (!link_number(13, "throughput_capacity_milli_t_day",
                          &link.throughput_capacity_milli_t_day))
        return detail::malformed176("link_flow_capacity");
      if (!link_number(14, "transfer_loss_milli_t_day",
                          &link.transfer_loss_milli_t_day))
        return detail::malformed176("link_transfer_loss");
      airport.links.push_back(link);
    }
    candidate.airports.push_back(airport);
  }
  if (next() != "end") return detail::malformed176("missing_end");
  if (at != links.size()) return detail::malformed176("trailing");
  const std::string error = validate_state176(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity176(
    const Diagnostic176& diagnostic) {
  return std::string(diagnostic_kind_name176(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit176(State176* state,
                             State176 candidate) {
  const std::string error = validate_state176(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic176& diagnostic : diagnostics176(*state))
    ++before[diagnostic_identity176(diagnostic)];
  for (const Diagnostic176& diagnostic :
       diagnostics176(candidate)) {
    const std::string identity =
        diagnostic_identity176(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err176("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Airport176* mutable_airport176(State176* state,
                                      const std::string& id) {
  for (Airport176& airport : state->airports)
    if (airport.id == id) return &airport;
  return nullptr;
}
inline Node176* mutable_node176(Airport176* airport,
                                const std::string& node_id) {
  for (Node176& node : airport->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link176* mutable_link176(
    Airport176* airport, const std::string& link_id) {
  for (Link176& link : airport->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string airport_unknown176(const std::string& id) {
  return err176("AirportUnknown", "airport=" + id);
}
inline std::string node_unknown176(const std::string& id,
                                   const std::string& node_id) {
  return err176("NodeUnknown",
                "airport=" + id + ":node=" + node_id);
}
inline std::string link_unknown176(
    const std::string& id, const std::string& link_id) {
  return err176("LinkUnknown",
                "airport=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_airport176(State176* state,
                                  const Airport176& airport) {
  if (state == nullptr)
    return detail::err176("NullTarget", "add_airport");
  State176 candidate = *state;
  candidate.airports.push_back(airport);
  return detail::commit176(state, std::move(candidate));
}

inline std::string remove_airport176(State176* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err176("NullTarget", "remove_airport");
  if (state->find_airport(id) == nullptr)
    return detail::airport_unknown176(id);
  State176 candidate = *state;
  candidate.airports.erase(
      std::remove_if(candidate.airports.begin(),
                     candidate.airports.end(),
                     [&id](const Airport176& airport) {
                       return airport.id == id;
                     }),
      candidate.airports.end());
  return detail::commit176(state, std::move(candidate));
}

inline std::string rename_airport_id176(
    State176* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err176("NullTarget", "rename_airport_id");
  if (state->find_airport(id) == nullptr)
    return detail::airport_unknown176(id);
  State176 candidate = *state;
  detail::mutable_airport176(&candidate, id)->id = new_id;
  return detail::commit176(state, std::move(candidate));
}

inline std::string set_airport_name176(State176* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err176("NullTarget", "set_airport_name");
  if (state->find_airport(id) == nullptr)
    return detail::airport_unknown176(id);
  State176 candidate = *state;
  detail::mutable_airport176(&candidate, id)->name = name;
  return detail::commit176(state, std::move(candidate));
}

// Airport kind and every airport parameter atomically,
// so no intermediate AirportKindConflict or
// CargoImbalance is created.
inline std::string set_airport_params176(
    State176* state, const std::string& id, AirportKind176 kind,
    std::int64_t service_span_milli_km,
    std::int64_t airfield_area_milli_m2,
    std::int64_t firefighting_capacity_milli_kw,
    std::int64_t daily_payload_demand_milli_t,
    std::int64_t daily_runway_capacity_milli_t,
    std::int64_t cargo_inbound_milli_t_day,
    std::int64_t cargo_outbound_milli_t_day,
    std::int64_t cargo_losses_milli_t_day,
    std::int64_t operating_window_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err176("NullTarget", "set_airport_params");
  if (state->find_airport(id) == nullptr)
    return detail::airport_unknown176(id);
  State176 candidate = *state;
  Airport176* airport = detail::mutable_airport176(&candidate, id);
  airport->kind = kind;
  airport->service_span_milli_km = service_span_milli_km;
  airport->airfield_area_milli_m2 = airfield_area_milli_m2;
  airport->firefighting_capacity_milli_kw = firefighting_capacity_milli_kw;
  airport->daily_payload_demand_milli_t =
      daily_payload_demand_milli_t;
  airport->daily_runway_capacity_milli_t =
      daily_runway_capacity_milli_t;
  airport->cargo_inbound_milli_t_day = cargo_inbound_milli_t_day;
  airport->cargo_outbound_milli_t_day = cargo_outbound_milli_t_day;
  airport->cargo_losses_milli_t_day =
      cargo_losses_milli_t_day;
  airport->operating_window_share_milli_permille =
      operating_window_share_milli_permille;
  airport->temperature_milli_c = temperature_milli_c;
  return detail::commit176(state, std::move(candidate));
}

inline std::string add_node176(State176* state,
                               const std::string& airport_id,
                               const Node176& node) {
  if (state == nullptr)
    return detail::err176("NullTarget", "add_node");
  if (state->find_airport(airport_id) == nullptr)
    return detail::airport_unknown176(airport_id);
  State176 candidate = *state;
  detail::mutable_airport176(&candidate, airport_id)
      ->nodes.push_back(node);
  return detail::commit176(state, std::move(candidate));
}

inline std::string remove_node176(State176* state,
                                  const std::string& airport_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err176("NullTarget", "remove_node");
  const Airport176* airport = state->find_airport(airport_id);
  if (airport == nullptr)
    return detail::airport_unknown176(airport_id);
  if (airport->find_node(node_id) == nullptr)
    return detail::node_unknown176(airport_id, node_id);
  State176 candidate = *state;
  Airport176* target =
      detail::mutable_airport176(&candidate, airport_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node176& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit176(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same airport, in the
// same candidate.
inline std::string rename_node_id176(
    State176* state, const std::string& airport_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err176("NullTarget", "rename_node_id");
  const Airport176* airport = state->find_airport(airport_id);
  if (airport == nullptr)
    return detail::airport_unknown176(airport_id);
  if (airport->find_node(node_id) == nullptr)
    return detail::node_unknown176(airport_id, node_id);
  State176 candidate = *state;
  Airport176* target =
      detail::mutable_airport176(&candidate, airport_id);
  detail::mutable_node176(target, node_id)->id = new_id;
  for (Link176& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit176(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node176(State176* state,
                               const std::string& airport_id,
                               const Node176& node) {
  if (state == nullptr)
    return detail::err176("NullTarget", "set_node");
  const Airport176* airport = state->find_airport(airport_id);
  if (airport == nullptr)
    return detail::airport_unknown176(airport_id);
  if (airport->find_node(node.id) == nullptr)
    return detail::node_unknown176(airport_id, node.id);
  State176 candidate = *state;
  *detail::mutable_node176(
      detail::mutable_airport176(&candidate, airport_id),
      node.id) = node;
  return detail::commit176(state, std::move(candidate));
}

inline std::string add_link176(State176* state,
                                  const std::string& airport_id,
                                  const Link176& link) {
  if (state == nullptr)
    return detail::err176("NullTarget", "add_link");
  if (state->find_airport(airport_id) == nullptr)
    return detail::airport_unknown176(airport_id);
  State176 candidate = *state;
  detail::mutable_airport176(&candidate, airport_id)
      ->links.push_back(link);
  return detail::commit176(state, std::move(candidate));
}

inline std::string remove_link176(
    State176* state, const std::string& airport_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err176("NullTarget", "remove_link");
  const Airport176* airport = state->find_airport(airport_id);
  if (airport == nullptr)
    return detail::airport_unknown176(airport_id);
  if (airport->find_link(link_id) == nullptr)
    return detail::link_unknown176(airport_id, link_id);
  State176 candidate = *state;
  Airport176* target =
      detail::mutable_airport176(&candidate, airport_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link176& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit176(state, std::move(candidate));
}

inline std::string rename_link_id176(
    State176* state, const std::string& airport_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err176("NullTarget", "rename_link_id");
  const Airport176* airport = state->find_airport(airport_id);
  if (airport == nullptr)
    return detail::airport_unknown176(airport_id);
  if (airport->find_link(link_id) == nullptr)
    return detail::link_unknown176(airport_id, link_id);
  State176 candidate = *state;
  detail::mutable_link176(
      detail::mutable_airport176(&candidate, airport_id),
      link_id)
      ->id = new_id;
  return detail::commit176(state, std::move(candidate));
}

// Kind, aircraft, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or TransferLossConflict is
// created.
inline std::string set_link176(State176* state,
                                  const std::string& airport_id,
                                  const Link176& link) {
  if (state == nullptr)
    return detail::err176("NullTarget", "set_link");
  const Airport176* airport = state->find_airport(airport_id);
  if (airport == nullptr)
    return detail::airport_unknown176(airport_id);
  if (airport->find_link(link.id) == nullptr)
    return detail::link_unknown176(airport_id, link.id);
  State176 candidate = *state;
  *detail::mutable_link176(
      detail::mutable_airport176(&candidate, airport_id),
      link.id) = link;
  return detail::commit176(state, std::move(candidate));
}

inline std::string swap_link176(State176* state,
                                   const std::string& airport_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err176("NullTarget", "swap_link");
  const Airport176* airport = state->find_airport(airport_id);
  if (airport == nullptr)
    return detail::airport_unknown176(airport_id);
  if (airport->find_link(first_id) == nullptr)
    return detail::link_unknown176(airport_id, first_id);
  if (airport->find_link(second_id) == nullptr)
    return detail::link_unknown176(airport_id, second_id);
  State176 candidate = *state;
  Airport176* target =
      detail::mutable_airport176(&candidate, airport_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit176(state, std::move(candidate));
}

inline std::string set_capacity176(State176* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err176("NullTarget", "set_capacity");
  State176 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit176(state, std::move(candidate));
}

inline std::string set_limits176(
    State176* state, std::size_t max_nodes_per_airport,
    std::size_t max_links_per_airport,
    std::int64_t max_total_length_per_airport) {
  if (state == nullptr)
    return detail::err176("NullTarget", "set_limits");
  State176 candidate = *state;
  candidate.max_nodes_per_airport = max_nodes_per_airport;
  candidate.max_links_per_airport = max_links_per_airport;
  candidate.max_total_length_per_airport =
      max_total_length_per_airport;
  return detail::commit176(state, std::move(candidate));
}

inline std::string load_demo176(State176* state) {
  if (state == nullptr)
    return detail::err176("NullTarget", "load_demo");
  State176 candidate = make_demo_state176();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear176(State176* state) {
  if (state == nullptr)
    return detail::err176("NullTarget", "clear");
  State176 candidate = *state;
  candidate.airports.clear();
  return detail::commit176(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a airport_kind clamp unbalancing flow, a
// link clamp breaking loss time, a connector
// landing on a taxiway) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* airport_field176(
    Airport176* airport, const std::string& field) {
  if (field == "service_span_milli_km")
    return &airport->service_span_milli_km;
  if (field == "airfield_area_milli_m2")
    return &airport->airfield_area_milli_m2;
  if (field == "firefighting_capacity_milli_kw")
    return &airport->firefighting_capacity_milli_kw;
  if (field == "daily_payload_demand_milli_t")
    return &airport->daily_payload_demand_milli_t;
  if (field == "daily_runway_capacity_milli_t")
    return &airport->daily_runway_capacity_milli_t;
  if (field == "cargo_inbound_milli_t_day")
    return &airport->cargo_inbound_milli_t_day;
  if (field == "cargo_outbound_milli_t_day")
    return &airport->cargo_outbound_milli_t_day;
  if (field == "cargo_losses_milli_t_day")
    return &airport->cargo_losses_milli_t_day;
  if (field == "operating_window_share_milli_permille")
    return &airport->operating_window_share_milli_permille;
  if (field == "temperature_milli_c")
    return &airport->temperature_milli_c;
  return nullptr;
}
inline std::int64_t* node_field176(Node176* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "slot_share_milli_permille")
    return &node->slot_share_milli_permille;
  if (field == "throughput_capacity_milli_t_day")
    return &node->throughput_capacity_milli_t_day;
  if (field == "net_cargo_flow_milli_t_day")
    return &node->net_cargo_flow_milli_t_day;
  if (field == "stored_cargo_milli_t")
    return &node->stored_cargo_milli_t;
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
inline std::int64_t* link_field176(
    Link176* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "checkpoint_count_milli")
    return &link->checkpoint_count_milli;
  if (field == "airfield_section_milli_m2") return &link->airfield_section_milli_m2;
  if (field == "radar_coverage_milli_km")
    return &link->radar_coverage_milli_km;
  if (field == "loss_share_milli_permille")
    return &link->loss_share_milli_permille;
  if (field == "cargo_flow_milli_t_day")
    return &link->cargo_flow_milli_t_day;
  if (field == "throughput_capacity_milli_t_day")
    return &link->throughput_capacity_milli_t_day;
  if (field == "transfer_loss_milli_t_day")
    return &link->transfer_loss_milli_t_day;
  return nullptr;
}
// Rebalance authored cargo exactly: cargo outbound
// use takes cargo inbound minus cargo losses;
// cargo losses above cargo inbound are trimmed to
// cargo inbound with zero cargo outbound.
inline void rebalance_cargo176(Airport176* airport) {
  airport->cargo_inbound_milli_t_day = clamp176(
      airport->cargo_inbound_milli_t_day, 0,
      kMaxCargoMilliTDay176);
  airport->cargo_losses_milli_t_day = clamp176(
      airport->cargo_losses_milli_t_day, 0,
      kMaxCargoMilliTDay176);
  if (airport->cargo_losses_milli_t_day >
      airport->cargo_inbound_milli_t_day)
    airport->cargo_losses_milli_t_day =
        airport->cargo_inbound_milli_t_day;
  airport->cargo_outbound_milli_t_day =
      airport->cargo_inbound_milli_t_day -
      airport->cargo_losses_milli_t_day;
}
// Clamp the airport_kind-window fields into the
// window, rebalance cargo, raise daily capacity
// to the authored daily demand and raise link
// radar coverages to a raised airport
// length,
// so a airport heal creates no AirportKindConflict,
// CargoImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_airport176(Airport176* airport) {
  const AirportKindRange176 range =
      airport_kind_range176(airport->kind);
  airport->airfield_area_milli_m2 = clamp176(
      airport->airfield_area_milli_m2, range.area_lo,
      range.area_hi);
  airport->firefighting_capacity_milli_kw = clamp176(
      airport->firefighting_capacity_milli_kw, range.firefighting_capacity_lo,
      range.firefighting_capacity_hi);
  airport->operating_window_share_milli_permille = clamp176(
      airport->operating_window_share_milli_permille, range.operating_window_lo,
      range.operating_window_hi);
  airport->service_span_milli_km = clamp176(
      airport->service_span_milli_km, range.length_lo,
      range.length_hi);
  airport->temperature_milli_c = clamp176(
      airport->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_cargo176(airport);
  if (airport->daily_payload_demand_milli_t >
      airport->daily_runway_capacity_milli_t) {
    airport->daily_runway_capacity_milli_t =
        std::min<std::int64_t>(
            kMaxDailyTrafficMilliT176,
            airport->daily_payload_demand_milli_t);
    if (airport->daily_payload_demand_milli_t >
        airport->daily_runway_capacity_milli_t)
      airport->daily_payload_demand_milli_t =
          airport->daily_runway_capacity_milli_t;
  }
  for (Link176& link : airport->links)
    if (link.radar_coverage_milli_km >= 0 &&
        link.radar_coverage_milli_km <
            airport->service_span_milli_km)
      link.radar_coverage_milli_km =
          airport->service_span_milli_km;
  // Widen cargo temperature windows to the
  // settled ambient temperature so a airport heal
  // creates no TemperatureConflict.
  for (Node176& node : airport->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if (node.kind == NodeKind176::Hangar &&
        node.cargo != Cargo176::Empty) {
      if (airport->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = airport->temperature_milli_c;
      if (airport->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = airport->temperature_milli_c;
    }
  }
}
// Settle a node net cargo flow / hangar / cargo
// state: clamp domains, net cargo flow sign matches
// the kind, net cargo flow within throughput capacity,
// stored cargo only on a hangar node and
// never above hangar capacity, cargo definition
// matches the kind, slot_share settled out
// of dwell and overstock, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// DwellRisk, OverstockRisk or
// TemperatureConflict.
inline void settle_node176(
    Node176* node,
    AirportKind176 airport_kind =
        AirportKind176::Domestic) {
  node->x_milli_m = clamp176(node->x_milli_m,
                            -kMaxCoordinateMilliM176,
                            kMaxCoordinateMilliM176);
  node->y_milli_m = clamp176(node->y_milli_m,
                            -kMaxCoordinateMilliM176,
                            kMaxCoordinateMilliM176);
  node->slot_share_milli_permille = clamp176(
      node->slot_share_milli_permille,
      kMinScheduleShareMilliPermille176,
      kMaxScheduleShareMilliPermille176);
  node->throughput_capacity_milli_t_day = clamp176(
      node->throughput_capacity_milli_t_day, 0,
      kMaxNodeLineCapacityMilliTDay176);
  node->net_cargo_flow_milli_t_day = clamp176(
      node->net_cargo_flow_milli_t_day, -kMaxNetCargoFlowMilliTDay176,
      kMaxNetCargoFlowMilliTDay176);
  node->stored_cargo_milli_t = clamp176(
      node->stored_cargo_milli_t, 0,
      kMaxStoredCargoMilliT176);
  node->storage_capacity_milli_t = clamp176(
      node->storage_capacity_milli_t, 0,
      kMaxStoredCargoMilliT176);
  if (node->kind == NodeKind176::Runway &&
      node->net_cargo_flow_milli_t_day < 0)
    node->net_cargo_flow_milli_t_day = 0;
  if (node->kind == NodeKind176::CargoTerminal &&
      node->net_cargo_flow_milli_t_day > 0)
    node->net_cargo_flow_milli_t_day = 0;
  if (node->kind != NodeKind176::Runway &&
      node->kind != NodeKind176::CargoTerminal &&
      node->kind != NodeKind176::Hangar)
    node->net_cargo_flow_milli_t_day = 0;
  node->net_cargo_flow_milli_t_day = clamp176(
      node->net_cargo_flow_milli_t_day, -node->throughput_capacity_milli_t_day,
      node->throughput_capacity_milli_t_day);
  if (node->kind != NodeKind176::Hangar) {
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
  node->handling_stage_milli = clamp176(
      node->handling_stage_milli, 0, kMaxHandlingStageMilli176);
  node->handling_need_milli_t_day = clamp176(
      node->handling_need_milli_t_day, 0,
      kMaxHandlingNeedMilliTDay176);
  node->reefer_need_milli_hours_day = clamp176(
      node->reefer_need_milli_hours_day, 0,
      kMaxReeferNeedMilliHoursDay176);
  node->temp_min_milli_c = clamp176(
      node->temp_min_milli_c, kMinTemperatureMilliC176,
      kMaxTemperatureMilliC176);
  node->temp_max_milli_c = clamp176(
      node->temp_max_milli_c, kMinTemperatureMilliC176,
      kMaxTemperatureMilliC176);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind176::Hangar) {
    if (node->cargo == Cargo176::Empty)
      node->cargo = Cargo176::General;
    if (node->handling_stage_milli < 1000)
      node->handling_stage_milli = 3000;
    if (node->handling_need_milli_t_day <= 0)
      node->handling_need_milli_t_day = 5000;
    if (node->reefer_need_milli_hours_day <= 0)
      node->reefer_need_milli_hours_day = 8000;
    const std::int64_t dwell_floor =
        node->handling_need_milli_t_day *
        kDwellPerHandlingNeed176;
    if (node->slot_share_milli_permille < dwell_floor)
      node->slot_share_milli_permille = dwell_floor;
    if (node->cargo != Cargo176::HighValue &&
        airport_kind != AirportKind176::ExpressHub &&
        node->storage_capacity_milli_t > 0 &&
        node->stored_cargo_milli_t * 1000 >
            kOverstockStoragePermille176 *
                node->storage_capacity_milli_t)
      node->stored_cargo_milli_t =
          kOverstockStoragePermille176 *
              node->storage_capacity_milli_t / 1000;
  } else {
    node->cargo = Cargo176::Empty;
    node->handling_stage_milli = 0;
    node->handling_need_milli_t_day = 0;
    node->reefer_need_milli_hours_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// taxiway), excluding the given id; "" when none.
inline std::string anchor_node176(const Airport176& airport,
                                  const std::string& exclude) {
  for (const Node176* node : distinct_nodes176(airport))
    if (node->id != exclude &&
        node->kind != NodeKind176::Taxiway)
      return node->id;
  return "";
}
inline std::string unique_link_id176(
    const Airport176& airport, const std::string& base) {
  if (airport.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (airport.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id176(
    const Airport176& airport, const std::string& base) {
  if (airport.find_node(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (airport.find_node(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / aircraft / airport_kind contradictions
// and settle transfer_loss on flow times transfer_loss
// share, so a
// link heal creates no TopologyConflict,
// TransferLossConflict or CapacityExceeded.
inline void settle_link176(Airport176* airport, Link176* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node176(*airport, link->from_node);
    if (target.empty()) {
      for (const Node176* node : distinct_nodes176(*airport))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id176(*airport, "heal_meter");
      airport->nodes.push_back(make_node176(
          target, "Heal taxiway", NodeKind176::Taxiway, 0, 0,
          airport->service_span_milli_km, 1000000, 0));
    } else {
      Node176* node = mutable_node176(airport, target);
      if (node != nullptr && node->kind == NodeKind176::Taxiway &&
          node_degree176(*airport, target) >= 1) {
        node->kind = NodeKind176::Tower;
        settle_node176(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind176::FeederRoute &&
      airport->kind != AirportKind176::Domestic &&
      airport->kind != AirportKind176::Regional &&
      airport->kind != AirportKind176::CargoHub &&
      airport->kind != AirportKind176::Seaplane)
    link->kind = LinkKind176::Connector;
  if (link->aircraft == Aircraft176::ExpressAircraft &&
      airport->kind != AirportKind176::ExpressHub &&
      airport->kind != AirportKind176::Regional &&
      airport->kind != AirportKind176::CargoHub)
    link->aircraft = Aircraft176::Freighter;
  if (airport->kind == AirportKind176::ExpressHub &&
      link->aircraft != Aircraft176::ExpressAircraft)
    link->aircraft = Aircraft176::ExpressAircraft;
  link->length_milli_km =
      clamp176(link->length_milli_km, 1, kMaxLengthMilliKm176);
  link->checkpoint_count_milli = clamp176(
      (link->checkpoint_count_milli + 500) / 1000 * 1000,
      kMinCheckpointCountMilli176, kMaxCheckpointCountMilli176);
  link->airfield_section_milli_m2 = clamp176(
      link->airfield_section_milli_m2,
      kMinFormationSectionMilliM2176,
      kMaxFormationSectionMilliM2176);
  link->radar_coverage_milli_km = clamp176(
      link->radar_coverage_milli_km, 0,
      kMaxRadarCoverageMilliDm176);
  std::int64_t rating_cap = kMaxRadarCoverageMilliDm176;
  if (airport->kind == AirportKind176::Military)
    rating_cap = kMaxMilitaryRadarCoverageMilliDm176;
  if (airport->kind == AirportKind176::MountainAirfield)
    rating_cap = kMaxMountainAirfieldRadarCoverageMilliDm176;
  if (link->radar_coverage_milli_km > rating_cap)
    link->radar_coverage_milli_km = rating_cap;
  if (link->radar_coverage_milli_km <
          airport->service_span_milli_km &&
      airport->service_span_milli_km <= rating_cap &&
      airport->service_span_milli_km >=
          kMinAirportLengthMilliKm176)
    link->radar_coverage_milli_km =
        airport->service_span_milli_km;
  link->loss_share_milli_permille = clamp176(
      link->loss_share_milli_permille, 0,
      kMaxLossShareMilliPermille176);
  if (airport->kind == AirportKind176::ExpressHub &&
      link->loss_share_milli_permille >
          kMaxExpressHubLossShareMilliPermille176)
    link->loss_share_milli_permille =
        kMaxExpressHubLossShareMilliPermille176;
  link->cargo_flow_milli_t_day =
      clamp176(link->cargo_flow_milli_t_day, 0, kMaxLinkHaulMilliTDay176);
  link->throughput_capacity_milli_t_day =
      clamp176(link->throughput_capacity_milli_t_day, 0, kMaxLinkHaulMilliTDay176);
  if (link->cargo_flow_milli_t_day > link->throughput_capacity_milli_t_day)
    link->throughput_capacity_milli_t_day = link->cargo_flow_milli_t_day;
  const Node176* from = airport->find_node(link->from_node);
  const Node176* to = airport->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind176::PassengerRoute &&
        from->kind != NodeKind176::Terminal &&
        to->kind != NodeKind176::Terminal)
      link->kind = LinkKind176::Connector;
    if (link->kind == LinkKind176::FuelRoute &&
        from->kind != NodeKind176::Apron &&
        from->kind != NodeKind176::FuelFarm &&
        to->kind != NodeKind176::Apron &&
        to->kind != NodeKind176::FuelFarm)
      link->kind = LinkKind176::Connector;
  }
  link->transfer_loss_milli_t_day = clamp176(expected_transfer_loss176(*link), 0,
                                 kMaxTransitLossMilliTDay176);
}
// Placeholder connector link between two nodes, authored
// clean for the airport kind (kind, aircraft,
// radar coverage at service span,
// transfer_loss settled, flow
// under capacity, signature new in the airport).
inline Link176 placeholder_connector_link176(
    const Airport176& airport, const std::string& from,
    const std::string& to) {
  Aircraft176 aircraft = Aircraft176::Freighter;
  std::int64_t circuits = 2000;
  if (airport.kind == AirportKind176::ExpressHub)
    aircraft = Aircraft176::ExpressAircraft;
  if (airport.kind == AirportKind176::Military) {
    aircraft = Aircraft176::Airliner;
    circuits = 1000;
  }
  if (airport.kind == AirportKind176::MountainAirfield) {
    aircraft = Aircraft176::UtilityAircraft;
    circuits = 1000;
  }
  const std::int64_t rating = clamp176(
      airport.service_span_milli_km,
      kMinAirportLengthMilliKm176,
      kMaxRadarCoverageMilliDm176);
  const std::int64_t share =
      airport.kind == AirportKind176::ExpressHub ? 10000 : 20000;
  Link176 link = make_link176(
      unique_link_id176(airport, "heal_tie"), "Heal connector",
      LinkKind176::Connector, aircraft, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link176* existing : distinct_links176(airport))
    signatures.insert(link_signature176(*existing));
  while (signatures.find(link_signature176(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-taxiway node per component where one
// exists), in node-table order.
inline std::vector<std::string> component_anchors176(
    const Airport176& airport) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node176* node : distinct_nodes176(airport))
    node_ids.insert(node->id);
  for (const Link176* link :
       distinct_links176(airport)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> viairportd;
  for (const Node176* node : distinct_nodes176(airport)) {
    if (adjacency.find(node->id) == adjacency.end()) continue;
    if (!viairportd.insert(node->id).second) continue;
    std::vector<std::string> members;
    std::vector<std::string> stack;
    stack.push_back(node->id);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      members.push_back(at);
      for (const std::string& next : adjacency[at])
        if (viairportd.insert(next).second) stack.push_back(next);
    }
    std::string anchor = members.front();
    for (const std::string& member : members) {
      const Node176* member_node = airport.find_node(member);
      if (member_node != nullptr &&
          member_node->kind != NodeKind176::Taxiway) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first176(State176* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err176("NullTarget", "heal_first");
  const std::vector<Diagnostic176> diagnostics =
      diagnostics176(*state);
  if (diagnostics.empty())
    return detail::err176("NoDiagnostic", "heal_first");
  const Diagnostic176 first = diagnostics.front();
  State176 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind176::CapacityExceeded: {
      if (first.entity == "airports") {
        candidate.capacity = std::min<std::size_t>(
            kMaxAirports176, candidate.airports.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Airport176& airport = candidate.airports[first.index];
        Link176& link =
            airport.links[first.sub_index];
        const std::int64_t was =
            link.throughput_capacity_milli_t_day;
        detail::settle_link176(&airport, &link);
        action = "raised placeholder "
                 "throughput_capacity_milli_t_day to " +
                 std::to_string(
                     link.throughput_capacity_milli_t_day) +
                 " for link " + link.id + " in " +
                 airport.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Airport176& airport = candidate.airports[first.index];
        Node176& node = airport.nodes[first.sub_index];
        const std::int64_t was_net_flow =
            node.net_cargo_flow_milli_t_day;
        const std::int64_t was_stored =
            node.stored_cargo_milli_t;
        detail::settle_node176(&node);
        action = "settled placeholder net_cargo_flow_milli_t_day " +
                 std::to_string(node.net_cargo_flow_milli_t_day) +
                 " and stored_cargo_milli_t " +
                 std::to_string(node.stored_cargo_milli_t) +
                 " within authored capacity for node " +
                 node.id + " in " + airport.id + " (was net cargo flow " +
                 std::to_string(was_net_flow) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_airport =
            std::min<std::size_t>(
                kMaxNodesPerAirport176,
                candidate.airports[first.index].nodes.size());
        action = "raised authored max_nodes_per_airport to " +
                 std::to_string(
                     candidate.max_nodes_per_airport) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_airport =
            std::min<std::size_t>(
                kMaxLinksPerAirport176,
                candidate.airports[first.index]
                    .links.size());
        action = "raised authored max_links_per_airport "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_airport) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length176(candidate.airports[first.index]);
        candidate.max_total_length_per_airport =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_airport to " +
            std::to_string(
                candidate.max_total_length_per_airport) +
            " (disclosed placeholder)";
      } else {
        Airport176& airport = candidate.airports[first.index];
        const std::int64_t was =
            airport.daily_runway_capacity_milli_t;
        detail::settle_airport176(&airport);
        action = "raised placeholder "
                 "daily_runway_capacity_milli_t to " +
                 std::to_string(
                     airport.daily_runway_capacity_milli_t) +
                 " for " + airport.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind176::DuplicateAirportId: {
      action = "dropped duplicate airport row " + first.subject +
               " (disclosed placeholder)";
      candidate.airports.erase(
          candidate.airports.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind176::EmptyAirportName: {
      Airport176& airport = candidate.airports[first.index];
      airport.name = "Unnamed airport";
      action = "authored placeholder airport name for " +
               airport.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind176::ParameterOutOfRange: {
      Airport176& airport = candidate.airports[first.index];
      if (first.entity == "airport") {
        for (const detail::ParamDomain176& domain :
             detail::airport_domains176(airport)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::airport_field176(&airport, domain.field);
          const std::int64_t placeholder = detail::clamp176(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for " +
                   airport.id + " (was " +
                   std::to_string(domain.value) +
                   ", airport_kind window, cargo balance and "
                   "capacity settled, disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_airport176(&airport);
      } else if (first.entity == "node") {
        Node176& node = airport.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain176& domain :
             detail::node_domains176(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field176(&node, domain.field);
          const std::int64_t placeholder = detail::clamp176(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + airport.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node176(&node);
      } else {
        Link176& link =
            airport.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain176& domain :
             detail::link_domains176(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field176(&link, domain.field);
          const std::int64_t placeholder = detail::clamp176(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) +
                   " for link " + link.id + " in " +
                   airport.id + " (was " +
                   std::to_string(domain.value) +
                   ", transfer_loss settled, disclosed "
                   "placeholder)";
          *target = placeholder;
        }
        detail::settle_link176(&airport, &link);
      }
      break;
    }
    case DiagnosticKind176::AirportKindConflict: {
      Airport176& airport = candidate.airports[first.index];
      const AirportKindRange176 range =
          airport_kind_range176(airport.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp176(*target, lo, hi);
        if (placeholder == *target) return;
        if (!fixes.empty()) fixes += ", ";
        fixes += std::string(name) + " " +
                 std::to_string(placeholder) + " (was " +
                 std::to_string(*target) + ")";
        *target = placeholder;
      };
      fix("airfield_area_milli_m2",
          &airport.airfield_area_milli_m2, range.area_lo,
          range.area_hi);
      fix("firefighting_capacity_milli_kw",
          &airport.firefighting_capacity_milli_kw, range.firefighting_capacity_lo,
          range.firefighting_capacity_hi);
      fix("operating_window_share_milli_permille",
          &airport.operating_window_share_milli_permille, range.operating_window_lo,
          range.operating_window_hi);
      fix("service_span_milli_km",
          &airport.service_span_milli_km, range.length_lo,
          range.length_hi);
      fix("temperature_milli_c", &airport.temperature_milli_c,
          range.temperature_lo, range.temperature_hi);
      detail::settle_airport176(&airport);
      action = "authored placeholder " + fixes + " for " +
               airport.id + " airport_kind " +
               airport_kind_name176(airport.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind176::DuplicateNodeId: {
      Airport176& airport = candidate.airports[first.index];
      action = "dropped duplicate node row " +
               airport.nodes[first.sub_index].id + " in " +
               airport.id + " (disclosed placeholder)";
      airport.nodes.erase(airport.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind176::DuplicateLink: {
      Airport176& airport = candidate.airports[first.index];
      Link176& link = airport.links[first.sub_index];
      if (first.reference == link.id + ":id") {
        action = "dropped duplicate link row " + link.id +
                 " in " + airport.id +
                 " (disclosed placeholder)";
        airport.links.erase(airport.links.begin() +
                               static_cast<std::ptrdiff_t>(
                                   first.sub_index));
      } else {
        // Length is part of the signature; pick the
        // first length whose signature is new in this
        // airport, transfer_loss settled.
        std::set<std::string> signatures;
        for (std::size_t s = 0; s < airport.links.size();
             ++s)
          if (s != first.sub_index)
            signatures.insert(detail::link_signature176(
                airport.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm176; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link176 probe = link;
          if (up <= kMaxLengthMilliKm176) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature176(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature176(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link176(&airport, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 airport.id + " (was " + std::to_string(was) +
                 ", transfer_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind176::TopologyConflict:
    case DiagnosticKind176::TransferLossConflict: {
      Airport176& airport = candidate.airports[first.index];
      if (first.entity == "node") {
        Node176& node = airport.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind176 was = node.kind;
          node.kind = was == NodeKind176::Taxiway
                          ? NodeKind176::Tower
                          : NodeKind176::Taxiway;
          detail::settle_node176(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name176(node.kind)) +
                   " for node " + node.id + " in " + airport.id +
                   " (was " + node_kind_name176(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_flow =
              node.net_cargo_flow_milli_t_day;
          detail::settle_node176(&node);
          action = "settled placeholder net-flow/hangar/cargo "
                   "for node " +
                   node.id + " in " + airport.id +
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
        Link176& link =
            airport.links[first.sub_index];
        detail::settle_link176(&airport, &link);
        action = "authored placeholder kind/aircraft/"
                 "rating/loss-share/circuit/loss settlement "
                 "for link " +
                 link.id + " in " + airport.id + " (kind " +
                 link_kind_name176(link.kind) +
                 ", aircraft " +
                 aircraft_name176(link.aircraft) +
                 ", transfer_loss_milli_t_day " +
                 std::to_string(link.transfer_loss_milli_t_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind176::CargoImbalance: {
      Airport176& airport = candidate.airports[first.index];
      const std::int64_t was_consumption =
          airport.cargo_outbound_milli_t_day;
      detail::rebalance_cargo176(&airport);
      action = "rebalanced placeholder "
               "cargo_outbound_milli_t_day to " +
               std::to_string(airport.cargo_outbound_milli_t_day) +
               " for " + airport.id + " (was " +
               std::to_string(was_consumption) +
               ", cargo inbound equals cargo outbound plus cargo losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind176::DanglingNode: {
      Airport176& airport = candidate.airports[first.index];
      Link176& link = airport.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&airport](std::string* meter,
                                      const std::string& other) {
        if (airport.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node176(airport, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // taxiway (degree one once attached).
          airport.nodes.push_back(make_node176(
              *meter, *meter, NodeKind176::Taxiway, 0, 0,
              airport.service_span_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link176(&airport, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + airport.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind176::IsolatedNode: {
      Airport176& airport = candidate.airports[first.index];
      Node176& node = airport.nodes[first.sub_index];
      std::string target =
          detail::anchor_node176(airport, node.id);
      if (target.empty()) {
        for (const Node176* other : distinct_nodes176(airport))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id176(airport,
                                           "heal_meter");
        airport.nodes.push_back(make_node176(
            target, "Heal taxiway", NodeKind176::Taxiway, 0,
            0, airport.service_span_milli_km, 1000000, 0));
      }
      const Link176 tie =
          detail::placeholder_connector_link176(airport, node.id,
                                           target);
      airport.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind176::Tower) {
        node.kind = NodeKind176::Taxiway;
        detail::settle_node176(&node);
        rekind = ", node rekinded tower to taxiway";
      }
      Node176* target_node =
          detail::mutable_node176(&airport, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind176::Taxiway &&
          node_degree176(airport, target) > 1) {
        target_node->kind = NodeKind176::Tower;
        detail::settle_node176(target_node);
        rekind += ", target rekinded taxiway to tower";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + airport.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind176::DisconnectedComponent: {
      Airport176& airport = candidate.airports[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors176(airport);
      const Link176 tie =
          detail::placeholder_connector_link176(airport, anchors[0],
                                           anchors[1]);
      airport.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node176* anchor =
            detail::mutable_node176(&airport, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind176::Taxiway &&
            node_degree176(airport, anchors[a]) > 1) {
          anchor->kind = NodeKind176::Tower;
          detail::settle_node176(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded taxiway to tower";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               airport.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind176::DwellRisk:
    case DiagnosticKind176::OverstockRisk:
    case DiagnosticKind176::TemperatureConflict: {
      Airport176& airport = candidate.airports[first.index];
      Node176& node = airport.nodes[first.sub_index];
      const std::int64_t was_slot_share =
          node.slot_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node176(&node, airport.kind);
      if (node.kind == NodeKind176::Hangar &&
          node.cargo != Cargo176::Empty) {
        if (airport.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = airport.temperature_milli_c;
        if (airport.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = airport.temperature_milli_c;
      }
      action =
          std::string("settled placeholder cargo "
                      "definition for node ") +
          node.id + " in " + airport.id +
          " (slot_share_milli_permille " +
          std::to_string(
              node.slot_share_milli_permille) +
          " was " + std::to_string(was_slot_share) +
          ", temp window " +
          std::to_string(node.temp_min_milli_c) + ".." +
          std::to_string(node.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state176(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count176(candidate) >= diagnostics.size())
    return detail::err176(
        "HealNotReducing",
        std::string(diagnostic_kind_name176(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name176(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_flight_simulation176() {
  return detail::err176(
      "RuntimeFlightSimulationRefused",
      "authored_only=true:runtime_flight_simulation=NOT_DONE");
}
inline std::string claim_inventory_simulation176() {
  return detail::err176(
      "InventorySimulationRefused",
      "authored_only=true:inventory_simulation=NOT_DONE");
}
inline std::string claim_persistence176() {
  return detail::err176("PersistenceRefused",
                        "serialize176=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window176() {
  return detail::err176("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe176(const State176& state) {
  const Summary176 summary = summary176(state);
  return "Airport176 airports=" +
         std::to_string(summary.airport_count) + " distinct=" +
         std::to_string(summary.distinct_airport_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_payload_demand_milli_t=" +
         std::to_string(
             summary.total_daily_payload_demand_milli_t) +
         " mean_daily_payload_demand_milli_t=" +
         std::to_string(
             summary.mean_daily_payload_demand_milli_t) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " hangars=" +
         std::to_string(summary.hangar_count) +
         " mean_handling_stage_milli=" +
         std::to_string(summary.mean_handling_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_flight_simulation=NOT_DONE "
         "inventory_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe176 {
  bool drawn = false;
  std::string title;
  std::vector<AirportRow176> airport_rows;
  std::vector<LinkRow176> link_rows;
  std::vector<NodeRow176> node_rows;
  std::vector<Diagnostic176> diagnostics;
  Summary176 summary;
  std::size_t airport_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_payload_demand_milli_t = 0;
  std::int64_t mean_daily_payload_demand_milli_t = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t cargo_terminal_count = 0;
  std::int64_t mean_handling_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult176 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t connectivity_bars_shown = 0;
  std::size_t link_strips_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t airport_rows_shown = 0;
  std::size_t link_rows_shown = 0;
  std::size_t node_rows_shown = 0;
};

namespace detail {
inline void apply_edit176(State176* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text176(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_airport_id176(
    const State176& state, const std::string& base) {
  if (state.find_airport(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_airport(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note176(
    const AirportEvaluation176& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateAirportId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult176 render_section176(
    State176* state, Probe176* probe = nullptr) {
  SectionResult176 result;
  Probe176 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe176();
  if (state == nullptr) {
    result.error = detail::err176("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Airport / aviation airports (176)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Airport / aviation airports (176)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "encounter157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174/rail175; authored_only, "
      "runtime flight simulation NOT_DONE, "
      "inventory simulation NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##176"))
    detail::apply_edit176(
        state, load_demo176(state),
        "loaded authored demo (11 airport rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or stored)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##176"))
    detail::apply_edit176(state, clear176(state),
                          "cleared to no airport "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##176")) {
    std::string healed;
    const std::string error = heal_first176(state, &healed);
    detail::apply_edit176(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Domestic Airport##176")) {
    const std::string id =
        detail::unique_airport_id176(*state, "domestic");
    Airport176 airport = make_airport176(
        id, id, AirportKind176::Domestic, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    airport.nodes.push_back(make_node176(
        "runway_node", "Runway", NodeKind176::Runway,
        -12000000, 0, 10000, 5000000, 4000000));
    airport.nodes.push_back(make_node176(
        "fuel_farm_node", "Fuel farm", NodeKind176::FuelFarm,
        0, 0, 10000, 6000000, 0));
    airport.nodes.push_back(make_node176(
        "cargo_terminal", "Cargo terminal", NodeKind176::CargoTerminal, 10000000, 0,
        10000, 3000000, -2500000));
    airport.nodes.push_back(make_node176(
        "hangar_node", "Hangar", NodeKind176::Hangar, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    airport.links.push_back(make_link176(
        "inbound_trunk", "Runway trunk route", LinkKind176::TrunkRoute,
        Aircraft176::Freighter, "runway_node", "fuel_farm_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    airport.links.push_back(make_link176(
        "cargo_terminal_feed", "Cargo terminal feed", LinkKind176::FeederRoute,
        Aircraft176::Freighter, "fuel_farm_node", "cargo_terminal", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    airport.links.push_back(make_link176(
        "hangar_tie", "Hangar connector", LinkKind176::Connector,
        Aircraft176::TankerAircraft, "fuel_farm_node", "hangar_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit176(
        state, add_airport176(state, airport),
        "added domestic airport " + id +
            " (runway/fuel_farm/cargo_terminal/hangar nodes, "
            "trunk_route/feeder_route/connector links)");
  }

  const std::vector<AirportRow176> airport_rows =
      airport_rows176(*state);
  const std::vector<LinkRow176> link_rows =
      link_rows176(*state);
  const std::vector<NodeRow176> node_rows =
      node_rows176(*state);
  const std::vector<Diagnostic176> diagnostics =
      diagnostics176(*state);
  const Summary176 summary = summary176(*state);
  probe->airport_rows = airport_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->airport_count = summary.airport_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_payload_demand_milli_t =
      summary.total_daily_payload_demand_milli_t;
  probe->mean_daily_payload_demand_milli_t =
      summary.mean_daily_payload_demand_milli_t;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->cargo_terminal_count = summary.cargo_terminal_count;
  probe->mean_handling_stage_milli =
      summary.mean_handling_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu airport definitions (%zu distinct, known "
      "total daily payload demand %lld milli t, mean "
      "daily payload demand %lld, total airfield area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu cargo nodes, mean handling stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu airport, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.airport_count, summary.distinct_airport_count,
      static_cast<long long>(
          summary.total_daily_payload_demand_milli_t),
      static_cast<long long>(
          summary.mean_daily_payload_demand_milli_t),
      static_cast<long long>(summary.total_airfield_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_airport_count, summary.node_count,
      summary.hangar_count,
      static_cast<long long>(
          summary.mean_handling_stage_milli),
      summary.link_count, state->capacity,
      summary.diagnostic_count, summary.airport_diag_count,
      summary.node_diag_count, summary.link_diag_count,
      summary.capacity_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Connectivity bars: connectivity permille per
  // authored airport row, demand ratio as a marker.
  // Withheld rows are grey and named, never shown
  // as a value.
  if (!state->airports.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->airports.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##airport176_connectivity", ImVec2(0.0f, canvas_h),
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
                    "airport (kind, airfield area, "
                    "firefighting capacity)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "connectivity permille (marker: demand "
                    "ratio)");
      const ImU32 airport_kind_colors[8] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 190, 80, 255),
          IM_COL32(120, 200, 120, 255), IM_COL32(90, 180, 170, 255),
          IM_COL32(70, 170, 90, 255),   IM_COL32(170, 120, 220, 255),
          IM_COL32(80, 150, 230, 255),  IM_COL32(220, 220, 150, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->airports.size(); ++i) {
        const Airport176& airport = state->airports[i];
        const bool duplicate = !seen.insert(airport.id).second;
        const AirportEvaluation176 evaluation =
            evaluate_airport176(*state, airport.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, firefighting_capacity %lld)",
            airport.id.c_str(),
            airport_kind_name176(airport.kind),
            static_cast<long long>(
                airport.airfield_area_milli_m2),
            static_cast<long long>(
                airport.firefighting_capacity_milli_kw));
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
              static_cast<int>(airport.kind);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * std::min(fraction, 1.0f),
                     bar_max.y),
              airport_kind_colors[color_index]);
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
              detail::withheld_note176(evaluation, duplicate);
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
              std::to_string(evaluation.hangar_count) +
              " cargo nodes, mean handling stage " +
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
        "airports are grey and named, no aircraft runs.");
  }

  // Link strips: one block per distinct link,
  // width by length, coloured by kind. Withheld
  // airports are grey and named.
  if (!state->airports.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->airports.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##airport176_links", ImVec2(0.0f, canvas_h), true,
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
                    "airport (nodes, links, components)");
      draw->AddText(ImVec2(node_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "link blocks by kind, width = length");
      const ImU32 kind_colors[6] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 210, 90, 255),
          IM_COL32(90, 180, 230, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->airports.size(); ++i) {
        const Airport176& airport = state->airports[i];
        const bool duplicate = !seen.insert(airport.id).second;
        const AirportEvaluation176 evaluation =
            evaluate_airport176(*state, airport.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu nodes, %zu links, %zu components)",
            airport.id.c_str(), evaluation.node_count,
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
          for (const Link176* link :
               distinct_links176(airport)) {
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
              detail::withheld_note176(evaluation, duplicate);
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
        "connector blue, passenger_route grey, "
        "fuel_route purple, air_route red); "
        "withheld airports are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic176& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!airport_rows.empty() &&
      ImGui::BeginTable("##airport176_airports_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Airport",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Kind",
                            ImGuiTableColumnFlags_WidthFixed,
                            130.0f);
    ImGui::TableSetupColumn("Area / firefighting capacity",
                            ImGuiTableColumnFlags_WidthFixed,
                            240.0f);
    ImGui::TableSetupColumn("Daily payload demand",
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
    for (const AirportRow176& row : airport_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.airport_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.kind.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld milli m2, %lld milli kW",
                  static_cast<long long>(
                      row.airfield_area_milli_m2),
                  static_cast<long long>(
                      row.firefighting_capacity_milli_kw));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli t",
          static_cast<long long>(
              row.daily_payload_demand_milli_t));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text176(row.status);
      ++result.airport_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##airport176_links_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Airport",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Link",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Kind / aircraft",
                            ImGuiTableColumnFlags_WidthFixed,
                            200.0f);
    ImGui::TableSetupColumn("From -> to",
                            ImGuiTableColumnFlags_WidthFixed,
                            260.0f);
    ImGui::TableSetupColumn("Length",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Coverage / cargo flow",
                            ImGuiTableColumnFlags_WidthFixed,
                            230.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LinkRow176& row : link_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.airport_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.link_id.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%s / %s", row.kind.c_str(),
                  row.aircraft.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%s -> %s", row.from_node.c_str(),
                  row.to_node.c_str());
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld milli km",
                  static_cast<long long>(row.length_milli_km));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text(
          "%lld milli km / %lld milli t/day",
          static_cast<long long>(row.radar_coverage_milli_km),
          static_cast<long long>(row.cargo_flow_milli_t_day));
      ImGui::TableSetColumnIndex(6);
      detail::status_text176(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Storage-rack table: authored cargo definitions
  // (cargo, handling stage, slot share, dwell /
  // reefer need, temperature window) per cargo
  // node; empty nodes are in the node rows.
  {
    std::size_t cargo_rows = 0;
    for (const NodeRow176& row : node_rows)
      if (row.kind == "hangar") ++cargo_rows;
    if (cargo_rows > 0 &&
        ImGui::BeginTable("##airport176_hangars_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Airport",
                              ImGuiTableColumnFlags_WidthFixed,
                              190.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("Cargo",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / slot share",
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
      for (const NodeRow176& row : node_rows) {
        if (row.kind != "hangar") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.airport_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.cargo.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.handling_stage_milli),
            static_cast<long long>(
                row.slot_share_milli_permille));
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
        detail::status_text176(row.status);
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
  probe->footer = describe176(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::airport176
