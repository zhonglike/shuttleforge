#pragma once

// Shuttleforge editor, 192nd cut B group
// (2026-12-28): editor recycling / waste sorting
// upgrade (recycling facility network definitions, node table with
// authored waste-class definitions, route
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
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section and the firerescue179 fire/rescue section and the hospital180 hospital section and the school181 school section and the police182 police section and the tourism183 tourism section, the retail185 retail section, the food186 food section and the hotel187 hotel section, the office188 office section and the residential189 residential section and the factory190 factory section and the powerplant191 powerplant section), not a new panel: recycling facilities
// carry what the ecology / agriculture
// / fisheries / mining / logistics / port
// sections author, so the recycling facility definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a recycling facility; no node table, no waste-class
// definition, no route link and no
// resource balance exists in the editor):
//   - facility definitions: id / name / kind
//     (sorting_center, recycling_plant, hazardous_treatment_plant,
//     composting_site, e_waste_center, incineration_plant, transfer_station
//     or landfill) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- catchment span in
//     milli km [100, 1000000], floor area
//     in milli m2 [1, 400000000000],
//     operational power in milli kW [0, 300000],
//     daily sorting demand and authored daily service
//     capacity in milli units [0, 2000000000000],
//     resource inbound / resource outbound /
//     resource losses in milli units per day
//     [0, 2000000000000], availability share
//     in milli permille [0, 1000000] and ambient
//     temperature in milli deg C [-10000,
//     60000]. A parameter outside its legal
//     domain is a ParameterOutOfRange
//     diagnostic, never clamped silently; an
//     edit that would author one is refused by
//     name. The facility kind must also agree with
//     the numbers that define it (each kind
//     states a legal floor-area / operational_power
//     / availability-share / catchment-span /
//     temperature window, see
//     facility_kind_range192: an e_waste_center
//     authors catchment span at least 10000 milli km
//     (10 km) and operational power at least
//     30000 milli kW, a hazardous_treatment_plant catchment span at
//     most 35000 milli km (35 km hazardous_treatment_plant
//     window) and at least ten percent availability
//     share, a landfill ambient at most
//     5 deg C (cold-climate landfill window), a sorting_center catchment span at
//     least 110000 milli km (110 km)), else
//     FacilityKindConflict. Authored resource must
//     conserve exactly: resource inbound equals
//     resource outbound plus resource losses, else
//     ResourceImbalance; authored daily sorting
//     demand over the authored daily service
//     capacity is CapacityExceeded;
//   - a node table per facility: node id, name,
//     kind (intake_gate / dispatch_desk / sorting_yard /
//     conveyor_corridor / sorting_line / intake_dock /
//     outbound_bank / waste_bank), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], service_readiness_share
//     in milli permille [100, 1000000], scheduling
//     capacity in milli units/day [0, 1000000000],
//     signed net resource flow in milli units/day
//     [-1000000000, 1000000000] (positive =
//     intake_dock supply or waste_bank release,
//     negative = outbound_bank draw or waste_bank
//     filling), stored waste and storage capacity
//     in milli units [0, 1000000000000], and an
//     authored waste-class definition: waste_class (empty /
//     recyclable / kitchen_waste / hazardous_waste / residual_waste / bulky_waste
//     / e_waste / reserve_waste), sorting stage in
//     milli stages [0, 5000] (1000 queued, 2000
//     sorting, 3000 sorted, 4000 dispatching, 5000
//     cleared), scheduling need in milli
//     units/day [0, 20000], staff need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a waste_bank authors a
//     non-empty waste class (with stage at least 1000
//     and positive service / staff need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. A waste_class
//     node whose service_readiness_share is below twenty
//     milli permille per milli units/day of service
//     need is CongestionRisk; stored waste above
//     900 permille of storage capacity
//     (kitchen_waste waste_class and incineration_plant facilities
//     exempt) is WasteSaturationRisk; an inverted temperature
//     window, or facility ambient temperature
//     outside the waste-class window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a dispatch_desk with degree
//     above one or an intake_gate with degree below
//     two is TopologyConflict. Net resource flow must
//     agree with the node kind (an intake_dock
//     never authors negative net resource flow, a
//     outbound_bank never positive, intake_gate /
//     dispatch_desk / sorting_yard / conveyor_corridor /
//     sorting_line author exactly zero, a
//     waste_bank may fill or release), else
//     TopologyConflict; net resource flow beyond the
//     authored scheduling capacity is
//     CapacityExceeded. Only a waste_bank may
//     author stored waste or storage capacity,
//     stored waste over storage capacity is
//     CapacityExceeded, and a waste_bank flowing
//     with no storage capacity is
//     TopologyConflict;
//   - a route link table per facility:
//     link id, name, kind (intake_route /
//     crew_route / connector / public_route /
//     outbound_route / access_route), channel_class
//     (waste_truck / crew_shuttle / site_van /
//     mobile_access / control_console / remote_monitoring), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], leg count in
//     milli legs [1000, 20000], crew capacity
//     in milli persons [1000, 200000], service radius
//     in milli km [0, 1000000], scheduling-loss share
//     in milli permille [0, 200000], scheduling flow and
//     scheduling capacity in milli units/day
//     [0, 1000000000] and authored scheduling_loss in
//     milli units/day [0, 1000000000]. A from / to
//     naming no node in the facility is
//     DanglingNode; duplicate link ids and
//     duplicate link signatures (same
//     unordered nodes, kind, channel_class and
//     parameters) are named; kind / channel_class /
//     facility-kind contradictions (a crew_route
//     outside a recycling_plant / hazardous_treatment_plant / composting_site
//     / transfer_station facility, a control_console outside
//     an incineration_plant / hazardous_treatment_plant / composting_site facility
//     or a non-control_console channel_class inside an incineration_plant,
//     an e_waste_center link service over 30000 or a
//     landfill link over 10000 milli km, a
//     incineration_plant scheduling-loss share over 40000 milli
//     permille, a fractional leg count, a
//     self-loop, a service radius under the
//     catchment span, a public_route
//     touching no sorting_yard node, an outbound_route
//     touching no conveyor_corridor or sorting_line node)
//     are TopologyConflict; authored scheduling_loss
//     that disagrees with scheduling flow times scheduling-loss
//     share beyond ten percent plus 1000 milli
//     t/day is SchedulingLossConflict; a link resource flow
//     over its authored scheduling capacity is
//     CapacityExceeded; a facility whose touched
//     nodes split into more than one connected
//     component is DisconnectedComponent (one
//     diagnostic per facility);
//   - pure-function facility summary: node and
//     link totals, component count,
//     intake_dock / outbound_bank / waste_bank node
//     counts, total signed net resource flow, total
//     stored waste and storage capacity, occupancy
//     fill in permille, mean sorting stage and
//     mean staff need over waste-bank nodes, total
//     waste scheduling need, total link length,
//     mean service radius, total link resource flow
//     and scheduling capacity, resource balance residual,
//     demand ratio in permille (daily sorting
//     demand over authored daily service
//     capacity), distinct node-kind /
//     link-kind / channel_class counts and a
//     connectivity index in permille (link
//     richness plus node-kind, link-kind and
//     channel_class breadth, capped, divided by the
//     component count), plus a health figure
//     (connectivity minus half the demand ratio,
//     capped), withheld by name under a
//     diagnostic that makes the figure
//     untrustworthy, never guessed. An empty
//     name does not withhold a figure. This is
//     authored-data arithmetic, not a recycling / crew or
//     resource simulation;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / ssegment158 /
//     craft159 / loot160 / buff161 / weather162
//     / vehicle163 / building164 / ecology165 /
//     water166 / road167 / power168 paradigm),
//     16 kinds: duplicate facility id, empty facility
//     name, parameter out of range, facility-kind
//     conflict, duplicate node id, duplicate
//     link, topology conflict, scheduling_loss
//     conflict, resource imbalance, dangling node,
//     isolated node, disconnected component,
//     authored capacity exceeded (facility rows,
//     nodes per facility, links per facility, total
//     length per facility, link resource flow, daily
//     resource demand, node net resource flow,
//     stored waste),
//     congestion risk, waste_saturation and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed link;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize192).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; facility kind and
//     every facility parameter are authored
//     atomically, a node kind, waste-class definition
//     and parameters are authored atomically and
//     a link kind, channel_class, nodes and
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
// Honest limits: runtime sorting simulation
// NOT_DONE (nothing here moves a waste class, advances
// a sorting stage or touches a solver),
// recycling simulation NOT_DONE (no waste resource
// moves over time, no stored waste fill or
// releases, no service_readiness_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize192 is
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

namespace wf::editor::recycling192 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeSortingSimulationDone = false;
inline constexpr bool kRecyclingSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredFacilityOnly = true;
inline constexpr std::size_t kAppPanelCount192 = 68;
inline constexpr std::size_t kI18nEntryCount192 = 114;
inline constexpr std::size_t kCjkMergeCount192 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxFacilitys192 = 256;
inline constexpr std::size_t kMaxNodesPerFacility192 = 1024;
inline constexpr std::size_t kMaxLinksPerFacility192 = 2048;
inline constexpr std::size_t kMaxIdLength192 = 64;
inline constexpr std::size_t kMaxNodeIdLength192 = 48;
inline constexpr std::size_t kMaxNameLength192 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinServiceSpanMilliKm192 = 100;
inline constexpr std::int64_t kMaxServiceSpanMilliKm192 =
    1000000;
inline constexpr std::int64_t kMaxFloorAreaMilliM2192 =
    400000000000LL;
inline constexpr std::int64_t kMaxOperatingPowerMilliKw192 = 300000;
inline constexpr std::int64_t kMaxDailySortingMilliUnits192 =
    2000000000000LL;
inline constexpr std::int64_t kMaxWasteClassMilliUnitsDay192 =
    2000000000000LL;
inline constexpr std::int64_t kMaxAvailabilityShareMilliPermille192 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC192 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC192 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM192 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliUnitsDay192 =
    1000000000;
inline constexpr std::int64_t kMaxNetResourceFlowMilliUnitsDay192 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm192 = 10000000;
inline constexpr std::int64_t kMinLegCountMilli192 = 1000;
inline constexpr std::int64_t kMaxLegCountMilli192 = 20000;
inline constexpr std::int64_t kMinShiftCapacityMilliPersons192 = 1000;
inline constexpr std::int64_t kMaxShiftCapacityMilliPersons192 = 200000;
inline constexpr std::int64_t kMaxServiceRadiusMilliDm192 =
    1000000;
inline constexpr std::int64_t kMaxSchedulingLossShareMilliPermille192 = 200000;
inline constexpr std::int64_t kMaxLinkFlowMilliUnitsDay192 =
    1000000000;
inline constexpr std::int64_t kMaxSchedulingLossMilliUnitsDay192 = 1000000000;
inline constexpr std::int64_t
    kMaxStoredWasteMilliUnits192 = 1000000000000LL;
inline constexpr std::int64_t kMaxEWasteCenterServiceRadiusMilliDm192 = 30000;
inline constexpr std::int64_t kMaxLandfillServiceRadiusMilliDm192 =
    10000;
inline constexpr std::int64_t kMaxIncinerationPlantSchedulingLossShareMilliPermille192 =
    40000;
inline constexpr std::int64_t kMinServiceReadinessShareMilliPermille192 = 100;
inline constexpr std::int64_t kMaxServiceReadinessShareMilliPermille192 =
    1000000;
inline constexpr std::int64_t kMaxSortingStageMilli192 = 5000;
inline constexpr std::int64_t kMaxSchedulingNeedMilliUnitsDay192 = 20000;
inline constexpr std::int64_t kMaxStaffNeedMilliUnitsDay192 = 24000;
// Low-grade threshold: service readiness share (milli
// permille) below this factor times the waste_class
// scheduling need (milli units/day) is CongestionRisk.
inline constexpr std::int64_t kCongestionPerSchedulingNeed192 = 20;
inline constexpr std::int64_t
    kWasteSaturationOccupancyPermille192 = 900;

enum class FacilityKind192 {
  SortingCenter,
  RecyclingPlant,
  HazardousTreatmentPlant,
  CompostingSite,
  EWasteCenter,
  IncinerationPlant,
  TransferStation,
  Landfill,
};

inline const char* facility_kind_name192(FacilityKind192 facility_kind) {
  switch (facility_kind) {
    case FacilityKind192::SortingCenter: return "sorting_center";
    case FacilityKind192::RecyclingPlant: return "recycling_plant";
    case FacilityKind192::HazardousTreatmentPlant: return "hazardous_treatment_plant";
    case FacilityKind192::CompostingSite: return "composting_site";
    case FacilityKind192::EWasteCenter: return "e_waste_center";
    case FacilityKind192::IncinerationPlant: return "incineration_plant";
    case FacilityKind192::TransferStation: return "transfer_station";
    case FacilityKind192::Landfill: return "landfill";
  }
  return "sorting_center";
}

// Window that defines a facility_kind. A facility
// authored outside its window is a
// FacilityKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct FacilityKindRange192 {
  std::int64_t area_lo;
  std::int64_t area_hi;
  std::int64_t operational_power_lo;
  std::int64_t operational_power_hi;
  std::int64_t availability_window_lo;
  std::int64_t availability_window_hi;
  std::int64_t length_lo;
  std::int64_t length_hi;
  std::int64_t temperature_lo;
  std::int64_t temperature_hi;
};

inline FacilityKindRange192 facility_kind_range192(
    FacilityKind192 facility_kind) {
  switch (facility_kind) {
    case FacilityKind192::SortingCenter:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case FacilityKind192::RecyclingPlant:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case FacilityKind192::HazardousTreatmentPlant:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case FacilityKind192::CompostingSite:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case FacilityKind192::EWasteCenter:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case FacilityKind192::IncinerationPlant:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case FacilityKind192::TransferStation:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case FacilityKind192::Landfill:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind192 {
  IntakeGate,
  DispatchDesk,
  SortingYard,
  ConveyorCorridor,
  SortingLine,
  IntakeDock,
  OutboundBank,
  WasteBank,
};

inline const char* node_kind_name192(NodeKind192 kind) {
  switch (kind) {
    case NodeKind192::IntakeGate: return "intake_gate";
    case NodeKind192::DispatchDesk: return "dispatch_desk";
    case NodeKind192::SortingYard:
      return "sorting_yard";
    case NodeKind192::ConveyorCorridor: return "conveyor_corridor";
    case NodeKind192::SortingLine: return "sorting_line";
    case NodeKind192::IntakeDock: return "intake_dock";
    case NodeKind192::OutboundBank: return "outbound_bank";
    case NodeKind192::WasteBank: return "waste_bank";
  }
  return "intake_gate";
}

enum class LinkKind192 {
  IntakeRoute,
  CrewRoute,
  Connector,
  PublicRoute,
  OutboundRoute,
  AccessRoute,
};

inline const char* link_kind_name192(LinkKind192 kind) {
  switch (kind) {
    case LinkKind192::IntakeRoute: return "intake_route";
    case LinkKind192::CrewRoute: return "crew_route";
    case LinkKind192::Connector: return "connector";
    case LinkKind192::PublicRoute:
      return "public_route";
    case LinkKind192::OutboundRoute:
      return "outbound_route";
    case LinkKind192::AccessRoute: return "access_route";
  }
  return "intake_route";
}

enum class ChannelClass192 {
  WasteTruck,
  CrewShuttle,
  SiteVan,
  MobileAccess,
  ControlConsole,
  RemoteMonitoring,
};

inline const char* channel_class_name192(ChannelClass192 channel_class) {
  switch (channel_class) {
    case ChannelClass192::WasteTruck: return "waste_truck";
    case ChannelClass192::CrewShuttle: return "crew_shuttle";
    case ChannelClass192::SiteVan: return "site_van";
    case ChannelClass192::MobileAccess: return "mobile_access";
    case ChannelClass192::ControlConsole: return "control_console";
    case ChannelClass192::RemoteMonitoring: return "remote_monitoring";
  }
  return "waste_truck";
}

enum class WasteClass192 {
  Empty,
  Recyclable,
  KitchenWaste,
  HazardousWaste,
  ResidualWaste,
  BulkyWaste,
  EWaste,
  ReserveWaste,
};

inline const char* waste_class_name192(WasteClass192 waste_class) {
  switch (waste_class) {
    case WasteClass192::Empty: return "empty";
    case WasteClass192::Recyclable: return "recyclable";
    case WasteClass192::KitchenWaste: return "kitchen_waste";
    case WasteClass192::HazardousWaste: return "hazardous_waste";
    case WasteClass192::ResidualWaste: return "residual_waste";
    case WasteClass192::BulkyWaste: return "bulky_waste";
    case WasteClass192::EWaste: return "e_waste";
    case WasteClass192::ReserveWaste: return "reserve_waste";
  }
  return "empty";
}

enum class DiagnosticKind192 {
  DuplicateFacilityId,
  EmptyFacilityName,
  ParameterOutOfRange,
  FacilityKindConflict,
  DuplicateNodeId,
  DuplicateLink,
  TopologyConflict,
  SchedulingLossConflict,
  ResourceImbalance,
  DanglingNode,
  IsolatedNode,
  DisconnectedComponent,
  CapacityExceeded,
  CongestionRisk,
  WasteSaturationRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name192(
    DiagnosticKind192 kind) {
  switch (kind) {
    case DiagnosticKind192::DuplicateFacilityId:
      return "DuplicateFacilityId";
    case DiagnosticKind192::EmptyFacilityName:
      return "EmptyFacilityName";
    case DiagnosticKind192::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind192::FacilityKindConflict:
      return "FacilityKindConflict";
    case DiagnosticKind192::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind192::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind192::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind192::SchedulingLossConflict:
      return "SchedulingLossConflict";
    case DiagnosticKind192::ResourceImbalance:
      return "ResourceImbalance";
    case DiagnosticKind192::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind192::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind192::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind192::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind192::CongestionRisk:
      return "CongestionRisk";
    case DiagnosticKind192::WasteSaturationRisk:
      return "WasteSaturationRisk";
    case DiagnosticKind192::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err192(const char* name,
                          const std::string& detail) {
  return std::string("Recycling192") + name + ":" + detail;
}
inline bool valid_id192(const std::string& id,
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
inline bool blank192(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free192(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp192(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node192 {
  std::string id;
  std::string name;
  NodeKind192 kind = NodeKind192::IntakeGate;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t service_readiness_share_milli_permille = 10000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  // Signed net resource flow: positive intake_dock
  // response or waste_bank release, negative waste_class
  // uptake or waste_bank filling, zero for
  // passive node kinds.
  std::int64_t net_resource_flow_milli_units_day = 0;
  // WasteBank only: stored waste never above
  // waste_bank capacity (CapacityExceeded).
  std::int64_t stored_waste_milli_units = 0;
  std::int64_t storage_capacity_milli_units = 0;
  // Authored waste-class definition. Only a waste_bank
  // authors a non-empty waste class; every other node
  // authors empty with zero stage and needs.
  WasteClass192 waste_class = WasteClass192::Empty;
  std::int64_t sorting_stage_milli = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t staff_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node192& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           service_readiness_share_milli_permille == o.service_readiness_share_milli_permille &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           net_resource_flow_milli_units_day == o.net_resource_flow_milli_units_day &&
           stored_waste_milli_units ==
               o.stored_waste_milli_units &&
           storage_capacity_milli_units ==
               o.storage_capacity_milli_units &&
           waste_class == o.waste_class &&
           sorting_stage_milli == o.sorting_stage_milli &&
           scheduling_need_milli_units_day ==
               o.scheduling_need_milli_units_day &&
           staff_need_milli_units_day ==
               o.staff_need_milli_units_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link192 {
  std::string id;
  std::string name;
  LinkKind192 kind = LinkKind192::IntakeRoute;
  ChannelClass192 channel_class = ChannelClass192::WasteTruck;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t leg_count_milli = 2000;
  std::int64_t shift_capacity_milli_persons = 70000;
  std::int64_t service_radius_milli_km = 35000;
  std::int64_t scheduling_loss_share_milli_permille = 20000;
  std::int64_t scheduling_flow_milli_units_day = 1000000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  std::int64_t scheduling_loss_milli_units_day = 20000;
  bool operator==(const Link192& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           channel_class == o.channel_class && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           leg_count_milli == o.leg_count_milli &&
           shift_capacity_milli_persons == o.shift_capacity_milli_persons &&
           service_radius_milli_km == o.service_radius_milli_km &&
           scheduling_loss_share_milli_permille == o.scheduling_loss_share_milli_permille &&
           scheduling_flow_milli_units_day == o.scheduling_flow_milli_units_day &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           scheduling_loss_milli_units_day == o.scheduling_loss_milli_units_day;
  }
};

struct Facility192 {
  std::string id;
  std::string name;
  FacilityKind192 kind = FacilityKind192::RecyclingPlant;
  std::int64_t catchment_span_milli_km = 10000;
  std::int64_t floor_area_milli_m2 = 5000000;
  std::int64_t operational_power_milli_kw = 50000;
  std::int64_t daily_sorting_demand_milli_units = 60000000;
  // Authored daily capacity, milli units per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_service_capacity_milli_units = 120000000;
  std::int64_t resource_inbound_milli_units_day = 70000000;
  std::int64_t resource_outbound_milli_units_day = 60000000;
  std::int64_t resource_losses_milli_units_day = 10000000;
  std::int64_t availability_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node192> nodes;
  std::vector<Link192> links;
  const Node192* find_node(const std::string& node_id) const {
    for (const Node192& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link192* find_link(
      const std::string& link_id) const {
    for (const Link192& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Facility192& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           catchment_span_milli_km == o.catchment_span_milli_km &&
           floor_area_milli_m2 == o.floor_area_milli_m2 &&
           operational_power_milli_kw == o.operational_power_milli_kw &&
           daily_sorting_demand_milli_units ==
               o.daily_sorting_demand_milli_units &&
           daily_service_capacity_milli_units ==
               o.daily_service_capacity_milli_units &&
           resource_inbound_milli_units_day ==
               o.resource_inbound_milli_units_day &&
           resource_outbound_milli_units_day ==
               o.resource_outbound_milli_units_day &&
           resource_losses_milli_units_day ==
               o.resource_losses_milli_units_day &&
           availability_share_milli_permille ==
               o.availability_share_milli_permille &&
           temperature_milli_c == o.temperature_milli_c &&
           nodes == o.nodes && links == o.links;
  }
};

struct State192 {
  std::size_t capacity = 64;  // authored facility rows
  // Authored node / link bounds per facility.
  std::size_t max_nodes_per_facility = 128;
  std::size_t max_links_per_facility = 256;
  // Authored total-length bound per facility, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_facility = 100000000;
  std::vector<Facility192> facilities;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateFacilityId diagnostic, never used.
  const Facility192* find_facility(const std::string& id) const {
    for (const Facility192& facility : facilities)
      if (facility.id == id) return &facility;
    return nullptr;
  }
  bool operator==(const State192& o) const {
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

inline State192 make_default_state192() { return State192(); }

inline Node192 make_node192(
    const std::string& id, const std::string& name,
    NodeKind192 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t service_readiness_share_milli_permille,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t net_resource_flow_milli_units_day,
    std::int64_t stored_waste_milli_units = 0,
    std::int64_t storage_capacity_milli_units = 0) {
  Node192 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.service_readiness_share_milli_permille = service_readiness_share_milli_permille;
  node.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  node.net_resource_flow_milli_units_day = net_resource_flow_milli_units_day;
  node.stored_waste_milli_units = stored_waste_milli_units;
  node.storage_capacity_milli_units = storage_capacity_milli_units;
  if (kind == NodeKind192::WasteBank) {
    // CompostingSite waste-class definition for a waste class
    // node; set_node192 authors it atomically
    // when a different waste class is wanted.
    node.waste_class = WasteClass192::Recyclable;
    node.sorting_stage_milli = 3000;
    node.scheduling_need_milli_units_day = 5000;
    node.staff_need_milli_units_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link192 make_link192(
    const std::string& id, const std::string& name,
    LinkKind192 kind, ChannelClass192 channel_class,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t leg_count_milli, std::int64_t shift_capacity_milli_persons,
    std::int64_t service_radius_milli_km,
    std::int64_t scheduling_loss_share_milli_permille,
    std::int64_t scheduling_flow_milli_units_day,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t scheduling_loss_milli_units_day) {
  Link192 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.channel_class = channel_class;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.leg_count_milli = leg_count_milli;
  link.shift_capacity_milli_persons = shift_capacity_milli_persons;
  link.service_radius_milli_km = service_radius_milli_km;
  link.scheduling_loss_share_milli_permille = scheduling_loss_share_milli_permille;
  link.scheduling_flow_milli_units_day = scheduling_flow_milli_units_day;
  link.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  link.scheduling_loss_milli_units_day = scheduling_loss_milli_units_day;
  return link;
}

inline Facility192 make_facility192(
    const std::string& id, const std::string& name,
    FacilityKind192 kind, std::int64_t catchment_span_milli_km,
    std::int64_t floor_area_milli_m2,
    std::int64_t operational_power_milli_kw,
    std::int64_t daily_sorting_demand_milli_units,
    std::int64_t daily_service_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Facility192 facility;
  facility.id = id;
  facility.name = name;
  facility.kind = kind;
  facility.catchment_span_milli_km = catchment_span_milli_km;
  facility.floor_area_milli_m2 = floor_area_milli_m2;
  facility.operational_power_milli_kw = operational_power_milli_kw;
  facility.daily_sorting_demand_milli_units =
      daily_sorting_demand_milli_units;
  facility.daily_service_capacity_milli_units =
      daily_service_capacity_milli_units;
  facility.resource_inbound_milli_units_day = resource_inbound_milli_units_day;
  facility.resource_outbound_milli_units_day = resource_outbound_milli_units_day;
  facility.resource_losses_milli_units_day =
      resource_losses_milli_units_day;
  facility.availability_share_milli_permille =
      availability_share_milli_permille;
  facility.temperature_milli_c = temperature_milli_c;
  return facility;
}

// ---- Pure-function data layer ----------------------
// Pure functions of the authored rows. Distinct
// nodes / links are first rows per id;
// duplicate rows never contribute.
inline std::vector<const Node192*> distinct_nodes192(
    const Facility192& facility) {
  std::vector<const Node192*> out;
  std::set<std::string> seen;
  for (const Node192& node : facility.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link192*> distinct_links192(
    const Facility192& facility) {
  std::vector<const Link192*> out;
  std::set<std::string> seen;
  for (const Link192& link : facility.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree192(const Facility192& facility,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node192* node : distinct_nodes192(facility))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link192* link :
       distinct_links192(facility)) {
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
inline std::size_t component_count192(
    const Facility192& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node192* node : distinct_nodes192(facility))
    node_ids.insert(node->id);
  for (const Link192* link :
       distinct_links192(facility)) {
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

inline std::size_t node_kind_count192(const Facility192& facility,
                                      NodeKind192 kind) {
  std::size_t count = 0;
  for (const Node192* node : distinct_nodes192(facility))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count192(
    const Facility192& facility, LinkKind192 kind) {
  std::size_t count = 0;
  for (const Link192* link :
       distinct_links192(facility))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count192(
    const Facility192& facility) {
  std::set<int> seen;
  for (const Node192* node : distinct_nodes192(facility))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count192(
    const Facility192& facility) {
  std::set<int> seen;
  for (const Link192* link :
       distinct_links192(facility))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_channel_class_count192(
    const Facility192& facility) {
  std::set<int> seen;
  for (const Link192* link :
       distinct_links192(facility))
    seen.insert(static_cast<int>(link->channel_class));
  return seen.size();
}

inline std::int64_t total_length192(
    const Facility192& facility) {
  std::int64_t total = 0;
  for (const Link192* link :
       distinct_links192(facility))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_scheduling_flow192(
    const Facility192& facility) {
  std::int64_t total = 0;
  for (const Link192* link :
       distinct_links192(facility))
    total += link->scheduling_flow_milli_units_day;
  return total;
}

inline std::int64_t total_link_scheduling_capacity192(
    const Facility192& facility) {
  std::int64_t total = 0;
  for (const Link192* link :
       distinct_links192(facility))
    total += link->scheduling_capacity_milli_units_day;
  return total;
}

// Mean link service radius, milli km; zero with
// no links.
inline std::int64_t mean_service_radius192(
    const Facility192& facility) {
  const std::size_t count = distinct_links192(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link192* link :
       distinct_links192(facility))
    total += link->service_radius_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_leg_count192(
    const Facility192& facility) {
  const std::size_t count = distinct_links192(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link192* link :
       distinct_links192(facility))
    total += link->leg_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// WasteClass inbound minus resource outbound minus resource losses
// losses,
// milli units per day; zero is exact authored
// resource conservation.
inline std::int64_t resource_residual192(
    const Facility192& facility) {
  return facility.resource_inbound_milli_units_day -
         facility.resource_outbound_milli_units_day -
         facility.resource_losses_milli_units_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille192(
    const Facility192& facility) {
  if (facility.daily_service_capacity_milli_units <= 0) return 0;
  return facility.daily_sorting_demand_milli_units * 1000 /
         facility.daily_service_capacity_milli_units;
}

// Authored scheduling_loss at the authored intake_gate and scheduling_loss
// share, milli units/day: scheduling_flow_milli_units_day *
// scheduling_loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored scheduling_loss is returned so no
// scheduling_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_scheduling_loss192(const Link192& link) {
  if (link.scheduling_flow_milli_units_day < 0 ||
      link.scheduling_flow_milli_units_day > kMaxLinkFlowMilliUnitsDay192 ||
      link.scheduling_loss_share_milli_permille < 0 ||
      link.scheduling_loss_share_milli_permille >
          kMaxSchedulingLossShareMilliPermille192)
    return link.scheduling_loss_milli_units_day;
  return link.scheduling_flow_milli_units_day *
         link.scheduling_loss_share_milli_permille / 1000000;
}

// Connectivity index in permille: link
// richness (20 per distinct link) plus
// node-kind breadth (60 per distinct node kind)
// plus link-kind breadth (60 per distinct
// link kind) plus channel_class breadth (40 per
// distinct channel_class), capped at 1000, divided by
// the connected-component count (a split facility
// is less connected). Authored arithmetic only,
// not a measured facility index.
inline std::int64_t connectivity_permille192(
    const Facility192& facility) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links192(facility).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count192(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count192(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_channel_class_count192(facility)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count192(facility);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille192(
    const Facility192& facility) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille192(facility) / 2);
  const std::int64_t score =
      connectivity_permille192(facility) - penalty;
  return score < 0 ? 0 : score;
}

// Mean sorting stage over distinct waste-bank nodes,
// milli stages; zero with no waste-bank node.
inline std::int64_t mean_sorting_stage192(
    const Facility192& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node192* node : distinct_nodes192(facility))
    if (node->kind == NodeKind192::WasteBank) {
      total += node->sorting_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock scheduling need over distinct
// waste-bank nodes, milli units/day.
inline std::int64_t total_scheduling_need192(
    const Facility192& facility) {
  std::int64_t total = 0;
  for (const Node192* node : distinct_nodes192(facility))
    if (node->kind == NodeKind192::WasteBank)
      total += node->scheduling_need_milli_units_day;
  return total;
}

// Mean staff need over distinct waste-bank nodes,
// milli units/day; zero with no waste-bank node.
inline std::int64_t mean_staff_need192(
    const Facility192& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node192* node : distinct_nodes192(facility))
    if (node->kind == NodeKind192::WasteBank) {
      total += node->staff_need_milli_units_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state192(const State192& state) {
  if (!state.authored_only)
    return detail::err192("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxFacilitys192)
    return detail::err192(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_facility < 1 ||
      state.max_nodes_per_facility > kMaxNodesPerFacility192)
    return detail::err192(
        "MaxNodesInvalid",
        "max_nodes_per_facility=" +
            std::to_string(state.max_nodes_per_facility));
  if (state.max_links_per_facility < 1 ||
      state.max_links_per_facility >
          kMaxLinksPerFacility192)
    return detail::err192(
        "MaxLinksInvalid",
        "max_links_per_facility=" +
            std::to_string(state.max_links_per_facility));
  if (state.max_total_length_per_facility < 1 ||
      state.max_total_length_per_facility > 4000000000000LL)
    return detail::err192(
        "MaxTotalLengthInvalid",
        "max_total_length_per_facility=" +
            std::to_string(state.max_total_length_per_facility));
  if (state.facilities.size() > kMaxFacilitys192)
    return detail::err192(
        "FacilityCountOverCap",
        "count=" + std::to_string(state.facilities.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Facility192& facility : state.facilities) {
    if (!detail::valid_id192(facility.id, kMaxIdLength192))
      return detail::err192("FacilityIdInvalid",
                            "id=" + facility.id);
    if (facility.name.size() > kMaxNameLength192 ||
        !detail::control_free192(facility.name))
      return detail::err192("FacilityNameInvalid",
                            "id=" + facility.id);
    if (!wide(facility.catchment_span_milli_km) ||
        !wide(facility.floor_area_milli_m2) ||
        !wide(facility.operational_power_milli_kw) ||
        !wide(facility.daily_sorting_demand_milli_units) ||
        !wide(facility.daily_service_capacity_milli_units) ||
        !wide(facility.resource_inbound_milli_units_day) ||
        !wide(facility.resource_outbound_milli_units_day) ||
        !wide(facility.resource_losses_milli_units_day) ||
        !wide(facility.availability_share_milli_permille) ||
        !wide(facility.temperature_milli_c))
      return detail::err192("FacilityParameterInvalid",
                            "id=" + facility.id);
    if (facility.nodes.size() > kMaxNodesPerFacility192)
      return detail::err192(
          "NodeCountOverCap",
          "id=" + facility.id +
              ":count=" + std::to_string(facility.nodes.size()));
    for (const Node192& node : facility.nodes) {
      if (!detail::valid_id192(node.id, kMaxNodeIdLength192))
        return detail::err192(
            "NodeIdInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength192 ||
          !detail::control_free192(node.name))
        return detail::err192(
            "NodeNameInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.service_readiness_share_milli_permille) ||
          !wide(node.scheduling_capacity_milli_units_day) ||
          !wide(node.net_resource_flow_milli_units_day) ||
          !wide(node.stored_waste_milli_units) ||
          !wide(node.storage_capacity_milli_units) ||
          !wide(node.sorting_stage_milli) ||
          !wide(node.scheduling_need_milli_units_day) ||
          !wide(node.staff_need_milli_units_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err192(
            "NodeParameterInvalid",
            "facility=" + facility.id + ":node=" + node.id);
    }
    if (facility.links.size() > kMaxLinksPerFacility192)
      return detail::err192(
          "LinkCountOverCap",
          "id=" + facility.id + ":count=" +
              std::to_string(facility.links.size()));
    for (const Link192& link : facility.links) {
      if (!detail::valid_id192(link.id, kMaxNodeIdLength192))
        return detail::err192(
            "LinkIdInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength192 ||
          !detail::control_free192(link.name))
        return detail::err192(
            "LinkNameInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (!detail::valid_id192(link.from_node,
                               kMaxNodeIdLength192) ||
          !detail::valid_id192(link.to_node,
                               kMaxNodeIdLength192))
        return detail::err192(
            "LinkNodeInvalid",
            "facility=" + facility.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.leg_count_milli) ||
          !wide(link.shift_capacity_milli_persons) ||
          !wide(link.service_radius_milli_km) ||
          !wide(link.scheduling_loss_share_milli_permille) ||
          !wide(link.scheduling_flow_milli_units_day) ||
          !wide(link.scheduling_capacity_milli_units_day) ||
          !wide(link.scheduling_loss_milli_units_day))
        return detail::err192(
            "LinkParameterInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic192 {
  DiagnosticKind192 kind =
      DiagnosticKind192::ParameterOutOfRange;
  std::string entity;     // facility / node / link / facilities
  std::string subject;    // facility id (or facilities)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // facility row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic192 make_diagnostic192(
    DiagnosticKind192 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic192 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err192(diagnostic_kind_name192(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain192 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain192> facility_domains192(
    const Facility192& facility) {
  std::vector<ParamDomain192> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain192 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("catchment_span_milli_km", facility.catchment_span_milli_km,
      kMinServiceSpanMilliKm192, kMaxServiceSpanMilliKm192);
  add("floor_area_milli_m2", facility.floor_area_milli_m2,
      1, kMaxFloorAreaMilliM2192);
  add("operational_power_milli_kw", facility.operational_power_milli_kw,
      0, kMaxOperatingPowerMilliKw192);
  add("daily_sorting_demand_milli_units",
      facility.daily_sorting_demand_milli_units, 0,
      kMaxDailySortingMilliUnits192);
  add("daily_service_capacity_milli_units",
      facility.daily_service_capacity_milli_units, 0,
      kMaxDailySortingMilliUnits192);
  add("resource_inbound_milli_units_day",
      facility.resource_inbound_milli_units_day, 0,
      kMaxWasteClassMilliUnitsDay192);
  add("resource_outbound_milli_units_day",
      facility.resource_outbound_milli_units_day, 0, kMaxWasteClassMilliUnitsDay192);
  add("resource_losses_milli_units_day",
      facility.resource_losses_milli_units_day, 0,
      kMaxWasteClassMilliUnitsDay192);
  add("availability_share_milli_permille",
      facility.availability_share_milli_permille, 0,
      kMaxAvailabilityShareMilliPermille192);
  add("temperature_milli_c", facility.temperature_milli_c,
      kMinTemperatureMilliC192, kMaxTemperatureMilliC192);
  return domains;
}
inline std::vector<ParamDomain192> node_domains192(
    const Node192& node) {
  std::vector<ParamDomain192> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain192 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM192,
      kMaxCoordinateMilliM192);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM192,
      kMaxCoordinateMilliM192);
  add("service_readiness_share_milli_permille",
      node.service_readiness_share_milli_permille,
      kMinServiceReadinessShareMilliPermille192,
      kMaxServiceReadinessShareMilliPermille192);
  add("scheduling_capacity_milli_units_day", node.scheduling_capacity_milli_units_day,
      0, kMaxNodeLineCapacityMilliUnitsDay192);
  add("net_resource_flow_milli_units_day", node.net_resource_flow_milli_units_day,
      -kMaxNetResourceFlowMilliUnitsDay192, kMaxNetResourceFlowMilliUnitsDay192);
  add("stored_waste_milli_units", node.stored_waste_milli_units,
      0, kMaxStoredWasteMilliUnits192);
  add("storage_capacity_milli_units",
      node.storage_capacity_milli_units, 0,
      kMaxStoredWasteMilliUnits192);
  add("sorting_stage_milli", node.sorting_stage_milli, 0,
      kMaxSortingStageMilli192);
  add("scheduling_need_milli_units_day",
      node.scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay192);
  add("staff_need_milli_units_day",
      node.staff_need_milli_units_day, 0,
      kMaxStaffNeedMilliUnitsDay192);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC192, kMaxTemperatureMilliC192);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC192, kMaxTemperatureMilliC192);
  return domains;
}
inline std::vector<ParamDomain192> link_domains192(
    const Link192& link) {
  std::vector<ParamDomain192> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain192 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm192);
  add("leg_count_milli", link.leg_count_milli,
      kMinLegCountMilli192, kMaxLegCountMilli192);
  add("shift_capacity_milli_persons", link.shift_capacity_milli_persons, kMinShiftCapacityMilliPersons192,
      kMaxShiftCapacityMilliPersons192);
  add("service_radius_milli_km", link.service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm192);
  add("scheduling_loss_share_milli_permille",
      link.scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille192);
  add("scheduling_flow_milli_units_day", link.scheduling_flow_milli_units_day, 0,
      kMaxLinkFlowMilliUnitsDay192);
  add("scheduling_capacity_milli_units_day",
      link.scheduling_capacity_milli_units_day, 0,
      kMaxLinkFlowMilliUnitsDay192);
  add("scheduling_loss_milli_units_day", link.scheduling_loss_milli_units_day, 0,
      kMaxSchedulingLossMilliUnitsDay192);
  return domains;
}
// First facility_kind rule the facility breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string facility_kind_conflict192(
    const Facility192& facility, std::string* field) {
  const FacilityKindRange192 range =
      facility_kind_range192(facility.kind);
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
  std::string conflict = check("floor_area_milli_m2",
                               facility.floor_area_milli_m2,
                               range.area_lo, range.area_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("operational_power_milli_kw",
                   facility.operational_power_milli_kw, range.operational_power_lo,
                   range.operational_power_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("availability_share_milli_permille",
                   facility.availability_share_milli_permille,
                   range.availability_window_lo, range.availability_window_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("catchment_span_milli_km",
                   facility.catchment_span_milli_km,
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
inline std::string link_conflict192(
    const Facility192& facility, const Link192& link,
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
  if (link.kind == LinkKind192::CrewRoute &&
      facility.kind != FacilityKind192::RecyclingPlant &&
      facility.kind != FacilityKind192::HazardousTreatmentPlant &&
      facility.kind != FacilityKind192::CompostingSite &&
      facility.kind != FacilityKind192::TransferStation)
    return conflict(
        "kind",
        std::string("kind=crew_route:facility_kind=") +
            facility_kind_name192(facility.kind) +
            ":expected=recycling_plant_or_hazardous_treatment_plant_or_"
            "composting_site_or_transfer_station");
  if (link.channel_class == ChannelClass192::ControlConsole &&
      facility.kind != FacilityKind192::IncinerationPlant &&
      facility.kind != FacilityKind192::HazardousTreatmentPlant &&
      facility.kind != FacilityKind192::CompostingSite)
    return conflict(
        "channel_class",
        std::string("channel_class=control_console:facility_kind=") +
            facility_kind_name192(facility.kind) +
            ":expected=incineration_plant_or_hazardous_treatment_plant_or_"
            "composting_site");
  if (facility.kind == FacilityKind192::IncinerationPlant &&
      link.channel_class != ChannelClass192::ControlConsole)
    return conflict(
        "channel_class",
        std::string("channel_class=") +
            channel_class_name192(link.channel_class) +
            ":facility_kind=incineration_plant:expected=control_console");
  if (facility.kind == FacilityKind192::EWasteCenter &&
      link.service_radius_milli_km >
          kMaxEWasteCenterServiceRadiusMilliDm192)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=e_waste_center:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxEWasteCenterServiceRadiusMilliDm192));
  if (facility.kind == FacilityKind192::Landfill &&
      link.service_radius_milli_km >
          kMaxLandfillServiceRadiusMilliDm192)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=landfill:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxLandfillServiceRadiusMilliDm192));
  if (facility.kind == FacilityKind192::IncinerationPlant &&
      link.scheduling_loss_share_milli_permille >
          kMaxIncinerationPlantSchedulingLossShareMilliPermille192)
    return conflict(
        "scheduling_loss_share_milli_permille",
        "facility_kind=incineration_plant:scheduling_loss_share_milli_permille=" +
            std::to_string(link.scheduling_loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxIncinerationPlantSchedulingLossShareMilliPermille192));
  if (link.service_radius_milli_km >= 0 &&
      link.service_radius_milli_km <
          facility.catchment_span_milli_km &&
      facility.catchment_span_milli_km >=
          kMinServiceSpanMilliKm192 &&
      facility.catchment_span_milli_km <=
          kMaxServiceSpanMilliKm192)
    return conflict(
        "service_radius_milli_km",
        "service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":catchment_span_milli_km=" +
            std::to_string(facility.catchment_span_milli_km) +
            ":expected=rating_at_least_nominal");
  if (link.leg_count_milli % 1000 != 0)
    return conflict(
        "leg_count_milli",
        "leg_count_milli=" +
            std::to_string(link.leg_count_milli) +
            ":expected=whole_segments");
  const Node192* from = facility.find_node(link.from_node);
  const Node192* to = facility.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind192::PublicRoute &&
        from->kind != NodeKind192::SortingYard &&
        to->kind != NodeKind192::SortingYard)
      return conflict(
          "kind",
          "kind=public_route:from_kind=" +
              std::string(node_kind_name192(from->kind)) +
              ":to_kind=" + node_kind_name192(to->kind) +
              ":expected=sorting_yard_node_at_an_end");
    if (link.kind == LinkKind192::OutboundRoute &&
        from->kind != NodeKind192::ConveyorCorridor &&
        from->kind != NodeKind192::SortingLine &&
        to->kind != NodeKind192::ConveyorCorridor &&
        to->kind != NodeKind192::SortingLine)
      return conflict(
          "kind",
          "kind=outbound_route:from_kind=" +
              std::string(node_kind_name192(from->kind)) +
              ":to_kind=" + node_kind_name192(to->kind) +
              ":expected=conveyor_corridor_or_sorting_line_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored scheduling_loss disagrees with intake_gate times
// scheduling-loss share; empty when it agrees within ten
// percent plus 1000 milli units/day.
inline std::string scheduling_loss_conflict192(
    const Link192& link, std::string* field) {
  const std::int64_t expected =
      expected_scheduling_loss192(link);
  const std::int64_t tolerance =
      1000 + (expected > 0 ? expected / 10 : 0);
  const std::int64_t delta =
      link.scheduling_loss_milli_units_day > expected
          ? link.scheduling_loss_milli_units_day - expected
          : expected - link.scheduling_loss_milli_units_day;
  if (delta <= tolerance) {
    field->clear();
    return "";
  }
  *field = "scheduling_loss_milli_units_day";
  return "scheduling_loss_milli_units_day=" +
         std::to_string(link.scheduling_loss_milli_units_day) +
         ":load_times_scheduling_loss_share=" +
         std::to_string(expected) +
         ":tolerance=" + std::to_string(tolerance);
}
inline std::string link_signature192(
    const Link192& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name192(link.kind) + "|" +
         channel_class_name192(link.channel_class) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.leg_count_milli) + "|" +
         std::to_string(link.shift_capacity_milli_persons) + "|" +
         std::to_string(link.service_radius_milli_km) + "|" +
         std::to_string(link.scheduling_loss_share_milli_permille) + "|" +
         std::to_string(link.scheduling_flow_milli_units_day) + "|" +
         std::to_string(link.scheduling_capacity_milli_units_day) + "|" +
         std::to_string(link.scheduling_loss_milli_units_day);
}
}  // namespace detail

inline std::vector<Diagnostic192> diagnostics192(
    const State192& state) {
  std::vector<Diagnostic192> out;
  if (state.facilities.size() > state.capacity) {
    out.push_back(detail::make_diagnostic192(
        DiagnosticKind192::CapacityExceeded, "facilities",
        "facilities", "capacity", state.facilities.size(), 0,
        "facilities=" + std::to_string(state.facilities.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility192& facility = state.facilities[i];
    if (!seen_facilities.insert(facility.id).second) {
      out.push_back(detail::make_diagnostic192(
          DiagnosticKind192::DuplicateFacilityId, "facility",
          facility.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank192(facility.name)) {
      out.push_back(detail::make_diagnostic192(
          DiagnosticKind192::EmptyFacilityName, "facility",
          facility.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain192& domain :
         detail::facility_domains192(facility)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic192(
          DiagnosticKind192::ParameterOutOfRange, "facility",
          facility.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::facility_kind_conflict192(facility, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic192(
          DiagnosticKind192::FacilityKindConflict, "facility",
          facility.id, conflict_field, i, 0,
          std::string("facility_kind=") +
              facility_kind_name192(facility.kind) + ":" +
              conflict));
    }
    if (resource_residual192(facility) != 0) {
      out.push_back(detail::make_diagnostic192(
          DiagnosticKind192::ResourceImbalance, "facility",
          facility.id, "resource_inbound_milli_units_day", i, 0,
          "resource_inbound_milli_units_day=" +
              std::to_string(facility.resource_inbound_milli_units_day) +
              ":resource_outbound_milli_units_day=" +
              std::to_string(facility.resource_outbound_milli_units_day) +
              ":resource_losses_milli_units_day=" +
              std::to_string(
                  facility.resource_losses_milli_units_day) +
              ":residual=" +
              std::to_string(resource_residual192(facility)) +
              ":expected=waste_equals_resource_outbound_plus_losses"));
    }
    if (facility.daily_sorting_demand_milli_units >
        facility.daily_service_capacity_milli_units) {
      out.push_back(detail::make_diagnostic192(
          DiagnosticKind192::CapacityExceeded, "facility",
          facility.id, "daily_service_capacity_milli_units", i, 0,
          "daily_sorting_demand_milli_units=" +
              std::to_string(
                  facility.daily_sorting_demand_milli_units) +
              ":daily_service_capacity_milli_units=" +
              std::to_string(
                  facility.daily_service_capacity_milli_units)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node192& node : facility.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node192& node = facility.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::DuplicateNodeId, "node",
            facility.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain192& domain :
           detail::node_domains192(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::ParameterOutOfRange, "node",
            facility.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree192(facility, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::IsolatedNode, "node", facility.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name192(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind192::DispatchDesk &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=dispatch_desk:degree=" +
                std::to_string(degree) +
                ":expected=dispatch_desk_degree_one"));
      } else if (node.kind == NodeKind192::IntakeGate &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=intake_gate:degree=" +
                std::to_string(degree) +
                ":expected=scheduling_degree_at_least_two"));
      }
      // Net resource flow sign must agree with the node kind:
      // intake_dock >= 0, outbound_bank <= 0, passive
      // exactly 0, waste_bank either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind192::IntakeDock &&
          node.kind != NodeKind192::OutboundBank &&
          node.kind != NodeKind192::WasteBank;
      if ((node.kind == NodeKind192::IntakeDock &&
           node.net_resource_flow_milli_units_day < 0) ||
          (node.kind == NodeKind192::OutboundBank &&
           node.net_resource_flow_milli_units_day > 0) ||
          (passive && node.net_resource_flow_milli_units_day != 0)) {
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::TopologyConflict, "node",
            facility.id, node.id + ":net_resource_flow_milli_units_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name192(node.kind) +
                ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":expected=net_flow_sign_matches_kind"));
      }
      if (node.net_resource_flow_milli_units_day >
              node.scheduling_capacity_milli_units_day ||
          node.net_resource_flow_milli_units_day <
              -node.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::CapacityExceeded, "node",
            facility.id, node.id + ":scheduling_capacity_milli_units_day",
            i, s,
            "node=" + node.id + ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":scheduling_capacity_milli_units_day=" +
                std::to_string(node.scheduling_capacity_milli_units_day)));
      }
      if (node.kind != NodeKind192::WasteBank &&
          (node.stored_waste_milli_units != 0 ||
           node.storage_capacity_milli_units != 0)) {
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::TopologyConflict, "node",
            facility.id, node.id + ":stored_waste_milli_units",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name192(node.kind) +
                ":stored_waste_milli_units=" +
                std::to_string(node.stored_waste_milli_units) +
                ":storage_capacity_milli_units=" +
                std::to_string(
                    node.storage_capacity_milli_units) +
                ":expected=waste_bank_node_only"));
      }
      if (node.kind == NodeKind192::WasteBank &&
          node.net_resource_flow_milli_units_day != 0 &&
          node.storage_capacity_milli_units == 0) {
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::TopologyConflict, "node",
            facility.id, node.id + ":storage_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":kind=waste_bank:net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":storage_capacity_milli_units=0"
                ":expected=storage_capacity_for_net_flow"));
      }
      if (node.stored_waste_milli_units >
          node.storage_capacity_milli_units) {
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::CapacityExceeded, "node",
            facility.id, node.id + ":storage_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":stored_waste_milli_units=" +
                std::to_string(node.stored_waste_milli_units) +
                ":storage_capacity_milli_units=" +
                std::to_string(
                    node.storage_capacity_milli_units)));
      }
      // WasteClass definition agreement, congestion,
      // waste_saturation and temperature window.
      const bool waste_bank =
          node.kind == NodeKind192::WasteBank;
      if ((waste_bank && node.waste_class == WasteClass192::Empty) ||
          (!waste_bank && node.waste_class != WasteClass192::Empty) ||
          (waste_bank &&
           (node.sorting_stage_milli < 1000 ||
            node.scheduling_need_milli_units_day <= 0 ||
            node.staff_need_milli_units_day <= 0)) ||
          (!waste_bank &&
           (node.sorting_stage_milli != 0 ||
            node.scheduling_need_milli_units_day != 0 ||
            node.staff_need_milli_units_day != 0))) {
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::TopologyConflict, "node",
            facility.id, node.id + ":waste_class", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name192(node.kind) +
                ":waste_class=" + waste_class_name192(node.waste_class) +
                ":sorting_stage_milli=" +
                std::to_string(node.sorting_stage_milli) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":staff_need_milli_units_day=" +
                std::to_string(
                    node.staff_need_milli_units_day) +
                ":expected=waste_class_definition_matches_kind"));
      }
      if (waste_bank && node.waste_class != WasteClass192::Empty &&
          node.scheduling_need_milli_units_day > 0 &&
          node.service_readiness_share_milli_permille <
              node.scheduling_need_milli_units_day *
                  kCongestionPerSchedulingNeed192) {
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::CongestionRisk, "node", facility.id,
            node.id + ":service_readiness_share_milli_permille", i, s,
            "node=" + node.id +
                ":waste_class=" + waste_class_name192(node.waste_class) +
                ":service_readiness_share_milli_permille=" +
                std::to_string(
                    node.service_readiness_share_milli_permille) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":expected=service_readiness_share_at_least_twenty_per_"
                "scheduling_need"));
      }
      // WasteSaturation: stored waste above 900 permille
      // of storage capacity; kitchen_waste waste_class and
      // incineration_plant facilities are exempt.
      if (waste_bank && node.waste_class != WasteClass192::Empty &&
          node.waste_class != WasteClass192::KitchenWaste &&
          facility.kind != FacilityKind192::IncinerationPlant &&
          node.storage_capacity_milli_units > 0 &&
          node.stored_waste_milli_units * 1000 >
              kWasteSaturationOccupancyPermille192 *
                  node.storage_capacity_milli_units) {
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::WasteSaturationRisk, "node", facility.id,
            node.id + ":stored_waste_milli_units", i, s,
            "node=" + node.id +
                ":waste_class=" + waste_class_name192(node.waste_class) +
                ":stored_waste_milli_units=" +
                std::to_string(node.stored_waste_milli_units) +
                ":storage_capacity_milli_units=" +
                std::to_string(
                    node.storage_capacity_milli_units) +
                ":expected=stored_at_most_900_permille_of_"
                "storage_capacity_or_kitchen_waste_or_"
                "incineration_plant_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (waste_bank && node.waste_class != WasteClass192::Empty &&
           (facility.temperature_milli_c <
                node.temp_min_milli_c ||
            facility.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::TemperatureConflict, "node",
            facility.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":waste_class=" + waste_class_name192(node.waste_class) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":facility_temperature_milli_c=" +
                std::to_string(facility.temperature_milli_c) +
                ":expected=ambient_inside_waste_class_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link192& link = facility.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::DuplicateLink, "link",
            facility.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature192(link))
               .second) {
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::DuplicateLink, "link",
            facility.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain192& domain :
           detail::link_domains192(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::ParameterOutOfRange, "link",
            facility.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict192(facility, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::TopologyConflict, "link",
            facility.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::scheduling_loss_conflict192(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::SchedulingLossConflict, "link",
            facility.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.scheduling_flow_milli_units_day >
          link.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::CapacityExceeded, "link",
            facility.id,
            link.id + ":scheduling_capacity_milli_units_day", i, s,
            "link=" + link.id +
                ":scheduling_flow_milli_units_day=" +
                std::to_string(link.scheduling_flow_milli_units_day) +
                ":scheduling_capacity_milli_units_day=" +
                std::to_string(
                    link.scheduling_capacity_milli_units_day)));
      }
      const bool from_missing =
          node_ids.find(link.from_node) == node_ids.end();
      const bool to_missing =
          node_ids.find(link.to_node) == node_ids.end();
      if (from_missing || to_missing) {
        out.push_back(detail::make_diagnostic192(
            DiagnosticKind192::DanglingNode, "link",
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
    const std::size_t components = component_count192(facility);
    if (components > 1) {
      out.push_back(detail::make_diagnostic192(
          DiagnosticKind192::DisconnectedComponent, "facility",
          facility.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (facility.nodes.size() > state.max_nodes_per_facility) {
      out.push_back(detail::make_diagnostic192(
          DiagnosticKind192::CapacityExceeded, "facility",
          facility.id, "nodes", i, facility.nodes.size(),
          "nodes=" + std::to_string(facility.nodes.size()) +
              ":max_nodes_per_facility=" +
              std::to_string(state.max_nodes_per_facility)));
    }
    if (facility.links.size() >
        state.max_links_per_facility) {
      out.push_back(detail::make_diagnostic192(
          DiagnosticKind192::CapacityExceeded, "facility",
          facility.id, "links", i, facility.links.size(),
          "links=" +
              std::to_string(facility.links.size()) +
              ":max_links_per_facility=" +
              std::to_string(state.max_links_per_facility)));
    }
    const std::int64_t total = total_length192(facility);
    if (total > state.max_total_length_per_facility) {
      out.push_back(detail::make_diagnostic192(
          DiagnosticKind192::CapacityExceeded, "facility",
          facility.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_facility=" +
              std::to_string(state.max_total_length_per_facility)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count192(const State192& state) {
  return diagnostics192(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, facility_kind conflict, intake_gate imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason192(
    const State192& state, const std::string& facility_id) {
  std::size_t rows = 0;
  for (const Facility192& row : state.facilities)
    if (row.id == facility_id) ++rows;
  if (rows > 1) return "DuplicateFacilityId";
  for (const Diagnostic192& diagnostic :
       diagnostics192(state)) {
    if (diagnostic.subject != facility_id) continue;
    if (diagnostic.kind == DiagnosticKind192::EmptyFacilityName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind192::DuplicateFacilityId)
      continue;
    return diagnostic_kind_name192(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct FacilityEvaluation192 {
  std::string facility_id;
  bool known = false;
  bool withheld = true;
  FacilityKind192 kind = FacilityKind192::RecyclingPlant;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t scheduling_count = 0;
  std::size_t intake_dock_count = 0;
  std::size_t outbound_bank_count = 0;
  std::size_t waste_bank_count = 0;
  std::int64_t total_net_resource_flow_milli_units_day = 0;
  std::int64_t total_stored_waste_milli_units = 0;
  std::int64_t total_storage_capacity_milli_units = 0;
  std::int64_t case_fill_permille = 0;
  std::int64_t mean_sorting_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::int64_t mean_staff_need_milli_units_day = 0;
  std::size_t distinct_node_kind_count = 0;
  std::size_t distinct_link_kind_count = 0;
  std::size_t distinct_channel_class_count = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_link_scheduling_flow_milli_units_day = 0;
  std::int64_t total_link_scheduling_capacity_milli_units_day = 0;
  std::int64_t mean_service_radius_milli_km = 0;
  std::int64_t mean_leg_count_milli = 0;
  std::int64_t resource_residual_milli_units_day = 0;
  std::int64_t demand_ratio_permille = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t health_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline FacilityEvaluation192 evaluate_facility192(
    const State192& state, const std::string& facility_id) {
  FacilityEvaluation192 evaluation;
  evaluation.facility_id = facility_id;
  const Facility192* facility = state.find_facility(facility_id);
  if (facility == nullptr) {
    evaluation.status = detail::err192(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=UnknownFacility");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = facility->kind;
  evaluation.node_count = distinct_nodes192(*facility).size();
  evaluation.link_count =
      distinct_links192(*facility).size();
  evaluation.component_count = component_count192(*facility);
  evaluation.scheduling_count =
      node_kind_count192(*facility, NodeKind192::IntakeGate);
  evaluation.intake_dock_count =
      node_kind_count192(*facility, NodeKind192::IntakeDock);
  evaluation.outbound_bank_count =
      node_kind_count192(*facility, NodeKind192::OutboundBank);
  evaluation.waste_bank_count =
      node_kind_count192(*facility, NodeKind192::WasteBank);
  for (const Node192* node : distinct_nodes192(*facility)) {
    evaluation.total_net_resource_flow_milli_units_day +=
        node->net_resource_flow_milli_units_day;
    evaluation.total_stored_waste_milli_units +=
        node->stored_waste_milli_units;
    evaluation.total_storage_capacity_milli_units +=
        node->storage_capacity_milli_units;
  }
  if (evaluation.total_storage_capacity_milli_units > 0)
    evaluation.case_fill_permille =
        evaluation.total_stored_waste_milli_units * 1000 /
        evaluation.total_storage_capacity_milli_units;
  evaluation.mean_sorting_stage_milli =
      mean_sorting_stage192(*facility);
  evaluation.total_scheduling_need_milli_units_day =
      total_scheduling_need192(*facility);
  evaluation.mean_staff_need_milli_units_day =
      mean_staff_need192(*facility);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count192(*facility);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count192(*facility);
  evaluation.distinct_channel_class_count =
      distinct_channel_class_count192(*facility);
  evaluation.total_length_milli_km = total_length192(*facility);
  evaluation.total_link_scheduling_flow_milli_units_day =
      total_link_scheduling_flow192(*facility);
  evaluation.total_link_scheduling_capacity_milli_units_day =
      total_link_scheduling_capacity192(*facility);
  evaluation.mean_service_radius_milli_km =
      mean_service_radius192(*facility);
  evaluation.mean_leg_count_milli =
      mean_leg_count192(*facility);
  evaluation.resource_residual_milli_units_day =
      resource_residual192(*facility);
  evaluation.demand_ratio_permille =
      demand_ratio_permille192(*facility);
  evaluation.connectivity_permille =
      connectivity_permille192(*facility);
  evaluation.health_permille = health_permille192(*facility);
  const std::string reason =
      detail::withheld_reason192(state, facility_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err192(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct FacilityRow192 {
  std::string facility_id;
  std::string name;
  std::string kind;
  std::int64_t floor_area_milli_m2 = 0;
  std::int64_t operational_power_milli_kw = 0;
  std::int64_t daily_sorting_demand_milli_units = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t outbound_bank_count = 0;
  std::int64_t mean_sorting_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<FacilityRow192> facility_rows192(
    const State192& state) {
  const std::vector<Diagnostic192> diagnostics =
      diagnostics192(state);
  std::vector<FacilityRow192> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility192& facility = state.facilities[i];
    FacilityRow192 row;
    row.facility_id = facility.id;
    row.name = facility.name;
    row.kind = facility_kind_name192(facility.kind);
    row.floor_area_milli_m2 = facility.floor_area_milli_m2;
    row.operational_power_milli_kw = facility.operational_power_milli_kw;
    row.daily_sorting_demand_milli_units =
        facility.daily_sorting_demand_milli_units;
    row.node_count = distinct_nodes192(facility).size();
    row.link_count = distinct_links192(facility).size();
    row.outbound_bank_count =
        node_kind_count192(facility, NodeKind192::OutboundBank);
    row.mean_sorting_stage_milli =
        mean_sorting_stage192(facility);
    row.connectivity_permille =
        connectivity_permille192(facility);
    row.demand_ratio_permille =
        demand_ratio_permille192(facility);
    row.status = "ok";
    for (const Diagnostic192& diagnostic : diagnostics) {
      if (diagnostic.subject == facility.id &&
          diagnostic.index == i &&
          diagnostic.entity != "facilities") {
        row.status = diagnostic_kind_name192(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(facility.id).second && row.status == "ok")
      row.status = "DuplicateFacilityId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow192 {
  std::string facility_id;
  std::string link_id;
  std::string kind;
  std::string channel_class;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 0;
  std::int64_t service_radius_milli_km = 0;
  std::int64_t scheduling_flow_milli_units_day = 0;
  std::string status;
};

inline std::vector<LinkRow192> link_rows192(
    const State192& state) {
  const std::vector<Diagnostic192> diagnostics =
      diagnostics192(state);
  std::vector<LinkRow192> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility192& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link192& link = facility.links[s];
      LinkRow192 row;
      row.facility_id = facility.id;
      row.link_id = link.id;
      row.kind = link_kind_name192(link.kind);
      row.channel_class = channel_class_name192(link.channel_class);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.service_radius_milli_km = link.service_radius_milli_km;
      row.scheduling_flow_milli_units_day = link.scheduling_flow_milli_units_day;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic192& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name192(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow192 {
  std::string facility_id;
  std::string node_id;
  std::string kind;
  std::string waste_class;
  std::int64_t sorting_stage_milli = 0;
  std::int64_t service_readiness_share_milli_permille = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t staff_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow192> node_rows192(
    const State192& state) {
  const std::vector<Diagnostic192> diagnostics =
      diagnostics192(state);
  std::vector<NodeRow192> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility192& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node192& node = facility.nodes[s];
      NodeRow192 row;
      row.facility_id = facility.id;
      row.node_id = node.id;
      row.kind = node_kind_name192(node.kind);
      row.waste_class = waste_class_name192(node.waste_class);
      row.sorting_stage_milli = node.sorting_stage_milli;
      row.service_readiness_share_milli_permille =
          node.service_readiness_share_milli_permille;
      row.scheduling_need_milli_units_day =
          node.scheduling_need_milli_units_day;
      row.staff_need_milli_units_day =
          node.staff_need_milli_units_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic192& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name192(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary192 {
  std::size_t facility_count = 0;
  std::size_t distinct_facility_count = 0;
  std::size_t node_count = 0;     // distinct facilities/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct facilities (a
  // withheld facility still contributes its authored
  // numbers here, as in road167; the per-facility
  // evaluation is what withholds).
  std::int64_t total_daily_sorting_demand_milli_units = 0;
  std::int64_t mean_daily_sorting_demand_milli_units = 0;
  std::int64_t total_floor_area_milli_m2 = 0;
  std::int64_t mean_floor_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_resource_outbound_milli_units_day = 0;
  std::int64_t total_resource_inbound_milli_units_day = 0;
  std::int64_t total_resource_losses_milli_units_day = 0;
  std::int64_t total_stored_waste_milli_units = 0;
  std::int64_t total_storage_capacity_milli_units = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t outbound_bank_count = 0;
  std::size_t waste_bank_count = 0;
  std::int64_t mean_sorting_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::size_t withheld_facility_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t facility_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary192 summary192(const State192& state) {
  Summary192 summary;
  summary.facility_count = state.facilities.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t sorting_stage_sum = 0;
  std::set<std::string> seen;
  for (const Facility192& facility : state.facilities) {
    if (!seen.insert(facility.id).second) continue;
    ++summary.distinct_facility_count;
    summary.node_count += distinct_nodes192(facility).size();
    summary.link_count +=
        distinct_links192(facility).size();
    summary.total_daily_sorting_demand_milli_units +=
        facility.daily_sorting_demand_milli_units;
    summary.total_floor_area_milli_m2 +=
        facility.floor_area_milli_m2;
    summary.total_length_milli_km += total_length192(facility);
    summary.total_resource_outbound_milli_units_day +=
        facility.resource_outbound_milli_units_day;
    summary.total_resource_inbound_milli_units_day +=
        facility.resource_inbound_milli_units_day;
    summary.total_resource_losses_milli_units_day +=
        facility.resource_losses_milli_units_day;
    for (const Node192* node : distinct_nodes192(facility)) {
      summary.total_stored_waste_milli_units +=
          node->stored_waste_milli_units;
      summary.total_storage_capacity_milli_units +=
          node->storage_capacity_milli_units;
    }
    temperature_sum += facility.temperature_milli_c;
    connectivity_sum += connectivity_permille192(facility);
    summary.outbound_bank_count +=
        node_kind_count192(facility, NodeKind192::OutboundBank);
    summary.waste_bank_count +=
        node_kind_count192(facility, NodeKind192::WasteBank);
    summary.total_scheduling_need_milli_units_day +=
        total_scheduling_need192(facility);
    for (const Node192* node : distinct_nodes192(facility))
      if (node->kind == NodeKind192::WasteBank)
        sorting_stage_sum += node->sorting_stage_milli;
    if (evaluate_facility192(state, facility.id).withheld)
      ++summary.withheld_facility_count;
  }
  if (summary.distinct_facility_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_facility_count);
    summary.mean_daily_sorting_demand_milli_units =
        summary.total_daily_sorting_demand_milli_units / distinct;
    summary.mean_floor_area_milli_m2 =
        summary.total_floor_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.waste_bank_count > 0)
    summary.mean_sorting_stage_milli =
        sorting_stage_sum /
        static_cast<std::int64_t>(summary.waste_bank_count);
  const std::vector<Diagnostic192> diagnostics =
      diagnostics192(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic192& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind192::CapacityExceeded)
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
// on its intake_route link (ParameterOutOfRange);
// windowless_hazardous_treatment_plant authors a availability
// share under the hazardous_treatment_plant window
// (FacilityKindConflict); imbalanced_recycling_plant
// authors resource inbound above resource outbound
// plus resource losses (ResourceImbalance);
// dangling_recycling_plant authors a access_route link
// into a node that does not
// exist (DanglingNode); disconnected_recycling_plant
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_sorting_center row stands last
// (DuplicateFacilityId). north_sorting_center,
// coastal_recycling_plant, harbor_hazardous_treatment_plant,
// river_composting_site and incineration_site are clean.
// Known total daily sorting demand 380000000
// milli units, mean daily sorting demand 38000000,
// total floor area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct facilities; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the availability share
// into the hazardous_treatment_plant window, rebalances
// resource outbound to resource inbound minus resource losses
// losses, repoints the dangling access_route at
// the intake_dock node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten facilities, 60 nodes, 51 links,
// total length 219001 milli km, total
// resource outbound 390000000 milli units per day,
// mean connectivity 856 permille.
inline State192 make_demo_state192() {
  State192 state;
  state.capacity = 64;
  state.max_nodes_per_facility = 128;
  state.max_links_per_facility = 256;
  state.max_total_length_per_facility = 100000000;

  // Standard six-node / five-link facility:
  // intake_dock, sorting_line, sorting_yard,
  // outbound_bank, waste_bank (recyclable waste_class,
  // sorted sorting stage),
  // waste_bank and dispatch_desk nodes; intake_route,
  // public_route, crew_route (intake_route outside
  // crew_route facility kinds), connector and
  // access_route links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, FacilityKind192 kind,
                           std::int64_t catchment_span,
                           std::int64_t area,
                           std::int64_t operational_power,
                           std::int64_t demand,
                           std::int64_t capacity,
                           std::int64_t inbound,
                           std::int64_t resource_outbound,
                           std::int64_t resource_losses,
                           std::int64_t availability_window,
                           std::int64_t temperature) {
    Facility192 facility = make_facility192(
        id, id, kind, catchment_span, area, operational_power, demand,
        capacity, inbound, resource_outbound, resource_losses, availability_window,
        temperature);
    const bool crew_route_ok =
        kind == FacilityKind192::RecyclingPlant ||
        kind == FacilityKind192::HazardousTreatmentPlant ||
        kind == FacilityKind192::CompostingSite ||
        kind == FacilityKind192::TransferStation;
    const bool incineration_plant = kind == FacilityKind192::IncinerationPlant;
    const std::int64_t share = incineration_plant ? 10000 : 20000;
    const std::int64_t scheduling_loss = 1000000 * share / 1000000;
    const ChannelClass192 main_channel_class =
        incineration_plant ? ChannelClass192::ControlConsole
             : (kind == FacilityKind192::SortingCenter
                    ? ChannelClass192::SiteVan
                    : ChannelClass192::WasteTruck);
    const ChannelClass192 connector_channel_class =
        incineration_plant ? ChannelClass192::ControlConsole : ChannelClass192::SiteVan;
    facility.nodes.push_back(make_node192(
        "intake_dock_node", "IntakeDock", NodeKind192::IntakeDock,
        -12000000, 0, catchment_span, 5000000, 4000000));
    facility.nodes.push_back(make_node192(
        "sorting_line_node", "SortingLine", NodeKind192::SortingLine,
        -4000000, 0, catchment_span, 6000000, 0));
    facility.nodes.push_back(make_node192(
        "sorting_yard_node", "SortingYard",
        NodeKind192::SortingYard, 0, 0, catchment_span, 4000000, 0));
    facility.nodes.push_back(make_node192(
        "outbound_bank", "OutboundBank", NodeKind192::OutboundBank, 6000000, 0,
        catchment_span, 3000000, -2500000));
    facility.nodes.push_back(make_node192(
        "waste_bank_node", "WasteBank", NodeKind192::WasteBank,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    facility.nodes.push_back(make_node192(
        "dispatch_desk_node", "DispatchDesk", NodeKind192::DispatchDesk, 10000000,
        0, catchment_span, 1000000, 0));
    facility.links.push_back(make_link192(
        "inbound_waste", "Inbound waste route", LinkKind192::IntakeRoute,
        main_channel_class, "intake_dock_node", "sorting_line_node", 12000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link192(
        "public_route", "Access link",
        LinkKind192::PublicRoute,
        incineration_plant ? ChannelClass192::ControlConsole : ChannelClass192::CrewShuttle,
        "sorting_line_node", "sorting_yard_node", 2000, 2000, 70000, catchment_span,
        share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link192(
        "outbound_bank_feed", "OutboundBank feed",
        crew_route_ok ? LinkKind192::CrewRoute : LinkKind192::IntakeRoute,
        main_channel_class, "sorting_yard_node", "outbound_bank", 5000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link192(
        "waste_bank_tie", "WasteBank connector", LinkKind192::Connector,
        connector_channel_class, "sorting_line_node", "waste_bank_node", 3000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link192(
        "dispatch_desk_access_route", "DispatchDesk access_route link", LinkKind192::AccessRoute,
        incineration_plant ? ChannelClass192::ControlConsole
             : (kind == FacilityKind192::SortingCenter
                    ? ChannelClass192::MobileAccess
                    : ChannelClass192::WasteTruck),
        "outbound_bank", "dispatch_desk_node", 1000, 2000, 70000, catchment_span,
        share, 1000000, 2000000, scheduling_loss));
    return facility;
  };

  Facility192 north = standard(
      "north_sorting_center", FacilityKind192::SortingCenter, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Facility192 city = standard(
      "coastal_recycling_plant", FacilityKind192::RecyclingPlant, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Facility192 harbor = standard(
      "harbor_hazardous_treatment_plant", FacilityKind192::HazardousTreatmentPlant, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Facility192 river = standard(
      "river_composting_site", FacilityKind192::CompostingSite, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Facility192 incineration_site = standard(
      "incineration_site", FacilityKind192::IncinerationPlant, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Facility192 broken = standard(
      "broken_main", FacilityKind192::RecyclingPlant, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Facility192 windowless = standard(
      "windowless_hazardous_treatment_plant", FacilityKind192::HazardousTreatmentPlant, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Facility192 imbalanced = standard(
      "imbalanced_recycling_plant", FacilityKind192::RecyclingPlant,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Facility192 dangling = standard(
      "dangling_recycling_plant", FacilityKind192::RecyclingPlant,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link192(
      "ghost_access_route", "Ghost access_route link", LinkKind192::AccessRoute,
      ChannelClass192::WasteTruck, "sorting_line_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Facility192 split = standard(
      "disconnected_recycling_plant", FacilityKind192::RecyclingPlant,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: intake_dock/sorting_line/sorting_yard and
  // outbound_bank/waste_bank/dispatch_desk (the
  // dangling facility carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "outbound_bank";
  split.links[2].to_node = "waste_bank_node";
  split.links[3].from_node = "waste_bank_node";
  split.links[3].to_node = "dispatch_desk_node";

  state.facilities.push_back(north);
  state.facilities.push_back(city);
  state.facilities.push_back(harbor);
  state.facilities.push_back(river);
  state.facilities.push_back(incineration_site);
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
inline bool safe_byte192(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text192(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte192(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text192(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte192(static_cast<unsigned char>(c)))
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
    if (safe_byte192(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines192(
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
inline std::vector<std::string> split_fields192(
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
inline bool field_value192(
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
inline bool parse_u64_192(const std::string& text,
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
inline bool parse_i64_192(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_192(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag192(const std::string& text, bool* out) {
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
inline std::string malformed192(const std::string& where) {
  return err192("Malformed", where);
}
inline bool facility_kind_from192(const std::string& name,
                             FacilityKind192* out) {
  const FacilityKind192 all[] = {
      FacilityKind192::SortingCenter,   FacilityKind192::RecyclingPlant,
      FacilityKind192::HazardousTreatmentPlant, FacilityKind192::CompostingSite,
      FacilityKind192::EWasteCenter,     FacilityKind192::IncinerationPlant,
      FacilityKind192::TransferStation,    FacilityKind192::Landfill};
  for (FacilityKind192 value : all)
    if (name == facility_kind_name192(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from192(const std::string& name,
                              NodeKind192* out) {
  const NodeKind192 all[] = {
      NodeKind192::IntakeGate,    NodeKind192::DispatchDesk,
      NodeKind192::SortingYard,      NodeKind192::ConveyorCorridor,
      NodeKind192::SortingLine, NodeKind192::IntakeDock,
      NodeKind192::OutboundBank,      NodeKind192::WasteBank};
  for (NodeKind192 value : all)
    if (name == node_kind_name192(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from192(const std::string& name,
                                 LinkKind192* out) {
  const LinkKind192 all[] = {
      LinkKind192::IntakeRoute, LinkKind192::CrewRoute,
      LinkKind192::Connector, LinkKind192::PublicRoute,
      LinkKind192::OutboundRoute,   LinkKind192::AccessRoute};
  for (LinkKind192 value : all)
    if (name == link_kind_name192(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool channel_class_from192(const std::string& name,
                            ChannelClass192* out) {
  const ChannelClass192 all[] = {
      ChannelClass192::WasteTruck, ChannelClass192::CrewShuttle,
      ChannelClass192::SiteVan,  ChannelClass192::MobileAccess,
      ChannelClass192::ControlConsole,    ChannelClass192::RemoteMonitoring};
  for (ChannelClass192 value : all)
    if (name == channel_class_name192(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool waste_class_from192(const std::string& name,
                         WasteClass192* out) {
  const WasteClass192 all[] = {
      WasteClass192::Empty,   WasteClass192::Recyclable,
      WasteClass192::KitchenWaste,     WasteClass192::HazardousWaste,
      WasteClass192::ResidualWaste,  WasteClass192::BulkyWaste,
      WasteClass192::EWaste, WasteClass192::ReserveWaste};
  for (WasteClass192 value : all)
    if (name == waste_class_name192(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link192(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed192(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_192(link.substr(prefix.size()), &parsed)) {
    *error = malformed192(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed192(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize192(const State192& state) {
  std::string out = "weftforge-recycling192 1\n";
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
  for (const Facility192& facility : state.facilities) {
    out += "facility id=" + facility.id;
    out += " name=" + detail::encode_text192(facility.name);
    out += " facility_kind=";
    out += facility_kind_name192(facility.kind);
    out += " catchment_span_milli_km=" +
           std::to_string(facility.catchment_span_milli_km);
    out += " floor_area_milli_m2=" +
           std::to_string(facility.floor_area_milli_m2);
    out += " operational_power_milli_kw=" +
           std::to_string(facility.operational_power_milli_kw);
    out += " daily_sorting_demand_milli_units=" +
           std::to_string(facility.daily_sorting_demand_milli_units);
    out += " daily_service_capacity_milli_units=" +
           std::to_string(
               facility.daily_service_capacity_milli_units);
    out += " resource_inbound_milli_units_day=" +
           std::to_string(facility.resource_inbound_milli_units_day);
    out += " resource_outbound_milli_units_day=" +
           std::to_string(facility.resource_outbound_milli_units_day);
    out += " resource_losses_milli_units_day=" +
           std::to_string(facility.resource_losses_milli_units_day);
    out += " availability_share_milli_permille=" +
           std::to_string(facility.availability_share_milli_permille);
    out += " temperature_milli_c=" +
           std::to_string(facility.temperature_milli_c);
    out += " nodes=" + std::to_string(facility.nodes.size());
    out += " links=" +
           std::to_string(facility.links.size());
    out += "\n";
    for (const Node192& node : facility.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text192(node.name);
      out += " kind=";
      out += node_kind_name192(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " service_readiness_share_milli_permille=" +
             std::to_string(node.service_readiness_share_milli_permille);
      out += " scheduling_capacity_milli_units_day=" +
             std::to_string(node.scheduling_capacity_milli_units_day);
      out += " net_resource_flow_milli_units_day=" +
             std::to_string(node.net_resource_flow_milli_units_day);
      out += " stored_waste_milli_units=" +
             std::to_string(node.stored_waste_milli_units);
      out += " storage_capacity_milli_units=" +
             std::to_string(node.storage_capacity_milli_units);
      out += " waste_class=";
      out += waste_class_name192(node.waste_class);
      out += " sorting_stage_milli=" +
             std::to_string(node.sorting_stage_milli);
      out += " scheduling_need_milli_units_day=" +
             std::to_string(node.scheduling_need_milli_units_day);
      out += " staff_need_milli_units_day=" +
             std::to_string(
                 node.staff_need_milli_units_day);
      out += " temp_min_milli_c=" +
             std::to_string(node.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(node.temp_max_milli_c);
      out += "\n";
    }
    for (const Link192& link : facility.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text192(link.name);
      out += " kind=";
      out += link_kind_name192(link.kind);
      out += " channel_class=";
      out += channel_class_name192(link.channel_class);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " leg_count_milli=" +
             std::to_string(link.leg_count_milli);
      out += " shift_capacity_milli_persons=" +
             std::to_string(link.shift_capacity_milli_persons);
      out += " service_radius_milli_km=" +
             std::to_string(link.service_radius_milli_km);
      out += " scheduling_loss_share_milli_permille=" +
             std::to_string(link.scheduling_loss_share_milli_permille);
      out += " scheduling_flow_milli_units_day=" +
             std::to_string(link.scheduling_flow_milli_units_day);
      out += " scheduling_capacity_milli_units_day=" +
             std::to_string(link.scheduling_capacity_milli_units_day);
      out += " scheduling_loss_milli_units_day=" +
             std::to_string(link.scheduling_loss_milli_units_day);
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
inline std::string deserialize192(const std::string& text,
                                  State192* target) {
  if (target == nullptr)
    return detail::err192("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines192(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-recycling192 1")
    return detail::malformed192("header");
  State192 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields192(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value192(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value192(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value192(fields, 3,
                                "max_nodes_per_facility",
                                &max_nodes) ||
        !detail::field_value192(fields, 4,
                                "max_links_per_facility",
                                &max_links) ||
        !detail::field_value192(
            fields, 5, "max_total_length_per_facility",
            &max_length))
      return detail::malformed192("settings");
    bool authored_only = false;
    if (!detail::parse_flag192(authored, &authored_only))
      return detail::malformed192("settings_authored_only");
    if (!authored_only)
      return detail::err192("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_192(capacity, &parsed) ||
        parsed > kMaxFacilitys192)
      return detail::malformed192("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_192(max_nodes, &parsed) ||
        parsed > kMaxNodesPerFacility192)
      return detail::malformed192("settings_max_nodes");
    candidate.max_nodes_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_192(max_links, &parsed) ||
        parsed > kMaxLinksPerFacility192)
      return detail::malformed192("settings_max_links");
    candidate.max_links_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_192(
            max_length, &candidate.max_total_length_per_facility))
      return detail::malformed192("settings_max_length");
  }
  std::size_t facility_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link192(next(), "facilities",
                                     kMaxFacilitys192,
                                     &facility_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < facility_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields192(next());
    if (fields.size() != 16 || fields[0] != "facility")
      return detail::malformed192("facility_shape");
    Facility192 facility;
    std::string value;
    if (!detail::field_value192(fields, 1, "id", &facility.id))
      return detail::malformed192("facility_id_field");
    if (!detail::field_value192(fields, 2, "name", &value) ||
        !detail::decode_text192(value, &facility.name))
      return detail::malformed192("facility_name_escape");
    if (!detail::field_value192(fields, 3, "facility_kind",
                                &value) ||
        !detail::facility_kind_from192(value, &facility.kind))
      return detail::malformed192("facility_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value192(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_192(value, out);
    };
    if (!number(4, "catchment_span_milli_km",
                &facility.catchment_span_milli_km))
      return detail::malformed192("facility_catchment_span");
    if (!number(5, "floor_area_milli_m2",
                &facility.floor_area_milli_m2))
      return detail::malformed192("facility_floor_area");
    if (!number(6, "operational_power_milli_kw",
                &facility.operational_power_milli_kw))
      return detail::malformed192("facility_annual_operational_power");
    if (!number(7, "daily_sorting_demand_milli_units",
                &facility.daily_sorting_demand_milli_units))
      return detail::malformed192("facility_daily_sorting_demand");
    if (!number(8, "daily_service_capacity_milli_units",
                &facility.daily_service_capacity_milli_units))
      return detail::malformed192("facility_daily_service_capacity");
    if (!number(9, "resource_inbound_milli_units_day",
                &facility.resource_inbound_milli_units_day))
      return detail::malformed192("facility_resource_inbound");
    if (!number(10, "resource_outbound_milli_units_day",
                &facility.resource_outbound_milli_units_day))
      return detail::malformed192("facility_resource_outbound");
    if (!number(11, "resource_losses_milli_units_day",
                &facility.resource_losses_milli_units_day))
      return detail::malformed192("facility_resource_losses");
    if (!number(12, "availability_share_milli_permille",
                &facility.availability_share_milli_permille))
      return detail::malformed192("facility_availability_share");
    if (!number(13, "temperature_milli_c",
                &facility.temperature_milli_c))
      return detail::malformed192("facility_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value192(fields, 14, "nodes", &value) ||
        !detail::parse_u64_192(value, &node_count) ||
        node_count > kMaxNodesPerFacility192)
      return detail::malformed192("facility_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value192(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_192(value, &link_count) ||
        link_count > kMaxLinksPerFacility192)
      return detail::malformed192("facility_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields192(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed192("node_shape");
      Node192 node;
      if (!detail::field_value192(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed192("node_id_field");
      if (!detail::field_value192(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text192(value, &node.name))
        return detail::malformed192("node_name_escape");
      if (!detail::field_value192(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from192(value, &node.kind))
        return detail::malformed192("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value192(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_192(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed192("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed192("node_y");
      if (!node_number(6, "service_readiness_share_milli_permille",
                       &node.service_readiness_share_milli_permille))
        return detail::malformed192("node_service_readiness_share");
      if (!node_number(7, "scheduling_capacity_milli_units_day",
                       &node.scheduling_capacity_milli_units_day))
        return detail::malformed192("node_scheduling_capacity");
      if (!node_number(8, "net_resource_flow_milli_units_day",
                       &node.net_resource_flow_milli_units_day))
        return detail::malformed192("node_net_flow");
      if (!node_number(9, "stored_waste_milli_units",
                       &node.stored_waste_milli_units))
        return detail::malformed192("node_stored_waste");
      if (!node_number(10, "storage_capacity_milli_units",
                       &node.storage_capacity_milli_units))
        return detail::malformed192("node_storage_capacity");
      if (!detail::field_value192(node_fields, 11, "waste_class",
                                  &value) ||
          !detail::waste_class_from192(value, &node.waste_class))
        return detail::malformed192("node_waste_class");
      if (!node_number(12, "sorting_stage_milli",
                       &node.sorting_stage_milli))
        return detail::malformed192("node_sorting_stage");
      if (!node_number(13, "scheduling_need_milli_units_day",
                       &node.scheduling_need_milli_units_day))
        return detail::malformed192("node_scheduling_need");
      if (!node_number(14, "staff_need_milli_units_day",
                       &node.staff_need_milli_units_day))
        return detail::malformed192("node_staff_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed192("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed192("node_temp_max");
      facility.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields192(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed192("link_shape");
      Link192 link;
      if (!detail::field_value192(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed192("link_id_field");
      if (!detail::field_value192(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text192(value, &link.name))
        return detail::malformed192("link_name_escape");
      if (!detail::field_value192(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from192(value, &link.kind))
        return detail::malformed192("link_kind");
      if (!detail::field_value192(link_fields, 4, "channel_class",
                                  &value) ||
          !detail::channel_class_from192(value, &link.channel_class))
        return detail::malformed192("link_channel_class");
      if (!detail::field_value192(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed192("link_from_node_field");
      if (!detail::field_value192(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed192("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value192(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_192(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed192("link_length");
      if (!link_number(8, "leg_count_milli",
                          &link.leg_count_milli))
        return detail::malformed192("link_leg_count");
      if (!link_number(9, "shift_capacity_milli_persons",
                          &link.shift_capacity_milli_persons))
        return detail::malformed192("link_section");
      if (!link_number(10, "service_radius_milli_km",
                          &link.service_radius_milli_km))
        return detail::malformed192("link_pressure_rating");
      if (!link_number(11, "scheduling_loss_share_milli_permille",
                          &link.scheduling_loss_share_milli_permille))
        return detail::malformed192("link_scheduling_loss_share");
      if (!link_number(12, "scheduling_flow_milli_units_day",
                          &link.scheduling_flow_milli_units_day))
        return detail::malformed192("link_flow");
      if (!link_number(13, "scheduling_capacity_milli_units_day",
                          &link.scheduling_capacity_milli_units_day))
        return detail::malformed192("link_scheduling_capacity");
      if (!link_number(14, "scheduling_loss_milli_units_day",
                          &link.scheduling_loss_milli_units_day))
        return detail::malformed192("link_scheduling_loss");
      facility.links.push_back(link);
    }
    candidate.facilities.push_back(facility);
  }
  if (next() != "end") return detail::malformed192("missing_end");
  if (at != links.size()) return detail::malformed192("trailing");
  const std::string error = validate_state192(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity192(
    const Diagnostic192& diagnostic) {
  return std::string(diagnostic_kind_name192(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit192(State192* state,
                             State192 candidate) {
  const std::string error = validate_state192(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic192& diagnostic : diagnostics192(*state))
    ++before[diagnostic_identity192(diagnostic)];
  for (const Diagnostic192& diagnostic :
       diagnostics192(candidate)) {
    const std::string identity =
        diagnostic_identity192(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err192("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Facility192* mutable_facility192(State192* state,
                                      const std::string& id) {
  for (Facility192& facility : state->facilities)
    if (facility.id == id) return &facility;
  return nullptr;
}
inline Node192* mutable_node192(Facility192* facility,
                                const std::string& node_id) {
  for (Node192& node : facility->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link192* mutable_link192(
    Facility192* facility, const std::string& link_id) {
  for (Link192& link : facility->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string facility_unknown192(const std::string& id) {
  return err192("FacilityUnknown", "facility=" + id);
}
inline std::string node_unknown192(const std::string& id,
                                   const std::string& node_id) {
  return err192("NodeUnknown",
                "facility=" + id + ":node=" + node_id);
}
inline std::string link_unknown192(
    const std::string& id, const std::string& link_id) {
  return err192("LinkUnknown",
                "facility=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_facility192(State192* state,
                                  const Facility192& facility) {
  if (state == nullptr)
    return detail::err192("NullTarget", "add_facility");
  State192 candidate = *state;
  candidate.facilities.push_back(facility);
  return detail::commit192(state, std::move(candidate));
}

inline std::string remove_facility192(State192* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err192("NullTarget", "remove_facility");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown192(id);
  State192 candidate = *state;
  candidate.facilities.erase(
      std::remove_if(candidate.facilities.begin(),
                     candidate.facilities.end(),
                     [&id](const Facility192& facility) {
                       return facility.id == id;
                     }),
      candidate.facilities.end());
  return detail::commit192(state, std::move(candidate));
}

inline std::string rename_facility_id192(
    State192* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err192("NullTarget", "rename_facility_id");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown192(id);
  State192 candidate = *state;
  detail::mutable_facility192(&candidate, id)->id = new_id;
  return detail::commit192(state, std::move(candidate));
}

inline std::string set_facility_name192(State192* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err192("NullTarget", "set_facility_name");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown192(id);
  State192 candidate = *state;
  detail::mutable_facility192(&candidate, id)->name = name;
  return detail::commit192(state, std::move(candidate));
}

// Facility kind and every facility parameter atomically,
// so no intermediate FacilityKindConflict or
// ResourceImbalance is created.
inline std::string set_facility_params192(
    State192* state, const std::string& id, FacilityKind192 kind,
    std::int64_t catchment_span_milli_km,
    std::int64_t floor_area_milli_m2,
    std::int64_t operational_power_milli_kw,
    std::int64_t daily_sorting_demand_milli_units,
    std::int64_t daily_service_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err192("NullTarget", "set_facility_params");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown192(id);
  State192 candidate = *state;
  Facility192* facility = detail::mutable_facility192(&candidate, id);
  facility->kind = kind;
  facility->catchment_span_milli_km = catchment_span_milli_km;
  facility->floor_area_milli_m2 = floor_area_milli_m2;
  facility->operational_power_milli_kw = operational_power_milli_kw;
  facility->daily_sorting_demand_milli_units =
      daily_sorting_demand_milli_units;
  facility->daily_service_capacity_milli_units =
      daily_service_capacity_milli_units;
  facility->resource_inbound_milli_units_day = resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day = resource_outbound_milli_units_day;
  facility->resource_losses_milli_units_day =
      resource_losses_milli_units_day;
  facility->availability_share_milli_permille =
      availability_share_milli_permille;
  facility->temperature_milli_c = temperature_milli_c;
  return detail::commit192(state, std::move(candidate));
}

inline std::string add_node192(State192* state,
                               const std::string& facility_id,
                               const Node192& node) {
  if (state == nullptr)
    return detail::err192("NullTarget", "add_node");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown192(facility_id);
  State192 candidate = *state;
  detail::mutable_facility192(&candidate, facility_id)
      ->nodes.push_back(node);
  return detail::commit192(state, std::move(candidate));
}

inline std::string remove_node192(State192* state,
                                  const std::string& facility_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err192("NullTarget", "remove_node");
  const Facility192* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown192(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown192(facility_id, node_id);
  State192 candidate = *state;
  Facility192* target =
      detail::mutable_facility192(&candidate, facility_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node192& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit192(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same facility, in the
// same candidate.
inline std::string rename_node_id192(
    State192* state, const std::string& facility_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err192("NullTarget", "rename_node_id");
  const Facility192* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown192(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown192(facility_id, node_id);
  State192 candidate = *state;
  Facility192* target =
      detail::mutable_facility192(&candidate, facility_id);
  detail::mutable_node192(target, node_id)->id = new_id;
  for (Link192& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit192(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node192(State192* state,
                               const std::string& facility_id,
                               const Node192& node) {
  if (state == nullptr)
    return detail::err192("NullTarget", "set_node");
  const Facility192* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown192(facility_id);
  if (facility->find_node(node.id) == nullptr)
    return detail::node_unknown192(facility_id, node.id);
  State192 candidate = *state;
  *detail::mutable_node192(
      detail::mutable_facility192(&candidate, facility_id),
      node.id) = node;
  return detail::commit192(state, std::move(candidate));
}

inline std::string add_link192(State192* state,
                                  const std::string& facility_id,
                                  const Link192& link) {
  if (state == nullptr)
    return detail::err192("NullTarget", "add_link");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown192(facility_id);
  State192 candidate = *state;
  detail::mutable_facility192(&candidate, facility_id)
      ->links.push_back(link);
  return detail::commit192(state, std::move(candidate));
}

inline std::string remove_link192(
    State192* state, const std::string& facility_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err192("NullTarget", "remove_link");
  const Facility192* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown192(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown192(facility_id, link_id);
  State192 candidate = *state;
  Facility192* target =
      detail::mutable_facility192(&candidate, facility_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link192& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit192(state, std::move(candidate));
}

inline std::string rename_link_id192(
    State192* state, const std::string& facility_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err192("NullTarget", "rename_link_id");
  const Facility192* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown192(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown192(facility_id, link_id);
  State192 candidate = *state;
  detail::mutable_link192(
      detail::mutable_facility192(&candidate, facility_id),
      link_id)
      ->id = new_id;
  return detail::commit192(state, std::move(candidate));
}

// Kind, channel_class, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or SchedulingLossConflict is
// created.
inline std::string set_link192(State192* state,
                                  const std::string& facility_id,
                                  const Link192& link) {
  if (state == nullptr)
    return detail::err192("NullTarget", "set_link");
  const Facility192* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown192(facility_id);
  if (facility->find_link(link.id) == nullptr)
    return detail::link_unknown192(facility_id, link.id);
  State192 candidate = *state;
  *detail::mutable_link192(
      detail::mutable_facility192(&candidate, facility_id),
      link.id) = link;
  return detail::commit192(state, std::move(candidate));
}

inline std::string swap_link192(State192* state,
                                   const std::string& facility_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err192("NullTarget", "swap_link");
  const Facility192* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown192(facility_id);
  if (facility->find_link(first_id) == nullptr)
    return detail::link_unknown192(facility_id, first_id);
  if (facility->find_link(second_id) == nullptr)
    return detail::link_unknown192(facility_id, second_id);
  State192 candidate = *state;
  Facility192* target =
      detail::mutable_facility192(&candidate, facility_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit192(state, std::move(candidate));
}

inline std::string set_capacity192(State192* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err192("NullTarget", "set_capacity");
  State192 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit192(state, std::move(candidate));
}

inline std::string set_limits192(
    State192* state, std::size_t max_nodes_per_facility,
    std::size_t max_links_per_facility,
    std::int64_t max_total_length_per_facility) {
  if (state == nullptr)
    return detail::err192("NullTarget", "set_limits");
  State192 candidate = *state;
  candidate.max_nodes_per_facility = max_nodes_per_facility;
  candidate.max_links_per_facility = max_links_per_facility;
  candidate.max_total_length_per_facility =
      max_total_length_per_facility;
  return detail::commit192(state, std::move(candidate));
}

inline std::string load_demo192(State192* state) {
  if (state == nullptr)
    return detail::err192("NullTarget", "load_demo");
  State192 candidate = make_demo_state192();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear192(State192* state) {
  if (state == nullptr)
    return detail::err192("NullTarget", "clear");
  State192 candidate = *state;
  candidate.facilities.clear();
  return detail::commit192(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a facility_kind clamp unbalancing intake_gate, a
// link clamp breaking loss time, a connector
// landing on a dispatch_desk) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* facility_field192(
    Facility192* facility, const std::string& field) {
  if (field == "catchment_span_milli_km")
    return &facility->catchment_span_milli_km;
  if (field == "floor_area_milli_m2")
    return &facility->floor_area_milli_m2;
  if (field == "operational_power_milli_kw")
    return &facility->operational_power_milli_kw;
  if (field == "daily_sorting_demand_milli_units")
    return &facility->daily_sorting_demand_milli_units;
  if (field == "daily_service_capacity_milli_units")
    return &facility->daily_service_capacity_milli_units;
  if (field == "resource_inbound_milli_units_day")
    return &facility->resource_inbound_milli_units_day;
  if (field == "resource_outbound_milli_units_day")
    return &facility->resource_outbound_milli_units_day;
  if (field == "resource_losses_milli_units_day")
    return &facility->resource_losses_milli_units_day;
  if (field == "availability_share_milli_permille")
    return &facility->availability_share_milli_permille;
  if (field == "temperature_milli_c")
    return &facility->temperature_milli_c;
  return nullptr;
}
inline std::int64_t* node_field192(Node192* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "service_readiness_share_milli_permille")
    return &node->service_readiness_share_milli_permille;
  if (field == "scheduling_capacity_milli_units_day")
    return &node->scheduling_capacity_milli_units_day;
  if (field == "net_resource_flow_milli_units_day")
    return &node->net_resource_flow_milli_units_day;
  if (field == "stored_waste_milli_units")
    return &node->stored_waste_milli_units;
  if (field == "storage_capacity_milli_units")
    return &node->storage_capacity_milli_units;
  if (field == "sorting_stage_milli")
    return &node->sorting_stage_milli;
  if (field == "scheduling_need_milli_units_day")
    return &node->scheduling_need_milli_units_day;
  if (field == "staff_need_milli_units_day")
    return &node->staff_need_milli_units_day;
  if (field == "temp_min_milli_c")
    return &node->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &node->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* link_field192(
    Link192* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "leg_count_milli")
    return &link->leg_count_milli;
  if (field == "shift_capacity_milli_persons") return &link->shift_capacity_milli_persons;
  if (field == "service_radius_milli_km")
    return &link->service_radius_milli_km;
  if (field == "scheduling_loss_share_milli_permille")
    return &link->scheduling_loss_share_milli_permille;
  if (field == "scheduling_flow_milli_units_day")
    return &link->scheduling_flow_milli_units_day;
  if (field == "scheduling_capacity_milli_units_day")
    return &link->scheduling_capacity_milli_units_day;
  if (field == "scheduling_loss_milli_units_day")
    return &link->scheduling_loss_milli_units_day;
  return nullptr;
}
// Rebalance authored waste_class exactly: resource outbound
// use takes resource inbound minus resource losses;
// resource losses above resource inbound are trimmed to
// resource inbound with zero resource outbound.
inline void rebalance_waste_class192(Facility192* facility) {
  facility->resource_inbound_milli_units_day = clamp192(
      facility->resource_inbound_milli_units_day, 0,
      kMaxWasteClassMilliUnitsDay192);
  facility->resource_losses_milli_units_day = clamp192(
      facility->resource_losses_milli_units_day, 0,
      kMaxWasteClassMilliUnitsDay192);
  if (facility->resource_losses_milli_units_day >
      facility->resource_inbound_milli_units_day)
    facility->resource_losses_milli_units_day =
        facility->resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day =
      facility->resource_inbound_milli_units_day -
      facility->resource_losses_milli_units_day;
}
// Clamp the facility_kind-window fields into the
// window, rebalance waste_class, raise daily capacity
// to the authored daily demand and raise link
// service radiuss to a raised facility
// length,
// so a facility heal creates no FacilityKindConflict,
// ResourceImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_facility192(Facility192* facility) {
  const FacilityKindRange192 range =
      facility_kind_range192(facility->kind);
  facility->floor_area_milli_m2 = clamp192(
      facility->floor_area_milli_m2, range.area_lo,
      range.area_hi);
  facility->operational_power_milli_kw = clamp192(
      facility->operational_power_milli_kw, range.operational_power_lo,
      range.operational_power_hi);
  facility->availability_share_milli_permille = clamp192(
      facility->availability_share_milli_permille, range.availability_window_lo,
      range.availability_window_hi);
  facility->catchment_span_milli_km = clamp192(
      facility->catchment_span_milli_km, range.length_lo,
      range.length_hi);
  facility->temperature_milli_c = clamp192(
      facility->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_waste_class192(facility);
  if (facility->daily_sorting_demand_milli_units >
      facility->daily_service_capacity_milli_units) {
    facility->daily_service_capacity_milli_units =
        std::min<std::int64_t>(
            kMaxDailySortingMilliUnits192,
            facility->daily_sorting_demand_milli_units);
    if (facility->daily_sorting_demand_milli_units >
        facility->daily_service_capacity_milli_units)
      facility->daily_sorting_demand_milli_units =
          facility->daily_service_capacity_milli_units;
  }
  for (Link192& link : facility->links)
    if (link.service_radius_milli_km >= 0 &&
        link.service_radius_milli_km <
            facility->catchment_span_milli_km)
      link.service_radius_milli_km =
          facility->catchment_span_milli_km;
  // Widen waste_class temperature windows to the
  // settled ambient temperature so a facility heal
  // creates no TemperatureConflict.
  for (Node192& node : facility->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if (node.kind == NodeKind192::WasteBank &&
        node.waste_class != WasteClass192::Empty) {
      if (facility->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = facility->temperature_milli_c;
      if (facility->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = facility->temperature_milli_c;
    }
  }
}
// Settle a node net resource flow / waste_bank / waste_class
// state: clamp domains, net resource flow sign matches
// the kind, net resource flow within scheduling capacity,
// stored waste only on a waste_bank node and
// never above waste_bank capacity, waste-class definition
// matches the kind, service_readiness_share settled out
// of congestion and waste_saturation, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// CongestionRisk, WasteSaturationRisk or
// TemperatureConflict.
inline void settle_node192(
    Node192* node,
    FacilityKind192 facility_kind =
        FacilityKind192::RecyclingPlant) {
  node->x_milli_m = clamp192(node->x_milli_m,
                            -kMaxCoordinateMilliM192,
                            kMaxCoordinateMilliM192);
  node->y_milli_m = clamp192(node->y_milli_m,
                            -kMaxCoordinateMilliM192,
                            kMaxCoordinateMilliM192);
  node->service_readiness_share_milli_permille = clamp192(
      node->service_readiness_share_milli_permille,
      kMinServiceReadinessShareMilliPermille192,
      kMaxServiceReadinessShareMilliPermille192);
  node->scheduling_capacity_milli_units_day = clamp192(
      node->scheduling_capacity_milli_units_day, 0,
      kMaxNodeLineCapacityMilliUnitsDay192);
  node->net_resource_flow_milli_units_day = clamp192(
      node->net_resource_flow_milli_units_day, -kMaxNetResourceFlowMilliUnitsDay192,
      kMaxNetResourceFlowMilliUnitsDay192);
  node->stored_waste_milli_units = clamp192(
      node->stored_waste_milli_units, 0,
      kMaxStoredWasteMilliUnits192);
  node->storage_capacity_milli_units = clamp192(
      node->storage_capacity_milli_units, 0,
      kMaxStoredWasteMilliUnits192);
  if (node->kind == NodeKind192::IntakeDock &&
      node->net_resource_flow_milli_units_day < 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind == NodeKind192::OutboundBank &&
      node->net_resource_flow_milli_units_day > 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind != NodeKind192::IntakeDock &&
      node->kind != NodeKind192::OutboundBank &&
      node->kind != NodeKind192::WasteBank)
    node->net_resource_flow_milli_units_day = 0;
  node->net_resource_flow_milli_units_day = clamp192(
      node->net_resource_flow_milli_units_day, -node->scheduling_capacity_milli_units_day,
      node->scheduling_capacity_milli_units_day);
  if (node->kind != NodeKind192::WasteBank) {
    node->stored_waste_milli_units = 0;
    node->storage_capacity_milli_units = 0;
  } else {
    if (node->storage_capacity_milli_units <
        node->stored_waste_milli_units)
      node->storage_capacity_milli_units =
          node->stored_waste_milli_units;
    if (node->net_resource_flow_milli_units_day != 0 &&
        node->storage_capacity_milli_units == 0)
      node->storage_capacity_milli_units =
          node->net_resource_flow_milli_units_day > 0
              ? node->net_resource_flow_milli_units_day
              : -node->net_resource_flow_milli_units_day;
  }
  node->sorting_stage_milli = clamp192(
      node->sorting_stage_milli, 0, kMaxSortingStageMilli192);
  node->scheduling_need_milli_units_day = clamp192(
      node->scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay192);
  node->staff_need_milli_units_day = clamp192(
      node->staff_need_milli_units_day, 0,
      kMaxStaffNeedMilliUnitsDay192);
  node->temp_min_milli_c = clamp192(
      node->temp_min_milli_c, kMinTemperatureMilliC192,
      kMaxTemperatureMilliC192);
  node->temp_max_milli_c = clamp192(
      node->temp_max_milli_c, kMinTemperatureMilliC192,
      kMaxTemperatureMilliC192);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind192::WasteBank) {
    if (node->waste_class == WasteClass192::Empty)
      node->waste_class = WasteClass192::Recyclable;
    if (node->sorting_stage_milli < 1000)
      node->sorting_stage_milli = 3000;
    if (node->scheduling_need_milli_units_day <= 0)
      node->scheduling_need_milli_units_day = 5000;
    if (node->staff_need_milli_units_day <= 0)
      node->staff_need_milli_units_day = 8000;
    const std::int64_t congestion_floor =
        node->scheduling_need_milli_units_day *
        kCongestionPerSchedulingNeed192;
    if (node->service_readiness_share_milli_permille < congestion_floor)
      node->service_readiness_share_milli_permille = congestion_floor;
    if (node->waste_class != WasteClass192::KitchenWaste &&
        facility_kind != FacilityKind192::IncinerationPlant &&
        node->storage_capacity_milli_units > 0 &&
        node->stored_waste_milli_units * 1000 >
            kWasteSaturationOccupancyPermille192 *
                node->storage_capacity_milli_units)
      node->stored_waste_milli_units =
          kWasteSaturationOccupancyPermille192 *
              node->storage_capacity_milli_units / 1000;
  } else {
    node->waste_class = WasteClass192::Empty;
    node->sorting_stage_milli = 0;
    node->scheduling_need_milli_units_day = 0;
    node->staff_need_milli_units_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// dispatch_desk), excluding the given id; "" when none.
inline std::string anchor_node192(const Facility192& facility,
                                  const std::string& exclude) {
  for (const Node192* node : distinct_nodes192(facility))
    if (node->id != exclude &&
        node->kind != NodeKind192::DispatchDesk)
      return node->id;
  return "";
}
inline std::string unique_link_id192(
    const Facility192& facility, const std::string& base) {
  if (facility.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id192(
    const Facility192& facility, const std::string& base) {
  if (facility.find_node(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_node(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / channel_class / facility_kind contradictions
// and settle scheduling_loss on intake_gate times scheduling_loss
// share, so a
// link heal creates no TopologyConflict,
// SchedulingLossConflict or CapacityExceeded.
inline void settle_link192(Facility192* facility, Link192* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node192(*facility, link->from_node);
    if (target.empty()) {
      for (const Node192* node : distinct_nodes192(*facility))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id192(*facility, "heal_meter");
      facility->nodes.push_back(make_node192(
          target, "Heal dispatch_desk", NodeKind192::DispatchDesk, 0, 0,
          facility->catchment_span_milli_km, 1000000, 0));
    } else {
      Node192* node = mutable_node192(facility, target);
      if (node != nullptr && node->kind == NodeKind192::DispatchDesk &&
          node_degree192(*facility, target) >= 1) {
        node->kind = NodeKind192::IntakeGate;
        settle_node192(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind192::CrewRoute &&
      facility->kind != FacilityKind192::RecyclingPlant &&
      facility->kind != FacilityKind192::HazardousTreatmentPlant &&
      facility->kind != FacilityKind192::CompostingSite &&
      facility->kind != FacilityKind192::TransferStation)
    link->kind = LinkKind192::Connector;
  if (link->channel_class == ChannelClass192::ControlConsole &&
      facility->kind != FacilityKind192::IncinerationPlant &&
      facility->kind != FacilityKind192::HazardousTreatmentPlant &&
      facility->kind != FacilityKind192::CompostingSite)
    link->channel_class = ChannelClass192::WasteTruck;
  if (facility->kind == FacilityKind192::IncinerationPlant &&
      link->channel_class != ChannelClass192::ControlConsole)
    link->channel_class = ChannelClass192::ControlConsole;
  link->length_milli_km =
      clamp192(link->length_milli_km, 1, kMaxLengthMilliKm192);
  link->leg_count_milli = clamp192(
      (link->leg_count_milli + 500) / 1000 * 1000,
      kMinLegCountMilli192, kMaxLegCountMilli192);
  link->shift_capacity_milli_persons = clamp192(
      link->shift_capacity_milli_persons,
      kMinShiftCapacityMilliPersons192,
      kMaxShiftCapacityMilliPersons192);
  link->service_radius_milli_km = clamp192(
      link->service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm192);
  std::int64_t rating_cap = kMaxServiceRadiusMilliDm192;
  if (facility->kind == FacilityKind192::EWasteCenter)
    rating_cap = kMaxEWasteCenterServiceRadiusMilliDm192;
  if (facility->kind == FacilityKind192::Landfill)
    rating_cap = kMaxLandfillServiceRadiusMilliDm192;
  if (link->service_radius_milli_km > rating_cap)
    link->service_radius_milli_km = rating_cap;
  if (link->service_radius_milli_km <
          facility->catchment_span_milli_km &&
      facility->catchment_span_milli_km <= rating_cap &&
      facility->catchment_span_milli_km >=
          kMinServiceSpanMilliKm192)
    link->service_radius_milli_km =
        facility->catchment_span_milli_km;
  link->scheduling_loss_share_milli_permille = clamp192(
      link->scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille192);
  if (facility->kind == FacilityKind192::IncinerationPlant &&
      link->scheduling_loss_share_milli_permille >
          kMaxIncinerationPlantSchedulingLossShareMilliPermille192)
    link->scheduling_loss_share_milli_permille =
        kMaxIncinerationPlantSchedulingLossShareMilliPermille192;
  link->scheduling_flow_milli_units_day =
      clamp192(link->scheduling_flow_milli_units_day, 0, kMaxLinkFlowMilliUnitsDay192);
  link->scheduling_capacity_milli_units_day =
      clamp192(link->scheduling_capacity_milli_units_day, 0, kMaxLinkFlowMilliUnitsDay192);
  if (link->scheduling_flow_milli_units_day > link->scheduling_capacity_milli_units_day)
    link->scheduling_capacity_milli_units_day = link->scheduling_flow_milli_units_day;
  const Node192* from = facility->find_node(link->from_node);
  const Node192* to = facility->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind192::PublicRoute &&
        from->kind != NodeKind192::SortingYard &&
        to->kind != NodeKind192::SortingYard)
      link->kind = LinkKind192::Connector;
    if (link->kind == LinkKind192::OutboundRoute &&
        from->kind != NodeKind192::ConveyorCorridor &&
        from->kind != NodeKind192::SortingLine &&
        to->kind != NodeKind192::ConveyorCorridor &&
        to->kind != NodeKind192::SortingLine)
      link->kind = LinkKind192::Connector;
  }
  link->scheduling_loss_milli_units_day = clamp192(expected_scheduling_loss192(*link), 0,
                                 kMaxSchedulingLossMilliUnitsDay192);
}
// Placeholder connector link between two nodes, authored
// clean for the facility kind (kind, channel_class,
// service radius at catchment span,
// scheduling_loss settled, intake_gate
// under capacity, signature new in the facility).
inline Link192 placeholder_connector_link192(
    const Facility192& facility, const std::string& from,
    const std::string& to) {
  ChannelClass192 channel_class = ChannelClass192::WasteTruck;
  std::int64_t circuits = 2000;
  if (facility.kind == FacilityKind192::IncinerationPlant)
    channel_class = ChannelClass192::ControlConsole;
  if (facility.kind == FacilityKind192::EWasteCenter) {
    channel_class = ChannelClass192::MobileAccess;
    circuits = 1000;
  }
  if (facility.kind == FacilityKind192::Landfill) {
    channel_class = ChannelClass192::RemoteMonitoring;
    circuits = 1000;
  }
  const std::int64_t rating = clamp192(
      facility.catchment_span_milli_km,
      kMinServiceSpanMilliKm192,
      kMaxServiceRadiusMilliDm192);
  const std::int64_t share =
      facility.kind == FacilityKind192::IncinerationPlant ? 10000 : 20000;
  Link192 link = make_link192(
      unique_link_id192(facility, "heal_tie"), "Heal connector",
      LinkKind192::Connector, channel_class, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link192* existing : distinct_links192(facility))
    signatures.insert(link_signature192(*existing));
  while (signatures.find(link_signature192(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-dispatch_desk node per component where one
// exists), in node-table order.
inline std::vector<std::string> component_anchors192(
    const Facility192& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node192* node : distinct_nodes192(facility))
    node_ids.insert(node->id);
  for (const Link192* link :
       distinct_links192(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> valid;
  for (const Node192* node : distinct_nodes192(facility)) {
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
      const Node192* member_node = facility.find_node(member);
      if (member_node != nullptr &&
          member_node->kind != NodeKind192::DispatchDesk) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first192(State192* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err192("NullTarget", "heal_first");
  const std::vector<Diagnostic192> diagnostics =
      diagnostics192(*state);
  if (diagnostics.empty())
    return detail::err192("NoDiagnostic", "heal_first");
  const Diagnostic192 first = diagnostics.front();
  State192 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind192::CapacityExceeded: {
      if (first.entity == "facilities") {
        candidate.capacity = std::min<std::size_t>(
            kMaxFacilitys192, candidate.facilities.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Facility192& facility = candidate.facilities[first.index];
        Link192& link =
            facility.links[first.sub_index];
        const std::int64_t was =
            link.scheduling_capacity_milli_units_day;
        detail::settle_link192(&facility, &link);
        action = "raised placeholder "
                 "scheduling_capacity_milli_units_day to " +
                 std::to_string(
                     link.scheduling_capacity_milli_units_day) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Facility192& facility = candidate.facilities[first.index];
        Node192& node = facility.nodes[first.sub_index];
        const std::int64_t was_net_flow =
            node.net_resource_flow_milli_units_day;
        const std::int64_t was_stored =
            node.stored_waste_milli_units;
        detail::settle_node192(&node);
        action = "settled placeholder net_resource_flow_milli_units_day " +
                 std::to_string(node.net_resource_flow_milli_units_day) +
                 " and stored_waste_milli_units " +
                 std::to_string(node.stored_waste_milli_units) +
                 " within authored capacity for node " +
                 node.id + " in " + facility.id + " (was net resource flow " +
                 std::to_string(was_net_flow) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_facility =
            std::min<std::size_t>(
                kMaxNodesPerFacility192,
                candidate.facilities[first.index].nodes.size());
        action = "raised authored max_nodes_per_facility to " +
                 std::to_string(
                     candidate.max_nodes_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_facility =
            std::min<std::size_t>(
                kMaxLinksPerFacility192,
                candidate.facilities[first.index]
                    .links.size());
        action = "raised authored max_links_per_facility "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length192(candidate.facilities[first.index]);
        candidate.max_total_length_per_facility =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_facility to " +
            std::to_string(
                candidate.max_total_length_per_facility) +
            " (disclosed placeholder)";
      } else {
        Facility192& facility = candidate.facilities[first.index];
        const std::int64_t was =
            facility.daily_service_capacity_milli_units;
        detail::settle_facility192(&facility);
        action = "raised placeholder "
                 "daily_service_capacity_milli_units to " +
                 std::to_string(
                     facility.daily_service_capacity_milli_units) +
                 " for " + facility.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind192::DuplicateFacilityId: {
      action = "dropped duplicate facility row " + first.subject +
               " (disclosed placeholder)";
      candidate.facilities.erase(
          candidate.facilities.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind192::EmptyFacilityName: {
      Facility192& facility = candidate.facilities[first.index];
      facility.name = "Unnamed facility";
      action = "authored placeholder facility name for " +
               facility.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind192::ParameterOutOfRange: {
      Facility192& facility = candidate.facilities[first.index];
      if (first.entity == "facility") {
        for (const detail::ParamDomain192& domain :
             detail::facility_domains192(facility)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::facility_field192(&facility, domain.field);
          const std::int64_t placeholder = detail::clamp192(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for " +
                   facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", facility_kind window, resource balance and "
                   "capacity settled, disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_facility192(&facility);
      } else if (first.entity == "node") {
        Node192& node = facility.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain192& domain :
             detail::node_domains192(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field192(&node, domain.field);
          const std::int64_t placeholder = detail::clamp192(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node192(&node);
      } else {
        Link192& link =
            facility.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain192& domain :
             detail::link_domains192(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field192(&link, domain.field);
          const std::int64_t placeholder = detail::clamp192(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) +
                   " for link " + link.id + " in " +
                   facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", scheduling_loss settled, disclosed "
                   "placeholder)";
          *target = placeholder;
        }
        detail::settle_link192(&facility, &link);
      }
      break;
    }
    case DiagnosticKind192::FacilityKindConflict: {
      Facility192& facility = candidate.facilities[first.index];
      const FacilityKindRange192 range =
          facility_kind_range192(facility.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp192(*target, lo, hi);
        if (placeholder == *target) return;
        if (!fixes.empty()) fixes += ", ";
        fixes += std::string(name) + " " +
                 std::to_string(placeholder) + " (was " +
                 std::to_string(*target) + ")";
        *target = placeholder;
      };
      fix("floor_area_milli_m2",
          &facility.floor_area_milli_m2, range.area_lo,
          range.area_hi);
      fix("operational_power_milli_kw",
          &facility.operational_power_milli_kw, range.operational_power_lo,
          range.operational_power_hi);
      fix("availability_share_milli_permille",
          &facility.availability_share_milli_permille, range.availability_window_lo,
          range.availability_window_hi);
      fix("catchment_span_milli_km",
          &facility.catchment_span_milli_km, range.length_lo,
          range.length_hi);
      fix("temperature_milli_c", &facility.temperature_milli_c,
          range.temperature_lo, range.temperature_hi);
      detail::settle_facility192(&facility);
      action = "authored placeholder " + fixes + " for " +
               facility.id + " facility_kind " +
               facility_kind_name192(facility.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind192::DuplicateNodeId: {
      Facility192& facility = candidate.facilities[first.index];
      action = "dropped duplicate node row " +
               facility.nodes[first.sub_index].id + " in " +
               facility.id + " (disclosed placeholder)";
      facility.nodes.erase(facility.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind192::DuplicateLink: {
      Facility192& facility = candidate.facilities[first.index];
      Link192& link = facility.links[first.sub_index];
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
        // facility, scheduling_loss settled.
        std::set<std::string> signatures;
        for (std::size_t s = 0; s < facility.links.size();
             ++s)
          if (s != first.sub_index)
            signatures.insert(detail::link_signature192(
                facility.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm192; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link192 probe = link;
          if (up <= kMaxLengthMilliKm192) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature192(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature192(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link192(&facility, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", scheduling_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind192::TopologyConflict:
    case DiagnosticKind192::SchedulingLossConflict: {
      Facility192& facility = candidate.facilities[first.index];
      if (first.entity == "node") {
        Node192& node = facility.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind192 was = node.kind;
          node.kind = was == NodeKind192::DispatchDesk
                          ? NodeKind192::IntakeGate
                          : NodeKind192::DispatchDesk;
          detail::settle_node192(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name192(node.kind)) +
                   " for node " + node.id + " in " + facility.id +
                   " (was " + node_kind_name192(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_flow =
              node.net_resource_flow_milli_units_day;
          detail::settle_node192(&node);
          action = "settled placeholder net-intake_gate/waste_bank/waste_class "
                   "for node " +
                   node.id + " in " + facility.id +
                   " (net_resource_flow_milli_units_day " +
                   std::to_string(node.net_resource_flow_milli_units_day) +
                   " was " + std::to_string(was_net_flow) +
                   ", stored_waste_milli_units " +
                   std::to_string(
                       node.stored_waste_milli_units) +
                   ", storage_capacity_milli_units " +
                   std::to_string(
                       node.storage_capacity_milli_units) +
                   ", disclosed placeholder)";
        }
      } else {
        Link192& link =
            facility.links[first.sub_index];
        detail::settle_link192(&facility, &link);
        action = "authored placeholder kind/channel_class/"
                 "rating/loss-share/circuit/loss settlement "
                 "for link " +
                 link.id + " in " + facility.id + " (kind " +
                 link_kind_name192(link.kind) +
                 ", channel_class " +
                 channel_class_name192(link.channel_class) +
                 ", scheduling_loss_milli_units_day " +
                 std::to_string(link.scheduling_loss_milli_units_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind192::ResourceImbalance: {
      Facility192& facility = candidate.facilities[first.index];
      const std::int64_t was_consumption =
          facility.resource_outbound_milli_units_day;
      detail::rebalance_waste_class192(&facility);
      action = "rebalanced placeholder "
               "resource_outbound_milli_units_day to " +
               std::to_string(facility.resource_outbound_milli_units_day) +
               " for " + facility.id + " (was " +
               std::to_string(was_consumption) +
               ", resource inbound equals resource outbound plus resource losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind192::DanglingNode: {
      Facility192& facility = candidate.facilities[first.index];
      Link192& link = facility.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&facility](std::string* meter,
                                      const std::string& other) {
        if (facility.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node192(facility, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // dispatch_desk (degree one once attached).
          facility.nodes.push_back(make_node192(
              *meter, *meter, NodeKind192::DispatchDesk, 0, 0,
              facility.catchment_span_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link192(&facility, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + facility.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind192::IsolatedNode: {
      Facility192& facility = candidate.facilities[first.index];
      Node192& node = facility.nodes[first.sub_index];
      std::string target =
          detail::anchor_node192(facility, node.id);
      if (target.empty()) {
        for (const Node192* other : distinct_nodes192(facility))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id192(facility,
                                           "heal_meter");
        facility.nodes.push_back(make_node192(
            target, "Heal dispatch_desk", NodeKind192::DispatchDesk, 0,
            0, facility.catchment_span_milli_km, 1000000, 0));
      }
      const Link192 tie =
          detail::placeholder_connector_link192(facility, node.id,
                                           target);
      facility.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind192::IntakeGate) {
        node.kind = NodeKind192::DispatchDesk;
        detail::settle_node192(&node);
        rekind = ", node rekinded intake_gate to dispatch_desk";
      }
      Node192* target_node =
          detail::mutable_node192(&facility, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind192::DispatchDesk &&
          node_degree192(facility, target) > 1) {
        target_node->kind = NodeKind192::IntakeGate;
        detail::settle_node192(target_node);
        rekind += ", target rekinded dispatch_desk to intake_gate";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind192::DisconnectedComponent: {
      Facility192& facility = candidate.facilities[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors192(facility);
      const Link192 tie =
          detail::placeholder_connector_link192(facility, anchors[0],
                                           anchors[1]);
      facility.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node192* anchor =
            detail::mutable_node192(&facility, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind192::DispatchDesk &&
            node_degree192(facility, anchors[a]) > 1) {
          anchor->kind = NodeKind192::IntakeGate;
          detail::settle_node192(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded dispatch_desk to intake_gate";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind192::CongestionRisk:
    case DiagnosticKind192::WasteSaturationRisk:
    case DiagnosticKind192::TemperatureConflict: {
      Facility192& facility = candidate.facilities[first.index];
      Node192& node = facility.nodes[first.sub_index];
      const std::int64_t was_service_readiness_share =
          node.service_readiness_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node192(&node, facility.kind);
      if (node.kind == NodeKind192::WasteBank &&
          node.waste_class != WasteClass192::Empty) {
        if (facility.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = facility.temperature_milli_c;
        if (facility.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = facility.temperature_milli_c;
      }
      action =
          std::string("settled placeholder waste_class "
                      "definition for node ") +
          node.id + " in " + facility.id +
          " (service_readiness_share_milli_permille " +
          std::to_string(
              node.service_readiness_share_milli_permille) +
          " was " + std::to_string(was_service_readiness_share) +
          ", temp window " +
          std::to_string(node.temp_min_milli_c) + ".." +
          std::to_string(node.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state192(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count192(candidate) >= diagnostics.size())
    return detail::err192(
        "HealNotReducing",
        std::string(diagnostic_kind_name192(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name192(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_sorting_simulation192() {
  return detail::err192(
      "RuntimeSortingSimulationRefused",
      "authored_only=true:runtime_sorting_simulation=NOT_DONE");
}
inline std::string claim_recycling_simulation192() {
  return detail::err192(
      "RecyclingSimulationRefused",
      "authored_only=true:recycling_simulation=NOT_DONE");
}
inline std::string claim_persistence192() {
  return detail::err192("PersistenceRefused",
                        "serialize192=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window192() {
  return detail::err192("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe192(const State192& state) {
  const Summary192 summary = summary192(state);
  return "Recycling192 facilities=" +
         std::to_string(summary.facility_count) + " distinct=" +
         std::to_string(summary.distinct_facility_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_sorting_demand_milli_units=" +
         std::to_string(
             summary.total_daily_sorting_demand_milli_units) +
         " mean_daily_sorting_demand_milli_units=" +
         std::to_string(
             summary.mean_daily_sorting_demand_milli_units) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " waste_banks=" +
         std::to_string(summary.waste_bank_count) +
         " mean_sorting_stage_milli=" +
         std::to_string(summary.mean_sorting_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_sorting_simulation=NOT_DONE "
         "recycling_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe192 {
  bool drawn = false;
  std::string title;
  std::vector<FacilityRow192> facility_rows;
  std::vector<LinkRow192> link_rows;
  std::vector<NodeRow192> node_rows;
  std::vector<Diagnostic192> diagnostics;
  Summary192 summary;
  std::size_t facility_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_sorting_demand_milli_units = 0;
  std::int64_t mean_daily_sorting_demand_milli_units = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t outbound_bank_count = 0;
  std::int64_t mean_sorting_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult192 {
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
inline void apply_edit192(State192* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text192(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_facility_id192(
    const State192& state, const std::string& base) {
  if (state.find_facility(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_facility(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note192(
    const FacilityEvaluation192& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateFacilityId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult192 render_section192(
    State192* state, Probe192* probe = nullptr) {
  SectionResult192 result;
  Probe192 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe192();
  if (state == nullptr) {
    result.error = detail::err192("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Recycling / waste sorting facilities (192)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Recycling / waste sorting facilities (192)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "encounter157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174/rail175/airport176/basestation177/waterworks178/firerescue179/hospital180/school181/police182/tourism183/retail185/food186/hotel187/office188/residential189/factory190/powerplant191; authored_only, "
      "runtime sorting simulation NOT_DONE, "
      "recycling simulation NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##192"))
    detail::apply_edit192(
        state, load_demo192(state),
        "loaded authored demo (11 facility rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or energized)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##192"))
    detail::apply_edit192(state, clear192(state),
                          "cleared to no facility "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##192")) {
    std::string healed;
    const std::string error = heal_first192(state, &healed);
    detail::apply_edit192(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Recycling Plant Facility##192")) {
    const std::string id =
        detail::unique_facility_id192(*state, "recycling_plant");
    Facility192 facility = make_facility192(
        id, id, FacilityKind192::RecyclingPlant, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    facility.nodes.push_back(make_node192(
        "intake_dock_node", "IntakeDock", NodeKind192::IntakeDock,
        -12000000, 0, 10000, 5000000, 4000000));
    facility.nodes.push_back(make_node192(
        "sorting_line_node", "SortingLine", NodeKind192::SortingLine,
        0, 0, 10000, 6000000, 0));
    facility.nodes.push_back(make_node192(
        "outbound_bank", "OutboundBank", NodeKind192::OutboundBank, 10000000, 0,
        10000, 3000000, -2500000));
    facility.nodes.push_back(make_node192(
        "waste_bank_node", "WasteBank", NodeKind192::WasteBank, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    facility.links.push_back(make_link192(
        "inbound_waste", "Inbound waste route", LinkKind192::IntakeRoute,
        ChannelClass192::WasteTruck, "intake_dock_node", "sorting_line_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link192(
        "outbound_bank_feed", "OutboundBank feed", LinkKind192::CrewRoute,
        ChannelClass192::WasteTruck, "sorting_line_node", "outbound_bank", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link192(
        "waste_bank_tie", "WasteBank connector", LinkKind192::Connector,
        ChannelClass192::SiteVan, "sorting_line_node", "waste_bank_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit192(
        state, add_facility192(state, facility),
        "added recycling_plant facility " + id +
            " (intake_dock/sorting_line/outbound_bank/waste_bank nodes, "
            "intake_route/crew_route/connector links)");
  }

  const std::vector<FacilityRow192> facility_rows =
      facility_rows192(*state);
  const std::vector<LinkRow192> link_rows =
      link_rows192(*state);
  const std::vector<NodeRow192> node_rows =
      node_rows192(*state);
  const std::vector<Diagnostic192> diagnostics =
      diagnostics192(*state);
  const Summary192 summary = summary192(*state);
  probe->facility_rows = facility_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->facility_count = summary.facility_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_sorting_demand_milli_units =
      summary.total_daily_sorting_demand_milli_units;
  probe->mean_daily_sorting_demand_milli_units =
      summary.mean_daily_sorting_demand_milli_units;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->outbound_bank_count = summary.outbound_bank_count;
  probe->mean_sorting_stage_milli =
      summary.mean_sorting_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu facility definitions (%zu distinct, known "
      "total daily sorting demand %lld milli units, mean "
      "daily sorting demand %lld, total floor area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu waste-bank nodes, mean readiness stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu facility, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.facility_count, summary.distinct_facility_count,
      static_cast<long long>(
          summary.total_daily_sorting_demand_milli_units),
      static_cast<long long>(
          summary.mean_daily_sorting_demand_milli_units),
      static_cast<long long>(summary.total_floor_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_facility_count, summary.node_count,
      summary.waste_bank_count,
      static_cast<long long>(
          summary.mean_sorting_stage_milli),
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
            "##recycling192_connectivity", ImVec2(0.0f, canvas_h),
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
                    "facility (kind, floor area, "
                    "operational power)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "connectivity permille (marker: demand "
                    "ratio)");
      const ImU32 facility_kind_colors[8] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 192, 80, 255),
          IM_COL32(120, 200, 120, 255), IM_COL32(90, 192, 170, 255),
          IM_COL32(70, 170, 90, 255),   IM_COL32(170, 120, 220, 255),
          IM_COL32(80, 150, 230, 255),  IM_COL32(220, 220, 150, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility192& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation192 evaluation =
            evaluate_facility192(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, operational_power %lld)",
            facility.id.c_str(),
            facility_kind_name192(facility.kind),
            static_cast<long long>(
                facility.floor_area_milli_m2),
            static_cast<long long>(
                facility.operational_power_milli_kw));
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
              detail::withheld_note192(evaluation, duplicate);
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
              std::to_string(evaluation.waste_bank_count) +
              " waste-bank nodes, mean readiness stage " +
              std::to_string(
                  evaluation.mean_sorting_stage_milli);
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
        "facilities are grey and named, no channel_class runs.");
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
            "##recycling192_links", ImVec2(0.0f, canvas_h), true,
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
          IM_COL32(90, 192, 230, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility192& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation192 evaluation =
            evaluate_facility192(*state, facility.id);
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
          for (const Link192* link :
               distinct_links192(facility)) {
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
              detail::withheld_note192(evaluation, duplicate);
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
        "(intake_route orange, crew_route yellow, "
        "connector blue, public_route grey, "
        "outbound_route purple, access_route red); "
        "withheld facilities are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic192& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!facility_rows.empty() &&
      ImGui::BeginTable("##recycling192_facilities_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Facility",
                            ImGuiTableColumnFlags_WidthFixed,
                            192.0f);
    ImGui::TableSetupColumn("Kind",
                            ImGuiTableColumnFlags_WidthFixed,
                            130.0f);
    ImGui::TableSetupColumn("Area / operational power",
                            ImGuiTableColumnFlags_WidthFixed,
                            240.0f);
    ImGui::TableSetupColumn("Daily resource demand",
                            ImGuiTableColumnFlags_WidthFixed,
                            210.0f);
    ImGui::TableSetupColumn("Connectivity",
                            ImGuiTableColumnFlags_WidthFixed,
                            192.0f);
    ImGui::TableSetupColumn("Nodes / links",
                            ImGuiTableColumnFlags_WidthFixed,
                            150.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const FacilityRow192& row : facility_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.facility_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.kind.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld milli m2, %lld milli kW",
                  static_cast<long long>(
                      row.floor_area_milli_m2),
                  static_cast<long long>(
                      row.operational_power_milli_kw));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli units",
          static_cast<long long>(
              row.daily_sorting_demand_milli_units));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text192(row.status);
      ++result.facility_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##recycling192_links_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Facility",
                            ImGuiTableColumnFlags_WidthFixed,
                            192.0f);
    ImGui::TableSetupColumn("Link",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Kind / channel_class",
                            ImGuiTableColumnFlags_WidthFixed,
                            200.0f);
    ImGui::TableSetupColumn("From -> to",
                            ImGuiTableColumnFlags_WidthFixed,
                            260.0f);
    ImGui::TableSetupColumn("Length",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Service / resource flow",
                            ImGuiTableColumnFlags_WidthFixed,
                            230.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LinkRow192& row : link_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.facility_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.link_id.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%s / %s", row.kind.c_str(),
                  row.channel_class.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%s -> %s", row.from_node.c_str(),
                  row.to_node.c_str());
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld milli km",
                  static_cast<long long>(row.length_milli_km));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text(
          "%lld milli km / %lld milli units/day",
          static_cast<long long>(row.service_radius_milli_km),
          static_cast<long long>(row.scheduling_flow_milli_units_day));
      ImGui::TableSetColumnIndex(6);
      detail::status_text192(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Waste-bank table: authored waste-class definitions
  // (waste_class, sorting stage, service readiness share, congestion /
  // staff need, temperature window) per waste_class
  // node; empty nodes are in the node rows.
  {
    std::size_t waste_class_rows = 0;
    for (const NodeRow192& row : node_rows)
      if (row.kind == "waste_bank") ++waste_class_rows;
    if (waste_class_rows > 0 &&
        ImGui::BeginTable("##recycling192_waste_banks_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Facility",
                              ImGuiTableColumnFlags_WidthFixed,
                              192.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("WasteClass",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / service readiness share",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Service / staff need",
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
      for (const NodeRow192& row : node_rows) {
        if (row.kind != "waste_bank") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.facility_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.waste_class.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.sorting_stage_milli),
            static_cast<long long>(
                row.service_readiness_share_milli_permille));
        ImGui::TableSetColumnIndex(4);
        ImGui::Text(
            "%lld milli units/day, %lld milli h/day",
            static_cast<long long>(
                row.scheduling_need_milli_units_day),
            static_cast<long long>(
                row.staff_need_milli_units_day));
        ImGui::TableSetColumnIndex(5);
        ImGui::Text(
            "%lld..%lld milli C",
            static_cast<long long>(row.temp_min_milli_c),
            static_cast<long long>(row.temp_max_milli_c));
        ImGui::TableSetColumnIndex(6);
        ImGui::TextUnformatted(row.kind.c_str());
        ImGui::TableSetColumnIndex(7);
        detail::status_text192(row.status);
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
  probe->footer = describe192(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::recycling192
