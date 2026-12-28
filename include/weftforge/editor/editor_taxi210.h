#pragma once

// Shuttleforge editor, 210th cut B group
// (2026-12-28): editor taxi / ride-hailing
// upgrade (taxi facility network definitions, node table with
// authored ride-class definitions, route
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
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section and the firerescue179 fire/rescue section and the hospital180 hospital section and the school181 school section and the police182 police section and the tourism183 tourism section, the retail185 retail section, the food186 food section and the hotel187 hotel section, the office188 office section and the residential189 residential section and the factory190 factory section and the powerplant191 powerplant section and the recycling192 recycling section and the park193 park section, the cemetery194 cemetery section, the worship195 worship section and the theatre196 theatre section and the library197 library section and the museum198 museum section, the zoo199 zoo section and the amusement200 amusement section and the cinema201 cinema section and the fitness202 fitness section and the beauty203 beauty section and the pet204 pet section and the autorepair205 auto-repair section and the fuelstation206 section and the parking207 section and the transit209 section), not a new panel: taxi facilities
// carry what the ecology / agriculture
// / fisheries / mining / logistics / port
// sections author, so the taxi facility definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a taxi facility; no node table, no ride-class
// definition, no route link and no
// resource balance exists in the editor):
//   - facility definitions: id / name / kind
//     (taxi_company, ride_hailing_platform, fleet_depot,
//     dispatch_center, airport_taxi_stand, corporate_fleet,
//     premium_limo or shared_mobility_hub) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- catchment span in
//     milli km [100, 1000000], site area
//     in milli m2 [1, 400000000000],
//     operational power in milli kW [0, 300000],
//     daily order demand and authored daily service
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
//     facility_kind_range210: a dispatch_center
//     authors catchment span at least 10000 milli km
//     (10 km) and operational power at least
//     30000 milli kW, a fleet_depot catchment span at
//     most 35000 milli km (35 km fleet_depot
//     window) and at least ten percent availability
//     share, a shared_mobility_hub ambient at most
//     5 deg C (cold shared-mobility-hub window), a taxi_company catchment span at
//     least 110000 milli km (110 km)), else
//     FacilityKindConflict. Authored resource must
//     conserve exactly: resource inbound equals
//     resource outbound plus resource losses, else
//     ResourceImbalance; authored daily order
//     demand over the authored daily service
//     capacity is CapacityExceeded;
//   - a node table per facility: node id, name,
//     kind (dispatch_room / pickup_gate / boarding_curb /
//     waiting_hall / transfer_lane / fleet_dock /
//     vehicle_bank / order_bank), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], service_readiness_share
//     in milli permille [100, 1000000], scheduling
//     capacity in milli units/day [0, 1000000000],
//     signed net resource flow in milli units/day
//     [-1000000000, 1000000000] (positive =
//     fleet_dock supply or order_bank release,
//     negative = vehicle_bank draw or order_bank
//     filling), operating vehicle and vehicle capacity
//     in milli units [0, 1000000000000], and an
//     authored ride-class definition: ride_class (empty /
//     standard_ride / comfort_ride / premium_ride / group_ride / accessible_ride
//     / scheduled_ride / reserve_ride), service stage in
//     milli stages [0, 5000] (1000 installed, 2000
//     arranged, 3000 ready, 4000 in service, 5000
//     complete), dispatch need in milli
//     units/day [0, 20000], driver need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only an order_bank or
//     vehicle_bank authors a non-empty ride class (with stage at least 1000
//     and positive dispatch / driver need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. A ride_class
//     node whose service_readiness_share is below twenty
//     milli permille per milli units/day of service
//     need is CongestionRisk; operating vehicles above
//     900 permille of vehicle capacity
//     (comfort_ride ride_class and premium_limo facilities
//     exempt) is VehicleSaturationRisk; an inverted temperature
//     window, or facility ambient temperature
//     outside the ride-class window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a pickup_gate with degree
//     above one or a dispatch_room with degree below
//     two is TopologyConflict. Net resource flow must
//     agree with the node kind (a fleet_dock
//     never authors negative net resource flow, a
//     vehicle_bank never positive, dispatch_room /
//     pickup_gate / boarding_curb / waiting_hall /
//     transfer_lane author exactly zero, a
//     order_bank may fill or release), else
//     TopologyConflict; net resource flow beyond the
//     authored scheduling capacity is
//     CapacityExceeded. Only an order_bank may
//     author operating vehicles or vehicle capacity,
//     operating vehicles over vehicle capacity is
//     CapacityExceeded, and an order_bank flowing
//     with no vehicle capacity is
//     TopologyConflict;
//   - a route link table per facility:
//     link id, name, kind (order_route /
//     driver_route / connector / vehicle_route /
//     dispatch_route / access_route), channel_class
//     (on_demand_ride / driver_shuttle / fleet_vehicle /
//     rider_access / control_console / remote_monitoring), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], leg count in
//     milli legs [1000, 20000], driver capacity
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
//     facility-kind contradictions (a driver_route
//     outside a ride_hailing_platform / fleet_depot / airport_taxi_stand
//     / corporate_fleet facility, a control_console outside
//     a premium_limo / fleet_depot / airport_taxi_stand facility
//     or a non-control_console channel_class inside a premium_limo,
//     a dispatch_center link service over 30000 or a
//     shared_mobility_hub link over 10000 milli km, a
//     premium_limo scheduling-loss share over 40000 milli
//     permille, a fractional leg count, a
//     self-loop, a service radius under the
//     catchment span, a vehicle_route
//     touching no boarding_curb node, a dispatch_route
//     touching no waiting_hall or transfer_lane node)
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
//     fleet_dock / vehicle_bank / order_bank node
//     counts, total signed net resource flow, total
//     operating vehicle and vehicle capacity, occupancy
//     fill in permille, mea service stage and
//     mean driver need over order-bank / vehicle-bank
//     authoring nodes, total vehicle dispatch need, total link length,
//     mean service radius, total link resource flow
//     and scheduling capacity, resource balance residual,
//     demand ratio in permille (daily order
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
//     authored-data arithmetic, not a vehicle / driver or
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
//     operating vehicle),
//     congestion risk, vehicle_saturation and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed link;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize210).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; facility kind and
//     every facility parameter are authored
//     atomically, a node kind, ride-class definition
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
// Honest limits: runtime taxi dispatch
// NOT_DONE (nothing here dispatches a vehicle,
// assigns an order, advances a service stage or
// touches a solver),
// order simulation NOT_DONE (no resource
// moves over time, no operating vehicles fill or
// release, no service_readiness_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize210 is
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

namespace wf::editor::taxi210 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeTaxiDispatchDone = false;
inline constexpr bool kOrderSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredFacilityOnly = true;
inline constexpr std::size_t kAppPanelCount210 = 68;
inline constexpr std::size_t kI18nEntryCount210 = 114;
inline constexpr std::size_t kCjkMergeCount210 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxFacilitys210 = 256;
inline constexpr std::size_t kMaxNodesPerFacility210 = 1024;
inline constexpr std::size_t kMaxLinksPerFacility210 = 2048;
inline constexpr std::size_t kMaxIdLength210 = 64;
inline constexpr std::size_t kMaxNodeIdLength210 = 48;
inline constexpr std::size_t kMaxNameLength210 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinServiceSpanMilliKm210 = 100;
inline constexpr std::int64_t kMaxServiceSpanMilliKm210 =
    1000000;
inline constexpr std::int64_t kMaxSiteAreaMilliM2210 =
    400000000000LL;
inline constexpr std::int64_t kMaxOperatingPowerMilliKw210 = 300000;
inline constexpr std::int64_t kMaxDailyOrderMilliUnits210 =
    2000000000000LL;
inline constexpr std::int64_t kMaxRideClassMilliUnitsDay210 =
    2000000000000LL;
inline constexpr std::int64_t kMaxAvailabilityShareMilliPermille210 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC210 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC210 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM210 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliUnitsDay210 =
    1000000000;
inline constexpr std::int64_t kMaxNetResourceFlowMilliUnitsDay210 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm210 = 10000000;
inline constexpr std::int64_t kMinLegCountMilli210 = 1000;
inline constexpr std::int64_t kMaxLegCountMilli210 = 20000;
inline constexpr std::int64_t kMinDriverCapacityMilliPersons210 = 1000;
inline constexpr std::int64_t kMaxDriverCapacityMilliPersons210 = 200000;
inline constexpr std::int64_t kMaxServiceRadiusMilliDm210 =
    1000000;
inline constexpr std::int64_t kMaxSchedulingLossShareMilliPermille210 = 200000;
inline constexpr std::int64_t kMaxLinkFlowMilliUnitsDay210 =
    1000000000;
inline constexpr std::int64_t kMaxSchedulingLossMilliUnitsDay210 = 1000000000;
inline constexpr std::int64_t
    kMaxOccupiedVehicleMilliUnits210 = 1000000000000LL;
inline constexpr std::int64_t kMaxDispatchCenterServiceRadiusMilliDm210 = 30000;
inline constexpr std::int64_t kMaxSharedMobilityHubServiceRadiusMilliDm210 =
    10000;
inline constexpr std::int64_t kMaxPremiumLimoSchedulingLossShareMilliPermille210 =
    40000;
inline constexpr std::int64_t kMinServiceReadinessShareMilliPermille210 = 100;
inline constexpr std::int64_t kMaxServiceReadinessShareMilliPermille210 =
    1000000;
inline constexpr std::int64_t kMaxServiceStageMilli210 = 5000;
inline constexpr std::int64_t kMaxDispatchNeedMilliUnitsDay210 = 20000;
inline constexpr std::int64_t kMaxDriverNeedMilliUnitsDay210 = 24000;
// Low-grade threshold: service readiness share (milli
// permille) below this factor times the ride_class
// dispatch need (milli units/day) is CongestionRisk.
inline constexpr std::int64_t kCongestionPerDispatchNeed210 = 20;
inline constexpr std::int64_t
    kVehicleSaturationOccupancyPermille210 = 900;

enum class FacilityKind210 {
  TaxiCompany,
  RideHailingPlatform,
  FleetDepot,
  DispatchCenter,
  AirportTaxiStand,
  CorporateFleet,
  PremiumLimo,
  SharedMobilityHub,
};

inline const char* facility_kind_name210(FacilityKind210 facility_kind) {
  switch (facility_kind) {
    case FacilityKind210::TaxiCompany: return "taxi_company";
    case FacilityKind210::RideHailingPlatform: return "ride_hailing_platform";
    case FacilityKind210::FleetDepot: return "fleet_depot";
    case FacilityKind210::DispatchCenter: return "dispatch_center";
    case FacilityKind210::AirportTaxiStand: return "airport_taxi_stand";
    case FacilityKind210::CorporateFleet: return "corporate_fleet";
    case FacilityKind210::PremiumLimo: return "premium_limo";
    case FacilityKind210::SharedMobilityHub: return "shared_mobility_hub";
  }
  return "taxi_company";
}

// Window that defines a facility_kind. A facility
// authored outside its window is a
// FacilityKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct FacilityKindRange210 {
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

inline FacilityKindRange210 facility_kind_range210(
    FacilityKind210 facility_kind) {
  switch (facility_kind) {
    case FacilityKind210::TaxiCompany:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case FacilityKind210::RideHailingPlatform:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case FacilityKind210::FleetDepot:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case FacilityKind210::DispatchCenter:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case FacilityKind210::AirportTaxiStand:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case FacilityKind210::CorporateFleet:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case FacilityKind210::PremiumLimo:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case FacilityKind210::SharedMobilityHub:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind210 {
  DispatchRoom,
  PickupGate,
  BoardingCurb,
  WaitingHall,
  TransferLane,
  FleetDock,
  VehicleBank,
  OrderBank,
};

inline const char* node_kind_name210(NodeKind210 kind) {
  switch (kind) {
    case NodeKind210::DispatchRoom: return "dispatch_room";
    case NodeKind210::PickupGate: return "pickup_gate";
    case NodeKind210::BoardingCurb:
      return "boarding_curb";
    case NodeKind210::WaitingHall: return "waiting_hall";
    case NodeKind210::TransferLane: return "transfer_lane";
    case NodeKind210::FleetDock: return "fleet_dock";
    case NodeKind210::VehicleBank: return "vehicle_bank";
    case NodeKind210::OrderBank: return "order_bank";
  }
  return "dispatch_room";
}

enum class LinkKind210 {
  OrderRoute,
  DriverRoute,
  Connector,
  VehicleRoute,
  DispatchRoute,
  AccessRoute,
};

inline const char* link_kind_name210(LinkKind210 kind) {
  switch (kind) {
    case LinkKind210::OrderRoute: return "order_route";
    case LinkKind210::DriverRoute: return "driver_route";
    case LinkKind210::Connector: return "connector";
    case LinkKind210::VehicleRoute:
      return "vehicle_route";
    case LinkKind210::DispatchRoute:
      return "dispatch_route";
    case LinkKind210::AccessRoute: return "access_route";
  }
  return "order_route";
}

enum class ChannelClass210 {
  OnDemandRide,
  DriverShuttle,
  FleetVehicle,
  RiderAccess,
  ControlConsole,
  RemoteMonitoring,
};

inline const char* channel_class_name210(ChannelClass210 channel_class) {
  switch (channel_class) {
    case ChannelClass210::OnDemandRide: return "on_demand_ride";
    case ChannelClass210::DriverShuttle: return "driver_shuttle";
    case ChannelClass210::FleetVehicle: return "fleet_vehicle";
    case ChannelClass210::RiderAccess: return "rider_access";
    case ChannelClass210::ControlConsole: return "control_console";
    case ChannelClass210::RemoteMonitoring: return "remote_monitoring";
  }
  return "on_demand_ride";
}

enum class RideClass210 {
  Empty,
  StandardRide,
  ComfortRide,
  PremiumRide,
  GroupRide,
  AccessibleRide,
  ScheduledRide,
  ReserveRide,
};

inline const char* ride_class_name210(RideClass210 ride_class) {
  switch (ride_class) {
    case RideClass210::Empty: return "empty";
    case RideClass210::StandardRide: return "standard_ride";
    case RideClass210::ComfortRide: return "comfort_ride";
    case RideClass210::PremiumRide: return "premium_ride";
    case RideClass210::GroupRide: return "group_ride";
    case RideClass210::AccessibleRide: return "accessible_ride";
    case RideClass210::ScheduledRide: return "scheduled_ride";
    case RideClass210::ReserveRide: return "reserve_ride";
  }
  return "empty";
}

enum class DiagnosticKind210 {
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
  VehicleSaturationRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name210(
    DiagnosticKind210 kind) {
  switch (kind) {
    case DiagnosticKind210::DuplicateFacilityId:
      return "DuplicateFacilityId";
    case DiagnosticKind210::EmptyFacilityName:
      return "EmptyFacilityName";
    case DiagnosticKind210::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind210::FacilityKindConflict:
      return "FacilityKindConflict";
    case DiagnosticKind210::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind210::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind210::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind210::SchedulingLossConflict:
      return "SchedulingLossConflict";
    case DiagnosticKind210::ResourceImbalance:
      return "ResourceImbalance";
    case DiagnosticKind210::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind210::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind210::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind210::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind210::CongestionRisk:
      return "CongestionRisk";
    case DiagnosticKind210::VehicleSaturationRisk:
      return "VehicleSaturationRisk";
    case DiagnosticKind210::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err210(const char* name,
                          const std::string& detail) {
  return std::string("Taxi210") + name + ":" + detail;
}
inline bool valid_id210(const std::string& id,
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
inline bool blank210(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free210(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp210(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node210 {
  std::string id;
  std::string name;
  NodeKind210 kind = NodeKind210::DispatchRoom;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t service_readiness_share_milli_permille = 10000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  // Signed net resource flow: positive fleet_dock
  // response or order_bank release, negative ride_class
  // uptake or order_bank filling, zero for
  // passive node kinds.
  std::int64_t net_resource_flow_milli_units_day = 0;
  // OrderBank only: operating vehicle never above
  // order_bank capacity (CapacityExceeded).
  std::int64_t operating_vehicles_milli_units = 0;
  std::int64_t vehicle_capacity_milli_units = 0;
  // Authored ride-class definition. Only an order_bank
  // or vehicle_bank authors a non-empty ride class;
  // every other node authors empty with zero stage
  // and needs.
  RideClass210 ride_class = RideClass210::Empty;
  std::int64_t service_stage_milli = 0;
  std::int64_t dispatch_need_milli_units_day = 0;
  std::int64_t driver_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node210& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           service_readiness_share_milli_permille == o.service_readiness_share_milli_permille &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           net_resource_flow_milli_units_day == o.net_resource_flow_milli_units_day &&
           operating_vehicles_milli_units ==
               o.operating_vehicles_milli_units &&
           vehicle_capacity_milli_units ==
               o.vehicle_capacity_milli_units &&
           ride_class == o.ride_class &&
           service_stage_milli == o.service_stage_milli &&
           dispatch_need_milli_units_day ==
               o.dispatch_need_milli_units_day &&
           driver_need_milli_units_day ==
               o.driver_need_milli_units_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link210 {
  std::string id;
  std::string name;
  LinkKind210 kind = LinkKind210::OrderRoute;
  ChannelClass210 channel_class = ChannelClass210::OnDemandRide;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t leg_count_milli = 2000;
  std::int64_t driver_capacity_milli_persons = 70000;
  std::int64_t service_radius_milli_km = 35000;
  std::int64_t scheduling_loss_share_milli_permille = 20000;
  std::int64_t scheduling_flow_milli_units_day = 1000000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  std::int64_t scheduling_loss_milli_units_day = 20000;
  bool operator==(const Link210& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           channel_class == o.channel_class && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           leg_count_milli == o.leg_count_milli &&
           driver_capacity_milli_persons == o.driver_capacity_milli_persons &&
           service_radius_milli_km == o.service_radius_milli_km &&
           scheduling_loss_share_milli_permille == o.scheduling_loss_share_milli_permille &&
           scheduling_flow_milli_units_day == o.scheduling_flow_milli_units_day &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           scheduling_loss_milli_units_day == o.scheduling_loss_milli_units_day;
  }
};

struct Facility210 {
  std::string id;
  std::string name;
  FacilityKind210 kind = FacilityKind210::RideHailingPlatform;
  std::int64_t catchment_span_milli_km = 10000;
  std::int64_t site_area_milli_m2 = 5000000;
  std::int64_t operational_power_milli_kw = 50000;
  std::int64_t daily_order_demand_milli_units = 60000000;
  // Authored daily capacity, milli units per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_service_capacity_milli_units = 120000000;
  std::int64_t resource_inbound_milli_units_day = 70000000;
  std::int64_t resource_outbound_milli_units_day = 60000000;
  std::int64_t resource_losses_milli_units_day = 10000000;
  std::int64_t availability_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node210> nodes;
  std::vector<Link210> links;
  const Node210* find_node(const std::string& node_id) const {
    for (const Node210& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link210* find_link(
      const std::string& link_id) const {
    for (const Link210& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Facility210& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           catchment_span_milli_km == o.catchment_span_milli_km &&
           site_area_milli_m2 == o.site_area_milli_m2 &&
           operational_power_milli_kw == o.operational_power_milli_kw &&
           daily_order_demand_milli_units ==
               o.daily_order_demand_milli_units &&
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

struct State210 {
  std::size_t capacity = 64;  // authored facility rows
  // Authored node / link bounds per facility.
  std::size_t max_nodes_per_facility = 128;
  std::size_t max_links_per_facility = 256;
  // Authored total-length bound per facility, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_facility = 100000000;
  std::vector<Facility210> facilities;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateFacilityId diagnostic, never used.
  const Facility210* find_facility(const std::string& id) const {
    for (const Facility210& facility : facilities)
      if (facility.id == id) return &facility;
    return nullptr;
  }
  bool operator==(const State210& o) const {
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

inline State210 make_default_state210() { return State210(); }

inline Node210 make_node210(
    const std::string& id, const std::string& name,
    NodeKind210 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t service_readiness_share_milli_permille,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t net_resource_flow_milli_units_day,
    std::int64_t operating_vehicles_milli_units = 0,
    std::int64_t vehicle_capacity_milli_units = 0) {
  Node210 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.service_readiness_share_milli_permille = service_readiness_share_milli_permille;
  node.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  node.net_resource_flow_milli_units_day = net_resource_flow_milli_units_day;
  node.operating_vehicles_milli_units = operating_vehicles_milli_units;
  node.vehicle_capacity_milli_units = vehicle_capacity_milli_units;
  if (kind == NodeKind210::OrderBank ||
      kind == NodeKind210::VehicleBank) {
    // Standard ride-class definition for a vehicle-bank
    // or order-bank authoring node; set_node210
    // authors it atomically when a different vehicle
    // class is wanted.
    node.ride_class = RideClass210::StandardRide;
    node.service_stage_milli = 3000;
    node.dispatch_need_milli_units_day = 5000;
    node.driver_need_milli_units_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link210 make_link210(
    const std::string& id, const std::string& name,
    LinkKind210 kind, ChannelClass210 channel_class,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t leg_count_milli, std::int64_t driver_capacity_milli_persons,
    std::int64_t service_radius_milli_km,
    std::int64_t scheduling_loss_share_milli_permille,
    std::int64_t scheduling_flow_milli_units_day,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t scheduling_loss_milli_units_day) {
  Link210 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.channel_class = channel_class;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.leg_count_milli = leg_count_milli;
  link.driver_capacity_milli_persons = driver_capacity_milli_persons;
  link.service_radius_milli_km = service_radius_milli_km;
  link.scheduling_loss_share_milli_permille = scheduling_loss_share_milli_permille;
  link.scheduling_flow_milli_units_day = scheduling_flow_milli_units_day;
  link.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  link.scheduling_loss_milli_units_day = scheduling_loss_milli_units_day;
  return link;
}

inline Facility210 make_facility210(
    const std::string& id, const std::string& name,
    FacilityKind210 kind, std::int64_t catchment_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t operational_power_milli_kw,
    std::int64_t daily_order_demand_milli_units,
    std::int64_t daily_service_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Facility210 facility;
  facility.id = id;
  facility.name = name;
  facility.kind = kind;
  facility.catchment_span_milli_km = catchment_span_milli_km;
  facility.site_area_milli_m2 = site_area_milli_m2;
  facility.operational_power_milli_kw = operational_power_milli_kw;
  facility.daily_order_demand_milli_units =
      daily_order_demand_milli_units;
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
inline std::vector<const Node210*> distinct_nodes210(
    const Facility210& facility) {
  std::vector<const Node210*> out;
  std::set<std::string> seen;
  for (const Node210& node : facility.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link210*> distinct_links210(
    const Facility210& facility) {
  std::vector<const Link210*> out;
  std::set<std::string> seen;
  for (const Link210& link : facility.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree210(const Facility210& facility,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node210* node : distinct_nodes210(facility))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link210* link :
       distinct_links210(facility)) {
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
inline std::size_t component_count210(
    const Facility210& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node210* node : distinct_nodes210(facility))
    node_ids.insert(node->id);
  for (const Link210* link :
       distinct_links210(facility)) {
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

inline std::size_t node_kind_count210(const Facility210& facility,
                                      NodeKind210 kind) {
  std::size_t count = 0;
  for (const Node210* node : distinct_nodes210(facility))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count210(
    const Facility210& facility, LinkKind210 kind) {
  std::size_t count = 0;
  for (const Link210* link :
       distinct_links210(facility))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count210(
    const Facility210& facility) {
  std::set<int> seen;
  for (const Node210* node : distinct_nodes210(facility))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count210(
    const Facility210& facility) {
  std::set<int> seen;
  for (const Link210* link :
       distinct_links210(facility))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_channel_class_count210(
    const Facility210& facility) {
  std::set<int> seen;
  for (const Link210* link :
       distinct_links210(facility))
    seen.insert(static_cast<int>(link->channel_class));
  return seen.size();
}

inline std::int64_t total_length210(
    const Facility210& facility) {
  std::int64_t total = 0;
  for (const Link210* link :
       distinct_links210(facility))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_scheduling_flow210(
    const Facility210& facility) {
  std::int64_t total = 0;
  for (const Link210* link :
       distinct_links210(facility))
    total += link->scheduling_flow_milli_units_day;
  return total;
}

inline std::int64_t total_link_scheduling_capacity210(
    const Facility210& facility) {
  std::int64_t total = 0;
  for (const Link210* link :
       distinct_links210(facility))
    total += link->scheduling_capacity_milli_units_day;
  return total;
}

// Mean link service radius, milli km; zero with
// no links.
inline std::int64_t mean_service_radius210(
    const Facility210& facility) {
  const std::size_t count = distinct_links210(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link210* link :
       distinct_links210(facility))
    total += link->service_radius_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_leg_count210(
    const Facility210& facility) {
  const std::size_t count = distinct_links210(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link210* link :
       distinct_links210(facility))
    total += link->leg_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// RideClass inbound minus resource outbound minus resource losses
// losses,
// milli units per day; zero is exact authored
// resource conservation.
inline std::int64_t resource_residual210(
    const Facility210& facility) {
  return facility.resource_inbound_milli_units_day -
         facility.resource_outbound_milli_units_day -
         facility.resource_losses_milli_units_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille210(
    const Facility210& facility) {
  if (facility.daily_service_capacity_milli_units <= 0) return 0;
  return facility.daily_order_demand_milli_units * 1000 /
         facility.daily_service_capacity_milli_units;
}

// Authored scheduling_loss at the authored dispatch_room and scheduling_loss
// share, milli units/day: scheduling_flow_milli_units_day *
// scheduling_loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored scheduling_loss is returned so no
// scheduling_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_scheduling_loss210(const Link210& link) {
  if (link.scheduling_flow_milli_units_day < 0 ||
      link.scheduling_flow_milli_units_day > kMaxLinkFlowMilliUnitsDay210 ||
      link.scheduling_loss_share_milli_permille < 0 ||
      link.scheduling_loss_share_milli_permille >
          kMaxSchedulingLossShareMilliPermille210)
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
inline std::int64_t connectivity_permille210(
    const Facility210& facility) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links210(facility).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count210(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count210(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_channel_class_count210(facility)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count210(facility);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille210(
    const Facility210& facility) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille210(facility) / 2);
  const std::int64_t score =
      connectivity_permille210(facility) - penalty;
  return score < 0 ? 0 : score;
}

// Mea service stage over distinct vehicle-bank /
// order-bank authoring nodes, milli stages; zero
// with no authoring node.
inline std::int64_t mean_service_stage210(
    const Facility210& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node210* node : distinct_nodes210(facility))
    if (node->kind == NodeKind210::OrderBank ||
        node->kind == NodeKind210::VehicleBank) {
      total += node->service_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock dispatch need over distinct
// order-bank / order-bank authoring nodes, milli
// units/day.
inline std::int64_t total_dispatch_need210(
    const Facility210& facility) {
  std::int64_t total = 0;
  for (const Node210* node : distinct_nodes210(facility))
    if (node->kind == NodeKind210::OrderBank ||
        node->kind == NodeKind210::VehicleBank)
      total += node->dispatch_need_milli_units_day;
  return total;
}

// Mean driver need over distinct vehicle-bank /
// order-bank authoring nodes, milli units/day;
// zero with no authoring node.
inline std::int64_t mean_driver_need210(
    const Facility210& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node210* node : distinct_nodes210(facility))
    if (node->kind == NodeKind210::OrderBank ||
        node->kind == NodeKind210::VehicleBank) {
      total += node->driver_need_milli_units_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state210(const State210& state) {
  if (!state.authored_only)
    return detail::err210("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxFacilitys210)
    return detail::err210(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_facility < 1 ||
      state.max_nodes_per_facility > kMaxNodesPerFacility210)
    return detail::err210(
        "MaxNodesInvalid",
        "max_nodes_per_facility=" +
            std::to_string(state.max_nodes_per_facility));
  if (state.max_links_per_facility < 1 ||
      state.max_links_per_facility >
          kMaxLinksPerFacility210)
    return detail::err210(
        "MaxLinksInvalid",
        "max_links_per_facility=" +
            std::to_string(state.max_links_per_facility));
  if (state.max_total_length_per_facility < 1 ||
      state.max_total_length_per_facility > 4000000000000LL)
    return detail::err210(
        "MaxTotalLengthInvalid",
        "max_total_length_per_facility=" +
            std::to_string(state.max_total_length_per_facility));
  if (state.facilities.size() > kMaxFacilitys210)
    return detail::err210(
        "FacilityCountOverCap",
        "count=" + std::to_string(state.facilities.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Facility210& facility : state.facilities) {
    if (!detail::valid_id210(facility.id, kMaxIdLength210))
      return detail::err210("FacilityIdInvalid",
                            "id=" + facility.id);
    if (facility.name.size() > kMaxNameLength210 ||
        !detail::control_free210(facility.name))
      return detail::err210("FacilityNameInvalid",
                            "id=" + facility.id);
    if (!wide(facility.catchment_span_milli_km) ||
        !wide(facility.site_area_milli_m2) ||
        !wide(facility.operational_power_milli_kw) ||
        !wide(facility.daily_order_demand_milli_units) ||
        !wide(facility.daily_service_capacity_milli_units) ||
        !wide(facility.resource_inbound_milli_units_day) ||
        !wide(facility.resource_outbound_milli_units_day) ||
        !wide(facility.resource_losses_milli_units_day) ||
        !wide(facility.availability_share_milli_permille) ||
        !wide(facility.temperature_milli_c))
      return detail::err210("FacilityParameterInvalid",
                            "id=" + facility.id);
    if (facility.nodes.size() > kMaxNodesPerFacility210)
      return detail::err210(
          "NodeCountOverCap",
          "id=" + facility.id +
              ":count=" + std::to_string(facility.nodes.size()));
    for (const Node210& node : facility.nodes) {
      if (!detail::valid_id210(node.id, kMaxNodeIdLength210))
        return detail::err210(
            "NodeIdInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength210 ||
          !detail::control_free210(node.name))
        return detail::err210(
            "NodeNameInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.service_readiness_share_milli_permille) ||
          !wide(node.scheduling_capacity_milli_units_day) ||
          !wide(node.net_resource_flow_milli_units_day) ||
          !wide(node.operating_vehicles_milli_units) ||
          !wide(node.vehicle_capacity_milli_units) ||
          !wide(node.service_stage_milli) ||
          !wide(node.dispatch_need_milli_units_day) ||
          !wide(node.driver_need_milli_units_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err210(
            "NodeParameterInvalid",
            "facility=" + facility.id + ":node=" + node.id);
    }
    if (facility.links.size() > kMaxLinksPerFacility210)
      return detail::err210(
          "LinkCountOverCap",
          "id=" + facility.id + ":count=" +
              std::to_string(facility.links.size()));
    for (const Link210& link : facility.links) {
      if (!detail::valid_id210(link.id, kMaxNodeIdLength210))
        return detail::err210(
            "LinkIdInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength210 ||
          !detail::control_free210(link.name))
        return detail::err210(
            "LinkNameInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (!detail::valid_id210(link.from_node,
                               kMaxNodeIdLength210) ||
          !detail::valid_id210(link.to_node,
                               kMaxNodeIdLength210))
        return detail::err210(
            "LinkNodeInvalid",
            "facility=" + facility.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.leg_count_milli) ||
          !wide(link.driver_capacity_milli_persons) ||
          !wide(link.service_radius_milli_km) ||
          !wide(link.scheduling_loss_share_milli_permille) ||
          !wide(link.scheduling_flow_milli_units_day) ||
          !wide(link.scheduling_capacity_milli_units_day) ||
          !wide(link.scheduling_loss_milli_units_day))
        return detail::err210(
            "LinkParameterInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic210 {
  DiagnosticKind210 kind =
      DiagnosticKind210::ParameterOutOfRange;
  std::string entity;     // facility / node / link / facilities
  std::string subject;    // facility id (or facilities)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // facility row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic210 make_diagnostic210(
    DiagnosticKind210 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic210 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err210(diagnostic_kind_name210(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain210 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain210> facility_domains210(
    const Facility210& facility) {
  std::vector<ParamDomain210> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain210 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("catchment_span_milli_km", facility.catchment_span_milli_km,
      kMinServiceSpanMilliKm210, kMaxServiceSpanMilliKm210);
  add("site_area_milli_m2", facility.site_area_milli_m2,
      1, kMaxSiteAreaMilliM2210);
  add("operational_power_milli_kw", facility.operational_power_milli_kw,
      0, kMaxOperatingPowerMilliKw210);
  add("daily_order_demand_milli_units",
      facility.daily_order_demand_milli_units, 0,
      kMaxDailyOrderMilliUnits210);
  add("daily_service_capacity_milli_units",
      facility.daily_service_capacity_milli_units, 0,
      kMaxDailyOrderMilliUnits210);
  add("resource_inbound_milli_units_day",
      facility.resource_inbound_milli_units_day, 0,
      kMaxRideClassMilliUnitsDay210);
  add("resource_outbound_milli_units_day",
      facility.resource_outbound_milli_units_day, 0, kMaxRideClassMilliUnitsDay210);
  add("resource_losses_milli_units_day",
      facility.resource_losses_milli_units_day, 0,
      kMaxRideClassMilliUnitsDay210);
  add("availability_share_milli_permille",
      facility.availability_share_milli_permille, 0,
      kMaxAvailabilityShareMilliPermille210);
  add("temperature_milli_c", facility.temperature_milli_c,
      kMinTemperatureMilliC210, kMaxTemperatureMilliC210);
  return domains;
}
inline std::vector<ParamDomain210> node_domains210(
    const Node210& node) {
  std::vector<ParamDomain210> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain210 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM210,
      kMaxCoordinateMilliM210);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM210,
      kMaxCoordinateMilliM210);
  add("service_readiness_share_milli_permille",
      node.service_readiness_share_milli_permille,
      kMinServiceReadinessShareMilliPermille210,
      kMaxServiceReadinessShareMilliPermille210);
  add("scheduling_capacity_milli_units_day", node.scheduling_capacity_milli_units_day,
      0, kMaxNodeLineCapacityMilliUnitsDay210);
  add("net_resource_flow_milli_units_day", node.net_resource_flow_milli_units_day,
      -kMaxNetResourceFlowMilliUnitsDay210, kMaxNetResourceFlowMilliUnitsDay210);
  add("operating_vehicles_milli_units", node.operating_vehicles_milli_units,
      0, kMaxOccupiedVehicleMilliUnits210);
  add("vehicle_capacity_milli_units",
      node.vehicle_capacity_milli_units, 0,
      kMaxOccupiedVehicleMilliUnits210);
  add("service_stage_milli", node.service_stage_milli, 0,
      kMaxServiceStageMilli210);
  add("dispatch_need_milli_units_day",
      node.dispatch_need_milli_units_day, 0,
      kMaxDispatchNeedMilliUnitsDay210);
  add("driver_need_milli_units_day",
      node.driver_need_milli_units_day, 0,
      kMaxDriverNeedMilliUnitsDay210);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC210, kMaxTemperatureMilliC210);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC210, kMaxTemperatureMilliC210);
  return domains;
}
inline std::vector<ParamDomain210> link_domains210(
    const Link210& link) {
  std::vector<ParamDomain210> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain210 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm210);
  add("leg_count_milli", link.leg_count_milli,
      kMinLegCountMilli210, kMaxLegCountMilli210);
  add("driver_capacity_milli_persons", link.driver_capacity_milli_persons, kMinDriverCapacityMilliPersons210,
      kMaxDriverCapacityMilliPersons210);
  add("service_radius_milli_km", link.service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm210);
  add("scheduling_loss_share_milli_permille",
      link.scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille210);
  add("scheduling_flow_milli_units_day", link.scheduling_flow_milli_units_day, 0,
      kMaxLinkFlowMilliUnitsDay210);
  add("scheduling_capacity_milli_units_day",
      link.scheduling_capacity_milli_units_day, 0,
      kMaxLinkFlowMilliUnitsDay210);
  add("scheduling_loss_milli_units_day", link.scheduling_loss_milli_units_day, 0,
      kMaxSchedulingLossMilliUnitsDay210);
  return domains;
}
// First facility_kind rule the facility breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string facility_kind_conflict210(
    const Facility210& facility, std::string* field) {
  const FacilityKindRange210 range =
      facility_kind_range210(facility.kind);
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
inline std::string link_conflict210(
    const Facility210& facility, const Link210& link,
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
  if (link.kind == LinkKind210::DriverRoute &&
      facility.kind != FacilityKind210::RideHailingPlatform &&
      facility.kind != FacilityKind210::FleetDepot &&
      facility.kind != FacilityKind210::AirportTaxiStand &&
      facility.kind != FacilityKind210::CorporateFleet)
    return conflict(
        "kind",
        std::string("kind=driver_route:facility_kind=") +
            facility_kind_name210(facility.kind) +
            ":expected=ride_hailing_platform_or_fleet_depot_or_"
            "airport_taxi_stand_or_corporate_fleet");
  if (link.channel_class == ChannelClass210::ControlConsole &&
      facility.kind != FacilityKind210::PremiumLimo &&
      facility.kind != FacilityKind210::FleetDepot &&
      facility.kind != FacilityKind210::AirportTaxiStand)
    return conflict(
        "channel_class",
        std::string("channel_class=control_console:facility_kind=") +
            facility_kind_name210(facility.kind) +
            ":expected=premium_limo_or_fleet_depot_or_"
            "airport_taxi_stand");
  if (facility.kind == FacilityKind210::PremiumLimo &&
      link.channel_class != ChannelClass210::ControlConsole)
    return conflict(
        "channel_class",
        std::string("channel_class=") +
            channel_class_name210(link.channel_class) +
            ":facility_kind=premium_limo:expected=control_console");
  if (facility.kind == FacilityKind210::DispatchCenter &&
      link.service_radius_milli_km >
          kMaxDispatchCenterServiceRadiusMilliDm210)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=dispatch_center:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxDispatchCenterServiceRadiusMilliDm210));
  if (facility.kind == FacilityKind210::SharedMobilityHub &&
      link.service_radius_milli_km >
          kMaxSharedMobilityHubServiceRadiusMilliDm210)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=shared_mobility_hub:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxSharedMobilityHubServiceRadiusMilliDm210));
  if (facility.kind == FacilityKind210::PremiumLimo &&
      link.scheduling_loss_share_milli_permille >
          kMaxPremiumLimoSchedulingLossShareMilliPermille210)
    return conflict(
        "scheduling_loss_share_milli_permille",
        "facility_kind=premium_limo:scheduling_loss_share_milli_permille=" +
            std::to_string(link.scheduling_loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxPremiumLimoSchedulingLossShareMilliPermille210));
  if (link.service_radius_milli_km >= 0 &&
      link.service_radius_milli_km <
          facility.catchment_span_milli_km &&
      facility.catchment_span_milli_km >=
          kMinServiceSpanMilliKm210 &&
      facility.catchment_span_milli_km <=
          kMaxServiceSpanMilliKm210)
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
  const Node210* from = facility.find_node(link.from_node);
  const Node210* to = facility.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind210::VehicleRoute &&
        from->kind != NodeKind210::BoardingCurb &&
        to->kind != NodeKind210::BoardingCurb)
      return conflict(
          "kind",
          "kind=vehicle_route:from_kind=" +
              std::string(node_kind_name210(from->kind)) +
              ":to_kind=" + node_kind_name210(to->kind) +
              ":expected=boarding_curb_node_at_an_end");
    if (link.kind == LinkKind210::DispatchRoute &&
        from->kind != NodeKind210::WaitingHall &&
        from->kind != NodeKind210::TransferLane &&
        to->kind != NodeKind210::WaitingHall &&
        to->kind != NodeKind210::TransferLane)
      return conflict(
          "kind",
          "kind=dispatch_route:from_kind=" +
              std::string(node_kind_name210(from->kind)) +
              ":to_kind=" + node_kind_name210(to->kind) +
              ":expected=waiting_hall_or_transfer_lane_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored scheduling_loss disagrees with scheduling flow times
// scheduling-loss share; empty when it agrees within ten
// percent plus 1000 milli units/day.
inline std::string scheduling_loss_conflict210(
    const Link210& link, std::string* field) {
  const std::int64_t expected =
      expected_scheduling_loss210(link);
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
inline std::string link_signature210(
    const Link210& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name210(link.kind) + "|" +
         channel_class_name210(link.channel_class) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.leg_count_milli) + "|" +
         std::to_string(link.driver_capacity_milli_persons) + "|" +
         std::to_string(link.service_radius_milli_km) + "|" +
         std::to_string(link.scheduling_loss_share_milli_permille) + "|" +
         std::to_string(link.scheduling_flow_milli_units_day) + "|" +
         std::to_string(link.scheduling_capacity_milli_units_day) + "|" +
         std::to_string(link.scheduling_loss_milli_units_day);
}
}  // namespace detail

inline std::vector<Diagnostic210> diagnostics210(
    const State210& state) {
  std::vector<Diagnostic210> out;
  if (state.facilities.size() > state.capacity) {
    out.push_back(detail::make_diagnostic210(
        DiagnosticKind210::CapacityExceeded, "facilities",
        "facilities", "capacity", state.facilities.size(), 0,
        "facilities=" + std::to_string(state.facilities.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility210& facility = state.facilities[i];
    if (!seen_facilities.insert(facility.id).second) {
      out.push_back(detail::make_diagnostic210(
          DiagnosticKind210::DuplicateFacilityId, "facility",
          facility.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank210(facility.name)) {
      out.push_back(detail::make_diagnostic210(
          DiagnosticKind210::EmptyFacilityName, "facility",
          facility.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain210& domain :
         detail::facility_domains210(facility)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic210(
          DiagnosticKind210::ParameterOutOfRange, "facility",
          facility.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::facility_kind_conflict210(facility, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic210(
          DiagnosticKind210::FacilityKindConflict, "facility",
          facility.id, conflict_field, i, 0,
          std::string("facility_kind=") +
              facility_kind_name210(facility.kind) + ":" +
              conflict));
    }
    if (resource_residual210(facility) != 0) {
      out.push_back(detail::make_diagnostic210(
          DiagnosticKind210::ResourceImbalance, "facility",
          facility.id, "resource_inbound_milli_units_day", i, 0,
          "resource_inbound_milli_units_day=" +
              std::to_string(facility.resource_inbound_milli_units_day) +
              ":resource_outbound_milli_units_day=" +
              std::to_string(facility.resource_outbound_milli_units_day) +
              ":resource_losses_milli_units_day=" +
              std::to_string(
                  facility.resource_losses_milli_units_day) +
              ":residual=" +
              std::to_string(resource_residual210(facility)) +
              ":expected=resource_inbound_equals_outbound_plus_losses"));
    }
    if (facility.daily_order_demand_milli_units >
        facility.daily_service_capacity_milli_units) {
      out.push_back(detail::make_diagnostic210(
          DiagnosticKind210::CapacityExceeded, "facility",
          facility.id, "daily_service_capacity_milli_units", i, 0,
          "daily_order_demand_milli_units=" +
              std::to_string(
                  facility.daily_order_demand_milli_units) +
              ":daily_service_capacity_milli_units=" +
              std::to_string(
                  facility.daily_service_capacity_milli_units)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node210& node : facility.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node210& node = facility.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::DuplicateNodeId, "node",
            facility.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain210& domain :
           detail::node_domains210(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::ParameterOutOfRange, "node",
            facility.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree210(facility, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::IsolatedNode, "node", facility.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name210(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind210::PickupGate &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=pickup_gate:degree=" +
                std::to_string(degree) +
                ":expected=pickup_gate_degree_one"));
      } else if (node.kind == NodeKind210::DispatchRoom &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=dispatch_room:degree=" +
                std::to_string(degree) +
                ":expected=scheduling_degree_at_least_two"));
      }
      // Net resource flow sign must agree with the node kind:
      // fleet_dock >= 0, vehicle_bank <= 0, passive
      // exactly 0, order_bank either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind210::FleetDock &&
          node.kind != NodeKind210::VehicleBank &&
          node.kind != NodeKind210::OrderBank;
      if ((node.kind == NodeKind210::FleetDock &&
           node.net_resource_flow_milli_units_day < 0) ||
          (node.kind == NodeKind210::VehicleBank &&
           node.net_resource_flow_milli_units_day > 0) ||
          (passive && node.net_resource_flow_milli_units_day != 0)) {
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::TopologyConflict, "node",
            facility.id, node.id + ":net_resource_flow_milli_units_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name210(node.kind) +
                ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":expected=net_flow_sign_matches_kind"));
      }
      if (node.net_resource_flow_milli_units_day >
              node.scheduling_capacity_milli_units_day ||
          node.net_resource_flow_milli_units_day <
              -node.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::CapacityExceeded, "node",
            facility.id, node.id + ":scheduling_capacity_milli_units_day",
            i, s,
            "node=" + node.id + ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":scheduling_capacity_milli_units_day=" +
                std::to_string(node.scheduling_capacity_milli_units_day)));
      }
      if (node.kind != NodeKind210::OrderBank &&
          (node.operating_vehicles_milli_units != 0 ||
           node.vehicle_capacity_milli_units != 0)) {
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::TopologyConflict, "node",
            facility.id, node.id + ":operating_vehicles_milli_units",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name210(node.kind) +
                ":operating_vehicles_milli_units=" +
                std::to_string(node.operating_vehicles_milli_units) +
                ":vehicle_capacity_milli_units=" +
                std::to_string(
                    node.vehicle_capacity_milli_units) +
                ":expected=order_bank_node_only"));
      }
      if (node.kind == NodeKind210::OrderBank &&
          node.net_resource_flow_milli_units_day != 0 &&
          node.vehicle_capacity_milli_units == 0) {
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::TopologyConflict, "node",
            facility.id, node.id + ":vehicle_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":kind=order_bank:net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":vehicle_capacity_milli_units=0"
                ":expected=vehicle_capacity_for_net_flow"));
      }
      if (node.operating_vehicles_milli_units >
          node.vehicle_capacity_milli_units) {
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::CapacityExceeded, "node",
            facility.id, node.id + ":vehicle_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":operating_vehicles_milli_units=" +
                std::to_string(node.operating_vehicles_milli_units) +
                ":vehicle_capacity_milli_units=" +
                std::to_string(
                    node.vehicle_capacity_milli_units)));
      }
      // RideClass definition agreement, congestion,
      // vehicle_saturation and temperature window. Only
      // order_bank / vehicle_bank author a ride class.
      const bool authoring =
          node.kind == NodeKind210::OrderBank ||
          node.kind == NodeKind210::VehicleBank;
      if ((authoring && node.ride_class == RideClass210::Empty) ||
          (!authoring && node.ride_class != RideClass210::Empty) ||
          (authoring &&
           (node.service_stage_milli < 1000 ||
            node.dispatch_need_milli_units_day <= 0 ||
            node.driver_need_milli_units_day <= 0)) ||
          (!authoring &&
           (node.service_stage_milli != 0 ||
            node.dispatch_need_milli_units_day != 0 ||
            node.driver_need_milli_units_day != 0))) {
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::TopologyConflict, "node",
            facility.id, node.id + ":ride_class", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name210(node.kind) +
                ":ride_class=" + ride_class_name210(node.ride_class) +
                ":service_stage_milli=" +
                std::to_string(node.service_stage_milli) +
                ":dispatch_need_milli_units_day=" +
                std::to_string(
                    node.dispatch_need_milli_units_day) +
                ":driver_need_milli_units_day=" +
                std::to_string(
                    node.driver_need_milli_units_day) +
                ":expected=ride_class_definition_matches_kind"));
      }
      if (authoring && node.ride_class != RideClass210::Empty &&
          node.dispatch_need_milli_units_day > 0 &&
          node.service_readiness_share_milli_permille <
              node.dispatch_need_milli_units_day *
                  kCongestionPerDispatchNeed210) {
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::CongestionRisk, "node", facility.id,
            node.id + ":service_readiness_share_milli_permille", i, s,
            "node=" + node.id +
                ":ride_class=" + ride_class_name210(node.ride_class) +
                ":service_readiness_share_milli_permille=" +
                std::to_string(
                    node.service_readiness_share_milli_permille) +
                ":dispatch_need_milli_units_day=" +
                std::to_string(
                    node.dispatch_need_milli_units_day) +
                ":expected=service_readiness_share_at_least_twenty_per_"
                "dispatch_need"));
      }
      // VehicleSaturation: operating vehicles above 900 permille
      // of vehicle capacity; comfort_ride ride_class and
      // premium_limo facilities are exempt.
      if (node.kind == NodeKind210::OrderBank &&
          node.ride_class != RideClass210::Empty &&
          node.ride_class != RideClass210::ComfortRide &&
          facility.kind != FacilityKind210::PremiumLimo &&
          node.vehicle_capacity_milli_units > 0 &&
          node.operating_vehicles_milli_units * 1000 >
              kVehicleSaturationOccupancyPermille210 *
                  node.vehicle_capacity_milli_units) {
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::VehicleSaturationRisk, "node", facility.id,
            node.id + ":operating_vehicles_milli_units", i, s,
            "node=" + node.id +
                ":ride_class=" + ride_class_name210(node.ride_class) +
                ":operating_vehicles_milli_units=" +
                std::to_string(node.operating_vehicles_milli_units) +
                ":vehicle_capacity_milli_units=" +
                std::to_string(
                    node.vehicle_capacity_milli_units) +
                ":expected=stored_at_most_900_permille_of_"
                "vehicle_capacity_or_comfort_ride_or_"
                "premium_limo_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (authoring && node.ride_class != RideClass210::Empty &&
           (facility.temperature_milli_c <
                node.temp_min_milli_c ||
            facility.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::TemperatureConflict, "node",
            facility.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":ride_class=" + ride_class_name210(node.ride_class) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":facility_temperature_milli_c=" +
                std::to_string(facility.temperature_milli_c) +
                ":expected=ambient_inside_ride_class_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link210& link = facility.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::DuplicateLink, "link",
            facility.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature210(link))
               .second) {
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::DuplicateLink, "link",
            facility.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain210& domain :
           detail::link_domains210(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::ParameterOutOfRange, "link",
            facility.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict210(facility, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::TopologyConflict, "link",
            facility.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::scheduling_loss_conflict210(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::SchedulingLossConflict, "link",
            facility.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.scheduling_flow_milli_units_day >
          link.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::CapacityExceeded, "link",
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
        out.push_back(detail::make_diagnostic210(
            DiagnosticKind210::DanglingNode, "link",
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
    const std::size_t components = component_count210(facility);
    if (components > 1) {
      out.push_back(detail::make_diagnostic210(
          DiagnosticKind210::DisconnectedComponent, "facility",
          facility.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (facility.nodes.size() > state.max_nodes_per_facility) {
      out.push_back(detail::make_diagnostic210(
          DiagnosticKind210::CapacityExceeded, "facility",
          facility.id, "nodes", i, facility.nodes.size(),
          "nodes=" + std::to_string(facility.nodes.size()) +
              ":max_nodes_per_facility=" +
              std::to_string(state.max_nodes_per_facility)));
    }
    if (facility.links.size() >
        state.max_links_per_facility) {
      out.push_back(detail::make_diagnostic210(
          DiagnosticKind210::CapacityExceeded, "facility",
          facility.id, "links", i, facility.links.size(),
          "links=" +
              std::to_string(facility.links.size()) +
              ":max_links_per_facility=" +
              std::to_string(state.max_links_per_facility)));
    }
    const std::int64_t total = total_length210(facility);
    if (total > state.max_total_length_per_facility) {
      out.push_back(detail::make_diagnostic210(
          DiagnosticKind210::CapacityExceeded, "facility",
          facility.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_facility=" +
              std::to_string(state.max_total_length_per_facility)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count210(const State210& state) {
  return diagnostics210(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, facility_kind conflict, dispatch_room imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason210(
    const State210& state, const std::string& facility_id) {
  std::size_t rows = 0;
  for (const Facility210& row : state.facilities)
    if (row.id == facility_id) ++rows;
  if (rows > 1) return "DuplicateFacilityId";
  for (const Diagnostic210& diagnostic :
       diagnostics210(state)) {
    if (diagnostic.subject != facility_id) continue;
    if (diagnostic.kind == DiagnosticKind210::EmptyFacilityName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind210::DuplicateFacilityId)
      continue;
    return diagnostic_kind_name210(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct FacilityEvaluation210 {
  std::string facility_id;
  bool known = false;
  bool withheld = true;
  FacilityKind210 kind = FacilityKind210::RideHailingPlatform;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t scheduling_count = 0;
  std::size_t fleet_dock_count = 0;
  std::size_t vehicle_bank_count = 0;
  std::size_t order_bank_count = 0;
  std::int64_t total_net_resource_flow_milli_units_day = 0;
  std::int64_t total_operating_vehicles_milli_units = 0;
  std::int64_t total_vehicle_capacity_milli_units = 0;
  std::int64_t case_fill_permille = 0;
  std::int64_t mean_service_stage_milli = 0;
  std::int64_t total_dispatch_need_milli_units_day = 0;
  std::int64_t mean_driver_need_milli_units_day = 0;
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

inline FacilityEvaluation210 evaluate_facility210(
    const State210& state, const std::string& facility_id) {
  FacilityEvaluation210 evaluation;
  evaluation.facility_id = facility_id;
  const Facility210* facility = state.find_facility(facility_id);
  if (facility == nullptr) {
    evaluation.status = detail::err210(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=UnknownFacility");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = facility->kind;
  evaluation.node_count = distinct_nodes210(*facility).size();
  evaluation.link_count =
      distinct_links210(*facility).size();
  evaluation.component_count = component_count210(*facility);
  evaluation.scheduling_count =
      node_kind_count210(*facility, NodeKind210::DispatchRoom);
  evaluation.fleet_dock_count =
      node_kind_count210(*facility, NodeKind210::FleetDock);
  evaluation.vehicle_bank_count =
      node_kind_count210(*facility, NodeKind210::VehicleBank);
  evaluation.order_bank_count =
      node_kind_count210(*facility, NodeKind210::OrderBank);
  for (const Node210* node : distinct_nodes210(*facility)) {
    evaluation.total_net_resource_flow_milli_units_day +=
        node->net_resource_flow_milli_units_day;
    evaluation.total_operating_vehicles_milli_units +=
        node->operating_vehicles_milli_units;
    evaluation.total_vehicle_capacity_milli_units +=
        node->vehicle_capacity_milli_units;
  }
  if (evaluation.total_vehicle_capacity_milli_units > 0)
    evaluation.case_fill_permille =
        evaluation.total_operating_vehicles_milli_units * 1000 /
        evaluation.total_vehicle_capacity_milli_units;
  evaluation.mean_service_stage_milli =
      mean_service_stage210(*facility);
  evaluation.total_dispatch_need_milli_units_day =
      total_dispatch_need210(*facility);
  evaluation.mean_driver_need_milli_units_day =
      mean_driver_need210(*facility);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count210(*facility);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count210(*facility);
  evaluation.distinct_channel_class_count =
      distinct_channel_class_count210(*facility);
  evaluation.total_length_milli_km = total_length210(*facility);
  evaluation.total_link_scheduling_flow_milli_units_day =
      total_link_scheduling_flow210(*facility);
  evaluation.total_link_scheduling_capacity_milli_units_day =
      total_link_scheduling_capacity210(*facility);
  evaluation.mean_service_radius_milli_km =
      mean_service_radius210(*facility);
  evaluation.mean_leg_count_milli =
      mean_leg_count210(*facility);
  evaluation.resource_residual_milli_units_day =
      resource_residual210(*facility);
  evaluation.demand_ratio_permille =
      demand_ratio_permille210(*facility);
  evaluation.connectivity_permille =
      connectivity_permille210(*facility);
  evaluation.health_permille = health_permille210(*facility);
  const std::string reason =
      detail::withheld_reason210(state, facility_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err210(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct FacilityRow210 {
  std::string facility_id;
  std::string name;
  std::string kind;
  std::int64_t site_area_milli_m2 = 0;
  std::int64_t operational_power_milli_kw = 0;
  std::int64_t daily_order_demand_milli_units = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t vehicle_bank_count = 0;
  std::int64_t mean_service_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<FacilityRow210> facility_rows210(
    const State210& state) {
  const std::vector<Diagnostic210> diagnostics =
      diagnostics210(state);
  std::vector<FacilityRow210> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility210& facility = state.facilities[i];
    FacilityRow210 row;
    row.facility_id = facility.id;
    row.name = facility.name;
    row.kind = facility_kind_name210(facility.kind);
    row.site_area_milli_m2 = facility.site_area_milli_m2;
    row.operational_power_milli_kw = facility.operational_power_milli_kw;
    row.daily_order_demand_milli_units =
        facility.daily_order_demand_milli_units;
    row.node_count = distinct_nodes210(facility).size();
    row.link_count = distinct_links210(facility).size();
    row.vehicle_bank_count =
        node_kind_count210(facility, NodeKind210::VehicleBank);
    row.mean_service_stage_milli =
        mean_service_stage210(facility);
    row.connectivity_permille =
        connectivity_permille210(facility);
    row.demand_ratio_permille =
        demand_ratio_permille210(facility);
    row.status = "ok";
    for (const Diagnostic210& diagnostic : diagnostics) {
      if (diagnostic.subject == facility.id &&
          diagnostic.index == i &&
          diagnostic.entity != "facilities") {
        row.status = diagnostic_kind_name210(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(facility.id).second && row.status == "ok")
      row.status = "DuplicateFacilityId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow210 {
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

inline std::vector<LinkRow210> link_rows210(
    const State210& state) {
  const std::vector<Diagnostic210> diagnostics =
      diagnostics210(state);
  std::vector<LinkRow210> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility210& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link210& link = facility.links[s];
      LinkRow210 row;
      row.facility_id = facility.id;
      row.link_id = link.id;
      row.kind = link_kind_name210(link.kind);
      row.channel_class = channel_class_name210(link.channel_class);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.service_radius_milli_km = link.service_radius_milli_km;
      row.scheduling_flow_milli_units_day = link.scheduling_flow_milli_units_day;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic210& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name210(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow210 {
  std::string facility_id;
  std::string node_id;
  std::string kind;
  std::string ride_class;
  std::int64_t service_stage_milli = 0;
  std::int64_t service_readiness_share_milli_permille = 0;
  std::int64_t dispatch_need_milli_units_day = 0;
  std::int64_t driver_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow210> node_rows210(
    const State210& state) {
  const std::vector<Diagnostic210> diagnostics =
      diagnostics210(state);
  std::vector<NodeRow210> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility210& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node210& node = facility.nodes[s];
      NodeRow210 row;
      row.facility_id = facility.id;
      row.node_id = node.id;
      row.kind = node_kind_name210(node.kind);
      row.ride_class = ride_class_name210(node.ride_class);
      row.service_stage_milli = node.service_stage_milli;
      row.service_readiness_share_milli_permille =
          node.service_readiness_share_milli_permille;
      row.dispatch_need_milli_units_day =
          node.dispatch_need_milli_units_day;
      row.driver_need_milli_units_day =
          node.driver_need_milli_units_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic210& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name210(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary210 {
  std::size_t facility_count = 0;
  std::size_t distinct_facility_count = 0;
  std::size_t node_count = 0;     // distinct facilities/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct facilities (a
  // withheld facility still contributes its authored
  // numbers here, as in road167; the per-facility
  // evaluation is what withholds).
  std::int64_t total_daily_order_demand_milli_units = 0;
  std::int64_t mean_daily_order_demand_milli_units = 0;
  std::int64_t total_site_area_milli_m2 = 0;
  std::int64_t mean_site_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_resource_outbound_milli_units_day = 0;
  std::int64_t total_resource_inbound_milli_units_day = 0;
  std::int64_t total_resource_losses_milli_units_day = 0;
  std::int64_t total_operating_vehicles_milli_units = 0;
  std::int64_t total_vehicle_capacity_milli_units = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t vehicle_bank_count = 0;
  std::size_t order_bank_count = 0;
  std::int64_t mean_service_stage_milli = 0;
  std::int64_t total_dispatch_need_milli_units_day = 0;
  std::size_t withheld_facility_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t facility_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary210 summary210(const State210& state) {
  Summary210 summary;
  summary.facility_count = state.facilities.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t service_stage_sum = 0;
  std::set<std::string> seen;
  for (const Facility210& facility : state.facilities) {
    if (!seen.insert(facility.id).second) continue;
    ++summary.distinct_facility_count;
    summary.node_count += distinct_nodes210(facility).size();
    summary.link_count +=
        distinct_links210(facility).size();
    summary.total_daily_order_demand_milli_units +=
        facility.daily_order_demand_milli_units;
    summary.total_site_area_milli_m2 +=
        facility.site_area_milli_m2;
    summary.total_length_milli_km += total_length210(facility);
    summary.total_resource_outbound_milli_units_day +=
        facility.resource_outbound_milli_units_day;
    summary.total_resource_inbound_milli_units_day +=
        facility.resource_inbound_milli_units_day;
    summary.total_resource_losses_milli_units_day +=
        facility.resource_losses_milli_units_day;
    for (const Node210* node : distinct_nodes210(facility)) {
      summary.total_operating_vehicles_milli_units +=
          node->operating_vehicles_milli_units;
      summary.total_vehicle_capacity_milli_units +=
          node->vehicle_capacity_milli_units;
    }
    temperature_sum += facility.temperature_milli_c;
    connectivity_sum += connectivity_permille210(facility);
    summary.vehicle_bank_count +=
        node_kind_count210(facility, NodeKind210::VehicleBank);
    summary.order_bank_count +=
        node_kind_count210(facility, NodeKind210::OrderBank);
    summary.total_dispatch_need_milli_units_day +=
        total_dispatch_need210(facility);
    for (const Node210* node : distinct_nodes210(facility))
      if (node->kind == NodeKind210::OrderBank ||
          node->kind == NodeKind210::VehicleBank)
        service_stage_sum += node->service_stage_milli;
    if (evaluate_facility210(state, facility.id).withheld)
      ++summary.withheld_facility_count;
  }
  if (summary.distinct_facility_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_facility_count);
    summary.mean_daily_order_demand_milli_units =
        summary.total_daily_order_demand_milli_units / distinct;
    summary.mean_site_area_milli_m2 =
        summary.total_site_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.order_bank_count +
          summary.vehicle_bank_count >
      0)
    summary.mean_service_stage_milli =
        service_stage_sum /
        static_cast<std::int64_t>(summary.order_bank_count +
                                  summary.vehicle_bank_count);
  const std::vector<Diagnostic210> diagnostics =
      diagnostics210(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic210& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind210::CapacityExceeded)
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
// on its order_route link (ParameterOutOfRange);
// windowless_fleet_depot authors an availability
// share under the fleet_depot window
// (FacilityKindConflict); imbalanced_ride_hailing_platform
// authors resource inbound above resource outbound
// plus resource losses (ResourceImbalance);
// dangling_ride_hailing_platform authors a access_route link
// into a node that does not
// exist (DanglingNode); disconnected_ride_hailing_platform
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_taxi_company row stands last
// (DuplicateFacilityId). north_taxi_company,
// coastal_ride_hailing_platform, harbor_fleet_depot,
// river_airport_taxi_stand and premium_limo_site are clean.
// Known total daily order demand 380000000
// milli units, mean daily order demand 38000000,
// total site area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct facilities; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the availability share
// into the fleet_depot window, rebalances
// resource outbound to resource inbound minus resource losses
// losses, repoints the dangling access_route at
// the fleet_dock node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten facilities, 60 nodes, 51 links,
// total length 219001 milli km, total
// resource outbound 390000000 milli units per day,
// mean connectivity 856 permille.
inline State210 make_demo_state210() {
  State210 state;
  state.capacity = 64;
  state.max_nodes_per_facility = 128;
  state.max_links_per_facility = 256;
  state.max_total_length_per_facility = 100000000;

  // Standard six-node / five-link facility:
  // fleet_dock, transfer_lane, boarding_curb,
  // vehicle_bank, order_bank (standard_ride ride_class,
  // established service stage),
  // order_bank and pickup_gate nodes; order_route,
  // vehicle_route, driver_route (order_route outside
  // driver_route facility kinds), connector and
  // access_route links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, FacilityKind210 kind,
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
    Facility210 facility = make_facility210(
        id, id, kind, catchment_span, area, operational_power, demand,
        capacity, inbound, resource_outbound, resource_losses, availability_window,
        temperature);
    const bool driver_route_ok =
        kind == FacilityKind210::RideHailingPlatform ||
        kind == FacilityKind210::FleetDepot ||
        kind == FacilityKind210::AirportTaxiStand ||
        kind == FacilityKind210::CorporateFleet;
    const bool premium_limo = kind == FacilityKind210::PremiumLimo;
    const std::int64_t share = premium_limo ? 10000 : 20000;
    const std::int64_t scheduling_loss = 1000000 * share / 1000000;
    const ChannelClass210 main_channel_class =
        premium_limo ? ChannelClass210::ControlConsole
             : (kind == FacilityKind210::TaxiCompany
                    ? ChannelClass210::FleetVehicle
                    : ChannelClass210::OnDemandRide);
    const ChannelClass210 connector_channel_class =
        premium_limo ? ChannelClass210::ControlConsole : ChannelClass210::FleetVehicle;
    facility.nodes.push_back(make_node210(
        "fleet_dock_node", "FleetDock", NodeKind210::FleetDock,
        -12000000, 0, catchment_span, 5000000, 4000000));
    facility.nodes.push_back(make_node210(
        "transfer_lane_node", "TransferLane", NodeKind210::TransferLane,
        -4000000, 0, catchment_span, 6000000, 0));
    facility.nodes.push_back(make_node210(
        "boarding_curb_node", "BoardingCurb",
        NodeKind210::BoardingCurb, 0, 0, catchment_span, 4000000, 0));
    facility.nodes.push_back(make_node210(
        "vehicle_bank", "VehicleBank", NodeKind210::VehicleBank, 6000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node210(
        "order_bank_node", "OrderBank", NodeKind210::OrderBank,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    facility.nodes.push_back(make_node210(
        "pickup_gate_node", "PickupGate", NodeKind210::PickupGate, 10000000,
        0, catchment_span, 1000000, 0));
    facility.links.push_back(make_link210(
        "inbound_resource", "Inbound resource route", LinkKind210::OrderRoute,
        main_channel_class, "fleet_dock_node", "transfer_lane_node", 12000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link210(
        "vehicle_route", "Access link",
        LinkKind210::VehicleRoute,
        premium_limo ? ChannelClass210::ControlConsole : ChannelClass210::DriverShuttle,
        "transfer_lane_node", "boarding_curb_node", 2000, 2000, 70000, catchment_span,
        share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link210(
        "vehicle_bank_feed", "VehicleBank feed",
        driver_route_ok ? LinkKind210::DriverRoute : LinkKind210::OrderRoute,
        main_channel_class, "boarding_curb_node", "vehicle_bank", 5000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link210(
        "order_bank_tie", "OrderBank connector", LinkKind210::Connector,
        connector_channel_class, "transfer_lane_node", "order_bank_node", 3000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link210(
        "pickup_gate_access_route", "PickupGate access_route link", LinkKind210::AccessRoute,
        premium_limo ? ChannelClass210::ControlConsole
             : (kind == FacilityKind210::TaxiCompany
                    ? ChannelClass210::RiderAccess
                    : ChannelClass210::OnDemandRide),
        "vehicle_bank", "pickup_gate_node", 1000, 2000, 70000, catchment_span,
        share, 1000000, 2000000, scheduling_loss));
    return facility;
  };

  Facility210 north = standard(
      "north_taxi_company", FacilityKind210::TaxiCompany, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Facility210 city = standard(
      "coastal_ride_hailing_platform", FacilityKind210::RideHailingPlatform, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Facility210 harbor = standard(
      "harbor_fleet_depot", FacilityKind210::FleetDepot, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Facility210 river = standard(
      "river_airport_taxi_stand", FacilityKind210::AirportTaxiStand, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Facility210 premium_limo_site = standard(
      "premium_limo_site", FacilityKind210::PremiumLimo, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Facility210 broken = standard(
      "broken_main", FacilityKind210::RideHailingPlatform, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Facility210 windowless = standard(
      "windowless_fleet_depot", FacilityKind210::FleetDepot, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Facility210 imbalanced = standard(
      "imbalanced_ride_hailing_platform", FacilityKind210::RideHailingPlatform,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Facility210 dangling = standard(
      "dangling_ride_hailing_platform", FacilityKind210::RideHailingPlatform,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link210(
      "ghost_access_route", "Ghost access_route link", LinkKind210::AccessRoute,
      ChannelClass210::OnDemandRide, "transfer_lane_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Facility210 split = standard(
      "disconnected_ride_hailing_platform", FacilityKind210::RideHailingPlatform,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: fleet_dock/transfer_lane/boarding_curb and
  // vehicle_bank/order_bank/pickup_gate (the
  // dangling facility carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "vehicle_bank";
  split.links[2].to_node = "order_bank_node";
  split.links[3].from_node = "order_bank_node";
  split.links[3].to_node = "pickup_gate_node";

  state.facilities.push_back(north);
  state.facilities.push_back(city);
  state.facilities.push_back(harbor);
  state.facilities.push_back(river);
  state.facilities.push_back(premium_limo_site);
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
inline bool safe_byte210(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text210(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte210(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text210(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte210(static_cast<unsigned char>(c)))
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
    if (safe_byte210(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines210(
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
inline std::vector<std::string> split_fields210(
    const std::string& link) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin <= link.size()) {
    const std::size_t vehicle = link.find(' ', begin);
    if (vehicle == std::string::npos) {
      fields.push_back(link.substr(begin));
      break;
    }
    fields.push_back(link.substr(begin, vehicle - begin));
    begin = vehicle + 1;
  }
  return fields;
}
inline bool field_value210(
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
inline bool parse_u64_210(const std::string& text,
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
inline bool parse_i64_210(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_210(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag210(const std::string& text, bool* out) {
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
inline std::string malformed210(const std::string& where) {
  return err210("Malformed", where);
}
inline bool facility_kind_from210(const std::string& name,
                             FacilityKind210* out) {
  const FacilityKind210 all[] = {
      FacilityKind210::TaxiCompany,   FacilityKind210::RideHailingPlatform,
      FacilityKind210::FleetDepot, FacilityKind210::DispatchCenter,
      FacilityKind210::AirportTaxiStand,     FacilityKind210::CorporateFleet,
      FacilityKind210::PremiumLimo,    FacilityKind210::SharedMobilityHub};
  for (FacilityKind210 value : all)
    if (name == facility_kind_name210(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from210(const std::string& name,
                              NodeKind210* out) {
  const NodeKind210 all[] = {
      NodeKind210::DispatchRoom,    NodeKind210::PickupGate,
      NodeKind210::BoardingCurb,      NodeKind210::WaitingHall,
      NodeKind210::TransferLane, NodeKind210::FleetDock,
      NodeKind210::VehicleBank,      NodeKind210::OrderBank};
  for (NodeKind210 value : all)
    if (name == node_kind_name210(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from210(const std::string& name,
                                 LinkKind210* out) {
  const LinkKind210 all[] = {
      LinkKind210::OrderRoute, LinkKind210::DriverRoute,
      LinkKind210::Connector, LinkKind210::VehicleRoute,
      LinkKind210::DispatchRoute,   LinkKind210::AccessRoute};
  for (LinkKind210 value : all)
    if (name == link_kind_name210(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool channel_class_from210(const std::string& name,
                            ChannelClass210* out) {
  const ChannelClass210 all[] = {
      ChannelClass210::OnDemandRide, ChannelClass210::DriverShuttle,
      ChannelClass210::FleetVehicle,  ChannelClass210::RiderAccess,
      ChannelClass210::ControlConsole,    ChannelClass210::RemoteMonitoring};
  for (ChannelClass210 value : all)
    if (name == channel_class_name210(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool ride_class_from210(const std::string& name,
                         RideClass210* out) {
  const RideClass210 all[] = {
      RideClass210::Empty,   RideClass210::StandardRide,
      RideClass210::ComfortRide,     RideClass210::PremiumRide,
      RideClass210::GroupRide,  RideClass210::AccessibleRide,
      RideClass210::ScheduledRide, RideClass210::ReserveRide};
  for (RideClass210 value : all)
    if (name == ride_class_name210(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link210(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed210(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_210(link.substr(prefix.size()), &parsed)) {
    *error = malformed210(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed210(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize210(const State210& state) {
  std::string out = "weftforge-taxi210 1\n";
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
  for (const Facility210& facility : state.facilities) {
    out += "facility id=" + facility.id;
    out += " name=" + detail::encode_text210(facility.name);
    out += " facility_kind=";
    out += facility_kind_name210(facility.kind);
    out += " catchment_span_milli_km=" +
           std::to_string(facility.catchment_span_milli_km);
    out += " site_area_milli_m2=" +
           std::to_string(facility.site_area_milli_m2);
    out += " operational_power_milli_kw=" +
           std::to_string(facility.operational_power_milli_kw);
    out += " daily_order_demand_milli_units=" +
           std::to_string(facility.daily_order_demand_milli_units);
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
    for (const Node210& node : facility.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text210(node.name);
      out += " kind=";
      out += node_kind_name210(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " service_readiness_share_milli_permille=" +
             std::to_string(node.service_readiness_share_milli_permille);
      out += " scheduling_capacity_milli_units_day=" +
             std::to_string(node.scheduling_capacity_milli_units_day);
      out += " net_resource_flow_milli_units_day=" +
             std::to_string(node.net_resource_flow_milli_units_day);
      out += " operating_vehicles_milli_units=" +
             std::to_string(node.operating_vehicles_milli_units);
      out += " vehicle_capacity_milli_units=" +
             std::to_string(node.vehicle_capacity_milli_units);
      out += " ride_class=";
      out += ride_class_name210(node.ride_class);
      out += " service_stage_milli=" +
             std::to_string(node.service_stage_milli);
      out += " dispatch_need_milli_units_day=" +
             std::to_string(node.dispatch_need_milli_units_day);
      out += " driver_need_milli_units_day=" +
             std::to_string(
                 node.driver_need_milli_units_day);
      out += " temp_min_milli_c=" +
             std::to_string(node.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(node.temp_max_milli_c);
      out += "\n";
    }
    for (const Link210& link : facility.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text210(link.name);
      out += " kind=";
      out += link_kind_name210(link.kind);
      out += " channel_class=";
      out += channel_class_name210(link.channel_class);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " leg_count_milli=" +
             std::to_string(link.leg_count_milli);
      out += " driver_capacity_milli_persons=" +
             std::to_string(link.driver_capacity_milli_persons);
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
inline std::string deserialize210(const std::string& text,
                                  State210* target) {
  if (target == nullptr)
    return detail::err210("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines210(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-taxi210 1")
    return detail::malformed210("header");
  State210 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields210(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value210(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value210(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value210(fields, 3,
                                "max_nodes_per_facility",
                                &max_nodes) ||
        !detail::field_value210(fields, 4,
                                "max_links_per_facility",
                                &max_links) ||
        !detail::field_value210(
            fields, 5, "max_total_length_per_facility",
            &max_length))
      return detail::malformed210("settings");
    bool authored_only = false;
    if (!detail::parse_flag210(authored, &authored_only))
      return detail::malformed210("settings_authored_only");
    if (!authored_only)
      return detail::err210("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_210(capacity, &parsed) ||
        parsed > kMaxFacilitys210)
      return detail::malformed210("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_210(max_nodes, &parsed) ||
        parsed > kMaxNodesPerFacility210)
      return detail::malformed210("settings_max_nodes");
    candidate.max_nodes_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_210(max_links, &parsed) ||
        parsed > kMaxLinksPerFacility210)
      return detail::malformed210("settings_max_links");
    candidate.max_links_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_210(
            max_length, &candidate.max_total_length_per_facility))
      return detail::malformed210("settings_max_length");
  }
  std::size_t facility_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link210(next(), "facilities",
                                     kMaxFacilitys210,
                                     &facility_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < facility_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields210(next());
    if (fields.size() != 16 || fields[0] != "facility")
      return detail::malformed210("facility_shape");
    Facility210 facility;
    std::string value;
    if (!detail::field_value210(fields, 1, "id", &facility.id))
      return detail::malformed210("facility_id_field");
    if (!detail::field_value210(fields, 2, "name", &value) ||
        !detail::decode_text210(value, &facility.name))
      return detail::malformed210("facility_name_escape");
    if (!detail::field_value210(fields, 3, "facility_kind",
                                &value) ||
        !detail::facility_kind_from210(value, &facility.kind))
      return detail::malformed210("facility_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value210(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_210(value, out);
    };
    if (!number(4, "catchment_span_milli_km",
                &facility.catchment_span_milli_km))
      return detail::malformed210("facility_catchment_span");
    if (!number(5, "site_area_milli_m2",
                &facility.site_area_milli_m2))
      return detail::malformed210("facility_site_area");
    if (!number(6, "operational_power_milli_kw",
                &facility.operational_power_milli_kw))
      return detail::malformed210("facility_annual_operational_power");
    if (!number(7, "daily_order_demand_milli_units",
                &facility.daily_order_demand_milli_units))
      return detail::malformed210("facility_daily_order_demand");
    if (!number(8, "daily_service_capacity_milli_units",
                &facility.daily_service_capacity_milli_units))
      return detail::malformed210("facility_daily_service_capacity");
    if (!number(9, "resource_inbound_milli_units_day",
                &facility.resource_inbound_milli_units_day))
      return detail::malformed210("facility_resource_inbound");
    if (!number(10, "resource_outbound_milli_units_day",
                &facility.resource_outbound_milli_units_day))
      return detail::malformed210("facility_resource_outbound");
    if (!number(11, "resource_losses_milli_units_day",
                &facility.resource_losses_milli_units_day))
      return detail::malformed210("facility_resource_losses");
    if (!number(12, "availability_share_milli_permille",
                &facility.availability_share_milli_permille))
      return detail::malformed210("facility_availability_share");
    if (!number(13, "temperature_milli_c",
                &facility.temperature_milli_c))
      return detail::malformed210("facility_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value210(fields, 14, "nodes", &value) ||
        !detail::parse_u64_210(value, &node_count) ||
        node_count > kMaxNodesPerFacility210)
      return detail::malformed210("facility_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value210(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_210(value, &link_count) ||
        link_count > kMaxLinksPerFacility210)
      return detail::malformed210("facility_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields210(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed210("node_shape");
      Node210 node;
      if (!detail::field_value210(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed210("node_id_field");
      if (!detail::field_value210(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text210(value, &node.name))
        return detail::malformed210("node_name_escape");
      if (!detail::field_value210(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from210(value, &node.kind))
        return detail::malformed210("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value210(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_210(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed210("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed210("node_y");
      if (!node_number(6, "service_readiness_share_milli_permille",
                       &node.service_readiness_share_milli_permille))
        return detail::malformed210("node_service_readiness_share");
      if (!node_number(7, "scheduling_capacity_milli_units_day",
                       &node.scheduling_capacity_milli_units_day))
        return detail::malformed210("node_scheduling_capacity");
      if (!node_number(8, "net_resource_flow_milli_units_day",
                       &node.net_resource_flow_milli_units_day))
        return detail::malformed210("node_net_flow");
      if (!node_number(9, "operating_vehicles_milli_units",
                       &node.operating_vehicles_milli_units))
        return detail::malformed210("node_operating_vehicles");
      if (!node_number(10, "vehicle_capacity_milli_units",
                       &node.vehicle_capacity_milli_units))
        return detail::malformed210("node_vehicle_capacity");
      if (!detail::field_value210(node_fields, 11, "ride_class",
                                  &value) ||
          !detail::ride_class_from210(value, &node.ride_class))
        return detail::malformed210("node_ride_class");
      if (!node_number(12, "service_stage_milli",
                       &node.service_stage_milli))
        return detail::malformed210("node_service_stage");
      if (!node_number(13, "dispatch_need_milli_units_day",
                       &node.dispatch_need_milli_units_day))
        return detail::malformed210("node_dispatch_need");
      if (!node_number(14, "driver_need_milli_units_day",
                       &node.driver_need_milli_units_day))
        return detail::malformed210("node_driver_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed210("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed210("node_temp_max");
      facility.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields210(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed210("link_shape");
      Link210 link;
      if (!detail::field_value210(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed210("link_id_field");
      if (!detail::field_value210(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text210(value, &link.name))
        return detail::malformed210("link_name_escape");
      if (!detail::field_value210(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from210(value, &link.kind))
        return detail::malformed210("link_kind");
      if (!detail::field_value210(link_fields, 4, "channel_class",
                                  &value) ||
          !detail::channel_class_from210(value, &link.channel_class))
        return detail::malformed210("link_channel_class");
      if (!detail::field_value210(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed210("link_from_node_field");
      if (!detail::field_value210(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed210("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value210(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_210(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed210("link_length");
      if (!link_number(8, "leg_count_milli",
                          &link.leg_count_milli))
        return detail::malformed210("link_leg_count");
      if (!link_number(9, "driver_capacity_milli_persons",
                          &link.driver_capacity_milli_persons))
        return detail::malformed210("link_section");
      if (!link_number(10, "service_radius_milli_km",
                          &link.service_radius_milli_km))
        return detail::malformed210("link_pressure_rating");
      if (!link_number(11, "scheduling_loss_share_milli_permille",
                          &link.scheduling_loss_share_milli_permille))
        return detail::malformed210("link_scheduling_loss_share");
      if (!link_number(12, "scheduling_flow_milli_units_day",
                          &link.scheduling_flow_milli_units_day))
        return detail::malformed210("link_flow");
      if (!link_number(13, "scheduling_capacity_milli_units_day",
                          &link.scheduling_capacity_milli_units_day))
        return detail::malformed210("link_scheduling_capacity");
      if (!link_number(14, "scheduling_loss_milli_units_day",
                          &link.scheduling_loss_milli_units_day))
        return detail::malformed210("link_scheduling_loss");
      facility.links.push_back(link);
    }
    candidate.facilities.push_back(facility);
  }
  if (next() != "end") return detail::malformed210("missing_end");
  if (at != links.size()) return detail::malformed210("trailing");
  const std::string error = validate_state210(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity210(
    const Diagnostic210& diagnostic) {
  return std::string(diagnostic_kind_name210(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit210(State210* state,
                             State210 candidate) {
  const std::string error = validate_state210(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic210& diagnostic : diagnostics210(*state))
    ++before[diagnostic_identity210(diagnostic)];
  for (const Diagnostic210& diagnostic :
       diagnostics210(candidate)) {
    const std::string identity =
        diagnostic_identity210(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err210("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Facility210* mutable_facility210(State210* state,
                                      const std::string& id) {
  for (Facility210& facility : state->facilities)
    if (facility.id == id) return &facility;
  return nullptr;
}
inline Node210* mutable_node210(Facility210* facility,
                                const std::string& node_id) {
  for (Node210& node : facility->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link210* mutable_link210(
    Facility210* facility, const std::string& link_id) {
  for (Link210& link : facility->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string facility_unknown210(const std::string& id) {
  return err210("FacilityUnknown", "facility=" + id);
}
inline std::string node_unknown210(const std::string& id,
                                   const std::string& node_id) {
  return err210("NodeUnknown",
                "facility=" + id + ":node=" + node_id);
}
inline std::string link_unknown210(
    const std::string& id, const std::string& link_id) {
  return err210("LinkUnknown",
                "facility=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_facility210(State210* state,
                                  const Facility210& facility) {
  if (state == nullptr)
    return detail::err210("NullTarget", "add_facility");
  State210 candidate = *state;
  candidate.facilities.push_back(facility);
  return detail::commit210(state, std::move(candidate));
}

inline std::string remove_facility210(State210* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err210("NullTarget", "remove_facility");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown210(id);
  State210 candidate = *state;
  candidate.facilities.erase(
      std::remove_if(candidate.facilities.begin(),
                     candidate.facilities.end(),
                     [&id](const Facility210& facility) {
                       return facility.id == id;
                     }),
      candidate.facilities.end());
  return detail::commit210(state, std::move(candidate));
}

inline std::string rename_facility_id210(
    State210* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err210("NullTarget", "rename_facility_id");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown210(id);
  State210 candidate = *state;
  detail::mutable_facility210(&candidate, id)->id = new_id;
  return detail::commit210(state, std::move(candidate));
}

inline std::string set_facility_name210(State210* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err210("NullTarget", "set_facility_name");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown210(id);
  State210 candidate = *state;
  detail::mutable_facility210(&candidate, id)->name = name;
  return detail::commit210(state, std::move(candidate));
}

// Facility kind and every facility parameter atomically,
// so no intermediate FacilityKindConflict or
// ResourceImbalance is created.
inline std::string set_facility_params210(
    State210* state, const std::string& id, FacilityKind210 kind,
    std::int64_t catchment_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t operational_power_milli_kw,
    std::int64_t daily_order_demand_milli_units,
    std::int64_t daily_service_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err210("NullTarget", "set_facility_params");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown210(id);
  State210 candidate = *state;
  Facility210* facility = detail::mutable_facility210(&candidate, id);
  facility->kind = kind;
  facility->catchment_span_milli_km = catchment_span_milli_km;
  facility->site_area_milli_m2 = site_area_milli_m2;
  facility->operational_power_milli_kw = operational_power_milli_kw;
  facility->daily_order_demand_milli_units =
      daily_order_demand_milli_units;
  facility->daily_service_capacity_milli_units =
      daily_service_capacity_milli_units;
  facility->resource_inbound_milli_units_day = resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day = resource_outbound_milli_units_day;
  facility->resource_losses_milli_units_day =
      resource_losses_milli_units_day;
  facility->availability_share_milli_permille =
      availability_share_milli_permille;
  facility->temperature_milli_c = temperature_milli_c;
  return detail::commit210(state, std::move(candidate));
}

inline std::string add_node210(State210* state,
                               const std::string& facility_id,
                               const Node210& node) {
  if (state == nullptr)
    return detail::err210("NullTarget", "add_node");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown210(facility_id);
  State210 candidate = *state;
  detail::mutable_facility210(&candidate, facility_id)
      ->nodes.push_back(node);
  return detail::commit210(state, std::move(candidate));
}

inline std::string remove_node210(State210* state,
                                  const std::string& facility_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err210("NullTarget", "remove_node");
  const Facility210* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown210(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown210(facility_id, node_id);
  State210 candidate = *state;
  Facility210* target =
      detail::mutable_facility210(&candidate, facility_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node210& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit210(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same facility, in the
// same candidate.
inline std::string rename_node_id210(
    State210* state, const std::string& facility_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err210("NullTarget", "rename_node_id");
  const Facility210* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown210(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown210(facility_id, node_id);
  State210 candidate = *state;
  Facility210* target =
      detail::mutable_facility210(&candidate, facility_id);
  detail::mutable_node210(target, node_id)->id = new_id;
  for (Link210& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit210(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node210(State210* state,
                               const std::string& facility_id,
                               const Node210& node) {
  if (state == nullptr)
    return detail::err210("NullTarget", "set_node");
  const Facility210* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown210(facility_id);
  if (facility->find_node(node.id) == nullptr)
    return detail::node_unknown210(facility_id, node.id);
  State210 candidate = *state;
  *detail::mutable_node210(
      detail::mutable_facility210(&candidate, facility_id),
      node.id) = node;
  return detail::commit210(state, std::move(candidate));
}

inline std::string add_link210(State210* state,
                                  const std::string& facility_id,
                                  const Link210& link) {
  if (state == nullptr)
    return detail::err210("NullTarget", "add_link");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown210(facility_id);
  State210 candidate = *state;
  detail::mutable_facility210(&candidate, facility_id)
      ->links.push_back(link);
  return detail::commit210(state, std::move(candidate));
}

inline std::string remove_link210(
    State210* state, const std::string& facility_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err210("NullTarget", "remove_link");
  const Facility210* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown210(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown210(facility_id, link_id);
  State210 candidate = *state;
  Facility210* target =
      detail::mutable_facility210(&candidate, facility_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link210& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit210(state, std::move(candidate));
}

inline std::string rename_link_id210(
    State210* state, const std::string& facility_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err210("NullTarget", "rename_link_id");
  const Facility210* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown210(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown210(facility_id, link_id);
  State210 candidate = *state;
  detail::mutable_link210(
      detail::mutable_facility210(&candidate, facility_id),
      link_id)
      ->id = new_id;
  return detail::commit210(state, std::move(candidate));
}

// Kind, channel_class, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or SchedulingLossConflict is
// created.
inline std::string set_link210(State210* state,
                                  const std::string& facility_id,
                                  const Link210& link) {
  if (state == nullptr)
    return detail::err210("NullTarget", "set_link");
  const Facility210* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown210(facility_id);
  if (facility->find_link(link.id) == nullptr)
    return detail::link_unknown210(facility_id, link.id);
  State210 candidate = *state;
  *detail::mutable_link210(
      detail::mutable_facility210(&candidate, facility_id),
      link.id) = link;
  return detail::commit210(state, std::move(candidate));
}

inline std::string swap_link210(State210* state,
                                   const std::string& facility_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err210("NullTarget", "swap_link");
  const Facility210* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown210(facility_id);
  if (facility->find_link(first_id) == nullptr)
    return detail::link_unknown210(facility_id, first_id);
  if (facility->find_link(second_id) == nullptr)
    return detail::link_unknown210(facility_id, second_id);
  State210 candidate = *state;
  Facility210* target =
      detail::mutable_facility210(&candidate, facility_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit210(state, std::move(candidate));
}

inline std::string set_capacity210(State210* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err210("NullTarget", "set_capacity");
  State210 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit210(state, std::move(candidate));
}

inline std::string set_limits210(
    State210* state, std::size_t max_nodes_per_facility,
    std::size_t max_links_per_facility,
    std::int64_t max_total_length_per_facility) {
  if (state == nullptr)
    return detail::err210("NullTarget", "set_limits");
  State210 candidate = *state;
  candidate.max_nodes_per_facility = max_nodes_per_facility;
  candidate.max_links_per_facility = max_links_per_facility;
  candidate.max_total_length_per_facility =
      max_total_length_per_facility;
  return detail::commit210(state, std::move(candidate));
}

inline std::string load_demo210(State210* state) {
  if (state == nullptr)
    return detail::err210("NullTarget", "load_demo");
  State210 candidate = make_demo_state210();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear210(State210* state) {
  if (state == nullptr)
    return detail::err210("NullTarget", "clear");
  State210 candidate = *state;
  candidate.facilities.clear();
  return detail::commit210(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a facility_kind clamp unbalancing dispatch_room, a
// link clamp breaking loss time, a connector
// landing on a pickup_gate) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* facility_field210(
    Facility210* facility, const std::string& field) {
  if (field == "catchment_span_milli_km")
    return &facility->catchment_span_milli_km;
  if (field == "site_area_milli_m2")
    return &facility->site_area_milli_m2;
  if (field == "operational_power_milli_kw")
    return &facility->operational_power_milli_kw;
  if (field == "daily_order_demand_milli_units")
    return &facility->daily_order_demand_milli_units;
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
inline std::int64_t* node_field210(Node210* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "service_readiness_share_milli_permille")
    return &node->service_readiness_share_milli_permille;
  if (field == "scheduling_capacity_milli_units_day")
    return &node->scheduling_capacity_milli_units_day;
  if (field == "net_resource_flow_milli_units_day")
    return &node->net_resource_flow_milli_units_day;
  if (field == "operating_vehicles_milli_units")
    return &node->operating_vehicles_milli_units;
  if (field == "vehicle_capacity_milli_units")
    return &node->vehicle_capacity_milli_units;
  if (field == "service_stage_milli")
    return &node->service_stage_milli;
  if (field == "dispatch_need_milli_units_day")
    return &node->dispatch_need_milli_units_day;
  if (field == "driver_need_milli_units_day")
    return &node->driver_need_milli_units_day;
  if (field == "temp_min_milli_c")
    return &node->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &node->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* link_field210(
    Link210* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "leg_count_milli")
    return &link->leg_count_milli;
  if (field == "driver_capacity_milli_persons") return &link->driver_capacity_milli_persons;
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
// Rebalance authored ride_class exactly: resource outbound
// use takes resource inbound minus resource losses;
// resource losses above resource inbound are trimmed to
// resource inbound with zero resource outbound.
inline void rebalance_ride_class210(Facility210* facility) {
  facility->resource_inbound_milli_units_day = clamp210(
      facility->resource_inbound_milli_units_day, 0,
      kMaxRideClassMilliUnitsDay210);
  facility->resource_losses_milli_units_day = clamp210(
      facility->resource_losses_milli_units_day, 0,
      kMaxRideClassMilliUnitsDay210);
  if (facility->resource_losses_milli_units_day >
      facility->resource_inbound_milli_units_day)
    facility->resource_losses_milli_units_day =
        facility->resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day =
      facility->resource_inbound_milli_units_day -
      facility->resource_losses_milli_units_day;
}
// Clamp the facility_kind-window fields into the
// window, rebalance ride_class, raise daily capacity
// to the authored daily demand and raise link
// service radiuss to a raised facility
// length,
// so a facility heal creates no FacilityKindConflict,
// ResourceImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_facility210(Facility210* facility) {
  const FacilityKindRange210 range =
      facility_kind_range210(facility->kind);
  facility->site_area_milli_m2 = clamp210(
      facility->site_area_milli_m2, range.area_lo,
      range.area_hi);
  facility->operational_power_milli_kw = clamp210(
      facility->operational_power_milli_kw, range.operational_power_lo,
      range.operational_power_hi);
  facility->availability_share_milli_permille = clamp210(
      facility->availability_share_milli_permille, range.availability_window_lo,
      range.availability_window_hi);
  facility->catchment_span_milli_km = clamp210(
      facility->catchment_span_milli_km, range.length_lo,
      range.length_hi);
  facility->temperature_milli_c = clamp210(
      facility->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_ride_class210(facility);
  if (facility->daily_order_demand_milli_units >
      facility->daily_service_capacity_milli_units) {
    facility->daily_service_capacity_milli_units =
        std::min<std::int64_t>(
            kMaxDailyOrderMilliUnits210,
            facility->daily_order_demand_milli_units);
    if (facility->daily_order_demand_milli_units >
        facility->daily_service_capacity_milli_units)
      facility->daily_order_demand_milli_units =
          facility->daily_service_capacity_milli_units;
  }
  for (Link210& link : facility->links)
    if (link.service_radius_milli_km >= 0 &&
        link.service_radius_milli_km <
            facility->catchment_span_milli_km)
      link.service_radius_milli_km =
          facility->catchment_span_milli_km;
  // Widen ride_class temperature windows to the
  // settled ambient temperature so a facility heal
  // creates no TemperatureConflict.
  for (Node210& node : facility->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if ((node.kind == NodeKind210::OrderBank ||
         node.kind == NodeKind210::VehicleBank) &&
        node.ride_class != RideClass210::Empty) {
      if (facility->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = facility->temperature_milli_c;
      if (facility->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = facility->temperature_milli_c;
    }
  }
}
// Settle a node net resource flow / order_bank / ride_class
// state: clamp domains, net resource flow sign matches
// the kind, net resource flow within scheduling capacity,
// operating vehicles only on an order_bank node and
// never above order_bank capacity, ride-class definition
// matches the kind, service_readiness_share settled out
// of congestion and vehicle_saturation, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// CongestionRisk, VehicleSaturationRisk or
// TemperatureConflict.
inline void settle_node210(
    Node210* node,
    FacilityKind210 facility_kind =
        FacilityKind210::RideHailingPlatform) {
  node->x_milli_m = clamp210(node->x_milli_m,
                            -kMaxCoordinateMilliM210,
                            kMaxCoordinateMilliM210);
  node->y_milli_m = clamp210(node->y_milli_m,
                            -kMaxCoordinateMilliM210,
                            kMaxCoordinateMilliM210);
  node->service_readiness_share_milli_permille = clamp210(
      node->service_readiness_share_milli_permille,
      kMinServiceReadinessShareMilliPermille210,
      kMaxServiceReadinessShareMilliPermille210);
  node->scheduling_capacity_milli_units_day = clamp210(
      node->scheduling_capacity_milli_units_day, 0,
      kMaxNodeLineCapacityMilliUnitsDay210);
  node->net_resource_flow_milli_units_day = clamp210(
      node->net_resource_flow_milli_units_day, -kMaxNetResourceFlowMilliUnitsDay210,
      kMaxNetResourceFlowMilliUnitsDay210);
  node->operating_vehicles_milli_units = clamp210(
      node->operating_vehicles_milli_units, 0,
      kMaxOccupiedVehicleMilliUnits210);
  node->vehicle_capacity_milli_units = clamp210(
      node->vehicle_capacity_milli_units, 0,
      kMaxOccupiedVehicleMilliUnits210);
  if (node->kind == NodeKind210::FleetDock &&
      node->net_resource_flow_milli_units_day < 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind == NodeKind210::VehicleBank &&
      node->net_resource_flow_milli_units_day > 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind != NodeKind210::FleetDock &&
      node->kind != NodeKind210::VehicleBank &&
      node->kind != NodeKind210::OrderBank)
    node->net_resource_flow_milli_units_day = 0;
  node->net_resource_flow_milli_units_day = clamp210(
      node->net_resource_flow_milli_units_day, -node->scheduling_capacity_milli_units_day,
      node->scheduling_capacity_milli_units_day);
  if (node->kind != NodeKind210::OrderBank) {
    node->operating_vehicles_milli_units = 0;
    node->vehicle_capacity_milli_units = 0;
  } else {
    if (node->vehicle_capacity_milli_units <
        node->operating_vehicles_milli_units)
      node->vehicle_capacity_milli_units =
          node->operating_vehicles_milli_units;
    if (node->net_resource_flow_milli_units_day != 0 &&
        node->vehicle_capacity_milli_units == 0)
      node->vehicle_capacity_milli_units =
          node->net_resource_flow_milli_units_day > 0
              ? node->net_resource_flow_milli_units_day
              : -node->net_resource_flow_milli_units_day;
  }
  node->service_stage_milli = clamp210(
      node->service_stage_milli, 0, kMaxServiceStageMilli210);
  node->dispatch_need_milli_units_day = clamp210(
      node->dispatch_need_milli_units_day, 0,
      kMaxDispatchNeedMilliUnitsDay210);
  node->driver_need_milli_units_day = clamp210(
      node->driver_need_milli_units_day, 0,
      kMaxDriverNeedMilliUnitsDay210);
  node->temp_min_milli_c = clamp210(
      node->temp_min_milli_c, kMinTemperatureMilliC210,
      kMaxTemperatureMilliC210);
  node->temp_max_milli_c = clamp210(
      node->temp_max_milli_c, kMinTemperatureMilliC210,
      kMaxTemperatureMilliC210);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind210::OrderBank ||
      node->kind == NodeKind210::VehicleBank) {
    if (node->ride_class == RideClass210::Empty)
      node->ride_class = RideClass210::StandardRide;
    if (node->service_stage_milli < 1000)
      node->service_stage_milli = 3000;
    if (node->dispatch_need_milli_units_day <= 0)
      node->dispatch_need_milli_units_day = 5000;
    if (node->driver_need_milli_units_day <= 0)
      node->driver_need_milli_units_day = 8000;
    const std::int64_t congestion_floor =
        node->dispatch_need_milli_units_day *
        kCongestionPerDispatchNeed210;
    if (node->service_readiness_share_milli_permille < congestion_floor)
      node->service_readiness_share_milli_permille = congestion_floor;
    if (node->kind == NodeKind210::OrderBank &&
        node->ride_class != RideClass210::ComfortRide &&
        facility_kind != FacilityKind210::PremiumLimo &&
        node->vehicle_capacity_milli_units > 0 &&
        node->operating_vehicles_milli_units * 1000 >
            kVehicleSaturationOccupancyPermille210 *
                node->vehicle_capacity_milli_units)
      node->operating_vehicles_milli_units =
          kVehicleSaturationOccupancyPermille210 *
              node->vehicle_capacity_milli_units / 1000;
  } else {
    node->ride_class = RideClass210::Empty;
    node->service_stage_milli = 0;
    node->dispatch_need_milli_units_day = 0;
    node->driver_need_milli_units_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// pickup_gate), excluding the given id; "" when none.
inline std::string anchor_node210(const Facility210& facility,
                                  const std::string& exclude) {
  for (const Node210* node : distinct_nodes210(facility))
    if (node->id != exclude &&
        node->kind != NodeKind210::PickupGate)
      return node->id;
  return "";
}
inline std::string unique_link_id210(
    const Facility210& facility, const std::string& base) {
  if (facility.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id210(
    const Facility210& facility, const std::string& base) {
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
inline void settle_link210(Facility210* facility, Link210* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node210(*facility, link->from_node);
    if (target.empty()) {
      for (const Node210* node : distinct_nodes210(*facility))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id210(*facility, "heal_meter");
      facility->nodes.push_back(make_node210(
          target, "Heal pickup_gate", NodeKind210::PickupGate, 0, 0,
          facility->catchment_span_milli_km, 1000000, 0));
    } else {
      Node210* node = mutable_node210(facility, target);
      if (node != nullptr && node->kind == NodeKind210::PickupGate &&
          node_degree210(*facility, target) >= 1) {
        node->kind = NodeKind210::DispatchRoom;
        settle_node210(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind210::DriverRoute &&
      facility->kind != FacilityKind210::RideHailingPlatform &&
      facility->kind != FacilityKind210::FleetDepot &&
      facility->kind != FacilityKind210::AirportTaxiStand &&
      facility->kind != FacilityKind210::CorporateFleet)
    link->kind = LinkKind210::Connector;
  if (link->channel_class == ChannelClass210::ControlConsole &&
      facility->kind != FacilityKind210::PremiumLimo &&
      facility->kind != FacilityKind210::FleetDepot &&
      facility->kind != FacilityKind210::AirportTaxiStand)
    link->channel_class = ChannelClass210::OnDemandRide;
  if (facility->kind == FacilityKind210::PremiumLimo &&
      link->channel_class != ChannelClass210::ControlConsole)
    link->channel_class = ChannelClass210::ControlConsole;
  link->length_milli_km =
      clamp210(link->length_milli_km, 1, kMaxLengthMilliKm210);
  link->leg_count_milli = clamp210(
      (link->leg_count_milli + 500) / 1000 * 1000,
      kMinLegCountMilli210, kMaxLegCountMilli210);
  link->driver_capacity_milli_persons = clamp210(
      link->driver_capacity_milli_persons,
      kMinDriverCapacityMilliPersons210,
      kMaxDriverCapacityMilliPersons210);
  link->service_radius_milli_km = clamp210(
      link->service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm210);
  std::int64_t rating_cap = kMaxServiceRadiusMilliDm210;
  if (facility->kind == FacilityKind210::DispatchCenter)
    rating_cap = kMaxDispatchCenterServiceRadiusMilliDm210;
  if (facility->kind == FacilityKind210::SharedMobilityHub)
    rating_cap = kMaxSharedMobilityHubServiceRadiusMilliDm210;
  if (link->service_radius_milli_km > rating_cap)
    link->service_radius_milli_km = rating_cap;
  if (link->service_radius_milli_km <
          facility->catchment_span_milli_km &&
      facility->catchment_span_milli_km <= rating_cap &&
      facility->catchment_span_milli_km >=
          kMinServiceSpanMilliKm210)
    link->service_radius_milli_km =
        facility->catchment_span_milli_km;
  link->scheduling_loss_share_milli_permille = clamp210(
      link->scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille210);
  if (facility->kind == FacilityKind210::PremiumLimo &&
      link->scheduling_loss_share_milli_permille >
          kMaxPremiumLimoSchedulingLossShareMilliPermille210)
    link->scheduling_loss_share_milli_permille =
        kMaxPremiumLimoSchedulingLossShareMilliPermille210;
  link->scheduling_flow_milli_units_day =
      clamp210(link->scheduling_flow_milli_units_day, 0, kMaxLinkFlowMilliUnitsDay210);
  link->scheduling_capacity_milli_units_day =
      clamp210(link->scheduling_capacity_milli_units_day, 0, kMaxLinkFlowMilliUnitsDay210);
  if (link->scheduling_flow_milli_units_day > link->scheduling_capacity_milli_units_day)
    link->scheduling_capacity_milli_units_day = link->scheduling_flow_milli_units_day;
  const Node210* from = facility->find_node(link->from_node);
  const Node210* to = facility->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind210::VehicleRoute &&
        from->kind != NodeKind210::BoardingCurb &&
        to->kind != NodeKind210::BoardingCurb)
      link->kind = LinkKind210::Connector;
    if (link->kind == LinkKind210::DispatchRoute &&
        from->kind != NodeKind210::WaitingHall &&
        from->kind != NodeKind210::TransferLane &&
        to->kind != NodeKind210::WaitingHall &&
        to->kind != NodeKind210::TransferLane)
      link->kind = LinkKind210::Connector;
  }
  link->scheduling_loss_milli_units_day = clamp210(expected_scheduling_loss210(*link), 0,
                                 kMaxSchedulingLossMilliUnitsDay210);
}
// Placeholder connector link between two nodes, authored
// clean for the facility kind (kind, channel_class,
// service radius at catchment span,
// scheduling_loss settled, flow
// under capacity, signature new in the facility).
inline Link210 placeholder_connector_link210(
    const Facility210& facility, const std::string& from,
    const std::string& to) {
  ChannelClass210 channel_class = ChannelClass210::OnDemandRide;
  std::int64_t circuits = 2000;
  if (facility.kind == FacilityKind210::PremiumLimo)
    channel_class = ChannelClass210::ControlConsole;
  if (facility.kind == FacilityKind210::DispatchCenter) {
    channel_class = ChannelClass210::RiderAccess;
    circuits = 1000;
  }
  if (facility.kind == FacilityKind210::SharedMobilityHub) {
    channel_class = ChannelClass210::RemoteMonitoring;
    circuits = 1000;
  }
  const std::int64_t rating = clamp210(
      facility.catchment_span_milli_km,
      kMinServiceSpanMilliKm210,
      kMaxServiceRadiusMilliDm210);
  const std::int64_t share =
      facility.kind == FacilityKind210::PremiumLimo ? 10000 : 20000;
  Link210 link = make_link210(
      unique_link_id210(facility, "heal_tie"), "Heal connector",
      LinkKind210::Connector, channel_class, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link210* existing : distinct_links210(facility))
    signatures.insert(link_signature210(*existing));
  while (signatures.find(link_signature210(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-pickup_gate node per component where one
// exists), in node-table order.
inline std::vector<std::string> component_anchors210(
    const Facility210& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node210* node : distinct_nodes210(facility))
    node_ids.insert(node->id);
  for (const Link210* link :
       distinct_links210(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> valid;
  for (const Node210* node : distinct_nodes210(facility)) {
    if (adjacency.find(node->id) == adjacency.end()) continue;
    if (!valid.insert(node->id).second) continue;
    std::vector<std::string> vehicles;
    std::vector<std::string> stack;
    stack.push_back(node->id);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      vehicles.push_back(at);
      for (const std::string& next : adjacency[at])
        if (valid.insert(next).second) stack.push_back(next);
    }
    std::string anchor = vehicles.front();
    for (const std::string& vehicle : vehicles) {
      const Node210* vehicle_node = facility.find_node(vehicle);
      if (vehicle_node != nullptr &&
          vehicle_node->kind != NodeKind210::PickupGate) {
        anchor = vehicle;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first210(State210* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err210("NullTarget", "heal_first");
  const std::vector<Diagnostic210> diagnostics =
      diagnostics210(*state);
  if (diagnostics.empty())
    return detail::err210("NoDiagnostic", "heal_first");
  const Diagnostic210 first = diagnostics.front();
  State210 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind210::CapacityExceeded: {
      if (first.entity == "facilities") {
        candidate.capacity = std::min<std::size_t>(
            kMaxFacilitys210, candidate.facilities.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Facility210& facility = candidate.facilities[first.index];
        Link210& link =
            facility.links[first.sub_index];
        const std::int64_t was =
            link.scheduling_capacity_milli_units_day;
        detail::settle_link210(&facility, &link);
        action = "raised placeholder "
                 "scheduling_capacity_milli_units_day to " +
                 std::to_string(
                     link.scheduling_capacity_milli_units_day) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Facility210& facility = candidate.facilities[first.index];
        Node210& node = facility.nodes[first.sub_index];
        const std::int64_t was_net_flow =
            node.net_resource_flow_milli_units_day;
        const std::int64_t was_stored =
            node.operating_vehicles_milli_units;
        detail::settle_node210(&node);
        action = "settled placeholder net_resource_flow_milli_units_day " +
                 std::to_string(node.net_resource_flow_milli_units_day) +
                 " and operating_vehicles_milli_units " +
                 std::to_string(node.operating_vehicles_milli_units) +
                 " within authored capacity for node " +
                 node.id + " in " + facility.id + " (was net resource flow " +
                 std::to_string(was_net_flow) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_facility =
            std::min<std::size_t>(
                kMaxNodesPerFacility210,
                candidate.facilities[first.index].nodes.size());
        action = "raised authored max_nodes_per_facility to " +
                 std::to_string(
                     candidate.max_nodes_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_facility =
            std::min<std::size_t>(
                kMaxLinksPerFacility210,
                candidate.facilities[first.index]
                    .links.size());
        action = "raised authored max_links_per_facility "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length210(candidate.facilities[first.index]);
        candidate.max_total_length_per_facility =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_facility to " +
            std::to_string(
                candidate.max_total_length_per_facility) +
            " (disclosed placeholder)";
      } else {
        Facility210& facility = candidate.facilities[first.index];
        const std::int64_t was =
            facility.daily_service_capacity_milli_units;
        detail::settle_facility210(&facility);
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
    case DiagnosticKind210::DuplicateFacilityId: {
      action = "dropped duplicate facility row " + first.subject +
               " (disclosed placeholder)";
      candidate.facilities.erase(
          candidate.facilities.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind210::EmptyFacilityName: {
      Facility210& facility = candidate.facilities[first.index];
      facility.name = "Unnamed facility";
      action = "authored placeholder facility name for " +
               facility.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind210::ParameterOutOfRange: {
      Facility210& facility = candidate.facilities[first.index];
      if (first.entity == "facility") {
        for (const detail::ParamDomain210& domain :
             detail::facility_domains210(facility)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::facility_field210(&facility, domain.field);
          const std::int64_t placeholder = detail::clamp210(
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
        detail::settle_facility210(&facility);
      } else if (first.entity == "node") {
        Node210& node = facility.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain210& domain :
             detail::node_domains210(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field210(&node, domain.field);
          const std::int64_t placeholder = detail::clamp210(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node210(&node);
      } else {
        Link210& link =
            facility.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain210& domain :
             detail::link_domains210(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field210(&link, domain.field);
          const std::int64_t placeholder = detail::clamp210(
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
        detail::settle_link210(&facility, &link);
      }
      break;
    }
    case DiagnosticKind210::FacilityKindConflict: {
      Facility210& facility = candidate.facilities[first.index];
      const FacilityKindRange210 range =
          facility_kind_range210(facility.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp210(*target, lo, hi);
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
      detail::settle_facility210(&facility);
      action = "authored placeholder " + fixes + " for " +
               facility.id + " facility_kind " +
               facility_kind_name210(facility.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind210::DuplicateNodeId: {
      Facility210& facility = candidate.facilities[first.index];
      action = "dropped duplicate node row " +
               facility.nodes[first.sub_index].id + " in " +
               facility.id + " (disclosed placeholder)";
      facility.nodes.erase(facility.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind210::DuplicateLink: {
      Facility210& facility = candidate.facilities[first.index];
      Link210& link = facility.links[first.sub_index];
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
            signatures.insert(detail::link_signature210(
                facility.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm210; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link210 probe = link;
          if (up <= kMaxLengthMilliKm210) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature210(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature210(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link210(&facility, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", scheduling_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind210::TopologyConflict:
    case DiagnosticKind210::SchedulingLossConflict: {
      Facility210& facility = candidate.facilities[first.index];
      if (first.entity == "node") {
        Node210& node = facility.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind210 was = node.kind;
          node.kind = was == NodeKind210::PickupGate
                          ? NodeKind210::DispatchRoom
                          : NodeKind210::PickupGate;
          detail::settle_node210(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name210(node.kind)) +
                   " for node " + node.id + " in " + facility.id +
                   " (was " + node_kind_name210(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_flow =
              node.net_resource_flow_milli_units_day;
          detail::settle_node210(&node);
          action = "settled placeholder net-dispatch_room/order_bank/ride_class "
                   "for node " +
                   node.id + " in " + facility.id +
                   " (net_resource_flow_milli_units_day " +
                   std::to_string(node.net_resource_flow_milli_units_day) +
                   " was " + std::to_string(was_net_flow) +
                   ", operating_vehicles_milli_units " +
                   std::to_string(
                       node.operating_vehicles_milli_units) +
                   ", vehicle_capacity_milli_units " +
                   std::to_string(
                       node.vehicle_capacity_milli_units) +
                   ", disclosed placeholder)";
        }
      } else {
        Link210& link =
            facility.links[first.sub_index];
        detail::settle_link210(&facility, &link);
        action = "authored placeholder kind/channel_class/"
                 "rating/loss-share/circuit/loss settlement "
                 "for link " +
                 link.id + " in " + facility.id + " (kind " +
                 link_kind_name210(link.kind) +
                 ", channel_class " +
                 channel_class_name210(link.channel_class) +
                 ", scheduling_loss_milli_units_day " +
                 std::to_string(link.scheduling_loss_milli_units_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind210::ResourceImbalance: {
      Facility210& facility = candidate.facilities[first.index];
      const std::int64_t was_consumption =
          facility.resource_outbound_milli_units_day;
      detail::rebalance_ride_class210(&facility);
      action = "rebalanced placeholder "
               "resource_outbound_milli_units_day to " +
               std::to_string(facility.resource_outbound_milli_units_day) +
               " for " + facility.id + " (was " +
               std::to_string(was_consumption) +
               ", resource inbound equals resource outbound plus resource losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind210::DanglingNode: {
      Facility210& facility = candidate.facilities[first.index];
      Link210& link = facility.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&facility](std::string* meter,
                                      const std::string& other) {
        if (facility.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node210(facility, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // pickup_gate (degree one once attached).
          facility.nodes.push_back(make_node210(
              *meter, *meter, NodeKind210::PickupGate, 0, 0,
              facility.catchment_span_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link210(&facility, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + facility.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind210::IsolatedNode: {
      Facility210& facility = candidate.facilities[first.index];
      Node210& node = facility.nodes[first.sub_index];
      std::string target =
          detail::anchor_node210(facility, node.id);
      if (target.empty()) {
        for (const Node210* other : distinct_nodes210(facility))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id210(facility,
                                           "heal_meter");
        facility.nodes.push_back(make_node210(
            target, "Heal pickup_gate", NodeKind210::PickupGate, 0,
            0, facility.catchment_span_milli_km, 1000000, 0));
      }
      const Link210 tie =
          detail::placeholder_connector_link210(facility, node.id,
                                           target);
      facility.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind210::DispatchRoom) {
        node.kind = NodeKind210::PickupGate;
        detail::settle_node210(&node);
        rekind = ", node rekinded dispatch_room to pickup_gate";
      }
      Node210* target_node =
          detail::mutable_node210(&facility, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind210::PickupGate &&
          node_degree210(facility, target) > 1) {
        target_node->kind = NodeKind210::DispatchRoom;
        detail::settle_node210(target_node);
        rekind += ", target rekinded pickup_gate to dispatch_room";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind210::DisconnectedComponent: {
      Facility210& facility = candidate.facilities[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors210(facility);
      const Link210 tie =
          detail::placeholder_connector_link210(facility, anchors[0],
                                           anchors[1]);
      facility.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node210* anchor =
            detail::mutable_node210(&facility, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind210::PickupGate &&
            node_degree210(facility, anchors[a]) > 1) {
          anchor->kind = NodeKind210::DispatchRoom;
          detail::settle_node210(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded pickup_gate to dispatch_room";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind210::CongestionRisk:
    case DiagnosticKind210::VehicleSaturationRisk:
    case DiagnosticKind210::TemperatureConflict: {
      Facility210& facility = candidate.facilities[first.index];
      Node210& node = facility.nodes[first.sub_index];
      const std::int64_t was_service_readiness_share =
          node.service_readiness_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node210(&node, facility.kind);
      if (node.kind == NodeKind210::OrderBank &&
          node.ride_class != RideClass210::Empty) {
        if (facility.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = facility.temperature_milli_c;
        if (facility.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = facility.temperature_milli_c;
      }
      action =
          std::string("settled placeholder ride_class "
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
  const std::string error = validate_state210(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count210(candidate) >= diagnostics.size())
    return detail::err210(
        "HealNotReducing",
        std::string(diagnostic_kind_name210(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name210(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_taxi_dispatch210() {
  return detail::err210(
      "RuntimeTaxiDispatchRefused",
      "authored_only=true:runtime_taxi_dispatch=NOT_DONE");
}
inline std::string claim_order_simulation210() {
  return detail::err210(
      "OrderSimulationRefused",
      "authored_only=true:order_simulation=NOT_DONE");
}
inline std::string claim_persistence210() {
  return detail::err210("PersistenceRefused",
                        "serialize210=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window210() {
  return detail::err210("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe210(const State210& state) {
  const Summary210 summary = summary210(state);
  return "Taxi210 facilities=" +
         std::to_string(summary.facility_count) + " distinct=" +
         std::to_string(summary.distinct_facility_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_order_demand_milli_units=" +
         std::to_string(
             summary.total_daily_order_demand_milli_units) +
         " mean_daily_order_demand_milli_units=" +
         std::to_string(
             summary.mean_daily_order_demand_milli_units) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " order_banks=" +
         std::to_string(summary.order_bank_count) +
         " mean_service_stage_milli=" +
         std::to_string(summary.mean_service_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_taxi_dispatch=NOT_DONE "
         "order_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe210 {
  bool drawn = false;
  std::string title;
  std::vector<FacilityRow210> facility_rows;
  std::vector<LinkRow210> link_rows;
  std::vector<NodeRow210> node_rows;
  std::vector<Diagnostic210> diagnostics;
  Summary210 summary;
  std::size_t facility_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_order_demand_milli_units = 0;
  std::int64_t mean_daily_order_demand_milli_units = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t vehicle_bank_count = 0;
  std::int64_t mean_service_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult210 {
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
inline void apply_edit210(State210* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text210(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_facility_id210(
    const State210& state, const std::string& base) {
  if (state.find_facility(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_facility(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note210(
    const FacilityEvaluation210& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateFacilityId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult210 render_section210(
    State210* state, Probe210* probe = nullptr) {
  SectionResult210 result;
  Probe210 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe210();
  if (state == nullptr) {
    result.error = detail::err210("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Taxi facilities (210)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Taxi facilities (210)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "encounter157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174/rail175/airport176/basestation177/waterworks178/firerescue179/hospital180/school181/police182/tourism183/retail185/food186/hotel187/office188/residential189/factory190/powerplant191/recycling192/park193/cemetery194/worship195/theatre196/library197/museum198/zoo199/amusement200/cinema201/fitness202/beauty203/pet204/autorepair205/fuelstation206; authored_only, "
      "runtime taxi dispatch NOT_DONE, "
      "order simulation NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##210"))
    detail::apply_edit210(
        state, load_demo210(state),
        "loaded authored demo (11 facility rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or energized)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##210"))
    detail::apply_edit210(state, clear210(state),
                          "cleared to no facility "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##210")) {
    std::string healed;
    const std::string error = heal_first210(state, &healed);
    detail::apply_edit210(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add RideHailingPlatform Facility##210")) {
    const std::string id =
        detail::unique_facility_id210(*state, "ride_hailing_platform");
    Facility210 facility = make_facility210(
        id, id, FacilityKind210::RideHailingPlatform, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    facility.nodes.push_back(make_node210(
        "fleet_dock_node", "FleetDock", NodeKind210::FleetDock,
        -12000000, 0, 10000, 5000000, 4000000));
    facility.nodes.push_back(make_node210(
        "transfer_lane_node", "TransferLane", NodeKind210::TransferLane,
        0, 0, 10000, 6000000, 0));
    facility.nodes.push_back(make_node210(
        "vehicle_bank", "VehicleBank", NodeKind210::VehicleBank, 10000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node210(
        "order_bank_node", "OrderBank", NodeKind210::OrderBank, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    facility.links.push_back(make_link210(
        "inbound_resource", "Inbound resource route", LinkKind210::OrderRoute,
        ChannelClass210::OnDemandRide, "fleet_dock_node", "transfer_lane_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link210(
        "vehicle_bank_feed", "VehicleBank feed", LinkKind210::DriverRoute,
        ChannelClass210::OnDemandRide, "transfer_lane_node", "vehicle_bank", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link210(
        "order_bank_tie", "OrderBank connector", LinkKind210::Connector,
        ChannelClass210::FleetVehicle, "transfer_lane_node", "order_bank_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit210(
        state, add_facility210(state, facility),
        "added ride_hailing_platform facility " + id +
            " (fleet_dock/transfer_lane/vehicle_bank/order_bank nodes, "
            "order_route/driver_route/connector links)");
  }

  const std::vector<FacilityRow210> facility_rows =
      facility_rows210(*state);
  const std::vector<LinkRow210> link_rows =
      link_rows210(*state);
  const std::vector<NodeRow210> node_rows =
      node_rows210(*state);
  const std::vector<Diagnostic210> diagnostics =
      diagnostics210(*state);
  const Summary210 summary = summary210(*state);
  probe->facility_rows = facility_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->facility_count = summary.facility_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_order_demand_milli_units =
      summary.total_daily_order_demand_milli_units;
  probe->mean_daily_order_demand_milli_units =
      summary.mean_daily_order_demand_milli_units;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->vehicle_bank_count = summary.vehicle_bank_count;
  probe->mean_service_stage_milli =
      summary.mean_service_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu facility definitions (%zu distinct, known "
      "total daily order demand %lld milli units, mean "
      "daily order demand %lld, total site area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu order-bank nodes, mean readiness stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu facility, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.facility_count, summary.distinct_facility_count,
      static_cast<long long>(
          summary.total_daily_order_demand_milli_units),
      static_cast<long long>(
          summary.mean_daily_order_demand_milli_units),
      static_cast<long long>(summary.total_site_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_facility_count, summary.node_count,
      summary.order_bank_count,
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
            "##taxi210_connectivity", ImVec2(0.0f, canvas_h),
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
        const Facility210& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation210 evaluation =
            evaluate_facility210(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, operational_power %lld)",
            facility.id.c_str(),
            facility_kind_name210(facility.kind),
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
                        IM_COL32(250, 210, 90, 255), 2.0f);
        }
        draw->AddRect(bar_min, bar_max, IM_COL32(20, 22, 28, 255),
                      0.0f, 0, 1.0f);
        std::string note_text;
        if (duplicate || evaluation.withheld) {
          note_text =
              detail::withheld_note210(evaluation, duplicate);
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
              std::to_string(evaluation.order_bank_count) +
              " order-bank nodes, mean readiness stage " +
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
            "##taxi210_links", ImVec2(0.0f, canvas_h), true,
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
        const Facility210& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation210 evaluation =
            evaluate_facility210(*state, facility.id);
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
          for (const Link210* link :
               distinct_links210(facility)) {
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
              detail::withheld_note210(evaluation, duplicate);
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
        "(order_route orange, driver_route yellow, "
        "connector blue, vehicle_route grey, "
        "dispatch_route purple, access_route red); "
        "withheld facilities are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic210& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!facility_rows.empty() &&
      ImGui::BeginTable("##taxi210_facilities_table", 7,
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
    for (const FacilityRow210& row : facility_rows) {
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
              row.daily_order_demand_milli_units));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text210(row.status);
      ++result.facility_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##taxi210_links_table", 7,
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
    for (const LinkRow210& row : link_rows) {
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
      detail::status_text210(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Vehicle-bank table: authored ride-class definitions
  // (ride_class, service stage, service readiness share, congestion /
  // driver need, temperature window) per ride_class
  // node; empty nodes are in the node rows.
  {
    std::size_t ride_class_rows = 0;
    for (const NodeRow210& row : node_rows)
      if (row.kind == "order_bank") ++ride_class_rows;
    if (ride_class_rows > 0 &&
        ImGui::BeginTable("##taxi210_order_banks_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Facility",
                              ImGuiTableColumnFlags_WidthFixed,
                              192.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("RideClass",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / service readiness share",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Service / driver need",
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
      for (const NodeRow210& row : node_rows) {
        if (row.kind != "order_bank") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.facility_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.ride_class.c_str());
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
                row.dispatch_need_milli_units_day),
            static_cast<long long>(
                row.driver_need_milli_units_day));
        ImGui::TableSetColumnIndex(5);
        ImGui::Text(
            "%lld..%lld milli C",
            static_cast<long long>(row.temp_min_milli_c),
            static_cast<long long>(row.temp_max_milli_c));
        ImGui::TableSetColumnIndex(6);
        ImGui::TextUnformatted(row.kind.c_str());
        ImGui::TableSetColumnIndex(7);
        detail::status_text210(row.status);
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
  probe->footer = describe210(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::taxi210
