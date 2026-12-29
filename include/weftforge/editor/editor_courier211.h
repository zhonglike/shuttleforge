#pragma once

// Shuttleforge editor, 211th cut B group
// (2026-12-28): editor courier / postal
// upgrade (courier facility network definitions, node table with
// authored parcel-class definitions, route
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
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section and the firerescue179 fire/rescue section and the hospital180 hospital section and the school181 school section and the police182 police section and the tourism183 tourism section, the retail185 retail section, the food186 food section and the hotel187 hotel section, the office188 office section and the residential189 residential section and the factory190 factory section and the powerplant191 powerplant section and the recycling192 recycling section and the park193 park section, the cemetery194 cemetery section, the worship195 worship section and the theatre196 theatre section and the library197 library section and the museum198 museum section, the zoo199 zoo section and the amusement200 amusement section and the cinema201 cinema section and the fitness202 fitness section and the beauty203 beauty section and the pet204 pet section and the autorepair205 auto-repair section and the fuelstation206 section and the parking207 section and the transit209 section and the taxi210 section), not a new panel: courier facilities
// carry what the ecology / agriculture
// / fisheries / mining / logistics / port
// sections author, so the courier facility definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a courier facility; no node table, no parcel-class
// definition, no route link and no
// resource balance exists in the editor):
//   - facility definitions: id / name / kind
//     (sorting_center, postal_branch, courier_outlet,
//     pickup_station, cold_chain_warehouse, same_city_station,
//     cross_border_warehouse or smart_locker_station) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- catchment span in
//     milli km [100, 1000000], site area
//     in milli m2 [1, 400000000000],
//     operational power in milli kW [0, 300000],
//     daily parcel demand and authored daily service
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
//     states a legal site-area / operational_power
//     / availability-share / catchment-span /
//     temperature window, see
//     facility_kind_range211: a pickup_station
//     authors catchment span at least 10000 milli km
//     (10 km) and operational power at least
//     30000 milli kW, a courier_outlet catchment span at
//     most 35000 milli km (35 km courier_outlet
//     window) and at least ten percent availability
//     share, a smart_locker_station ambient at most
//     5 deg C (cold smart-locker-station window), a sorting_center catchment span at
//     least 110000 milli km (110 km)), else
//     FacilityKindConflict. Authored resource must
//     conserve exactly: resource inbound equals
//     resource outbound plus resource losses, else
//     ResourceImbalance; authored daily parcel
//     demand over the authored daily service
//     capacity is CapacityExceeded;
//   - a node table per facility: node id, name,
//     kind (sorting_hall / intake_gate / loading_curb /
//     storage_hall / transfer_lane / vehicle_dock /
//     parcel_bank / route_bank), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], service_readiness_share
//     in milli permille [100, 1000000], scheduling
//     capacity in milli units/day [0, 1000000000],
//     signed net resource flow in milli units/day
//     [-1000000000, 1000000000] (positive =
//     vehicle_dock supply or route_bank release,
//     negative = parcel_bank draw or route_bank
//     filling), assigned courier and courier capacity
//     in milli units [0, 1000000000000], and an
//     authored parcel-class definition: parcel_class (empty /
//     standard_parcel / express_parcel / priority_parcel / bulk_parcel / fragile_parcel
//     / scheduled_parcel / reserve_parcel), service stage in
//     milli stages [0, 5000] (1000 installed, 2000
//     arranged, 3000 ready, 4000 in service, 5000
//     complete), sorting need in milli
//     units/day [0, 20000], courier need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only an route_bank or
//     parcel_bank authors a non-empty parcel class (with stage at least 1000
//     and positive sorting / courier need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. A parcel_class
//     node whose service_readiness_share is below twenty
//     milli permille per milli units/day of service
//     need is CongestionRisk; assigned couriers above
//     900 permille of courier capacity
//     (express_parcel parcel_class and cross_border_warehouse facilities
//     exempt) is CourierSaturationRisk; an inverted temperature
//     window, or facility ambient temperature
//     outside the parcel-class window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a intake_gate with degree
//     above one or a sorting_hall with degree below
//     two is TopologyConflict. Net resource flow must
//     agree with the node kind (a vehicle_dock
//     never authors negative net resource flow, a
//     parcel_bank never positive, sorting_hall /
//     intake_gate / loading_curb / storage_hall /
//     transfer_lane author exactly zero, a
//     route_bank may fill or release), else
//     TopologyConflict; net resource flow beyond the
//     authored scheduling capacity is
//     CapacityExceeded. Only an route_bank may
//     author assigned couriers or courier capacity,
//     assigned couriers over courier capacity is
//     CapacityExceeded, and an route_bank flowing
//     with no courier capacity is
//     TopologyConflict;
//   - a route link table per facility:
//     link id, name, kind (parcel_route /
//     courier_route / connector / trunk_route /
//     sorting_route / access_route), channel_class
//     (on_demand_delivery / courier_shuttle / fleet_vehicle /
//     customer_access / control_console / remote_monitoring), from /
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
//     facility-kind contradictions (a courier_route
//     outside a postal_branch / courier_outlet / cold_chain_warehouse
//     / same_city_station facility, a control_console outside
//     a cross_border_warehouse / courier_outlet / cold_chain_warehouse facility
//     or a non-control_console channel_class inside a cross_border_warehouse,
//     a pickup_station link service over 30000 or a
//     smart_locker_station link over 10000 milli km, a
//     cross_border_warehouse scheduling-loss share over 40000 milli
//     permille, a fractional leg count, a
//     self-loop, a service radius under the
//     catchment span, a trunk_route
//     touching no loading_curb node, a sorting_route
//     touching no storage_hall or transfer_lane node)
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
//     vehicle_dock / parcel_bank / route_bank node
//     counts, total signed net resource flow, total
//     assigned courier and courier capacity, occupancy
//     fill in permille, mea service stage and
//     mean courier need over route-bank / parcel-bank
//     authoring nodes, total parcel sorting need, total link length,
//     mean service radius, total link resource flow
//     and scheduling capacity, resource balance residual,
//     demand ratio in permille (daily parcel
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
//     authored-data arithmetic, not a courier / crew or
//     resource simulation;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / ssegment158 /
//     craft159 / loot160 / buff161 / weather162
//     / vehicle163 / building164 / ecology165 /
//     resource166 / road167 / power168 paradigm),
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
//     assigned courier),
//     congestion risk, courier_saturation and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed link;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize211).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; facility kind and
//     every facility parameter are authored
//     atomically, a node kind, parcel-class definition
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
// Honest limits: runtime sorting dispatch
// NOT_DONE (nothing here dispatches a courier,
// assigns a parcel, advances a service stage or
// touches a solver),
// delivery simulation NOT_DONE (no resource
// moves over time, no assigned couriers fill or
// release, no service_readiness_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize211 is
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

namespace wf::editor::courier211 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeSortingDispatchDone = false;
inline constexpr bool kDeliverySimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredFacilityOnly = true;
inline constexpr std::size_t kAppPanelCount211 = 68;
inline constexpr std::size_t kI18nEntryCount211 = 114;
inline constexpr std::size_t kCjkMergeCount211 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxFacilitys211 = 256;
inline constexpr std::size_t kMaxNodesPerFacility211 = 1024;
inline constexpr std::size_t kMaxLinksPerFacility211 = 2048;
inline constexpr std::size_t kMaxIdLength211 = 64;
inline constexpr std::size_t kMaxNodeIdLength211 = 48;
inline constexpr std::size_t kMaxNameLength211 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinServiceSpanMilliKm211 = 100;
inline constexpr std::int64_t kMaxServiceSpanMilliKm211 =
    1000000;
inline constexpr std::int64_t kMaxSiteAreaMilliM2211 =
    400000000000LL;
inline constexpr std::int64_t kMaxOperatingPowerMilliKw211 = 300000;
inline constexpr std::int64_t kMaxDailyParcelMilliUnits211 =
    2000000000000LL;
inline constexpr std::int64_t kMaxParcelClassMilliUnitsDay211 =
    2000000000000LL;
inline constexpr std::int64_t kMaxAvailabilityShareMilliPermille211 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC211 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC211 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM211 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliUnitsDay211 =
    1000000000;
inline constexpr std::int64_t kMaxNetResourceFlowMilliUnitsDay211 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm211 = 10000000;
inline constexpr std::int64_t kMinLegCountMilli211 = 1000;
inline constexpr std::int64_t kMaxLegCountMilli211 = 20000;
inline constexpr std::int64_t kMinCrewCapacityMilliPersons211 = 1000;
inline constexpr std::int64_t kMaxCrewCapacityMilliPersons211 = 200000;
inline constexpr std::int64_t kMaxServiceRadiusMilliDm211 =
    1000000;
inline constexpr std::int64_t kMaxSchedulingLossShareMilliPermille211 = 200000;
inline constexpr std::int64_t kMaxLinkFlowMilliUnitsDay211 =
    1000000000;
inline constexpr std::int64_t kMaxSchedulingLossMilliUnitsDay211 = 1000000000;
inline constexpr std::int64_t
    kMaxOccupiedCourierMilliUnits211 = 1000000000000LL;
inline constexpr std::int64_t kMaxPickupStationServiceRadiusMilliDm211 = 30000;
inline constexpr std::int64_t kMaxSmartLockerStationServiceRadiusMilliDm211 =
    10000;
inline constexpr std::int64_t kMaxCrossBorderWarehouseSchedulingLossShareMilliPermille211 =
    40000;
inline constexpr std::int64_t kMinServiceReadinessShareMilliPermille211 = 100;
inline constexpr std::int64_t kMaxServiceReadinessShareMilliPermille211 =
    1000000;
inline constexpr std::int64_t kMaxServiceStageMilli211 = 5000;
inline constexpr std::int64_t kMaxSortingNeedMilliUnitsDay211 = 20000;
inline constexpr std::int64_t kMaxCourierNeedMilliUnitsDay211 = 24000;
// Low-grade threshold: service readiness share (milli
// permille) below this factor times the parcel_class
// sorting need (milli units/day) is CongestionRisk.
inline constexpr std::int64_t kCongestionPerSortingNeed211 = 20;
inline constexpr std::int64_t
    kCourierSaturationOccupancyPermille211 = 900;

enum class FacilityKind211 {
  SortingCenter,
  PostalBranch,
  CourierOutlet,
  PickupStation,
  ColdChainWarehouse,
  SameCityStation,
  CrossBorderWarehouse,
  SmartLockerStation,
};

inline const char* facility_kind_name211(FacilityKind211 facility_kind) {
  switch (facility_kind) {
    case FacilityKind211::SortingCenter: return "sorting_center";
    case FacilityKind211::PostalBranch: return "postal_branch";
    case FacilityKind211::CourierOutlet: return "courier_outlet";
    case FacilityKind211::PickupStation: return "pickup_station";
    case FacilityKind211::ColdChainWarehouse: return "cold_chain_warehouse";
    case FacilityKind211::SameCityStation: return "same_city_station";
    case FacilityKind211::CrossBorderWarehouse: return "cross_border_warehouse";
    case FacilityKind211::SmartLockerStation: return "smart_locker_station";
  }
  return "sorting_center";
}

// Window that defines a facility_kind. A facility
// authored outside its window is a
// FacilityKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct FacilityKindRange211 {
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

inline FacilityKindRange211 facility_kind_range211(
    FacilityKind211 facility_kind) {
  switch (facility_kind) {
    case FacilityKind211::SortingCenter:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case FacilityKind211::PostalBranch:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case FacilityKind211::CourierOutlet:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case FacilityKind211::PickupStation:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case FacilityKind211::ColdChainWarehouse:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case FacilityKind211::SameCityStation:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case FacilityKind211::CrossBorderWarehouse:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case FacilityKind211::SmartLockerStation:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind211 {
  SortingHall,
  IntakeGate,
  LoadingCurb,
  StorageHall,
  TransferLane,
  VehicleDock,
  ParcelBank,
  RouteBank,
};

inline const char* node_kind_name211(NodeKind211 kind) {
  switch (kind) {
    case NodeKind211::SortingHall: return "sorting_hall";
    case NodeKind211::IntakeGate: return "intake_gate";
    case NodeKind211::LoadingCurb:
      return "loading_curb";
    case NodeKind211::StorageHall: return "storage_hall";
    case NodeKind211::TransferLane: return "transfer_lane";
    case NodeKind211::VehicleDock: return "vehicle_dock";
    case NodeKind211::ParcelBank: return "parcel_bank";
    case NodeKind211::RouteBank: return "route_bank";
  }
  return "sorting_hall";
}

enum class LinkKind211 {
  ParcelRoute,
  CourierRoute,
  Connector,
  TrunkRoute,
  SortingRoute,
  AccessRoute,
};

inline const char* link_kind_name211(LinkKind211 kind) {
  switch (kind) {
    case LinkKind211::ParcelRoute: return "parcel_route";
    case LinkKind211::CourierRoute: return "courier_route";
    case LinkKind211::Connector: return "connector";
    case LinkKind211::TrunkRoute:
      return "trunk_route";
    case LinkKind211::SortingRoute:
      return "sorting_route";
    case LinkKind211::AccessRoute: return "access_route";
  }
  return "parcel_route";
}

enum class ChannelClass211 {
  OnDemandDelivery,
  CourierShuttle,
  FleetVehicle,
  CustomerAccess,
  ControlConsole,
  RemoteMonitoring,
};

inline const char* channel_class_name211(ChannelClass211 channel_class) {
  switch (channel_class) {
    case ChannelClass211::OnDemandDelivery: return "on_demand_delivery";
    case ChannelClass211::CourierShuttle: return "courier_shuttle";
    case ChannelClass211::FleetVehicle: return "fleet_vehicle";
    case ChannelClass211::CustomerAccess: return "customer_access";
    case ChannelClass211::ControlConsole: return "control_console";
    case ChannelClass211::RemoteMonitoring: return "remote_monitoring";
  }
  return "on_demand_delivery";
}

enum class ParcelClass211 {
  Empty,
  StandardParcel,
  ExpressParcel,
  PriorityParcel,
  BulkParcel,
  FragileParcel,
  ScheduledParcel,
  ReserveParcel,
};

inline const char* parcel_class_name211(ParcelClass211 parcel_class) {
  switch (parcel_class) {
    case ParcelClass211::Empty: return "empty";
    case ParcelClass211::StandardParcel: return "standard_parcel";
    case ParcelClass211::ExpressParcel: return "express_parcel";
    case ParcelClass211::PriorityParcel: return "priority_parcel";
    case ParcelClass211::BulkParcel: return "bulk_parcel";
    case ParcelClass211::FragileParcel: return "fragile_parcel";
    case ParcelClass211::ScheduledParcel: return "scheduled_parcel";
    case ParcelClass211::ReserveParcel: return "reserve_parcel";
  }
  return "empty";
}

enum class DiagnosticKind211 {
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
  CourierSaturationRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name211(
    DiagnosticKind211 kind) {
  switch (kind) {
    case DiagnosticKind211::DuplicateFacilityId:
      return "DuplicateFacilityId";
    case DiagnosticKind211::EmptyFacilityName:
      return "EmptyFacilityName";
    case DiagnosticKind211::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind211::FacilityKindConflict:
      return "FacilityKindConflict";
    case DiagnosticKind211::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind211::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind211::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind211::SchedulingLossConflict:
      return "SchedulingLossConflict";
    case DiagnosticKind211::ResourceImbalance:
      return "ResourceImbalance";
    case DiagnosticKind211::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind211::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind211::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind211::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind211::CongestionRisk:
      return "CongestionRisk";
    case DiagnosticKind211::CourierSaturationRisk:
      return "CourierSaturationRisk";
    case DiagnosticKind211::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err211(const char* name,
                          const std::string& detail) {
  return std::string("Courier211") + name + ":" + detail;
}
inline bool valid_id211(const std::string& id,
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
inline bool blank211(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free211(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp211(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node211 {
  std::string id;
  std::string name;
  NodeKind211 kind = NodeKind211::SortingHall;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t service_readiness_share_milli_permille = 10000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  // Signed net resource flow: positive vehicle_dock
  // response or route_bank release, negative parcel_class
  // uptake or route_bank filling, zero for
  // passive node kinds.
  std::int64_t net_resource_flow_milli_units_day = 0;
  // RouteBank only: assigned courier never above
  // route_bank capacity (CapacityExceeded).
  std::int64_t assigned_couriers_milli_units = 0;
  std::int64_t courier_capacity_milli_units = 0;
  // Authored parcel-class definition. Only an route_bank
  // or parcel_bank authors a non-empty parcel class;
  // every other node authors empty with zero stage
  // and needs.
  ParcelClass211 parcel_class = ParcelClass211::Empty;
  std::int64_t service_stage_milli = 0;
  std::int64_t sorting_need_milli_units_day = 0;
  std::int64_t courier_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node211& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           service_readiness_share_milli_permille == o.service_readiness_share_milli_permille &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           net_resource_flow_milli_units_day == o.net_resource_flow_milli_units_day &&
           assigned_couriers_milli_units ==
               o.assigned_couriers_milli_units &&
           courier_capacity_milli_units ==
               o.courier_capacity_milli_units &&
           parcel_class == o.parcel_class &&
           service_stage_milli == o.service_stage_milli &&
           sorting_need_milli_units_day ==
               o.sorting_need_milli_units_day &&
           courier_need_milli_units_day ==
               o.courier_need_milli_units_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link211 {
  std::string id;
  std::string name;
  LinkKind211 kind = LinkKind211::ParcelRoute;
  ChannelClass211 channel_class = ChannelClass211::OnDemandDelivery;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t leg_count_milli = 2000;
  std::int64_t crew_capacity_milli_persons = 70000;
  std::int64_t service_radius_milli_km = 35000;
  std::int64_t scheduling_loss_share_milli_permille = 20000;
  std::int64_t scheduling_flow_milli_units_day = 1000000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  std::int64_t scheduling_loss_milli_units_day = 20000;
  bool operator==(const Link211& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           channel_class == o.channel_class && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           leg_count_milli == o.leg_count_milli &&
           crew_capacity_milli_persons == o.crew_capacity_milli_persons &&
           service_radius_milli_km == o.service_radius_milli_km &&
           scheduling_loss_share_milli_permille == o.scheduling_loss_share_milli_permille &&
           scheduling_flow_milli_units_day == o.scheduling_flow_milli_units_day &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           scheduling_loss_milli_units_day == o.scheduling_loss_milli_units_day;
  }
};

struct Facility211 {
  std::string id;
  std::string name;
  FacilityKind211 kind = FacilityKind211::PostalBranch;
  std::int64_t catchment_span_milli_km = 10000;
  std::int64_t site_area_milli_m2 = 5000000;
  std::int64_t operational_power_milli_kw = 50000;
  std::int64_t daily_parcel_demand_milli_units = 60000000;
  // Authored daily capacity, milli units per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_service_capacity_milli_units = 120000000;
  std::int64_t resource_inbound_milli_units_day = 70000000;
  std::int64_t resource_outbound_milli_units_day = 60000000;
  std::int64_t resource_losses_milli_units_day = 10000000;
  std::int64_t availability_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node211> nodes;
  std::vector<Link211> links;
  const Node211* find_node(const std::string& node_id) const {
    for (const Node211& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link211* find_link(
      const std::string& link_id) const {
    for (const Link211& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Facility211& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           catchment_span_milli_km == o.catchment_span_milli_km &&
           site_area_milli_m2 == o.site_area_milli_m2 &&
           operational_power_milli_kw == o.operational_power_milli_kw &&
           daily_parcel_demand_milli_units ==
               o.daily_parcel_demand_milli_units &&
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

struct State211 {
  std::size_t capacity = 64;  // authored facility rows
  // Authored node / link bounds per facility.
  std::size_t max_nodes_per_facility = 128;
  std::size_t max_links_per_facility = 256;
  // Authored total-length bound per facility, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_facility = 100000000;
  std::vector<Facility211> facilities;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateFacilityId diagnostic, never used.
  const Facility211* find_facility(const std::string& id) const {
    for (const Facility211& facility : facilities)
      if (facility.id == id) return &facility;
    return nullptr;
  }
  bool operator==(const State211& o) const {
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

inline State211 make_default_state211() { return State211(); }

inline Node211 make_node211(
    const std::string& id, const std::string& name,
    NodeKind211 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t service_readiness_share_milli_permille,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t net_resource_flow_milli_units_day,
    std::int64_t assigned_couriers_milli_units = 0,
    std::int64_t courier_capacity_milli_units = 0) {
  Node211 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.service_readiness_share_milli_permille = service_readiness_share_milli_permille;
  node.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  node.net_resource_flow_milli_units_day = net_resource_flow_milli_units_day;
  node.assigned_couriers_milli_units = assigned_couriers_milli_units;
  node.courier_capacity_milli_units = courier_capacity_milli_units;
  if (kind == NodeKind211::RouteBank ||
      kind == NodeKind211::ParcelBank) {
    // Standard parcel-class definition for a parcel-bank
    // or route-bank authoring node; set_node211
    // authors it atomically when a different parcel
    // class is wanted.
    node.parcel_class = ParcelClass211::StandardParcel;
    node.service_stage_milli = 3000;
    node.sorting_need_milli_units_day = 5000;
    node.courier_need_milli_units_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link211 make_link211(
    const std::string& id, const std::string& name,
    LinkKind211 kind, ChannelClass211 channel_class,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t leg_count_milli, std::int64_t crew_capacity_milli_persons,
    std::int64_t service_radius_milli_km,
    std::int64_t scheduling_loss_share_milli_permille,
    std::int64_t scheduling_flow_milli_units_day,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t scheduling_loss_milli_units_day) {
  Link211 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.channel_class = channel_class;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.leg_count_milli = leg_count_milli;
  link.crew_capacity_milli_persons = crew_capacity_milli_persons;
  link.service_radius_milli_km = service_radius_milli_km;
  link.scheduling_loss_share_milli_permille = scheduling_loss_share_milli_permille;
  link.scheduling_flow_milli_units_day = scheduling_flow_milli_units_day;
  link.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  link.scheduling_loss_milli_units_day = scheduling_loss_milli_units_day;
  return link;
}

inline Facility211 make_facility211(
    const std::string& id, const std::string& name,
    FacilityKind211 kind, std::int64_t catchment_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t operational_power_milli_kw,
    std::int64_t daily_parcel_demand_milli_units,
    std::int64_t daily_service_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Facility211 facility;
  facility.id = id;
  facility.name = name;
  facility.kind = kind;
  facility.catchment_span_milli_km = catchment_span_milli_km;
  facility.site_area_milli_m2 = site_area_milli_m2;
  facility.operational_power_milli_kw = operational_power_milli_kw;
  facility.daily_parcel_demand_milli_units =
      daily_parcel_demand_milli_units;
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
inline std::vector<const Node211*> distinct_nodes211(
    const Facility211& facility) {
  std::vector<const Node211*> out;
  std::set<std::string> seen;
  for (const Node211& node : facility.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link211*> distinct_links211(
    const Facility211& facility) {
  std::vector<const Link211*> out;
  std::set<std::string> seen;
  for (const Link211& link : facility.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree211(const Facility211& facility,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node211* node : distinct_nodes211(facility))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link211* link :
       distinct_links211(facility)) {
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
inline std::size_t component_count211(
    const Facility211& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node211* node : distinct_nodes211(facility))
    node_ids.insert(node->id);
  for (const Link211* link :
       distinct_links211(facility)) {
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

inline std::size_t node_kind_count211(const Facility211& facility,
                                      NodeKind211 kind) {
  std::size_t count = 0;
  for (const Node211* node : distinct_nodes211(facility))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count211(
    const Facility211& facility, LinkKind211 kind) {
  std::size_t count = 0;
  for (const Link211* link :
       distinct_links211(facility))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count211(
    const Facility211& facility) {
  std::set<int> seen;
  for (const Node211* node : distinct_nodes211(facility))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count211(
    const Facility211& facility) {
  std::set<int> seen;
  for (const Link211* link :
       distinct_links211(facility))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_channel_class_count211(
    const Facility211& facility) {
  std::set<int> seen;
  for (const Link211* link :
       distinct_links211(facility))
    seen.insert(static_cast<int>(link->channel_class));
  return seen.size();
}

inline std::int64_t total_length211(
    const Facility211& facility) {
  std::int64_t total = 0;
  for (const Link211* link :
       distinct_links211(facility))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_scheduling_flow211(
    const Facility211& facility) {
  std::int64_t total = 0;
  for (const Link211* link :
       distinct_links211(facility))
    total += link->scheduling_flow_milli_units_day;
  return total;
}

inline std::int64_t total_link_scheduling_capacity211(
    const Facility211& facility) {
  std::int64_t total = 0;
  for (const Link211* link :
       distinct_links211(facility))
    total += link->scheduling_capacity_milli_units_day;
  return total;
}

// Mean link service radius, milli km; zero with
// no links.
inline std::int64_t mean_service_radius211(
    const Facility211& facility) {
  const std::size_t count = distinct_links211(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link211* link :
       distinct_links211(facility))
    total += link->service_radius_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_leg_count211(
    const Facility211& facility) {
  const std::size_t count = distinct_links211(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link211* link :
       distinct_links211(facility))
    total += link->leg_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// ParcelClass inbound minus resource outbound minus resource losses
// losses,
// milli units per day; zero is exact authored
// resource conservation.
inline std::int64_t resource_residual211(
    const Facility211& facility) {
  return facility.resource_inbound_milli_units_day -
         facility.resource_outbound_milli_units_day -
         facility.resource_losses_milli_units_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille211(
    const Facility211& facility) {
  if (facility.daily_service_capacity_milli_units <= 0) return 0;
  return facility.daily_parcel_demand_milli_units * 1000 /
         facility.daily_service_capacity_milli_units;
}

// Authored scheduling_loss at the authored sorting_hall and scheduling_loss
// share, milli units/day: scheduling_flow_milli_units_day *
// scheduling_loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored scheduling_loss is returned so no
// scheduling_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_scheduling_loss211(const Link211& link) {
  if (link.scheduling_flow_milli_units_day < 0 ||
      link.scheduling_flow_milli_units_day > kMaxLinkFlowMilliUnitsDay211 ||
      link.scheduling_loss_share_milli_permille < 0 ||
      link.scheduling_loss_share_milli_permille >
          kMaxSchedulingLossShareMilliPermille211)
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
inline std::int64_t connectivity_permille211(
    const Facility211& facility) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links211(facility).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count211(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count211(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_channel_class_count211(facility)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count211(facility);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille211(
    const Facility211& facility) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille211(facility) / 2);
  const std::int64_t score =
      connectivity_permille211(facility) - penalty;
  return score < 0 ? 0 : score;
}

// Mea service stage over distinct parcel-bank /
// route-bank authoring nodes, milli stages; zero
// with no authoring node.
inline std::int64_t mean_service_stage211(
    const Facility211& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node211* node : distinct_nodes211(facility))
    if (node->kind == NodeKind211::RouteBank ||
        node->kind == NodeKind211::ParcelBank) {
      total += node->service_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock sorting need over distinct
// route-bank / route-bank authoring nodes, milli
// units/day.
inline std::int64_t total_sorting_need211(
    const Facility211& facility) {
  std::int64_t total = 0;
  for (const Node211* node : distinct_nodes211(facility))
    if (node->kind == NodeKind211::RouteBank ||
        node->kind == NodeKind211::ParcelBank)
      total += node->sorting_need_milli_units_day;
  return total;
}

// Mean courier need over distinct parcel-bank /
// route-bank authoring nodes, milli units/day;
// zero with no authoring node.
inline std::int64_t mean_courier_need211(
    const Facility211& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node211* node : distinct_nodes211(facility))
    if (node->kind == NodeKind211::RouteBank ||
        node->kind == NodeKind211::ParcelBank) {
      total += node->courier_need_milli_units_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state211(const State211& state) {
  if (!state.authored_only)
    return detail::err211("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxFacilitys211)
    return detail::err211(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_facility < 1 ||
      state.max_nodes_per_facility > kMaxNodesPerFacility211)
    return detail::err211(
        "MaxNodesInvalid",
        "max_nodes_per_facility=" +
            std::to_string(state.max_nodes_per_facility));
  if (state.max_links_per_facility < 1 ||
      state.max_links_per_facility >
          kMaxLinksPerFacility211)
    return detail::err211(
        "MaxLinksInvalid",
        "max_links_per_facility=" +
            std::to_string(state.max_links_per_facility));
  if (state.max_total_length_per_facility < 1 ||
      state.max_total_length_per_facility > 4000000000000LL)
    return detail::err211(
        "MaxTotalLengthInvalid",
        "max_total_length_per_facility=" +
            std::to_string(state.max_total_length_per_facility));
  if (state.facilities.size() > kMaxFacilitys211)
    return detail::err211(
        "FacilityCountOverCap",
        "count=" + std::to_string(state.facilities.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Facility211& facility : state.facilities) {
    if (!detail::valid_id211(facility.id, kMaxIdLength211))
      return detail::err211("FacilityIdInvalid",
                            "id=" + facility.id);
    if (facility.name.size() > kMaxNameLength211 ||
        !detail::control_free211(facility.name))
      return detail::err211("FacilityNameInvalid",
                            "id=" + facility.id);
    if (!wide(facility.catchment_span_milli_km) ||
        !wide(facility.site_area_milli_m2) ||
        !wide(facility.operational_power_milli_kw) ||
        !wide(facility.daily_parcel_demand_milli_units) ||
        !wide(facility.daily_service_capacity_milli_units) ||
        !wide(facility.resource_inbound_milli_units_day) ||
        !wide(facility.resource_outbound_milli_units_day) ||
        !wide(facility.resource_losses_milli_units_day) ||
        !wide(facility.availability_share_milli_permille) ||
        !wide(facility.temperature_milli_c))
      return detail::err211("FacilityParameterInvalid",
                            "id=" + facility.id);
    if (facility.nodes.size() > kMaxNodesPerFacility211)
      return detail::err211(
          "NodeCountOverCap",
          "id=" + facility.id +
              ":count=" + std::to_string(facility.nodes.size()));
    for (const Node211& node : facility.nodes) {
      if (!detail::valid_id211(node.id, kMaxNodeIdLength211))
        return detail::err211(
            "NodeIdInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength211 ||
          !detail::control_free211(node.name))
        return detail::err211(
            "NodeNameInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.service_readiness_share_milli_permille) ||
          !wide(node.scheduling_capacity_milli_units_day) ||
          !wide(node.net_resource_flow_milli_units_day) ||
          !wide(node.assigned_couriers_milli_units) ||
          !wide(node.courier_capacity_milli_units) ||
          !wide(node.service_stage_milli) ||
          !wide(node.sorting_need_milli_units_day) ||
          !wide(node.courier_need_milli_units_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err211(
            "NodeParameterInvalid",
            "facility=" + facility.id + ":node=" + node.id);
    }
    if (facility.links.size() > kMaxLinksPerFacility211)
      return detail::err211(
          "LinkCountOverCap",
          "id=" + facility.id + ":count=" +
              std::to_string(facility.links.size()));
    for (const Link211& link : facility.links) {
      if (!detail::valid_id211(link.id, kMaxNodeIdLength211))
        return detail::err211(
            "LinkIdInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength211 ||
          !detail::control_free211(link.name))
        return detail::err211(
            "LinkNameInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (!detail::valid_id211(link.from_node,
                               kMaxNodeIdLength211) ||
          !detail::valid_id211(link.to_node,
                               kMaxNodeIdLength211))
        return detail::err211(
            "LinkNodeInvalid",
            "facility=" + facility.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.leg_count_milli) ||
          !wide(link.crew_capacity_milli_persons) ||
          !wide(link.service_radius_milli_km) ||
          !wide(link.scheduling_loss_share_milli_permille) ||
          !wide(link.scheduling_flow_milli_units_day) ||
          !wide(link.scheduling_capacity_milli_units_day) ||
          !wide(link.scheduling_loss_milli_units_day))
        return detail::err211(
            "LinkParameterInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic211 {
  DiagnosticKind211 kind =
      DiagnosticKind211::ParameterOutOfRange;
  std::string entity;     // facility / node / link / facilities
  std::string subject;    // facility id (or facilities)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // facility row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic211 make_diagnostic211(
    DiagnosticKind211 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic211 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err211(diagnostic_kind_name211(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain211 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain211> facility_domains211(
    const Facility211& facility) {
  std::vector<ParamDomain211> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain211 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("catchment_span_milli_km", facility.catchment_span_milli_km,
      kMinServiceSpanMilliKm211, kMaxServiceSpanMilliKm211);
  add("site_area_milli_m2", facility.site_area_milli_m2,
      1, kMaxSiteAreaMilliM2211);
  add("operational_power_milli_kw", facility.operational_power_milli_kw,
      0, kMaxOperatingPowerMilliKw211);
  add("daily_parcel_demand_milli_units",
      facility.daily_parcel_demand_milli_units, 0,
      kMaxDailyParcelMilliUnits211);
  add("daily_service_capacity_milli_units",
      facility.daily_service_capacity_milli_units, 0,
      kMaxDailyParcelMilliUnits211);
  add("resource_inbound_milli_units_day",
      facility.resource_inbound_milli_units_day, 0,
      kMaxParcelClassMilliUnitsDay211);
  add("resource_outbound_milli_units_day",
      facility.resource_outbound_milli_units_day, 0, kMaxParcelClassMilliUnitsDay211);
  add("resource_losses_milli_units_day",
      facility.resource_losses_milli_units_day, 0,
      kMaxParcelClassMilliUnitsDay211);
  add("availability_share_milli_permille",
      facility.availability_share_milli_permille, 0,
      kMaxAvailabilityShareMilliPermille211);
  add("temperature_milli_c", facility.temperature_milli_c,
      kMinTemperatureMilliC211, kMaxTemperatureMilliC211);
  return domains;
}
inline std::vector<ParamDomain211> node_domains211(
    const Node211& node) {
  std::vector<ParamDomain211> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain211 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM211,
      kMaxCoordinateMilliM211);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM211,
      kMaxCoordinateMilliM211);
  add("service_readiness_share_milli_permille",
      node.service_readiness_share_milli_permille,
      kMinServiceReadinessShareMilliPermille211,
      kMaxServiceReadinessShareMilliPermille211);
  add("scheduling_capacity_milli_units_day", node.scheduling_capacity_milli_units_day,
      0, kMaxNodeLineCapacityMilliUnitsDay211);
  add("net_resource_flow_milli_units_day", node.net_resource_flow_milli_units_day,
      -kMaxNetResourceFlowMilliUnitsDay211, kMaxNetResourceFlowMilliUnitsDay211);
  add("assigned_couriers_milli_units", node.assigned_couriers_milli_units,
      0, kMaxOccupiedCourierMilliUnits211);
  add("courier_capacity_milli_units",
      node.courier_capacity_milli_units, 0,
      kMaxOccupiedCourierMilliUnits211);
  add("service_stage_milli", node.service_stage_milli, 0,
      kMaxServiceStageMilli211);
  add("sorting_need_milli_units_day",
      node.sorting_need_milli_units_day, 0,
      kMaxSortingNeedMilliUnitsDay211);
  add("courier_need_milli_units_day",
      node.courier_need_milli_units_day, 0,
      kMaxCourierNeedMilliUnitsDay211);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC211, kMaxTemperatureMilliC211);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC211, kMaxTemperatureMilliC211);
  return domains;
}
inline std::vector<ParamDomain211> link_domains211(
    const Link211& link) {
  std::vector<ParamDomain211> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain211 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm211);
  add("leg_count_milli", link.leg_count_milli,
      kMinLegCountMilli211, kMaxLegCountMilli211);
  add("crew_capacity_milli_persons", link.crew_capacity_milli_persons, kMinCrewCapacityMilliPersons211,
      kMaxCrewCapacityMilliPersons211);
  add("service_radius_milli_km", link.service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm211);
  add("scheduling_loss_share_milli_permille",
      link.scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille211);
  add("scheduling_flow_milli_units_day", link.scheduling_flow_milli_units_day, 0,
      kMaxLinkFlowMilliUnitsDay211);
  add("scheduling_capacity_milli_units_day",
      link.scheduling_capacity_milli_units_day, 0,
      kMaxLinkFlowMilliUnitsDay211);
  add("scheduling_loss_milli_units_day", link.scheduling_loss_milli_units_day, 0,
      kMaxSchedulingLossMilliUnitsDay211);
  return domains;
}
// First facility_kind rule the facility breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string facility_kind_conflict211(
    const Facility211& facility, std::string* field) {
  const FacilityKindRange211 range =
      facility_kind_range211(facility.kind);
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
inline std::string link_conflict211(
    const Facility211& facility, const Link211& link,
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
  if (link.kind == LinkKind211::CourierRoute &&
      facility.kind != FacilityKind211::PostalBranch &&
      facility.kind != FacilityKind211::CourierOutlet &&
      facility.kind != FacilityKind211::ColdChainWarehouse &&
      facility.kind != FacilityKind211::SameCityStation)
    return conflict(
        "kind",
        std::string("kind=courier_route:facility_kind=") +
            facility_kind_name211(facility.kind) +
            ":expected=postal_branch_or_courier_outlet_or_"
            "cold_chain_warehouse_or_same_city_station");
  if (link.channel_class == ChannelClass211::ControlConsole &&
      facility.kind != FacilityKind211::CrossBorderWarehouse &&
      facility.kind != FacilityKind211::CourierOutlet &&
      facility.kind != FacilityKind211::ColdChainWarehouse)
    return conflict(
        "channel_class",
        std::string("channel_class=control_console:facility_kind=") +
            facility_kind_name211(facility.kind) +
            ":expected=cross_border_warehouse_or_courier_outlet_or_"
            "cold_chain_warehouse");
  if (facility.kind == FacilityKind211::CrossBorderWarehouse &&
      link.channel_class != ChannelClass211::ControlConsole)
    return conflict(
        "channel_class",
        std::string("channel_class=") +
            channel_class_name211(link.channel_class) +
            ":facility_kind=cross_border_warehouse:expected=control_console");
  if (facility.kind == FacilityKind211::PickupStation &&
      link.service_radius_milli_km >
          kMaxPickupStationServiceRadiusMilliDm211)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=pickup_station:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxPickupStationServiceRadiusMilliDm211));
  if (facility.kind == FacilityKind211::SmartLockerStation &&
      link.service_radius_milli_km >
          kMaxSmartLockerStationServiceRadiusMilliDm211)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=smart_locker_station:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxSmartLockerStationServiceRadiusMilliDm211));
  if (facility.kind == FacilityKind211::CrossBorderWarehouse &&
      link.scheduling_loss_share_milli_permille >
          kMaxCrossBorderWarehouseSchedulingLossShareMilliPermille211)
    return conflict(
        "scheduling_loss_share_milli_permille",
        "facility_kind=cross_border_warehouse:scheduling_loss_share_milli_permille=" +
            std::to_string(link.scheduling_loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxCrossBorderWarehouseSchedulingLossShareMilliPermille211));
  if (link.service_radius_milli_km >= 0 &&
      link.service_radius_milli_km <
          facility.catchment_span_milli_km &&
      facility.catchment_span_milli_km >=
          kMinServiceSpanMilliKm211 &&
      facility.catchment_span_milli_km <=
          kMaxServiceSpanMilliKm211)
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
  const Node211* from = facility.find_node(link.from_node);
  const Node211* to = facility.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind211::TrunkRoute &&
        from->kind != NodeKind211::LoadingCurb &&
        to->kind != NodeKind211::LoadingCurb)
      return conflict(
          "kind",
          "kind=trunk_route:from_kind=" +
              std::string(node_kind_name211(from->kind)) +
              ":to_kind=" + node_kind_name211(to->kind) +
              ":expected=loading_curb_node_at_an_end");
    if (link.kind == LinkKind211::SortingRoute &&
        from->kind != NodeKind211::StorageHall &&
        from->kind != NodeKind211::TransferLane &&
        to->kind != NodeKind211::StorageHall &&
        to->kind != NodeKind211::TransferLane)
      return conflict(
          "kind",
          "kind=sorting_route:from_kind=" +
              std::string(node_kind_name211(from->kind)) +
              ":to_kind=" + node_kind_name211(to->kind) +
              ":expected=storage_hall_or_transfer_lane_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored scheduling_loss disagrees with scheduling flow times
// scheduling-loss share; empty when it agrees within ten
// percent plus 1000 milli units/day.
inline std::string scheduling_loss_conflict211(
    const Link211& link, std::string* field) {
  const std::int64_t expected =
      expected_scheduling_loss211(link);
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
inline std::string link_signature211(
    const Link211& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name211(link.kind) + "|" +
         channel_class_name211(link.channel_class) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.leg_count_milli) + "|" +
         std::to_string(link.crew_capacity_milli_persons) + "|" +
         std::to_string(link.service_radius_milli_km) + "|" +
         std::to_string(link.scheduling_loss_share_milli_permille) + "|" +
         std::to_string(link.scheduling_flow_milli_units_day) + "|" +
         std::to_string(link.scheduling_capacity_milli_units_day) + "|" +
         std::to_string(link.scheduling_loss_milli_units_day);
}
}  // namespace detail

inline std::vector<Diagnostic211> diagnostics211(
    const State211& state) {
  std::vector<Diagnostic211> out;
  if (state.facilities.size() > state.capacity) {
    out.push_back(detail::make_diagnostic211(
        DiagnosticKind211::CapacityExceeded, "facilities",
        "facilities", "capacity", state.facilities.size(), 0,
        "facilities=" + std::to_string(state.facilities.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility211& facility = state.facilities[i];
    if (!seen_facilities.insert(facility.id).second) {
      out.push_back(detail::make_diagnostic211(
          DiagnosticKind211::DuplicateFacilityId, "facility",
          facility.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank211(facility.name)) {
      out.push_back(detail::make_diagnostic211(
          DiagnosticKind211::EmptyFacilityName, "facility",
          facility.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain211& domain :
         detail::facility_domains211(facility)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic211(
          DiagnosticKind211::ParameterOutOfRange, "facility",
          facility.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::facility_kind_conflict211(facility, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic211(
          DiagnosticKind211::FacilityKindConflict, "facility",
          facility.id, conflict_field, i, 0,
          std::string("facility_kind=") +
              facility_kind_name211(facility.kind) + ":" +
              conflict));
    }
    if (resource_residual211(facility) != 0) {
      out.push_back(detail::make_diagnostic211(
          DiagnosticKind211::ResourceImbalance, "facility",
          facility.id, "resource_inbound_milli_units_day", i, 0,
          "resource_inbound_milli_units_day=" +
              std::to_string(facility.resource_inbound_milli_units_day) +
              ":resource_outbound_milli_units_day=" +
              std::to_string(facility.resource_outbound_milli_units_day) +
              ":resource_losses_milli_units_day=" +
              std::to_string(
                  facility.resource_losses_milli_units_day) +
              ":residual=" +
              std::to_string(resource_residual211(facility)) +
              ":expected=resource_inbound_equals_outbound_plus_losses"));
    }
    if (facility.daily_parcel_demand_milli_units >
        facility.daily_service_capacity_milli_units) {
      out.push_back(detail::make_diagnostic211(
          DiagnosticKind211::CapacityExceeded, "facility",
          facility.id, "daily_service_capacity_milli_units", i, 0,
          "daily_parcel_demand_milli_units=" +
              std::to_string(
                  facility.daily_parcel_demand_milli_units) +
              ":daily_service_capacity_milli_units=" +
              std::to_string(
                  facility.daily_service_capacity_milli_units)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node211& node : facility.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node211& node = facility.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::DuplicateNodeId, "node",
            facility.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain211& domain :
           detail::node_domains211(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::ParameterOutOfRange, "node",
            facility.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree211(facility, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::IsolatedNode, "node", facility.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name211(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind211::IntakeGate &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=intake_gate:degree=" +
                std::to_string(degree) +
                ":expected=intake_gate_degree_one"));
      } else if (node.kind == NodeKind211::SortingHall &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=sorting_hall:degree=" +
                std::to_string(degree) +
                ":expected=scheduling_degree_at_least_two"));
      }
      // Net resource flow sign must agree with the node kind:
      // vehicle_dock >= 0, parcel_bank <= 0, passive
      // exactly 0, route_bank either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind211::VehicleDock &&
          node.kind != NodeKind211::ParcelBank &&
          node.kind != NodeKind211::RouteBank;
      if ((node.kind == NodeKind211::VehicleDock &&
           node.net_resource_flow_milli_units_day < 0) ||
          (node.kind == NodeKind211::ParcelBank &&
           node.net_resource_flow_milli_units_day > 0) ||
          (passive && node.net_resource_flow_milli_units_day != 0)) {
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::TopologyConflict, "node",
            facility.id, node.id + ":net_resource_flow_milli_units_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name211(node.kind) +
                ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":expected=net_flow_sign_matches_kind"));
      }
      if (node.net_resource_flow_milli_units_day >
              node.scheduling_capacity_milli_units_day ||
          node.net_resource_flow_milli_units_day <
              -node.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::CapacityExceeded, "node",
            facility.id, node.id + ":scheduling_capacity_milli_units_day",
            i, s,
            "node=" + node.id + ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":scheduling_capacity_milli_units_day=" +
                std::to_string(node.scheduling_capacity_milli_units_day)));
      }
      if (node.kind != NodeKind211::RouteBank &&
          (node.assigned_couriers_milli_units != 0 ||
           node.courier_capacity_milli_units != 0)) {
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::TopologyConflict, "node",
            facility.id, node.id + ":assigned_couriers_milli_units",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name211(node.kind) +
                ":assigned_couriers_milli_units=" +
                std::to_string(node.assigned_couriers_milli_units) +
                ":courier_capacity_milli_units=" +
                std::to_string(
                    node.courier_capacity_milli_units) +
                ":expected=route_bank_node_only"));
      }
      if (node.kind == NodeKind211::RouteBank &&
          node.net_resource_flow_milli_units_day != 0 &&
          node.courier_capacity_milli_units == 0) {
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::TopologyConflict, "node",
            facility.id, node.id + ":courier_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":kind=route_bank:net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":courier_capacity_milli_units=0"
                ":expected=courier_capacity_for_net_flow"));
      }
      if (node.assigned_couriers_milli_units >
          node.courier_capacity_milli_units) {
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::CapacityExceeded, "node",
            facility.id, node.id + ":courier_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":assigned_couriers_milli_units=" +
                std::to_string(node.assigned_couriers_milli_units) +
                ":courier_capacity_milli_units=" +
                std::to_string(
                    node.courier_capacity_milli_units)));
      }
      // ParcelClass definition agreement, congestion,
      // courier_saturation and temperature window. Only
      // route_bank / parcel_bank author a parcel class.
      const bool authoring =
          node.kind == NodeKind211::RouteBank ||
          node.kind == NodeKind211::ParcelBank;
      if ((authoring && node.parcel_class == ParcelClass211::Empty) ||
          (!authoring && node.parcel_class != ParcelClass211::Empty) ||
          (authoring &&
           (node.service_stage_milli < 1000 ||
            node.sorting_need_milli_units_day <= 0 ||
            node.courier_need_milli_units_day <= 0)) ||
          (!authoring &&
           (node.service_stage_milli != 0 ||
            node.sorting_need_milli_units_day != 0 ||
            node.courier_need_milli_units_day != 0))) {
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::TopologyConflict, "node",
            facility.id, node.id + ":parcel_class", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name211(node.kind) +
                ":parcel_class=" + parcel_class_name211(node.parcel_class) +
                ":service_stage_milli=" +
                std::to_string(node.service_stage_milli) +
                ":sorting_need_milli_units_day=" +
                std::to_string(
                    node.sorting_need_milli_units_day) +
                ":courier_need_milli_units_day=" +
                std::to_string(
                    node.courier_need_milli_units_day) +
                ":expected=parcel_class_definition_matches_kind"));
      }
      if (authoring && node.parcel_class != ParcelClass211::Empty &&
          node.sorting_need_milli_units_day > 0 &&
          node.service_readiness_share_milli_permille <
              node.sorting_need_milli_units_day *
                  kCongestionPerSortingNeed211) {
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::CongestionRisk, "node", facility.id,
            node.id + ":service_readiness_share_milli_permille", i, s,
            "node=" + node.id +
                ":parcel_class=" + parcel_class_name211(node.parcel_class) +
                ":service_readiness_share_milli_permille=" +
                std::to_string(
                    node.service_readiness_share_milli_permille) +
                ":sorting_need_milli_units_day=" +
                std::to_string(
                    node.sorting_need_milli_units_day) +
                ":expected=service_readiness_share_at_least_twenty_per_"
                "sorting_need"));
      }
      // CourierSaturation: assigned couriers above 900 permille
      // of courier capacity; express_parcel parcel_class and
      // cross_border_warehouse facilities are exempt.
      if (node.kind == NodeKind211::RouteBank &&
          node.parcel_class != ParcelClass211::Empty &&
          node.parcel_class != ParcelClass211::ExpressParcel &&
          facility.kind != FacilityKind211::CrossBorderWarehouse &&
          node.courier_capacity_milli_units > 0 &&
          node.assigned_couriers_milli_units * 1000 >
              kCourierSaturationOccupancyPermille211 *
                  node.courier_capacity_milli_units) {
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::CourierSaturationRisk, "node", facility.id,
            node.id + ":assigned_couriers_milli_units", i, s,
            "node=" + node.id +
                ":parcel_class=" + parcel_class_name211(node.parcel_class) +
                ":assigned_couriers_milli_units=" +
                std::to_string(node.assigned_couriers_milli_units) +
                ":courier_capacity_milli_units=" +
                std::to_string(
                    node.courier_capacity_milli_units) +
                ":expected=stored_at_most_900_permille_of_"
                "courier_capacity_or_express_parcel_or_"
                "cross_border_warehouse_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (authoring && node.parcel_class != ParcelClass211::Empty &&
           (facility.temperature_milli_c <
                node.temp_min_milli_c ||
            facility.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::TemperatureConflict, "node",
            facility.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":parcel_class=" + parcel_class_name211(node.parcel_class) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":facility_temperature_milli_c=" +
                std::to_string(facility.temperature_milli_c) +
                ":expected=ambient_inside_parcel_class_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link211& link = facility.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::DuplicateLink, "link",
            facility.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature211(link))
               .second) {
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::DuplicateLink, "link",
            facility.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain211& domain :
           detail::link_domains211(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::ParameterOutOfRange, "link",
            facility.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict211(facility, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::TopologyConflict, "link",
            facility.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::scheduling_loss_conflict211(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::SchedulingLossConflict, "link",
            facility.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.scheduling_flow_milli_units_day >
          link.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::CapacityExceeded, "link",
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
        out.push_back(detail::make_diagnostic211(
            DiagnosticKind211::DanglingNode, "link",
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
    const std::size_t components = component_count211(facility);
    if (components > 1) {
      out.push_back(detail::make_diagnostic211(
          DiagnosticKind211::DisconnectedComponent, "facility",
          facility.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (facility.nodes.size() > state.max_nodes_per_facility) {
      out.push_back(detail::make_diagnostic211(
          DiagnosticKind211::CapacityExceeded, "facility",
          facility.id, "nodes", i, facility.nodes.size(),
          "nodes=" + std::to_string(facility.nodes.size()) +
              ":max_nodes_per_facility=" +
              std::to_string(state.max_nodes_per_facility)));
    }
    if (facility.links.size() >
        state.max_links_per_facility) {
      out.push_back(detail::make_diagnostic211(
          DiagnosticKind211::CapacityExceeded, "facility",
          facility.id, "links", i, facility.links.size(),
          "links=" +
              std::to_string(facility.links.size()) +
              ":max_links_per_facility=" +
              std::to_string(state.max_links_per_facility)));
    }
    const std::int64_t total = total_length211(facility);
    if (total > state.max_total_length_per_facility) {
      out.push_back(detail::make_diagnostic211(
          DiagnosticKind211::CapacityExceeded, "facility",
          facility.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_facility=" +
              std::to_string(state.max_total_length_per_facility)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count211(const State211& state) {
  return diagnostics211(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, facility_kind conflict, sorting_hall imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason211(
    const State211& state, const std::string& facility_id) {
  std::size_t rows = 0;
  for (const Facility211& row : state.facilities)
    if (row.id == facility_id) ++rows;
  if (rows > 1) return "DuplicateFacilityId";
  for (const Diagnostic211& diagnostic :
       diagnostics211(state)) {
    if (diagnostic.subject != facility_id) continue;
    if (diagnostic.kind == DiagnosticKind211::EmptyFacilityName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind211::DuplicateFacilityId)
      continue;
    return diagnostic_kind_name211(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct FacilityEvaluation211 {
  std::string facility_id;
  bool known = false;
  bool withheld = true;
  FacilityKind211 kind = FacilityKind211::PostalBranch;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t scheduling_count = 0;
  std::size_t vehicle_dock_count = 0;
  std::size_t parcel_bank_count = 0;
  std::size_t route_bank_count = 0;
  std::int64_t total_net_resource_flow_milli_units_day = 0;
  std::int64_t total_assigned_couriers_milli_units = 0;
  std::int64_t total_courier_capacity_milli_units = 0;
  std::int64_t case_fill_permille = 0;
  std::int64_t mean_service_stage_milli = 0;
  std::int64_t total_sorting_need_milli_units_day = 0;
  std::int64_t mean_courier_need_milli_units_day = 0;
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

inline FacilityEvaluation211 evaluate_facility211(
    const State211& state, const std::string& facility_id) {
  FacilityEvaluation211 evaluation;
  evaluation.facility_id = facility_id;
  const Facility211* facility = state.find_facility(facility_id);
  if (facility == nullptr) {
    evaluation.status = detail::err211(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=UnknownFacility");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = facility->kind;
  evaluation.node_count = distinct_nodes211(*facility).size();
  evaluation.link_count =
      distinct_links211(*facility).size();
  evaluation.component_count = component_count211(*facility);
  evaluation.scheduling_count =
      node_kind_count211(*facility, NodeKind211::SortingHall);
  evaluation.vehicle_dock_count =
      node_kind_count211(*facility, NodeKind211::VehicleDock);
  evaluation.parcel_bank_count =
      node_kind_count211(*facility, NodeKind211::ParcelBank);
  evaluation.route_bank_count =
      node_kind_count211(*facility, NodeKind211::RouteBank);
  for (const Node211* node : distinct_nodes211(*facility)) {
    evaluation.total_net_resource_flow_milli_units_day +=
        node->net_resource_flow_milli_units_day;
    evaluation.total_assigned_couriers_milli_units +=
        node->assigned_couriers_milli_units;
    evaluation.total_courier_capacity_milli_units +=
        node->courier_capacity_milli_units;
  }
  if (evaluation.total_courier_capacity_milli_units > 0)
    evaluation.case_fill_permille =
        evaluation.total_assigned_couriers_milli_units * 1000 /
        evaluation.total_courier_capacity_milli_units;
  evaluation.mean_service_stage_milli =
      mean_service_stage211(*facility);
  evaluation.total_sorting_need_milli_units_day =
      total_sorting_need211(*facility);
  evaluation.mean_courier_need_milli_units_day =
      mean_courier_need211(*facility);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count211(*facility);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count211(*facility);
  evaluation.distinct_channel_class_count =
      distinct_channel_class_count211(*facility);
  evaluation.total_length_milli_km = total_length211(*facility);
  evaluation.total_link_scheduling_flow_milli_units_day =
      total_link_scheduling_flow211(*facility);
  evaluation.total_link_scheduling_capacity_milli_units_day =
      total_link_scheduling_capacity211(*facility);
  evaluation.mean_service_radius_milli_km =
      mean_service_radius211(*facility);
  evaluation.mean_leg_count_milli =
      mean_leg_count211(*facility);
  evaluation.resource_residual_milli_units_day =
      resource_residual211(*facility);
  evaluation.demand_ratio_permille =
      demand_ratio_permille211(*facility);
  evaluation.connectivity_permille =
      connectivity_permille211(*facility);
  evaluation.health_permille = health_permille211(*facility);
  const std::string reason =
      detail::withheld_reason211(state, facility_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err211(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct FacilityRow211 {
  std::string facility_id;
  std::string name;
  std::string kind;
  std::int64_t site_area_milli_m2 = 0;
  std::int64_t operational_power_milli_kw = 0;
  std::int64_t daily_parcel_demand_milli_units = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t parcel_bank_count = 0;
  std::int64_t mean_service_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<FacilityRow211> facility_rows211(
    const State211& state) {
  const std::vector<Diagnostic211> diagnostics =
      diagnostics211(state);
  std::vector<FacilityRow211> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility211& facility = state.facilities[i];
    FacilityRow211 row;
    row.facility_id = facility.id;
    row.name = facility.name;
    row.kind = facility_kind_name211(facility.kind);
    row.site_area_milli_m2 = facility.site_area_milli_m2;
    row.operational_power_milli_kw = facility.operational_power_milli_kw;
    row.daily_parcel_demand_milli_units =
        facility.daily_parcel_demand_milli_units;
    row.node_count = distinct_nodes211(facility).size();
    row.link_count = distinct_links211(facility).size();
    row.parcel_bank_count =
        node_kind_count211(facility, NodeKind211::ParcelBank);
    row.mean_service_stage_milli =
        mean_service_stage211(facility);
    row.connectivity_permille =
        connectivity_permille211(facility);
    row.demand_ratio_permille =
        demand_ratio_permille211(facility);
    row.status = "ok";
    for (const Diagnostic211& diagnostic : diagnostics) {
      if (diagnostic.subject == facility.id &&
          diagnostic.index == i &&
          diagnostic.entity != "facilities") {
        row.status = diagnostic_kind_name211(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(facility.id).second && row.status == "ok")
      row.status = "DuplicateFacilityId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow211 {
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

inline std::vector<LinkRow211> link_rows211(
    const State211& state) {
  const std::vector<Diagnostic211> diagnostics =
      diagnostics211(state);
  std::vector<LinkRow211> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility211& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link211& link = facility.links[s];
      LinkRow211 row;
      row.facility_id = facility.id;
      row.link_id = link.id;
      row.kind = link_kind_name211(link.kind);
      row.channel_class = channel_class_name211(link.channel_class);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.service_radius_milli_km = link.service_radius_milli_km;
      row.scheduling_flow_milli_units_day = link.scheduling_flow_milli_units_day;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic211& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name211(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow211 {
  std::string facility_id;
  std::string node_id;
  std::string kind;
  std::string parcel_class;
  std::int64_t service_stage_milli = 0;
  std::int64_t service_readiness_share_milli_permille = 0;
  std::int64_t sorting_need_milli_units_day = 0;
  std::int64_t courier_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow211> node_rows211(
    const State211& state) {
  const std::vector<Diagnostic211> diagnostics =
      diagnostics211(state);
  std::vector<NodeRow211> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility211& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node211& node = facility.nodes[s];
      NodeRow211 row;
      row.facility_id = facility.id;
      row.node_id = node.id;
      row.kind = node_kind_name211(node.kind);
      row.parcel_class = parcel_class_name211(node.parcel_class);
      row.service_stage_milli = node.service_stage_milli;
      row.service_readiness_share_milli_permille =
          node.service_readiness_share_milli_permille;
      row.sorting_need_milli_units_day =
          node.sorting_need_milli_units_day;
      row.courier_need_milli_units_day =
          node.courier_need_milli_units_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic211& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name211(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary211 {
  std::size_t facility_count = 0;
  std::size_t distinct_facility_count = 0;
  std::size_t node_count = 0;     // distinct facilities/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct facilities (a
  // withheld facility still contributes its authored
  // numbers here, as in road167; the per-facility
  // evaluation is what withholds).
  std::int64_t total_daily_parcel_demand_milli_units = 0;
  std::int64_t mean_daily_parcel_demand_milli_units = 0;
  std::int64_t total_site_area_milli_m2 = 0;
  std::int64_t mean_site_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_resource_outbound_milli_units_day = 0;
  std::int64_t total_resource_inbound_milli_units_day = 0;
  std::int64_t total_resource_losses_milli_units_day = 0;
  std::int64_t total_assigned_couriers_milli_units = 0;
  std::int64_t total_courier_capacity_milli_units = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t parcel_bank_count = 0;
  std::size_t route_bank_count = 0;
  std::int64_t mean_service_stage_milli = 0;
  std::int64_t total_sorting_need_milli_units_day = 0;
  std::size_t withheld_facility_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t facility_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary211 summary211(const State211& state) {
  Summary211 summary;
  summary.facility_count = state.facilities.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t service_stage_sum = 0;
  std::set<std::string> seen;
  for (const Facility211& facility : state.facilities) {
    if (!seen.insert(facility.id).second) continue;
    ++summary.distinct_facility_count;
    summary.node_count += distinct_nodes211(facility).size();
    summary.link_count +=
        distinct_links211(facility).size();
    summary.total_daily_parcel_demand_milli_units +=
        facility.daily_parcel_demand_milli_units;
    summary.total_site_area_milli_m2 +=
        facility.site_area_milli_m2;
    summary.total_length_milli_km += total_length211(facility);
    summary.total_resource_outbound_milli_units_day +=
        facility.resource_outbound_milli_units_day;
    summary.total_resource_inbound_milli_units_day +=
        facility.resource_inbound_milli_units_day;
    summary.total_resource_losses_milli_units_day +=
        facility.resource_losses_milli_units_day;
    for (const Node211* node : distinct_nodes211(facility)) {
      summary.total_assigned_couriers_milli_units +=
          node->assigned_couriers_milli_units;
      summary.total_courier_capacity_milli_units +=
          node->courier_capacity_milli_units;
    }
    temperature_sum += facility.temperature_milli_c;
    connectivity_sum += connectivity_permille211(facility);
    summary.parcel_bank_count +=
        node_kind_count211(facility, NodeKind211::ParcelBank);
    summary.route_bank_count +=
        node_kind_count211(facility, NodeKind211::RouteBank);
    summary.total_sorting_need_milli_units_day +=
        total_sorting_need211(facility);
    for (const Node211* node : distinct_nodes211(facility))
      if (node->kind == NodeKind211::RouteBank ||
          node->kind == NodeKind211::ParcelBank)
        service_stage_sum += node->service_stage_milli;
    if (evaluate_facility211(state, facility.id).withheld)
      ++summary.withheld_facility_count;
  }
  if (summary.distinct_facility_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_facility_count);
    summary.mean_daily_parcel_demand_milli_units =
        summary.total_daily_parcel_demand_milli_units / distinct;
    summary.mean_site_area_milli_m2 =
        summary.total_site_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.route_bank_count +
          summary.parcel_bank_count >
      0)
    summary.mean_service_stage_milli =
        service_stage_sum /
        static_cast<std::int64_t>(summary.route_bank_count +
                                  summary.parcel_bank_count);
  const std::vector<Diagnostic211> diagnostics =
      diagnostics211(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic211& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind211::CapacityExceeded)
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
// on its parcel_route link (ParameterOutOfRange);
// windowless_courier_outlet authors an availability
// share under the courier_outlet window
// (FacilityKindConflict); imbalanced_postal_branch
// authors resource inbound above resource outbound
// plus resource losses (ResourceImbalance);
// dangling_postal_branch authors a access_route link
// into a node that does not
// exist (DanglingNode); disconnected_postal_branch
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_sorting_center row stands last
// (DuplicateFacilityId). north_sorting_center,
// coastal_postal_branch, harbor_courier_outlet,
// river_cold_chain_warehouse and cross_border_warehouse_site are clean.
// Known total daily parcel demand 380000000
// milli units, mean daily parcel demand 38000000,
// total site area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct facilities; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the availability share
// into the courier_outlet window, rebalances
// resource outbound to resource inbound minus resource losses
// losses, repoints the dangling access_route at
// the vehicle_dock node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten facilities, 60 nodes, 51 links,
// total length 219001 milli km, total
// resource outbound 390000000 milli units per day,
// mean connectivity 856 permille.
inline State211 make_demo_state211() {
  State211 state;
  state.capacity = 64;
  state.max_nodes_per_facility = 128;
  state.max_links_per_facility = 256;
  state.max_total_length_per_facility = 100000000;

  // Standard six-node / five-link facility:
  // vehicle_dock, transfer_lane, loading_curb,
  // parcel_bank, route_bank (standard_parcel parcel_class,
  // established service stage),
  // route_bank and intake_gate nodes; parcel_route,
  // trunk_route, courier_route (parcel_route outside
  // courier_route facility kinds), connector and
  // access_route links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, FacilityKind211 kind,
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
    Facility211 facility = make_facility211(
        id, id, kind, catchment_span, area, operational_power, demand,
        capacity, inbound, resource_outbound, resource_losses, availability_window,
        temperature);
    const bool courier_route_ok =
        kind == FacilityKind211::PostalBranch ||
        kind == FacilityKind211::CourierOutlet ||
        kind == FacilityKind211::ColdChainWarehouse ||
        kind == FacilityKind211::SameCityStation;
    const bool cross_border_warehouse = kind == FacilityKind211::CrossBorderWarehouse;
    const std::int64_t share = cross_border_warehouse ? 10000 : 20000;
    const std::int64_t scheduling_loss = 1000000 * share / 1000000;
    const ChannelClass211 main_channel_class =
        cross_border_warehouse ? ChannelClass211::ControlConsole
             : (kind == FacilityKind211::SortingCenter
                    ? ChannelClass211::FleetVehicle
                    : ChannelClass211::OnDemandDelivery);
    const ChannelClass211 connector_channel_class =
        cross_border_warehouse ? ChannelClass211::ControlConsole : ChannelClass211::FleetVehicle;
    facility.nodes.push_back(make_node211(
        "vehicle_dock_node", "VehicleDock", NodeKind211::VehicleDock,
        -12000000, 0, catchment_span, 5000000, 4000000));
    facility.nodes.push_back(make_node211(
        "transfer_lane_node", "TransferLane", NodeKind211::TransferLane,
        -4000000, 0, catchment_span, 6000000, 0));
    facility.nodes.push_back(make_node211(
        "loading_curb_node", "LoadingCurb",
        NodeKind211::LoadingCurb, 0, 0, catchment_span, 4000000, 0));
    facility.nodes.push_back(make_node211(
        "parcel_bank", "ParcelBank", NodeKind211::ParcelBank, 6000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node211(
        "route_bank_node", "RouteBank", NodeKind211::RouteBank,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    facility.nodes.push_back(make_node211(
        "intake_gate_node", "IntakeGate", NodeKind211::IntakeGate, 10000000,
        0, catchment_span, 1000000, 0));
    facility.links.push_back(make_link211(
        "inbound_resource", "Inbound resource route", LinkKind211::ParcelRoute,
        main_channel_class, "vehicle_dock_node", "transfer_lane_node", 12000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link211(
        "trunk_route", "Access link",
        LinkKind211::TrunkRoute,
        cross_border_warehouse ? ChannelClass211::ControlConsole : ChannelClass211::CourierShuttle,
        "transfer_lane_node", "loading_curb_node", 2000, 2000, 70000, catchment_span,
        share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link211(
        "parcel_bank_feed", "ParcelBank feed",
        courier_route_ok ? LinkKind211::CourierRoute : LinkKind211::ParcelRoute,
        main_channel_class, "loading_curb_node", "parcel_bank", 5000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link211(
        "route_bank_tie", "RouteBank connector", LinkKind211::Connector,
        connector_channel_class, "transfer_lane_node", "route_bank_node", 3000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link211(
        "intake_gate_access_route", "IntakeGate access_route link", LinkKind211::AccessRoute,
        cross_border_warehouse ? ChannelClass211::ControlConsole
             : (kind == FacilityKind211::SortingCenter
                    ? ChannelClass211::CustomerAccess
                    : ChannelClass211::OnDemandDelivery),
        "parcel_bank", "intake_gate_node", 1000, 2000, 70000, catchment_span,
        share, 1000000, 2000000, scheduling_loss));
    return facility;
  };

  Facility211 north = standard(
      "north_sorting_center", FacilityKind211::SortingCenter, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Facility211 city = standard(
      "coastal_postal_branch", FacilityKind211::PostalBranch, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Facility211 harbor = standard(
      "harbor_courier_outlet", FacilityKind211::CourierOutlet, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Facility211 river = standard(
      "river_cold_chain_warehouse", FacilityKind211::ColdChainWarehouse, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Facility211 cross_border_warehouse_site = standard(
      "cross_border_warehouse_site", FacilityKind211::CrossBorderWarehouse, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Facility211 broken = standard(
      "broken_main", FacilityKind211::PostalBranch, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Facility211 windowless = standard(
      "windowless_courier_outlet", FacilityKind211::CourierOutlet, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Facility211 imbalanced = standard(
      "imbalanced_postal_branch", FacilityKind211::PostalBranch,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Facility211 dangling = standard(
      "dangling_postal_branch", FacilityKind211::PostalBranch,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link211(
      "ghost_access_route", "Ghost access_route link", LinkKind211::AccessRoute,
      ChannelClass211::OnDemandDelivery, "transfer_lane_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Facility211 split = standard(
      "disconnected_postal_branch", FacilityKind211::PostalBranch,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: vehicle_dock/transfer_lane/loading_curb and
  // parcel_bank/route_bank/intake_gate (the
  // dangling facility carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "parcel_bank";
  split.links[2].to_node = "route_bank_node";
  split.links[3].from_node = "route_bank_node";
  split.links[3].to_node = "intake_gate_node";

  state.facilities.push_back(north);
  state.facilities.push_back(city);
  state.facilities.push_back(harbor);
  state.facilities.push_back(river);
  state.facilities.push_back(cross_border_warehouse_site);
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
inline bool safe_byte211(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text211(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte211(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text211(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte211(static_cast<unsigned char>(c)))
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
    if (safe_byte211(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines211(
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
inline std::vector<std::string> split_fields211(
    const std::string& link) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin <= link.size()) {
    const std::size_t space_at = link.find(' ', begin);
    if (space_at == std::string::npos) {
      fields.push_back(link.substr(begin));
      break;
    }
    fields.push_back(link.substr(begin, space_at - begin));
    begin = space_at + 1;
  }
  return fields;
}
inline bool field_value211(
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
inline bool parse_u64_211(const std::string& text,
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
inline bool parse_i64_211(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_211(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag211(const std::string& text, bool* out) {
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
inline std::string malformed211(const std::string& where) {
  return err211("Malformed", where);
}
inline bool facility_kind_from211(const std::string& name,
                             FacilityKind211* out) {
  const FacilityKind211 all[] = {
      FacilityKind211::SortingCenter,   FacilityKind211::PostalBranch,
      FacilityKind211::CourierOutlet, FacilityKind211::PickupStation,
      FacilityKind211::ColdChainWarehouse,     FacilityKind211::SameCityStation,
      FacilityKind211::CrossBorderWarehouse,    FacilityKind211::SmartLockerStation};
  for (FacilityKind211 value : all)
    if (name == facility_kind_name211(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from211(const std::string& name,
                              NodeKind211* out) {
  const NodeKind211 all[] = {
      NodeKind211::SortingHall,    NodeKind211::IntakeGate,
      NodeKind211::LoadingCurb,      NodeKind211::StorageHall,
      NodeKind211::TransferLane, NodeKind211::VehicleDock,
      NodeKind211::ParcelBank,      NodeKind211::RouteBank};
  for (NodeKind211 value : all)
    if (name == node_kind_name211(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from211(const std::string& name,
                                 LinkKind211* out) {
  const LinkKind211 all[] = {
      LinkKind211::ParcelRoute, LinkKind211::CourierRoute,
      LinkKind211::Connector, LinkKind211::TrunkRoute,
      LinkKind211::SortingRoute,   LinkKind211::AccessRoute};
  for (LinkKind211 value : all)
    if (name == link_kind_name211(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool channel_class_from211(const std::string& name,
                            ChannelClass211* out) {
  const ChannelClass211 all[] = {
      ChannelClass211::OnDemandDelivery, ChannelClass211::CourierShuttle,
      ChannelClass211::FleetVehicle,  ChannelClass211::CustomerAccess,
      ChannelClass211::ControlConsole,    ChannelClass211::RemoteMonitoring};
  for (ChannelClass211 value : all)
    if (name == channel_class_name211(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parcel_class_from211(const std::string& name,
                         ParcelClass211* out) {
  const ParcelClass211 all[] = {
      ParcelClass211::Empty,   ParcelClass211::StandardParcel,
      ParcelClass211::ExpressParcel,     ParcelClass211::PriorityParcel,
      ParcelClass211::BulkParcel,  ParcelClass211::FragileParcel,
      ParcelClass211::ScheduledParcel, ParcelClass211::ReserveParcel};
  for (ParcelClass211 value : all)
    if (name == parcel_class_name211(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link211(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed211(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_211(link.substr(prefix.size()), &parsed)) {
    *error = malformed211(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed211(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize211(const State211& state) {
  std::string out = "weftforge-courier211 1\n";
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
  for (const Facility211& facility : state.facilities) {
    out += "facility id=" + facility.id;
    out += " name=" + detail::encode_text211(facility.name);
    out += " facility_kind=";
    out += facility_kind_name211(facility.kind);
    out += " catchment_span_milli_km=" +
           std::to_string(facility.catchment_span_milli_km);
    out += " site_area_milli_m2=" +
           std::to_string(facility.site_area_milli_m2);
    out += " operational_power_milli_kw=" +
           std::to_string(facility.operational_power_milli_kw);
    out += " daily_parcel_demand_milli_units=" +
           std::to_string(facility.daily_parcel_demand_milli_units);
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
    for (const Node211& node : facility.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text211(node.name);
      out += " kind=";
      out += node_kind_name211(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " service_readiness_share_milli_permille=" +
             std::to_string(node.service_readiness_share_milli_permille);
      out += " scheduling_capacity_milli_units_day=" +
             std::to_string(node.scheduling_capacity_milli_units_day);
      out += " net_resource_flow_milli_units_day=" +
             std::to_string(node.net_resource_flow_milli_units_day);
      out += " assigned_couriers_milli_units=" +
             std::to_string(node.assigned_couriers_milli_units);
      out += " courier_capacity_milli_units=" +
             std::to_string(node.courier_capacity_milli_units);
      out += " parcel_class=";
      out += parcel_class_name211(node.parcel_class);
      out += " service_stage_milli=" +
             std::to_string(node.service_stage_milli);
      out += " sorting_need_milli_units_day=" +
             std::to_string(node.sorting_need_milli_units_day);
      out += " courier_need_milli_units_day=" +
             std::to_string(
                 node.courier_need_milli_units_day);
      out += " temp_min_milli_c=" +
             std::to_string(node.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(node.temp_max_milli_c);
      out += "\n";
    }
    for (const Link211& link : facility.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text211(link.name);
      out += " kind=";
      out += link_kind_name211(link.kind);
      out += " channel_class=";
      out += channel_class_name211(link.channel_class);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " leg_count_milli=" +
             std::to_string(link.leg_count_milli);
      out += " crew_capacity_milli_persons=" +
             std::to_string(link.crew_capacity_milli_persons);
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
inline std::string deserialize211(const std::string& text,
                                  State211* target) {
  if (target == nullptr)
    return detail::err211("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines211(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-courier211 1")
    return detail::malformed211("header");
  State211 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields211(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value211(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value211(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value211(fields, 3,
                                "max_nodes_per_facility",
                                &max_nodes) ||
        !detail::field_value211(fields, 4,
                                "max_links_per_facility",
                                &max_links) ||
        !detail::field_value211(
            fields, 5, "max_total_length_per_facility",
            &max_length))
      return detail::malformed211("settings");
    bool authored_only = false;
    if (!detail::parse_flag211(authored, &authored_only))
      return detail::malformed211("settings_authored_only");
    if (!authored_only)
      return detail::err211("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_211(capacity, &parsed) ||
        parsed > kMaxFacilitys211)
      return detail::malformed211("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_211(max_nodes, &parsed) ||
        parsed > kMaxNodesPerFacility211)
      return detail::malformed211("settings_max_nodes");
    candidate.max_nodes_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_211(max_links, &parsed) ||
        parsed > kMaxLinksPerFacility211)
      return detail::malformed211("settings_max_links");
    candidate.max_links_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_211(
            max_length, &candidate.max_total_length_per_facility))
      return detail::malformed211("settings_max_length");
  }
  std::size_t facility_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link211(next(), "facilities",
                                     kMaxFacilitys211,
                                     &facility_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < facility_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields211(next());
    if (fields.size() != 16 || fields[0] != "facility")
      return detail::malformed211("facility_shape");
    Facility211 facility;
    std::string value;
    if (!detail::field_value211(fields, 1, "id", &facility.id))
      return detail::malformed211("facility_id_field");
    if (!detail::field_value211(fields, 2, "name", &value) ||
        !detail::decode_text211(value, &facility.name))
      return detail::malformed211("facility_name_escape");
    if (!detail::field_value211(fields, 3, "facility_kind",
                                &value) ||
        !detail::facility_kind_from211(value, &facility.kind))
      return detail::malformed211("facility_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value211(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_211(value, out);
    };
    if (!number(4, "catchment_span_milli_km",
                &facility.catchment_span_milli_km))
      return detail::malformed211("facility_catchment_span");
    if (!number(5, "site_area_milli_m2",
                &facility.site_area_milli_m2))
      return detail::malformed211("facility_site_area");
    if (!number(6, "operational_power_milli_kw",
                &facility.operational_power_milli_kw))
      return detail::malformed211("facility_annual_operational_power");
    if (!number(7, "daily_parcel_demand_milli_units",
                &facility.daily_parcel_demand_milli_units))
      return detail::malformed211("facility_daily_parcel_demand");
    if (!number(8, "daily_service_capacity_milli_units",
                &facility.daily_service_capacity_milli_units))
      return detail::malformed211("facility_daily_service_capacity");
    if (!number(9, "resource_inbound_milli_units_day",
                &facility.resource_inbound_milli_units_day))
      return detail::malformed211("facility_resource_inbound");
    if (!number(10, "resource_outbound_milli_units_day",
                &facility.resource_outbound_milli_units_day))
      return detail::malformed211("facility_resource_outbound");
    if (!number(11, "resource_losses_milli_units_day",
                &facility.resource_losses_milli_units_day))
      return detail::malformed211("facility_resource_losses");
    if (!number(12, "availability_share_milli_permille",
                &facility.availability_share_milli_permille))
      return detail::malformed211("facility_availability_share");
    if (!number(13, "temperature_milli_c",
                &facility.temperature_milli_c))
      return detail::malformed211("facility_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value211(fields, 14, "nodes", &value) ||
        !detail::parse_u64_211(value, &node_count) ||
        node_count > kMaxNodesPerFacility211)
      return detail::malformed211("facility_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value211(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_211(value, &link_count) ||
        link_count > kMaxLinksPerFacility211)
      return detail::malformed211("facility_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields211(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed211("node_shape");
      Node211 node;
      if (!detail::field_value211(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed211("node_id_field");
      if (!detail::field_value211(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text211(value, &node.name))
        return detail::malformed211("node_name_escape");
      if (!detail::field_value211(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from211(value, &node.kind))
        return detail::malformed211("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value211(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_211(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed211("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed211("node_y");
      if (!node_number(6, "service_readiness_share_milli_permille",
                       &node.service_readiness_share_milli_permille))
        return detail::malformed211("node_service_readiness_share");
      if (!node_number(7, "scheduling_capacity_milli_units_day",
                       &node.scheduling_capacity_milli_units_day))
        return detail::malformed211("node_scheduling_capacity");
      if (!node_number(8, "net_resource_flow_milli_units_day",
                       &node.net_resource_flow_milli_units_day))
        return detail::malformed211("node_net_flow");
      if (!node_number(9, "assigned_couriers_milli_units",
                       &node.assigned_couriers_milli_units))
        return detail::malformed211("node_assigned_couriers");
      if (!node_number(10, "courier_capacity_milli_units",
                       &node.courier_capacity_milli_units))
        return detail::malformed211("node_courier_capacity");
      if (!detail::field_value211(node_fields, 11, "parcel_class",
                                  &value) ||
          !detail::parcel_class_from211(value, &node.parcel_class))
        return detail::malformed211("node_parcel_class");
      if (!node_number(12, "service_stage_milli",
                       &node.service_stage_milli))
        return detail::malformed211("node_service_stage");
      if (!node_number(13, "sorting_need_milli_units_day",
                       &node.sorting_need_milli_units_day))
        return detail::malformed211("node_sorting_need");
      if (!node_number(14, "courier_need_milli_units_day",
                       &node.courier_need_milli_units_day))
        return detail::malformed211("node_courier_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed211("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed211("node_temp_max");
      facility.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields211(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed211("link_shape");
      Link211 link;
      if (!detail::field_value211(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed211("link_id_field");
      if (!detail::field_value211(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text211(value, &link.name))
        return detail::malformed211("link_name_escape");
      if (!detail::field_value211(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from211(value, &link.kind))
        return detail::malformed211("link_kind");
      if (!detail::field_value211(link_fields, 4, "channel_class",
                                  &value) ||
          !detail::channel_class_from211(value, &link.channel_class))
        return detail::malformed211("link_channel_class");
      if (!detail::field_value211(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed211("link_from_node_field");
      if (!detail::field_value211(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed211("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value211(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_211(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed211("link_length");
      if (!link_number(8, "leg_count_milli",
                          &link.leg_count_milli))
        return detail::malformed211("link_leg_count");
      if (!link_number(9, "crew_capacity_milli_persons",
                          &link.crew_capacity_milli_persons))
        return detail::malformed211("link_section");
      if (!link_number(10, "service_radius_milli_km",
                          &link.service_radius_milli_km))
        return detail::malformed211("link_pressure_rating");
      if (!link_number(11, "scheduling_loss_share_milli_permille",
                          &link.scheduling_loss_share_milli_permille))
        return detail::malformed211("link_scheduling_loss_share");
      if (!link_number(12, "scheduling_flow_milli_units_day",
                          &link.scheduling_flow_milli_units_day))
        return detail::malformed211("link_flow");
      if (!link_number(13, "scheduling_capacity_milli_units_day",
                          &link.scheduling_capacity_milli_units_day))
        return detail::malformed211("link_scheduling_capacity");
      if (!link_number(14, "scheduling_loss_milli_units_day",
                          &link.scheduling_loss_milli_units_day))
        return detail::malformed211("link_scheduling_loss");
      facility.links.push_back(link);
    }
    candidate.facilities.push_back(facility);
  }
  if (next() != "end") return detail::malformed211("missing_end");
  if (at != links.size()) return detail::malformed211("trailing");
  const std::string error = validate_state211(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity211(
    const Diagnostic211& diagnostic) {
  return std::string(diagnostic_kind_name211(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit211(State211* state,
                             State211 candidate) {
  const std::string error = validate_state211(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic211& diagnostic : diagnostics211(*state))
    ++before[diagnostic_identity211(diagnostic)];
  for (const Diagnostic211& diagnostic :
       diagnostics211(candidate)) {
    const std::string identity =
        diagnostic_identity211(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err211("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Facility211* mutable_facility211(State211* state,
                                      const std::string& id) {
  for (Facility211& facility : state->facilities)
    if (facility.id == id) return &facility;
  return nullptr;
}
inline Node211* mutable_node211(Facility211* facility,
                                const std::string& node_id) {
  for (Node211& node : facility->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link211* mutable_link211(
    Facility211* facility, const std::string& link_id) {
  for (Link211& link : facility->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string facility_unknown211(const std::string& id) {
  return err211("FacilityUnknown", "facility=" + id);
}
inline std::string node_unknown211(const std::string& id,
                                   const std::string& node_id) {
  return err211("NodeUnknown",
                "facility=" + id + ":node=" + node_id);
}
inline std::string link_unknown211(
    const std::string& id, const std::string& link_id) {
  return err211("LinkUnknown",
                "facility=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_facility211(State211* state,
                                  const Facility211& facility) {
  if (state == nullptr)
    return detail::err211("NullTarget", "add_facility");
  State211 candidate = *state;
  candidate.facilities.push_back(facility);
  return detail::commit211(state, std::move(candidate));
}

inline std::string remove_facility211(State211* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err211("NullTarget", "remove_facility");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown211(id);
  State211 candidate = *state;
  candidate.facilities.erase(
      std::remove_if(candidate.facilities.begin(),
                     candidate.facilities.end(),
                     [&id](const Facility211& facility) {
                       return facility.id == id;
                     }),
      candidate.facilities.end());
  return detail::commit211(state, std::move(candidate));
}

inline std::string rename_facility_id211(
    State211* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err211("NullTarget", "rename_facility_id");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown211(id);
  State211 candidate = *state;
  detail::mutable_facility211(&candidate, id)->id = new_id;
  return detail::commit211(state, std::move(candidate));
}

inline std::string set_facility_name211(State211* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err211("NullTarget", "set_facility_name");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown211(id);
  State211 candidate = *state;
  detail::mutable_facility211(&candidate, id)->name = name;
  return detail::commit211(state, std::move(candidate));
}

// Facility kind and every facility parameter atomically,
// so no intermediate FacilityKindConflict or
// ResourceImbalance is created.
inline std::string set_facility_params211(
    State211* state, const std::string& id, FacilityKind211 kind,
    std::int64_t catchment_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t operational_power_milli_kw,
    std::int64_t daily_parcel_demand_milli_units,
    std::int64_t daily_service_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err211("NullTarget", "set_facility_params");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown211(id);
  State211 candidate = *state;
  Facility211* facility = detail::mutable_facility211(&candidate, id);
  facility->kind = kind;
  facility->catchment_span_milli_km = catchment_span_milli_km;
  facility->site_area_milli_m2 = site_area_milli_m2;
  facility->operational_power_milli_kw = operational_power_milli_kw;
  facility->daily_parcel_demand_milli_units =
      daily_parcel_demand_milli_units;
  facility->daily_service_capacity_milli_units =
      daily_service_capacity_milli_units;
  facility->resource_inbound_milli_units_day = resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day = resource_outbound_milli_units_day;
  facility->resource_losses_milli_units_day =
      resource_losses_milli_units_day;
  facility->availability_share_milli_permille =
      availability_share_milli_permille;
  facility->temperature_milli_c = temperature_milli_c;
  return detail::commit211(state, std::move(candidate));
}

inline std::string add_node211(State211* state,
                               const std::string& facility_id,
                               const Node211& node) {
  if (state == nullptr)
    return detail::err211("NullTarget", "add_node");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown211(facility_id);
  State211 candidate = *state;
  detail::mutable_facility211(&candidate, facility_id)
      ->nodes.push_back(node);
  return detail::commit211(state, std::move(candidate));
}

inline std::string remove_node211(State211* state,
                                  const std::string& facility_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err211("NullTarget", "remove_node");
  const Facility211* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown211(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown211(facility_id, node_id);
  State211 candidate = *state;
  Facility211* target =
      detail::mutable_facility211(&candidate, facility_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node211& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit211(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same facility, in the
// same candidate.
inline std::string rename_node_id211(
    State211* state, const std::string& facility_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err211("NullTarget", "rename_node_id");
  const Facility211* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown211(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown211(facility_id, node_id);
  State211 candidate = *state;
  Facility211* target =
      detail::mutable_facility211(&candidate, facility_id);
  detail::mutable_node211(target, node_id)->id = new_id;
  for (Link211& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit211(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node211(State211* state,
                               const std::string& facility_id,
                               const Node211& node) {
  if (state == nullptr)
    return detail::err211("NullTarget", "set_node");
  const Facility211* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown211(facility_id);
  if (facility->find_node(node.id) == nullptr)
    return detail::node_unknown211(facility_id, node.id);
  State211 candidate = *state;
  *detail::mutable_node211(
      detail::mutable_facility211(&candidate, facility_id),
      node.id) = node;
  return detail::commit211(state, std::move(candidate));
}

inline std::string add_link211(State211* state,
                                  const std::string& facility_id,
                                  const Link211& link) {
  if (state == nullptr)
    return detail::err211("NullTarget", "add_link");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown211(facility_id);
  State211 candidate = *state;
  detail::mutable_facility211(&candidate, facility_id)
      ->links.push_back(link);
  return detail::commit211(state, std::move(candidate));
}

inline std::string remove_link211(
    State211* state, const std::string& facility_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err211("NullTarget", "remove_link");
  const Facility211* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown211(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown211(facility_id, link_id);
  State211 candidate = *state;
  Facility211* target =
      detail::mutable_facility211(&candidate, facility_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link211& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit211(state, std::move(candidate));
}

inline std::string rename_link_id211(
    State211* state, const std::string& facility_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err211("NullTarget", "rename_link_id");
  const Facility211* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown211(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown211(facility_id, link_id);
  State211 candidate = *state;
  detail::mutable_link211(
      detail::mutable_facility211(&candidate, facility_id),
      link_id)
      ->id = new_id;
  return detail::commit211(state, std::move(candidate));
}

// Kind, channel_class, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or SchedulingLossConflict is
// created.
inline std::string set_link211(State211* state,
                                  const std::string& facility_id,
                                  const Link211& link) {
  if (state == nullptr)
    return detail::err211("NullTarget", "set_link");
  const Facility211* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown211(facility_id);
  if (facility->find_link(link.id) == nullptr)
    return detail::link_unknown211(facility_id, link.id);
  State211 candidate = *state;
  *detail::mutable_link211(
      detail::mutable_facility211(&candidate, facility_id),
      link.id) = link;
  return detail::commit211(state, std::move(candidate));
}

inline std::string swap_link211(State211* state,
                                   const std::string& facility_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err211("NullTarget", "swap_link");
  const Facility211* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown211(facility_id);
  if (facility->find_link(first_id) == nullptr)
    return detail::link_unknown211(facility_id, first_id);
  if (facility->find_link(second_id) == nullptr)
    return detail::link_unknown211(facility_id, second_id);
  State211 candidate = *state;
  Facility211* target =
      detail::mutable_facility211(&candidate, facility_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit211(state, std::move(candidate));
}

inline std::string set_capacity211(State211* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err211("NullTarget", "set_capacity");
  State211 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit211(state, std::move(candidate));
}

inline std::string set_limits211(
    State211* state, std::size_t max_nodes_per_facility,
    std::size_t max_links_per_facility,
    std::int64_t max_total_length_per_facility) {
  if (state == nullptr)
    return detail::err211("NullTarget", "set_limits");
  State211 candidate = *state;
  candidate.max_nodes_per_facility = max_nodes_per_facility;
  candidate.max_links_per_facility = max_links_per_facility;
  candidate.max_total_length_per_facility =
      max_total_length_per_facility;
  return detail::commit211(state, std::move(candidate));
}

inline std::string load_demo211(State211* state) {
  if (state == nullptr)
    return detail::err211("NullTarget", "load_demo");
  State211 candidate = make_demo_state211();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear211(State211* state) {
  if (state == nullptr)
    return detail::err211("NullTarget", "clear");
  State211 candidate = *state;
  candidate.facilities.clear();
  return detail::commit211(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a facility_kind clamp unbalancing sorting_hall, a
// link clamp breaking loss time, a connector
// landing on a intake_gate) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* facility_field211(
    Facility211* facility, const std::string& field) {
  if (field == "catchment_span_milli_km")
    return &facility->catchment_span_milli_km;
  if (field == "site_area_milli_m2")
    return &facility->site_area_milli_m2;
  if (field == "operational_power_milli_kw")
    return &facility->operational_power_milli_kw;
  if (field == "daily_parcel_demand_milli_units")
    return &facility->daily_parcel_demand_milli_units;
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
inline std::int64_t* node_field211(Node211* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "service_readiness_share_milli_permille")
    return &node->service_readiness_share_milli_permille;
  if (field == "scheduling_capacity_milli_units_day")
    return &node->scheduling_capacity_milli_units_day;
  if (field == "net_resource_flow_milli_units_day")
    return &node->net_resource_flow_milli_units_day;
  if (field == "assigned_couriers_milli_units")
    return &node->assigned_couriers_milli_units;
  if (field == "courier_capacity_milli_units")
    return &node->courier_capacity_milli_units;
  if (field == "service_stage_milli")
    return &node->service_stage_milli;
  if (field == "sorting_need_milli_units_day")
    return &node->sorting_need_milli_units_day;
  if (field == "courier_need_milli_units_day")
    return &node->courier_need_milli_units_day;
  if (field == "temp_min_milli_c")
    return &node->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &node->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* link_field211(
    Link211* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "leg_count_milli")
    return &link->leg_count_milli;
  if (field == "crew_capacity_milli_persons") return &link->crew_capacity_milli_persons;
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
// Rebalance authored parcel_class exactly: resource outbound
// use takes resource inbound minus resource losses;
// resource losses above resource inbound are trimmed to
// resource inbound with zero resource outbound.
inline void rebalance_parcel_class211(Facility211* facility) {
  facility->resource_inbound_milli_units_day = clamp211(
      facility->resource_inbound_milli_units_day, 0,
      kMaxParcelClassMilliUnitsDay211);
  facility->resource_losses_milli_units_day = clamp211(
      facility->resource_losses_milli_units_day, 0,
      kMaxParcelClassMilliUnitsDay211);
  if (facility->resource_losses_milli_units_day >
      facility->resource_inbound_milli_units_day)
    facility->resource_losses_milli_units_day =
        facility->resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day =
      facility->resource_inbound_milli_units_day -
      facility->resource_losses_milli_units_day;
}
// Clamp the facility_kind-window fields into the
// window, rebalance parcel_class, raise daily capacity
// to the authored daily demand and raise link
// service radiuss to a raised facility
// length,
// so a facility heal creates no FacilityKindConflict,
// ResourceImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_facility211(Facility211* facility) {
  const FacilityKindRange211 range =
      facility_kind_range211(facility->kind);
  facility->site_area_milli_m2 = clamp211(
      facility->site_area_milli_m2, range.area_lo,
      range.area_hi);
  facility->operational_power_milli_kw = clamp211(
      facility->operational_power_milli_kw, range.operational_power_lo,
      range.operational_power_hi);
  facility->availability_share_milli_permille = clamp211(
      facility->availability_share_milli_permille, range.availability_window_lo,
      range.availability_window_hi);
  facility->catchment_span_milli_km = clamp211(
      facility->catchment_span_milli_km, range.length_lo,
      range.length_hi);
  facility->temperature_milli_c = clamp211(
      facility->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_parcel_class211(facility);
  if (facility->daily_parcel_demand_milli_units >
      facility->daily_service_capacity_milli_units) {
    facility->daily_service_capacity_milli_units =
        std::min<std::int64_t>(
            kMaxDailyParcelMilliUnits211,
            facility->daily_parcel_demand_milli_units);
    if (facility->daily_parcel_demand_milli_units >
        facility->daily_service_capacity_milli_units)
      facility->daily_parcel_demand_milli_units =
          facility->daily_service_capacity_milli_units;
  }
  for (Link211& link : facility->links)
    if (link.service_radius_milli_km >= 0 &&
        link.service_radius_milli_km <
            facility->catchment_span_milli_km)
      link.service_radius_milli_km =
          facility->catchment_span_milli_km;
  // Widen parcel_class temperature windows to the
  // settled ambient temperature so a facility heal
  // creates no TemperatureConflict.
  for (Node211& node : facility->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if ((node.kind == NodeKind211::RouteBank ||
         node.kind == NodeKind211::ParcelBank) &&
        node.parcel_class != ParcelClass211::Empty) {
      if (facility->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = facility->temperature_milli_c;
      if (facility->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = facility->temperature_milli_c;
    }
  }
}
// Settle a node net resource flow / route_bank / parcel_class
// state: clamp domains, net resource flow sign matches
// the kind, net resource flow within scheduling capacity,
// assigned couriers only on an route_bank node and
// never above route_bank capacity, parcel-class definition
// matches the kind, service_readiness_share settled out
// of congestion and courier_saturation, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// CongestionRisk, CourierSaturationRisk or
// TemperatureConflict.
inline void settle_node211(
    Node211* node,
    FacilityKind211 facility_kind =
        FacilityKind211::PostalBranch) {
  node->x_milli_m = clamp211(node->x_milli_m,
                            -kMaxCoordinateMilliM211,
                            kMaxCoordinateMilliM211);
  node->y_milli_m = clamp211(node->y_milli_m,
                            -kMaxCoordinateMilliM211,
                            kMaxCoordinateMilliM211);
  node->service_readiness_share_milli_permille = clamp211(
      node->service_readiness_share_milli_permille,
      kMinServiceReadinessShareMilliPermille211,
      kMaxServiceReadinessShareMilliPermille211);
  node->scheduling_capacity_milli_units_day = clamp211(
      node->scheduling_capacity_milli_units_day, 0,
      kMaxNodeLineCapacityMilliUnitsDay211);
  node->net_resource_flow_milli_units_day = clamp211(
      node->net_resource_flow_milli_units_day, -kMaxNetResourceFlowMilliUnitsDay211,
      kMaxNetResourceFlowMilliUnitsDay211);
  node->assigned_couriers_milli_units = clamp211(
      node->assigned_couriers_milli_units, 0,
      kMaxOccupiedCourierMilliUnits211);
  node->courier_capacity_milli_units = clamp211(
      node->courier_capacity_milli_units, 0,
      kMaxOccupiedCourierMilliUnits211);
  if (node->kind == NodeKind211::VehicleDock &&
      node->net_resource_flow_milli_units_day < 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind == NodeKind211::ParcelBank &&
      node->net_resource_flow_milli_units_day > 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind != NodeKind211::VehicleDock &&
      node->kind != NodeKind211::ParcelBank &&
      node->kind != NodeKind211::RouteBank)
    node->net_resource_flow_milli_units_day = 0;
  node->net_resource_flow_milli_units_day = clamp211(
      node->net_resource_flow_milli_units_day, -node->scheduling_capacity_milli_units_day,
      node->scheduling_capacity_milli_units_day);
  if (node->kind != NodeKind211::RouteBank) {
    node->assigned_couriers_milli_units = 0;
    node->courier_capacity_milli_units = 0;
  } else {
    if (node->courier_capacity_milli_units <
        node->assigned_couriers_milli_units)
      node->courier_capacity_milli_units =
          node->assigned_couriers_milli_units;
    if (node->net_resource_flow_milli_units_day != 0 &&
        node->courier_capacity_milli_units == 0)
      node->courier_capacity_milli_units =
          node->net_resource_flow_milli_units_day > 0
              ? node->net_resource_flow_milli_units_day
              : -node->net_resource_flow_milli_units_day;
  }
  node->service_stage_milli = clamp211(
      node->service_stage_milli, 0, kMaxServiceStageMilli211);
  node->sorting_need_milli_units_day = clamp211(
      node->sorting_need_milli_units_day, 0,
      kMaxSortingNeedMilliUnitsDay211);
  node->courier_need_milli_units_day = clamp211(
      node->courier_need_milli_units_day, 0,
      kMaxCourierNeedMilliUnitsDay211);
  node->temp_min_milli_c = clamp211(
      node->temp_min_milli_c, kMinTemperatureMilliC211,
      kMaxTemperatureMilliC211);
  node->temp_max_milli_c = clamp211(
      node->temp_max_milli_c, kMinTemperatureMilliC211,
      kMaxTemperatureMilliC211);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind211::RouteBank ||
      node->kind == NodeKind211::ParcelBank) {
    if (node->parcel_class == ParcelClass211::Empty)
      node->parcel_class = ParcelClass211::StandardParcel;
    if (node->service_stage_milli < 1000)
      node->service_stage_milli = 3000;
    if (node->sorting_need_milli_units_day <= 0)
      node->sorting_need_milli_units_day = 5000;
    if (node->courier_need_milli_units_day <= 0)
      node->courier_need_milli_units_day = 8000;
    const std::int64_t congestion_floor =
        node->sorting_need_milli_units_day *
        kCongestionPerSortingNeed211;
    if (node->service_readiness_share_milli_permille < congestion_floor)
      node->service_readiness_share_milli_permille = congestion_floor;
    if (node->kind == NodeKind211::RouteBank &&
        node->parcel_class != ParcelClass211::ExpressParcel &&
        facility_kind != FacilityKind211::CrossBorderWarehouse &&
        node->courier_capacity_milli_units > 0 &&
        node->assigned_couriers_milli_units * 1000 >
            kCourierSaturationOccupancyPermille211 *
                node->courier_capacity_milli_units)
      node->assigned_couriers_milli_units =
          kCourierSaturationOccupancyPermille211 *
              node->courier_capacity_milli_units / 1000;
  } else {
    node->parcel_class = ParcelClass211::Empty;
    node->service_stage_milli = 0;
    node->sorting_need_milli_units_day = 0;
    node->courier_need_milli_units_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// intake_gate), excluding the given id; "" when none.
inline std::string anchor_node211(const Facility211& facility,
                                  const std::string& exclude) {
  for (const Node211* node : distinct_nodes211(facility))
    if (node->id != exclude &&
        node->kind != NodeKind211::IntakeGate)
      return node->id;
  return "";
}
inline std::string unique_link_id211(
    const Facility211& facility, const std::string& base) {
  if (facility.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id211(
    const Facility211& facility, const std::string& base) {
  if (facility.find_node(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_node(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / channel_class / facility_kind contradictions
// and settle scheduling_loss on scheduling flow times scheduling_loss
// share, so a
// link heal creates no TopologyConflict,
// SchedulingLossConflict or CapacityExceeded.
inline void settle_link211(Facility211* facility, Link211* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node211(*facility, link->from_node);
    if (target.empty()) {
      for (const Node211* node : distinct_nodes211(*facility))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id211(*facility, "heal_meter");
      facility->nodes.push_back(make_node211(
          target, "Heal intake_gate", NodeKind211::IntakeGate, 0, 0,
          facility->catchment_span_milli_km, 1000000, 0));
    } else {
      Node211* node = mutable_node211(facility, target);
      if (node != nullptr && node->kind == NodeKind211::IntakeGate &&
          node_degree211(*facility, target) >= 1) {
        node->kind = NodeKind211::SortingHall;
        settle_node211(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind211::CourierRoute &&
      facility->kind != FacilityKind211::PostalBranch &&
      facility->kind != FacilityKind211::CourierOutlet &&
      facility->kind != FacilityKind211::ColdChainWarehouse &&
      facility->kind != FacilityKind211::SameCityStation)
    link->kind = LinkKind211::Connector;
  if (link->channel_class == ChannelClass211::ControlConsole &&
      facility->kind != FacilityKind211::CrossBorderWarehouse &&
      facility->kind != FacilityKind211::CourierOutlet &&
      facility->kind != FacilityKind211::ColdChainWarehouse)
    link->channel_class = ChannelClass211::OnDemandDelivery;
  if (facility->kind == FacilityKind211::CrossBorderWarehouse &&
      link->channel_class != ChannelClass211::ControlConsole)
    link->channel_class = ChannelClass211::ControlConsole;
  link->length_milli_km =
      clamp211(link->length_milli_km, 1, kMaxLengthMilliKm211);
  link->leg_count_milli = clamp211(
      (link->leg_count_milli + 500) / 1000 * 1000,
      kMinLegCountMilli211, kMaxLegCountMilli211);
  link->crew_capacity_milli_persons = clamp211(
      link->crew_capacity_milli_persons,
      kMinCrewCapacityMilliPersons211,
      kMaxCrewCapacityMilliPersons211);
  link->service_radius_milli_km = clamp211(
      link->service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm211);
  std::int64_t rating_cap = kMaxServiceRadiusMilliDm211;
  if (facility->kind == FacilityKind211::PickupStation)
    rating_cap = kMaxPickupStationServiceRadiusMilliDm211;
  if (facility->kind == FacilityKind211::SmartLockerStation)
    rating_cap = kMaxSmartLockerStationServiceRadiusMilliDm211;
  if (link->service_radius_milli_km > rating_cap)
    link->service_radius_milli_km = rating_cap;
  if (link->service_radius_milli_km <
          facility->catchment_span_milli_km &&
      facility->catchment_span_milli_km <= rating_cap &&
      facility->catchment_span_milli_km >=
          kMinServiceSpanMilliKm211)
    link->service_radius_milli_km =
        facility->catchment_span_milli_km;
  link->scheduling_loss_share_milli_permille = clamp211(
      link->scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille211);
  if (facility->kind == FacilityKind211::CrossBorderWarehouse &&
      link->scheduling_loss_share_milli_permille >
          kMaxCrossBorderWarehouseSchedulingLossShareMilliPermille211)
    link->scheduling_loss_share_milli_permille =
        kMaxCrossBorderWarehouseSchedulingLossShareMilliPermille211;
  link->scheduling_flow_milli_units_day =
      clamp211(link->scheduling_flow_milli_units_day, 0, kMaxLinkFlowMilliUnitsDay211);
  link->scheduling_capacity_milli_units_day =
      clamp211(link->scheduling_capacity_milli_units_day, 0, kMaxLinkFlowMilliUnitsDay211);
  if (link->scheduling_flow_milli_units_day > link->scheduling_capacity_milli_units_day)
    link->scheduling_capacity_milli_units_day = link->scheduling_flow_milli_units_day;
  const Node211* from = facility->find_node(link->from_node);
  const Node211* to = facility->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind211::TrunkRoute &&
        from->kind != NodeKind211::LoadingCurb &&
        to->kind != NodeKind211::LoadingCurb)
      link->kind = LinkKind211::Connector;
    if (link->kind == LinkKind211::SortingRoute &&
        from->kind != NodeKind211::StorageHall &&
        from->kind != NodeKind211::TransferLane &&
        to->kind != NodeKind211::StorageHall &&
        to->kind != NodeKind211::TransferLane)
      link->kind = LinkKind211::Connector;
  }
  link->scheduling_loss_milli_units_day = clamp211(expected_scheduling_loss211(*link), 0,
                                 kMaxSchedulingLossMilliUnitsDay211);
}
// Placeholder connector link between two nodes, authored
// clean for the facility kind (kind, channel_class,
// service radius at catchment span,
// scheduling_loss settled, flow
// under capacity, signature new in the facility).
inline Link211 placeholder_connector_link211(
    const Facility211& facility, const std::string& from,
    const std::string& to) {
  ChannelClass211 channel_class = ChannelClass211::OnDemandDelivery;
  std::int64_t circuits = 2000;
  if (facility.kind == FacilityKind211::CrossBorderWarehouse)
    channel_class = ChannelClass211::ControlConsole;
  if (facility.kind == FacilityKind211::PickupStation) {
    channel_class = ChannelClass211::CustomerAccess;
    circuits = 1000;
  }
  if (facility.kind == FacilityKind211::SmartLockerStation) {
    channel_class = ChannelClass211::RemoteMonitoring;
    circuits = 1000;
  }
  const std::int64_t rating = clamp211(
      facility.catchment_span_milli_km,
      kMinServiceSpanMilliKm211,
      kMaxServiceRadiusMilliDm211);
  const std::int64_t share =
      facility.kind == FacilityKind211::CrossBorderWarehouse ? 10000 : 20000;
  Link211 link = make_link211(
      unique_link_id211(facility, "heal_tie"), "Heal connector",
      LinkKind211::Connector, channel_class, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link211* existing : distinct_links211(facility))
    signatures.insert(link_signature211(*existing));
  while (signatures.find(link_signature211(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-intake_gate node per component where one
// exists), in node-table order.
inline std::vector<std::string> component_anchors211(
    const Facility211& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node211* node : distinct_nodes211(facility))
    node_ids.insert(node->id);
  for (const Link211* link :
       distinct_links211(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> valid;
  for (const Node211* node : distinct_nodes211(facility)) {
    if (adjacency.find(node->id) == adjacency.end()) continue;
    if (!valid.insert(node->id).second) continue;
    std::vector<std::string> component;
    std::vector<std::string> stack;
    stack.push_back(node->id);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      component.push_back(at);
      for (const std::string& next : adjacency[at])
        if (valid.insert(next).second) stack.push_back(next);
    }
    std::string anchor = component.front();
    for (const std::string& member : component) {
      const Node211* parcel_node = facility.find_node(member);
      if (parcel_node != nullptr &&
          parcel_node->kind != NodeKind211::IntakeGate) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first211(State211* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err211("NullTarget", "heal_first");
  const std::vector<Diagnostic211> diagnostics =
      diagnostics211(*state);
  if (diagnostics.empty())
    return detail::err211("NoDiagnostic", "heal_first");
  const Diagnostic211 first = diagnostics.front();
  State211 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind211::CapacityExceeded: {
      if (first.entity == "facilities") {
        candidate.capacity = std::min<std::size_t>(
            kMaxFacilitys211, candidate.facilities.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Facility211& facility = candidate.facilities[first.index];
        Link211& link =
            facility.links[first.sub_index];
        const std::int64_t was =
            link.scheduling_capacity_milli_units_day;
        detail::settle_link211(&facility, &link);
        action = "raised placeholder "
                 "scheduling_capacity_milli_units_day to " +
                 std::to_string(
                     link.scheduling_capacity_milli_units_day) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Facility211& facility = candidate.facilities[first.index];
        Node211& node = facility.nodes[first.sub_index];
        const std::int64_t was_net_flow =
            node.net_resource_flow_milli_units_day;
        const std::int64_t was_stored =
            node.assigned_couriers_milli_units;
        detail::settle_node211(&node);
        action = "settled placeholder net_resource_flow_milli_units_day " +
                 std::to_string(node.net_resource_flow_milli_units_day) +
                 " and assigned_couriers_milli_units " +
                 std::to_string(node.assigned_couriers_milli_units) +
                 " within authored capacity for node " +
                 node.id + " in " + facility.id + " (was net resource flow " +
                 std::to_string(was_net_flow) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_facility =
            std::min<std::size_t>(
                kMaxNodesPerFacility211,
                candidate.facilities[first.index].nodes.size());
        action = "raised authored max_nodes_per_facility to " +
                 std::to_string(
                     candidate.max_nodes_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_facility =
            std::min<std::size_t>(
                kMaxLinksPerFacility211,
                candidate.facilities[first.index]
                    .links.size());
        action = "raised authored max_links_per_facility "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length211(candidate.facilities[first.index]);
        candidate.max_total_length_per_facility =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_facility to " +
            std::to_string(
                candidate.max_total_length_per_facility) +
            " (disclosed placeholder)";
      } else {
        Facility211& facility = candidate.facilities[first.index];
        const std::int64_t was =
            facility.daily_service_capacity_milli_units;
        detail::settle_facility211(&facility);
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
    case DiagnosticKind211::DuplicateFacilityId: {
      action = "dropped duplicate facility row " + first.subject +
               " (disclosed placeholder)";
      candidate.facilities.erase(
          candidate.facilities.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind211::EmptyFacilityName: {
      Facility211& facility = candidate.facilities[first.index];
      facility.name = "Unnamed facility";
      action = "authored placeholder facility name for " +
               facility.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind211::ParameterOutOfRange: {
      Facility211& facility = candidate.facilities[first.index];
      if (first.entity == "facility") {
        for (const detail::ParamDomain211& domain :
             detail::facility_domains211(facility)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::facility_field211(&facility, domain.field);
          const std::int64_t placeholder = detail::clamp211(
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
        detail::settle_facility211(&facility);
      } else if (first.entity == "node") {
        Node211& node = facility.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain211& domain :
             detail::node_domains211(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field211(&node, domain.field);
          const std::int64_t placeholder = detail::clamp211(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node211(&node);
      } else {
        Link211& link =
            facility.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain211& domain :
             detail::link_domains211(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field211(&link, domain.field);
          const std::int64_t placeholder = detail::clamp211(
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
        detail::settle_link211(&facility, &link);
      }
      break;
    }
    case DiagnosticKind211::FacilityKindConflict: {
      Facility211& facility = candidate.facilities[first.index];
      const FacilityKindRange211 range =
          facility_kind_range211(facility.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp211(*target, lo, hi);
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
      detail::settle_facility211(&facility);
      action = "authored placeholder " + fixes + " for " +
               facility.id + " facility_kind " +
               facility_kind_name211(facility.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind211::DuplicateNodeId: {
      Facility211& facility = candidate.facilities[first.index];
      action = "dropped duplicate node row " +
               facility.nodes[first.sub_index].id + " in " +
               facility.id + " (disclosed placeholder)";
      facility.nodes.erase(facility.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind211::DuplicateLink: {
      Facility211& facility = candidate.facilities[first.index];
      Link211& link = facility.links[first.sub_index];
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
            signatures.insert(detail::link_signature211(
                facility.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm211; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link211 probe = link;
          if (up <= kMaxLengthMilliKm211) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature211(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature211(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link211(&facility, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", scheduling_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind211::TopologyConflict:
    case DiagnosticKind211::SchedulingLossConflict: {
      Facility211& facility = candidate.facilities[first.index];
      if (first.entity == "node") {
        Node211& node = facility.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind211 was = node.kind;
          node.kind = was == NodeKind211::IntakeGate
                          ? NodeKind211::SortingHall
                          : NodeKind211::IntakeGate;
          detail::settle_node211(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name211(node.kind)) +
                   " for node " + node.id + " in " + facility.id +
                   " (was " + node_kind_name211(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_flow =
              node.net_resource_flow_milli_units_day;
          detail::settle_node211(&node);
          action = "settled placeholder net-sorting_hall/route_bank/parcel_class "
                   "for node " +
                   node.id + " in " + facility.id +
                   " (net_resource_flow_milli_units_day " +
                   std::to_string(node.net_resource_flow_milli_units_day) +
                   " was " + std::to_string(was_net_flow) +
                   ", assigned_couriers_milli_units " +
                   std::to_string(
                       node.assigned_couriers_milli_units) +
                   ", courier_capacity_milli_units " +
                   std::to_string(
                       node.courier_capacity_milli_units) +
                   ", disclosed placeholder)";
        }
      } else {
        Link211& link =
            facility.links[first.sub_index];
        detail::settle_link211(&facility, &link);
        action = "authored placeholder kind/channel_class/"
                 "rating/loss-share/circuit/loss settlement "
                 "for link " +
                 link.id + " in " + facility.id + " (kind " +
                 link_kind_name211(link.kind) +
                 ", channel_class " +
                 channel_class_name211(link.channel_class) +
                 ", scheduling_loss_milli_units_day " +
                 std::to_string(link.scheduling_loss_milli_units_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind211::ResourceImbalance: {
      Facility211& facility = candidate.facilities[first.index];
      const std::int64_t was_consumption =
          facility.resource_outbound_milli_units_day;
      detail::rebalance_parcel_class211(&facility);
      action = "rebalanced placeholder "
               "resource_outbound_milli_units_day to " +
               std::to_string(facility.resource_outbound_milli_units_day) +
               " for " + facility.id + " (was " +
               std::to_string(was_consumption) +
               ", resource inbound equals resource outbound plus resource losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind211::DanglingNode: {
      Facility211& facility = candidate.facilities[first.index];
      Link211& link = facility.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&facility](std::string* meter,
                                      const std::string& other) {
        if (facility.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node211(facility, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // intake_gate (degree one once attached).
          facility.nodes.push_back(make_node211(
              *meter, *meter, NodeKind211::IntakeGate, 0, 0,
              facility.catchment_span_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link211(&facility, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + facility.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind211::IsolatedNode: {
      Facility211& facility = candidate.facilities[first.index];
      Node211& node = facility.nodes[first.sub_index];
      std::string target =
          detail::anchor_node211(facility, node.id);
      if (target.empty()) {
        for (const Node211* other : distinct_nodes211(facility))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id211(facility,
                                           "heal_meter");
        facility.nodes.push_back(make_node211(
            target, "Heal intake_gate", NodeKind211::IntakeGate, 0,
            0, facility.catchment_span_milli_km, 1000000, 0));
      }
      const Link211 tie =
          detail::placeholder_connector_link211(facility, node.id,
                                           target);
      facility.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind211::SortingHall) {
        node.kind = NodeKind211::IntakeGate;
        detail::settle_node211(&node);
        rekind = ", node rekinded sorting_hall to intake_gate";
      }
      Node211* target_node =
          detail::mutable_node211(&facility, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind211::IntakeGate &&
          node_degree211(facility, target) > 1) {
        target_node->kind = NodeKind211::SortingHall;
        detail::settle_node211(target_node);
        rekind += ", target rekinded intake_gate to sorting_hall";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind211::DisconnectedComponent: {
      Facility211& facility = candidate.facilities[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors211(facility);
      const Link211 tie =
          detail::placeholder_connector_link211(facility, anchors[0],
                                           anchors[1]);
      facility.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node211* anchor =
            detail::mutable_node211(&facility, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind211::IntakeGate &&
            node_degree211(facility, anchors[a]) > 1) {
          anchor->kind = NodeKind211::SortingHall;
          detail::settle_node211(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded intake_gate to sorting_hall";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind211::CongestionRisk:
    case DiagnosticKind211::CourierSaturationRisk:
    case DiagnosticKind211::TemperatureConflict: {
      Facility211& facility = candidate.facilities[first.index];
      Node211& node = facility.nodes[first.sub_index];
      const std::int64_t was_service_readiness_share =
          node.service_readiness_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node211(&node, facility.kind);
      if (node.kind == NodeKind211::RouteBank &&
          node.parcel_class != ParcelClass211::Empty) {
        if (facility.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = facility.temperature_milli_c;
        if (facility.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = facility.temperature_milli_c;
      }
      action =
          std::string("settled placeholder parcel_class "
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
  const std::string error = validate_state211(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count211(candidate) >= diagnostics.size())
    return detail::err211(
        "HealNotReducing",
        std::string(diagnostic_kind_name211(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name211(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_sorting_dispatch211() {
  return detail::err211(
      "RuntimeSortingDispatchRefused",
      "authored_only=true:runtime_sorting_dispatch=NOT_DONE");
}
inline std::string claim_delivery_simulation211() {
  return detail::err211(
      "DeliverySimulationRefused",
      "authored_only=true:delivery_simulation=NOT_DONE");
}
inline std::string claim_persistence211() {
  return detail::err211("PersistenceRefused",
                        "serialize211=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window211() {
  return detail::err211("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe211(const State211& state) {
  const Summary211 summary = summary211(state);
  return "Courier211 facilities=" +
         std::to_string(summary.facility_count) + " distinct=" +
         std::to_string(summary.distinct_facility_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_parcel_demand_milli_units=" +
         std::to_string(
             summary.total_daily_parcel_demand_milli_units) +
         " mean_daily_parcel_demand_milli_units=" +
         std::to_string(
             summary.mean_daily_parcel_demand_milli_units) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " route_banks=" +
         std::to_string(summary.route_bank_count) +
         " mean_service_stage_milli=" +
         std::to_string(summary.mean_service_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_sorting_dispatch=NOT_DONE "
         "delivery_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe211 {
  bool drawn = false;
  std::string title;
  std::vector<FacilityRow211> facility_rows;
  std::vector<LinkRow211> link_rows;
  std::vector<NodeRow211> node_rows;
  std::vector<Diagnostic211> diagnostics;
  Summary211 summary;
  std::size_t facility_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_parcel_demand_milli_units = 0;
  std::int64_t mean_daily_parcel_demand_milli_units = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t parcel_bank_count = 0;
  std::int64_t mean_service_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult211 {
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
inline void apply_edit211(State211* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text211(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_facility_id211(
    const State211& state, const std::string& base) {
  if (state.find_facility(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_facility(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note211(
    const FacilityEvaluation211& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateFacilityId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult211 render_section211(
    State211* state, Probe211* probe = nullptr) {
  SectionResult211 result;
  Probe211 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe211();
  if (state == nullptr) {
    result.error = detail::err211("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Courier facilities (211)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Courier facilities (211)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "encounter157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174/rail175/airport176/basestation177/waterworks178/firerescue179/hospital180/school181/police182/tourism183/retail185/food186/hotel187/office188/residential189/factory190/powerplant191/recycling192/park193/cemetery194/worship195/theatre196/library197/museum198/zoo199/amusement200/cinema201/fitness202/beauty203/pet204/autorepair205/fuelstation206/parking207/transit209/taxi210; authored_only, "
      "runtime sorting dispatch NOT_DONE, "
      "delivery simulation NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##211"))
    detail::apply_edit211(
        state, load_demo211(state),
        "loaded authored demo (11 facility rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or energized)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##211"))
    detail::apply_edit211(state, clear211(state),
                          "cleared to no facility "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##211")) {
    std::string healed;
    const std::string error = heal_first211(state, &healed);
    detail::apply_edit211(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add PostalBranch Facility##211")) {
    const std::string id =
        detail::unique_facility_id211(*state, "postal_branch");
    Facility211 facility = make_facility211(
        id, id, FacilityKind211::PostalBranch, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    facility.nodes.push_back(make_node211(
        "vehicle_dock_node", "VehicleDock", NodeKind211::VehicleDock,
        -12000000, 0, 10000, 5000000, 4000000));
    facility.nodes.push_back(make_node211(
        "transfer_lane_node", "TransferLane", NodeKind211::TransferLane,
        0, 0, 10000, 6000000, 0));
    facility.nodes.push_back(make_node211(
        "parcel_bank", "ParcelBank", NodeKind211::ParcelBank, 10000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node211(
        "route_bank_node", "RouteBank", NodeKind211::RouteBank, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    facility.links.push_back(make_link211(
        "inbound_resource", "Inbound resource route", LinkKind211::ParcelRoute,
        ChannelClass211::OnDemandDelivery, "vehicle_dock_node", "transfer_lane_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link211(
        "parcel_bank_feed", "ParcelBank feed", LinkKind211::CourierRoute,
        ChannelClass211::OnDemandDelivery, "transfer_lane_node", "parcel_bank", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link211(
        "route_bank_tie", "RouteBank connector", LinkKind211::Connector,
        ChannelClass211::FleetVehicle, "transfer_lane_node", "route_bank_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit211(
        state, add_facility211(state, facility),
        "added postal_branch facility " + id +
            " (vehicle_dock/transfer_lane/parcel_bank/route_bank nodes, "
            "parcel_route/courier_route/connector links)");
  }

  const std::vector<FacilityRow211> facility_rows =
      facility_rows211(*state);
  const std::vector<LinkRow211> link_rows =
      link_rows211(*state);
  const std::vector<NodeRow211> node_rows =
      node_rows211(*state);
  const std::vector<Diagnostic211> diagnostics =
      diagnostics211(*state);
  const Summary211 summary = summary211(*state);
  probe->facility_rows = facility_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->facility_count = summary.facility_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_parcel_demand_milli_units =
      summary.total_daily_parcel_demand_milli_units;
  probe->mean_daily_parcel_demand_milli_units =
      summary.mean_daily_parcel_demand_milli_units;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->parcel_bank_count = summary.parcel_bank_count;
  probe->mean_service_stage_milli =
      summary.mean_service_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu facility definitions (%zu distinct, known "
      "total daily parcel demand %lld milli units, mean "
      "daily parcel demand %lld, total site area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu route-bank nodes, mean readiness stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu facility, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.facility_count, summary.distinct_facility_count,
      static_cast<long long>(
          summary.total_daily_parcel_demand_milli_units),
      static_cast<long long>(
          summary.mean_daily_parcel_demand_milli_units),
      static_cast<long long>(summary.total_site_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_facility_count, summary.node_count,
      summary.route_bank_count,
      static_cast<long long>(
          summary.mean_service_stage_milli),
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
            "##courier211_connectivity", ImVec2(0.0f, canvas_h),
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
        const Facility211& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation211 evaluation =
            evaluate_facility211(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, operational_power %lld)",
            facility.id.c_str(),
            facility_kind_name211(facility.kind),
            static_cast<long long>(
                facility.site_area_milli_m2),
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
                        IM_COL32(250, 211, 90, 255), 2.0f);
        }
        draw->AddRect(bar_min, bar_max, IM_COL32(20, 22, 28, 255),
                      0.0f, 0, 1.0f);
        std::string note_text;
        if (duplicate || evaluation.withheld) {
          note_text =
              detail::withheld_note211(evaluation, duplicate);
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
              std::to_string(evaluation.route_bank_count) +
              " route-bank nodes, mean readiness stage " +
              std::to_string(
                  evaluation.mean_service_stage_milli);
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
            "##courier211_links", ImVec2(0.0f, canvas_h), true,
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
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 211, 90, 255),
          IM_COL32(90, 192, 230, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility211& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation211 evaluation =
            evaluate_facility211(*state, facility.id);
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
          for (const Link211* link :
               distinct_links211(facility)) {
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
              detail::withheld_note211(evaluation, duplicate);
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
        "(parcel_route orange, courier_route yellow, "
        "connector blue, trunk_route grey, "
        "sorting_route purple, access_route red); "
        "withheld facilities are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic211& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!facility_rows.empty() &&
      ImGui::BeginTable("##courier211_facilities_table", 7,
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
                            211.0f);
    ImGui::TableSetupColumn("Connectivity",
                            ImGuiTableColumnFlags_WidthFixed,
                            192.0f);
    ImGui::TableSetupColumn("Nodes / links",
                            ImGuiTableColumnFlags_WidthFixed,
                            150.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const FacilityRow211& row : facility_rows) {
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
                      row.operational_power_milli_kw));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli units",
          static_cast<long long>(
              row.daily_parcel_demand_milli_units));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text211(row.status);
      ++result.facility_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##courier211_links_table", 7,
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
    for (const LinkRow211& row : link_rows) {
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
      detail::status_text211(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Route-bank table: authored parcel-class definitions
  // (parcel_class, service stage, service readiness share, congestion /
  // courier need, temperature window) per parcel_class
  // node; empty nodes are in the node rows.
  {
    std::size_t parcel_class_rows = 0;
    for (const NodeRow211& row : node_rows)
      if (row.kind == "route_bank") ++parcel_class_rows;
    if (parcel_class_rows > 0 &&
        ImGui::BeginTable("##courier211_route_banks_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Facility",
                              ImGuiTableColumnFlags_WidthFixed,
                              192.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("ParcelClass",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / service readiness share",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Service / courier need",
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
      for (const NodeRow211& row : node_rows) {
        if (row.kind != "route_bank") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.facility_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.parcel_class.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.service_stage_milli),
            static_cast<long long>(
                row.service_readiness_share_milli_permille));
        ImGui::TableSetColumnIndex(4);
        ImGui::Text(
            "%lld milli units/day, %lld milli h/day",
            static_cast<long long>(
                row.sorting_need_milli_units_day),
            static_cast<long long>(
                row.courier_need_milli_units_day));
        ImGui::TableSetColumnIndex(5);
        ImGui::Text(
            "%lld..%lld milli C",
            static_cast<long long>(row.temp_min_milli_c),
            static_cast<long long>(row.temp_max_milli_c));
        ImGui::TableSetColumnIndex(6);
        ImGui::TextUnformatted(row.kind.c_str());
        ImGui::TableSetColumnIndex(7);
        detail::status_text211(row.status);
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
  probe->footer = describe211(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::courier211
