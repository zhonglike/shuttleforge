#pragma once

// Shuttleforge editor, 178th cut B group
// (2026-12-28): editor waterworks / supply-drainage
// upgrade (water-facility network definitions, node table with
// authored water-class definitions, pipe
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
// section and the airport176 airport section and the basestation177 base-station section), not a new panel: water facilities
// carry what the ecology / agriculture
// / fisheries / mining / logistics / port
// sections author, so the water-facility definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a water facility; no node table, no water-class
// definition, no pipe link and no
// water balance exists in the editor):
//   - facility definitions: id / name / kind
//     (surface_water, groundwater, stormwater,
//     reclaimed, emergency_supply, industrial, wastewater
//     or desalination) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- service span in
//     milli km [100, 1000000], site area
//     in milli m2 [1, 400000000000],
//     pump power in milli kW [0, 300000],
//     daily water demand and authored daily supply
//     capacity in milli m3 [0, 2000000000000],
//     water inbound / water outbound /
//     water losses in milli m3 per day
//     [0, 2000000000000], availability share
//     in milli permille [0, 1000000] and ambient
//     temperature in milli deg C [-10000,
//     60000]. A parameter outside its legal
//     domain is a ParameterOutOfRange
//     diagnostic, never clamped silently; an
//     edit that would author one is refused by
//     name. The facility kind must also agree with
//     the numbers that define it (each kind
//     states a legal site-area / pump_power
//     / availability-share / service-span /
//     temperature window, see
//     facility_kind_range178: an emergency_supply
//     authors service span at least 10000 milli km
//     (10 km) and pump power at least
//     30000 milli kW, a stormwater service span at
//     most 35000 milli km (35 km urban
//     window) and at least ten percent availability
//     share, a desalination ambient at most
//     5 deg C, a surface_water service span at
//     least 110000 milli km (110 km)), else
//     FacilityKindConflict. Authored water must
//     conserve exactly: water inbound equals
//     water outbound plus water losses, else
//     WaterImbalance; authored daily water_class
//     demand over the authored daily supply
//     capacity is CapacityExceeded;
//   - a node table per facility: node id, name,
//     kind (treatment / intake / reservoir /
//     pump_station / valve / supply_hub /
//     consumer_cluster / storage_tank), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], flow_share
//     in milli permille [100, 1000000], flow
//     capacity in milli m3/day [0, 1000000000],
//     signed net water flow in milli m3/day
//     [-1000000000, 1000000000] (positive =
//     supply_hub supply or storage_tank release,
//     negative = consumer_cluster draw or storage_tank
//     filling), stored content and tank capacity
//     in milli m3 [0, 1000000000000], and an
//     authored water-class definition: water_class (empty /
//     potable / priority / firefighting / irrigation / process_water
//     / bulk_supply / emergency_reserve), service stage in
//     milli stages [0, 5000] (1000 arrived, 2000
//     unloading, 3000 stored, 4000 loading, 5000
//     departed), flow need in milli
//     t/day [0, 20000], pumping need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a storage_tank authors a
//     non-empty water class (with stage at least 1000
//     and positive service / pumping need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. A water_class
//     node whose flow_share is below twenty
//     milli permille per milli m3/day of service
//     need is CongestionRisk; stored content above
//     900 permille of tank capacity
//     (priority water_class and industrial facilities
//     exempt) is TankSaturationRisk; an inverted temperature
//     window, or facility ambient temperature
//     outside the water-class window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a intake with degree
//     above one or a treatment with degree below
//     two is TopologyConflict. Net water flow must
//     agree with the node kind (a supply_hub
//     never authors negative net water flow, a
//     consumer_cluster never positive, treatment /
//     intake / reservoir / pump_station /
//     valve author exactly zero, a
//     storage_tank may fill or release), else
//     TopologyConflict; net water flow beyond the
//     authored flow capacity is
//     CapacityExceeded. Only a storage_tank may
//     author stored content or tank capacity,
//     stored content over tank capacity is
//     CapacityExceeded, and a storage_tank flowing
//     with no tank capacity is
//     TopologyConflict;
//   - a pipe link table per facility:
//     link id, name, kind (raw_main /
//     drain / connector / treated_main /
//     sewer_main / overflow), pipe_material
//     (concrete / ductile_iron / steel /
//     pvc / hdpe / fiberglass), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], segment count in
//     milli segments [1000, 20000], pipe width
//     in milli mm [1000, 200000], service radius
//     in milli km [0, 1000000], leakage_leakage loss share
//     in milli permille [0, 200000], flow and
//     flow capacity in milli m3/day
//     [0, 1000000000] and authored leakage in
//     milli m3/day [0, 1000000000]. A from / to
//     naming no node in the facility is
//     DanglingNode; duplicate link ids and
//     duplicate link signatures (same
//     unordered nodes, kind, pipe_material and
//     parameters) are named; kind / pipe_material /
//     facility-kind contradictions (a drain
//     outside a groundwater / stormwater / reclaimed
//     / wastewater facility, an hdpe outside
//     a industrial / stormwater / reclaimed facility
//     or a non-express pipe_material inside a industrial,
//     an emergency_supply link service over 30000 or a
//     desalination link over 10000 milli km, a
//     industrial leakage_leakage loss share over 40000 milli
//     permille, a fractional segment count, a
//     self-loop, a service radius under the
//     service span, a treated_main
//     touching no reservoir node, a sewer_main
//     touching no pump_station or valve node)
//     are TopologyConflict; authored leakage
//     that disagrees with flow times leakage
//     share beyond ten percent plus 1000 milli
//     t/day is LeakageConflict; a link water flow
//     over its authored flow capacity is
//     CapacityExceeded; a facility whose touched
//     nodes split into more than one connected
//     component is DisconnectedComponent (one
//     diagnostic per facility);
//   - pure-function facility summary: node and
//     link totals, component count,
//     supply_hub / consumer_cluster / storage_tank node
//     counts, total signed net water flow, total
//     stored content and tank capacity, storage
//     fill in permille, mean treatment stage and
//     mean pumping need over storage-tank nodes, total
//     stock flow need, total link length,
//     mean service radius, total link water flow
//     and flow capacity, water balance residual,
//     demand ratio in permille (daily water_class
//     demand over authored daily supply
//     capacity), distinct node-kind /
//     link-kind / pipe_material counts and a
//     connectivity index in permille (link
//     richness plus node-kind, link-kind and
//     pipe_material breadth, capped, divided by the
//     component count), plus a health figure
//     (connectivity minus half the demand ratio,
//     capped), withheld by name under a
//     diagnostic that makes the figure
//     untrustworthy, never guessed. An empty
//     name does not withhold a figure. This is
//     authored-data arithmetic, not an water supply / drainage or
//     water simulation;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / ssegment158 /
//     craft159 / loot160 / buff161 / weather162
//     / vehicle163 / building164 / ecology165 /
//     water166 / road167 / power168 paradigm),
//     16 kinds: duplicate facility id, empty facility
//     name, parameter out of range, facility-kind
//     conflict, duplicate node id, duplicate
//     link, topology conflict, leakage
//     conflict, water imbalance, dangling node,
//     isolated node, disconnected component,
//     authored capacity exceeded (facility rows,
//     nodes per facility, links per facility, total
//     length per facility, link water flow, daily
//     water demand, node net water flow,
//     stored content),
//     congestion risk, tank_saturation and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed link;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize178).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; facility kind and
//     every facility parameter are authored
//     atomically, a node kind, water-class definition
//     and parameters are authored atomically and
//     a link kind, pipe_material, nodes and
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
// Honest limits: runtime pipe / network simulation
// NOT_DONE (nothing here moves a water class, advances
// a service stage or touches a solver),
// water simulation NOT_DONE (no water
// moves over time, no edge tank fills or
// releases, no flow_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize178 is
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

namespace wf::editor::waterworks178 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeWaterSimulationDone = false;
inline constexpr bool kDrainageSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredFacilityOnly = true;
inline constexpr std::size_t kAppPanelCount178 = 68;
inline constexpr std::size_t kI18nEntryCount178 = 114;
inline constexpr std::size_t kCjkMergeCount178 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxFacilitys178 = 256;
inline constexpr std::size_t kMaxNodesPerFacility178 = 1024;
inline constexpr std::size_t kMaxLinksPerFacility178 = 2048;
inline constexpr std::size_t kMaxIdLength178 = 64;
inline constexpr std::size_t kMaxNodeIdLength178 = 48;
inline constexpr std::size_t kMaxNameLength178 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinServiceSpanMilliKm178 = 100;
inline constexpr std::int64_t kMaxServiceSpanMilliKm178 =
    1000000;
inline constexpr std::int64_t kMaxSiteAreaMilliM2178 =
    400000000000LL;
inline constexpr std::int64_t kMaxPumpPowerMilliKw178 = 300000;
inline constexpr std::int64_t kMaxDailyWaterMilliM3178 =
    2000000000000LL;
inline constexpr std::int64_t kMaxWaterClassMilliM3Day178 =
    2000000000000LL;
inline constexpr std::int64_t kMaxAvailabilityShareMilliPermille178 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC178 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC178 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM178 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliM3Day178 =
    1000000000;
inline constexpr std::int64_t kMaxNetWaterFlowMilliM3Day178 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm178 = 10000000;
inline constexpr std::int64_t kMinSegmentCountMilli178 = 1000;
inline constexpr std::int64_t kMaxSegmentCountMilli178 = 20000;
inline constexpr std::int64_t kMinPipeDiameterMilliMm178 = 1000;
inline constexpr std::int64_t kMaxPipeDiameterMilliMm178 = 200000;
inline constexpr std::int64_t kMaxServiceRadiusMilliDm178 =
    1000000;
inline constexpr std::int64_t kMaxLeakageShareMilliPermille178 = 200000;
inline constexpr std::int64_t kMaxLinkHaulMilliM3Day178 =
    1000000000;
inline constexpr std::int64_t kMaxLeakageMilliM3Day178 = 1000000000;
inline constexpr std::int64_t
    kMaxStoredWaterMilliM3178 = 1000000000000LL;
inline constexpr std::int64_t kMaxEmergencySupplyServiceRadiusMilliDm178 = 30000;
inline constexpr std::int64_t kMaxDesalinationServiceRadiusMilliDm178 =
    10000;
inline constexpr std::int64_t kMaxIndustrialLeakageShareMilliPermille178 =
    40000;
inline constexpr std::int64_t kMinFlowShareMilliPermille178 = 100;
inline constexpr std::int64_t kMaxFlowShareMilliPermille178 =
    1000000;
inline constexpr std::int64_t kMaxTreatmentStageMilli178 = 5000;
inline constexpr std::int64_t kMaxFlowNeedMilliM3Day178 = 20000;
inline constexpr std::int64_t kMaxPumpingNeedMilliHoursDay178 = 24000;
// Low-grade threshold: flow_share share (milli
// permille) below this factor times the water_class
// flow need (milli m3/day) is CongestionRisk.
inline constexpr std::int64_t kCongestionPerFlowNeed178 = 20;
inline constexpr std::int64_t
    kTankSaturationStoragePermille178 = 900;

enum class FacilityKind178 {
  SurfaceWater,
  Groundwater,
  Stormwater,
  Reclaimed,
  EmergencySupply,
  Industrial,
  Wastewater,
  Desalination,
};

inline const char* facility_kind_name178(FacilityKind178 facility_kind) {
  switch (facility_kind) {
    case FacilityKind178::SurfaceWater: return "surface_water";
    case FacilityKind178::Groundwater: return "groundwater";
    case FacilityKind178::Stormwater: return "stormwater";
    case FacilityKind178::Reclaimed: return "reclaimed";
    case FacilityKind178::EmergencySupply: return "emergency_supply";
    case FacilityKind178::Industrial: return "industrial";
    case FacilityKind178::Wastewater: return "wastewater";
    case FacilityKind178::Desalination: return "desalination";
  }
  return "surface_water";
}

// Window that defines a facility_kind. A facility
// authored outside its window is a
// FacilityKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct FacilityKindRange178 {
  std::int64_t area_lo;
  std::int64_t area_hi;
  std::int64_t pump_power_lo;
  std::int64_t pump_power_hi;
  std::int64_t availability_window_lo;
  std::int64_t availability_window_hi;
  std::int64_t length_lo;
  std::int64_t length_hi;
  std::int64_t temperature_lo;
  std::int64_t temperature_hi;
};

inline FacilityKindRange178 facility_kind_range178(
    FacilityKind178 facility_kind) {
  switch (facility_kind) {
    case FacilityKind178::SurfaceWater:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case FacilityKind178::Groundwater:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case FacilityKind178::Stormwater:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case FacilityKind178::Reclaimed:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case FacilityKind178::EmergencySupply:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case FacilityKind178::Industrial:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case FacilityKind178::Wastewater:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case FacilityKind178::Desalination:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind178 {
  Treatment,
  Intake,
  Reservoir,
  PumpStation,
  Valve,
  SupplyHub,
  ConsumerCluster,
  StorageTank,
};

inline const char* node_kind_name178(NodeKind178 kind) {
  switch (kind) {
    case NodeKind178::Treatment: return "treatment";
    case NodeKind178::Intake: return "intake";
    case NodeKind178::Reservoir:
      return "reservoir";
    case NodeKind178::PumpStation: return "pump_station";
    case NodeKind178::Valve: return "valve";
    case NodeKind178::SupplyHub: return "supply_hub";
    case NodeKind178::ConsumerCluster: return "consumer_cluster";
    case NodeKind178::StorageTank: return "storage_tank";
  }
  return "treatment";
}

enum class LinkKind178 {
  RawMain,
  Drain,
  Connector,
  TreatedMain,
  SewerMain,
  Overflow,
};

inline const char* link_kind_name178(LinkKind178 kind) {
  switch (kind) {
    case LinkKind178::RawMain: return "raw_main";
    case LinkKind178::Drain: return "drain";
    case LinkKind178::Connector: return "connector";
    case LinkKind178::TreatedMain:
      return "treated_main";
    case LinkKind178::SewerMain:
      return "sewer_main";
    case LinkKind178::Overflow: return "overflow";
  }
  return "raw_main";
}

enum class PipeMaterial178 {
  Concrete,
  DuctileIron,
  Steel,
  Pvc,
  Hdpe,
  Fiberglass,
};

inline const char* pipe_material_name178(PipeMaterial178 pipe_material) {
  switch (pipe_material) {
    case PipeMaterial178::Concrete: return "concrete";
    case PipeMaterial178::DuctileIron: return "ductile_iron";
    case PipeMaterial178::Steel: return "steel";
    case PipeMaterial178::Pvc: return "pvc";
    case PipeMaterial178::Hdpe: return "hdpe";
    case PipeMaterial178::Fiberglass: return "fiberglass";
  }
  return "concrete";
}

enum class WaterClass178 {
  Empty,
  Potable,
  Priority,
  Firefighting,
  Irrigation,
  ProcessWater,
  BulkSupply,
  EmergencyReserve,
};

inline const char* water_class_name178(WaterClass178 water_class) {
  switch (water_class) {
    case WaterClass178::Empty: return "empty";
    case WaterClass178::Potable: return "potable";
    case WaterClass178::Priority: return "priority";
    case WaterClass178::Firefighting: return "firefighting";
    case WaterClass178::Irrigation: return "irrigation";
    case WaterClass178::ProcessWater: return "process_water";
    case WaterClass178::BulkSupply: return "bulk_supply";
    case WaterClass178::EmergencyReserve: return "emergency_reserve";
  }
  return "empty";
}

enum class DiagnosticKind178 {
  DuplicateFacilityId,
  EmptyFacilityName,
  ParameterOutOfRange,
  FacilityKindConflict,
  DuplicateNodeId,
  DuplicateLink,
  TopologyConflict,
  LeakageConflict,
  WaterImbalance,
  DanglingNode,
  IsolatedNode,
  DisconnectedComponent,
  CapacityExceeded,
  CongestionRisk,
  TankSaturationRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name178(
    DiagnosticKind178 kind) {
  switch (kind) {
    case DiagnosticKind178::DuplicateFacilityId:
      return "DuplicateFacilityId";
    case DiagnosticKind178::EmptyFacilityName:
      return "EmptyFacilityName";
    case DiagnosticKind178::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind178::FacilityKindConflict:
      return "FacilityKindConflict";
    case DiagnosticKind178::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind178::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind178::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind178::LeakageConflict:
      return "LeakageConflict";
    case DiagnosticKind178::WaterImbalance:
      return "WaterImbalance";
    case DiagnosticKind178::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind178::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind178::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind178::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind178::CongestionRisk:
      return "CongestionRisk";
    case DiagnosticKind178::TankSaturationRisk:
      return "TankSaturationRisk";
    case DiagnosticKind178::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err178(const char* name,
                          const std::string& detail) {
  return std::string("Waterworks178") + name + ":" + detail;
}
inline bool valid_id178(const std::string& id,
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
inline bool blank178(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free178(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp178(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node178 {
  std::string id;
  std::string name;
  NodeKind178 kind = NodeKind178::Treatment;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t flow_share_milli_permille = 10000;
  std::int64_t flow_capacity_milli_m3_day = 2000000;
  // Signed net water flow: positive supply_hub
  // supply or storage_tank release, negative water_class
  // uptake or storage_tank filling, zero for
  // passive node kinds.
  std::int64_t net_water_flow_milli_m3_day = 0;
  // StorageTank only: stored content never above
  // storage_tank capacity (CapacityExceeded).
  std::int64_t stored_water_milli_m3 = 0;
  std::int64_t tank_capacity_milli_m3 = 0;
  // Authored water-class definition. Only a storage_tank
  // authors a non-empty water class; every other node
  // authors empty with zero stage and needs.
  WaterClass178 water_class = WaterClass178::Empty;
  std::int64_t treatment_stage_milli = 0;
  std::int64_t flow_need_milli_m3_day = 0;
  std::int64_t pumping_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node178& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           flow_share_milli_permille == o.flow_share_milli_permille &&
           flow_capacity_milli_m3_day ==
               o.flow_capacity_milli_m3_day &&
           net_water_flow_milli_m3_day == o.net_water_flow_milli_m3_day &&
           stored_water_milli_m3 ==
               o.stored_water_milli_m3 &&
           tank_capacity_milli_m3 ==
               o.tank_capacity_milli_m3 &&
           water_class == o.water_class &&
           treatment_stage_milli == o.treatment_stage_milli &&
           flow_need_milli_m3_day ==
               o.flow_need_milli_m3_day &&
           pumping_need_milli_hours_day ==
               o.pumping_need_milli_hours_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link178 {
  std::string id;
  std::string name;
  LinkKind178 kind = LinkKind178::RawMain;
  PipeMaterial178 pipe_material = PipeMaterial178::Concrete;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t segment_count_milli = 2000;
  std::int64_t pipe_diameter_milli_mm = 70000;
  std::int64_t service_radius_milli_km = 35000;
  std::int64_t leakage_share_milli_permille = 20000;
  std::int64_t water_flow_milli_m3_day = 1000000;
  std::int64_t flow_capacity_milli_m3_day = 2000000;
  std::int64_t leakage_milli_m3_day = 20000;
  bool operator==(const Link178& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           pipe_material == o.pipe_material && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           segment_count_milli == o.segment_count_milli &&
           pipe_diameter_milli_mm == o.pipe_diameter_milli_mm &&
           service_radius_milli_km == o.service_radius_milli_km &&
           leakage_share_milli_permille == o.leakage_share_milli_permille &&
           water_flow_milli_m3_day == o.water_flow_milli_m3_day &&
           flow_capacity_milli_m3_day ==
               o.flow_capacity_milli_m3_day &&
           leakage_milli_m3_day == o.leakage_milli_m3_day;
  }
};

struct Facility178 {
  std::string id;
  std::string name;
  FacilityKind178 kind = FacilityKind178::Groundwater;
  std::int64_t service_span_milli_km = 10000;
  std::int64_t site_area_milli_m2 = 5000000;
  std::int64_t pump_power_milli_kw = 50000;
  std::int64_t daily_water_demand_milli_m3 = 60000000;
  // Authored daily capacity, milli m3 per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_supply_capacity_milli_m3 = 120000000;
  std::int64_t water_inbound_milli_m3_day = 70000000;
  std::int64_t water_outbound_milli_m3_day = 60000000;
  std::int64_t water_losses_milli_m3_day = 10000000;
  std::int64_t availability_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node178> nodes;
  std::vector<Link178> links;
  const Node178* find_node(const std::string& node_id) const {
    for (const Node178& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link178* find_link(
      const std::string& link_id) const {
    for (const Link178& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Facility178& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           service_span_milli_km == o.service_span_milli_km &&
           site_area_milli_m2 == o.site_area_milli_m2 &&
           pump_power_milli_kw == o.pump_power_milli_kw &&
           daily_water_demand_milli_m3 ==
               o.daily_water_demand_milli_m3 &&
           daily_supply_capacity_milli_m3 ==
               o.daily_supply_capacity_milli_m3 &&
           water_inbound_milli_m3_day ==
               o.water_inbound_milli_m3_day &&
           water_outbound_milli_m3_day ==
               o.water_outbound_milli_m3_day &&
           water_losses_milli_m3_day ==
               o.water_losses_milli_m3_day &&
           availability_share_milli_permille ==
               o.availability_share_milli_permille &&
           temperature_milli_c == o.temperature_milli_c &&
           nodes == o.nodes && links == o.links;
  }
};

struct State178 {
  std::size_t capacity = 64;  // authored facility rows
  // Authored node / link bounds per facility.
  std::size_t max_nodes_per_facility = 128;
  std::size_t max_links_per_facility = 256;
  // Authored total-length bound per facility, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_facility = 100000000;
  std::vector<Facility178> facilities;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateFacilityId diagnostic, never used.
  const Facility178* find_facility(const std::string& id) const {
    for (const Facility178& facility : facilities)
      if (facility.id == id) return &facility;
    return nullptr;
  }
  bool operator==(const State178& o) const {
    return capacity == o.capacity &&
           max_nodes_per_facility == o.max_nodes_per_facility &&
           max_links_per_facility ==
               o.max_links_per_facility &&
           max_total_length_per_facility ==
               o.max_total_length_per_facility &&
           facilities == o.facilities &&
           authored_only == o.authored_only;
  }
};

inline State178 make_default_state178() { return State178(); }

inline Node178 make_node178(
    const std::string& id, const std::string& name,
    NodeKind178 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t flow_share_milli_permille,
    std::int64_t flow_capacity_milli_m3_day,
    std::int64_t net_water_flow_milli_m3_day,
    std::int64_t stored_water_milli_m3 = 0,
    std::int64_t tank_capacity_milli_m3 = 0) {
  Node178 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.flow_share_milli_permille = flow_share_milli_permille;
  node.flow_capacity_milli_m3_day = flow_capacity_milli_m3_day;
  node.net_water_flow_milli_m3_day = net_water_flow_milli_m3_day;
  node.stored_water_milli_m3 = stored_water_milli_m3;
  node.tank_capacity_milli_m3 = tank_capacity_milli_m3;
  if (kind == NodeKind178::StorageTank) {
    // Convenience water-class definition for a water class
    // node; set_node178 authors it atomically
    // when a different water class is wanted.
    node.water_class = WaterClass178::Potable;
    node.treatment_stage_milli = 3000;
    node.flow_need_milli_m3_day = 5000;
    node.pumping_need_milli_hours_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link178 make_link178(
    const std::string& id, const std::string& name,
    LinkKind178 kind, PipeMaterial178 pipe_material,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t segment_count_milli, std::int64_t pipe_diameter_milli_mm,
    std::int64_t service_radius_milli_km,
    std::int64_t leakage_share_milli_permille,
    std::int64_t water_flow_milli_m3_day,
    std::int64_t flow_capacity_milli_m3_day,
    std::int64_t leakage_milli_m3_day) {
  Link178 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.pipe_material = pipe_material;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.segment_count_milli = segment_count_milli;
  link.pipe_diameter_milli_mm = pipe_diameter_milli_mm;
  link.service_radius_milli_km = service_radius_milli_km;
  link.leakage_share_milli_permille = leakage_share_milli_permille;
  link.water_flow_milli_m3_day = water_flow_milli_m3_day;
  link.flow_capacity_milli_m3_day = flow_capacity_milli_m3_day;
  link.leakage_milli_m3_day = leakage_milli_m3_day;
  return link;
}

inline Facility178 make_facility178(
    const std::string& id, const std::string& name,
    FacilityKind178 kind, std::int64_t service_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t pump_power_milli_kw,
    std::int64_t daily_water_demand_milli_m3,
    std::int64_t daily_supply_capacity_milli_m3,
    std::int64_t water_inbound_milli_m3_day,
    std::int64_t water_outbound_milli_m3_day,
    std::int64_t water_losses_milli_m3_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Facility178 facility;
  facility.id = id;
  facility.name = name;
  facility.kind = kind;
  facility.service_span_milli_km = service_span_milli_km;
  facility.site_area_milli_m2 = site_area_milli_m2;
  facility.pump_power_milli_kw = pump_power_milli_kw;
  facility.daily_water_demand_milli_m3 =
      daily_water_demand_milli_m3;
  facility.daily_supply_capacity_milli_m3 =
      daily_supply_capacity_milli_m3;
  facility.water_inbound_milli_m3_day = water_inbound_milli_m3_day;
  facility.water_outbound_milli_m3_day = water_outbound_milli_m3_day;
  facility.water_losses_milli_m3_day =
      water_losses_milli_m3_day;
  facility.availability_share_milli_permille =
      availability_share_milli_permille;
  facility.temperature_milli_c = temperature_milli_c;
  return facility;
}

// ---- Pure-function data layer ----------------------
// Pure functions of the authored rows. Distinct
// nodes / links are first rows per id;
// duplicate rows never contribute.
inline std::vector<const Node178*> distinct_nodes178(
    const Facility178& facility) {
  std::vector<const Node178*> out;
  std::set<std::string> seen;
  for (const Node178& node : facility.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link178*> distinct_links178(
    const Facility178& facility) {
  std::vector<const Link178*> out;
  std::set<std::string> seen;
  for (const Link178& link : facility.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree178(const Facility178& facility,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node178* node : distinct_nodes178(facility))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link178* link :
       distinct_links178(facility)) {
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
inline std::size_t component_count178(
    const Facility178& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node178* node : distinct_nodes178(facility))
    node_ids.insert(node->id);
  for (const Link178* link :
       distinct_links178(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::set<std::string> valid;
  std::size_t components = 0;
  for (const auto& entry : adjacency) {
    if (!valid.insert(entry.first).second) continue;
    ++components;
    std::vector<std::string> stack;
    stack.push_back(entry.first);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      for (const std::string& next : adjacency[at])
        if (valid.insert(next).second) stack.push_back(next);
    }
  }
  return components;
}

inline std::size_t node_kind_count178(const Facility178& facility,
                                      NodeKind178 kind) {
  std::size_t count = 0;
  for (const Node178* node : distinct_nodes178(facility))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count178(
    const Facility178& facility, LinkKind178 kind) {
  std::size_t count = 0;
  for (const Link178* link :
       distinct_links178(facility))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count178(
    const Facility178& facility) {
  std::set<int> seen;
  for (const Node178* node : distinct_nodes178(facility))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count178(
    const Facility178& facility) {
  std::set<int> seen;
  for (const Link178* link :
       distinct_links178(facility))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_pipe_material_count178(
    const Facility178& facility) {
  std::set<int> seen;
  for (const Link178* link :
       distinct_links178(facility))
    seen.insert(static_cast<int>(link->pipe_material));
  return seen.size();
}

inline std::int64_t total_length178(
    const Facility178& facility) {
  std::int64_t total = 0;
  for (const Link178* link :
       distinct_links178(facility))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_water_flow178(
    const Facility178& facility) {
  std::int64_t total = 0;
  for (const Link178* link :
       distinct_links178(facility))
    total += link->water_flow_milli_m3_day;
  return total;
}

inline std::int64_t total_link_flow_capacity178(
    const Facility178& facility) {
  std::int64_t total = 0;
  for (const Link178* link :
       distinct_links178(facility))
    total += link->flow_capacity_milli_m3_day;
  return total;
}

// Mean link service radius, milli km; zero with
// no links.
inline std::int64_t mean_service_radius178(
    const Facility178& facility) {
  const std::size_t count = distinct_links178(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link178* link :
       distinct_links178(facility))
    total += link->service_radius_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_segment_count178(
    const Facility178& facility) {
  const std::size_t count = distinct_links178(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link178* link :
       distinct_links178(facility))
    total += link->segment_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// WaterClass inbound minus water outbound minus water losses
// losses,
// milli m3 per day; zero is exact authored
// water_class conservation.
inline std::int64_t water_residual178(
    const Facility178& facility) {
  return facility.water_inbound_milli_m3_day -
         facility.water_outbound_milli_m3_day -
         facility.water_losses_milli_m3_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille178(
    const Facility178& facility) {
  if (facility.daily_supply_capacity_milli_m3 <= 0) return 0;
  return facility.daily_water_demand_milli_m3 * 1000 /
         facility.daily_supply_capacity_milli_m3;
}

// Authored leakage at the authored flow and leakage
// share, milli m3/day: water_flow_milli_m3_day *
// leakage_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored leakage is returned so no
// leakage
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_leakage178(const Link178& link) {
  if (link.water_flow_milli_m3_day < 0 ||
      link.water_flow_milli_m3_day > kMaxLinkHaulMilliM3Day178 ||
      link.leakage_share_milli_permille < 0 ||
      link.leakage_share_milli_permille >
          kMaxLeakageShareMilliPermille178)
    return link.leakage_milli_m3_day;
  return link.water_flow_milli_m3_day *
         link.leakage_share_milli_permille / 1000000;
}

// Connectivity index in permille: link
// richness (20 per distinct link) plus
// node-kind breadth (60 per distinct node kind)
// plus link-kind breadth (60 per distinct
// link kind) plus pipe_material breadth (40 per
// distinct pipe_material), capped at 1000, divided by
// the connected-component count (a split facility
// is less connected). Authored arithmetic only,
// not a measured facility index.
inline std::int64_t connectivity_permille178(
    const Facility178& facility) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links178(facility).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count178(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count178(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_pipe_material_count178(facility)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count178(facility);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille178(
    const Facility178& facility) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille178(facility) / 2);
  const std::int64_t score =
      connectivity_permille178(facility) - penalty;
  return score < 0 ? 0 : score;
}

// Mean service stage over distinct storage-tank nodes,
// milli stages; zero with no tank node.
inline std::int64_t mean_treatment_stage178(
    const Facility178& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node178* node : distinct_nodes178(facility))
    if (node->kind == NodeKind178::StorageTank) {
      total += node->treatment_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock flow need over distinct
// storage-tank nodes, milli m3/day.
inline std::int64_t total_flow_need178(
    const Facility178& facility) {
  std::int64_t total = 0;
  for (const Node178* node : distinct_nodes178(facility))
    if (node->kind == NodeKind178::StorageTank)
      total += node->flow_need_milli_m3_day;
  return total;
}

// Mean pumping need over distinct storage-tank nodes,
// milli hours/day; zero with no tank node.
inline std::int64_t mean_pumping_need178(
    const Facility178& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node178* node : distinct_nodes178(facility))
    if (node->kind == NodeKind178::StorageTank) {
      total += node->pumping_need_milli_hours_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state178(const State178& state) {
  if (!state.authored_only)
    return detail::err178("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxFacilitys178)
    return detail::err178(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_facility < 1 ||
      state.max_nodes_per_facility > kMaxNodesPerFacility178)
    return detail::err178(
        "MaxNodesInvalid",
        "max_nodes_per_facility=" +
            std::to_string(state.max_nodes_per_facility));
  if (state.max_links_per_facility < 1 ||
      state.max_links_per_facility >
          kMaxLinksPerFacility178)
    return detail::err178(
        "MaxLinksInvalid",
        "max_links_per_facility=" +
            std::to_string(state.max_links_per_facility));
  if (state.max_total_length_per_facility < 1 ||
      state.max_total_length_per_facility > 4000000000000LL)
    return detail::err178(
        "MaxTotalLengthInvalid",
        "max_total_length_per_facility=" +
            std::to_string(state.max_total_length_per_facility));
  if (state.facilities.size() > kMaxFacilitys178)
    return detail::err178(
        "FacilityCountOverCap",
        "count=" + std::to_string(state.facilities.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Facility178& facility : state.facilities) {
    if (!detail::valid_id178(facility.id, kMaxIdLength178))
      return detail::err178("FacilityIdInvalid",
                            "id=" + facility.id);
    if (facility.name.size() > kMaxNameLength178 ||
        !detail::control_free178(facility.name))
      return detail::err178("FacilityNameInvalid",
                            "id=" + facility.id);
    if (!wide(facility.service_span_milli_km) ||
        !wide(facility.site_area_milli_m2) ||
        !wide(facility.pump_power_milli_kw) ||
        !wide(facility.daily_water_demand_milli_m3) ||
        !wide(facility.daily_supply_capacity_milli_m3) ||
        !wide(facility.water_inbound_milli_m3_day) ||
        !wide(facility.water_outbound_milli_m3_day) ||
        !wide(facility.water_losses_milli_m3_day) ||
        !wide(facility.availability_share_milli_permille) ||
        !wide(facility.temperature_milli_c))
      return detail::err178("FacilityParameterInvalid",
                            "id=" + facility.id);
    if (facility.nodes.size() > kMaxNodesPerFacility178)
      return detail::err178(
          "NodeCountOverCap",
          "id=" + facility.id +
              ":count=" + std::to_string(facility.nodes.size()));
    for (const Node178& node : facility.nodes) {
      if (!detail::valid_id178(node.id, kMaxNodeIdLength178))
        return detail::err178(
            "NodeIdInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength178 ||
          !detail::control_free178(node.name))
        return detail::err178(
            "NodeNameInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.flow_share_milli_permille) ||
          !wide(node.flow_capacity_milli_m3_day) ||
          !wide(node.net_water_flow_milli_m3_day) ||
          !wide(node.stored_water_milli_m3) ||
          !wide(node.tank_capacity_milli_m3) ||
          !wide(node.treatment_stage_milli) ||
          !wide(node.flow_need_milli_m3_day) ||
          !wide(node.pumping_need_milli_hours_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err178(
            "NodeParameterInvalid",
            "facility=" + facility.id + ":node=" + node.id);
    }
    if (facility.links.size() > kMaxLinksPerFacility178)
      return detail::err178(
          "LinkCountOverCap",
          "id=" + facility.id + ":count=" +
              std::to_string(facility.links.size()));
    for (const Link178& link : facility.links) {
      if (!detail::valid_id178(link.id, kMaxNodeIdLength178))
        return detail::err178(
            "LinkIdInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength178 ||
          !detail::control_free178(link.name))
        return detail::err178(
            "LinkNameInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (!detail::valid_id178(link.from_node,
                               kMaxNodeIdLength178) ||
          !detail::valid_id178(link.to_node,
                               kMaxNodeIdLength178))
        return detail::err178(
            "LinkNodeInvalid",
            "facility=" + facility.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.segment_count_milli) ||
          !wide(link.pipe_diameter_milli_mm) ||
          !wide(link.service_radius_milli_km) ||
          !wide(link.leakage_share_milli_permille) ||
          !wide(link.water_flow_milli_m3_day) ||
          !wide(link.flow_capacity_milli_m3_day) ||
          !wide(link.leakage_milli_m3_day))
        return detail::err178(
            "LinkParameterInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic178 {
  DiagnosticKind178 kind =
      DiagnosticKind178::ParameterOutOfRange;
  std::string entity;     // facility / node / link / facilities
  std::string subject;    // facility id (or facilities)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // facility row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic178 make_diagnostic178(
    DiagnosticKind178 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic178 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err178(diagnostic_kind_name178(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain178 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain178> facility_domains178(
    const Facility178& facility) {
  std::vector<ParamDomain178> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain178 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("service_span_milli_km", facility.service_span_milli_km,
      kMinServiceSpanMilliKm178, kMaxServiceSpanMilliKm178);
  add("site_area_milli_m2", facility.site_area_milli_m2,
      1, kMaxSiteAreaMilliM2178);
  add("pump_power_milli_kw", facility.pump_power_milli_kw,
      0, kMaxPumpPowerMilliKw178);
  add("daily_water_demand_milli_m3",
      facility.daily_water_demand_milli_m3, 0,
      kMaxDailyWaterMilliM3178);
  add("daily_supply_capacity_milli_m3",
      facility.daily_supply_capacity_milli_m3, 0,
      kMaxDailyWaterMilliM3178);
  add("water_inbound_milli_m3_day",
      facility.water_inbound_milli_m3_day, 0,
      kMaxWaterClassMilliM3Day178);
  add("water_outbound_milli_m3_day",
      facility.water_outbound_milli_m3_day, 0, kMaxWaterClassMilliM3Day178);
  add("water_losses_milli_m3_day",
      facility.water_losses_milli_m3_day, 0,
      kMaxWaterClassMilliM3Day178);
  add("availability_share_milli_permille",
      facility.availability_share_milli_permille, 0,
      kMaxAvailabilityShareMilliPermille178);
  add("temperature_milli_c", facility.temperature_milli_c,
      kMinTemperatureMilliC178, kMaxTemperatureMilliC178);
  return domains;
}
inline std::vector<ParamDomain178> node_domains178(
    const Node178& node) {
  std::vector<ParamDomain178> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain178 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM178,
      kMaxCoordinateMilliM178);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM178,
      kMaxCoordinateMilliM178);
  add("flow_share_milli_permille",
      node.flow_share_milli_permille,
      kMinFlowShareMilliPermille178,
      kMaxFlowShareMilliPermille178);
  add("flow_capacity_milli_m3_day", node.flow_capacity_milli_m3_day,
      0, kMaxNodeLineCapacityMilliM3Day178);
  add("net_water_flow_milli_m3_day", node.net_water_flow_milli_m3_day,
      -kMaxNetWaterFlowMilliM3Day178, kMaxNetWaterFlowMilliM3Day178);
  add("stored_water_milli_m3", node.stored_water_milli_m3,
      0, kMaxStoredWaterMilliM3178);
  add("tank_capacity_milli_m3",
      node.tank_capacity_milli_m3, 0,
      kMaxStoredWaterMilliM3178);
  add("treatment_stage_milli", node.treatment_stage_milli, 0,
      kMaxTreatmentStageMilli178);
  add("flow_need_milli_m3_day",
      node.flow_need_milli_m3_day, 0,
      kMaxFlowNeedMilliM3Day178);
  add("pumping_need_milli_hours_day",
      node.pumping_need_milli_hours_day, 0,
      kMaxPumpingNeedMilliHoursDay178);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC178, kMaxTemperatureMilliC178);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC178, kMaxTemperatureMilliC178);
  return domains;
}
inline std::vector<ParamDomain178> link_domains178(
    const Link178& link) {
  std::vector<ParamDomain178> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain178 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm178);
  add("segment_count_milli", link.segment_count_milli,
      kMinSegmentCountMilli178, kMaxSegmentCountMilli178);
  add("pipe_diameter_milli_mm", link.pipe_diameter_milli_mm, kMinPipeDiameterMilliMm178,
      kMaxPipeDiameterMilliMm178);
  add("service_radius_milli_km", link.service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm178);
  add("leakage_share_milli_permille",
      link.leakage_share_milli_permille, 0,
      kMaxLeakageShareMilliPermille178);
  add("water_flow_milli_m3_day", link.water_flow_milli_m3_day, 0,
      kMaxLinkHaulMilliM3Day178);
  add("flow_capacity_milli_m3_day",
      link.flow_capacity_milli_m3_day, 0,
      kMaxLinkHaulMilliM3Day178);
  add("leakage_milli_m3_day", link.leakage_milli_m3_day, 0,
      kMaxLeakageMilliM3Day178);
  return domains;
}
// First facility_kind rule the facility breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string facility_kind_conflict178(
    const Facility178& facility, std::string* field) {
  const FacilityKindRange178 range =
      facility_kind_range178(facility.kind);
  const auto check = [field](const char* name,
                             std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) -> std::string {
    if (value >= lo && value <= hi) return "";
    *field = name;
    return std::string(name) + "=" + std::to_string(value) +
           ":facility_kind_range=" + std::to_string(lo) + ".." +
           std::to_string(hi);
  };
  std::string conflict = check("site_area_milli_m2",
                               facility.site_area_milli_m2,
                               range.area_lo, range.area_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("pump_power_milli_kw",
                   facility.pump_power_milli_kw, range.pump_power_lo,
                   range.pump_power_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("availability_share_milli_permille",
                   facility.availability_share_milli_permille,
                   range.availability_window_lo, range.availability_window_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("service_span_milli_km",
                   facility.service_span_milli_km,
                   range.length_lo, range.length_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("temperature_milli_c",
                   facility.temperature_milli_c,
                   range.temperature_lo, range.temperature_hi);
  if (!conflict.empty()) return conflict;
  field->clear();
  return "";
}
// First topology contradiction of a link in its
// facility; empty when it agrees. Heal fixes every
// broken rule of the link at once. End node kinds
// are only judged when both nodes exist (a
// dangling node is its own diagnostic).
inline std::string link_conflict178(
    const Facility178& facility, const Link178& link,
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
  if (link.kind == LinkKind178::Drain &&
      facility.kind != FacilityKind178::Groundwater &&
      facility.kind != FacilityKind178::Stormwater &&
      facility.kind != FacilityKind178::Reclaimed &&
      facility.kind != FacilityKind178::Wastewater)
    return conflict(
        "kind",
        std::string("kind=drain:facility_kind=") +
            facility_kind_name178(facility.kind) +
            ":expected=groundwater_or_stormwater_or_"
            "reclaimed_or_wastewater");
  if (link.pipe_material == PipeMaterial178::Hdpe &&
      facility.kind != FacilityKind178::Industrial &&
      facility.kind != FacilityKind178::Stormwater &&
      facility.kind != FacilityKind178::Reclaimed)
    return conflict(
        "pipe_material",
        std::string("pipe_material=hdpe:facility_kind=") +
            facility_kind_name178(facility.kind) +
            ":expected=industrial_or_stormwater_or_"
            "reclaimed");
  if (facility.kind == FacilityKind178::Industrial &&
      link.pipe_material != PipeMaterial178::Hdpe)
    return conflict(
        "pipe_material",
        std::string("pipe_material=") +
            pipe_material_name178(link.pipe_material) +
            ":facility_kind=industrial:expected=hdpe");
  if (facility.kind == FacilityKind178::EmergencySupply &&
      link.service_radius_milli_km >
          kMaxEmergencySupplyServiceRadiusMilliDm178)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=emergency_supply:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxEmergencySupplyServiceRadiusMilliDm178));
  if (facility.kind == FacilityKind178::Desalination &&
      link.service_radius_milli_km >
          kMaxDesalinationServiceRadiusMilliDm178)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=desalination:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxDesalinationServiceRadiusMilliDm178));
  if (facility.kind == FacilityKind178::Industrial &&
      link.leakage_share_milli_permille >
          kMaxIndustrialLeakageShareMilliPermille178)
    return conflict(
        "leakage_share_milli_permille",
        "facility_kind=industrial:leakage_share_milli_permille=" +
            std::to_string(link.leakage_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxIndustrialLeakageShareMilliPermille178));
  if (link.service_radius_milli_km >= 0 &&
      link.service_radius_milli_km <
          facility.service_span_milli_km &&
      facility.service_span_milli_km >=
          kMinServiceSpanMilliKm178 &&
      facility.service_span_milli_km <=
          kMaxServiceSpanMilliKm178)
    return conflict(
        "service_radius_milli_km",
        "service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":service_span_milli_km=" +
            std::to_string(facility.service_span_milli_km) +
            ":expected=rating_at_least_nominal");
  if (link.segment_count_milli % 1000 != 0)
    return conflict(
        "segment_count_milli",
        "segment_count_milli=" +
            std::to_string(link.segment_count_milli) +
            ":expected=whole_segments");
  const Node178* from = facility.find_node(link.from_node);
  const Node178* to = facility.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind178::TreatedMain &&
        from->kind != NodeKind178::Reservoir &&
        to->kind != NodeKind178::Reservoir)
      return conflict(
          "kind",
          "kind=treated_main:from_kind=" +
              std::string(node_kind_name178(from->kind)) +
              ":to_kind=" + node_kind_name178(to->kind) +
              ":expected=reservoir_node_at_an_end");
    if (link.kind == LinkKind178::SewerMain &&
        from->kind != NodeKind178::PumpStation &&
        from->kind != NodeKind178::Valve &&
        to->kind != NodeKind178::PumpStation &&
        to->kind != NodeKind178::Valve)
      return conflict(
          "kind",
          "kind=sewer_main:from_kind=" +
              std::string(node_kind_name178(from->kind)) +
              ":to_kind=" + node_kind_name178(to->kind) +
              ":expected=pump_station_or_valve_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored leakage disagrees with flow times
// leakage_leakage loss share; empty when it agrees within ten
// percent plus 1000 milli m3/day.
inline std::string leakage_conflict178(
    const Link178& link, std::string* field) {
  const std::int64_t expected =
      expected_leakage178(link);
  const std::int64_t tolerance =
      1000 + (expected > 0 ? expected / 10 : 0);
  const std::int64_t delta =
      link.leakage_milli_m3_day > expected
          ? link.leakage_milli_m3_day - expected
          : expected - link.leakage_milli_m3_day;
  if (delta <= tolerance) {
    field->clear();
    return "";
  }
  *field = "leakage_milli_m3_day";
  return "leakage_milli_m3_day=" +
         std::to_string(link.leakage_milli_m3_day) +
         ":load_times_leakage_share=" +
         std::to_string(expected) +
         ":tolerance=" + std::to_string(tolerance);
}
inline std::string link_signature178(
    const Link178& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name178(link.kind) + "|" +
         pipe_material_name178(link.pipe_material) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.segment_count_milli) + "|" +
         std::to_string(link.pipe_diameter_milli_mm) + "|" +
         std::to_string(link.service_radius_milli_km) + "|" +
         std::to_string(link.leakage_share_milli_permille) + "|" +
         std::to_string(link.water_flow_milli_m3_day) + "|" +
         std::to_string(link.flow_capacity_milli_m3_day) + "|" +
         std::to_string(link.leakage_milli_m3_day);
}
}  // namespace detail

inline std::vector<Diagnostic178> diagnostics178(
    const State178& state) {
  std::vector<Diagnostic178> out;
  if (state.facilities.size() > state.capacity) {
    out.push_back(detail::make_diagnostic178(
        DiagnosticKind178::CapacityExceeded, "facilities",
        "facilities", "capacity", state.facilities.size(), 0,
        "facilities=" + std::to_string(state.facilities.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility178& facility = state.facilities[i];
    if (!seen_facilities.insert(facility.id).second) {
      out.push_back(detail::make_diagnostic178(
          DiagnosticKind178::DuplicateFacilityId, "facility",
          facility.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank178(facility.name)) {
      out.push_back(detail::make_diagnostic178(
          DiagnosticKind178::EmptyFacilityName, "facility",
          facility.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain178& domain :
         detail::facility_domains178(facility)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic178(
          DiagnosticKind178::ParameterOutOfRange, "facility",
          facility.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::facility_kind_conflict178(facility, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic178(
          DiagnosticKind178::FacilityKindConflict, "facility",
          facility.id, conflict_field, i, 0,
          std::string("facility_kind=") +
              facility_kind_name178(facility.kind) + ":" +
              conflict));
    }
    if (water_residual178(facility) != 0) {
      out.push_back(detail::make_diagnostic178(
          DiagnosticKind178::WaterImbalance, "facility",
          facility.id, "water_inbound_milli_m3_day", i, 0,
          "water_inbound_milli_m3_day=" +
              std::to_string(facility.water_inbound_milli_m3_day) +
              ":water_outbound_milli_m3_day=" +
              std::to_string(facility.water_outbound_milli_m3_day) +
              ":water_losses_milli_m3_day=" +
              std::to_string(
                  facility.water_losses_milli_m3_day) +
              ":residual=" +
              std::to_string(water_residual178(facility)) +
              ":expected=supply_equals_water_outbound_plus_losses"));
    }
    if (facility.daily_water_demand_milli_m3 >
        facility.daily_supply_capacity_milli_m3) {
      out.push_back(detail::make_diagnostic178(
          DiagnosticKind178::CapacityExceeded, "facility",
          facility.id, "daily_supply_capacity_milli_m3", i, 0,
          "daily_water_demand_milli_m3=" +
              std::to_string(
                  facility.daily_water_demand_milli_m3) +
              ":daily_supply_capacity_milli_m3=" +
              std::to_string(
                  facility.daily_supply_capacity_milli_m3)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node178& node : facility.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node178& node = facility.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::DuplicateNodeId, "node",
            facility.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain178& domain :
           detail::node_domains178(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::ParameterOutOfRange, "node",
            facility.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree178(facility, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::IsolatedNode, "node", facility.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name178(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind178::Intake &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=intake:degree=" +
                std::to_string(degree) +
                ":expected=intake_degree_one"));
      } else if (node.kind == NodeKind178::Treatment &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=treatment:degree=" +
                std::to_string(degree) +
                ":expected=treatment_degree_at_least_two"));
      }
      // Net water flow sign must agree with the node kind:
      // supply_hub >= 0, consumer_cluster <= 0, passive
      // exactly 0, storage_tank either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind178::SupplyHub &&
          node.kind != NodeKind178::ConsumerCluster &&
          node.kind != NodeKind178::StorageTank;
      if ((node.kind == NodeKind178::SupplyHub &&
           node.net_water_flow_milli_m3_day < 0) ||
          (node.kind == NodeKind178::ConsumerCluster &&
           node.net_water_flow_milli_m3_day > 0) ||
          (passive && node.net_water_flow_milli_m3_day != 0)) {
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::TopologyConflict, "node",
            facility.id, node.id + ":net_water_flow_milli_m3_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name178(node.kind) +
                ":net_water_flow_milli_m3_day=" +
                std::to_string(node.net_water_flow_milli_m3_day) +
                ":expected=net_flow_sign_matches_kind"));
      }
      if (node.net_water_flow_milli_m3_day >
              node.flow_capacity_milli_m3_day ||
          node.net_water_flow_milli_m3_day <
              -node.flow_capacity_milli_m3_day) {
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::CapacityExceeded, "node",
            facility.id, node.id + ":flow_capacity_milli_m3_day",
            i, s,
            "node=" + node.id + ":net_water_flow_milli_m3_day=" +
                std::to_string(node.net_water_flow_milli_m3_day) +
                ":flow_capacity_milli_m3_day=" +
                std::to_string(node.flow_capacity_milli_m3_day)));
      }
      if (node.kind != NodeKind178::StorageTank &&
          (node.stored_water_milli_m3 != 0 ||
           node.tank_capacity_milli_m3 != 0)) {
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::TopologyConflict, "node",
            facility.id, node.id + ":stored_water_milli_m3",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name178(node.kind) +
                ":stored_water_milli_m3=" +
                std::to_string(node.stored_water_milli_m3) +
                ":tank_capacity_milli_m3=" +
                std::to_string(
                    node.tank_capacity_milli_m3) +
                ":expected=storage_tank_node_only"));
      }
      if (node.kind == NodeKind178::StorageTank &&
          node.net_water_flow_milli_m3_day != 0 &&
          node.tank_capacity_milli_m3 == 0) {
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::TopologyConflict, "node",
            facility.id, node.id + ":tank_capacity_milli_m3",
            i, s,
            "node=" + node.id +
                ":kind=storage_tank:net_water_flow_milli_m3_day=" +
                std::to_string(node.net_water_flow_milli_m3_day) +
                ":tank_capacity_milli_m3=0"
                ":expected=tank_capacity_for_net_flow"));
      }
      if (node.stored_water_milli_m3 >
          node.tank_capacity_milli_m3) {
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::CapacityExceeded, "node",
            facility.id, node.id + ":tank_capacity_milli_m3",
            i, s,
            "node=" + node.id +
                ":stored_water_milli_m3=" +
                std::to_string(node.stored_water_milli_m3) +
                ":tank_capacity_milli_m3=" +
                std::to_string(
                    node.tank_capacity_milli_m3)));
      }
      // WaterClass definition agreement, congestion,
      // tank_saturation and temperature window.
      const bool storage_tank =
          node.kind == NodeKind178::StorageTank;
      if ((storage_tank && node.water_class == WaterClass178::Empty) ||
          (!storage_tank && node.water_class != WaterClass178::Empty) ||
          (storage_tank &&
           (node.treatment_stage_milli < 1000 ||
            node.flow_need_milli_m3_day <= 0 ||
            node.pumping_need_milli_hours_day <= 0)) ||
          (!storage_tank &&
           (node.treatment_stage_milli != 0 ||
            node.flow_need_milli_m3_day != 0 ||
            node.pumping_need_milli_hours_day != 0))) {
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::TopologyConflict, "node",
            facility.id, node.id + ":water_class", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name178(node.kind) +
                ":water_class=" + water_class_name178(node.water_class) +
                ":treatment_stage_milli=" +
                std::to_string(node.treatment_stage_milli) +
                ":flow_need_milli_m3_day=" +
                std::to_string(
                    node.flow_need_milli_m3_day) +
                ":pumping_need_milli_hours_day=" +
                std::to_string(
                    node.pumping_need_milli_hours_day) +
                ":expected=water_class_definition_matches_kind"));
      }
      if (storage_tank && node.water_class != WaterClass178::Empty &&
          node.flow_need_milli_m3_day > 0 &&
          node.flow_share_milli_permille <
              node.flow_need_milli_m3_day *
                  kCongestionPerFlowNeed178) {
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::CongestionRisk, "node", facility.id,
            node.id + ":flow_share_milli_permille", i, s,
            "node=" + node.id +
                ":water_class=" + water_class_name178(node.water_class) +
                ":flow_share_milli_permille=" +
                std::to_string(
                    node.flow_share_milli_permille) +
                ":flow_need_milli_m3_day=" +
                std::to_string(
                    node.flow_need_milli_m3_day) +
                ":expected=flow_share_at_least_twenty_per_"
                "flow_need"));
      }
      // TankSaturation: stored content above 900 permille
      // of tank capacity; priority water_class and
      // industrial facilities are exempt.
      if (storage_tank && node.water_class != WaterClass178::Empty &&
          node.water_class != WaterClass178::Priority &&
          facility.kind != FacilityKind178::Industrial &&
          node.tank_capacity_milli_m3 > 0 &&
          node.stored_water_milli_m3 * 1000 >
              kTankSaturationStoragePermille178 *
                  node.tank_capacity_milli_m3) {
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::TankSaturationRisk, "node", facility.id,
            node.id + ":stored_water_milli_m3", i, s,
            "node=" + node.id +
                ":water_class=" + water_class_name178(node.water_class) +
                ":stored_water_milli_m3=" +
                std::to_string(node.stored_water_milli_m3) +
                ":tank_capacity_milli_m3=" +
                std::to_string(
                    node.tank_capacity_milli_m3) +
                ":expected=stored_at_most_900_permille_of_"
                "tank_capacity_or_priority_or_"
                "industrial_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (storage_tank && node.water_class != WaterClass178::Empty &&
           (facility.temperature_milli_c <
                node.temp_min_milli_c ||
            facility.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::TemperatureConflict, "node",
            facility.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":water_class=" + water_class_name178(node.water_class) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":facility_temperature_milli_c=" +
                std::to_string(facility.temperature_milli_c) +
                ":expected=ambient_inside_water_class_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link178& link = facility.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::DuplicateLink, "link",
            facility.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature178(link))
               .second) {
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::DuplicateLink, "link",
            facility.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain178& domain :
           detail::link_domains178(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::ParameterOutOfRange, "link",
            facility.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict178(facility, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::TopologyConflict, "link",
            facility.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::leakage_conflict178(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::LeakageConflict, "link",
            facility.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.water_flow_milli_m3_day >
          link.flow_capacity_milli_m3_day) {
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::CapacityExceeded, "link",
            facility.id,
            link.id + ":flow_capacity_milli_m3_day", i, s,
            "link=" + link.id +
                ":water_flow_milli_m3_day=" +
                std::to_string(link.water_flow_milli_m3_day) +
                ":flow_capacity_milli_m3_day=" +
                std::to_string(
                    link.flow_capacity_milli_m3_day)));
      }
      const bool from_missing =
          node_ids.find(link.from_node) == node_ids.end();
      const bool to_missing =
          node_ids.find(link.to_node) == node_ids.end();
      if (from_missing || to_missing) {
        out.push_back(detail::make_diagnostic178(
            DiagnosticKind178::DanglingNode, "link",
            facility.id,
            link.id + ":" +
                (from_missing ? "from_node" : "to_node"),
            i, s,
            "link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node +
                ":expected=node_id_in_facility"));
      }
    }
    const std::size_t components = component_count178(facility);
    if (components > 1) {
      out.push_back(detail::make_diagnostic178(
          DiagnosticKind178::DisconnectedComponent, "facility",
          facility.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (facility.nodes.size() > state.max_nodes_per_facility) {
      out.push_back(detail::make_diagnostic178(
          DiagnosticKind178::CapacityExceeded, "facility",
          facility.id, "nodes", i, facility.nodes.size(),
          "nodes=" + std::to_string(facility.nodes.size()) +
              ":max_nodes_per_facility=" +
              std::to_string(state.max_nodes_per_facility)));
    }
    if (facility.links.size() >
        state.max_links_per_facility) {
      out.push_back(detail::make_diagnostic178(
          DiagnosticKind178::CapacityExceeded, "facility",
          facility.id, "links", i, facility.links.size(),
          "links=" +
              std::to_string(facility.links.size()) +
              ":max_links_per_facility=" +
              std::to_string(state.max_links_per_facility)));
    }
    const std::int64_t total = total_length178(facility);
    if (total > state.max_total_length_per_facility) {
      out.push_back(detail::make_diagnostic178(
          DiagnosticKind178::CapacityExceeded, "facility",
          facility.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_facility=" +
              std::to_string(state.max_total_length_per_facility)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count178(const State178& state) {
  return diagnostics178(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, facility_kind conflict, flow imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason178(
    const State178& state, const std::string& facility_id) {
  std::size_t rows = 0;
  for (const Facility178& row : state.facilities)
    if (row.id == facility_id) ++rows;
  if (rows > 1) return "DuplicateFacilityId";
  for (const Diagnostic178& diagnostic :
       diagnostics178(state)) {
    if (diagnostic.subject != facility_id) continue;
    if (diagnostic.kind == DiagnosticKind178::EmptyFacilityName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind178::DuplicateFacilityId)
      continue;
    return diagnostic_kind_name178(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct FacilityEvaluation178 {
  std::string facility_id;
  bool known = false;
  bool withheld = true;
  FacilityKind178 kind = FacilityKind178::Groundwater;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t treatment_count = 0;
  std::size_t supply_hub_count = 0;
  std::size_t consumer_cluster_count = 0;
  std::size_t storage_tank_count = 0;
  std::int64_t total_net_water_flow_milli_m3_day = 0;
  std::int64_t total_stored_water_milli_m3 = 0;
  std::int64_t total_tank_capacity_milli_m3 = 0;
  std::int64_t storage_fill_permille = 0;
  std::int64_t mean_treatment_stage_milli = 0;
  std::int64_t total_flow_need_milli_m3_day = 0;
  std::int64_t mean_pumping_need_milli_hours_day = 0;
  std::size_t distinct_node_kind_count = 0;
  std::size_t distinct_link_kind_count = 0;
  std::size_t distinct_pipe_material_count = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_link_water_flow_milli_m3_day = 0;
  std::int64_t total_link_flow_capacity_milli_m3_day = 0;
  std::int64_t mean_service_radius_milli_km = 0;
  std::int64_t mean_segment_count_milli = 0;
  std::int64_t water_residual_milli_m3_day = 0;
  std::int64_t demand_ratio_permille = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t health_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline FacilityEvaluation178 evaluate_facility178(
    const State178& state, const std::string& facility_id) {
  FacilityEvaluation178 evaluation;
  evaluation.facility_id = facility_id;
  const Facility178* facility = state.find_facility(facility_id);
  if (facility == nullptr) {
    evaluation.status = detail::err178(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=UnknownFacility");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = facility->kind;
  evaluation.node_count = distinct_nodes178(*facility).size();
  evaluation.link_count =
      distinct_links178(*facility).size();
  evaluation.component_count = component_count178(*facility);
  evaluation.treatment_count =
      node_kind_count178(*facility, NodeKind178::Treatment);
  evaluation.supply_hub_count =
      node_kind_count178(*facility, NodeKind178::SupplyHub);
  evaluation.consumer_cluster_count =
      node_kind_count178(*facility, NodeKind178::ConsumerCluster);
  evaluation.storage_tank_count =
      node_kind_count178(*facility, NodeKind178::StorageTank);
  for (const Node178* node : distinct_nodes178(*facility)) {
    evaluation.total_net_water_flow_milli_m3_day +=
        node->net_water_flow_milli_m3_day;
    evaluation.total_stored_water_milli_m3 +=
        node->stored_water_milli_m3;
    evaluation.total_tank_capacity_milli_m3 +=
        node->tank_capacity_milli_m3;
  }
  if (evaluation.total_tank_capacity_milli_m3 > 0)
    evaluation.storage_fill_permille =
        evaluation.total_stored_water_milli_m3 * 1000 /
        evaluation.total_tank_capacity_milli_m3;
  evaluation.mean_treatment_stage_milli =
      mean_treatment_stage178(*facility);
  evaluation.total_flow_need_milli_m3_day =
      total_flow_need178(*facility);
  evaluation.mean_pumping_need_milli_hours_day =
      mean_pumping_need178(*facility);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count178(*facility);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count178(*facility);
  evaluation.distinct_pipe_material_count =
      distinct_pipe_material_count178(*facility);
  evaluation.total_length_milli_km = total_length178(*facility);
  evaluation.total_link_water_flow_milli_m3_day =
      total_link_water_flow178(*facility);
  evaluation.total_link_flow_capacity_milli_m3_day =
      total_link_flow_capacity178(*facility);
  evaluation.mean_service_radius_milli_km =
      mean_service_radius178(*facility);
  evaluation.mean_segment_count_milli =
      mean_segment_count178(*facility);
  evaluation.water_residual_milli_m3_day =
      water_residual178(*facility);
  evaluation.demand_ratio_permille =
      demand_ratio_permille178(*facility);
  evaluation.connectivity_permille =
      connectivity_permille178(*facility);
  evaluation.health_permille = health_permille178(*facility);
  const std::string reason =
      detail::withheld_reason178(state, facility_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err178(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct FacilityRow178 {
  std::string facility_id;
  std::string name;
  std::string kind;
  std::int64_t site_area_milli_m2 = 0;
  std::int64_t pump_power_milli_kw = 0;
  std::int64_t daily_water_demand_milli_m3 = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t consumer_cluster_count = 0;
  std::int64_t mean_treatment_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<FacilityRow178> facility_rows178(
    const State178& state) {
  const std::vector<Diagnostic178> diagnostics =
      diagnostics178(state);
  std::vector<FacilityRow178> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility178& facility = state.facilities[i];
    FacilityRow178 row;
    row.facility_id = facility.id;
    row.name = facility.name;
    row.kind = facility_kind_name178(facility.kind);
    row.site_area_milli_m2 = facility.site_area_milli_m2;
    row.pump_power_milli_kw = facility.pump_power_milli_kw;
    row.daily_water_demand_milli_m3 =
        facility.daily_water_demand_milli_m3;
    row.node_count = distinct_nodes178(facility).size();
    row.link_count = distinct_links178(facility).size();
    row.consumer_cluster_count =
        node_kind_count178(facility, NodeKind178::ConsumerCluster);
    row.mean_treatment_stage_milli =
        mean_treatment_stage178(facility);
    row.connectivity_permille =
        connectivity_permille178(facility);
    row.demand_ratio_permille =
        demand_ratio_permille178(facility);
    row.status = "ok";
    for (const Diagnostic178& diagnostic : diagnostics) {
      if (diagnostic.subject == facility.id &&
          diagnostic.index == i &&
          diagnostic.entity != "facilities") {
        row.status = diagnostic_kind_name178(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(facility.id).second && row.status == "ok")
      row.status = "DuplicateFacilityId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow178 {
  std::string facility_id;
  std::string link_id;
  std::string kind;
  std::string pipe_material;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 0;
  std::int64_t service_radius_milli_km = 0;
  std::int64_t water_flow_milli_m3_day = 0;
  std::string status;
};

inline std::vector<LinkRow178> link_rows178(
    const State178& state) {
  const std::vector<Diagnostic178> diagnostics =
      diagnostics178(state);
  std::vector<LinkRow178> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility178& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link178& link = facility.links[s];
      LinkRow178 row;
      row.facility_id = facility.id;
      row.link_id = link.id;
      row.kind = link_kind_name178(link.kind);
      row.pipe_material = pipe_material_name178(link.pipe_material);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.service_radius_milli_km = link.service_radius_milli_km;
      row.water_flow_milli_m3_day = link.water_flow_milli_m3_day;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic178& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name178(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow178 {
  std::string facility_id;
  std::string node_id;
  std::string kind;
  std::string water_class;
  std::int64_t treatment_stage_milli = 0;
  std::int64_t flow_share_milli_permille = 0;
  std::int64_t flow_need_milli_m3_day = 0;
  std::int64_t pumping_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow178> node_rows178(
    const State178& state) {
  const std::vector<Diagnostic178> diagnostics =
      diagnostics178(state);
  std::vector<NodeRow178> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility178& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node178& node = facility.nodes[s];
      NodeRow178 row;
      row.facility_id = facility.id;
      row.node_id = node.id;
      row.kind = node_kind_name178(node.kind);
      row.water_class = water_class_name178(node.water_class);
      row.treatment_stage_milli = node.treatment_stage_milli;
      row.flow_share_milli_permille =
          node.flow_share_milli_permille;
      row.flow_need_milli_m3_day =
          node.flow_need_milli_m3_day;
      row.pumping_need_milli_hours_day =
          node.pumping_need_milli_hours_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic178& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name178(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary178 {
  std::size_t facility_count = 0;
  std::size_t distinct_facility_count = 0;
  std::size_t node_count = 0;     // distinct facilities/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct facilities (a
  // withheld facility still contributes its authored
  // numbers here, as in road167; the per-facility
  // evaluation is what withholds).
  std::int64_t total_daily_water_demand_milli_m3 = 0;
  std::int64_t mean_daily_water_demand_milli_m3 = 0;
  std::int64_t total_site_area_milli_m2 = 0;
  std::int64_t mean_site_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_water_outbound_milli_m3_day = 0;
  std::int64_t total_water_inbound_milli_m3_day = 0;
  std::int64_t total_water_losses_milli_m3_day = 0;
  std::int64_t total_stored_water_milli_m3 = 0;
  std::int64_t total_tank_capacity_milli_m3 = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t consumer_cluster_count = 0;
  std::size_t storage_tank_count = 0;
  std::int64_t mean_treatment_stage_milli = 0;
  std::int64_t total_flow_need_milli_m3_day = 0;
  std::size_t withheld_facility_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t facility_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary178 summary178(const State178& state) {
  Summary178 summary;
  summary.facility_count = state.facilities.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t treatment_stage_sum = 0;
  std::set<std::string> seen;
  for (const Facility178& facility : state.facilities) {
    if (!seen.insert(facility.id).second) continue;
    ++summary.distinct_facility_count;
    summary.node_count += distinct_nodes178(facility).size();
    summary.link_count +=
        distinct_links178(facility).size();
    summary.total_daily_water_demand_milli_m3 +=
        facility.daily_water_demand_milli_m3;
    summary.total_site_area_milli_m2 +=
        facility.site_area_milli_m2;
    summary.total_length_milli_km += total_length178(facility);
    summary.total_water_outbound_milli_m3_day +=
        facility.water_outbound_milli_m3_day;
    summary.total_water_inbound_milli_m3_day +=
        facility.water_inbound_milli_m3_day;
    summary.total_water_losses_milli_m3_day +=
        facility.water_losses_milli_m3_day;
    for (const Node178* node : distinct_nodes178(facility)) {
      summary.total_stored_water_milli_m3 +=
          node->stored_water_milli_m3;
      summary.total_tank_capacity_milli_m3 +=
          node->tank_capacity_milli_m3;
    }
    temperature_sum += facility.temperature_milli_c;
    connectivity_sum += connectivity_permille178(facility);
    summary.consumer_cluster_count +=
        node_kind_count178(facility, NodeKind178::ConsumerCluster);
    summary.storage_tank_count +=
        node_kind_count178(facility, NodeKind178::StorageTank);
    summary.total_flow_need_milli_m3_day +=
        total_flow_need178(facility);
    for (const Node178* node : distinct_nodes178(facility))
      if (node->kind == NodeKind178::StorageTank)
        treatment_stage_sum += node->treatment_stage_milli;
    if (evaluate_facility178(state, facility.id).withheld)
      ++summary.withheld_facility_count;
  }
  if (summary.distinct_facility_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_facility_count);
    summary.mean_daily_water_demand_milli_m3 =
        summary.total_daily_water_demand_milli_m3 / distinct;
    summary.mean_site_area_milli_m2 =
        summary.total_site_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.storage_tank_count > 0)
    summary.mean_treatment_stage_milli =
        treatment_stage_sum /
        static_cast<std::int64_t>(summary.storage_tank_count);
  const std::vector<Diagnostic178> diagnostics =
      diagnostics178(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic178& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind178::CapacityExceeded)
      ++summary.capacity_count;
    else if (diagnostic.entity == "link")
      ++summary.link_diag_count;
    else if (diagnostic.entity == "node")
      ++summary.node_diag_count;
    else
      ++summary.facility_diag_count;
  }
  summary.status = diagnostics.empty() ? "ok" : "diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Eleven facility rows / ten distinct, 60 distinct
// nodes, 50 distinct links, exactly six
// diagnostics: broken_main authors a zero length
// on its raw_main link (ParameterOutOfRange);
// windowless_stormwater authors a availability
// share under the stormwater window
// (FacilityKindConflict); imbalanced_groundwater
// authors water inbound above water outbound
// plus water losses (WaterImbalance);
// dangling_groundwater authors a overflow link
// into a node that does not
// exist (DanglingNode); disconnected_groundwater
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_surface_water row stands last
// (DuplicateFacilityId). north_surface_water,
// coastal_groundwater, harbor_stormwater,
// river_reclaimed and industrial_plant are clean.
// Known total daily water demand 380000000
// milli m3, mean daily water demand 38000000,
// total site area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct facilities; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the availability share
// into the stormwater window, rebalances
// water outbound to water inbound minus water losses
// losses, repoints the dangling overflow at
// the supply_hub node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten facilities, 60 nodes, 51 links,
// total length 219001 milli km, total
// water outbound 390000000 milli m3 per day,
// mean connectivity 856 permille.
inline State178 make_demo_state178() {
  State178 state;
  state.capacity = 64;
  state.max_nodes_per_facility = 128;
  state.max_links_per_facility = 256;
  state.max_total_length_per_facility = 100000000;

  // Standard six-node / five-link facility:
  // supply_hub, valve, reservoir,
  // consumer_cluster, storage_tank (potable water_class,
  // stored service stage),
  // storage_tank and intake nodes; raw_main,
  // treated_main, drain (raw_main outside
  // drain facility kinds), connector and
  // overflow links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, FacilityKind178 kind,
                           std::int64_t service_span,
                           std::int64_t area,
                           std::int64_t pump_power,
                           std::int64_t demand,
                           std::int64_t capacity,
                           std::int64_t inbound,
                           std::int64_t water_outbound,
                           std::int64_t water_losses,
                           std::int64_t availability_window,
                           std::int64_t temperature) {
    Facility178 facility = make_facility178(
        id, id, kind, service_span, area, pump_power, demand,
        capacity, inbound, water_outbound, water_losses, availability_window,
        temperature);
    const bool drain_ok =
        kind == FacilityKind178::Groundwater ||
        kind == FacilityKind178::Stormwater ||
        kind == FacilityKind178::Reclaimed ||
        kind == FacilityKind178::Wastewater;
    const bool industrial = kind == FacilityKind178::Industrial;
    const std::int64_t share = industrial ? 10000 : 20000;
    const std::int64_t leakage = 1000000 * share / 1000000;
    const PipeMaterial178 main_pipe_material =
        industrial ? PipeMaterial178::Hdpe
             : (kind == FacilityKind178::SurfaceWater
                    ? PipeMaterial178::Steel
                    : PipeMaterial178::Concrete);
    const PipeMaterial178 connector_pipe_material =
        industrial ? PipeMaterial178::Hdpe : PipeMaterial178::Steel;
    facility.nodes.push_back(make_node178(
        "supply_hub_node", "SupplyHub", NodeKind178::SupplyHub,
        -12000000, 0, service_span, 5000000, 4000000));
    facility.nodes.push_back(make_node178(
        "valve_node", "Valve", NodeKind178::Valve,
        -4000000, 0, service_span, 6000000, 0));
    facility.nodes.push_back(make_node178(
        "reservoir_node", "Reservoir",
        NodeKind178::Reservoir, 0, 0, service_span, 4000000, 0));
    facility.nodes.push_back(make_node178(
        "consumer_cluster", "Consumer cluster", NodeKind178::ConsumerCluster, 6000000, 0,
        service_span, 3000000, -2500000));
    facility.nodes.push_back(make_node178(
        "storage_tank_node", "StorageTank", NodeKind178::StorageTank,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    facility.nodes.push_back(make_node178(
        "intake_node", "Intake", NodeKind178::Intake, 10000000,
        0, service_span, 1000000, 0));
    facility.links.push_back(make_link178(
        "inbound_raw", "Inbound raw main", LinkKind178::RawMain,
        main_pipe_material, "supply_hub_node", "valve_node", 12000, 2000,
        70000, service_span, share, 1000000, 2000000, leakage));
    facility.links.push_back(make_link178(
        "treated_main", "Access link",
        LinkKind178::TreatedMain,
        industrial ? PipeMaterial178::Hdpe : PipeMaterial178::DuctileIron,
        "valve_node", "reservoir_node", 2000, 2000, 70000, service_span,
        share, 1000000, 2000000, leakage));
    facility.links.push_back(make_link178(
        "consumer_cluster_feed", "Consumer cluster feed",
        drain_ok ? LinkKind178::Drain : LinkKind178::RawMain,
        main_pipe_material, "reservoir_node", "consumer_cluster", 5000, 2000,
        70000, service_span, share, 1000000, 2000000, leakage));
    facility.links.push_back(make_link178(
        "storage_tank_tie", "StorageTank connector", LinkKind178::Connector,
        connector_pipe_material, "valve_node", "storage_tank_node", 3000, 2000,
        70000, service_span, share, 1000000, 2000000, leakage));
    facility.links.push_back(make_link178(
        "intake_overflow", "Intake overflow link", LinkKind178::Overflow,
        industrial ? PipeMaterial178::Hdpe
             : (kind == FacilityKind178::SurfaceWater
                    ? PipeMaterial178::Pvc
                    : PipeMaterial178::Concrete),
        "consumer_cluster", "intake_node", 1000, 2000, 70000, service_span,
        share, 1000000, 2000000, leakage));
    return facility;
  };

  Facility178 north = standard(
      "north_surface_water", FacilityKind178::SurfaceWater, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Facility178 city = standard(
      "coastal_groundwater", FacilityKind178::Groundwater, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Facility178 campus = standard(
      "harbor_stormwater", FacilityKind178::Stormwater, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Facility178 village = standard(
      "river_reclaimed", FacilityKind178::Reclaimed, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Facility178 industrial_plant = standard(
      "industrial_plant", FacilityKind178::Industrial, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Facility178 broken = standard(
      "broken_main", FacilityKind178::Groundwater, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Facility178 windowless = standard(
      "windowless_stormwater", FacilityKind178::Stormwater, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Facility178 imbalanced = standard(
      "imbalanced_groundwater", FacilityKind178::Groundwater,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Facility178 dangling = standard(
      "dangling_groundwater", FacilityKind178::Groundwater,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link178(
      "ghost_overflow", "Ghost overflow link", LinkKind178::Overflow,
      PipeMaterial178::Concrete, "valve_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Facility178 split = standard(
      "disconnected_groundwater", FacilityKind178::Groundwater,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: supply_hub/valve/reservoir and
  // consumer_cluster/storage_tank/intake (the
  // dangling facility carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "consumer_cluster";
  split.links[2].to_node = "storage_tank_node";
  split.links[3].from_node = "storage_tank_node";
  split.links[3].to_node = "intake_node";

  state.facilities.push_back(north);
  state.facilities.push_back(city);
  state.facilities.push_back(campus);
  state.facilities.push_back(village);
  state.facilities.push_back(industrial_plant);
  state.facilities.push_back(broken);
  state.facilities.push_back(windowless);
  state.facilities.push_back(imbalanced);
  state.facilities.push_back(dangling);
  state.facilities.push_back(split);
  state.facilities.push_back(north);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte178(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text178(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte178(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text178(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte178(static_cast<unsigned char>(c)))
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
    if (safe_byte178(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines178(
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
inline std::vector<std::string> split_fields178(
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
inline bool field_value178(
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
inline bool parse_u64_178(const std::string& text,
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
inline bool parse_i64_178(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_178(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag178(const std::string& text, bool* out) {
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
inline std::string malformed178(const std::string& where) {
  return err178("Malformed", where);
}
inline bool facility_kind_from178(const std::string& name,
                             FacilityKind178* out) {
  const FacilityKind178 all[] = {
      FacilityKind178::SurfaceWater,   FacilityKind178::Groundwater,
      FacilityKind178::Stormwater, FacilityKind178::Reclaimed,
      FacilityKind178::EmergencySupply,     FacilityKind178::Industrial,
      FacilityKind178::Wastewater,    FacilityKind178::Desalination};
  for (FacilityKind178 value : all)
    if (name == facility_kind_name178(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from178(const std::string& name,
                              NodeKind178* out) {
  const NodeKind178 all[] = {
      NodeKind178::Treatment,    NodeKind178::Intake,
      NodeKind178::Reservoir,      NodeKind178::PumpStation,
      NodeKind178::Valve, NodeKind178::SupplyHub,
      NodeKind178::ConsumerCluster,      NodeKind178::StorageTank};
  for (NodeKind178 value : all)
    if (name == node_kind_name178(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from178(const std::string& name,
                                 LinkKind178* out) {
  const LinkKind178 all[] = {
      LinkKind178::RawMain, LinkKind178::Drain,
      LinkKind178::Connector, LinkKind178::TreatedMain,
      LinkKind178::SewerMain,   LinkKind178::Overflow};
  for (LinkKind178 value : all)
    if (name == link_kind_name178(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool pipe_material_from178(const std::string& name,
                            PipeMaterial178* out) {
  const PipeMaterial178 all[] = {
      PipeMaterial178::Concrete, PipeMaterial178::DuctileIron,
      PipeMaterial178::Steel,  PipeMaterial178::Pvc,
      PipeMaterial178::Hdpe,    PipeMaterial178::Fiberglass};
  for (PipeMaterial178 value : all)
    if (name == pipe_material_name178(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool water_class_from178(const std::string& name,
                         WaterClass178* out) {
  const WaterClass178 all[] = {
      WaterClass178::Empty,   WaterClass178::Potable,
      WaterClass178::Priority,     WaterClass178::Firefighting,
      WaterClass178::Irrigation,  WaterClass178::ProcessWater,
      WaterClass178::BulkSupply, WaterClass178::EmergencyReserve};
  for (WaterClass178 value : all)
    if (name == water_class_name178(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link178(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed178(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_178(link.substr(prefix.size()), &parsed)) {
    *error = malformed178(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed178(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize178(const State178& state) {
  std::string out = "weftforge-waterworks178 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_nodes_per_facility=" +
         std::to_string(state.max_nodes_per_facility);
  out += " max_links_per_facility=" +
         std::to_string(state.max_links_per_facility);
  out += " max_total_length_per_facility=" +
         std::to_string(state.max_total_length_per_facility);
  out += "\n";
  out += "facilities count=" +
         std::to_string(state.facilities.size()) + "\n";
  for (const Facility178& facility : state.facilities) {
    out += "facility id=" + facility.id;
    out += " name=" + detail::encode_text178(facility.name);
    out += " facility_kind=";
    out += facility_kind_name178(facility.kind);
    out += " service_span_milli_km=" +
           std::to_string(facility.service_span_milli_km);
    out += " site_area_milli_m2=" +
           std::to_string(facility.site_area_milli_m2);
    out += " pump_power_milli_kw=" +
           std::to_string(facility.pump_power_milli_kw);
    out += " daily_water_demand_milli_m3=" +
           std::to_string(facility.daily_water_demand_milli_m3);
    out += " daily_supply_capacity_milli_m3=" +
           std::to_string(
               facility.daily_supply_capacity_milli_m3);
    out += " water_inbound_milli_m3_day=" +
           std::to_string(facility.water_inbound_milli_m3_day);
    out += " water_outbound_milli_m3_day=" +
           std::to_string(facility.water_outbound_milli_m3_day);
    out += " water_losses_milli_m3_day=" +
           std::to_string(facility.water_losses_milli_m3_day);
    out += " availability_share_milli_permille=" +
           std::to_string(facility.availability_share_milli_permille);
    out += " temperature_milli_c=" +
           std::to_string(facility.temperature_milli_c);
    out += " nodes=" + std::to_string(facility.nodes.size());
    out += " links=" +
           std::to_string(facility.links.size());
    out += "\n";
    for (const Node178& node : facility.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text178(node.name);
      out += " kind=";
      out += node_kind_name178(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " flow_share_milli_permille=" +
             std::to_string(node.flow_share_milli_permille);
      out += " flow_capacity_milli_m3_day=" +
             std::to_string(node.flow_capacity_milli_m3_day);
      out += " net_water_flow_milli_m3_day=" +
             std::to_string(node.net_water_flow_milli_m3_day);
      out += " stored_water_milli_m3=" +
             std::to_string(node.stored_water_milli_m3);
      out += " tank_capacity_milli_m3=" +
             std::to_string(node.tank_capacity_milli_m3);
      out += " water_class=";
      out += water_class_name178(node.water_class);
      out += " treatment_stage_milli=" +
             std::to_string(node.treatment_stage_milli);
      out += " flow_need_milli_m3_day=" +
             std::to_string(node.flow_need_milli_m3_day);
      out += " pumping_need_milli_hours_day=" +
             std::to_string(
                 node.pumping_need_milli_hours_day);
      out += " temp_min_milli_c=" +
             std::to_string(node.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(node.temp_max_milli_c);
      out += "\n";
    }
    for (const Link178& link : facility.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text178(link.name);
      out += " kind=";
      out += link_kind_name178(link.kind);
      out += " pipe_material=";
      out += pipe_material_name178(link.pipe_material);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " segment_count_milli=" +
             std::to_string(link.segment_count_milli);
      out += " pipe_diameter_milli_mm=" +
             std::to_string(link.pipe_diameter_milli_mm);
      out += " service_radius_milli_km=" +
             std::to_string(link.service_radius_milli_km);
      out += " leakage_share_milli_permille=" +
             std::to_string(link.leakage_share_milli_permille);
      out += " water_flow_milli_m3_day=" +
             std::to_string(link.water_flow_milli_m3_day);
      out += " flow_capacity_milli_m3_day=" +
             std::to_string(link.flow_capacity_milli_m3_day);
      out += " leakage_milli_m3_day=" +
             std::to_string(link.leakage_milli_m3_day);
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
inline std::string deserialize178(const std::string& text,
                                  State178* target) {
  if (target == nullptr)
    return detail::err178("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines178(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-waterworks178 1")
    return detail::malformed178("header");
  State178 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields178(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value178(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value178(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value178(fields, 3,
                                "max_nodes_per_facility",
                                &max_nodes) ||
        !detail::field_value178(fields, 4,
                                "max_links_per_facility",
                                &max_links) ||
        !detail::field_value178(
            fields, 5, "max_total_length_per_facility",
            &max_length))
      return detail::malformed178("settings");
    bool authored_only = false;
    if (!detail::parse_flag178(authored, &authored_only))
      return detail::malformed178("settings_authored_only");
    if (!authored_only)
      return detail::err178("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_178(capacity, &parsed) ||
        parsed > kMaxFacilitys178)
      return detail::malformed178("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_178(max_nodes, &parsed) ||
        parsed > kMaxNodesPerFacility178)
      return detail::malformed178("settings_max_nodes");
    candidate.max_nodes_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_178(max_links, &parsed) ||
        parsed > kMaxLinksPerFacility178)
      return detail::malformed178("settings_max_links");
    candidate.max_links_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_178(
            max_length, &candidate.max_total_length_per_facility))
      return detail::malformed178("settings_max_length");
  }
  std::size_t facility_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link178(next(), "facilities",
                                     kMaxFacilitys178,
                                     &facility_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < facility_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields178(next());
    if (fields.size() != 16 || fields[0] != "facility")
      return detail::malformed178("facility_shape");
    Facility178 facility;
    std::string value;
    if (!detail::field_value178(fields, 1, "id", &facility.id))
      return detail::malformed178("facility_id_field");
    if (!detail::field_value178(fields, 2, "name", &value) ||
        !detail::decode_text178(value, &facility.name))
      return detail::malformed178("facility_name_escape");
    if (!detail::field_value178(fields, 3, "facility_kind",
                                &value) ||
        !detail::facility_kind_from178(value, &facility.kind))
      return detail::malformed178("facility_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value178(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_178(value, out);
    };
    if (!number(4, "service_span_milli_km",
                &facility.service_span_milli_km))
      return detail::malformed178("facility_service_span");
    if (!number(5, "site_area_milli_m2",
                &facility.site_area_milli_m2))
      return detail::malformed178("facility_site_area");
    if (!number(6, "pump_power_milli_kw",
                &facility.pump_power_milli_kw))
      return detail::malformed178("facility_annual_pump_power");
    if (!number(7, "daily_water_demand_milli_m3",
                &facility.daily_water_demand_milli_m3))
      return detail::malformed178("facility_daily_water_demand");
    if (!number(8, "daily_supply_capacity_milli_m3",
                &facility.daily_supply_capacity_milli_m3))
      return detail::malformed178("facility_daily_supply_capacity");
    if (!number(9, "water_inbound_milli_m3_day",
                &facility.water_inbound_milli_m3_day))
      return detail::malformed178("facility_water_inbound");
    if (!number(10, "water_outbound_milli_m3_day",
                &facility.water_outbound_milli_m3_day))
      return detail::malformed178("facility_water_outbound");
    if (!number(11, "water_losses_milli_m3_day",
                &facility.water_losses_milli_m3_day))
      return detail::malformed178("facility_water_losses");
    if (!number(12, "availability_share_milli_permille",
                &facility.availability_share_milli_permille))
      return detail::malformed178("facility_availability_share");
    if (!number(13, "temperature_milli_c",
                &facility.temperature_milli_c))
      return detail::malformed178("facility_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value178(fields, 14, "nodes", &value) ||
        !detail::parse_u64_178(value, &node_count) ||
        node_count > kMaxNodesPerFacility178)
      return detail::malformed178("facility_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value178(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_178(value, &link_count) ||
        link_count > kMaxLinksPerFacility178)
      return detail::malformed178("facility_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields178(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed178("node_shape");
      Node178 node;
      if (!detail::field_value178(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed178("node_id_field");
      if (!detail::field_value178(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text178(value, &node.name))
        return detail::malformed178("node_name_escape");
      if (!detail::field_value178(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from178(value, &node.kind))
        return detail::malformed178("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value178(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_178(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed178("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed178("node_y");
      if (!node_number(6, "flow_share_milli_permille",
                       &node.flow_share_milli_permille))
        return detail::malformed178("node_flow_share");
      if (!node_number(7, "flow_capacity_milli_m3_day",
                       &node.flow_capacity_milli_m3_day))
        return detail::malformed178("node_flow_capacity");
      if (!node_number(8, "net_water_flow_milli_m3_day",
                       &node.net_water_flow_milli_m3_day))
        return detail::malformed178("node_net_flow");
      if (!node_number(9, "stored_water_milli_m3",
                       &node.stored_water_milli_m3))
        return detail::malformed178("node_stored_water");
      if (!node_number(10, "tank_capacity_milli_m3",
                       &node.tank_capacity_milli_m3))
        return detail::malformed178("node_tank_capacity");
      if (!detail::field_value178(node_fields, 11, "water_class",
                                  &value) ||
          !detail::water_class_from178(value, &node.water_class))
        return detail::malformed178("node_water_class");
      if (!node_number(12, "treatment_stage_milli",
                       &node.treatment_stage_milli))
        return detail::malformed178("node_treatment_stage");
      if (!node_number(13, "flow_need_milli_m3_day",
                       &node.flow_need_milli_m3_day))
        return detail::malformed178("node_flow_need");
      if (!node_number(14, "pumping_need_milli_hours_day",
                       &node.pumping_need_milli_hours_day))
        return detail::malformed178("node_pumping_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed178("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed178("node_temp_max");
      facility.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields178(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed178("link_shape");
      Link178 link;
      if (!detail::field_value178(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed178("link_id_field");
      if (!detail::field_value178(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text178(value, &link.name))
        return detail::malformed178("link_name_escape");
      if (!detail::field_value178(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from178(value, &link.kind))
        return detail::malformed178("link_kind");
      if (!detail::field_value178(link_fields, 4, "pipe_material",
                                  &value) ||
          !detail::pipe_material_from178(value, &link.pipe_material))
        return detail::malformed178("link_pipe_material");
      if (!detail::field_value178(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed178("link_from_node_field");
      if (!detail::field_value178(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed178("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value178(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_178(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed178("link_length");
      if (!link_number(8, "segment_count_milli",
                          &link.segment_count_milli))
        return detail::malformed178("link_segment_count");
      if (!link_number(9, "pipe_diameter_milli_mm",
                          &link.pipe_diameter_milli_mm))
        return detail::malformed178("link_section");
      if (!link_number(10, "service_radius_milli_km",
                          &link.service_radius_milli_km))
        return detail::malformed178("link_pressure_rating");
      if (!link_number(11, "leakage_share_milli_permille",
                          &link.leakage_share_milli_permille))
        return detail::malformed178("link_leakage_share");
      if (!link_number(12, "water_flow_milli_m3_day",
                          &link.water_flow_milli_m3_day))
        return detail::malformed178("link_flow");
      if (!link_number(13, "flow_capacity_milli_m3_day",
                          &link.flow_capacity_milli_m3_day))
        return detail::malformed178("link_flow_capacity");
      if (!link_number(14, "leakage_milli_m3_day",
                          &link.leakage_milli_m3_day))
        return detail::malformed178("link_leakage");
      facility.links.push_back(link);
    }
    candidate.facilities.push_back(facility);
  }
  if (next() != "end") return detail::malformed178("missing_end");
  if (at != links.size()) return detail::malformed178("trailing");
  const std::string error = validate_state178(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity178(
    const Diagnostic178& diagnostic) {
  return std::string(diagnostic_kind_name178(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit178(State178* state,
                             State178 candidate) {
  const std::string error = validate_state178(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic178& diagnostic : diagnostics178(*state))
    ++before[diagnostic_identity178(diagnostic)];
  for (const Diagnostic178& diagnostic :
       diagnostics178(candidate)) {
    const std::string identity =
        diagnostic_identity178(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err178("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Facility178* mutable_facility178(State178* state,
                                      const std::string& id) {
  for (Facility178& facility : state->facilities)
    if (facility.id == id) return &facility;
  return nullptr;
}
inline Node178* mutable_node178(Facility178* facility,
                                const std::string& node_id) {
  for (Node178& node : facility->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link178* mutable_link178(
    Facility178* facility, const std::string& link_id) {
  for (Link178& link : facility->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string facility_unknown178(const std::string& id) {
  return err178("FacilityUnknown", "facility=" + id);
}
inline std::string node_unknown178(const std::string& id,
                                   const std::string& node_id) {
  return err178("NodeUnknown",
                "facility=" + id + ":node=" + node_id);
}
inline std::string link_unknown178(
    const std::string& id, const std::string& link_id) {
  return err178("LinkUnknown",
                "facility=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_facility178(State178* state,
                                  const Facility178& facility) {
  if (state == nullptr)
    return detail::err178("NullTarget", "add_facility");
  State178 candidate = *state;
  candidate.facilities.push_back(facility);
  return detail::commit178(state, std::move(candidate));
}

inline std::string remove_facility178(State178* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err178("NullTarget", "remove_facility");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown178(id);
  State178 candidate = *state;
  candidate.facilities.erase(
      std::remove_if(candidate.facilities.begin(),
                     candidate.facilities.end(),
                     [&id](const Facility178& facility) {
                       return facility.id == id;
                     }),
      candidate.facilities.end());
  return detail::commit178(state, std::move(candidate));
}

inline std::string rename_facility_id178(
    State178* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err178("NullTarget", "rename_facility_id");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown178(id);
  State178 candidate = *state;
  detail::mutable_facility178(&candidate, id)->id = new_id;
  return detail::commit178(state, std::move(candidate));
}

inline std::string set_facility_name178(State178* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err178("NullTarget", "set_facility_name");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown178(id);
  State178 candidate = *state;
  detail::mutable_facility178(&candidate, id)->name = name;
  return detail::commit178(state, std::move(candidate));
}

// Facility kind and every facility parameter atomically,
// so no intermediate FacilityKindConflict or
// WaterImbalance is created.
inline std::string set_facility_params178(
    State178* state, const std::string& id, FacilityKind178 kind,
    std::int64_t service_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t pump_power_milli_kw,
    std::int64_t daily_water_demand_milli_m3,
    std::int64_t daily_supply_capacity_milli_m3,
    std::int64_t water_inbound_milli_m3_day,
    std::int64_t water_outbound_milli_m3_day,
    std::int64_t water_losses_milli_m3_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err178("NullTarget", "set_facility_params");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown178(id);
  State178 candidate = *state;
  Facility178* facility = detail::mutable_facility178(&candidate, id);
  facility->kind = kind;
  facility->service_span_milli_km = service_span_milli_km;
  facility->site_area_milli_m2 = site_area_milli_m2;
  facility->pump_power_milli_kw = pump_power_milli_kw;
  facility->daily_water_demand_milli_m3 =
      daily_water_demand_milli_m3;
  facility->daily_supply_capacity_milli_m3 =
      daily_supply_capacity_milli_m3;
  facility->water_inbound_milli_m3_day = water_inbound_milli_m3_day;
  facility->water_outbound_milli_m3_day = water_outbound_milli_m3_day;
  facility->water_losses_milli_m3_day =
      water_losses_milli_m3_day;
  facility->availability_share_milli_permille =
      availability_share_milli_permille;
  facility->temperature_milli_c = temperature_milli_c;
  return detail::commit178(state, std::move(candidate));
}

inline std::string add_node178(State178* state,
                               const std::string& facility_id,
                               const Node178& node) {
  if (state == nullptr)
    return detail::err178("NullTarget", "add_node");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown178(facility_id);
  State178 candidate = *state;
  detail::mutable_facility178(&candidate, facility_id)
      ->nodes.push_back(node);
  return detail::commit178(state, std::move(candidate));
}

inline std::string remove_node178(State178* state,
                                  const std::string& facility_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err178("NullTarget", "remove_node");
  const Facility178* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown178(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown178(facility_id, node_id);
  State178 candidate = *state;
  Facility178* target =
      detail::mutable_facility178(&candidate, facility_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node178& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit178(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same facility, in the
// same candidate.
inline std::string rename_node_id178(
    State178* state, const std::string& facility_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err178("NullTarget", "rename_node_id");
  const Facility178* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown178(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown178(facility_id, node_id);
  State178 candidate = *state;
  Facility178* target =
      detail::mutable_facility178(&candidate, facility_id);
  detail::mutable_node178(target, node_id)->id = new_id;
  for (Link178& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit178(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node178(State178* state,
                               const std::string& facility_id,
                               const Node178& node) {
  if (state == nullptr)
    return detail::err178("NullTarget", "set_node");
  const Facility178* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown178(facility_id);
  if (facility->find_node(node.id) == nullptr)
    return detail::node_unknown178(facility_id, node.id);
  State178 candidate = *state;
  *detail::mutable_node178(
      detail::mutable_facility178(&candidate, facility_id),
      node.id) = node;
  return detail::commit178(state, std::move(candidate));
}

inline std::string add_link178(State178* state,
                                  const std::string& facility_id,
                                  const Link178& link) {
  if (state == nullptr)
    return detail::err178("NullTarget", "add_link");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown178(facility_id);
  State178 candidate = *state;
  detail::mutable_facility178(&candidate, facility_id)
      ->links.push_back(link);
  return detail::commit178(state, std::move(candidate));
}

inline std::string remove_link178(
    State178* state, const std::string& facility_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err178("NullTarget", "remove_link");
  const Facility178* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown178(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown178(facility_id, link_id);
  State178 candidate = *state;
  Facility178* target =
      detail::mutable_facility178(&candidate, facility_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link178& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit178(state, std::move(candidate));
}

inline std::string rename_link_id178(
    State178* state, const std::string& facility_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err178("NullTarget", "rename_link_id");
  const Facility178* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown178(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown178(facility_id, link_id);
  State178 candidate = *state;
  detail::mutable_link178(
      detail::mutable_facility178(&candidate, facility_id),
      link_id)
      ->id = new_id;
  return detail::commit178(state, std::move(candidate));
}

// Kind, pipe_material, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or LeakageConflict is
// created.
inline std::string set_link178(State178* state,
                                  const std::string& facility_id,
                                  const Link178& link) {
  if (state == nullptr)
    return detail::err178("NullTarget", "set_link");
  const Facility178* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown178(facility_id);
  if (facility->find_link(link.id) == nullptr)
    return detail::link_unknown178(facility_id, link.id);
  State178 candidate = *state;
  *detail::mutable_link178(
      detail::mutable_facility178(&candidate, facility_id),
      link.id) = link;
  return detail::commit178(state, std::move(candidate));
}

inline std::string swap_link178(State178* state,
                                   const std::string& facility_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err178("NullTarget", "swap_link");
  const Facility178* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown178(facility_id);
  if (facility->find_link(first_id) == nullptr)
    return detail::link_unknown178(facility_id, first_id);
  if (facility->find_link(second_id) == nullptr)
    return detail::link_unknown178(facility_id, second_id);
  State178 candidate = *state;
  Facility178* target =
      detail::mutable_facility178(&candidate, facility_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit178(state, std::move(candidate));
}

inline std::string set_capacity178(State178* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err178("NullTarget", "set_capacity");
  State178 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit178(state, std::move(candidate));
}

inline std::string set_limits178(
    State178* state, std::size_t max_nodes_per_facility,
    std::size_t max_links_per_facility,
    std::int64_t max_total_length_per_facility) {
  if (state == nullptr)
    return detail::err178("NullTarget", "set_limits");
  State178 candidate = *state;
  candidate.max_nodes_per_facility = max_nodes_per_facility;
  candidate.max_links_per_facility = max_links_per_facility;
  candidate.max_total_length_per_facility =
      max_total_length_per_facility;
  return detail::commit178(state, std::move(candidate));
}

inline std::string load_demo178(State178* state) {
  if (state == nullptr)
    return detail::err178("NullTarget", "load_demo");
  State178 candidate = make_demo_state178();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear178(State178* state) {
  if (state == nullptr)
    return detail::err178("NullTarget", "clear");
  State178 candidate = *state;
  candidate.facilities.clear();
  return detail::commit178(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a facility_kind clamp unbalancing flow, a
// link clamp breaking loss time, a connector
// landing on a intake) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* facility_field178(
    Facility178* facility, const std::string& field) {
  if (field == "service_span_milli_km")
    return &facility->service_span_milli_km;
  if (field == "site_area_milli_m2")
    return &facility->site_area_milli_m2;
  if (field == "pump_power_milli_kw")
    return &facility->pump_power_milli_kw;
  if (field == "daily_water_demand_milli_m3")
    return &facility->daily_water_demand_milli_m3;
  if (field == "daily_supply_capacity_milli_m3")
    return &facility->daily_supply_capacity_milli_m3;
  if (field == "water_inbound_milli_m3_day")
    return &facility->water_inbound_milli_m3_day;
  if (field == "water_outbound_milli_m3_day")
    return &facility->water_outbound_milli_m3_day;
  if (field == "water_losses_milli_m3_day")
    return &facility->water_losses_milli_m3_day;
  if (field == "availability_share_milli_permille")
    return &facility->availability_share_milli_permille;
  if (field == "temperature_milli_c")
    return &facility->temperature_milli_c;
  return nullptr;
}
inline std::int64_t* node_field178(Node178* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "flow_share_milli_permille")
    return &node->flow_share_milli_permille;
  if (field == "flow_capacity_milli_m3_day")
    return &node->flow_capacity_milli_m3_day;
  if (field == "net_water_flow_milli_m3_day")
    return &node->net_water_flow_milli_m3_day;
  if (field == "stored_water_milli_m3")
    return &node->stored_water_milli_m3;
  if (field == "tank_capacity_milli_m3")
    return &node->tank_capacity_milli_m3;
  if (field == "treatment_stage_milli")
    return &node->treatment_stage_milli;
  if (field == "flow_need_milli_m3_day")
    return &node->flow_need_milli_m3_day;
  if (field == "pumping_need_milli_hours_day")
    return &node->pumping_need_milli_hours_day;
  if (field == "temp_min_milli_c")
    return &node->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &node->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* link_field178(
    Link178* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "segment_count_milli")
    return &link->segment_count_milli;
  if (field == "pipe_diameter_milli_mm") return &link->pipe_diameter_milli_mm;
  if (field == "service_radius_milli_km")
    return &link->service_radius_milli_km;
  if (field == "leakage_share_milli_permille")
    return &link->leakage_share_milli_permille;
  if (field == "water_flow_milli_m3_day")
    return &link->water_flow_milli_m3_day;
  if (field == "flow_capacity_milli_m3_day")
    return &link->flow_capacity_milli_m3_day;
  if (field == "leakage_milli_m3_day")
    return &link->leakage_milli_m3_day;
  return nullptr;
}
// Rebalance authored water_class exactly: water outbound
// use takes water inbound minus water losses;
// water losses above water inbound are trimmed to
// water inbound with zero water outbound.
inline void rebalance_water_class178(Facility178* facility) {
  facility->water_inbound_milli_m3_day = clamp178(
      facility->water_inbound_milli_m3_day, 0,
      kMaxWaterClassMilliM3Day178);
  facility->water_losses_milli_m3_day = clamp178(
      facility->water_losses_milli_m3_day, 0,
      kMaxWaterClassMilliM3Day178);
  if (facility->water_losses_milli_m3_day >
      facility->water_inbound_milli_m3_day)
    facility->water_losses_milli_m3_day =
        facility->water_inbound_milli_m3_day;
  facility->water_outbound_milli_m3_day =
      facility->water_inbound_milli_m3_day -
      facility->water_losses_milli_m3_day;
}
// Clamp the facility_kind-window fields into the
// window, rebalance water_class, raise daily capacity
// to the authored daily demand and raise link
// service radiuss to a raised facility
// length,
// so a facility heal creates no FacilityKindConflict,
// WaterImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_facility178(Facility178* facility) {
  const FacilityKindRange178 range =
      facility_kind_range178(facility->kind);
  facility->site_area_milli_m2 = clamp178(
      facility->site_area_milli_m2, range.area_lo,
      range.area_hi);
  facility->pump_power_milli_kw = clamp178(
      facility->pump_power_milli_kw, range.pump_power_lo,
      range.pump_power_hi);
  facility->availability_share_milli_permille = clamp178(
      facility->availability_share_milli_permille, range.availability_window_lo,
      range.availability_window_hi);
  facility->service_span_milli_km = clamp178(
      facility->service_span_milli_km, range.length_lo,
      range.length_hi);
  facility->temperature_milli_c = clamp178(
      facility->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_water_class178(facility);
  if (facility->daily_water_demand_milli_m3 >
      facility->daily_supply_capacity_milli_m3) {
    facility->daily_supply_capacity_milli_m3 =
        std::min<std::int64_t>(
            kMaxDailyWaterMilliM3178,
            facility->daily_water_demand_milli_m3);
    if (facility->daily_water_demand_milli_m3 >
        facility->daily_supply_capacity_milli_m3)
      facility->daily_water_demand_milli_m3 =
          facility->daily_supply_capacity_milli_m3;
  }
  for (Link178& link : facility->links)
    if (link.service_radius_milli_km >= 0 &&
        link.service_radius_milli_km <
            facility->service_span_milli_km)
      link.service_radius_milli_km =
          facility->service_span_milli_km;
  // Widen water_class temperature windows to the
  // settled ambient temperature so a facility heal
  // creates no TemperatureConflict.
  for (Node178& node : facility->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if (node.kind == NodeKind178::StorageTank &&
        node.water_class != WaterClass178::Empty) {
      if (facility->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = facility->temperature_milli_c;
      if (facility->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = facility->temperature_milli_c;
    }
  }
}
// Settle a node net water flow / storage_tank / water_class
// state: clamp domains, net water flow sign matches
// the kind, net water flow within flow capacity,
// stored content only on a storage_tank node and
// never above storage_tank capacity, water-class definition
// matches the kind, flow_share settled out
// of congestion and tank_saturation, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// CongestionRisk, TankSaturationRisk or
// TemperatureConflict.
inline void settle_node178(
    Node178* node,
    FacilityKind178 facility_kind =
        FacilityKind178::Groundwater) {
  node->x_milli_m = clamp178(node->x_milli_m,
                            -kMaxCoordinateMilliM178,
                            kMaxCoordinateMilliM178);
  node->y_milli_m = clamp178(node->y_milli_m,
                            -kMaxCoordinateMilliM178,
                            kMaxCoordinateMilliM178);
  node->flow_share_milli_permille = clamp178(
      node->flow_share_milli_permille,
      kMinFlowShareMilliPermille178,
      kMaxFlowShareMilliPermille178);
  node->flow_capacity_milli_m3_day = clamp178(
      node->flow_capacity_milli_m3_day, 0,
      kMaxNodeLineCapacityMilliM3Day178);
  node->net_water_flow_milli_m3_day = clamp178(
      node->net_water_flow_milli_m3_day, -kMaxNetWaterFlowMilliM3Day178,
      kMaxNetWaterFlowMilliM3Day178);
  node->stored_water_milli_m3 = clamp178(
      node->stored_water_milli_m3, 0,
      kMaxStoredWaterMilliM3178);
  node->tank_capacity_milli_m3 = clamp178(
      node->tank_capacity_milli_m3, 0,
      kMaxStoredWaterMilliM3178);
  if (node->kind == NodeKind178::SupplyHub &&
      node->net_water_flow_milli_m3_day < 0)
    node->net_water_flow_milli_m3_day = 0;
  if (node->kind == NodeKind178::ConsumerCluster &&
      node->net_water_flow_milli_m3_day > 0)
    node->net_water_flow_milli_m3_day = 0;
  if (node->kind != NodeKind178::SupplyHub &&
      node->kind != NodeKind178::ConsumerCluster &&
      node->kind != NodeKind178::StorageTank)
    node->net_water_flow_milli_m3_day = 0;
  node->net_water_flow_milli_m3_day = clamp178(
      node->net_water_flow_milli_m3_day, -node->flow_capacity_milli_m3_day,
      node->flow_capacity_milli_m3_day);
  if (node->kind != NodeKind178::StorageTank) {
    node->stored_water_milli_m3 = 0;
    node->tank_capacity_milli_m3 = 0;
  } else {
    if (node->tank_capacity_milli_m3 <
        node->stored_water_milli_m3)
      node->tank_capacity_milli_m3 =
          node->stored_water_milli_m3;
    if (node->net_water_flow_milli_m3_day != 0 &&
        node->tank_capacity_milli_m3 == 0)
      node->tank_capacity_milli_m3 =
          node->net_water_flow_milli_m3_day > 0
              ? node->net_water_flow_milli_m3_day
              : -node->net_water_flow_milli_m3_day;
  }
  node->treatment_stage_milli = clamp178(
      node->treatment_stage_milli, 0, kMaxTreatmentStageMilli178);
  node->flow_need_milli_m3_day = clamp178(
      node->flow_need_milli_m3_day, 0,
      kMaxFlowNeedMilliM3Day178);
  node->pumping_need_milli_hours_day = clamp178(
      node->pumping_need_milli_hours_day, 0,
      kMaxPumpingNeedMilliHoursDay178);
  node->temp_min_milli_c = clamp178(
      node->temp_min_milli_c, kMinTemperatureMilliC178,
      kMaxTemperatureMilliC178);
  node->temp_max_milli_c = clamp178(
      node->temp_max_milli_c, kMinTemperatureMilliC178,
      kMaxTemperatureMilliC178);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind178::StorageTank) {
    if (node->water_class == WaterClass178::Empty)
      node->water_class = WaterClass178::Potable;
    if (node->treatment_stage_milli < 1000)
      node->treatment_stage_milli = 3000;
    if (node->flow_need_milli_m3_day <= 0)
      node->flow_need_milli_m3_day = 5000;
    if (node->pumping_need_milli_hours_day <= 0)
      node->pumping_need_milli_hours_day = 8000;
    const std::int64_t congestion_floor =
        node->flow_need_milli_m3_day *
        kCongestionPerFlowNeed178;
    if (node->flow_share_milli_permille < congestion_floor)
      node->flow_share_milli_permille = congestion_floor;
    if (node->water_class != WaterClass178::Priority &&
        facility_kind != FacilityKind178::Industrial &&
        node->tank_capacity_milli_m3 > 0 &&
        node->stored_water_milli_m3 * 1000 >
            kTankSaturationStoragePermille178 *
                node->tank_capacity_milli_m3)
      node->stored_water_milli_m3 =
          kTankSaturationStoragePermille178 *
              node->tank_capacity_milli_m3 / 1000;
  } else {
    node->water_class = WaterClass178::Empty;
    node->treatment_stage_milli = 0;
    node->flow_need_milli_m3_day = 0;
    node->pumping_need_milli_hours_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// intake), excluding the given id; "" when none.
inline std::string anchor_node178(const Facility178& facility,
                                  const std::string& exclude) {
  for (const Node178* node : distinct_nodes178(facility))
    if (node->id != exclude &&
        node->kind != NodeKind178::Intake)
      return node->id;
  return "";
}
inline std::string unique_link_id178(
    const Facility178& facility, const std::string& base) {
  if (facility.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id178(
    const Facility178& facility, const std::string& base) {
  if (facility.find_node(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_node(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / pipe_material / facility_kind contradictions
// and settle leakage on flow times leakage
// share, so a
// link heal creates no TopologyConflict,
// LeakageConflict or CapacityExceeded.
inline void settle_link178(Facility178* facility, Link178* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node178(*facility, link->from_node);
    if (target.empty()) {
      for (const Node178* node : distinct_nodes178(*facility))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id178(*facility, "heal_meter");
      facility->nodes.push_back(make_node178(
          target, "Heal intake", NodeKind178::Intake, 0, 0,
          facility->service_span_milli_km, 1000000, 0));
    } else {
      Node178* node = mutable_node178(facility, target);
      if (node != nullptr && node->kind == NodeKind178::Intake &&
          node_degree178(*facility, target) >= 1) {
        node->kind = NodeKind178::Treatment;
        settle_node178(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind178::Drain &&
      facility->kind != FacilityKind178::Groundwater &&
      facility->kind != FacilityKind178::Stormwater &&
      facility->kind != FacilityKind178::Reclaimed &&
      facility->kind != FacilityKind178::Wastewater)
    link->kind = LinkKind178::Connector;
  if (link->pipe_material == PipeMaterial178::Hdpe &&
      facility->kind != FacilityKind178::Industrial &&
      facility->kind != FacilityKind178::Stormwater &&
      facility->kind != FacilityKind178::Reclaimed)
    link->pipe_material = PipeMaterial178::Concrete;
  if (facility->kind == FacilityKind178::Industrial &&
      link->pipe_material != PipeMaterial178::Hdpe)
    link->pipe_material = PipeMaterial178::Hdpe;
  link->length_milli_km =
      clamp178(link->length_milli_km, 1, kMaxLengthMilliKm178);
  link->segment_count_milli = clamp178(
      (link->segment_count_milli + 500) / 1000 * 1000,
      kMinSegmentCountMilli178, kMaxSegmentCountMilli178);
  link->pipe_diameter_milli_mm = clamp178(
      link->pipe_diameter_milli_mm,
      kMinPipeDiameterMilliMm178,
      kMaxPipeDiameterMilliMm178);
  link->service_radius_milli_km = clamp178(
      link->service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm178);
  std::int64_t rating_cap = kMaxServiceRadiusMilliDm178;
  if (facility->kind == FacilityKind178::EmergencySupply)
    rating_cap = kMaxEmergencySupplyServiceRadiusMilliDm178;
  if (facility->kind == FacilityKind178::Desalination)
    rating_cap = kMaxDesalinationServiceRadiusMilliDm178;
  if (link->service_radius_milli_km > rating_cap)
    link->service_radius_milli_km = rating_cap;
  if (link->service_radius_milli_km <
          facility->service_span_milli_km &&
      facility->service_span_milli_km <= rating_cap &&
      facility->service_span_milli_km >=
          kMinServiceSpanMilliKm178)
    link->service_radius_milli_km =
        facility->service_span_milli_km;
  link->leakage_share_milli_permille = clamp178(
      link->leakage_share_milli_permille, 0,
      kMaxLeakageShareMilliPermille178);
  if (facility->kind == FacilityKind178::Industrial &&
      link->leakage_share_milli_permille >
          kMaxIndustrialLeakageShareMilliPermille178)
    link->leakage_share_milli_permille =
        kMaxIndustrialLeakageShareMilliPermille178;
  link->water_flow_milli_m3_day =
      clamp178(link->water_flow_milli_m3_day, 0, kMaxLinkHaulMilliM3Day178);
  link->flow_capacity_milli_m3_day =
      clamp178(link->flow_capacity_milli_m3_day, 0, kMaxLinkHaulMilliM3Day178);
  if (link->water_flow_milli_m3_day > link->flow_capacity_milli_m3_day)
    link->flow_capacity_milli_m3_day = link->water_flow_milli_m3_day;
  const Node178* from = facility->find_node(link->from_node);
  const Node178* to = facility->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind178::TreatedMain &&
        from->kind != NodeKind178::Reservoir &&
        to->kind != NodeKind178::Reservoir)
      link->kind = LinkKind178::Connector;
    if (link->kind == LinkKind178::SewerMain &&
        from->kind != NodeKind178::PumpStation &&
        from->kind != NodeKind178::Valve &&
        to->kind != NodeKind178::PumpStation &&
        to->kind != NodeKind178::Valve)
      link->kind = LinkKind178::Connector;
  }
  link->leakage_milli_m3_day = clamp178(expected_leakage178(*link), 0,
                                 kMaxLeakageMilliM3Day178);
}
// Placeholder connector link between two nodes, authored
// clean for the facility kind (kind, pipe_material,
// service radius at service span,
// leakage settled, flow
// under capacity, signature new in the facility).
inline Link178 placeholder_connector_link178(
    const Facility178& facility, const std::string& from,
    const std::string& to) {
  PipeMaterial178 pipe_material = PipeMaterial178::Concrete;
  std::int64_t circuits = 2000;
  if (facility.kind == FacilityKind178::Industrial)
    pipe_material = PipeMaterial178::Hdpe;
  if (facility.kind == FacilityKind178::EmergencySupply) {
    pipe_material = PipeMaterial178::Pvc;
    circuits = 1000;
  }
  if (facility.kind == FacilityKind178::Desalination) {
    pipe_material = PipeMaterial178::Fiberglass;
    circuits = 1000;
  }
  const std::int64_t rating = clamp178(
      facility.service_span_milli_km,
      kMinServiceSpanMilliKm178,
      kMaxServiceRadiusMilliDm178);
  const std::int64_t share =
      facility.kind == FacilityKind178::Industrial ? 10000 : 20000;
  Link178 link = make_link178(
      unique_link_id178(facility, "heal_tie"), "Heal connector",
      LinkKind178::Connector, pipe_material, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link178* existing : distinct_links178(facility))
    signatures.insert(link_signature178(*existing));
  while (signatures.find(link_signature178(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-intake node per component where one
// exists), in node-table order.
inline std::vector<std::string> component_anchors178(
    const Facility178& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node178* node : distinct_nodes178(facility))
    node_ids.insert(node->id);
  for (const Link178* link :
       distinct_links178(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> valid;
  for (const Node178* node : distinct_nodes178(facility)) {
    if (adjacency.find(node->id) == adjacency.end()) continue;
    if (!valid.insert(node->id).second) continue;
    std::vector<std::string> members;
    std::vector<std::string> stack;
    stack.push_back(node->id);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      members.push_back(at);
      for (const std::string& next : adjacency[at])
        if (valid.insert(next).second) stack.push_back(next);
    }
    std::string anchor = members.front();
    for (const std::string& member : members) {
      const Node178* member_node = facility.find_node(member);
      if (member_node != nullptr &&
          member_node->kind != NodeKind178::Intake) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first178(State178* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err178("NullTarget", "heal_first");
  const std::vector<Diagnostic178> diagnostics =
      diagnostics178(*state);
  if (diagnostics.empty())
    return detail::err178("NoDiagnostic", "heal_first");
  const Diagnostic178 first = diagnostics.front();
  State178 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind178::CapacityExceeded: {
      if (first.entity == "facilities") {
        candidate.capacity = std::min<std::size_t>(
            kMaxFacilitys178, candidate.facilities.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Facility178& facility = candidate.facilities[first.index];
        Link178& link =
            facility.links[first.sub_index];
        const std::int64_t was =
            link.flow_capacity_milli_m3_day;
        detail::settle_link178(&facility, &link);
        action = "raised placeholder "
                 "flow_capacity_milli_m3_day to " +
                 std::to_string(
                     link.flow_capacity_milli_m3_day) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Facility178& facility = candidate.facilities[first.index];
        Node178& node = facility.nodes[first.sub_index];
        const std::int64_t was_net_flow =
            node.net_water_flow_milli_m3_day;
        const std::int64_t was_stored =
            node.stored_water_milli_m3;
        detail::settle_node178(&node);
        action = "settled placeholder net_water_flow_milli_m3_day " +
                 std::to_string(node.net_water_flow_milli_m3_day) +
                 " and stored_water_milli_m3 " +
                 std::to_string(node.stored_water_milli_m3) +
                 " within authored capacity for node " +
                 node.id + " in " + facility.id + " (was net water flow " +
                 std::to_string(was_net_flow) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_facility =
            std::min<std::size_t>(
                kMaxNodesPerFacility178,
                candidate.facilities[first.index].nodes.size());
        action = "raised authored max_nodes_per_facility to " +
                 std::to_string(
                     candidate.max_nodes_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_facility =
            std::min<std::size_t>(
                kMaxLinksPerFacility178,
                candidate.facilities[first.index]
                    .links.size());
        action = "raised authored max_links_per_facility "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length178(candidate.facilities[first.index]);
        candidate.max_total_length_per_facility =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_facility to " +
            std::to_string(
                candidate.max_total_length_per_facility) +
            " (disclosed placeholder)";
      } else {
        Facility178& facility = candidate.facilities[first.index];
        const std::int64_t was =
            facility.daily_supply_capacity_milli_m3;
        detail::settle_facility178(&facility);
        action = "raised placeholder "
                 "daily_supply_capacity_milli_m3 to " +
                 std::to_string(
                     facility.daily_supply_capacity_milli_m3) +
                 " for " + facility.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind178::DuplicateFacilityId: {
      action = "dropped duplicate facility row " + first.subject +
               " (disclosed placeholder)";
      candidate.facilities.erase(
          candidate.facilities.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind178::EmptyFacilityName: {
      Facility178& facility = candidate.facilities[first.index];
      facility.name = "Unnamed facility";
      action = "authored placeholder facility name for " +
               facility.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind178::ParameterOutOfRange: {
      Facility178& facility = candidate.facilities[first.index];
      if (first.entity == "facility") {
        for (const detail::ParamDomain178& domain :
             detail::facility_domains178(facility)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::facility_field178(&facility, domain.field);
          const std::int64_t placeholder = detail::clamp178(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for " +
                   facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", facility_kind window, water balance and "
                   "capacity settled, disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_facility178(&facility);
      } else if (first.entity == "node") {
        Node178& node = facility.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain178& domain :
             detail::node_domains178(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field178(&node, domain.field);
          const std::int64_t placeholder = detail::clamp178(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node178(&node);
      } else {
        Link178& link =
            facility.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain178& domain :
             detail::link_domains178(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field178(&link, domain.field);
          const std::int64_t placeholder = detail::clamp178(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) +
                   " for link " + link.id + " in " +
                   facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", leakage settled, disclosed "
                   "placeholder)";
          *target = placeholder;
        }
        detail::settle_link178(&facility, &link);
      }
      break;
    }
    case DiagnosticKind178::FacilityKindConflict: {
      Facility178& facility = candidate.facilities[first.index];
      const FacilityKindRange178 range =
          facility_kind_range178(facility.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp178(*target, lo, hi);
        if (placeholder == *target) return;
        if (!fixes.empty()) fixes += ", ";
        fixes += std::string(name) + " " +
                 std::to_string(placeholder) + " (was " +
                 std::to_string(*target) + ")";
        *target = placeholder;
      };
      fix("site_area_milli_m2",
          &facility.site_area_milli_m2, range.area_lo,
          range.area_hi);
      fix("pump_power_milli_kw",
          &facility.pump_power_milli_kw, range.pump_power_lo,
          range.pump_power_hi);
      fix("availability_share_milli_permille",
          &facility.availability_share_milli_permille, range.availability_window_lo,
          range.availability_window_hi);
      fix("service_span_milli_km",
          &facility.service_span_milli_km, range.length_lo,
          range.length_hi);
      fix("temperature_milli_c", &facility.temperature_milli_c,
          range.temperature_lo, range.temperature_hi);
      detail::settle_facility178(&facility);
      action = "authored placeholder " + fixes + " for " +
               facility.id + " facility_kind " +
               facility_kind_name178(facility.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind178::DuplicateNodeId: {
      Facility178& facility = candidate.facilities[first.index];
      action = "dropped duplicate node row " +
               facility.nodes[first.sub_index].id + " in " +
               facility.id + " (disclosed placeholder)";
      facility.nodes.erase(facility.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind178::DuplicateLink: {
      Facility178& facility = candidate.facilities[first.index];
      Link178& link = facility.links[first.sub_index];
      if (first.reference == link.id + ":id") {
        action = "dropped duplicate link row " + link.id +
                 " in " + facility.id +
                 " (disclosed placeholder)";
        facility.links.erase(facility.links.begin() +
                               static_cast<std::ptrdiff_t>(
                                   first.sub_index));
      } else {
        // Length is part of the signature; pick the
        // first length whose signature is new in this
        // facility, leakage settled.
        std::set<std::string> signatures;
        for (std::size_t s = 0; s < facility.links.size();
             ++s)
          if (s != first.sub_index)
            signatures.insert(detail::link_signature178(
                facility.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm178; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link178 probe = link;
          if (up <= kMaxLengthMilliKm178) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature178(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature178(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link178(&facility, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", leakage settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind178::TopologyConflict:
    case DiagnosticKind178::LeakageConflict: {
      Facility178& facility = candidate.facilities[first.index];
      if (first.entity == "node") {
        Node178& node = facility.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind178 was = node.kind;
          node.kind = was == NodeKind178::Intake
                          ? NodeKind178::Treatment
                          : NodeKind178::Intake;
          detail::settle_node178(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name178(node.kind)) +
                   " for node " + node.id + " in " + facility.id +
                   " (was " + node_kind_name178(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_flow =
              node.net_water_flow_milli_m3_day;
          detail::settle_node178(&node);
          action = "settled placeholder net-flow/storage_tank/water_class "
                   "for node " +
                   node.id + " in " + facility.id +
                   " (net_water_flow_milli_m3_day " +
                   std::to_string(node.net_water_flow_milli_m3_day) +
                   " was " + std::to_string(was_net_flow) +
                   ", stored_water_milli_m3 " +
                   std::to_string(
                       node.stored_water_milli_m3) +
                   ", tank_capacity_milli_m3 " +
                   std::to_string(
                       node.tank_capacity_milli_m3) +
                   ", disclosed placeholder)";
        }
      } else {
        Link178& link =
            facility.links[first.sub_index];
        detail::settle_link178(&facility, &link);
        action = "authored placeholder kind/pipe_material/"
                 "rating/loss-share/circuit/loss settlement "
                 "for link " +
                 link.id + " in " + facility.id + " (kind " +
                 link_kind_name178(link.kind) +
                 ", pipe_material " +
                 pipe_material_name178(link.pipe_material) +
                 ", leakage_milli_m3_day " +
                 std::to_string(link.leakage_milli_m3_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind178::WaterImbalance: {
      Facility178& facility = candidate.facilities[first.index];
      const std::int64_t was_consumption =
          facility.water_outbound_milli_m3_day;
      detail::rebalance_water_class178(&facility);
      action = "rebalanced placeholder "
               "water_outbound_milli_m3_day to " +
               std::to_string(facility.water_outbound_milli_m3_day) +
               " for " + facility.id + " (was " +
               std::to_string(was_consumption) +
               ", water inbound equals water outbound plus water losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind178::DanglingNode: {
      Facility178& facility = candidate.facilities[first.index];
      Link178& link = facility.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&facility](std::string* meter,
                                      const std::string& other) {
        if (facility.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node178(facility, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // intake (degree one once attached).
          facility.nodes.push_back(make_node178(
              *meter, *meter, NodeKind178::Intake, 0, 0,
              facility.service_span_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link178(&facility, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + facility.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind178::IsolatedNode: {
      Facility178& facility = candidate.facilities[first.index];
      Node178& node = facility.nodes[first.sub_index];
      std::string target =
          detail::anchor_node178(facility, node.id);
      if (target.empty()) {
        for (const Node178* other : distinct_nodes178(facility))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id178(facility,
                                           "heal_meter");
        facility.nodes.push_back(make_node178(
            target, "Heal intake", NodeKind178::Intake, 0,
            0, facility.service_span_milli_km, 1000000, 0));
      }
      const Link178 tie =
          detail::placeholder_connector_link178(facility, node.id,
                                           target);
      facility.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind178::Treatment) {
        node.kind = NodeKind178::Intake;
        detail::settle_node178(&node);
        rekind = ", node rekinded treatment to intake";
      }
      Node178* target_node =
          detail::mutable_node178(&facility, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind178::Intake &&
          node_degree178(facility, target) > 1) {
        target_node->kind = NodeKind178::Treatment;
        detail::settle_node178(target_node);
        rekind += ", target rekinded intake to treatment";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind178::DisconnectedComponent: {
      Facility178& facility = candidate.facilities[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors178(facility);
      const Link178 tie =
          detail::placeholder_connector_link178(facility, anchors[0],
                                           anchors[1]);
      facility.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node178* anchor =
            detail::mutable_node178(&facility, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind178::Intake &&
            node_degree178(facility, anchors[a]) > 1) {
          anchor->kind = NodeKind178::Treatment;
          detail::settle_node178(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded intake to treatment";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind178::CongestionRisk:
    case DiagnosticKind178::TankSaturationRisk:
    case DiagnosticKind178::TemperatureConflict: {
      Facility178& facility = candidate.facilities[first.index];
      Node178& node = facility.nodes[first.sub_index];
      const std::int64_t was_flow_share =
          node.flow_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node178(&node, facility.kind);
      if (node.kind == NodeKind178::StorageTank &&
          node.water_class != WaterClass178::Empty) {
        if (facility.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = facility.temperature_milli_c;
        if (facility.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = facility.temperature_milli_c;
      }
      action =
          std::string("settled placeholder water_class "
                      "definition for node ") +
          node.id + " in " + facility.id +
          " (flow_share_milli_permille " +
          std::to_string(
              node.flow_share_milli_permille) +
          " was " + std::to_string(was_flow_share) +
          ", temp window " +
          std::to_string(node.temp_min_milli_c) + ".." +
          std::to_string(node.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state178(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count178(candidate) >= diagnostics.size())
    return detail::err178(
        "HealNotReducing",
        std::string(diagnostic_kind_name178(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name178(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_water_simulation178() {
  return detail::err178(
      "RuntimeWaterSimulationRefused",
      "authored_only=true:runtime_water_simulation=NOT_DONE");
}
inline std::string claim_drainage_simulation178() {
  return detail::err178(
      "DrainageSimulationRefused",
      "authored_only=true:drainage_simulation=NOT_DONE");
}
inline std::string claim_persistence178() {
  return detail::err178("PersistenceRefused",
                        "serialize178=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window178() {
  return detail::err178("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe178(const State178& state) {
  const Summary178 summary = summary178(state);
  return "Waterworks178 facilities=" +
         std::to_string(summary.facility_count) + " distinct=" +
         std::to_string(summary.distinct_facility_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_water_demand_milli_m3=" +
         std::to_string(
             summary.total_daily_water_demand_milli_m3) +
         " mean_daily_water_demand_milli_m3=" +
         std::to_string(
             summary.mean_daily_water_demand_milli_m3) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " storage_tanks=" +
         std::to_string(summary.storage_tank_count) +
         " mean_treatment_stage_milli=" +
         std::to_string(summary.mean_treatment_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_water_simulation=NOT_DONE "
         "drainage_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe178 {
  bool drawn = false;
  std::string title;
  std::vector<FacilityRow178> facility_rows;
  std::vector<LinkRow178> link_rows;
  std::vector<NodeRow178> node_rows;
  std::vector<Diagnostic178> diagnostics;
  Summary178 summary;
  std::size_t facility_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_water_demand_milli_m3 = 0;
  std::int64_t mean_daily_water_demand_milli_m3 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t consumer_cluster_count = 0;
  std::int64_t mean_treatment_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult178 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t connectivity_bars_shown = 0;
  std::size_t link_strips_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t facility_rows_shown = 0;
  std::size_t link_rows_shown = 0;
  std::size_t node_rows_shown = 0;
};

namespace detail {
inline void apply_edit178(State178* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text178(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_facility_id178(
    const State178& state, const std::string& base) {
  if (state.find_facility(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_facility(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note178(
    const FacilityEvaluation178& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateFacilityId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult178 render_section178(
    State178* state, Probe178* probe = nullptr) {
  SectionResult178 result;
  Probe178 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe178();
  if (state == nullptr) {
    result.error = detail::err178("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Waterworks / supply-drainage facilities (178)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Waterworks / supply-drainage facilities (178)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "encounter157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174/rail175/airport176/basestation177; authored_only, "
      "runtime water supply simulation NOT_DONE, "
      "drainage simulation NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##178"))
    detail::apply_edit178(
        state, load_demo178(state),
        "loaded authored demo (11 facility rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or stored)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##178"))
    detail::apply_edit178(state, clear178(state),
                          "cleared to no facility "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##178")) {
    std::string healed;
    const std::string error = heal_first178(state, &healed);
    detail::apply_edit178(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Groundwater Facility##178")) {
    const std::string id =
        detail::unique_facility_id178(*state, "groundwater");
    Facility178 facility = make_facility178(
        id, id, FacilityKind178::Groundwater, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    facility.nodes.push_back(make_node178(
        "supply_hub_node", "SupplyHub", NodeKind178::SupplyHub,
        -12000000, 0, 10000, 5000000, 4000000));
    facility.nodes.push_back(make_node178(
        "valve_node", "Valve", NodeKind178::Valve,
        0, 0, 10000, 6000000, 0));
    facility.nodes.push_back(make_node178(
        "consumer_cluster", "Consumer cluster", NodeKind178::ConsumerCluster, 10000000, 0,
        10000, 3000000, -2500000));
    facility.nodes.push_back(make_node178(
        "storage_tank_node", "StorageTank", NodeKind178::StorageTank, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    facility.links.push_back(make_link178(
        "inbound_raw", "Inbound raw main", LinkKind178::RawMain,
        PipeMaterial178::Concrete, "supply_hub_node", "valve_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link178(
        "consumer_cluster_feed", "Consumer cluster feed", LinkKind178::Drain,
        PipeMaterial178::Concrete, "valve_node", "consumer_cluster", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link178(
        "storage_tank_tie", "StorageTank connector", LinkKind178::Connector,
        PipeMaterial178::Steel, "valve_node", "storage_tank_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit178(
        state, add_facility178(state, facility),
        "added groundwater facility " + id +
            " (supply_hub/valve/consumer_cluster/storage_storage-tank nodes, "
            "raw_main/drain/connector links)");
  }

  const std::vector<FacilityRow178> facility_rows =
      facility_rows178(*state);
  const std::vector<LinkRow178> link_rows =
      link_rows178(*state);
  const std::vector<NodeRow178> node_rows =
      node_rows178(*state);
  const std::vector<Diagnostic178> diagnostics =
      diagnostics178(*state);
  const Summary178 summary = summary178(*state);
  probe->facility_rows = facility_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->facility_count = summary.facility_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_water_demand_milli_m3 =
      summary.total_daily_water_demand_milli_m3;
  probe->mean_daily_water_demand_milli_m3 =
      summary.mean_daily_water_demand_milli_m3;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->consumer_cluster_count = summary.consumer_cluster_count;
  probe->mean_treatment_stage_milli =
      summary.mean_treatment_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu facility definitions (%zu distinct, known "
      "total daily water demand %lld milli m3, mean "
      "daily water demand %lld, total site area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu storage-tank nodes, mean treatment stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu facility, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.facility_count, summary.distinct_facility_count,
      static_cast<long long>(
          summary.total_daily_water_demand_milli_m3),
      static_cast<long long>(
          summary.mean_daily_water_demand_milli_m3),
      static_cast<long long>(summary.total_site_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_facility_count, summary.node_count,
      summary.storage_tank_count,
      static_cast<long long>(
          summary.mean_treatment_stage_milli),
      summary.link_count, state->capacity,
      summary.diagnostic_count, summary.facility_diag_count,
      summary.node_diag_count, summary.link_diag_count,
      summary.capacity_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Connectivity bars: connectivity permille per
  // authored facility row, demand ratio as a marker.
  // Withheld rows are grey and named, never shown
  // as a value.
  if (!state->facilities.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->facilities.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##waterworks178_connectivity", ImVec2(0.0f, canvas_h),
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
                    "facility (kind, site area, "
                    "pump power)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "connectivity permille (marker: demand "
                    "ratio)");
      const ImU32 facility_kind_colors[8] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 190, 80, 255),
          IM_COL32(120, 200, 120, 255), IM_COL32(90, 180, 170, 255),
          IM_COL32(70, 170, 90, 255),   IM_COL32(170, 120, 220, 255),
          IM_COL32(80, 150, 230, 255),  IM_COL32(220, 220, 150, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility178& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation178 evaluation =
            evaluate_facility178(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, pump_power %lld)",
            facility.id.c_str(),
            facility_kind_name178(facility.kind),
            static_cast<long long>(
                facility.site_area_milli_m2),
            static_cast<long long>(
                facility.pump_power_milli_kw));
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
              static_cast<int>(facility.kind);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * std::min(fraction, 1.0f),
                     bar_max.y),
              facility_kind_colors[color_index]);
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
              detail::withheld_note178(evaluation, duplicate);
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
              std::to_string(evaluation.storage_tank_count) +
              " storage-tank nodes, mean treatment stage " +
              std::to_string(
                  evaluation.mean_treatment_stage_milli);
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
        "facilities are grey and named, no pipe_material runs.");
  }

  // Link strips: one block per distinct link,
  // width by length, coloured by kind. Withheld
  // facilities are grey and named.
  if (!state->facilities.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->facilities.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##waterworks178_links", ImVec2(0.0f, canvas_h), true,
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
                    "facility (nodes, links, components)");
      draw->AddText(ImVec2(node_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "link blocks by kind, width = length");
      const ImU32 kind_colors[6] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 210, 90, 255),
          IM_COL32(90, 180, 230, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility178& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation178 evaluation =
            evaluate_facility178(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu nodes, %zu links, %zu components)",
            facility.id.c_str(), evaluation.node_count,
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
          for (const Link178* link :
               distinct_links178(facility)) {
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
              detail::withheld_note178(evaluation, duplicate);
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
        "(raw_main orange, drain yellow, "
        "connector blue, treated_main grey, "
        "sewer_main purple, overflow red); "
        "withheld facilities are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic178& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!facility_rows.empty() &&
      ImGui::BeginTable("##waterworks178_facilities_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Facility",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Kind",
                            ImGuiTableColumnFlags_WidthFixed,
                            130.0f);
    ImGui::TableSetupColumn("Area / pump power",
                            ImGuiTableColumnFlags_WidthFixed,
                            240.0f);
    ImGui::TableSetupColumn("Daily water demand",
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
    for (const FacilityRow178& row : facility_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.facility_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.kind.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld milli m2, %lld milli kW",
                  static_cast<long long>(
                      row.site_area_milli_m2),
                  static_cast<long long>(
                      row.pump_power_milli_kw));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli m3",
          static_cast<long long>(
              row.daily_water_demand_milli_m3));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text178(row.status);
      ++result.facility_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##waterworks178_links_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Facility",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Link",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Kind / pipe_material",
                            ImGuiTableColumnFlags_WidthFixed,
                            200.0f);
    ImGui::TableSetupColumn("From -> to",
                            ImGuiTableColumnFlags_WidthFixed,
                            260.0f);
    ImGui::TableSetupColumn("Length",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Service / water flow",
                            ImGuiTableColumnFlags_WidthFixed,
                            230.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LinkRow178& row : link_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.facility_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.link_id.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%s / %s", row.kind.c_str(),
                  row.pipe_material.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%s -> %s", row.from_node.c_str(),
                  row.to_node.c_str());
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld milli km",
                  static_cast<long long>(row.length_milli_km));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text(
          "%lld milli km / %lld milli m3/day",
          static_cast<long long>(row.service_radius_milli_km),
          static_cast<long long>(row.water_flow_milli_m3_day));
      ImGui::TableSetColumnIndex(6);
      detail::status_text178(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Storage-rack table: authored water-class definitions
  // (water_class, service stage, flow_share share, congestion /
  // pumping need, temperature window) per water_class
  // node; empty nodes are in the node rows.
  {
    std::size_t water_class_rows = 0;
    for (const NodeRow178& row : node_rows)
      if (row.kind == "storage_tank") ++water_class_rows;
    if (water_class_rows > 0 &&
        ImGui::BeginTable("##waterworks178_storage_tanks_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Facility",
                              ImGuiTableColumnFlags_WidthFixed,
                              190.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("WaterClass",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / flow_share share",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Service / pumping need",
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
      for (const NodeRow178& row : node_rows) {
        if (row.kind != "storage_tank") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.facility_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.water_class.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.treatment_stage_milli),
            static_cast<long long>(
                row.flow_share_milli_permille));
        ImGui::TableSetColumnIndex(4);
        ImGui::Text(
            "%lld milli m3/day, %lld milli h/day",
            static_cast<long long>(
                row.flow_need_milli_m3_day),
            static_cast<long long>(
                row.pumping_need_milli_hours_day));
        ImGui::TableSetColumnIndex(5);
        ImGui::Text(
            "%lld..%lld milli C",
            static_cast<long long>(row.temp_min_milli_c),
            static_cast<long long>(row.temp_max_milli_c));
        ImGui::TableSetColumnIndex(6);
        ImGui::TextUnformatted(row.kind.c_str());
        ImGui::TableSetColumnIndex(7);
        detail::status_text178(row.status);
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
  probe->footer = describe178(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::waterworks178
