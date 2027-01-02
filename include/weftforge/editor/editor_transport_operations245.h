#pragma once

// Shuttleforge editor, 245th cut B group
// (2027-01-02): editor transport operations / transport management
// data layer (transport-operations/transport-management facility network definitions, node table with
// authored transport-category definitions, transport-operations/transport-management
// link table and connectivity diagnostics
// data layer), mounted as a section of the
// existing Ecology panel (panels79 draw_ecology
// over ecology65, below the ecology65 species
// rows / distribution zones / zone map, the
// enwindow157 section, the ecology165 biome
// definition section, the agriculture170 farm
// section, the fisheries171 site section, the
// mining172 section, the logistics173
// warehouse section, the port174 shipping
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section and the firerescue179 fire/rescue section and the hospital180 hospital section and the school181 school section and the police182 police section and the tourism183 tourism section, the retail185 retail section, the food186 food section and the hotel187 hotel section, the office188 office section and the residential189 residential section and the factory190 factory section and the powerplant191 powerplant section and the recycling192 recycling section and the park193 park section, the cemetery194 cemetery section, the worship195 worship section and the theatre196 theatre section and the library197 library section and the museum198 museum section, the zoo199 zoo section and the amusement200 amusement section and the cinema201 cinema section and the fitness202 fitness section and the beauty203 beauty section and the pet204 pet section and the autorepair205 auto-repair section and the fuelstation206 section and the parking207 section and the transit209 section, the taxi210 section, the courier211 section, the bank212 section, the civic213 section and the court214 section, the prison216 section, the insurance217 section and the telecom218 section and the media219 section and the datacenter220 section and the ecommerce221 section and the freight222 section and the coldchain223 section and the customs224 section and the quality225 section, the meteorology226 section and the seismic227 section and the hydrology228 section and the forestry229 section and the ocean230 section and the miningadmin231 section and the ecoadmin232 section and the emergency233 section and the safety234 section and the market235 section and the traffic236 section and the urban237 section and the health238 section and the education_admin239 section and the civil_affairs240 section and the human_resources241 section and the medical_insurance242 section and the housing_construction243 section and the natural_resources_planning244 section), not a new panel: transport-operations/transport-management facilities
// carry what the ecology / agriculture
// / fisheries / emergency / logistics / customs
// sections author, so the transport-operations/transport-management facility definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a transport-operations/transport-management facility; no node table, no transport-category
// definition, no transport-operations/transport-management link and no
// resource balance exists in the editor):
//   - facility definitions: id / name / kind
//     (transport_bureau, transport_management_office, passenger_station_management,
//     freight_supervision_station, bus_operations_station, taxi_rideshare_supervision_station,
//     highway_maintenance_station or community_transport_station) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- service span in
//     milli km [100, 1000000], site area
//     in milli m2 [1, 400000000000],
//     response power in milli kW [0, 300000],
//     daily transport demand and authored daily transport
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
//     states a legal site-area / response_power
//     / availability-share / service-span /
//     temperature window, see
//     facility_kind_range245: a freight_supervision_station
//     authors service span at least 10000 milli km
//     (10 km) and response power at least
//     30000 milli kW, a passenger_station_management service span at
//     most 35000 milli km (35 km passenger_station_management
//     window) and at least ten percent availability
//     share, a community_transport_station ambient at most
//     5 deg C (cold-environment community-transport archive window), a transport_bureau service span at
//     least 110000 milli km (110 km)), else
//     FacilityKindConflict. Authored resource must
//     conserve exactly: resource inbound equals
//     resource outbound plus resource losses, else
//     ResourceImbalance; authored daily transport
//     demand over the authored daily transport
//     capacity is CapacityExceeded;
//   - a node table per facility: node id, name,
//     kind (transport_office / dispatch_gate / operations_review_bench /
//     vehicle_archive_yard / licensing_service_lane / transport_kiosk /
//     vehicle_bank / operations_bank), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], transport_readiness_share
//     in milli permille [100, 1000000], operations
//     capacity in milli units/day [0, 1000000000],
//     signed net resource transfer in milli units/day
//     [-1000000000, 1000000000] (positive =
//     transport_kiosk dispatch or operations_bank release,
//     negative = vehicle_bank draw or operations_bank
//     filling), assigned operator and operator capacity
//     in milli units [0, 1000000000000], and an
//     authored transport-category definition: transport_category (empty /
//     passenger_transport_category / freight_transport_category / bus_operations_category / taxi_rideshare_category / highway_maintenance_category
//     / community_transport_category / unclassified_category), transport stage in
//     milli stages [0, 5000] (1000 booked, 2000
//     scheduled, 3000 ready, 4000 loaded, 5000
//     complete), operations need in milli
//     units/day [0, 20000], operator need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a operations_bank or
//     vehicle_bank authors a non-empty transport category (with stage at least 1000
//     and positive operations / operator need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. An transport_category
//     node whose transport_readiness_share is below twenty
//     milli permille per milli units/day of transport-category
//     need is BacklogRisk; assigned operators above
//     900 permille of operator capacity
//     (freight_transport_category transport_category and highway_maintenance_station facilities
//     exempt) is OperatorSaturationRisk; an inverted temperature
//     window, or facility ambient temperature
//     outside the transport-category window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a dispatch_gate with degree
//     above one or a transport_office with degree below
//     two is TopologyConflict. Net resource transfer must
//     agree with the node kind (a transport_kiosk
//     never authors negative net resource transfer, a
//     vehicle_bank never positive, transport_office /
//     dispatch_gate / operations_review_bench / vehicle_archive_yard /
//     licensing_service_lane author exactly zero, a
//     operations_bank may fill or release), else
//     TopologyConflict; net resource transfer beyond the
//     authored operations capacity is
//     CapacityExceeded. Only a operations_bank may
//     author assigned operators or operator capacity,
//     assigned operators over operator capacity is
//     CapacityExceeded, and a operations_bank transferring
//     with no operator capacity is
//     TopologyConflict;
//   - a transport-operations/transport-management link table per facility:
//     link id, name, kind (transport_dispatch_route /
//     operations_review_route / transport_connector / transport_station_road /
//     backup_operations_route / licensing_service_route), channel_class
//     (dispatch_vehicle / operator_shuttle / freight_container /
//     operations_access / emergency_transport_dispatch / transport_telemetry), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], leg count in
//     milli legs [1000, 20000], operator capacity
//     in milli persons [1000, 200000], service radius
//     in milli km [0, 1000000], operations-loss share
//     in milli permille [0, 200000], operations transfer and
//     operations capacity in milli units/day
//     [0, 1000000000] and authored operations_loss in
//     milli units/day [0, 1000000000]. A from / to
//     naming no node in the facility is
//     DanglingNode; duplicate link ids and
//     duplicate link signatures (same
//     unordered nodes, kind, channel_class and
//     parameters) are named; kind / channel_class /
//     facility-kind contradictions (an operations_review_route
//     outside a transport_management_office / passenger_station_management / bus_operations_station
//     / taxi_rideshare_supervision_station facility, an emergency_transport_dispatch outside
//     an highway_maintenance_station / passenger_station_management / bus_operations_station facility
//     or a non-emergency_transport_dispatch channel_class inside an highway_maintenance_station,
//     a freight_supervision_station link service radius over 30000 or an
//     community_transport_station link service radius over 10000 milli km, a
//     highway_maintenance_station operations-loss share over 40000 milli
//     permille, a fractional leg count, a
//     self-loop, a service radius under the
//     service span, a transport_station_road
//     touching no operations_review_bench node, a backup_operations_route
//     touching no vehicle_archive_yard or licensing_service_lane node)
//     are TopologyConflict; authored operations_loss
//     that disagrees with operations transfer times operations-loss
//     share beyond ten percent plus 1000 milli
//     t/day is OperationsLossConflict; a link resource transfer
//     over its authored operations capacity is
//     CapacityExceeded; a facility whose touched
//     nodes split into more than one connected
//     component is DisconnectedComponent (one
//     diagnostic per facility);
//   - pure-function facility summary: node and
//     link totals, component count,
//     transport_kiosk / vehicle_bank / operations_bank node
//     counts, total signed net resource transfer, total
//     assigned operator and operator capacity, occupancy
//     fill in permille, mea transport stage and
//     mean operator need over transfer-bank / transport-bank
//     authoring nodes, total transport-category operations need, total link length,
//     mean service radius, total link resource transfer
//     and operations capacity, resource balance residual,
//     demand ratio in permille (daily transport
//     demand over authored daily transport
//     capacity), distinct node-kind /
//     link-kind / channel_class counts and a
//     connectivity index in permille (link
//     richness plus node-kind, link-kind and
//     channel_class breadth, capped, divided by the
//     component count), plus a quality figure
//     (connectivity minus half the demand ratio,
//     capped), withheld by name under a
//     diagnostic that makes the figure
//     untrustworthy, never guessed. An empty
//     name does not withhold a figure. This is
//     authored-data arithmetic, not a transport-category / operator or
//     resource simulation;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / enwindow157 / ssegment158 /
//     craft159 / loot160 / buff161 / weather162
//     / vehicle163 / building164 / ecology165 /
//     emission166 / road167 / power168 paradigm),
//     16 kinds: duplicate facility id, empty facility
//     name, parameter out of range, facility-kind
//     conflict, duplicate node id, duplicate
//     link, topology conflict, operations_loss
//     conflict, resource imbalance, dangling node,
//     isolated node, disconnected component,
//     authored capacity exceeded (facility rows,
//     nodes per facility, links per facility, total
//     length per facility, link resource transfer, daily
//     transport demand, node net resource transfer,
//     assigned operator),
//     backlog risk, operator_saturation and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed link;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize245).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; facility kind and
//     every facility parameter are authored
//     atomically, a node kind, transport-category definition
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
// Honest limits: runtime transport-operations scheduling
// NOT_DONE (nothing here runs a transport-operations/transport-management facility,
// schedules transport-operations handling, assigns a transport category,
// advances a transport stage or touches a solver),
// runtime transport-management simulation NOT_DONE (no resource
// moves over time, no assigned operators fill or
// release, no transport_readiness_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize245 is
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

namespace wf::editor::transport_operations245 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeTransportOperationsSchedulingDone = false;
inline constexpr bool kRuntimeTransportManagementSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredFacilityOnly = true;
inline constexpr std::size_t kAppPanelCount245 = 68;
inline constexpr std::size_t kI18nEntryCount245 = 114;
inline constexpr std::size_t kCjkMergeCount245 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr bool kClaimsSuperior = false;
inline constexpr bool kClaimsParity = false;
inline constexpr std::size_t kMaxFacilitys245 = 256;
inline constexpr std::size_t kMaxNodesPerFacility245 = 1024;
inline constexpr std::size_t kMaxLinksPerFacility245 = 2048;
inline constexpr std::size_t kMaxIdLength245 = 64;
inline constexpr std::size_t kMaxNodeIdLength245 = 48;
inline constexpr std::size_t kMaxNameLength245 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinServiceSpanMilliKm245 = 100;
inline constexpr std::int64_t kMaxServiceSpanMilliKm245 =
    1000000;
inline constexpr std::int64_t kMaxSiteAreaMilliM2_245 =
    400000000000LL;
inline constexpr std::int64_t kMaxOperatingPowerMilliKw245 = 300000;
inline constexpr std::int64_t kMaxDailyTransportMilliUnits245 =
    2000000000000LL;
inline constexpr std::int64_t kMaxTransportCategoryMilliUnitsDay245 =
    2000000000000LL;
inline constexpr std::int64_t kMaxAvailabilityShareMilliPermille245 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC245 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC245 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM245 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliUnitsDay245 =
    1000000000;
inline constexpr std::int64_t kMaxNetResourceTransferMilliUnitsDay245 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm245 = 10000000;
inline constexpr std::int64_t kMinLegCountMilli245 = 1000;
inline constexpr std::int64_t kMaxLegCountMilli245 = 20000;
inline constexpr std::int64_t kMinOperatorCapacityMilliPersons245 = 1000;
inline constexpr std::int64_t kMaxOperatorCapacityMilliPersons245 = 200000;
inline constexpr std::int64_t kMaxServiceRadiusMilliDm245 =
    1000000;
inline constexpr std::int64_t kMaxOperationsLossShareMilliPermille245 = 200000;
inline constexpr std::int64_t kMaxLinkTransferMilliUnitsDay245 =
    1000000000;
inline constexpr std::int64_t kMaxOperationsLossMilliUnitsDay245 = 1000000000;
inline constexpr std::int64_t
    kMaxOccupiedOperatorMilliUnits245 = 1000000000000LL;
inline constexpr std::int64_t kMaxFreightSupervisionStationServiceRadiusMilliDm245 = 30000;
inline constexpr std::int64_t kMaxCommunityTransportStationServiceRadiusMilliDm245 =
    10000;
inline constexpr std::int64_t kMaxHighwayMaintenanceStationOperationsLossShareMilliPermille245 =
    40000;
inline constexpr std::int64_t kMinTransportReadinessShareMilliPermille245 = 100;
inline constexpr std::int64_t kMaxTransportReadinessShareMilliPermille245 =
    1000000;
inline constexpr std::int64_t kMaxHandlingStageMilli245 = 5000;
inline constexpr std::int64_t kMaxOperationsNeedMilliUnitsDay245 = 20000;
inline constexpr std::int64_t kMaxOperatorNeedMilliUnitsDay245 = 24000;
// Low-grade threshold: transport-operations readiness share (milli
// permille) below this factor times the transport_category
// operations need (milli units/day) is BacklogRisk.
inline constexpr std::int64_t kBacklogPerOperationsNeed245 = 20;
inline constexpr std::int64_t
    kOperatorSaturationOccupancyPermille245 = 900;

enum class FacilityKind245 {
  TransportBureau,
  TransportManagementOffice,
  PassengerStationManagement,
  FreightSupervisionStation,
  BusOperationsStation,
  TaxiRideshareSupervisionStation,
  HighwayMaintenanceStation,
  CommunityTransportStation,
};

inline const char* facility_kind_name245(FacilityKind245 facility_kind) {
  switch (facility_kind) {
    case FacilityKind245::TransportBureau: return "transport_bureau";
    case FacilityKind245::TransportManagementOffice: return "transport_management_office";
    case FacilityKind245::PassengerStationManagement: return "passenger_station_management";
    case FacilityKind245::FreightSupervisionStation: return "freight_supervision_station";
    case FacilityKind245::BusOperationsStation: return "bus_operations_station";
    case FacilityKind245::TaxiRideshareSupervisionStation: return "taxi_rideshare_supervision_station";
    case FacilityKind245::HighwayMaintenanceStation: return "highway_maintenance_station";
    case FacilityKind245::CommunityTransportStation: return "community_transport_station";
  }
  return "transport_bureau";
}

// KindWindow that defines a facility_kind. A facility
// authored outside its window is a
// FacilityKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct FacilityKindRange245 {
  std::int64_t area_lo;
  std::int64_t area_hi;
  std::int64_t response_power_lo;
  std::int64_t response_power_hi;
  std::int64_t availability_window_lo;
  std::int64_t availability_window_hi;
  std::int64_t length_lo;
  std::int64_t length_hi;
  std::int64_t temperature_lo;
  std::int64_t temperature_hi;
};

inline FacilityKindRange245 facility_kind_range245(
    FacilityKind245 facility_kind) {
  switch (facility_kind) {
    case FacilityKind245::TransportBureau:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case FacilityKind245::TransportManagementOffice:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case FacilityKind245::PassengerStationManagement:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case FacilityKind245::FreightSupervisionStation:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case FacilityKind245::BusOperationsStation:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case FacilityKind245::TaxiRideshareSupervisionStation:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case FacilityKind245::HighwayMaintenanceStation:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case FacilityKind245::CommunityTransportStation:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind245 {
  TransportOffice,
  DispatchGate,
  OperationsReviewBench,
  VehicleArchiveYard,
  LicensingServiceLane,
  TransportKiosk,
  VehicleBank,
  OperationsBank,
};

inline const char* node_kind_name245(NodeKind245 kind) {
  switch (kind) {
    case NodeKind245::TransportOffice: return "transport_office";
    case NodeKind245::DispatchGate: return "dispatch_gate";
    case NodeKind245::OperationsReviewBench:
      return "operations_review_bench";
    case NodeKind245::VehicleArchiveYard: return "vehicle_archive_yard";
    case NodeKind245::LicensingServiceLane: return "licensing_service_lane";
    case NodeKind245::TransportKiosk: return "transport_kiosk";
    case NodeKind245::VehicleBank: return "vehicle_bank";
    case NodeKind245::OperationsBank: return "operations_bank";
  }
  return "transport_office";
}

enum class LinkKind245 {
  TransportDispatchRoute,
  OperationsReviewRoute,
  TransportConnector,
  TransportStationRoad,
  BackupOperationsRoute,
  LicensingServiceRoute,
};

inline const char* link_kind_name245(LinkKind245 kind) {
  switch (kind) {
    case LinkKind245::TransportDispatchRoute: return "transport_dispatch_route";
    case LinkKind245::OperationsReviewRoute: return "operations_review_route";
    case LinkKind245::TransportConnector: return "transport_connector";
    case LinkKind245::TransportStationRoad:
      return "transport_station_road";
    case LinkKind245::BackupOperationsRoute:
      return "backup_operations_route";
    case LinkKind245::LicensingServiceRoute: return "licensing_service_route";
  }
  return "transport_dispatch_route";
}

enum class ChannelClass245 {
  DispatchVehicle,
  OperatorShuttle,
  FreightContainer,
  OperationsAccess,
  EmergencyTransportDispatch,
  TransportTelemetry,
};

inline const char* channel_class_name245(ChannelClass245 channel_class) {
  switch (channel_class) {
    case ChannelClass245::DispatchVehicle: return "dispatch_vehicle";
    case ChannelClass245::OperatorShuttle: return "operator_shuttle";
    case ChannelClass245::FreightContainer: return "freight_container";
    case ChannelClass245::OperationsAccess: return "operations_access";
    case ChannelClass245::EmergencyTransportDispatch: return "emergency_transport_dispatch";
    case ChannelClass245::TransportTelemetry: return "transport_telemetry";
  }
  return "dispatch_vehicle";
}

enum class TransportCategory245 {
  Empty,
  PassengerTransportCategory,
  FreightTransportCategory,
  BusOperationsCategory,
  TaxiRideshareCategory,
  HighwayMaintenanceCategory,
  CommunityTransportCategory,
  UnclassifiedCategory,
};

inline const char* transport_category_name245(TransportCategory245 transport_category) {
  switch (transport_category) {
    case TransportCategory245::Empty: return "empty";
    case TransportCategory245::PassengerTransportCategory: return "passenger_transport_category";
    case TransportCategory245::FreightTransportCategory: return "freight_transport_category";
    case TransportCategory245::BusOperationsCategory: return "bus_operations_category";
    case TransportCategory245::TaxiRideshareCategory: return "taxi_rideshare_category";
    case TransportCategory245::HighwayMaintenanceCategory: return "highway_maintenance_category";
    case TransportCategory245::CommunityTransportCategory: return "community_transport_category";
    case TransportCategory245::UnclassifiedCategory: return "unclassified_category";
  }
  return "empty";
}

enum class DiagnosticKind245 {
  DuplicateFacilityId,
  EmptyFacilityName,
  ParameterOutOfRange,
  FacilityKindConflict,
  DuplicateNodeId,
  DuplicateLink,
  TopologyConflict,
  OperationsLossConflict,
  ResourceImbalance,
  DanglingNode,
  IsolatedNode,
  DisconnectedComponent,
  CapacityExceeded,
  BacklogRisk,
  OperatorSaturationRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name245(
    DiagnosticKind245 kind) {
  switch (kind) {
    case DiagnosticKind245::DuplicateFacilityId:
      return "DuplicateFacilityId";
    case DiagnosticKind245::EmptyFacilityName:
      return "EmptyFacilityName";
    case DiagnosticKind245::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind245::FacilityKindConflict:
      return "FacilityKindConflict";
    case DiagnosticKind245::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind245::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind245::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind245::OperationsLossConflict:
      return "OperationsLossConflict";
    case DiagnosticKind245::ResourceImbalance:
      return "ResourceImbalance";
    case DiagnosticKind245::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind245::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind245::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind245::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind245::BacklogRisk:
      return "BacklogRisk";
    case DiagnosticKind245::OperatorSaturationRisk:
      return "OperatorSaturationRisk";
    case DiagnosticKind245::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err245(const char* name,
                          const std::string& detail) {
  return std::string("TransportOperations245") + name + ":" + detail;
}
inline bool valid_id245(const std::string& id,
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
inline bool blank245(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free245(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp245(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node245 {
  std::string id;
  std::string name;
  NodeKind245 kind = NodeKind245::TransportOffice;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t transport_readiness_share_milli_permille = 10000;
  std::int64_t operations_capacity_milli_units_day = 2000000;
  // Signed net resource transfer: positive transport_kiosk
  // response or operations_bank release, negative transport_category
  // uptake or operations_bank filling, zero for
  // passive node kinds.
  std::int64_t net_resource_transfer_milli_units_day = 0;
  // OperationsBank only: assigned operator never above
  // operations_bank capacity (CapacityExceeded).
  std::int64_t assigned_operators_milli_units = 0;
  std::int64_t operator_capacity_milli_units = 0;
  // Authored transport-category definition. Only a operations_bank
  // or vehicle_bank authors a non-empty transport category;
  // every other node authors empty with zero stage
  // and needs.
  TransportCategory245 transport_category = TransportCategory245::Empty;
  std::int64_t transport_stage_milli = 0;
  std::int64_t operations_need_milli_units_day = 0;
  std::int64_t operator_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node245& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           transport_readiness_share_milli_permille == o.transport_readiness_share_milli_permille &&
           operations_capacity_milli_units_day ==
               o.operations_capacity_milli_units_day &&
           net_resource_transfer_milli_units_day == o.net_resource_transfer_milli_units_day &&
           assigned_operators_milli_units ==
               o.assigned_operators_milli_units &&
           operator_capacity_milli_units ==
               o.operator_capacity_milli_units &&
           transport_category == o.transport_category &&
           transport_stage_milli == o.transport_stage_milli &&
           operations_need_milli_units_day ==
               o.operations_need_milli_units_day &&
           operator_need_milli_units_day ==
               o.operator_need_milli_units_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link245 {
  std::string id;
  std::string name;
  LinkKind245 kind = LinkKind245::TransportDispatchRoute;
  ChannelClass245 channel_class = ChannelClass245::DispatchVehicle;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t leg_count_milli = 2000;
  std::int64_t operator_capacity_milli_persons = 70000;
  std::int64_t service_radius_milli_km = 35000;
  std::int64_t operations_loss_share_milli_permille = 20000;
  std::int64_t operations_transfer_milli_units_day = 1000000;
  std::int64_t operations_capacity_milli_units_day = 2000000;
  std::int64_t operations_loss_milli_units_day = 20000;
  bool operator==(const Link245& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           channel_class == o.channel_class && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           leg_count_milli == o.leg_count_milli &&
           operator_capacity_milli_persons == o.operator_capacity_milli_persons &&
           service_radius_milli_km == o.service_radius_milli_km &&
           operations_loss_share_milli_permille == o.operations_loss_share_milli_permille &&
           operations_transfer_milli_units_day == o.operations_transfer_milli_units_day &&
           operations_capacity_milli_units_day ==
               o.operations_capacity_milli_units_day &&
           operations_loss_milli_units_day == o.operations_loss_milli_units_day;
  }
};

struct Facility245 {
  std::string id;
  std::string name;
  FacilityKind245 kind = FacilityKind245::TransportManagementOffice;
  std::int64_t service_span_milli_km = 10000;
  std::int64_t site_area_milli_m2 = 5000000;
  std::int64_t response_power_milli_kw = 50000;
  std::int64_t daily_transport_demand_milli_units = 60000000;
  // Authored daily capacity, milli units per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_transport_capacity_milli_units = 120000000;
  std::int64_t resource_inbound_milli_units_day = 70000000;
  std::int64_t resource_outbound_milli_units_day = 60000000;
  std::int64_t resource_losses_milli_units_day = 10000000;
  std::int64_t availability_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node245> nodes;
  std::vector<Link245> links;
  const Node245* find_node(const std::string& node_id) const {
    for (const Node245& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link245* find_link(
      const std::string& link_id) const {
    for (const Link245& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Facility245& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           service_span_milli_km == o.service_span_milli_km &&
           site_area_milli_m2 == o.site_area_milli_m2 &&
           response_power_milli_kw == o.response_power_milli_kw &&
           daily_transport_demand_milli_units ==
               o.daily_transport_demand_milli_units &&
           daily_transport_capacity_milli_units ==
               o.daily_transport_capacity_milli_units &&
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

struct State245 {
  std::size_t capacity = 64;  // authored facility rows
  // Authored node / link bounds per facility.
  std::size_t max_nodes_per_facility = 128;
  std::size_t max_links_per_facility = 256;
  // Authored total-length bound per facility, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_facility = 100000000;
  std::vector<Facility245> facilities;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateFacilityId diagnostic, never used.
  const Facility245* find_facility(const std::string& id) const {
    for (const Facility245& facility : facilities)
      if (facility.id == id) return &facility;
    return nullptr;
  }
  bool operator==(const State245& o) const {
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

inline State245 make_default_state245() { return State245(); }

inline Node245 make_node245(
    const std::string& id, const std::string& name,
    NodeKind245 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t transport_readiness_share_milli_permille,
    std::int64_t operations_capacity_milli_units_day,
    std::int64_t net_resource_transfer_milli_units_day,
    std::int64_t assigned_operators_milli_units = 0,
    std::int64_t operator_capacity_milli_units = 0) {
  Node245 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.transport_readiness_share_milli_permille = transport_readiness_share_milli_permille;
  node.operations_capacity_milli_units_day = operations_capacity_milli_units_day;
  node.net_resource_transfer_milli_units_day = net_resource_transfer_milli_units_day;
  node.assigned_operators_milli_units = assigned_operators_milli_units;
  node.operator_capacity_milli_units = operator_capacity_milli_units;
  if (kind == NodeKind245::OperationsBank ||
      kind == NodeKind245::VehicleBank) {
    // Standard transport-category definition for a transport-bank
    // or transfer-bank authoring node; set_node245
    // authors it atomically when a different transport category
    // class is wanted.
    node.transport_category = TransportCategory245::PassengerTransportCategory;
    node.transport_stage_milli = 3000;
    node.operations_need_milli_units_day = 5000;
    node.operator_need_milli_units_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link245 make_link245(
    const std::string& id, const std::string& name,
    LinkKind245 kind, ChannelClass245 channel_class,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t leg_count_milli, std::int64_t operator_capacity_milli_persons,
    std::int64_t service_radius_milli_km,
    std::int64_t operations_loss_share_milli_permille,
    std::int64_t operations_transfer_milli_units_day,
    std::int64_t operations_capacity_milli_units_day,
    std::int64_t operations_loss_milli_units_day) {
  Link245 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.channel_class = channel_class;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.leg_count_milli = leg_count_milli;
  link.operator_capacity_milli_persons = operator_capacity_milli_persons;
  link.service_radius_milli_km = service_radius_milli_km;
  link.operations_loss_share_milli_permille = operations_loss_share_milli_permille;
  link.operations_transfer_milli_units_day = operations_transfer_milli_units_day;
  link.operations_capacity_milli_units_day = operations_capacity_milli_units_day;
  link.operations_loss_milli_units_day = operations_loss_milli_units_day;
  return link;
}

inline Facility245 make_facility245(
    const std::string& id, const std::string& name,
    FacilityKind245 kind, std::int64_t service_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t response_power_milli_kw,
    std::int64_t daily_transport_demand_milli_units,
    std::int64_t daily_transport_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Facility245 facility;
  facility.id = id;
  facility.name = name;
  facility.kind = kind;
  facility.service_span_milli_km = service_span_milli_km;
  facility.site_area_milli_m2 = site_area_milli_m2;
  facility.response_power_milli_kw = response_power_milli_kw;
  facility.daily_transport_demand_milli_units =
      daily_transport_demand_milli_units;
  facility.daily_transport_capacity_milli_units =
      daily_transport_capacity_milli_units;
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
inline std::vector<const Node245*> distinct_nodes245(
    const Facility245& facility) {
  std::vector<const Node245*> out;
  std::set<std::string> seen;
  for (const Node245& node : facility.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link245*> distinct_links245(
    const Facility245& facility) {
  std::vector<const Link245*> out;
  std::set<std::string> seen;
  for (const Link245& link : facility.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree245(const Facility245& facility,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node245* node : distinct_nodes245(facility))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link245* link :
       distinct_links245(facility)) {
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
inline std::size_t component_count245(
    const Facility245& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node245* node : distinct_nodes245(facility))
    node_ids.insert(node->id);
  for (const Link245* link :
       distinct_links245(facility)) {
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

inline std::size_t node_kind_count245(const Facility245& facility,
                                      NodeKind245 kind) {
  std::size_t count = 0;
  for (const Node245* node : distinct_nodes245(facility))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count245(
    const Facility245& facility, LinkKind245 kind) {
  std::size_t count = 0;
  for (const Link245* link :
       distinct_links245(facility))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count245(
    const Facility245& facility) {
  std::set<int> seen;
  for (const Node245* node : distinct_nodes245(facility))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count245(
    const Facility245& facility) {
  std::set<int> seen;
  for (const Link245* link :
       distinct_links245(facility))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_channel_class_count245(
    const Facility245& facility) {
  std::set<int> seen;
  for (const Link245* link :
       distinct_links245(facility))
    seen.insert(static_cast<int>(link->channel_class));
  return seen.size();
}

inline std::int64_t total_length245(
    const Facility245& facility) {
  std::int64_t total = 0;
  for (const Link245* link :
       distinct_links245(facility))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_operations_transfer245(
    const Facility245& facility) {
  std::int64_t total = 0;
  for (const Link245* link :
       distinct_links245(facility))
    total += link->operations_transfer_milli_units_day;
  return total;
}

inline std::int64_t total_link_operations_capacity245(
    const Facility245& facility) {
  std::int64_t total = 0;
  for (const Link245* link :
       distinct_links245(facility))
    total += link->operations_capacity_milli_units_day;
  return total;
}

// Mean link service radius, milli km; zero with
// no links.
inline std::int64_t mean_service_radius245(
    const Facility245& facility) {
  const std::size_t count = distinct_links245(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link245* link :
       distinct_links245(facility))
    total += link->service_radius_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_leg_count245(
    const Facility245& facility) {
  const std::size_t count = distinct_links245(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link245* link :
       distinct_links245(facility))
    total += link->leg_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// TransportCategory inbound minus resource outbound minus resource losses
// losses,
// milli units per day; zero is exact authored
// resource conservation.
inline std::int64_t resource_residual245(
    const Facility245& facility) {
  return facility.resource_inbound_milli_units_day -
         facility.resource_outbound_milli_units_day -
         facility.resource_losses_milli_units_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille245(
    const Facility245& facility) {
  if (facility.daily_transport_capacity_milli_units <= 0) return 0;
  return facility.daily_transport_demand_milli_units * 1000 /
         facility.daily_transport_capacity_milli_units;
}

// Authored operations_loss at the authored transport_office and operations_loss
// share, milli units/day: operations_transfer_milli_units_day *
// operations_loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored operations_loss is returned so no
// operations_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_operations_loss245(const Link245& link) {
  if (link.operations_transfer_milli_units_day < 0 ||
      link.operations_transfer_milli_units_day > kMaxLinkTransferMilliUnitsDay245 ||
      link.operations_loss_share_milli_permille < 0 ||
      link.operations_loss_share_milli_permille >
          kMaxOperationsLossShareMilliPermille245)
    return link.operations_loss_milli_units_day;
  return link.operations_transfer_milli_units_day *
         link.operations_loss_share_milli_permille / 1000000;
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
inline std::int64_t connectivity_permille245(
    const Facility245& facility) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links245(facility).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count245(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count245(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_channel_class_count245(facility)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count245(facility);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Quality figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t quality_permille245(
    const Facility245& facility) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille245(facility) / 2);
  const std::int64_t score =
      connectivity_permille245(facility) - penalty;
  return score < 0 ? 0 : score;
}

// Mea transport stage over distinct transport-bank /
// transfer-bank authoring nodes, milli stages; zero
// with no authoring node.
inline std::int64_t mean_transport_stage245(
    const Facility245& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node245* node : distinct_nodes245(facility))
    if (node->kind == NodeKind245::OperationsBank ||
        node->kind == NodeKind245::VehicleBank) {
      total += node->transport_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock operations need over distinct
// transport-bank / transfer-bank authoring nodes, milli
// units/day.
inline std::int64_t total_operations_need245(
    const Facility245& facility) {
  std::int64_t total = 0;
  for (const Node245* node : distinct_nodes245(facility))
    if (node->kind == NodeKind245::OperationsBank ||
        node->kind == NodeKind245::VehicleBank)
      total += node->operations_need_milli_units_day;
  return total;
}

// Mean operator need over distinct transport-bank /
// transfer-bank authoring nodes, milli units/day;
// zero with no authoring node.
inline std::int64_t mean_operator_need245(
    const Facility245& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node245* node : distinct_nodes245(facility))
    if (node->kind == NodeKind245::OperationsBank ||
        node->kind == NodeKind245::VehicleBank) {
      total += node->operator_need_milli_units_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state245(const State245& state) {
  if (!state.authored_only)
    return detail::err245("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxFacilitys245)
    return detail::err245(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_facility < 1 ||
      state.max_nodes_per_facility > kMaxNodesPerFacility245)
    return detail::err245(
        "MaxNodesInvalid",
        "max_nodes_per_facility=" +
            std::to_string(state.max_nodes_per_facility));
  if (state.max_links_per_facility < 1 ||
      state.max_links_per_facility >
          kMaxLinksPerFacility245)
    return detail::err245(
        "MaxLinksInvalid",
        "max_links_per_facility=" +
            std::to_string(state.max_links_per_facility));
  if (state.max_total_length_per_facility < 1 ||
      state.max_total_length_per_facility > 4000000000000LL)
    return detail::err245(
        "MaxTotalLengthInvalid",
        "max_total_length_per_facility=" +
            std::to_string(state.max_total_length_per_facility));
  if (state.facilities.size() > kMaxFacilitys245)
    return detail::err245(
        "FacilityCountOverCap",
        "count=" + std::to_string(state.facilities.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Facility245& facility : state.facilities) {
    if (!detail::valid_id245(facility.id, kMaxIdLength245))
      return detail::err245("FacilityIdInvalid",
                            "id=" + facility.id);
    if (facility.name.size() > kMaxNameLength245 ||
        !detail::control_free245(facility.name))
      return detail::err245("FacilityNameInvalid",
                            "id=" + facility.id);
    if (!wide(facility.service_span_milli_km) ||
        !wide(facility.site_area_milli_m2) ||
        !wide(facility.response_power_milli_kw) ||
        !wide(facility.daily_transport_demand_milli_units) ||
        !wide(facility.daily_transport_capacity_milli_units) ||
        !wide(facility.resource_inbound_milli_units_day) ||
        !wide(facility.resource_outbound_milli_units_day) ||
        !wide(facility.resource_losses_milli_units_day) ||
        !wide(facility.availability_share_milli_permille) ||
        !wide(facility.temperature_milli_c))
      return detail::err245("FacilityParameterInvalid",
                            "id=" + facility.id);
    if (facility.nodes.size() > kMaxNodesPerFacility245)
      return detail::err245(
          "NodeCountOverCap",
          "id=" + facility.id +
              ":count=" + std::to_string(facility.nodes.size()));
    for (const Node245& node : facility.nodes) {
      if (!detail::valid_id245(node.id, kMaxNodeIdLength245))
        return detail::err245(
            "NodeIdInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength245 ||
          !detail::control_free245(node.name))
        return detail::err245(
            "NodeNameInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.transport_readiness_share_milli_permille) ||
          !wide(node.operations_capacity_milli_units_day) ||
          !wide(node.net_resource_transfer_milli_units_day) ||
          !wide(node.assigned_operators_milli_units) ||
          !wide(node.operator_capacity_milli_units) ||
          !wide(node.transport_stage_milli) ||
          !wide(node.operations_need_milli_units_day) ||
          !wide(node.operator_need_milli_units_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err245(
            "NodeParameterInvalid",
            "facility=" + facility.id + ":node=" + node.id);
    }
    if (facility.links.size() > kMaxLinksPerFacility245)
      return detail::err245(
          "LinkCountOverCap",
          "id=" + facility.id + ":count=" +
              std::to_string(facility.links.size()));
    for (const Link245& link : facility.links) {
      if (!detail::valid_id245(link.id, kMaxNodeIdLength245))
        return detail::err245(
            "LinkIdInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength245 ||
          !detail::control_free245(link.name))
        return detail::err245(
            "LinkNameInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (!detail::valid_id245(link.from_node,
                               kMaxNodeIdLength245) ||
          !detail::valid_id245(link.to_node,
                               kMaxNodeIdLength245))
        return detail::err245(
            "LinkNodeInvalid",
            "facility=" + facility.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.leg_count_milli) ||
          !wide(link.operator_capacity_milli_persons) ||
          !wide(link.service_radius_milli_km) ||
          !wide(link.operations_loss_share_milli_permille) ||
          !wide(link.operations_transfer_milli_units_day) ||
          !wide(link.operations_capacity_milli_units_day) ||
          !wide(link.operations_loss_milli_units_day))
        return detail::err245(
            "LinkParameterInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic245 {
  DiagnosticKind245 kind =
      DiagnosticKind245::ParameterOutOfRange;
  std::string entity;     // facility / node / link / facilities
  std::string subject;    // facility id (or facilities)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // facility row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic245 make_diagnostic245(
    DiagnosticKind245 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic245 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err245(diagnostic_kind_name245(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain245 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain245> facility_domains245(
    const Facility245& facility) {
  std::vector<ParamDomain245> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain245 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("service_span_milli_km", facility.service_span_milli_km,
      kMinServiceSpanMilliKm245, kMaxServiceSpanMilliKm245);
  add("site_area_milli_m2", facility.site_area_milli_m2,
      1, kMaxSiteAreaMilliM2_245);
  add("response_power_milli_kw", facility.response_power_milli_kw,
      0, kMaxOperatingPowerMilliKw245);
  add("daily_transport_demand_milli_units",
      facility.daily_transport_demand_milli_units, 0,
      kMaxDailyTransportMilliUnits245);
  add("daily_transport_capacity_milli_units",
      facility.daily_transport_capacity_milli_units, 0,
      kMaxDailyTransportMilliUnits245);
  add("resource_inbound_milli_units_day",
      facility.resource_inbound_milli_units_day, 0,
      kMaxTransportCategoryMilliUnitsDay245);
  add("resource_outbound_milli_units_day",
      facility.resource_outbound_milli_units_day, 0, kMaxTransportCategoryMilliUnitsDay245);
  add("resource_losses_milli_units_day",
      facility.resource_losses_milli_units_day, 0,
      kMaxTransportCategoryMilliUnitsDay245);
  add("availability_share_milli_permille",
      facility.availability_share_milli_permille, 0,
      kMaxAvailabilityShareMilliPermille245);
  add("temperature_milli_c", facility.temperature_milli_c,
      kMinTemperatureMilliC245, kMaxTemperatureMilliC245);
  return domains;
}
inline std::vector<ParamDomain245> node_domains245(
    const Node245& node) {
  std::vector<ParamDomain245> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain245 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM245,
      kMaxCoordinateMilliM245);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM245,
      kMaxCoordinateMilliM245);
  add("transport_readiness_share_milli_permille",
      node.transport_readiness_share_milli_permille,
      kMinTransportReadinessShareMilliPermille245,
      kMaxTransportReadinessShareMilliPermille245);
  add("operations_capacity_milli_units_day", node.operations_capacity_milli_units_day,
      0, kMaxNodeLineCapacityMilliUnitsDay245);
  add("net_resource_transfer_milli_units_day", node.net_resource_transfer_milli_units_day,
      -kMaxNetResourceTransferMilliUnitsDay245, kMaxNetResourceTransferMilliUnitsDay245);
  add("assigned_operators_milli_units", node.assigned_operators_milli_units,
      0, kMaxOccupiedOperatorMilliUnits245);
  add("operator_capacity_milli_units",
      node.operator_capacity_milli_units, 0,
      kMaxOccupiedOperatorMilliUnits245);
  add("transport_stage_milli", node.transport_stage_milli, 0,
      kMaxHandlingStageMilli245);
  add("operations_need_milli_units_day",
      node.operations_need_milli_units_day, 0,
      kMaxOperationsNeedMilliUnitsDay245);
  add("operator_need_milli_units_day",
      node.operator_need_milli_units_day, 0,
      kMaxOperatorNeedMilliUnitsDay245);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC245, kMaxTemperatureMilliC245);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC245, kMaxTemperatureMilliC245);
  return domains;
}
inline std::vector<ParamDomain245> link_domains245(
    const Link245& link) {
  std::vector<ParamDomain245> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain245 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm245);
  add("leg_count_milli", link.leg_count_milli,
      kMinLegCountMilli245, kMaxLegCountMilli245);
  add("operator_capacity_milli_persons", link.operator_capacity_milli_persons, kMinOperatorCapacityMilliPersons245,
      kMaxOperatorCapacityMilliPersons245);
  add("service_radius_milli_km", link.service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm245);
  add("operations_loss_share_milli_permille",
      link.operations_loss_share_milli_permille, 0,
      kMaxOperationsLossShareMilliPermille245);
  add("operations_transfer_milli_units_day", link.operations_transfer_milli_units_day, 0,
      kMaxLinkTransferMilliUnitsDay245);
  add("operations_capacity_milli_units_day",
      link.operations_capacity_milli_units_day, 0,
      kMaxLinkTransferMilliUnitsDay245);
  add("operations_loss_milli_units_day", link.operations_loss_milli_units_day, 0,
      kMaxOperationsLossMilliUnitsDay245);
  return domains;
}
// First facility_kind rule the facility breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string facility_kind_conflict245(
    const Facility245& facility, std::string* field) {
  const FacilityKindRange245 range =
      facility_kind_range245(facility.kind);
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
  conflict = check("response_power_milli_kw",
                   facility.response_power_milli_kw, range.response_power_lo,
                   range.response_power_hi);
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
// are only checked when both nodes exist (a
// dangling node is its own diagnostic).
inline std::string link_conflict245(
    const Facility245& facility, const Link245& link,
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
  if (link.kind == LinkKind245::OperationsReviewRoute &&
      facility.kind != FacilityKind245::TransportManagementOffice &&
      facility.kind != FacilityKind245::PassengerStationManagement &&
      facility.kind != FacilityKind245::BusOperationsStation &&
      facility.kind != FacilityKind245::TaxiRideshareSupervisionStation)
    return conflict(
        "kind",
        std::string("kind=operations_review_route:facility_kind=") +
            facility_kind_name245(facility.kind) +
            ":expected=transport_management_office_or_passenger_station_management_or_"
            "bus_operations_station_or_taxi_rideshare_supervision_station");
  if (link.channel_class == ChannelClass245::EmergencyTransportDispatch &&
      facility.kind != FacilityKind245::HighwayMaintenanceStation &&
      facility.kind != FacilityKind245::PassengerStationManagement &&
      facility.kind != FacilityKind245::BusOperationsStation)
    return conflict(
        "channel_class",
        std::string("channel_class=emergency_transport_dispatch:facility_kind=") +
            facility_kind_name245(facility.kind) +
            ":expected=highway_maintenance_station_or_passenger_station_management_or_"
            "bus_operations_station");
  if (facility.kind == FacilityKind245::HighwayMaintenanceStation &&
      link.channel_class != ChannelClass245::EmergencyTransportDispatch)
    return conflict(
        "channel_class",
        std::string("channel_class=") +
            channel_class_name245(link.channel_class) +
            ":facility_kind=highway_maintenance_station:expected=emergency_transport_dispatch");
  if (facility.kind == FacilityKind245::FreightSupervisionStation &&
      link.service_radius_milli_km >
          kMaxFreightSupervisionStationServiceRadiusMilliDm245)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=freight_supervision_station:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxFreightSupervisionStationServiceRadiusMilliDm245));
  if (facility.kind == FacilityKind245::CommunityTransportStation &&
      link.service_radius_milli_km >
          kMaxCommunityTransportStationServiceRadiusMilliDm245)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=community_transport_station:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxCommunityTransportStationServiceRadiusMilliDm245));
  if (facility.kind == FacilityKind245::HighwayMaintenanceStation &&
      link.operations_loss_share_milli_permille >
          kMaxHighwayMaintenanceStationOperationsLossShareMilliPermille245)
    return conflict(
        "operations_loss_share_milli_permille",
        "facility_kind=highway_maintenance_station:operations_loss_share_milli_permille=" +
            std::to_string(link.operations_loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxHighwayMaintenanceStationOperationsLossShareMilliPermille245));
  if (link.service_radius_milli_km >= 0 &&
      link.service_radius_milli_km <
          facility.service_span_milli_km &&
      facility.service_span_milli_km >=
          kMinServiceSpanMilliKm245 &&
      facility.service_span_milli_km <=
          kMaxServiceSpanMilliKm245)
    return conflict(
        "service_radius_milli_km",
        "service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":service_span_milli_km=" +
            std::to_string(facility.service_span_milli_km) +
            ":expected=rating_at_least_nominal");
  if (link.leg_count_milli % 1000 != 0)
    return conflict(
        "leg_count_milli",
        "leg_count_milli=" +
            std::to_string(link.leg_count_milli) +
            ":expected=whole_segments");
  const Node245* from = facility.find_node(link.from_node);
  const Node245* to = facility.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind245::TransportStationRoad &&
        from->kind != NodeKind245::OperationsReviewBench &&
        to->kind != NodeKind245::OperationsReviewBench)
      return conflict(
          "kind",
          "kind=transport_station_road:from_kind=" +
              std::string(node_kind_name245(from->kind)) +
              ":to_kind=" + node_kind_name245(to->kind) +
              ":expected=operations_review_bench_node_at_an_end");
    if (link.kind == LinkKind245::BackupOperationsRoute &&
        from->kind != NodeKind245::VehicleArchiveYard &&
        from->kind != NodeKind245::LicensingServiceLane &&
        to->kind != NodeKind245::VehicleArchiveYard &&
        to->kind != NodeKind245::LicensingServiceLane)
      return conflict(
          "kind",
          "kind=backup_operations_route:from_kind=" +
              std::string(node_kind_name245(from->kind)) +
              ":to_kind=" + node_kind_name245(to->kind) +
              ":expected=vehicle_archive_yard_or_licensing_service_lane_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored operations_loss disagrees with operations transfer times
// operations-loss share; empty when it agrees within ten
// percent plus 1000 milli units/day.
inline std::string operations_loss_conflict245(
    const Link245& link, std::string* field) {
  const std::int64_t expected =
      expected_operations_loss245(link);
  const std::int64_t tolerance =
      1000 + (expected > 0 ? expected / 10 : 0);
  const std::int64_t delta =
      link.operations_loss_milli_units_day > expected
          ? link.operations_loss_milli_units_day - expected
          : expected - link.operations_loss_milli_units_day;
  if (delta <= tolerance) {
    field->clear();
    return "";
  }
  *field = "operations_loss_milli_units_day";
  return "operations_loss_milli_units_day=" +
         std::to_string(link.operations_loss_milli_units_day) +
         ":load_times_operations_loss_share=" +
         std::to_string(expected) +
         ":tolerance=" + std::to_string(tolerance);
}
inline std::string link_signature245(
    const Link245& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name245(link.kind) + "|" +
         channel_class_name245(link.channel_class) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.leg_count_milli) + "|" +
         std::to_string(link.operator_capacity_milli_persons) + "|" +
         std::to_string(link.service_radius_milli_km) + "|" +
         std::to_string(link.operations_loss_share_milli_permille) + "|" +
         std::to_string(link.operations_transfer_milli_units_day) + "|" +
         std::to_string(link.operations_capacity_milli_units_day) + "|" +
         std::to_string(link.operations_loss_milli_units_day);
}
}  // namespace detail

inline std::vector<Diagnostic245> diagnostics245(
    const State245& state) {
  std::vector<Diagnostic245> out;
  if (state.facilities.size() > state.capacity) {
    out.push_back(detail::make_diagnostic245(
        DiagnosticKind245::CapacityExceeded, "facilities",
        "facilities", "capacity", state.facilities.size(), 0,
        "facilities=" + std::to_string(state.facilities.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility245& facility = state.facilities[i];
    if (!seen_facilities.insert(facility.id).second) {
      out.push_back(detail::make_diagnostic245(
          DiagnosticKind245::DuplicateFacilityId, "facility",
          facility.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank245(facility.name)) {
      out.push_back(detail::make_diagnostic245(
          DiagnosticKind245::EmptyFacilityName, "facility",
          facility.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain245& domain :
         detail::facility_domains245(facility)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic245(
          DiagnosticKind245::ParameterOutOfRange, "facility",
          facility.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::facility_kind_conflict245(facility, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic245(
          DiagnosticKind245::FacilityKindConflict, "facility",
          facility.id, conflict_field, i, 0,
          std::string("facility_kind=") +
              facility_kind_name245(facility.kind) + ":" +
              conflict));
    }
    if (resource_residual245(facility) != 0) {
      out.push_back(detail::make_diagnostic245(
          DiagnosticKind245::ResourceImbalance, "facility",
          facility.id, "resource_inbound_milli_units_day", i, 0,
          "resource_inbound_milli_units_day=" +
              std::to_string(facility.resource_inbound_milli_units_day) +
              ":resource_outbound_milli_units_day=" +
              std::to_string(facility.resource_outbound_milli_units_day) +
              ":resource_losses_milli_units_day=" +
              std::to_string(
                  facility.resource_losses_milli_units_day) +
              ":residual=" +
              std::to_string(resource_residual245(facility)) +
              ":expected=resource_inbound_equals_outbound_plus_losses"));
    }
    if (facility.daily_transport_demand_milli_units >
        facility.daily_transport_capacity_milli_units) {
      out.push_back(detail::make_diagnostic245(
          DiagnosticKind245::CapacityExceeded, "facility",
          facility.id, "daily_transport_capacity_milli_units", i, 0,
          "daily_transport_demand_milli_units=" +
              std::to_string(
                  facility.daily_transport_demand_milli_units) +
              ":daily_transport_capacity_milli_units=" +
              std::to_string(
                  facility.daily_transport_capacity_milli_units)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node245& node : facility.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node245& node = facility.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::DuplicateNodeId, "node",
            facility.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain245& domain :
           detail::node_domains245(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::ParameterOutOfRange, "node",
            facility.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree245(facility, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::IsolatedNode, "node", facility.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name245(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind245::DispatchGate &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=dispatch_gate:degree=" +
                std::to_string(degree) +
                ":expected=dispatch_gate_degree_one"));
      } else if (node.kind == NodeKind245::TransportOffice &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=transport_office:degree=" +
                std::to_string(degree) +
                ":expected=operations_degree_at_least_two"));
      }
      // Net resource transfer sign must agree with the node kind:
      // transport_kiosk >= 0, vehicle_bank <= 0, passive
      // exactly 0, operations_bank either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind245::TransportKiosk &&
          node.kind != NodeKind245::VehicleBank &&
          node.kind != NodeKind245::OperationsBank;
      if ((node.kind == NodeKind245::TransportKiosk &&
           node.net_resource_transfer_milli_units_day < 0) ||
          (node.kind == NodeKind245::VehicleBank &&
           node.net_resource_transfer_milli_units_day > 0) ||
          (passive && node.net_resource_transfer_milli_units_day != 0)) {
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::TopologyConflict, "node",
            facility.id, node.id + ":net_resource_transfer_milli_units_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name245(node.kind) +
                ":net_resource_transfer_milli_units_day=" +
                std::to_string(node.net_resource_transfer_milli_units_day) +
                ":expected=net_transfer_sign_matches_kind"));
      }
      if (node.net_resource_transfer_milli_units_day >
              node.operations_capacity_milli_units_day ||
          node.net_resource_transfer_milli_units_day <
              -node.operations_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::CapacityExceeded, "node",
            facility.id, node.id + ":operations_capacity_milli_units_day",
            i, s,
            "node=" + node.id + ":net_resource_transfer_milli_units_day=" +
                std::to_string(node.net_resource_transfer_milli_units_day) +
                ":operations_capacity_milli_units_day=" +
                std::to_string(node.operations_capacity_milli_units_day)));
      }
      if (node.kind != NodeKind245::OperationsBank &&
          (node.assigned_operators_milli_units != 0 ||
           node.operator_capacity_milli_units != 0)) {
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::TopologyConflict, "node",
            facility.id, node.id + ":assigned_operators_milli_units",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name245(node.kind) +
                ":assigned_operators_milli_units=" +
                std::to_string(node.assigned_operators_milli_units) +
                ":operator_capacity_milli_units=" +
                std::to_string(
                    node.operator_capacity_milli_units) +
                ":expected=operations_bank_node_only"));
      }
      if (node.kind == NodeKind245::OperationsBank &&
          node.net_resource_transfer_milli_units_day != 0 &&
          node.operator_capacity_milli_units == 0) {
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::TopologyConflict, "node",
            facility.id, node.id + ":operator_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":kind=operations_bank:net_resource_transfer_milli_units_day=" +
                std::to_string(node.net_resource_transfer_milli_units_day) +
                ":operator_capacity_milli_units=0"
                ":expected=operator_capacity_for_net_transfer"));
      }
      if (node.assigned_operators_milli_units >
          node.operator_capacity_milli_units) {
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::CapacityExceeded, "node",
            facility.id, node.id + ":operator_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":assigned_operators_milli_units=" +
                std::to_string(node.assigned_operators_milli_units) +
                ":operator_capacity_milli_units=" +
                std::to_string(
                    node.operator_capacity_milli_units)));
      }
      // TransportCategory definition agreement, backlog,
      // operator_saturation and temperature window. Only
      // operations_bank / vehicle_bank author a transport category.
      const bool authoring =
          node.kind == NodeKind245::OperationsBank ||
          node.kind == NodeKind245::VehicleBank;
      if ((authoring && node.transport_category == TransportCategory245::Empty) ||
          (!authoring && node.transport_category != TransportCategory245::Empty) ||
          (authoring &&
           (node.transport_stage_milli < 1000 ||
            node.operations_need_milli_units_day <= 0 ||
            node.operator_need_milli_units_day <= 0)) ||
          (!authoring &&
           (node.transport_stage_milli != 0 ||
            node.operations_need_milli_units_day != 0 ||
            node.operator_need_milli_units_day != 0))) {
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::TopologyConflict, "node",
            facility.id, node.id + ":transport_category", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name245(node.kind) +
                ":transport_category=" + transport_category_name245(node.transport_category) +
                ":transport_stage_milli=" +
                std::to_string(node.transport_stage_milli) +
                ":operations_need_milli_units_day=" +
                std::to_string(
                    node.operations_need_milli_units_day) +
                ":operator_need_milli_units_day=" +
                std::to_string(
                    node.operator_need_milli_units_day) +
                ":expected=transport_category_definition_matches_kind"));
      }
      if (authoring && node.transport_category != TransportCategory245::Empty &&
          node.operations_need_milli_units_day > 0 &&
          node.transport_readiness_share_milli_permille <
              node.operations_need_milli_units_day *
                  kBacklogPerOperationsNeed245) {
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::BacklogRisk, "node", facility.id,
            node.id + ":transport_readiness_share_milli_permille", i, s,
            "node=" + node.id +
                ":transport_category=" + transport_category_name245(node.transport_category) +
                ":transport_readiness_share_milli_permille=" +
                std::to_string(
                    node.transport_readiness_share_milli_permille) +
                ":operations_need_milli_units_day=" +
                std::to_string(
                    node.operations_need_milli_units_day) +
                ":expected=transport_readiness_share_at_least_twenty_per_"
                "operations_need"));
      }
      // OperatorSaturation: assigned operators above 900 permille
      // of operator capacity; freight_transport_category transport_category and
      // highway_maintenance_station facilities are exempt.
      if (node.kind == NodeKind245::OperationsBank &&
          node.transport_category != TransportCategory245::Empty &&
          node.transport_category != TransportCategory245::FreightTransportCategory &&
          facility.kind != FacilityKind245::HighwayMaintenanceStation &&
          node.operator_capacity_milli_units > 0 &&
          node.assigned_operators_milli_units * 1000 >
              kOperatorSaturationOccupancyPermille245 *
                  node.operator_capacity_milli_units) {
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::OperatorSaturationRisk, "node", facility.id,
            node.id + ":assigned_operators_milli_units", i, s,
            "node=" + node.id +
                ":transport_category=" + transport_category_name245(node.transport_category) +
                ":assigned_operators_milli_units=" +
                std::to_string(node.assigned_operators_milli_units) +
                ":operator_capacity_milli_units=" +
                std::to_string(
                    node.operator_capacity_milli_units) +
                ":expected=stored_at_most_900_permille_of_"
                "operator_capacity_or_freight_transport_category_or_"
                "highway_maintenance_station_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (authoring && node.transport_category != TransportCategory245::Empty &&
           (facility.temperature_milli_c <
                node.temp_min_milli_c ||
            facility.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::TemperatureConflict, "node",
            facility.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":transport_category=" + transport_category_name245(node.transport_category) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":facility_temperature_milli_c=" +
                std::to_string(facility.temperature_milli_c) +
                ":expected=ambient_inside_transport_category_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link245& link = facility.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::DuplicateLink, "link",
            facility.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature245(link))
               .second) {
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::DuplicateLink, "link",
            facility.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain245& domain :
           detail::link_domains245(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::ParameterOutOfRange, "link",
            facility.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict245(facility, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::TopologyConflict, "link",
            facility.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::operations_loss_conflict245(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::OperationsLossConflict, "link",
            facility.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.operations_transfer_milli_units_day >
          link.operations_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::CapacityExceeded, "link",
            facility.id,
            link.id + ":operations_capacity_milli_units_day", i, s,
            "link=" + link.id +
                ":operations_transfer_milli_units_day=" +
                std::to_string(link.operations_transfer_milli_units_day) +
                ":operations_capacity_milli_units_day=" +
                std::to_string(
                    link.operations_capacity_milli_units_day)));
      }
      const bool from_missing =
          node_ids.find(link.from_node) == node_ids.end();
      const bool to_missing =
          node_ids.find(link.to_node) == node_ids.end();
      if (from_missing || to_missing) {
        out.push_back(detail::make_diagnostic245(
            DiagnosticKind245::DanglingNode, "link",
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
    const std::size_t components = component_count245(facility);
    if (components > 1) {
      out.push_back(detail::make_diagnostic245(
          DiagnosticKind245::DisconnectedComponent, "facility",
          facility.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (facility.nodes.size() > state.max_nodes_per_facility) {
      out.push_back(detail::make_diagnostic245(
          DiagnosticKind245::CapacityExceeded, "facility",
          facility.id, "nodes", i, facility.nodes.size(),
          "nodes=" + std::to_string(facility.nodes.size()) +
              ":max_nodes_per_facility=" +
              std::to_string(state.max_nodes_per_facility)));
    }
    if (facility.links.size() >
        state.max_links_per_facility) {
      out.push_back(detail::make_diagnostic245(
          DiagnosticKind245::CapacityExceeded, "facility",
          facility.id, "links", i, facility.links.size(),
          "links=" +
              std::to_string(facility.links.size()) +
              ":max_links_per_facility=" +
              std::to_string(state.max_links_per_facility)));
    }
    const std::int64_t total = total_length245(facility);
    if (total > state.max_total_length_per_facility) {
      out.push_back(detail::make_diagnostic245(
          DiagnosticKind245::CapacityExceeded, "facility",
          facility.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_facility=" +
              std::to_string(state.max_total_length_per_facility)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count245(const State245& state) {
  return diagnostics245(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, facility_kind conflict, transport_office imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason245(
    const State245& state, const std::string& facility_id) {
  std::size_t rows = 0;
  for (const Facility245& row : state.facilities)
    if (row.id == facility_id) ++rows;
  if (rows > 1) return "DuplicateFacilityId";
  for (const Diagnostic245& diagnostic :
       diagnostics245(state)) {
    if (diagnostic.subject != facility_id) continue;
    if (diagnostic.kind == DiagnosticKind245::EmptyFacilityName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind245::DuplicateFacilityId)
      continue;
    return diagnostic_kind_name245(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct FacilityEvaluation245 {
  std::string facility_id;
  bool known = false;
  bool withheld = true;
  FacilityKind245 kind = FacilityKind245::TransportManagementOffice;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t operations_count = 0;
  std::size_t transport_kiosk_count = 0;
  std::size_t vehicle_bank_count = 0;
  std::size_t operations_bank_count = 0;
  std::int64_t total_net_resource_transfer_milli_units_day = 0;
  std::int64_t total_assigned_operators_milli_units = 0;
  std::int64_t total_operator_capacity_milli_units = 0;
  std::int64_t operator_fill_permille = 0;
  std::int64_t mean_transport_stage_milli = 0;
  std::int64_t total_operations_need_milli_units_day = 0;
  std::int64_t mean_operator_need_milli_units_day = 0;
  std::size_t distinct_node_kind_count = 0;
  std::size_t distinct_link_kind_count = 0;
  std::size_t distinct_channel_class_count = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_link_operations_transfer_milli_units_day = 0;
  std::int64_t total_link_operations_capacity_milli_units_day = 0;
  std::int64_t mean_service_radius_milli_km = 0;
  std::int64_t mean_leg_count_milli = 0;
  std::int64_t resource_residual_milli_units_day = 0;
  std::int64_t demand_ratio_permille = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t quality_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline FacilityEvaluation245 evaluate_facility245(
    const State245& state, const std::string& facility_id) {
  FacilityEvaluation245 evaluation;
  evaluation.facility_id = facility_id;
  const Facility245* facility = state.find_facility(facility_id);
  if (facility == nullptr) {
    evaluation.status = detail::err245(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=UnknownFacility");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = facility->kind;
  evaluation.node_count = distinct_nodes245(*facility).size();
  evaluation.link_count =
      distinct_links245(*facility).size();
  evaluation.component_count = component_count245(*facility);
  evaluation.operations_count =
      node_kind_count245(*facility, NodeKind245::TransportOffice);
  evaluation.transport_kiosk_count =
      node_kind_count245(*facility, NodeKind245::TransportKiosk);
  evaluation.vehicle_bank_count =
      node_kind_count245(*facility, NodeKind245::VehicleBank);
  evaluation.operations_bank_count =
      node_kind_count245(*facility, NodeKind245::OperationsBank);
  for (const Node245* node : distinct_nodes245(*facility)) {
    evaluation.total_net_resource_transfer_milli_units_day +=
        node->net_resource_transfer_milli_units_day;
    evaluation.total_assigned_operators_milli_units +=
        node->assigned_operators_milli_units;
    evaluation.total_operator_capacity_milli_units +=
        node->operator_capacity_milli_units;
  }
  if (evaluation.total_operator_capacity_milli_units > 0)
    evaluation.operator_fill_permille =
        evaluation.total_assigned_operators_milli_units * 1000 /
        evaluation.total_operator_capacity_milli_units;
  evaluation.mean_transport_stage_milli =
      mean_transport_stage245(*facility);
  evaluation.total_operations_need_milli_units_day =
      total_operations_need245(*facility);
  evaluation.mean_operator_need_milli_units_day =
      mean_operator_need245(*facility);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count245(*facility);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count245(*facility);
  evaluation.distinct_channel_class_count =
      distinct_channel_class_count245(*facility);
  evaluation.total_length_milli_km = total_length245(*facility);
  evaluation.total_link_operations_transfer_milli_units_day =
      total_link_operations_transfer245(*facility);
  evaluation.total_link_operations_capacity_milli_units_day =
      total_link_operations_capacity245(*facility);
  evaluation.mean_service_radius_milli_km =
      mean_service_radius245(*facility);
  evaluation.mean_leg_count_milli =
      mean_leg_count245(*facility);
  evaluation.resource_residual_milli_units_day =
      resource_residual245(*facility);
  evaluation.demand_ratio_permille =
      demand_ratio_permille245(*facility);
  evaluation.connectivity_permille =
      connectivity_permille245(*facility);
  evaluation.quality_permille = quality_permille245(*facility);
  const std::string reason =
      detail::withheld_reason245(state, facility_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err245(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct FacilityRow245 {
  std::string facility_id;
  std::string name;
  std::string kind;
  std::int64_t site_area_milli_m2 = 0;
  std::int64_t response_power_milli_kw = 0;
  std::int64_t daily_transport_demand_milli_units = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t vehicle_bank_count = 0;
  std::int64_t mean_transport_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<FacilityRow245> facility_rows245(
    const State245& state) {
  const std::vector<Diagnostic245> diagnostics =
      diagnostics245(state);
  std::vector<FacilityRow245> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility245& facility = state.facilities[i];
    FacilityRow245 row;
    row.facility_id = facility.id;
    row.name = facility.name;
    row.kind = facility_kind_name245(facility.kind);
    row.site_area_milli_m2 = facility.site_area_milli_m2;
    row.response_power_milli_kw = facility.response_power_milli_kw;
    row.daily_transport_demand_milli_units =
        facility.daily_transport_demand_milli_units;
    row.node_count = distinct_nodes245(facility).size();
    row.link_count = distinct_links245(facility).size();
    row.vehicle_bank_count =
        node_kind_count245(facility, NodeKind245::VehicleBank);
    row.mean_transport_stage_milli =
        mean_transport_stage245(facility);
    row.connectivity_permille =
        connectivity_permille245(facility);
    row.demand_ratio_permille =
        demand_ratio_permille245(facility);
    row.status = "ok";
    for (const Diagnostic245& diagnostic : diagnostics) {
      if (diagnostic.subject == facility.id &&
          diagnostic.index == i &&
          diagnostic.entity != "facilities") {
        row.status = diagnostic_kind_name245(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(facility.id).second && row.status == "ok")
      row.status = "DuplicateFacilityId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow245 {
  std::string facility_id;
  std::string link_id;
  std::string kind;
  std::string channel_class;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 0;
  std::int64_t service_radius_milli_km = 0;
  std::int64_t operations_transfer_milli_units_day = 0;
  std::string status;
};

inline std::vector<LinkRow245> link_rows245(
    const State245& state) {
  const std::vector<Diagnostic245> diagnostics =
      diagnostics245(state);
  std::vector<LinkRow245> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility245& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link245& link = facility.links[s];
      LinkRow245 row;
      row.facility_id = facility.id;
      row.link_id = link.id;
      row.kind = link_kind_name245(link.kind);
      row.channel_class = channel_class_name245(link.channel_class);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.service_radius_milli_km = link.service_radius_milli_km;
      row.operations_transfer_milli_units_day = link.operations_transfer_milli_units_day;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic245& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name245(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow245 {
  std::string facility_id;
  std::string node_id;
  std::string kind;
  std::string transport_category;
  std::int64_t transport_stage_milli = 0;
  std::int64_t transport_readiness_share_milli_permille = 0;
  std::int64_t operations_need_milli_units_day = 0;
  std::int64_t operator_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow245> node_rows245(
    const State245& state) {
  const std::vector<Diagnostic245> diagnostics =
      diagnostics245(state);
  std::vector<NodeRow245> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility245& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node245& node = facility.nodes[s];
      NodeRow245 row;
      row.facility_id = facility.id;
      row.node_id = node.id;
      row.kind = node_kind_name245(node.kind);
      row.transport_category = transport_category_name245(node.transport_category);
      row.transport_stage_milli = node.transport_stage_milli;
      row.transport_readiness_share_milli_permille =
          node.transport_readiness_share_milli_permille;
      row.operations_need_milli_units_day =
          node.operations_need_milli_units_day;
      row.operator_need_milli_units_day =
          node.operator_need_milli_units_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic245& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name245(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary245 {
  std::size_t facility_count = 0;
  std::size_t distinct_facility_count = 0;
  std::size_t node_count = 0;     // distinct facilities/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct facilities (a
  // withheld facility still contributes its authored
  // numbers here, as in road167; the per-facility
  // evaluation is what withholds).
  std::int64_t total_daily_transport_demand_milli_units = 0;
  std::int64_t mean_daily_transport_demand_milli_units = 0;
  std::int64_t total_site_area_milli_m2 = 0;
  std::int64_t mean_site_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_resource_outbound_milli_units_day = 0;
  std::int64_t total_resource_inbound_milli_units_day = 0;
  std::int64_t total_resource_losses_milli_units_day = 0;
  std::int64_t total_assigned_operators_milli_units = 0;
  std::int64_t total_operator_capacity_milli_units = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t vehicle_bank_count = 0;
  std::size_t operations_bank_count = 0;
  std::int64_t mean_transport_stage_milli = 0;
  std::int64_t total_operations_need_milli_units_day = 0;
  std::size_t withheld_facility_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t facility_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary245 summary245(const State245& state) {
  Summary245 summary;
  summary.facility_count = state.facilities.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t transport_stage_sum = 0;
  std::set<std::string> seen;
  for (const Facility245& facility : state.facilities) {
    if (!seen.insert(facility.id).second) continue;
    ++summary.distinct_facility_count;
    summary.node_count += distinct_nodes245(facility).size();
    summary.link_count +=
        distinct_links245(facility).size();
    summary.total_daily_transport_demand_milli_units +=
        facility.daily_transport_demand_milli_units;
    summary.total_site_area_milli_m2 +=
        facility.site_area_milli_m2;
    summary.total_length_milli_km += total_length245(facility);
    summary.total_resource_outbound_milli_units_day +=
        facility.resource_outbound_milli_units_day;
    summary.total_resource_inbound_milli_units_day +=
        facility.resource_inbound_milli_units_day;
    summary.total_resource_losses_milli_units_day +=
        facility.resource_losses_milli_units_day;
    for (const Node245* node : distinct_nodes245(facility)) {
      summary.total_assigned_operators_milli_units +=
          node->assigned_operators_milli_units;
      summary.total_operator_capacity_milli_units +=
          node->operator_capacity_milli_units;
    }
    temperature_sum += facility.temperature_milli_c;
    connectivity_sum += connectivity_permille245(facility);
    summary.vehicle_bank_count +=
        node_kind_count245(facility, NodeKind245::VehicleBank);
    summary.operations_bank_count +=
        node_kind_count245(facility, NodeKind245::OperationsBank);
    summary.total_operations_need_milli_units_day +=
        total_operations_need245(facility);
    for (const Node245* node : distinct_nodes245(facility))
      if (node->kind == NodeKind245::OperationsBank ||
          node->kind == NodeKind245::VehicleBank)
        transport_stage_sum += node->transport_stage_milli;
    if (evaluate_facility245(state, facility.id).withheld)
      ++summary.withheld_facility_count;
  }
  if (summary.distinct_facility_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_facility_count);
    summary.mean_daily_transport_demand_milli_units =
        summary.total_daily_transport_demand_milli_units / distinct;
    summary.mean_site_area_milli_m2 =
        summary.total_site_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.operations_bank_count +
          summary.vehicle_bank_count >
      0)
    summary.mean_transport_stage_milli =
        transport_stage_sum /
        static_cast<std::int64_t>(summary.operations_bank_count +
                                  summary.vehicle_bank_count);
  const std::vector<Diagnostic245> diagnostics =
      diagnostics245(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic245& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind245::CapacityExceeded)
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
// on its first transport link (ParameterOutOfRange);
// categoryless_passenger_station_management authors an availability
// share under the passenger_station_management window
// (FacilityKindConflict); imbalanced_transport_management_office
// authors resource inbound above resource outbound
// plus resource losses (ResourceImbalance);
// dangling_transport_management_office authors a transport link
// into a node that does not
// exist (DanglingNode); disconnected_transport_management_office
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_transport_bureau row stands last
// (DuplicateFacilityId). north_transport_bureau,
// district_transport_management_office, remote_passenger_station_management,
// ridge_bus_operations_station and highway_maintenance_station_site are clean.
// Known total daily transport demand 380000000
// milli units, mean daily transport demand 38000000,
// total site area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct facilities; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the availability share
// into the passenger_station_management window, rebalances
// resource outbound to resource inbound minus resource losses
// losses, repoints the dangling licensing_service_route at
// the transport_kiosk node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten facilities, 60 nodes, 51 links,
// total length 219001 milli km, total
// resource outbound 390000000 milli units per day,
// mean connectivity 856 permille.
inline State245 make_demo_state245() {
  State245 state;
  state.capacity = 64;
  state.max_nodes_per_facility = 128;
  state.max_links_per_facility = 256;
  state.max_total_length_per_facility = 100000000;

  // Standard six-node / five-link facility:
  // transport_kiosk, licensing_service_lane, operations_review_bench,
  // vehicle_bank, operations_bank (passenger_transport_category transport_category,
  // established transport stage),
  // operations_bank and dispatch_gate nodes; transport_dispatch_route,
  // transport_station_road, operations_review_route (transport_dispatch_route outside
  // operations_review_route facility kinds), connector and
  // transport links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, FacilityKind245 kind,
                           std::int64_t service_span,
                           std::int64_t area,
                           std::int64_t response_power,
                           std::int64_t demand,
                           std::int64_t capacity,
                           std::int64_t inbound,
                           std::int64_t resource_outbound,
                           std::int64_t resource_losses,
                           std::int64_t availability_window,
                           std::int64_t temperature) {
    Facility245 facility = make_facility245(
        id, id, kind, service_span, area, response_power, demand,
        capacity, inbound, resource_outbound, resource_losses, availability_window,
        temperature);
    const bool operations_review_route_ok =
        kind == FacilityKind245::TransportManagementOffice ||
        kind == FacilityKind245::PassengerStationManagement ||
        kind == FacilityKind245::BusOperationsStation ||
        kind == FacilityKind245::TaxiRideshareSupervisionStation;
    const bool highway_maintenance_station = kind == FacilityKind245::HighwayMaintenanceStation;
    const std::int64_t share = highway_maintenance_station ? 10000 : 20000;
    const std::int64_t operations_loss = 1000000 * share / 1000000;
    const ChannelClass245 main_channel_class =
        highway_maintenance_station ? ChannelClass245::EmergencyTransportDispatch
             : (kind == FacilityKind245::TransportBureau
                    ? ChannelClass245::FreightContainer
                    : ChannelClass245::DispatchVehicle);
    const ChannelClass245 connector_channel_class =
        highway_maintenance_station ? ChannelClass245::EmergencyTransportDispatch : ChannelClass245::FreightContainer;
    facility.nodes.push_back(make_node245(
        "transport_kiosk_node", "TransportKiosk", NodeKind245::TransportKiosk,
        -12000000, 0, service_span, 5000000, 4000000));
    facility.nodes.push_back(make_node245(
        "licensing_service_lane_node", "LicensingServiceLane", NodeKind245::LicensingServiceLane,
        -4000000, 0, service_span, 6000000, 0));
    facility.nodes.push_back(make_node245(
        "operations_review_bench_node", "OperationsReviewBench",
        NodeKind245::OperationsReviewBench, 0, 0, service_span, 4000000, 0));
    facility.nodes.push_back(make_node245(
        "vehicle_bank", "VehicleBank", NodeKind245::VehicleBank, 6000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node245(
        "operations_bank_node", "OperationsBank", NodeKind245::OperationsBank,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    facility.nodes.push_back(make_node245(
        "dispatch_gate_node", "DispatchGate", NodeKind245::DispatchGate, 10000000,
        0, service_span, 1000000, 0));
    facility.links.push_back(make_link245(
        "inbound_resource", "Inbound resource route", LinkKind245::TransportDispatchRoute,
        main_channel_class, "transport_kiosk_node", "licensing_service_lane_node", 12000, 2000,
        70000, service_span, share, 1000000, 2000000, operations_loss));
    facility.links.push_back(make_link245(
        "transport_station_road", "Access link",
        LinkKind245::TransportStationRoad,
        highway_maintenance_station ? ChannelClass245::EmergencyTransportDispatch : ChannelClass245::OperatorShuttle,
        "licensing_service_lane_node", "operations_review_bench_node", 2000, 2000, 70000, service_span,
        share, 1000000, 2000000, operations_loss));
    facility.links.push_back(make_link245(
        "vehicle_bank_feed", "VehicleBank feed",
        operations_review_route_ok ? LinkKind245::OperationsReviewRoute : LinkKind245::TransportDispatchRoute,
        main_channel_class, "operations_review_bench_node", "vehicle_bank", 5000, 2000,
        70000, service_span, share, 1000000, 2000000, operations_loss));
    facility.links.push_back(make_link245(
        "operations_bank_tie", "OperationsBank connector", LinkKind245::TransportConnector,
        connector_channel_class, "licensing_service_lane_node", "operations_bank_node", 3000, 2000,
        70000, service_span, share, 1000000, 2000000, operations_loss));
    facility.links.push_back(make_link245(
        "dispatch_gate_licensing_service_route", "DispatchGate transport link", LinkKind245::LicensingServiceRoute,
        highway_maintenance_station ? ChannelClass245::EmergencyTransportDispatch
             : (kind == FacilityKind245::TransportBureau
                    ? ChannelClass245::OperationsAccess
                    : ChannelClass245::DispatchVehicle),
        "vehicle_bank", "dispatch_gate_node", 1000, 2000, 70000, service_span,
        share, 1000000, 2000000, operations_loss));
    return facility;
  };

  Facility245 north = standard(
      "north_transport_bureau", FacilityKind245::TransportBureau, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Facility245 city = standard(
      "district_transport_management_office", FacilityKind245::TransportManagementOffice, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Facility245 harbor = standard(
      "remote_passenger_station_management", FacilityKind245::PassengerStationManagement, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Facility245 ridge = standard(
      "ridge_bus_operations_station", FacilityKind245::BusOperationsStation, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Facility245 highway_maintenance_station_site = standard(
      "highway_maintenance_station_site", FacilityKind245::HighwayMaintenanceStation, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Facility245 broken = standard(
      "broken_main", FacilityKind245::TransportManagementOffice, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Facility245 categoryless = standard(
      "categoryless_passenger_station_management", FacilityKind245::PassengerStationManagement, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Facility245 imbalanced = standard(
      "imbalanced_transport_management_office", FacilityKind245::TransportManagementOffice,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Facility245 dangling = standard(
      "dangling_transport_management_office", FacilityKind245::TransportManagementOffice,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link245(
      "ghost_licensing_service_route", "Ghost transport link", LinkKind245::LicensingServiceRoute,
      ChannelClass245::DispatchVehicle, "licensing_service_lane_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Facility245 split = standard(
      "disconnected_transport_management_office", FacilityKind245::TransportManagementOffice,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: transport_kiosk/licensing_service_lane/operations_review_bench and
  // vehicle_bank/operations_bank/dispatch_gate (the
  // dangling facility carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "vehicle_bank";
  split.links[2].to_node = "operations_bank_node";
  split.links[3].from_node = "operations_bank_node";
  split.links[3].to_node = "dispatch_gate_node";

  state.facilities.push_back(north);
  state.facilities.push_back(city);
  state.facilities.push_back(harbor);
  state.facilities.push_back(ridge);
  state.facilities.push_back(highway_maintenance_station_site);
  state.facilities.push_back(broken);
  state.facilities.push_back(categoryless);
  state.facilities.push_back(imbalanced);
  state.facilities.push_back(dangling);
  state.facilities.push_back(split);
  state.facilities.push_back(north);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte245(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text245(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte245(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text245(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte245(static_cast<unsigned char>(c)))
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
    if (safe_byte245(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines245(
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
inline std::vector<std::string> split_fields245(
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
inline bool field_value245(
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
inline bool parse_u64_245(const std::string& text,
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
inline bool parse_i64_245(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_245(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag245(const std::string& text, bool* out) {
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
inline std::string malformed245(const std::string& where) {
  return err245("Malformed", where);
}
inline bool facility_kind_from245(const std::string& name,
                             FacilityKind245* out) {
  const FacilityKind245 all[] = {
      FacilityKind245::TransportBureau,   FacilityKind245::TransportManagementOffice,
      FacilityKind245::PassengerStationManagement, FacilityKind245::FreightSupervisionStation,
      FacilityKind245::BusOperationsStation,     FacilityKind245::TaxiRideshareSupervisionStation,
      FacilityKind245::HighwayMaintenanceStation,    FacilityKind245::CommunityTransportStation};
  for (FacilityKind245 value : all)
    if (name == facility_kind_name245(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from245(const std::string& name,
                              NodeKind245* out) {
  const NodeKind245 all[] = {
      NodeKind245::TransportOffice,    NodeKind245::DispatchGate,
      NodeKind245::OperationsReviewBench,      NodeKind245::VehicleArchiveYard,
      NodeKind245::LicensingServiceLane, NodeKind245::TransportKiosk,
      NodeKind245::VehicleBank,      NodeKind245::OperationsBank};
  for (NodeKind245 value : all)
    if (name == node_kind_name245(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from245(const std::string& name,
                                 LinkKind245* out) {
  const LinkKind245 all[] = {
      LinkKind245::TransportDispatchRoute, LinkKind245::OperationsReviewRoute,
      LinkKind245::TransportConnector, LinkKind245::TransportStationRoad,
      LinkKind245::BackupOperationsRoute,   LinkKind245::LicensingServiceRoute};
  for (LinkKind245 value : all)
    if (name == link_kind_name245(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool channel_class_from245(const std::string& name,
                            ChannelClass245* out) {
  const ChannelClass245 all[] = {
      ChannelClass245::DispatchVehicle, ChannelClass245::OperatorShuttle,
      ChannelClass245::FreightContainer,  ChannelClass245::OperationsAccess,
      ChannelClass245::EmergencyTransportDispatch,    ChannelClass245::TransportTelemetry};
  for (ChannelClass245 value : all)
    if (name == channel_class_name245(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool transport_category_from245(const std::string& name,
                         TransportCategory245* out) {
  const TransportCategory245 all[] = {
      TransportCategory245::Empty,   TransportCategory245::PassengerTransportCategory,
      TransportCategory245::FreightTransportCategory,     TransportCategory245::BusOperationsCategory,
      TransportCategory245::TaxiRideshareCategory,  TransportCategory245::HighwayMaintenanceCategory,
      TransportCategory245::CommunityTransportCategory, TransportCategory245::UnclassifiedCategory};
  for (TransportCategory245 value : all)
    if (name == transport_category_name245(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link245(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed245(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_245(link.substr(prefix.size()), &parsed)) {
    *error = malformed245(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed245(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize245(const State245& state) {
  std::string out = "weftforge-transport_operations245 1\n";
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
  for (const Facility245& facility : state.facilities) {
    out += "facility id=" + facility.id;
    out += " name=" + detail::encode_text245(facility.name);
    out += " facility_kind=";
    out += facility_kind_name245(facility.kind);
    out += " service_span_milli_km=" +
           std::to_string(facility.service_span_milli_km);
    out += " site_area_milli_m2=" +
           std::to_string(facility.site_area_milli_m2);
    out += " response_power_milli_kw=" +
           std::to_string(facility.response_power_milli_kw);
    out += " daily_transport_demand_milli_units=" +
           std::to_string(facility.daily_transport_demand_milli_units);
    out += " daily_transport_capacity_milli_units=" +
           std::to_string(
               facility.daily_transport_capacity_milli_units);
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
    for (const Node245& node : facility.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text245(node.name);
      out += " kind=";
      out += node_kind_name245(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " transport_readiness_share_milli_permille=" +
             std::to_string(node.transport_readiness_share_milli_permille);
      out += " operations_capacity_milli_units_day=" +
             std::to_string(node.operations_capacity_milli_units_day);
      out += " net_resource_transfer_milli_units_day=" +
             std::to_string(node.net_resource_transfer_milli_units_day);
      out += " assigned_operators_milli_units=" +
             std::to_string(node.assigned_operators_milli_units);
      out += " operator_capacity_milli_units=" +
             std::to_string(node.operator_capacity_milli_units);
      out += " transport_category=";
      out += transport_category_name245(node.transport_category);
      out += " transport_stage_milli=" +
             std::to_string(node.transport_stage_milli);
      out += " operations_need_milli_units_day=" +
             std::to_string(node.operations_need_milli_units_day);
      out += " operator_need_milli_units_day=" +
             std::to_string(
                 node.operator_need_milli_units_day);
      out += " temp_min_milli_c=" +
             std::to_string(node.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(node.temp_max_milli_c);
      out += "\n";
    }
    for (const Link245& link : facility.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text245(link.name);
      out += " kind=";
      out += link_kind_name245(link.kind);
      out += " channel_class=";
      out += channel_class_name245(link.channel_class);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " leg_count_milli=" +
             std::to_string(link.leg_count_milli);
      out += " operator_capacity_milli_persons=" +
             std::to_string(link.operator_capacity_milli_persons);
      out += " service_radius_milli_km=" +
             std::to_string(link.service_radius_milli_km);
      out += " operations_loss_share_milli_permille=" +
             std::to_string(link.operations_loss_share_milli_permille);
      out += " operations_transfer_milli_units_day=" +
             std::to_string(link.operations_transfer_milli_units_day);
      out += " operations_capacity_milli_units_day=" +
             std::to_string(link.operations_capacity_milli_units_day);
      out += " operations_loss_milli_units_day=" +
             std::to_string(link.operations_loss_milli_units_day);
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
inline std::string deserialize245(const std::string& text,
                                  State245* target) {
  if (target == nullptr)
    return detail::err245("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines245(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-transport_operations245 1")
    return detail::malformed245("header");
  State245 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields245(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value245(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value245(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value245(fields, 3,
                                "max_nodes_per_facility",
                                &max_nodes) ||
        !detail::field_value245(fields, 4,
                                "max_links_per_facility",
                                &max_links) ||
        !detail::field_value245(
            fields, 5, "max_total_length_per_facility",
            &max_length))
      return detail::malformed245("settings");
    bool authored_only = false;
    if (!detail::parse_flag245(authored, &authored_only))
      return detail::malformed245("settings_authored_only");
    if (!authored_only)
      return detail::err245("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_245(capacity, &parsed) ||
        parsed > kMaxFacilitys245)
      return detail::malformed245("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_245(max_nodes, &parsed) ||
        parsed > kMaxNodesPerFacility245)
      return detail::malformed245("settings_max_nodes");
    candidate.max_nodes_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_245(max_links, &parsed) ||
        parsed > kMaxLinksPerFacility245)
      return detail::malformed245("settings_max_links");
    candidate.max_links_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_245(
            max_length, &candidate.max_total_length_per_facility))
      return detail::malformed245("settings_max_length");
  }
  std::size_t facility_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link245(next(), "facilities",
                                     kMaxFacilitys245,
                                     &facility_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < facility_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields245(next());
    if (fields.size() != 16 || fields[0] != "facility")
      return detail::malformed245("facility_shape");
    Facility245 facility;
    std::string value;
    if (!detail::field_value245(fields, 1, "id", &facility.id))
      return detail::malformed245("facility_id_field");
    if (!detail::field_value245(fields, 2, "name", &value) ||
        !detail::decode_text245(value, &facility.name))
      return detail::malformed245("facility_name_escape");
    if (!detail::field_value245(fields, 3, "facility_kind",
                                &value) ||
        !detail::facility_kind_from245(value, &facility.kind))
      return detail::malformed245("facility_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value245(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_245(value, out);
    };
    if (!number(4, "service_span_milli_km",
                &facility.service_span_milli_km))
      return detail::malformed245("facility_service_span");
    if (!number(5, "site_area_milli_m2",
                &facility.site_area_milli_m2))
      return detail::malformed245("facility_site_area");
    if (!number(6, "response_power_milli_kw",
                &facility.response_power_milli_kw))
      return detail::malformed245("facility_annual_response_power");
    if (!number(7, "daily_transport_demand_milli_units",
                &facility.daily_transport_demand_milli_units))
      return detail::malformed245("facility_daily_transport_demand");
    if (!number(8, "daily_transport_capacity_milli_units",
                &facility.daily_transport_capacity_milli_units))
      return detail::malformed245("facility_daily_transport_capacity");
    if (!number(9, "resource_inbound_milli_units_day",
                &facility.resource_inbound_milli_units_day))
      return detail::malformed245("facility_resource_inbound");
    if (!number(10, "resource_outbound_milli_units_day",
                &facility.resource_outbound_milli_units_day))
      return detail::malformed245("facility_resource_outbound");
    if (!number(11, "resource_losses_milli_units_day",
                &facility.resource_losses_milli_units_day))
      return detail::malformed245("facility_resource_losses");
    if (!number(12, "availability_share_milli_permille",
                &facility.availability_share_milli_permille))
      return detail::malformed245("facility_availability_share");
    if (!number(13, "temperature_milli_c",
                &facility.temperature_milli_c))
      return detail::malformed245("facility_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value245(fields, 14, "nodes", &value) ||
        !detail::parse_u64_245(value, &node_count) ||
        node_count > kMaxNodesPerFacility245)
      return detail::malformed245("facility_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value245(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_245(value, &link_count) ||
        link_count > kMaxLinksPerFacility245)
      return detail::malformed245("facility_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields245(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed245("node_shape");
      Node245 node;
      if (!detail::field_value245(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed245("node_id_field");
      if (!detail::field_value245(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text245(value, &node.name))
        return detail::malformed245("node_name_escape");
      if (!detail::field_value245(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from245(value, &node.kind))
        return detail::malformed245("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value245(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_245(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed245("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed245("node_y");
      if (!node_number(6, "transport_readiness_share_milli_permille",
                       &node.transport_readiness_share_milli_permille))
        return detail::malformed245("node_transport_readiness_share");
      if (!node_number(7, "operations_capacity_milli_units_day",
                       &node.operations_capacity_milli_units_day))
        return detail::malformed245("node_operations_capacity");
      if (!node_number(8, "net_resource_transfer_milli_units_day",
                       &node.net_resource_transfer_milli_units_day))
        return detail::malformed245("node_net_transfer");
      if (!node_number(9, "assigned_operators_milli_units",
                       &node.assigned_operators_milli_units))
        return detail::malformed245("node_assigned_operators");
      if (!node_number(10, "operator_capacity_milli_units",
                       &node.operator_capacity_milli_units))
        return detail::malformed245("node_operator_capacity");
      if (!detail::field_value245(node_fields, 11, "transport_category",
                                  &value) ||
          !detail::transport_category_from245(value, &node.transport_category))
        return detail::malformed245("node_transport_category");
      if (!node_number(12, "transport_stage_milli",
                       &node.transport_stage_milli))
        return detail::malformed245("node_transport_stage");
      if (!node_number(13, "operations_need_milli_units_day",
                       &node.operations_need_milli_units_day))
        return detail::malformed245("node_operations_need");
      if (!node_number(14, "operator_need_milli_units_day",
                       &node.operator_need_milli_units_day))
        return detail::malformed245("node_operator_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed245("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed245("node_temp_max");
      facility.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields245(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed245("link_shape");
      Link245 link;
      if (!detail::field_value245(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed245("link_id_field");
      if (!detail::field_value245(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text245(value, &link.name))
        return detail::malformed245("link_name_escape");
      if (!detail::field_value245(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from245(value, &link.kind))
        return detail::malformed245("link_kind");
      if (!detail::field_value245(link_fields, 4, "channel_class",
                                  &value) ||
          !detail::channel_class_from245(value, &link.channel_class))
        return detail::malformed245("link_channel_class");
      if (!detail::field_value245(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed245("link_from_node_field");
      if (!detail::field_value245(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed245("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value245(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_245(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed245("link_length");
      if (!link_number(8, "leg_count_milli",
                          &link.leg_count_milli))
        return detail::malformed245("link_leg_count");
      if (!link_number(9, "operator_capacity_milli_persons",
                          &link.operator_capacity_milli_persons))
        return detail::malformed245("link_section");
      if (!link_number(10, "service_radius_milli_km",
                          &link.service_radius_milli_km))
        return detail::malformed245("link_pressure_rating");
      if (!link_number(11, "operations_loss_share_milli_permille",
                          &link.operations_loss_share_milli_permille))
        return detail::malformed245("link_operations_loss_share");
      if (!link_number(12, "operations_transfer_milli_units_day",
                          &link.operations_transfer_milli_units_day))
        return detail::malformed245("link_transfer");
      if (!link_number(13, "operations_capacity_milli_units_day",
                          &link.operations_capacity_milli_units_day))
        return detail::malformed245("link_operations_capacity");
      if (!link_number(14, "operations_loss_milli_units_day",
                          &link.operations_loss_milli_units_day))
        return detail::malformed245("link_operations_loss");
      facility.links.push_back(link);
    }
    candidate.facilities.push_back(facility);
  }
  if (next() != "end") return detail::malformed245("missing_end");
  if (at != links.size()) return detail::malformed245("trailing");
  const std::string error = validate_state245(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity245(
    const Diagnostic245& diagnostic) {
  return std::string(diagnostic_kind_name245(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit245(State245* state,
                             State245 candidate) {
  const std::string error = validate_state245(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic245& diagnostic : diagnostics245(*state))
    ++before[diagnostic_identity245(diagnostic)];
  for (const Diagnostic245& diagnostic :
       diagnostics245(candidate)) {
    const std::string identity =
        diagnostic_identity245(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err245("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Facility245* mutable_facility245(State245* state,
                                      const std::string& id) {
  for (Facility245& facility : state->facilities)
    if (facility.id == id) return &facility;
  return nullptr;
}
inline Node245* mutable_node245(Facility245* facility,
                                const std::string& node_id) {
  for (Node245& node : facility->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link245* mutable_link245(
    Facility245* facility, const std::string& link_id) {
  for (Link245& link : facility->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string facility_unknown245(const std::string& id) {
  return err245("FacilityUnknown", "facility=" + id);
}
inline std::string node_unknown245(const std::string& id,
                                   const std::string& node_id) {
  return err245("NodeUnknown",
                "facility=" + id + ":node=" + node_id);
}
inline std::string link_unknown245(
    const std::string& id, const std::string& link_id) {
  return err245("LinkUnknown",
                "facility=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_facility245(State245* state,
                                  const Facility245& facility) {
  if (state == nullptr)
    return detail::err245("NullTarget", "add_facility");
  State245 candidate = *state;
  candidate.facilities.push_back(facility);
  return detail::commit245(state, std::move(candidate));
}

inline std::string remove_facility245(State245* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err245("NullTarget", "remove_facility");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown245(id);
  State245 candidate = *state;
  candidate.facilities.erase(
      std::remove_if(candidate.facilities.begin(),
                     candidate.facilities.end(),
                     [&id](const Facility245& facility) {
                       return facility.id == id;
                     }),
      candidate.facilities.end());
  return detail::commit245(state, std::move(candidate));
}

inline std::string rename_facility_id245(
    State245* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err245("NullTarget", "rename_facility_id");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown245(id);
  State245 candidate = *state;
  detail::mutable_facility245(&candidate, id)->id = new_id;
  return detail::commit245(state, std::move(candidate));
}

inline std::string set_facility_name245(State245* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err245("NullTarget", "set_facility_name");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown245(id);
  State245 candidate = *state;
  detail::mutable_facility245(&candidate, id)->name = name;
  return detail::commit245(state, std::move(candidate));
}

// Facility kind and every facility parameter atomically,
// so no intermediate FacilityKindConflict or
// ResourceImbalance is created.
inline std::string set_facility_params245(
    State245* state, const std::string& id, FacilityKind245 kind,
    std::int64_t service_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t response_power_milli_kw,
    std::int64_t daily_transport_demand_milli_units,
    std::int64_t daily_transport_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err245("NullTarget", "set_facility_params");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown245(id);
  State245 candidate = *state;
  Facility245* facility = detail::mutable_facility245(&candidate, id);
  facility->kind = kind;
  facility->service_span_milli_km = service_span_milli_km;
  facility->site_area_milli_m2 = site_area_milli_m2;
  facility->response_power_milli_kw = response_power_milli_kw;
  facility->daily_transport_demand_milli_units =
      daily_transport_demand_milli_units;
  facility->daily_transport_capacity_milli_units =
      daily_transport_capacity_milli_units;
  facility->resource_inbound_milli_units_day = resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day = resource_outbound_milli_units_day;
  facility->resource_losses_milli_units_day =
      resource_losses_milli_units_day;
  facility->availability_share_milli_permille =
      availability_share_milli_permille;
  facility->temperature_milli_c = temperature_milli_c;
  return detail::commit245(state, std::move(candidate));
}

inline std::string add_node245(State245* state,
                               const std::string& facility_id,
                               const Node245& node) {
  if (state == nullptr)
    return detail::err245("NullTarget", "add_node");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown245(facility_id);
  State245 candidate = *state;
  detail::mutable_facility245(&candidate, facility_id)
      ->nodes.push_back(node);
  return detail::commit245(state, std::move(candidate));
}

inline std::string remove_node245(State245* state,
                                  const std::string& facility_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err245("NullTarget", "remove_node");
  const Facility245* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown245(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown245(facility_id, node_id);
  State245 candidate = *state;
  Facility245* target =
      detail::mutable_facility245(&candidate, facility_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node245& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit245(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same facility, in the
// same candidate.
inline std::string rename_node_id245(
    State245* state, const std::string& facility_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err245("NullTarget", "rename_node_id");
  const Facility245* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown245(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown245(facility_id, node_id);
  State245 candidate = *state;
  Facility245* target =
      detail::mutable_facility245(&candidate, facility_id);
  detail::mutable_node245(target, node_id)->id = new_id;
  for (Link245& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit245(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node245(State245* state,
                               const std::string& facility_id,
                               const Node245& node) {
  if (state == nullptr)
    return detail::err245("NullTarget", "set_node");
  const Facility245* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown245(facility_id);
  if (facility->find_node(node.id) == nullptr)
    return detail::node_unknown245(facility_id, node.id);
  State245 candidate = *state;
  *detail::mutable_node245(
      detail::mutable_facility245(&candidate, facility_id),
      node.id) = node;
  return detail::commit245(state, std::move(candidate));
}

inline std::string add_link245(State245* state,
                                  const std::string& facility_id,
                                  const Link245& link) {
  if (state == nullptr)
    return detail::err245("NullTarget", "add_link");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown245(facility_id);
  State245 candidate = *state;
  detail::mutable_facility245(&candidate, facility_id)
      ->links.push_back(link);
  return detail::commit245(state, std::move(candidate));
}

inline std::string remove_link245(
    State245* state, const std::string& facility_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err245("NullTarget", "remove_link");
  const Facility245* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown245(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown245(facility_id, link_id);
  State245 candidate = *state;
  Facility245* target =
      detail::mutable_facility245(&candidate, facility_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link245& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit245(state, std::move(candidate));
}

inline std::string rename_link_id245(
    State245* state, const std::string& facility_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err245("NullTarget", "rename_link_id");
  const Facility245* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown245(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown245(facility_id, link_id);
  State245 candidate = *state;
  detail::mutable_link245(
      detail::mutable_facility245(&candidate, facility_id),
      link_id)
      ->id = new_id;
  return detail::commit245(state, std::move(candidate));
}

// Kind, channel_class, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or OperationsLossConflict is
// created.
inline std::string set_link245(State245* state,
                                  const std::string& facility_id,
                                  const Link245& link) {
  if (state == nullptr)
    return detail::err245("NullTarget", "set_link");
  const Facility245* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown245(facility_id);
  if (facility->find_link(link.id) == nullptr)
    return detail::link_unknown245(facility_id, link.id);
  State245 candidate = *state;
  *detail::mutable_link245(
      detail::mutable_facility245(&candidate, facility_id),
      link.id) = link;
  return detail::commit245(state, std::move(candidate));
}

inline std::string swap_link245(State245* state,
                                   const std::string& facility_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err245("NullTarget", "swap_link");
  const Facility245* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown245(facility_id);
  if (facility->find_link(first_id) == nullptr)
    return detail::link_unknown245(facility_id, first_id);
  if (facility->find_link(second_id) == nullptr)
    return detail::link_unknown245(facility_id, second_id);
  State245 candidate = *state;
  Facility245* target =
      detail::mutable_facility245(&candidate, facility_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit245(state, std::move(candidate));
}

inline std::string set_capacity245(State245* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err245("NullTarget", "set_capacity");
  State245 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit245(state, std::move(candidate));
}

inline std::string set_limits245(
    State245* state, std::size_t max_nodes_per_facility,
    std::size_t max_links_per_facility,
    std::int64_t max_total_length_per_facility) {
  if (state == nullptr)
    return detail::err245("NullTarget", "set_limits");
  State245 candidate = *state;
  candidate.max_nodes_per_facility = max_nodes_per_facility;
  candidate.max_links_per_facility = max_links_per_facility;
  candidate.max_total_length_per_facility =
      max_total_length_per_facility;
  return detail::commit245(state, std::move(candidate));
}

inline std::string load_demo245(State245* state) {
  if (state == nullptr)
    return detail::err245("NullTarget", "load_demo");
  State245 candidate = make_demo_state245();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear245(State245* state) {
  if (state == nullptr)
    return detail::err245("NullTarget", "clear");
  State245 candidate = *state;
  candidate.facilities.clear();
  return detail::commit245(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a facility_kind clamp unbalancing transport_office, a
// link clamp breaking loss time, a connector
// landing on a dispatch_gate) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* facility_field245(
    Facility245* facility, const std::string& field) {
  if (field == "service_span_milli_km")
    return &facility->service_span_milli_km;
  if (field == "site_area_milli_m2")
    return &facility->site_area_milli_m2;
  if (field == "response_power_milli_kw")
    return &facility->response_power_milli_kw;
  if (field == "daily_transport_demand_milli_units")
    return &facility->daily_transport_demand_milli_units;
  if (field == "daily_transport_capacity_milli_units")
    return &facility->daily_transport_capacity_milli_units;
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
inline std::int64_t* node_field245(Node245* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "transport_readiness_share_milli_permille")
    return &node->transport_readiness_share_milli_permille;
  if (field == "operations_capacity_milli_units_day")
    return &node->operations_capacity_milli_units_day;
  if (field == "net_resource_transfer_milli_units_day")
    return &node->net_resource_transfer_milli_units_day;
  if (field == "assigned_operators_milli_units")
    return &node->assigned_operators_milli_units;
  if (field == "operator_capacity_milli_units")
    return &node->operator_capacity_milli_units;
  if (field == "transport_stage_milli")
    return &node->transport_stage_milli;
  if (field == "operations_need_milli_units_day")
    return &node->operations_need_milli_units_day;
  if (field == "operator_need_milli_units_day")
    return &node->operator_need_milli_units_day;
  if (field == "temp_min_milli_c")
    return &node->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &node->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* link_field245(
    Link245* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "leg_count_milli")
    return &link->leg_count_milli;
  if (field == "operator_capacity_milli_persons") return &link->operator_capacity_milli_persons;
  if (field == "service_radius_milli_km")
    return &link->service_radius_milli_km;
  if (field == "operations_loss_share_milli_permille")
    return &link->operations_loss_share_milli_permille;
  if (field == "operations_transfer_milli_units_day")
    return &link->operations_transfer_milli_units_day;
  if (field == "operations_capacity_milli_units_day")
    return &link->operations_capacity_milli_units_day;
  if (field == "operations_loss_milli_units_day")
    return &link->operations_loss_milli_units_day;
  return nullptr;
}
// Rebalance authored transport_category exactly: resource outbound
// use takes resource inbound minus resource losses;
// resource losses above resource inbound are trimmed to
// resource inbound with zero resource outbound.
inline void rebalance_transport_category245(Facility245* facility) {
  facility->resource_inbound_milli_units_day = clamp245(
      facility->resource_inbound_milli_units_day, 0,
      kMaxTransportCategoryMilliUnitsDay245);
  facility->resource_losses_milli_units_day = clamp245(
      facility->resource_losses_milli_units_day, 0,
      kMaxTransportCategoryMilliUnitsDay245);
  if (facility->resource_losses_milli_units_day >
      facility->resource_inbound_milli_units_day)
    facility->resource_losses_milli_units_day =
        facility->resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day =
      facility->resource_inbound_milli_units_day -
      facility->resource_losses_milli_units_day;
}
// Clamp the facility_kind-window fields into the
// window, rebalance transport_category, raise daily capacity
// to the authored daily demand and raise link
// service radiuss to a raised facility
// length,
// so a facility heal creates no FacilityKindConflict,
// ResourceImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_facility245(Facility245* facility) {
  const FacilityKindRange245 range =
      facility_kind_range245(facility->kind);
  facility->site_area_milli_m2 = clamp245(
      facility->site_area_milli_m2, range.area_lo,
      range.area_hi);
  facility->response_power_milli_kw = clamp245(
      facility->response_power_milli_kw, range.response_power_lo,
      range.response_power_hi);
  facility->availability_share_milli_permille = clamp245(
      facility->availability_share_milli_permille, range.availability_window_lo,
      range.availability_window_hi);
  facility->service_span_milli_km = clamp245(
      facility->service_span_milli_km, range.length_lo,
      range.length_hi);
  facility->temperature_milli_c = clamp245(
      facility->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_transport_category245(facility);
  if (facility->daily_transport_demand_milli_units >
      facility->daily_transport_capacity_milli_units) {
    facility->daily_transport_capacity_milli_units =
        std::min<std::int64_t>(
            kMaxDailyTransportMilliUnits245,
            facility->daily_transport_demand_milli_units);
    if (facility->daily_transport_demand_milli_units >
        facility->daily_transport_capacity_milli_units)
      facility->daily_transport_demand_milli_units =
          facility->daily_transport_capacity_milli_units;
  }
  for (Link245& link : facility->links)
    if (link.service_radius_milli_km >= 0 &&
        link.service_radius_milli_km <
            facility->service_span_milli_km)
      link.service_radius_milli_km =
          facility->service_span_milli_km;
  // Widen transport_category temperature windows to the
  // settled ambient temperature so a facility heal
  // creates no TemperatureConflict.
  for (Node245& node : facility->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if ((node.kind == NodeKind245::OperationsBank ||
         node.kind == NodeKind245::VehicleBank) &&
        node.transport_category != TransportCategory245::Empty) {
      if (facility->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = facility->temperature_milli_c;
      if (facility->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = facility->temperature_milli_c;
    }
  }
}
// Settle a node net resource transfer / operations_bank / transport_category
// state: clamp domains, net resource transfer sign matches
// the kind, net resource transfer within operations capacity,
// assigned operators only on a operations_bank node and
// never above operations_bank capacity, transport-category definition
// matches the kind, transport_readiness_share settled out
// of backlog and operator_saturation, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// BacklogRisk, OperatorSaturationRisk or
// TemperatureConflict.
inline void settle_node245(
    Node245* node,
    FacilityKind245 facility_kind =
        FacilityKind245::TransportManagementOffice) {
  node->x_milli_m = clamp245(node->x_milli_m,
                            -kMaxCoordinateMilliM245,
                            kMaxCoordinateMilliM245);
  node->y_milli_m = clamp245(node->y_milli_m,
                            -kMaxCoordinateMilliM245,
                            kMaxCoordinateMilliM245);
  node->transport_readiness_share_milli_permille = clamp245(
      node->transport_readiness_share_milli_permille,
      kMinTransportReadinessShareMilliPermille245,
      kMaxTransportReadinessShareMilliPermille245);
  node->operations_capacity_milli_units_day = clamp245(
      node->operations_capacity_milli_units_day, 0,
      kMaxNodeLineCapacityMilliUnitsDay245);
  node->net_resource_transfer_milli_units_day = clamp245(
      node->net_resource_transfer_milli_units_day, -kMaxNetResourceTransferMilliUnitsDay245,
      kMaxNetResourceTransferMilliUnitsDay245);
  node->assigned_operators_milli_units = clamp245(
      node->assigned_operators_milli_units, 0,
      kMaxOccupiedOperatorMilliUnits245);
  node->operator_capacity_milli_units = clamp245(
      node->operator_capacity_milli_units, 0,
      kMaxOccupiedOperatorMilliUnits245);
  if (node->kind == NodeKind245::TransportKiosk &&
      node->net_resource_transfer_milli_units_day < 0)
    node->net_resource_transfer_milli_units_day = 0;
  if (node->kind == NodeKind245::VehicleBank &&
      node->net_resource_transfer_milli_units_day > 0)
    node->net_resource_transfer_milli_units_day = 0;
  if (node->kind != NodeKind245::TransportKiosk &&
      node->kind != NodeKind245::VehicleBank &&
      node->kind != NodeKind245::OperationsBank)
    node->net_resource_transfer_milli_units_day = 0;
  node->net_resource_transfer_milli_units_day = clamp245(
      node->net_resource_transfer_milli_units_day, -node->operations_capacity_milli_units_day,
      node->operations_capacity_milli_units_day);
  if (node->kind != NodeKind245::OperationsBank) {
    node->assigned_operators_milli_units = 0;
    node->operator_capacity_milli_units = 0;
  } else {
    if (node->operator_capacity_milli_units <
        node->assigned_operators_milli_units)
      node->operator_capacity_milli_units =
          node->assigned_operators_milli_units;
    if (node->net_resource_transfer_milli_units_day != 0 &&
        node->operator_capacity_milli_units == 0)
      node->operator_capacity_milli_units =
          node->net_resource_transfer_milli_units_day > 0
              ? node->net_resource_transfer_milli_units_day
              : -node->net_resource_transfer_milli_units_day;
  }
  node->transport_stage_milli = clamp245(
      node->transport_stage_milli, 0, kMaxHandlingStageMilli245);
  node->operations_need_milli_units_day = clamp245(
      node->operations_need_milli_units_day, 0,
      kMaxOperationsNeedMilliUnitsDay245);
  node->operator_need_milli_units_day = clamp245(
      node->operator_need_milli_units_day, 0,
      kMaxOperatorNeedMilliUnitsDay245);
  node->temp_min_milli_c = clamp245(
      node->temp_min_milli_c, kMinTemperatureMilliC245,
      kMaxTemperatureMilliC245);
  node->temp_max_milli_c = clamp245(
      node->temp_max_milli_c, kMinTemperatureMilliC245,
      kMaxTemperatureMilliC245);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind245::OperationsBank ||
      node->kind == NodeKind245::VehicleBank) {
    if (node->transport_category == TransportCategory245::Empty)
      node->transport_category = TransportCategory245::PassengerTransportCategory;
    if (node->transport_stage_milli < 1000)
      node->transport_stage_milli = 3000;
    if (node->operations_need_milli_units_day <= 0)
      node->operations_need_milli_units_day = 5000;
    if (node->operator_need_milli_units_day <= 0)
      node->operator_need_milli_units_day = 8000;
    const std::int64_t backlog_floor =
        node->operations_need_milli_units_day *
        kBacklogPerOperationsNeed245;
    if (node->transport_readiness_share_milli_permille < backlog_floor)
      node->transport_readiness_share_milli_permille = backlog_floor;
    if (node->kind == NodeKind245::OperationsBank &&
        node->transport_category != TransportCategory245::FreightTransportCategory &&
        facility_kind != FacilityKind245::HighwayMaintenanceStation &&
        node->operator_capacity_milli_units > 0 &&
        node->assigned_operators_milli_units * 1000 >
            kOperatorSaturationOccupancyPermille245 *
                node->operator_capacity_milli_units)
      node->assigned_operators_milli_units =
          kOperatorSaturationOccupancyPermille245 *
              node->operator_capacity_milli_units / 1000;
  } else {
    node->transport_category = TransportCategory245::Empty;
    node->transport_stage_milli = 0;
    node->operations_need_milli_units_day = 0;
    node->operator_need_milli_units_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// dispatch_gate), excluding the given id; "" when none.
inline std::string anchor_node245(const Facility245& facility,
                                  const std::string& exclude) {
  for (const Node245* node : distinct_nodes245(facility))
    if (node->id != exclude &&
        node->kind != NodeKind245::DispatchGate)
      return node->id;
  return "";
}
inline std::string unique_link_id245(
    const Facility245& facility, const std::string& base) {
  if (facility.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id245(
    const Facility245& facility, const std::string& base) {
  if (facility.find_node(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_node(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / channel_class / facility_kind contradictions
// and settle operations_loss on operations transfer times operations_loss
// share, so a
// link heal creates no TopologyConflict,
// OperationsLossConflict or CapacityExceeded.
inline void settle_link245(Facility245* facility, Link245* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node245(*facility, link->from_node);
    if (target.empty()) {
      for (const Node245* node : distinct_nodes245(*facility))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id245(*facility, "heal_gate");
      facility->nodes.push_back(make_node245(
          target, "Heal dispatch_gate", NodeKind245::DispatchGate, 0, 0,
          facility->service_span_milli_km, 1000000, 0));
    } else {
      Node245* node = mutable_node245(facility, target);
      if (node != nullptr && node->kind == NodeKind245::DispatchGate &&
          node_degree245(*facility, target) >= 1) {
        node->kind = NodeKind245::TransportOffice;
        settle_node245(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind245::OperationsReviewRoute &&
      facility->kind != FacilityKind245::TransportManagementOffice &&
      facility->kind != FacilityKind245::PassengerStationManagement &&
      facility->kind != FacilityKind245::BusOperationsStation &&
      facility->kind != FacilityKind245::TaxiRideshareSupervisionStation)
    link->kind = LinkKind245::TransportConnector;
  if (link->channel_class == ChannelClass245::EmergencyTransportDispatch &&
      facility->kind != FacilityKind245::HighwayMaintenanceStation &&
      facility->kind != FacilityKind245::PassengerStationManagement &&
      facility->kind != FacilityKind245::BusOperationsStation)
    link->channel_class = ChannelClass245::DispatchVehicle;
  if (facility->kind == FacilityKind245::HighwayMaintenanceStation &&
      link->channel_class != ChannelClass245::EmergencyTransportDispatch)
    link->channel_class = ChannelClass245::EmergencyTransportDispatch;
  link->length_milli_km =
      clamp245(link->length_milli_km, 1, kMaxLengthMilliKm245);
  link->leg_count_milli = clamp245(
      (link->leg_count_milli + 500) / 1000 * 1000,
      kMinLegCountMilli245, kMaxLegCountMilli245);
  link->operator_capacity_milli_persons = clamp245(
      link->operator_capacity_milli_persons,
      kMinOperatorCapacityMilliPersons245,
      kMaxOperatorCapacityMilliPersons245);
  link->service_radius_milli_km = clamp245(
      link->service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm245);
  std::int64_t rating_cap = kMaxServiceRadiusMilliDm245;
  if (facility->kind == FacilityKind245::FreightSupervisionStation)
    rating_cap = kMaxFreightSupervisionStationServiceRadiusMilliDm245;
  if (facility->kind == FacilityKind245::CommunityTransportStation)
    rating_cap = kMaxCommunityTransportStationServiceRadiusMilliDm245;
  if (link->service_radius_milli_km > rating_cap)
    link->service_radius_milli_km = rating_cap;
  if (link->service_radius_milli_km <
          facility->service_span_milli_km &&
      facility->service_span_milli_km <= rating_cap &&
      facility->service_span_milli_km >=
          kMinServiceSpanMilliKm245)
    link->service_radius_milli_km =
        facility->service_span_milli_km;
  link->operations_loss_share_milli_permille = clamp245(
      link->operations_loss_share_milli_permille, 0,
      kMaxOperationsLossShareMilliPermille245);
  if (facility->kind == FacilityKind245::HighwayMaintenanceStation &&
      link->operations_loss_share_milli_permille >
          kMaxHighwayMaintenanceStationOperationsLossShareMilliPermille245)
    link->operations_loss_share_milli_permille =
        kMaxHighwayMaintenanceStationOperationsLossShareMilliPermille245;
  link->operations_transfer_milli_units_day =
      clamp245(link->operations_transfer_milli_units_day, 0, kMaxLinkTransferMilliUnitsDay245);
  link->operations_capacity_milli_units_day =
      clamp245(link->operations_capacity_milli_units_day, 0, kMaxLinkTransferMilliUnitsDay245);
  if (link->operations_transfer_milli_units_day > link->operations_capacity_milli_units_day)
    link->operations_capacity_milli_units_day = link->operations_transfer_milli_units_day;
  const Node245* from = facility->find_node(link->from_node);
  const Node245* to = facility->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind245::TransportStationRoad &&
        from->kind != NodeKind245::OperationsReviewBench &&
        to->kind != NodeKind245::OperationsReviewBench)
      link->kind = LinkKind245::TransportConnector;
    if (link->kind == LinkKind245::BackupOperationsRoute &&
        from->kind != NodeKind245::VehicleArchiveYard &&
        from->kind != NodeKind245::LicensingServiceLane &&
        to->kind != NodeKind245::VehicleArchiveYard &&
        to->kind != NodeKind245::LicensingServiceLane)
      link->kind = LinkKind245::TransportConnector;
  }
  link->operations_loss_milli_units_day = clamp245(expected_operations_loss245(*link), 0,
                                 kMaxOperationsLossMilliUnitsDay245);
}
// Placeholder connector link between two nodes, authored
// clean for the facility kind (kind, channel_class,
// service radius at service span,
// operations_loss settled, transfer
// under capacity, signature new in the facility).
inline Link245 placeholder_connector_link245(
    const Facility245& facility, const std::string& from,
    const std::string& to) {
  ChannelClass245 channel_class = ChannelClass245::DispatchVehicle;
  std::int64_t circuits = 2000;
  if (facility.kind == FacilityKind245::HighwayMaintenanceStation)
    channel_class = ChannelClass245::EmergencyTransportDispatch;
  if (facility.kind == FacilityKind245::FreightSupervisionStation) {
    channel_class = ChannelClass245::OperationsAccess;
    circuits = 1000;
  }
  if (facility.kind == FacilityKind245::CommunityTransportStation) {
    channel_class = ChannelClass245::TransportTelemetry;
    circuits = 1000;
  }
  const std::int64_t rating = clamp245(
      facility.service_span_milli_km,
      kMinServiceSpanMilliKm245,
      kMaxServiceRadiusMilliDm245);
  const std::int64_t share =
      facility.kind == FacilityKind245::HighwayMaintenanceStation ? 10000 : 20000;
  Link245 link = make_link245(
      unique_link_id245(facility, "heal_tie"), "Heal connector",
      LinkKind245::TransportConnector, channel_class, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link245* existing : distinct_links245(facility))
    signatures.insert(link_signature245(*existing));
  while (signatures.find(link_signature245(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-dispatch_gate node per component where one
// exists), in node-table transport-category.
inline std::vector<std::string> component_anchors245(
    const Facility245& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node245* node : distinct_nodes245(facility))
    node_ids.insert(node->id);
  for (const Link245* link :
       distinct_links245(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> valid;
  for (const Node245* node : distinct_nodes245(facility)) {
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
      const Node245* workload_node = facility.find_node(member);
      if (workload_node != nullptr &&
          workload_node->kind != NodeKind245::DispatchGate) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first245(State245* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err245("NullTarget", "heal_first");
  const std::vector<Diagnostic245> diagnostics =
      diagnostics245(*state);
  if (diagnostics.empty())
    return detail::err245("NoDiagnostic", "heal_first");
  const Diagnostic245 first = diagnostics.front();
  State245 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind245::CapacityExceeded: {
      if (first.entity == "facilities") {
        candidate.capacity = std::min<std::size_t>(
            kMaxFacilitys245, candidate.facilities.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Facility245& facility = candidate.facilities[first.index];
        Link245& link =
            facility.links[first.sub_index];
        const std::int64_t was =
            link.operations_capacity_milli_units_day;
        detail::settle_link245(&facility, &link);
        action = "raised placeholder "
                 "operations_capacity_milli_units_day to " +
                 std::to_string(
                     link.operations_capacity_milli_units_day) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Facility245& facility = candidate.facilities[first.index];
        Node245& node = facility.nodes[first.sub_index];
        const std::int64_t was_net_transfer =
            node.net_resource_transfer_milli_units_day;
        const std::int64_t was_stored =
            node.assigned_operators_milli_units;
        detail::settle_node245(&node);
        action = "settled placeholder net_resource_transfer_milli_units_day " +
                 std::to_string(node.net_resource_transfer_milli_units_day) +
                 " and assigned_operators_milli_units " +
                 std::to_string(node.assigned_operators_milli_units) +
                 " within authored capacity for node " +
                 node.id + " in " + facility.id + " (was net resource transfer " +
                 std::to_string(was_net_transfer) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_facility =
            std::min<std::size_t>(
                kMaxNodesPerFacility245,
                candidate.facilities[first.index].nodes.size());
        action = "raised authored max_nodes_per_facility to " +
                 std::to_string(
                     candidate.max_nodes_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_facility =
            std::min<std::size_t>(
                kMaxLinksPerFacility245,
                candidate.facilities[first.index]
                    .links.size());
        action = "raised authored max_links_per_facility "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length245(candidate.facilities[first.index]);
        candidate.max_total_length_per_facility =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_facility to " +
            std::to_string(
                candidate.max_total_length_per_facility) +
            " (disclosed placeholder)";
      } else {
        Facility245& facility = candidate.facilities[first.index];
        const std::int64_t was =
            facility.daily_transport_capacity_milli_units;
        detail::settle_facility245(&facility);
        action = "raised placeholder "
                 "daily_transport_capacity_milli_units to " +
                 std::to_string(
                     facility.daily_transport_capacity_milli_units) +
                 " for " + facility.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind245::DuplicateFacilityId: {
      action = "dropped duplicate facility row " + first.subject +
               " (disclosed placeholder)";
      candidate.facilities.erase(
          candidate.facilities.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind245::EmptyFacilityName: {
      Facility245& facility = candidate.facilities[first.index];
      facility.name = "Unnamed facility";
      action = "authored placeholder facility name for " +
               facility.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind245::ParameterOutOfRange: {
      Facility245& facility = candidate.facilities[first.index];
      if (first.entity == "facility") {
        for (const detail::ParamDomain245& domain :
             detail::facility_domains245(facility)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::facility_field245(&facility, domain.field);
          const std::int64_t placeholder = detail::clamp245(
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
        detail::settle_facility245(&facility);
      } else if (first.entity == "node") {
        Node245& node = facility.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain245& domain :
             detail::node_domains245(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field245(&node, domain.field);
          const std::int64_t placeholder = detail::clamp245(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node245(&node);
      } else {
        Link245& link =
            facility.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain245& domain :
             detail::link_domains245(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field245(&link, domain.field);
          const std::int64_t placeholder = detail::clamp245(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) +
                   " for link " + link.id + " in " +
                   facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", operations_loss settled, disclosed "
                   "placeholder)";
          *target = placeholder;
        }
        detail::settle_link245(&facility, &link);
      }
      break;
    }
    case DiagnosticKind245::FacilityKindConflict: {
      Facility245& facility = candidate.facilities[first.index];
      const FacilityKindRange245 range =
          facility_kind_range245(facility.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp245(*target, lo, hi);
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
      fix("response_power_milli_kw",
          &facility.response_power_milli_kw, range.response_power_lo,
          range.response_power_hi);
      fix("availability_share_milli_permille",
          &facility.availability_share_milli_permille, range.availability_window_lo,
          range.availability_window_hi);
      fix("service_span_milli_km",
          &facility.service_span_milli_km, range.length_lo,
          range.length_hi);
      fix("temperature_milli_c", &facility.temperature_milli_c,
          range.temperature_lo, range.temperature_hi);
      detail::settle_facility245(&facility);
      action = "authored placeholder " + fixes + " for " +
               facility.id + " facility_kind " +
               facility_kind_name245(facility.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind245::DuplicateNodeId: {
      Facility245& facility = candidate.facilities[first.index];
      action = "dropped duplicate node row " +
               facility.nodes[first.sub_index].id + " in " +
               facility.id + " (disclosed placeholder)";
      facility.nodes.erase(facility.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind245::DuplicateLink: {
      Facility245& facility = candidate.facilities[first.index];
      Link245& link = facility.links[first.sub_index];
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
        // facility, operations_loss settled.
        std::set<std::string> signatures;
        for (std::size_t s = 0; s < facility.links.size();
             ++s)
          if (s != first.sub_index)
            signatures.insert(detail::link_signature245(
                facility.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm245; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link245 probe = link;
          if (up <= kMaxLengthMilliKm245) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature245(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature245(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link245(&facility, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", operations_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind245::TopologyConflict:
    case DiagnosticKind245::OperationsLossConflict: {
      Facility245& facility = candidate.facilities[first.index];
      if (first.entity == "node") {
        Node245& node = facility.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind245 was = node.kind;
          node.kind = was == NodeKind245::DispatchGate
                          ? NodeKind245::TransportOffice
                          : NodeKind245::DispatchGate;
          detail::settle_node245(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name245(node.kind)) +
                   " for node " + node.id + " in " + facility.id +
                   " (was " + node_kind_name245(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_transfer =
              node.net_resource_transfer_milli_units_day;
          detail::settle_node245(&node);
          action = "settled placeholder net-transport_office/operations_bank/transport_category "
                   "for node " +
                   node.id + " in " + facility.id +
                   " (net_resource_transfer_milli_units_day " +
                   std::to_string(node.net_resource_transfer_milli_units_day) +
                   " was " + std::to_string(was_net_transfer) +
                   ", assigned_operators_milli_units " +
                   std::to_string(
                       node.assigned_operators_milli_units) +
                   ", operator_capacity_milli_units " +
                   std::to_string(
                       node.operator_capacity_milli_units) +
                   ", disclosed placeholder)";
        }
      } else {
        Link245& link =
            facility.links[first.sub_index];
        detail::settle_link245(&facility, &link);
        action = "authored placeholder kind/channel_class/"
                 "rating/loss-share/circuit/loss billing "
                 "for link " +
                 link.id + " in " + facility.id + " (kind " +
                 link_kind_name245(link.kind) +
                 ", channel_class " +
                 channel_class_name245(link.channel_class) +
                 ", operations_loss_milli_units_day " +
                 std::to_string(link.operations_loss_milli_units_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind245::ResourceImbalance: {
      Facility245& facility = candidate.facilities[first.index];
      const std::int64_t was_consumption =
          facility.resource_outbound_milli_units_day;
      detail::rebalance_transport_category245(&facility);
      action = "rebalanced placeholder "
               "resource_outbound_milli_units_day to " +
               std::to_string(facility.resource_outbound_milli_units_day) +
               " for " + facility.id + " (was " +
               std::to_string(was_consumption) +
               ", resource inbound equals resource outbound plus resource losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind245::DanglingNode: {
      Facility245& facility = candidate.facilities[first.index];
      Link245& link = facility.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&facility](std::string* meter,
                                      const std::string& other) {
        if (facility.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node245(facility, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // dispatch_gate (degree one once attached).
          facility.nodes.push_back(make_node245(
              *meter, *meter, NodeKind245::DispatchGate, 0, 0,
              facility.service_span_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link245(&facility, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + facility.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind245::IsolatedNode: {
      Facility245& facility = candidate.facilities[first.index];
      Node245& node = facility.nodes[first.sub_index];
      std::string target =
          detail::anchor_node245(facility, node.id);
      if (target.empty()) {
        for (const Node245* other : distinct_nodes245(facility))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id245(facility,
                                           "heal_gate");
        facility.nodes.push_back(make_node245(
            target, "Heal dispatch_gate", NodeKind245::DispatchGate, 0,
            0, facility.service_span_milli_km, 1000000, 0));
      }
      const Link245 tie =
          detail::placeholder_connector_link245(facility, node.id,
                                           target);
      facility.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind245::TransportOffice) {
        node.kind = NodeKind245::DispatchGate;
        detail::settle_node245(&node);
        rekind = ", node rekinded transport_office to dispatch_gate";
      }
      Node245* target_node =
          detail::mutable_node245(&facility, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind245::DispatchGate &&
          node_degree245(facility, target) > 1) {
        target_node->kind = NodeKind245::TransportOffice;
        detail::settle_node245(target_node);
        rekind += ", target rekinded dispatch_gate to transport_office";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind245::DisconnectedComponent: {
      Facility245& facility = candidate.facilities[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors245(facility);
      const Link245 tie =
          detail::placeholder_connector_link245(facility, anchors[0],
                                           anchors[1]);
      facility.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node245* anchor =
            detail::mutable_node245(&facility, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind245::DispatchGate &&
            node_degree245(facility, anchors[a]) > 1) {
          anchor->kind = NodeKind245::TransportOffice;
          detail::settle_node245(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded dispatch_gate to transport_office";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind245::BacklogRisk:
    case DiagnosticKind245::OperatorSaturationRisk:
    case DiagnosticKind245::TemperatureConflict: {
      Facility245& facility = candidate.facilities[first.index];
      Node245& node = facility.nodes[first.sub_index];
      const std::int64_t was_transport_readiness_share =
          node.transport_readiness_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node245(&node, facility.kind);
      if (node.kind == NodeKind245::OperationsBank &&
          node.transport_category != TransportCategory245::Empty) {
        if (facility.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = facility.temperature_milli_c;
        if (facility.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = facility.temperature_milli_c;
      }
      action =
          std::string("settled placeholder transport_category "
                      "definition for node ") +
          node.id + " in " + facility.id +
          " (transport_readiness_share_milli_permille " +
          std::to_string(
              node.transport_readiness_share_milli_permille) +
          " was " + std::to_string(was_transport_readiness_share) +
          ", temp window " +
          std::to_string(node.temp_min_milli_c) + ".." +
          std::to_string(node.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state245(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count245(candidate) >= diagnostics.size())
    return detail::err245(
        "HealNotReducing",
        std::string(diagnostic_kind_name245(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name245(first.kind)) +
              ": " + action;
  return "";
}

inline std::string refuse_runtime_transport_operations_scheduling245() {
  return detail::err245(
      "RuntimeTransportOperationsSchedulingRefused",
      "authored_only=true:runtime_transport_operations_scheduling=NOT_DONE");
}
inline std::string refuse_runtime_transport_management_simulation245() {
  return detail::err245(
      "RuntimeTransportManagementSimulationRefused",
      "authored_only=true:runtime_transport_management_simulation=NOT_DONE");
}
inline std::string refuse_persistence245() {
  return detail::err245("PersistenceRefused",
                        "serialize245=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string refuse_real_window245() {
  return detail::err245("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe245(const State245& state) {
  const Summary245 summary = summary245(state);
  return "TransportOperations245 facilities=" +
         std::to_string(summary.facility_count) + " distinct=" +
         std::to_string(summary.distinct_facility_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_transport_demand_milli_units=" +
         std::to_string(
             summary.total_daily_transport_demand_milli_units) +
         " mean_daily_transport_demand_milli_units=" +
         std::to_string(
             summary.mean_daily_transport_demand_milli_units) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " operations_banks=" +
         std::to_string(summary.operations_bank_count) +
         " mean_transport_stage_milli=" +
         std::to_string(summary.mean_transport_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_transport_operations_scheduling=NOT_DONE "
         "runtime_transport_management_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe245 {
  bool drawn = false;
  std::string title;
  std::vector<FacilityRow245> facility_rows;
  std::vector<LinkRow245> link_rows;
  std::vector<NodeRow245> node_rows;
  std::vector<Diagnostic245> diagnostics;
  Summary245 summary;
  std::size_t facility_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_transport_demand_milli_units = 0;
  std::int64_t mean_daily_transport_demand_milli_units = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t vehicle_bank_count = 0;
  std::int64_t mean_transport_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult245 {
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
inline void apply_edit245(State245* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text245(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_facility_id245(
    const State245& state, const std::string& base) {
  if (state.find_facility(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_facility(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note245(
    const FacilityEvaluation245& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateFacilityId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult245 render_section245(
    State245* state, Probe245* probe = nullptr) {
  SectionResult245 result;
  Probe245 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe245();
  if (state == nullptr) {
    result.error = detail::err245("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Transport-operations/transport-management facilities (245)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Transport-operations/transport-management facilities (245)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "enwindow157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174/rail175/airport176/basestation177/waterworks178/firerescue179/hospital180/school181/police182/tourism183/retail185/food186/hotel187/office188/residential189/factory190/powerplant191/recycling192/park193/cemetery194/worship195/theatre196/library197/museum198/zoo199/amusement200/cinema201/fitness202/beauty203/pet204/autorepair205/fuelstation206/parking207/transit209/taxi210/courier211/bank212/civic213/court214/prison216/insurance217/telecom218/media219/datacenter220/ecommerce221/freight222/coldchain223/customs224/quality225/meteorology226/seismic227/hydrology228/forestry229/ocean230/miningadmin231/ecoadmin232/emergency233/safety234/market235/traffic236/urban237/health238/education_admin239/civil_affairs240/human_resources241/medical_insurance242/housing_construction243/natural_resources_planning244; authored_only, "
      "runtime transport-operations scheduling NOT_DONE, "
      "runtime transport-management simulation NOT_DONE, real "
      "window/click/GPU NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##245"))
    detail::apply_edit245(
        state, load_demo245(state),
        "loaded authored demo (11 facility rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or processed)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##245"))
    detail::apply_edit245(state, clear245(state),
                          "cleared to no facility "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##245")) {
    std::string healed;
    const std::string error = heal_first245(state, &healed);
    detail::apply_edit245(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Transport Station Facility##245")) {
    const std::string id =
        detail::unique_facility_id245(*state, "transport_management_office");
    Facility245 facility = make_facility245(
        id, id, FacilityKind245::TransportManagementOffice, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    facility.nodes.push_back(make_node245(
        "transport_kiosk_node", "TransportKiosk", NodeKind245::TransportKiosk,
        -12000000, 0, 10000, 5000000, 4000000));
    facility.nodes.push_back(make_node245(
        "licensing_service_lane_node", "LicensingServiceLane", NodeKind245::LicensingServiceLane,
        0, 0, 10000, 6000000, 0));
    facility.nodes.push_back(make_node245(
        "vehicle_bank", "VehicleBank", NodeKind245::VehicleBank, 10000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node245(
        "operations_bank_node", "OperationsBank", NodeKind245::OperationsBank, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    facility.links.push_back(make_link245(
        "inbound_resource", "Inbound resource route", LinkKind245::TransportDispatchRoute,
        ChannelClass245::DispatchVehicle, "transport_kiosk_node", "licensing_service_lane_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link245(
        "vehicle_bank_feed", "VehicleBank feed", LinkKind245::OperationsReviewRoute,
        ChannelClass245::DispatchVehicle, "licensing_service_lane_node", "vehicle_bank", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link245(
        "operations_bank_tie", "OperationsBank connector", LinkKind245::TransportConnector,
        ChannelClass245::FreightContainer, "licensing_service_lane_node", "operations_bank_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit245(
        state, add_facility245(state, facility),
        "added transport_management_office facility " + id +
            " (transport_kiosk/licensing_service_lane/vehicle_bank/operations_bank nodes, "
            "transport_dispatch_route/operations_review_route/transport_connector links)");
  }

  const std::vector<FacilityRow245> facility_rows =
      facility_rows245(*state);
  const std::vector<LinkRow245> link_rows =
      link_rows245(*state);
  const std::vector<NodeRow245> node_rows =
      node_rows245(*state);
  const std::vector<Diagnostic245> diagnostics =
      diagnostics245(*state);
  const Summary245 summary = summary245(*state);
  probe->facility_rows = facility_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->facility_count = summary.facility_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_transport_demand_milli_units =
      summary.total_daily_transport_demand_milli_units;
  probe->mean_daily_transport_demand_milli_units =
      summary.mean_daily_transport_demand_milli_units;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->vehicle_bank_count = summary.vehicle_bank_count;
  probe->mean_transport_stage_milli =
      summary.mean_transport_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu facility definitions (%zu distinct, known "
      "total daily transport demand %lld milli units, mean "
      "daily transport demand %lld, total site area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu transfer-bank nodes, mea transport stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu facility, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.facility_count, summary.distinct_facility_count,
      static_cast<long long>(
          summary.total_daily_transport_demand_milli_units),
      static_cast<long long>(
          summary.mean_daily_transport_demand_milli_units),
      static_cast<long long>(summary.total_site_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_facility_count, summary.node_count,
      summary.operations_bank_count,
      static_cast<long long>(
          summary.mean_transport_stage_milli),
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
            "##transport_operations245_connectivity", ImVec2(0.0f, canvas_h),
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
                    IM_COL32(215, 220, 242, 255),
                    "facility (kind, site area, "
                    "response power)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 220, 242, 255),
                    "connectivity permille (marker: demand "
                    "ratio)");
      const ImU32 facility_kind_colors[8] = {
          IM_COL32(242, 150, 60, 255),  IM_COL32(242, 192, 80, 255),
          IM_COL32(120, 200, 120, 255), IM_COL32(90, 192, 170, 255),
          IM_COL32(70, 170, 90, 255),   IM_COL32(170, 120, 220, 255),
          IM_COL32(80, 150, 242, 255),  IM_COL32(220, 220, 150, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility245& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation245 evaluation =
            evaluate_facility245(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, response_power %lld)",
            facility.id.c_str(),
            facility_kind_name245(facility.kind),
            static_cast<long long>(
                facility.site_area_milli_m2),
            static_cast<long long>(
                facility.response_power_milli_kw));
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 220, 242, 255), label);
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
                        IM_COL32(250, 212, 90, 255), 2.0f);
        }
        draw->AddRect(bar_min, bar_max, IM_COL32(20, 22, 28, 255),
                      0.0f, 0, 1.0f);
        std::string note_text;
        if (duplicate || evaluation.withheld) {
          note_text =
              detail::withheld_note245(evaluation, duplicate);
        } else {
          note_text =
              std::to_string(evaluation.connectivity_permille) +
              " permille, demand ratio " +
              std::to_string(evaluation.demand_ratio_permille) +
              ", quality " +
              std::to_string(evaluation.quality_permille) + ", " +
              std::to_string(evaluation.link_count) +
              " links, " +
              std::to_string(evaluation.component_count) +
              " component, " +
              std::to_string(evaluation.operations_bank_count) +
              " transfer-bank nodes, mea transport stage " +
              std::to_string(
                  evaluation.mean_transport_stage_milli);
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s", note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 220, 242, 255), note);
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
            "##transport_operations245_links", ImVec2(0.0f, canvas_h), true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float node_x = origin.x + label_w;
      const float node_w = std::max(
          80.0f,
          ImGui::GetContentRegionAvail().x - label_w - 500.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 220, 242, 255),
                    "facility (nodes, links, components)");
      draw->AddText(ImVec2(node_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 220, 242, 255),
                    "link blocks by kind, width = length");
      const ImU32 kind_colors[6] = {
          IM_COL32(242, 150, 60, 255),  IM_COL32(242, 212, 90, 255),
          IM_COL32(90, 192, 242, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility245& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation245 evaluation =
            evaluate_facility245(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu nodes, %zu links, %zu components)",
            facility.id.c_str(), evaluation.node_count,
            evaluation.link_count, evaluation.component_count);
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 220, 242, 255), label);
        const ImVec2 node_min(node_x, y + 4.0f);
        const ImVec2 node_max(node_x + node_w, y + strip_h - 6.0f);
        draw->AddRectFilled(node_min, node_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld &&
            evaluation.total_length_milli_km > 0) {
          float cursor = node_x;
          for (const Link245* link :
               distinct_links245(facility)) {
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
              detail::withheld_note245(evaluation, duplicate);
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
                      IM_COL32(215, 220, 242, 255), note);
        ++result.link_strips_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Link strips: authored links only "
        "(transport_dispatch_route orange, operations_review_route yellow, "
        "transport_connector blue, transport_station_road grey, "
        "backup_operations_route purple, licensing_service_route red); "
        "withheld facilities are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic245& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!facility_rows.empty() &&
      ImGui::BeginTable("##transport_operations245_facilities_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Facility",
                            ImGuiTableColumnFlags_WidthFixed,
                            192.0f);
    ImGui::TableSetupColumn("Kind",
                            ImGuiTableColumnFlags_WidthFixed,
                            130.0f);
    ImGui::TableSetupColumn("Area / response power",
                            ImGuiTableColumnFlags_WidthFixed,
                            242.0f);
    ImGui::TableSetupColumn("Daily transport demand",
                            ImGuiTableColumnFlags_WidthFixed,
                            220.0f);
    ImGui::TableSetupColumn("Connectivity",
                            ImGuiTableColumnFlags_WidthFixed,
                            192.0f);
    ImGui::TableSetupColumn("Nodes / links",
                            ImGuiTableColumnFlags_WidthFixed,
                            150.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const FacilityRow245& row : facility_rows) {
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
                      row.response_power_milli_kw));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli units",
          static_cast<long long>(
              row.daily_transport_demand_milli_units));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text245(row.status);
      ++result.facility_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##transport_operations245_links_table", 7,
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
    ImGui::TableSetupColumn("Transport-category / resource transfer",
                            ImGuiTableColumnFlags_WidthFixed,
                            242.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LinkRow245& row : link_rows) {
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
          static_cast<long long>(row.operations_transfer_milli_units_day));
      ImGui::TableSetColumnIndex(6);
      detail::status_text245(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Transport-bank table: authored transport-category definitions
  // (transport_category, transport stage, transport-operations readiness share, backlog /
  // operator need, temperature window) per transport_category
  // node; empty nodes are in the node rows.
  {
    std::size_t transport_category_rows = 0;
    for (const NodeRow245& row : node_rows)
      if (row.kind == "operations_bank") ++transport_category_rows;
    if (transport_category_rows > 0 &&
        ImGui::BeginTable("##transport_operations245_operations_banks_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Facility",
                              ImGuiTableColumnFlags_WidthFixed,
                              192.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("TransportCategory",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / transport-operations readiness share",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Transport-category / operator need",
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
      for (const NodeRow245& row : node_rows) {
        if (row.kind != "operations_bank") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.facility_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.transport_category.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.transport_stage_milli),
            static_cast<long long>(
                row.transport_readiness_share_milli_permille));
        ImGui::TableSetColumnIndex(4);
        ImGui::Text(
            "%lld milli units/day, %lld milli h/day",
            static_cast<long long>(
                row.operations_need_milli_units_day),
            static_cast<long long>(
                row.operator_need_milli_units_day));
        ImGui::TableSetColumnIndex(5);
        ImGui::Text(
            "%lld..%lld milli C",
            static_cast<long long>(row.temp_min_milli_c),
            static_cast<long long>(row.temp_max_milli_c));
        ImGui::TableSetColumnIndex(6);
        ImGui::TextUnformatted(row.kind.c_str());
        ImGui::TableSetColumnIndex(7);
        detail::status_text245(row.status);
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
  probe->footer = describe245(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::transport_operations245
