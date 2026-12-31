#pragma once

// Shuttleforge editor, 230th cut B group
// (2026-12-31): editor ocean / fishery-administration
// data layer (ocean/fishery-administration facility network definitions, node table with
// authored sea-category definitions, ocean/fishery-administration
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
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section and the firerescue179 fire/rescue section and the hospital180 hospital section and the school181 school section and the police182 police section and the tourism183 tourism section, the retail185 retail section, the food186 food section and the hotel187 hotel section, the office188 office section and the residential189 residential section and the factory190 factory section and the powerplant191 powerplant section and the recycling192 recycling section and the park193 park section, the cemetery194 cemetery section, the worship195 worship section and the theatre196 theatre section and the library197 library section and the museum198 museum section, the zoo199 zoo section and the amusement200 amusement section and the cinema201 cinema section and the fitness202 fitness section and the beauty203 beauty section and the pet204 pet section and the autorepair205 auto-repair section and the fuelstation206 section and the parking207 section and the transit209 section, the taxi210 section, the courier211 section, the bank212 section, the civic213 section and the court214 section, the prison216 section, the insurance217 section and the telecom218 section and the media219 section and the datacenter220 section and the ecommerce221 section and the freight222 section and the coldchain223 section and the customs224 section and the quality225 section, the meteorology226 section and the seismic227 section and the hydrology228 section and the forestry229 section), not a new panel: ocean/fishery-administration facilities
// carry what the ecology / agriculture
// / fisheries / mining / logistics / customs
// sections author, so the ocean/fishery-administration facility definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never an ocean/fishery-administration facility; no node table, no sea-category
// definition, no ocean/fishery-administration link and no
// resource balance exists in the editor):
//   - facility definitions: id / name / kind
//     (ocean_center, sea_surveillance_station, island_station,
//     fishing_port_supervision_station, ocean_observation_station, search_rescue_coordination_station,
//     marine_reserve_station or fishery_administration_station) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- service span in
//     milli km [100, 1000000], site area
//     in milli m2 [1, 400000000000],
//     patrol power in milli kW [0, 300000],
//     daily patrol demand and authored daily patrol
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
//     states a legal site-area / patrol_power
//     / availability-share / service-span /
//     temperature window, see
//     facility_kind_range230: a fishing_port_supervision_station
//     authors service span at least 10000 milli km
//     (10 km) and patrol power at least
//     30000 milli kW, a island_station service span at
//     most 35000 milli km (35 km island_station
//     window) and at least ten percent availability
//     share, a fishery_administration_station ambient at most
//     5 deg C (cold-water window), a ocean_center service span at
//     least 110000 milli km (110 km)), else
//     FacilityKindConflict. Authored resource must
//     conserve exactly: resource inbound equals
//     resource outbound plus resource losses, else
//     ResourceImbalance; authored daily patrol
//     demand over the authored daily patrol
//     capacity is CapacityExceeded;
//   - a node table per facility: node id, name,
//     kind (duty_office / harbour_gate / command_bench /
//     reserve_staging_yard / sealed_gear_lane / supply_kiosk /
//     patrol_bank / sea_bank), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], patrol_readiness_share
//     in milli permille [100, 1000000], scheduling
//     capacity in milli units/day [0, 1000000000],
//     signed net resource transfer in milli units/day
//     [-1000000000, 1000000000] (positive =
//     supply_kiosk supply or sea_bank release,
//     negative = patrol_bank draw or sea_bank
//     filling), assigned officer and officer capacity
//     in milli units [0, 1000000000000], and an
//     authored sea-category definition: sea_category (empty /
//     sea_patrol / rescue_response / habitat_restoration / aquaculture_tending / fishery_enforcement
//     / fishing_harvest / sea_product), patrol stage in
//     milli stages [0, 5000] (1000 booked, 2000
//     scheduled, 3000 ready, 4000 loaded, 5000
//     complete), scheduling need in milli
//     units/day [0, 20000], officer need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a sea_bank or
//     patrol_bank authors a non-empty ocean category (with stage at least 1000
//     and positive scheduling / officer need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. A sea_category
//     node whose patrol_readiness_share is below twenty
//     milli permille per milli units/day of sea-category
//     need is CongestionRisk; assigned officers above
//     900 permille of officer capacity
//     (rescue_response sea_category and marine_reserve_station facilities
//     exempt) is OfficerSaturationRisk; an inverted temperature
//     window, or facility ambient temperature
//     outside the sea-category window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; an harbour_gate with degree
//     above one or a duty_office with degree below
//     two is TopologyConflict. Net resource transfer must
//     agree with the node kind (a supply_kiosk
//     never authors negative net resource transfer, a
//     patrol_bank never positive, duty_office /
//     harbour_gate / command_bench / reserve_staging_yard /
//     sealed_gear_lane author exactly zero, a
//     sea_bank may fill or release), else
//     TopologyConflict; net resource transfer beyond the
//     authored scheduling capacity is
//     CapacityExceeded. Only a sea_bank may
//     author assigned officers or officer capacity,
//     assigned officers over officer capacity is
//     CapacityExceeded, and a sea_bank transferring
//     with no officer capacity is
//     TopologyConflict;
//   - an ocean/fishery-administration link table per facility:
//     link id, name, kind (ocean_route /
//     patrol_route / sea_connector / harbour_road /
//     backup_patrol_route / supply_route), channel_class
//     (patrol_vessel / crew_boat / gear_container /
//     supply_access / heavy_ocean_dispatch / sea_telemetry), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], leg count in
//     milli legs [1000, 20000], crew capacity
//     in milli persons [1000, 200000], service radius
//     in milli km [0, 1000000], scheduling-loss share
//     in milli permille [0, 200000], scheduling transfer and
//     scheduling capacity in milli units/day
//     [0, 1000000000] and authored scheduling_loss in
//     milli units/day [0, 1000000000]. A from / to
//     naming no node in the facility is
//     DanglingNode; duplicate link ids and
//     duplicate link signatures (same
//     unordered nodes, kind, channel_class and
//     parameters) are named; kind / channel_class /
//     facility-kind contradictions (a patrol_route
//     outside a sea_surveillance_station / island_station / ocean_observation_station
//     / search_rescue_coordination_station facility, a heavy_ocean_dispatch outside
//     a marine_reserve_station / island_station / ocean_observation_station facility
//     or a non-heavy_ocean_dispatch channel_class inside a marine_reserve_station,
//     a fishing_port_supervision_station link service radius over 30000 or a
//     fishery_administration_station link service radius over 10000 milli km, a
//     marine_reserve_station scheduling-loss share over 40000 milli
//     permille, a fractional leg count, a
//     self-loop, a service radius under the
//     service span, a harbour_road
//     touching no command_bench node, a backup_patrol_route
//     touching no reserve_staging_yard or sealed_gear_lane node)
//     are TopologyConflict; authored scheduling_loss
//     that disagrees with scheduling transfer times scheduling-loss
//     share beyond ten percent plus 1000 milli
//     t/day is SchedulingLossConflict; a link resource transfer
//     over its authored scheduling capacity is
//     CapacityExceeded; a facility whose touched
//     nodes split into more than one connected
//     component is DisconnectedComponent (one
//     diagnostic per facility);
//   - pure-function facility summary: node and
//     link totals, component count,
//     supply_kiosk / patrol_bank / sea_bank node
//     counts, total signed net resource transfer, total
//     assigned officer and officer capacity, occupancy
//     fill in permille, mean patrol stage and
//     mean officer need over transfer-bank / sea-bank
//     authoring nodes, total sea-category scheduling need, total link length,
//     mean service radius, total link resource transfer
//     and scheduling capacity, resource balance residual,
//     demand ratio in permille (daily patrol
//     demand over authored daily patrol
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
//     authored-data arithmetic, not a sea-category / officer or
//     resource simulation;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / enwindow157 / ssegment158 /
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
//     length per facility, link resource transfer, daily
//     resource demand, node net resource transfer,
//     assigned officer),
//     congestion risk, officer_saturation and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed link;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize230).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; facility kind and
//     every facility parameter are authored
//     atomically, a node kind, sea-category definition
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
// Honest limits: runtime marine-surveillance/fishery scheduling
// NOT_DONE (nothing here runs an ocean/fishery-administration facility,
// schedules sea-suppression handling, assigns a ocean category,
// advances a patrol stage or touches a solver),
// runtime sea-area simulation NOT_DONE (no resource
// moves over time, no assigned officers fill or
// release, no patrol_readiness_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize230 is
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

namespace wf::editor::ocean230 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeMarineSurveillanceFisherySchedulingDone = false;
inline constexpr bool kRuntimeSeaAreaSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredFacilityOnly = true;
inline constexpr std::size_t kAppPanelCount230 = 68;
inline constexpr std::size_t kI18nEntryCount230 = 114;
inline constexpr std::size_t kCjkMergeCount230 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr bool kClaimsSuperior = false;
inline constexpr bool kClaimsParity = false;
inline constexpr std::size_t kMaxFacilitys230 = 256;
inline constexpr std::size_t kMaxNodesPerFacility230 = 1024;
inline constexpr std::size_t kMaxLinksPerFacility230 = 2048;
inline constexpr std::size_t kMaxIdLength230 = 64;
inline constexpr std::size_t kMaxNodeIdLength230 = 48;
inline constexpr std::size_t kMaxNameLength230 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinServiceSpanMilliKm230 = 100;
inline constexpr std::int64_t kMaxServiceSpanMilliKm230 =
    1000000;
inline constexpr std::int64_t kMaxSiteAreaMilliM2230 =
    400000000000LL;
inline constexpr std::int64_t kMaxOperatingPowerMilliKw230 = 300000;
inline constexpr std::int64_t kMaxDailyPatrolMilliUnits230 =
    2000000000000LL;
inline constexpr std::int64_t kMaxSeaCategoryMilliUnitsDay230 =
    2000000000000LL;
inline constexpr std::int64_t kMaxAvailabilityShareMilliPermille230 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC230 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC230 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM230 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliUnitsDay230 =
    1000000000;
inline constexpr std::int64_t kMaxNetResourceTransferMilliUnitsDay230 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm230 = 10000000;
inline constexpr std::int64_t kMinLegCountMilli230 = 1000;
inline constexpr std::int64_t kMaxLegCountMilli230 = 20000;
inline constexpr std::int64_t kMinCrewCapacityMilliPersons230 = 1000;
inline constexpr std::int64_t kMaxCrewCapacityMilliPersons230 = 200000;
inline constexpr std::int64_t kMaxServiceRadiusMilliDm230 =
    1000000;
inline constexpr std::int64_t kMaxSchedulingLossShareMilliPermille230 = 200000;
inline constexpr std::int64_t kMaxLinkTransferMilliUnitsDay230 =
    1000000000;
inline constexpr std::int64_t kMaxSchedulingLossMilliUnitsDay230 = 1000000000;
inline constexpr std::int64_t
    kMaxOccupiedOfficerMilliUnits230 = 1000000000000LL;
inline constexpr std::int64_t kMaxFishingPortSupervisionStationServiceRadiusMilliDm230 = 30000;
inline constexpr std::int64_t kMaxFisheryAdministrationStationServiceRadiusMilliDm230 =
    10000;
inline constexpr std::int64_t kMaxMarineReserveStationSchedulingLossShareMilliPermille230 =
    40000;
inline constexpr std::int64_t kMinPatrolReadinessShareMilliPermille230 = 100;
inline constexpr std::int64_t kMaxPatrolReadinessShareMilliPermille230 =
    1000000;
inline constexpr std::int64_t kMaxHandlingStageMilli230 = 5000;
inline constexpr std::int64_t kMaxSchedulingNeedMilliUnitsDay230 = 20000;
inline constexpr std::int64_t kMaxOfficerNeedMilliUnitsDay230 = 24000;
// Low-grade threshold: patrol readiness share (milli
// permille) below this factor times the sea_category
// scheduling need (milli units/day) is CongestionRisk.
inline constexpr std::int64_t kCongestionPerSchedulingNeed230 = 20;
inline constexpr std::int64_t
    kOfficerSaturationOccupancyPermille230 = 900;

enum class FacilityKind230 {
  OceanCenter,
  SeaSurveillanceStation,
  IslandStation,
  FishingPortSupervisionStation,
  OceanObservationStation,
  SearchRescueCoordinationStation,
  MarineReserveStation,
  FisheryAdministrationStation,
};

inline const char* facility_kind_name230(FacilityKind230 facility_kind) {
  switch (facility_kind) {
    case FacilityKind230::OceanCenter: return "ocean_center";
    case FacilityKind230::SeaSurveillanceStation: return "sea_surveillance_station";
    case FacilityKind230::IslandStation: return "island_station";
    case FacilityKind230::FishingPortSupervisionStation: return "fishing_port_supervision_station";
    case FacilityKind230::OceanObservationStation: return "ocean_observation_station";
    case FacilityKind230::SearchRescueCoordinationStation: return "search_rescue_coordination_station";
    case FacilityKind230::MarineReserveStation: return "marine_reserve_station";
    case FacilityKind230::FisheryAdministrationStation: return "fishery_administration_station";
  }
  return "ocean_center";
}

// KindWindow that defines a facility_kind. A facility
// authored outside its window is a
// FacilityKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct FacilityKindRange230 {
  std::int64_t area_lo;
  std::int64_t area_hi;
  std::int64_t patrol_power_lo;
  std::int64_t patrol_power_hi;
  std::int64_t availability_window_lo;
  std::int64_t availability_window_hi;
  std::int64_t length_lo;
  std::int64_t length_hi;
  std::int64_t temperature_lo;
  std::int64_t temperature_hi;
};

inline FacilityKindRange230 facility_kind_range230(
    FacilityKind230 facility_kind) {
  switch (facility_kind) {
    case FacilityKind230::OceanCenter:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case FacilityKind230::SeaSurveillanceStation:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case FacilityKind230::IslandStation:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case FacilityKind230::FishingPortSupervisionStation:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case FacilityKind230::OceanObservationStation:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case FacilityKind230::SearchRescueCoordinationStation:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case FacilityKind230::MarineReserveStation:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case FacilityKind230::FisheryAdministrationStation:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind230 {
  DutyOffice,
  HarbourGate,
  CommandBench,
  ReserveStagingYard,
  SealedGearLane,
  SupplyKiosk,
  PatrolBank,
  SeaBank,
};

inline const char* node_kind_name230(NodeKind230 kind) {
  switch (kind) {
    case NodeKind230::DutyOffice: return "duty_office";
    case NodeKind230::HarbourGate: return "harbour_gate";
    case NodeKind230::CommandBench:
      return "command_bench";
    case NodeKind230::ReserveStagingYard: return "reserve_staging_yard";
    case NodeKind230::SealedGearLane: return "sealed_gear_lane";
    case NodeKind230::SupplyKiosk: return "supply_kiosk";
    case NodeKind230::PatrolBank: return "patrol_bank";
    case NodeKind230::SeaBank: return "sea_bank";
  }
  return "duty_office";
}

enum class LinkKind230 {
  OceanRoute,
  PatrolRoute,
  SeaConnector,
  HarbourRoad,
  BackupPatrolRoute,
  SupplyRoute,
};

inline const char* link_kind_name230(LinkKind230 kind) {
  switch (kind) {
    case LinkKind230::OceanRoute: return "ocean_route";
    case LinkKind230::PatrolRoute: return "patrol_route";
    case LinkKind230::SeaConnector: return "sea_connector";
    case LinkKind230::HarbourRoad:
      return "harbour_road";
    case LinkKind230::BackupPatrolRoute:
      return "backup_patrol_route";
    case LinkKind230::SupplyRoute: return "supply_route";
  }
  return "ocean_route";
}

enum class ChannelClass230 {
  PatrolVessel,
  CrewBoat,
  GearContainer,
  SupplyAccess,
  HeavyOceanDispatch,
  SeaTelemetry,
};

inline const char* channel_class_name230(ChannelClass230 channel_class) {
  switch (channel_class) {
    case ChannelClass230::PatrolVessel: return "patrol_vessel";
    case ChannelClass230::CrewBoat: return "crew_boat";
    case ChannelClass230::GearContainer: return "gear_container";
    case ChannelClass230::SupplyAccess: return "supply_access";
    case ChannelClass230::HeavyOceanDispatch: return "heavy_ocean_dispatch";
    case ChannelClass230::SeaTelemetry: return "sea_telemetry";
  }
  return "patrol_vessel";
}

enum class SeaCategory230 {
  Empty,
  SeaPatrol,
  RescueResponse,
  HabitatRestoration,
  AquacultureTending,
  FisheryEnforcement,
  FishingHarvest,
  SeaProduct,
};

inline const char* sea_category_name230(SeaCategory230 sea_category) {
  switch (sea_category) {
    case SeaCategory230::Empty: return "empty";
    case SeaCategory230::SeaPatrol: return "sea_patrol";
    case SeaCategory230::RescueResponse: return "rescue_response";
    case SeaCategory230::HabitatRestoration: return "habitat_restoration";
    case SeaCategory230::AquacultureTending: return "aquaculture_tending";
    case SeaCategory230::FisheryEnforcement: return "fishery_enforcement";
    case SeaCategory230::FishingHarvest: return "fishing_harvest";
    case SeaCategory230::SeaProduct: return "sea_product";
  }
  return "empty";
}

enum class DiagnosticKind230 {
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
  OfficerSaturationRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name230(
    DiagnosticKind230 kind) {
  switch (kind) {
    case DiagnosticKind230::DuplicateFacilityId:
      return "DuplicateFacilityId";
    case DiagnosticKind230::EmptyFacilityName:
      return "EmptyFacilityName";
    case DiagnosticKind230::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind230::FacilityKindConflict:
      return "FacilityKindConflict";
    case DiagnosticKind230::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind230::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind230::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind230::SchedulingLossConflict:
      return "SchedulingLossConflict";
    case DiagnosticKind230::ResourceImbalance:
      return "ResourceImbalance";
    case DiagnosticKind230::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind230::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind230::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind230::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind230::CongestionRisk:
      return "CongestionRisk";
    case DiagnosticKind230::OfficerSaturationRisk:
      return "OfficerSaturationRisk";
    case DiagnosticKind230::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err230(const char* name,
                          const std::string& detail) {
  return std::string("Ocean230") + name + ":" + detail;
}
inline bool valid_id230(const std::string& id,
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
inline bool blank230(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free230(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp230(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node230 {
  std::string id;
  std::string name;
  NodeKind230 kind = NodeKind230::DutyOffice;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t patrol_readiness_share_milli_permille = 10000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  // Signed net resource transfer: positive supply_kiosk
  // response or sea_bank release, negative sea_category
  // uptake or sea_bank filling, zero for
  // passive node kinds.
  std::int64_t net_resource_transfer_milli_units_day = 0;
  // SeaBank only: assigned officer never above
  // sea_bank capacity (CapacityExceeded).
  std::int64_t assigned_officers_milli_units = 0;
  std::int64_t officer_capacity_milli_units = 0;
  // Authored sea-category definition. Only a sea_bank
  // or patrol_bank authors a non-empty ocean category;
  // every other node authors empty with zero stage
  // and needs.
  SeaCategory230 sea_category = SeaCategory230::Empty;
  std::int64_t patrol_stage_milli = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t officer_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node230& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           patrol_readiness_share_milli_permille == o.patrol_readiness_share_milli_permille &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           net_resource_transfer_milli_units_day == o.net_resource_transfer_milli_units_day &&
           assigned_officers_milli_units ==
               o.assigned_officers_milli_units &&
           officer_capacity_milli_units ==
               o.officer_capacity_milli_units &&
           sea_category == o.sea_category &&
           patrol_stage_milli == o.patrol_stage_milli &&
           scheduling_need_milli_units_day ==
               o.scheduling_need_milli_units_day &&
           officer_need_milli_units_day ==
               o.officer_need_milli_units_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link230 {
  std::string id;
  std::string name;
  LinkKind230 kind = LinkKind230::OceanRoute;
  ChannelClass230 channel_class = ChannelClass230::PatrolVessel;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t leg_count_milli = 2000;
  std::int64_t crew_capacity_milli_persons = 70000;
  std::int64_t service_radius_milli_km = 35000;
  std::int64_t scheduling_loss_share_milli_permille = 20000;
  std::int64_t scheduling_transfer_milli_units_day = 1000000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  std::int64_t scheduling_loss_milli_units_day = 20000;
  bool operator==(const Link230& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           channel_class == o.channel_class && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           leg_count_milli == o.leg_count_milli &&
           crew_capacity_milli_persons == o.crew_capacity_milli_persons &&
           service_radius_milli_km == o.service_radius_milli_km &&
           scheduling_loss_share_milli_permille == o.scheduling_loss_share_milli_permille &&
           scheduling_transfer_milli_units_day == o.scheduling_transfer_milli_units_day &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           scheduling_loss_milli_units_day == o.scheduling_loss_milli_units_day;
  }
};

struct Facility230 {
  std::string id;
  std::string name;
  FacilityKind230 kind = FacilityKind230::SeaSurveillanceStation;
  std::int64_t service_span_milli_km = 10000;
  std::int64_t site_area_milli_m2 = 5000000;
  std::int64_t patrol_power_milli_kw = 50000;
  std::int64_t daily_patrol_demand_milli_units = 60000000;
  // Authored daily capacity, milli units per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_patrol_capacity_milli_units = 120000000;
  std::int64_t resource_inbound_milli_units_day = 70000000;
  std::int64_t resource_outbound_milli_units_day = 60000000;
  std::int64_t resource_losses_milli_units_day = 10000000;
  std::int64_t availability_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node230> nodes;
  std::vector<Link230> links;
  const Node230* find_node(const std::string& node_id) const {
    for (const Node230& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link230* find_link(
      const std::string& link_id) const {
    for (const Link230& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Facility230& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           service_span_milli_km == o.service_span_milli_km &&
           site_area_milli_m2 == o.site_area_milli_m2 &&
           patrol_power_milli_kw == o.patrol_power_milli_kw &&
           daily_patrol_demand_milli_units ==
               o.daily_patrol_demand_milli_units &&
           daily_patrol_capacity_milli_units ==
               o.daily_patrol_capacity_milli_units &&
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

struct State230 {
  std::size_t capacity = 64;  // authored facility rows
  // Authored node / link bounds per facility.
  std::size_t max_nodes_per_facility = 128;
  std::size_t max_links_per_facility = 256;
  // Authored total-length bound per facility, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_facility = 100000000;
  std::vector<Facility230> facilities;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateFacilityId diagnostic, never used.
  const Facility230* find_facility(const std::string& id) const {
    for (const Facility230& facility : facilities)
      if (facility.id == id) return &facility;
    return nullptr;
  }
  bool operator==(const State230& o) const {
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

inline State230 make_default_state230() { return State230(); }

inline Node230 make_node230(
    const std::string& id, const std::string& name,
    NodeKind230 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t patrol_readiness_share_milli_permille,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t net_resource_transfer_milli_units_day,
    std::int64_t assigned_officers_milli_units = 0,
    std::int64_t officer_capacity_milli_units = 0) {
  Node230 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.patrol_readiness_share_milli_permille = patrol_readiness_share_milli_permille;
  node.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  node.net_resource_transfer_milli_units_day = net_resource_transfer_milli_units_day;
  node.assigned_officers_milli_units = assigned_officers_milli_units;
  node.officer_capacity_milli_units = officer_capacity_milli_units;
  if (kind == NodeKind230::SeaBank ||
      kind == NodeKind230::PatrolBank) {
    // Standard sea-category definition for a sea-bank
    // or transfer-bank authoring node; set_node230
    // authors it atomically when a different ocean category
    // class is wanted.
    node.sea_category = SeaCategory230::SeaPatrol;
    node.patrol_stage_milli = 3000;
    node.scheduling_need_milli_units_day = 5000;
    node.officer_need_milli_units_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link230 make_link230(
    const std::string& id, const std::string& name,
    LinkKind230 kind, ChannelClass230 channel_class,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t leg_count_milli, std::int64_t crew_capacity_milli_persons,
    std::int64_t service_radius_milli_km,
    std::int64_t scheduling_loss_share_milli_permille,
    std::int64_t scheduling_transfer_milli_units_day,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t scheduling_loss_milli_units_day) {
  Link230 link;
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
  link.scheduling_transfer_milli_units_day = scheduling_transfer_milli_units_day;
  link.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  link.scheduling_loss_milli_units_day = scheduling_loss_milli_units_day;
  return link;
}

inline Facility230 make_facility230(
    const std::string& id, const std::string& name,
    FacilityKind230 kind, std::int64_t service_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t patrol_power_milli_kw,
    std::int64_t daily_patrol_demand_milli_units,
    std::int64_t daily_patrol_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Facility230 facility;
  facility.id = id;
  facility.name = name;
  facility.kind = kind;
  facility.service_span_milli_km = service_span_milli_km;
  facility.site_area_milli_m2 = site_area_milli_m2;
  facility.patrol_power_milli_kw = patrol_power_milli_kw;
  facility.daily_patrol_demand_milli_units =
      daily_patrol_demand_milli_units;
  facility.daily_patrol_capacity_milli_units =
      daily_patrol_capacity_milli_units;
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
inline std::vector<const Node230*> distinct_nodes230(
    const Facility230& facility) {
  std::vector<const Node230*> out;
  std::set<std::string> seen;
  for (const Node230& node : facility.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link230*> distinct_links230(
    const Facility230& facility) {
  std::vector<const Link230*> out;
  std::set<std::string> seen;
  for (const Link230& link : facility.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree230(const Facility230& facility,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node230* node : distinct_nodes230(facility))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link230* link :
       distinct_links230(facility)) {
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
inline std::size_t component_count230(
    const Facility230& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node230* node : distinct_nodes230(facility))
    node_ids.insert(node->id);
  for (const Link230* link :
       distinct_links230(facility)) {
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

inline std::size_t node_kind_count230(const Facility230& facility,
                                      NodeKind230 kind) {
  std::size_t count = 0;
  for (const Node230* node : distinct_nodes230(facility))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count230(
    const Facility230& facility, LinkKind230 kind) {
  std::size_t count = 0;
  for (const Link230* link :
       distinct_links230(facility))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count230(
    const Facility230& facility) {
  std::set<int> seen;
  for (const Node230* node : distinct_nodes230(facility))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count230(
    const Facility230& facility) {
  std::set<int> seen;
  for (const Link230* link :
       distinct_links230(facility))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_channel_class_count230(
    const Facility230& facility) {
  std::set<int> seen;
  for (const Link230* link :
       distinct_links230(facility))
    seen.insert(static_cast<int>(link->channel_class));
  return seen.size();
}

inline std::int64_t total_length230(
    const Facility230& facility) {
  std::int64_t total = 0;
  for (const Link230* link :
       distinct_links230(facility))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_scheduling_transfer230(
    const Facility230& facility) {
  std::int64_t total = 0;
  for (const Link230* link :
       distinct_links230(facility))
    total += link->scheduling_transfer_milli_units_day;
  return total;
}

inline std::int64_t total_link_scheduling_capacity230(
    const Facility230& facility) {
  std::int64_t total = 0;
  for (const Link230* link :
       distinct_links230(facility))
    total += link->scheduling_capacity_milli_units_day;
  return total;
}

// Mean link service radius, milli km; zero with
// no links.
inline std::int64_t mean_service_radius230(
    const Facility230& facility) {
  const std::size_t count = distinct_links230(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link230* link :
       distinct_links230(facility))
    total += link->service_radius_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_leg_count230(
    const Facility230& facility) {
  const std::size_t count = distinct_links230(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link230* link :
       distinct_links230(facility))
    total += link->leg_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// SeaCategory inbound minus resource outbound minus resource losses
// losses,
// milli units per day; zero is exact authored
// resource conservation.
inline std::int64_t resource_residual230(
    const Facility230& facility) {
  return facility.resource_inbound_milli_units_day -
         facility.resource_outbound_milli_units_day -
         facility.resource_losses_milli_units_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille230(
    const Facility230& facility) {
  if (facility.daily_patrol_capacity_milli_units <= 0) return 0;
  return facility.daily_patrol_demand_milli_units * 1000 /
         facility.daily_patrol_capacity_milli_units;
}

// Authored scheduling_loss at the authored duty_office and scheduling_loss
// share, milli units/day: scheduling_transfer_milli_units_day *
// scheduling_loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored scheduling_loss is returned so no
// scheduling_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_scheduling_loss230(const Link230& link) {
  if (link.scheduling_transfer_milli_units_day < 0 ||
      link.scheduling_transfer_milli_units_day > kMaxLinkTransferMilliUnitsDay230 ||
      link.scheduling_loss_share_milli_permille < 0 ||
      link.scheduling_loss_share_milli_permille >
          kMaxSchedulingLossShareMilliPermille230)
    return link.scheduling_loss_milli_units_day;
  return link.scheduling_transfer_milli_units_day *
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
inline std::int64_t connectivity_permille230(
    const Facility230& facility) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links230(facility).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count230(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count230(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_channel_class_count230(facility)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count230(facility);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille230(
    const Facility230& facility) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille230(facility) / 2);
  const std::int64_t score =
      connectivity_permille230(facility) - penalty;
  return score < 0 ? 0 : score;
}

// Mean patrol stage over distinct sea-bank /
// transfer-bank authoring nodes, milli stages; zero
// with no authoring node.
inline std::int64_t mean_patrol_stage230(
    const Facility230& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node230* node : distinct_nodes230(facility))
    if (node->kind == NodeKind230::SeaBank ||
        node->kind == NodeKind230::PatrolBank) {
      total += node->patrol_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock scheduling need over distinct
// sea-bank / transfer-bank authoring nodes, milli
// units/day.
inline std::int64_t total_scheduling_need230(
    const Facility230& facility) {
  std::int64_t total = 0;
  for (const Node230* node : distinct_nodes230(facility))
    if (node->kind == NodeKind230::SeaBank ||
        node->kind == NodeKind230::PatrolBank)
      total += node->scheduling_need_milli_units_day;
  return total;
}

// Mean officer need over distinct sea-bank /
// transfer-bank authoring nodes, milli units/day;
// zero with no authoring node.
inline std::int64_t mean_officer_need230(
    const Facility230& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node230* node : distinct_nodes230(facility))
    if (node->kind == NodeKind230::SeaBank ||
        node->kind == NodeKind230::PatrolBank) {
      total += node->officer_need_milli_units_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state230(const State230& state) {
  if (!state.authored_only)
    return detail::err230("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxFacilitys230)
    return detail::err230(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_facility < 1 ||
      state.max_nodes_per_facility > kMaxNodesPerFacility230)
    return detail::err230(
        "MaxNodesInvalid",
        "max_nodes_per_facility=" +
            std::to_string(state.max_nodes_per_facility));
  if (state.max_links_per_facility < 1 ||
      state.max_links_per_facility >
          kMaxLinksPerFacility230)
    return detail::err230(
        "MaxLinksInvalid",
        "max_links_per_facility=" +
            std::to_string(state.max_links_per_facility));
  if (state.max_total_length_per_facility < 1 ||
      state.max_total_length_per_facility > 4000000000000LL)
    return detail::err230(
        "MaxTotalLengthInvalid",
        "max_total_length_per_facility=" +
            std::to_string(state.max_total_length_per_facility));
  if (state.facilities.size() > kMaxFacilitys230)
    return detail::err230(
        "FacilityCountOverCap",
        "count=" + std::to_string(state.facilities.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Facility230& facility : state.facilities) {
    if (!detail::valid_id230(facility.id, kMaxIdLength230))
      return detail::err230("FacilityIdInvalid",
                            "id=" + facility.id);
    if (facility.name.size() > kMaxNameLength230 ||
        !detail::control_free230(facility.name))
      return detail::err230("FacilityNameInvalid",
                            "id=" + facility.id);
    if (!wide(facility.service_span_milli_km) ||
        !wide(facility.site_area_milli_m2) ||
        !wide(facility.patrol_power_milli_kw) ||
        !wide(facility.daily_patrol_demand_milli_units) ||
        !wide(facility.daily_patrol_capacity_milli_units) ||
        !wide(facility.resource_inbound_milli_units_day) ||
        !wide(facility.resource_outbound_milli_units_day) ||
        !wide(facility.resource_losses_milli_units_day) ||
        !wide(facility.availability_share_milli_permille) ||
        !wide(facility.temperature_milli_c))
      return detail::err230("FacilityParameterInvalid",
                            "id=" + facility.id);
    if (facility.nodes.size() > kMaxNodesPerFacility230)
      return detail::err230(
          "NodeCountOverCap",
          "id=" + facility.id +
              ":count=" + std::to_string(facility.nodes.size()));
    for (const Node230& node : facility.nodes) {
      if (!detail::valid_id230(node.id, kMaxNodeIdLength230))
        return detail::err230(
            "NodeIdInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength230 ||
          !detail::control_free230(node.name))
        return detail::err230(
            "NodeNameInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.patrol_readiness_share_milli_permille) ||
          !wide(node.scheduling_capacity_milli_units_day) ||
          !wide(node.net_resource_transfer_milli_units_day) ||
          !wide(node.assigned_officers_milli_units) ||
          !wide(node.officer_capacity_milli_units) ||
          !wide(node.patrol_stage_milli) ||
          !wide(node.scheduling_need_milli_units_day) ||
          !wide(node.officer_need_milli_units_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err230(
            "NodeParameterInvalid",
            "facility=" + facility.id + ":node=" + node.id);
    }
    if (facility.links.size() > kMaxLinksPerFacility230)
      return detail::err230(
          "LinkCountOverCap",
          "id=" + facility.id + ":count=" +
              std::to_string(facility.links.size()));
    for (const Link230& link : facility.links) {
      if (!detail::valid_id230(link.id, kMaxNodeIdLength230))
        return detail::err230(
            "LinkIdInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength230 ||
          !detail::control_free230(link.name))
        return detail::err230(
            "LinkNameInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (!detail::valid_id230(link.from_node,
                               kMaxNodeIdLength230) ||
          !detail::valid_id230(link.to_node,
                               kMaxNodeIdLength230))
        return detail::err230(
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
          !wide(link.scheduling_transfer_milli_units_day) ||
          !wide(link.scheduling_capacity_milli_units_day) ||
          !wide(link.scheduling_loss_milli_units_day))
        return detail::err230(
            "LinkParameterInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic230 {
  DiagnosticKind230 kind =
      DiagnosticKind230::ParameterOutOfRange;
  std::string entity;     // facility / node / link / facilities
  std::string subject;    // facility id (or facilities)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // facility row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic230 make_diagnostic230(
    DiagnosticKind230 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic230 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err230(diagnostic_kind_name230(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain230 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain230> facility_domains230(
    const Facility230& facility) {
  std::vector<ParamDomain230> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain230 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("service_span_milli_km", facility.service_span_milli_km,
      kMinServiceSpanMilliKm230, kMaxServiceSpanMilliKm230);
  add("site_area_milli_m2", facility.site_area_milli_m2,
      1, kMaxSiteAreaMilliM2230);
  add("patrol_power_milli_kw", facility.patrol_power_milli_kw,
      0, kMaxOperatingPowerMilliKw230);
  add("daily_patrol_demand_milli_units",
      facility.daily_patrol_demand_milli_units, 0,
      kMaxDailyPatrolMilliUnits230);
  add("daily_patrol_capacity_milli_units",
      facility.daily_patrol_capacity_milli_units, 0,
      kMaxDailyPatrolMilliUnits230);
  add("resource_inbound_milli_units_day",
      facility.resource_inbound_milli_units_day, 0,
      kMaxSeaCategoryMilliUnitsDay230);
  add("resource_outbound_milli_units_day",
      facility.resource_outbound_milli_units_day, 0, kMaxSeaCategoryMilliUnitsDay230);
  add("resource_losses_milli_units_day",
      facility.resource_losses_milli_units_day, 0,
      kMaxSeaCategoryMilliUnitsDay230);
  add("availability_share_milli_permille",
      facility.availability_share_milli_permille, 0,
      kMaxAvailabilityShareMilliPermille230);
  add("temperature_milli_c", facility.temperature_milli_c,
      kMinTemperatureMilliC230, kMaxTemperatureMilliC230);
  return domains;
}
inline std::vector<ParamDomain230> node_domains230(
    const Node230& node) {
  std::vector<ParamDomain230> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain230 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM230,
      kMaxCoordinateMilliM230);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM230,
      kMaxCoordinateMilliM230);
  add("patrol_readiness_share_milli_permille",
      node.patrol_readiness_share_milli_permille,
      kMinPatrolReadinessShareMilliPermille230,
      kMaxPatrolReadinessShareMilliPermille230);
  add("scheduling_capacity_milli_units_day", node.scheduling_capacity_milli_units_day,
      0, kMaxNodeLineCapacityMilliUnitsDay230);
  add("net_resource_transfer_milli_units_day", node.net_resource_transfer_milli_units_day,
      -kMaxNetResourceTransferMilliUnitsDay230, kMaxNetResourceTransferMilliUnitsDay230);
  add("assigned_officers_milli_units", node.assigned_officers_milli_units,
      0, kMaxOccupiedOfficerMilliUnits230);
  add("officer_capacity_milli_units",
      node.officer_capacity_milli_units, 0,
      kMaxOccupiedOfficerMilliUnits230);
  add("patrol_stage_milli", node.patrol_stage_milli, 0,
      kMaxHandlingStageMilli230);
  add("scheduling_need_milli_units_day",
      node.scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay230);
  add("officer_need_milli_units_day",
      node.officer_need_milli_units_day, 0,
      kMaxOfficerNeedMilliUnitsDay230);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC230, kMaxTemperatureMilliC230);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC230, kMaxTemperatureMilliC230);
  return domains;
}
inline std::vector<ParamDomain230> link_domains230(
    const Link230& link) {
  std::vector<ParamDomain230> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain230 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm230);
  add("leg_count_milli", link.leg_count_milli,
      kMinLegCountMilli230, kMaxLegCountMilli230);
  add("crew_capacity_milli_persons", link.crew_capacity_milli_persons, kMinCrewCapacityMilliPersons230,
      kMaxCrewCapacityMilliPersons230);
  add("service_radius_milli_km", link.service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm230);
  add("scheduling_loss_share_milli_permille",
      link.scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille230);
  add("scheduling_transfer_milli_units_day", link.scheduling_transfer_milli_units_day, 0,
      kMaxLinkTransferMilliUnitsDay230);
  add("scheduling_capacity_milli_units_day",
      link.scheduling_capacity_milli_units_day, 0,
      kMaxLinkTransferMilliUnitsDay230);
  add("scheduling_loss_milli_units_day", link.scheduling_loss_milli_units_day, 0,
      kMaxSchedulingLossMilliUnitsDay230);
  return domains;
}
// First facility_kind rule the facility breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string facility_kind_conflict230(
    const Facility230& facility, std::string* field) {
  const FacilityKindRange230 range =
      facility_kind_range230(facility.kind);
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
  conflict = check("patrol_power_milli_kw",
                   facility.patrol_power_milli_kw, range.patrol_power_lo,
                   range.patrol_power_hi);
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
inline std::string link_conflict230(
    const Facility230& facility, const Link230& link,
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
  if (link.kind == LinkKind230::PatrolRoute &&
      facility.kind != FacilityKind230::SeaSurveillanceStation &&
      facility.kind != FacilityKind230::IslandStation &&
      facility.kind != FacilityKind230::OceanObservationStation &&
      facility.kind != FacilityKind230::SearchRescueCoordinationStation)
    return conflict(
        "kind",
        std::string("kind=patrol_route:facility_kind=") +
            facility_kind_name230(facility.kind) +
            ":expected=sea_surveillance_station_or_island_station_or_"
            "ocean_observation_station_or_search_rescue_coordination_station");
  if (link.channel_class == ChannelClass230::HeavyOceanDispatch &&
      facility.kind != FacilityKind230::MarineReserveStation &&
      facility.kind != FacilityKind230::IslandStation &&
      facility.kind != FacilityKind230::OceanObservationStation)
    return conflict(
        "channel_class",
        std::string("channel_class=heavy_ocean_dispatch:facility_kind=") +
            facility_kind_name230(facility.kind) +
            ":expected=marine_reserve_station_or_island_station_or_"
            "ocean_observation_station");
  if (facility.kind == FacilityKind230::MarineReserveStation &&
      link.channel_class != ChannelClass230::HeavyOceanDispatch)
    return conflict(
        "channel_class",
        std::string("channel_class=") +
            channel_class_name230(link.channel_class) +
            ":facility_kind=marine_reserve_station:expected=heavy_ocean_dispatch");
  if (facility.kind == FacilityKind230::FishingPortSupervisionStation &&
      link.service_radius_milli_km >
          kMaxFishingPortSupervisionStationServiceRadiusMilliDm230)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=fishing_port_supervision_station:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxFishingPortSupervisionStationServiceRadiusMilliDm230));
  if (facility.kind == FacilityKind230::FisheryAdministrationStation &&
      link.service_radius_milli_km >
          kMaxFisheryAdministrationStationServiceRadiusMilliDm230)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=fishery_administration_station:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxFisheryAdministrationStationServiceRadiusMilliDm230));
  if (facility.kind == FacilityKind230::MarineReserveStation &&
      link.scheduling_loss_share_milli_permille >
          kMaxMarineReserveStationSchedulingLossShareMilliPermille230)
    return conflict(
        "scheduling_loss_share_milli_permille",
        "facility_kind=marine_reserve_station:scheduling_loss_share_milli_permille=" +
            std::to_string(link.scheduling_loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxMarineReserveStationSchedulingLossShareMilliPermille230));
  if (link.service_radius_milli_km >= 0 &&
      link.service_radius_milli_km <
          facility.service_span_milli_km &&
      facility.service_span_milli_km >=
          kMinServiceSpanMilliKm230 &&
      facility.service_span_milli_km <=
          kMaxServiceSpanMilliKm230)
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
  const Node230* from = facility.find_node(link.from_node);
  const Node230* to = facility.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind230::HarbourRoad &&
        from->kind != NodeKind230::CommandBench &&
        to->kind != NodeKind230::CommandBench)
      return conflict(
          "kind",
          "kind=harbour_road:from_kind=" +
              std::string(node_kind_name230(from->kind)) +
              ":to_kind=" + node_kind_name230(to->kind) +
              ":expected=command_bench_node_at_an_end");
    if (link.kind == LinkKind230::BackupPatrolRoute &&
        from->kind != NodeKind230::ReserveStagingYard &&
        from->kind != NodeKind230::SealedGearLane &&
        to->kind != NodeKind230::ReserveStagingYard &&
        to->kind != NodeKind230::SealedGearLane)
      return conflict(
          "kind",
          "kind=backup_patrol_route:from_kind=" +
              std::string(node_kind_name230(from->kind)) +
              ":to_kind=" + node_kind_name230(to->kind) +
              ":expected=reserve_staging_yard_or_sealed_gear_lane_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored scheduling_loss disagrees with scheduling transfer times
// scheduling-loss share; empty when it agrees within ten
// percent plus 1000 milli units/day.
inline std::string scheduling_loss_conflict230(
    const Link230& link, std::string* field) {
  const std::int64_t expected =
      expected_scheduling_loss230(link);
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
inline std::string link_signature230(
    const Link230& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name230(link.kind) + "|" +
         channel_class_name230(link.channel_class) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.leg_count_milli) + "|" +
         std::to_string(link.crew_capacity_milli_persons) + "|" +
         std::to_string(link.service_radius_milli_km) + "|" +
         std::to_string(link.scheduling_loss_share_milli_permille) + "|" +
         std::to_string(link.scheduling_transfer_milli_units_day) + "|" +
         std::to_string(link.scheduling_capacity_milli_units_day) + "|" +
         std::to_string(link.scheduling_loss_milli_units_day);
}
}  // namespace detail

inline std::vector<Diagnostic230> diagnostics230(
    const State230& state) {
  std::vector<Diagnostic230> out;
  if (state.facilities.size() > state.capacity) {
    out.push_back(detail::make_diagnostic230(
        DiagnosticKind230::CapacityExceeded, "facilities",
        "facilities", "capacity", state.facilities.size(), 0,
        "facilities=" + std::to_string(state.facilities.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility230& facility = state.facilities[i];
    if (!seen_facilities.insert(facility.id).second) {
      out.push_back(detail::make_diagnostic230(
          DiagnosticKind230::DuplicateFacilityId, "facility",
          facility.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank230(facility.name)) {
      out.push_back(detail::make_diagnostic230(
          DiagnosticKind230::EmptyFacilityName, "facility",
          facility.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain230& domain :
         detail::facility_domains230(facility)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic230(
          DiagnosticKind230::ParameterOutOfRange, "facility",
          facility.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::facility_kind_conflict230(facility, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic230(
          DiagnosticKind230::FacilityKindConflict, "facility",
          facility.id, conflict_field, i, 0,
          std::string("facility_kind=") +
              facility_kind_name230(facility.kind) + ":" +
              conflict));
    }
    if (resource_residual230(facility) != 0) {
      out.push_back(detail::make_diagnostic230(
          DiagnosticKind230::ResourceImbalance, "facility",
          facility.id, "resource_inbound_milli_units_day", i, 0,
          "resource_inbound_milli_units_day=" +
              std::to_string(facility.resource_inbound_milli_units_day) +
              ":resource_outbound_milli_units_day=" +
              std::to_string(facility.resource_outbound_milli_units_day) +
              ":resource_losses_milli_units_day=" +
              std::to_string(
                  facility.resource_losses_milli_units_day) +
              ":residual=" +
              std::to_string(resource_residual230(facility)) +
              ":expected=resource_inbound_equals_outbound_plus_losses"));
    }
    if (facility.daily_patrol_demand_milli_units >
        facility.daily_patrol_capacity_milli_units) {
      out.push_back(detail::make_diagnostic230(
          DiagnosticKind230::CapacityExceeded, "facility",
          facility.id, "daily_patrol_capacity_milli_units", i, 0,
          "daily_patrol_demand_milli_units=" +
              std::to_string(
                  facility.daily_patrol_demand_milli_units) +
              ":daily_patrol_capacity_milli_units=" +
              std::to_string(
                  facility.daily_patrol_capacity_milli_units)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node230& node : facility.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node230& node = facility.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::DuplicateNodeId, "node",
            facility.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain230& domain :
           detail::node_domains230(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::ParameterOutOfRange, "node",
            facility.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree230(facility, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::IsolatedNode, "node", facility.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name230(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind230::HarbourGate &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=harbour_gate:degree=" +
                std::to_string(degree) +
                ":expected=harbour_gate_degree_one"));
      } else if (node.kind == NodeKind230::DutyOffice &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=duty_office:degree=" +
                std::to_string(degree) +
                ":expected=scheduling_degree_at_least_two"));
      }
      // Net resource transfer sign must agree with the node kind:
      // supply_kiosk >= 0, patrol_bank <= 0, passive
      // exactly 0, sea_bank either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind230::SupplyKiosk &&
          node.kind != NodeKind230::PatrolBank &&
          node.kind != NodeKind230::SeaBank;
      if ((node.kind == NodeKind230::SupplyKiosk &&
           node.net_resource_transfer_milli_units_day < 0) ||
          (node.kind == NodeKind230::PatrolBank &&
           node.net_resource_transfer_milli_units_day > 0) ||
          (passive && node.net_resource_transfer_milli_units_day != 0)) {
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::TopologyConflict, "node",
            facility.id, node.id + ":net_resource_transfer_milli_units_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name230(node.kind) +
                ":net_resource_transfer_milli_units_day=" +
                std::to_string(node.net_resource_transfer_milli_units_day) +
                ":expected=net_transfer_sign_matches_kind"));
      }
      if (node.net_resource_transfer_milli_units_day >
              node.scheduling_capacity_milli_units_day ||
          node.net_resource_transfer_milli_units_day <
              -node.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::CapacityExceeded, "node",
            facility.id, node.id + ":scheduling_capacity_milli_units_day",
            i, s,
            "node=" + node.id + ":net_resource_transfer_milli_units_day=" +
                std::to_string(node.net_resource_transfer_milli_units_day) +
                ":scheduling_capacity_milli_units_day=" +
                std::to_string(node.scheduling_capacity_milli_units_day)));
      }
      if (node.kind != NodeKind230::SeaBank &&
          (node.assigned_officers_milli_units != 0 ||
           node.officer_capacity_milli_units != 0)) {
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::TopologyConflict, "node",
            facility.id, node.id + ":assigned_officers_milli_units",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name230(node.kind) +
                ":assigned_officers_milli_units=" +
                std::to_string(node.assigned_officers_milli_units) +
                ":officer_capacity_milli_units=" +
                std::to_string(
                    node.officer_capacity_milli_units) +
                ":expected=sea_bank_node_only"));
      }
      if (node.kind == NodeKind230::SeaBank &&
          node.net_resource_transfer_milli_units_day != 0 &&
          node.officer_capacity_milli_units == 0) {
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::TopologyConflict, "node",
            facility.id, node.id + ":officer_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":kind=sea_bank:net_resource_transfer_milli_units_day=" +
                std::to_string(node.net_resource_transfer_milli_units_day) +
                ":officer_capacity_milli_units=0"
                ":expected=officer_capacity_for_net_transfer"));
      }
      if (node.assigned_officers_milli_units >
          node.officer_capacity_milli_units) {
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::CapacityExceeded, "node",
            facility.id, node.id + ":officer_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":assigned_officers_milli_units=" +
                std::to_string(node.assigned_officers_milli_units) +
                ":officer_capacity_milli_units=" +
                std::to_string(
                    node.officer_capacity_milli_units)));
      }
      // SeaCategory definition agreement, congestion,
      // officer_saturation and temperature window. Only
      // sea_bank / patrol_bank author a ocean category.
      const bool authoring =
          node.kind == NodeKind230::SeaBank ||
          node.kind == NodeKind230::PatrolBank;
      if ((authoring && node.sea_category == SeaCategory230::Empty) ||
          (!authoring && node.sea_category != SeaCategory230::Empty) ||
          (authoring &&
           (node.patrol_stage_milli < 1000 ||
            node.scheduling_need_milli_units_day <= 0 ||
            node.officer_need_milli_units_day <= 0)) ||
          (!authoring &&
           (node.patrol_stage_milli != 0 ||
            node.scheduling_need_milli_units_day != 0 ||
            node.officer_need_milli_units_day != 0))) {
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::TopologyConflict, "node",
            facility.id, node.id + ":sea_category", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name230(node.kind) +
                ":sea_category=" + sea_category_name230(node.sea_category) +
                ":patrol_stage_milli=" +
                std::to_string(node.patrol_stage_milli) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":officer_need_milli_units_day=" +
                std::to_string(
                    node.officer_need_milli_units_day) +
                ":expected=sea_category_definition_matches_kind"));
      }
      if (authoring && node.sea_category != SeaCategory230::Empty &&
          node.scheduling_need_milli_units_day > 0 &&
          node.patrol_readiness_share_milli_permille <
              node.scheduling_need_milli_units_day *
                  kCongestionPerSchedulingNeed230) {
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::CongestionRisk, "node", facility.id,
            node.id + ":patrol_readiness_share_milli_permille", i, s,
            "node=" + node.id +
                ":sea_category=" + sea_category_name230(node.sea_category) +
                ":patrol_readiness_share_milli_permille=" +
                std::to_string(
                    node.patrol_readiness_share_milli_permille) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":expected=patrol_readiness_share_at_least_twenty_per_"
                "scheduling_need"));
      }
      // OfficerSaturation: assigned officers above 900 permille
      // of officer capacity; rescue_response sea_category and
      // marine_reserve_station facilities are exempt.
      if (node.kind == NodeKind230::SeaBank &&
          node.sea_category != SeaCategory230::Empty &&
          node.sea_category != SeaCategory230::RescueResponse &&
          facility.kind != FacilityKind230::MarineReserveStation &&
          node.officer_capacity_milli_units > 0 &&
          node.assigned_officers_milli_units * 1000 >
              kOfficerSaturationOccupancyPermille230 *
                  node.officer_capacity_milli_units) {
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::OfficerSaturationRisk, "node", facility.id,
            node.id + ":assigned_officers_milli_units", i, s,
            "node=" + node.id +
                ":sea_category=" + sea_category_name230(node.sea_category) +
                ":assigned_officers_milli_units=" +
                std::to_string(node.assigned_officers_milli_units) +
                ":officer_capacity_milli_units=" +
                std::to_string(
                    node.officer_capacity_milli_units) +
                ":expected=stored_at_most_900_permille_of_"
                "officer_capacity_or_rescue_response_or_"
                "marine_reserve_station_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (authoring && node.sea_category != SeaCategory230::Empty &&
           (facility.temperature_milli_c <
                node.temp_min_milli_c ||
            facility.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::TemperatureConflict, "node",
            facility.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":sea_category=" + sea_category_name230(node.sea_category) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":facility_temperature_milli_c=" +
                std::to_string(facility.temperature_milli_c) +
                ":expected=ambient_inside_sea_category_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link230& link = facility.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::DuplicateLink, "link",
            facility.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature230(link))
               .second) {
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::DuplicateLink, "link",
            facility.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain230& domain :
           detail::link_domains230(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::ParameterOutOfRange, "link",
            facility.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict230(facility, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::TopologyConflict, "link",
            facility.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::scheduling_loss_conflict230(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::SchedulingLossConflict, "link",
            facility.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.scheduling_transfer_milli_units_day >
          link.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::CapacityExceeded, "link",
            facility.id,
            link.id + ":scheduling_capacity_milli_units_day", i, s,
            "link=" + link.id +
                ":scheduling_transfer_milli_units_day=" +
                std::to_string(link.scheduling_transfer_milli_units_day) +
                ":scheduling_capacity_milli_units_day=" +
                std::to_string(
                    link.scheduling_capacity_milli_units_day)));
      }
      const bool from_missing =
          node_ids.find(link.from_node) == node_ids.end();
      const bool to_missing =
          node_ids.find(link.to_node) == node_ids.end();
      if (from_missing || to_missing) {
        out.push_back(detail::make_diagnostic230(
            DiagnosticKind230::DanglingNode, "link",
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
    const std::size_t components = component_count230(facility);
    if (components > 1) {
      out.push_back(detail::make_diagnostic230(
          DiagnosticKind230::DisconnectedComponent, "facility",
          facility.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (facility.nodes.size() > state.max_nodes_per_facility) {
      out.push_back(detail::make_diagnostic230(
          DiagnosticKind230::CapacityExceeded, "facility",
          facility.id, "nodes", i, facility.nodes.size(),
          "nodes=" + std::to_string(facility.nodes.size()) +
              ":max_nodes_per_facility=" +
              std::to_string(state.max_nodes_per_facility)));
    }
    if (facility.links.size() >
        state.max_links_per_facility) {
      out.push_back(detail::make_diagnostic230(
          DiagnosticKind230::CapacityExceeded, "facility",
          facility.id, "links", i, facility.links.size(),
          "links=" +
              std::to_string(facility.links.size()) +
              ":max_links_per_facility=" +
              std::to_string(state.max_links_per_facility)));
    }
    const std::int64_t total = total_length230(facility);
    if (total > state.max_total_length_per_facility) {
      out.push_back(detail::make_diagnostic230(
          DiagnosticKind230::CapacityExceeded, "facility",
          facility.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_facility=" +
              std::to_string(state.max_total_length_per_facility)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count230(const State230& state) {
  return diagnostics230(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, facility_kind conflict, duty_office imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason230(
    const State230& state, const std::string& facility_id) {
  std::size_t rows = 0;
  for (const Facility230& row : state.facilities)
    if (row.id == facility_id) ++rows;
  if (rows > 1) return "DuplicateFacilityId";
  for (const Diagnostic230& diagnostic :
       diagnostics230(state)) {
    if (diagnostic.subject != facility_id) continue;
    if (diagnostic.kind == DiagnosticKind230::EmptyFacilityName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind230::DuplicateFacilityId)
      continue;
    return diagnostic_kind_name230(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct FacilityEvaluation230 {
  std::string facility_id;
  bool known = false;
  bool withheld = true;
  FacilityKind230 kind = FacilityKind230::SeaSurveillanceStation;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t scheduling_count = 0;
  std::size_t supply_kiosk_count = 0;
  std::size_t patrol_bank_count = 0;
  std::size_t sea_bank_count = 0;
  std::int64_t total_net_resource_transfer_milli_units_day = 0;
  std::int64_t total_assigned_officers_milli_units = 0;
  std::int64_t total_officer_capacity_milli_units = 0;
  std::int64_t officer_fill_permille = 0;
  std::int64_t mean_patrol_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::int64_t mean_officer_need_milli_units_day = 0;
  std::size_t distinct_node_kind_count = 0;
  std::size_t distinct_link_kind_count = 0;
  std::size_t distinct_channel_class_count = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_link_scheduling_transfer_milli_units_day = 0;
  std::int64_t total_link_scheduling_capacity_milli_units_day = 0;
  std::int64_t mean_service_radius_milli_km = 0;
  std::int64_t mean_leg_count_milli = 0;
  std::int64_t resource_residual_milli_units_day = 0;
  std::int64_t demand_ratio_permille = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t health_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline FacilityEvaluation230 evaluate_facility230(
    const State230& state, const std::string& facility_id) {
  FacilityEvaluation230 evaluation;
  evaluation.facility_id = facility_id;
  const Facility230* facility = state.find_facility(facility_id);
  if (facility == nullptr) {
    evaluation.status = detail::err230(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=UnknownFacility");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = facility->kind;
  evaluation.node_count = distinct_nodes230(*facility).size();
  evaluation.link_count =
      distinct_links230(*facility).size();
  evaluation.component_count = component_count230(*facility);
  evaluation.scheduling_count =
      node_kind_count230(*facility, NodeKind230::DutyOffice);
  evaluation.supply_kiosk_count =
      node_kind_count230(*facility, NodeKind230::SupplyKiosk);
  evaluation.patrol_bank_count =
      node_kind_count230(*facility, NodeKind230::PatrolBank);
  evaluation.sea_bank_count =
      node_kind_count230(*facility, NodeKind230::SeaBank);
  for (const Node230* node : distinct_nodes230(*facility)) {
    evaluation.total_net_resource_transfer_milli_units_day +=
        node->net_resource_transfer_milli_units_day;
    evaluation.total_assigned_officers_milli_units +=
        node->assigned_officers_milli_units;
    evaluation.total_officer_capacity_milli_units +=
        node->officer_capacity_milli_units;
  }
  if (evaluation.total_officer_capacity_milli_units > 0)
    evaluation.officer_fill_permille =
        evaluation.total_assigned_officers_milli_units * 1000 /
        evaluation.total_officer_capacity_milli_units;
  evaluation.mean_patrol_stage_milli =
      mean_patrol_stage230(*facility);
  evaluation.total_scheduling_need_milli_units_day =
      total_scheduling_need230(*facility);
  evaluation.mean_officer_need_milli_units_day =
      mean_officer_need230(*facility);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count230(*facility);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count230(*facility);
  evaluation.distinct_channel_class_count =
      distinct_channel_class_count230(*facility);
  evaluation.total_length_milli_km = total_length230(*facility);
  evaluation.total_link_scheduling_transfer_milli_units_day =
      total_link_scheduling_transfer230(*facility);
  evaluation.total_link_scheduling_capacity_milli_units_day =
      total_link_scheduling_capacity230(*facility);
  evaluation.mean_service_radius_milli_km =
      mean_service_radius230(*facility);
  evaluation.mean_leg_count_milli =
      mean_leg_count230(*facility);
  evaluation.resource_residual_milli_units_day =
      resource_residual230(*facility);
  evaluation.demand_ratio_permille =
      demand_ratio_permille230(*facility);
  evaluation.connectivity_permille =
      connectivity_permille230(*facility);
  evaluation.health_permille = health_permille230(*facility);
  const std::string reason =
      detail::withheld_reason230(state, facility_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err230(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct FacilityRow230 {
  std::string facility_id;
  std::string name;
  std::string kind;
  std::int64_t site_area_milli_m2 = 0;
  std::int64_t patrol_power_milli_kw = 0;
  std::int64_t daily_patrol_demand_milli_units = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t patrol_bank_count = 0;
  std::int64_t mean_patrol_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<FacilityRow230> facility_rows230(
    const State230& state) {
  const std::vector<Diagnostic230> diagnostics =
      diagnostics230(state);
  std::vector<FacilityRow230> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility230& facility = state.facilities[i];
    FacilityRow230 row;
    row.facility_id = facility.id;
    row.name = facility.name;
    row.kind = facility_kind_name230(facility.kind);
    row.site_area_milli_m2 = facility.site_area_milli_m2;
    row.patrol_power_milli_kw = facility.patrol_power_milli_kw;
    row.daily_patrol_demand_milli_units =
        facility.daily_patrol_demand_milli_units;
    row.node_count = distinct_nodes230(facility).size();
    row.link_count = distinct_links230(facility).size();
    row.patrol_bank_count =
        node_kind_count230(facility, NodeKind230::PatrolBank);
    row.mean_patrol_stage_milli =
        mean_patrol_stage230(facility);
    row.connectivity_permille =
        connectivity_permille230(facility);
    row.demand_ratio_permille =
        demand_ratio_permille230(facility);
    row.status = "ok";
    for (const Diagnostic230& diagnostic : diagnostics) {
      if (diagnostic.subject == facility.id &&
          diagnostic.index == i &&
          diagnostic.entity != "facilities") {
        row.status = diagnostic_kind_name230(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(facility.id).second && row.status == "ok")
      row.status = "DuplicateFacilityId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow230 {
  std::string facility_id;
  std::string link_id;
  std::string kind;
  std::string channel_class;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 0;
  std::int64_t service_radius_milli_km = 0;
  std::int64_t scheduling_transfer_milli_units_day = 0;
  std::string status;
};

inline std::vector<LinkRow230> link_rows230(
    const State230& state) {
  const std::vector<Diagnostic230> diagnostics =
      diagnostics230(state);
  std::vector<LinkRow230> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility230& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link230& link = facility.links[s];
      LinkRow230 row;
      row.facility_id = facility.id;
      row.link_id = link.id;
      row.kind = link_kind_name230(link.kind);
      row.channel_class = channel_class_name230(link.channel_class);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.service_radius_milli_km = link.service_radius_milli_km;
      row.scheduling_transfer_milli_units_day = link.scheduling_transfer_milli_units_day;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic230& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name230(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow230 {
  std::string facility_id;
  std::string node_id;
  std::string kind;
  std::string sea_category;
  std::int64_t patrol_stage_milli = 0;
  std::int64_t patrol_readiness_share_milli_permille = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t officer_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow230> node_rows230(
    const State230& state) {
  const std::vector<Diagnostic230> diagnostics =
      diagnostics230(state);
  std::vector<NodeRow230> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility230& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node230& node = facility.nodes[s];
      NodeRow230 row;
      row.facility_id = facility.id;
      row.node_id = node.id;
      row.kind = node_kind_name230(node.kind);
      row.sea_category = sea_category_name230(node.sea_category);
      row.patrol_stage_milli = node.patrol_stage_milli;
      row.patrol_readiness_share_milli_permille =
          node.patrol_readiness_share_milli_permille;
      row.scheduling_need_milli_units_day =
          node.scheduling_need_milli_units_day;
      row.officer_need_milli_units_day =
          node.officer_need_milli_units_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic230& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name230(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary230 {
  std::size_t facility_count = 0;
  std::size_t distinct_facility_count = 0;
  std::size_t node_count = 0;     // distinct facilities/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct facilities (a
  // withheld facility still contributes its authored
  // numbers here, as in road167; the per-facility
  // evaluation is what withholds).
  std::int64_t total_daily_patrol_demand_milli_units = 0;
  std::int64_t mean_daily_patrol_demand_milli_units = 0;
  std::int64_t total_site_area_milli_m2 = 0;
  std::int64_t mean_site_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_resource_outbound_milli_units_day = 0;
  std::int64_t total_resource_inbound_milli_units_day = 0;
  std::int64_t total_resource_losses_milli_units_day = 0;
  std::int64_t total_assigned_officers_milli_units = 0;
  std::int64_t total_officer_capacity_milli_units = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t patrol_bank_count = 0;
  std::size_t sea_bank_count = 0;
  std::int64_t mean_patrol_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::size_t withheld_facility_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t facility_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary230 summary230(const State230& state) {
  Summary230 summary;
  summary.facility_count = state.facilities.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t patrol_stage_sum = 0;
  std::set<std::string> seen;
  for (const Facility230& facility : state.facilities) {
    if (!seen.insert(facility.id).second) continue;
    ++summary.distinct_facility_count;
    summary.node_count += distinct_nodes230(facility).size();
    summary.link_count +=
        distinct_links230(facility).size();
    summary.total_daily_patrol_demand_milli_units +=
        facility.daily_patrol_demand_milli_units;
    summary.total_site_area_milli_m2 +=
        facility.site_area_milli_m2;
    summary.total_length_milli_km += total_length230(facility);
    summary.total_resource_outbound_milli_units_day +=
        facility.resource_outbound_milli_units_day;
    summary.total_resource_inbound_milli_units_day +=
        facility.resource_inbound_milli_units_day;
    summary.total_resource_losses_milli_units_day +=
        facility.resource_losses_milli_units_day;
    for (const Node230* node : distinct_nodes230(facility)) {
      summary.total_assigned_officers_milli_units +=
          node->assigned_officers_milli_units;
      summary.total_officer_capacity_milli_units +=
          node->officer_capacity_milli_units;
    }
    temperature_sum += facility.temperature_milli_c;
    connectivity_sum += connectivity_permille230(facility);
    summary.patrol_bank_count +=
        node_kind_count230(facility, NodeKind230::PatrolBank);
    summary.sea_bank_count +=
        node_kind_count230(facility, NodeKind230::SeaBank);
    summary.total_scheduling_need_milli_units_day +=
        total_scheduling_need230(facility);
    for (const Node230* node : distinct_nodes230(facility))
      if (node->kind == NodeKind230::SeaBank ||
          node->kind == NodeKind230::PatrolBank)
        patrol_stage_sum += node->patrol_stage_milli;
    if (evaluate_facility230(state, facility.id).withheld)
      ++summary.withheld_facility_count;
  }
  if (summary.distinct_facility_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_facility_count);
    summary.mean_daily_patrol_demand_milli_units =
        summary.total_daily_patrol_demand_milli_units / distinct;
    summary.mean_site_area_milli_m2 =
        summary.total_site_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.sea_bank_count +
          summary.patrol_bank_count >
      0)
    summary.mean_patrol_stage_milli =
        patrol_stage_sum /
        static_cast<std::int64_t>(summary.sea_bank_count +
                                  summary.patrol_bank_count);
  const std::vector<Diagnostic230> diagnostics =
      diagnostics230(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic230& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind230::CapacityExceeded)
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
// on its first ocean link (ParameterOutOfRange);
// categoryless_island_station authors an availability
// share under the island_station window
// (FacilityKindConflict); imbalanced_sea_surveillance_station
// authors resource inbound above resource outbound
// plus resource losses (ResourceImbalance);
// dangling_sea_surveillance_station authors a supply link
// into a node that does not
// exist (DanglingNode); disconnected_sea_surveillance_station
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_ocean_center row stands last
// (DuplicateFacilityId). north_ocean_center,
// coastal_sea_surveillance_station, offshore_island_station,
// ridge_ocean_observation_station and marine_reserve_station_site are clean.
// Known total daily patrol demand 380000000
// milli units, mean daily patrol demand 38000000,
// total site area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct facilities; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the availability share
// into the island_station window, rebalances
// resource outbound to resource inbound minus resource losses
// losses, repoints the dangling supply_route at
// the supply_kiosk node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten facilities, 60 nodes, 51 links,
// total length 219001 milli km, total
// resource outbound 390000000 milli units per day,
// mean connectivity 856 permille.
inline State230 make_demo_state230() {
  State230 state;
  state.capacity = 64;
  state.max_nodes_per_facility = 128;
  state.max_links_per_facility = 256;
  state.max_total_length_per_facility = 100000000;

  // Standard six-node / five-link facility:
  // supply_kiosk, sealed_gear_lane, command_bench,
  // patrol_bank, sea_bank (sea_patrol sea_category,
  // established patrol stage),
  // sea_bank and harbour_gate nodes; ocean_route,
  // harbour_road, patrol_route (ocean_route outside
  // patrol_route facility kinds), connector and
  // supply links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, FacilityKind230 kind,
                           std::int64_t service_span,
                           std::int64_t area,
                           std::int64_t patrol_power,
                           std::int64_t demand,
                           std::int64_t capacity,
                           std::int64_t inbound,
                           std::int64_t resource_outbound,
                           std::int64_t resource_losses,
                           std::int64_t availability_window,
                           std::int64_t temperature) {
    Facility230 facility = make_facility230(
        id, id, kind, service_span, area, patrol_power, demand,
        capacity, inbound, resource_outbound, resource_losses, availability_window,
        temperature);
    const bool patrol_route_ok =
        kind == FacilityKind230::SeaSurveillanceStation ||
        kind == FacilityKind230::IslandStation ||
        kind == FacilityKind230::OceanObservationStation ||
        kind == FacilityKind230::SearchRescueCoordinationStation;
    const bool marine_reserve_station = kind == FacilityKind230::MarineReserveStation;
    const std::int64_t share = marine_reserve_station ? 10000 : 20000;
    const std::int64_t scheduling_loss = 1000000 * share / 1000000;
    const ChannelClass230 main_channel_class =
        marine_reserve_station ? ChannelClass230::HeavyOceanDispatch
             : (kind == FacilityKind230::OceanCenter
                    ? ChannelClass230::GearContainer
                    : ChannelClass230::PatrolVessel);
    const ChannelClass230 connector_channel_class =
        marine_reserve_station ? ChannelClass230::HeavyOceanDispatch : ChannelClass230::GearContainer;
    facility.nodes.push_back(make_node230(
        "supply_kiosk_node", "SupplyKiosk", NodeKind230::SupplyKiosk,
        -12000000, 0, service_span, 5000000, 4000000));
    facility.nodes.push_back(make_node230(
        "sealed_gear_lane_node", "SealedGearLane", NodeKind230::SealedGearLane,
        -4000000, 0, service_span, 6000000, 0));
    facility.nodes.push_back(make_node230(
        "command_bench_node", "CommandBench",
        NodeKind230::CommandBench, 0, 0, service_span, 4000000, 0));
    facility.nodes.push_back(make_node230(
        "patrol_bank", "PatrolBank", NodeKind230::PatrolBank, 6000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node230(
        "sea_bank_node", "SeaBank", NodeKind230::SeaBank,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    facility.nodes.push_back(make_node230(
        "harbour_gate_node", "HarbourGate", NodeKind230::HarbourGate, 10000000,
        0, service_span, 1000000, 0));
    facility.links.push_back(make_link230(
        "inbound_resource", "Inbound resource route", LinkKind230::OceanRoute,
        main_channel_class, "supply_kiosk_node", "sealed_gear_lane_node", 12000, 2000,
        70000, service_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link230(
        "harbour_road", "Access link",
        LinkKind230::HarbourRoad,
        marine_reserve_station ? ChannelClass230::HeavyOceanDispatch : ChannelClass230::CrewBoat,
        "sealed_gear_lane_node", "command_bench_node", 2000, 2000, 70000, service_span,
        share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link230(
        "patrol_bank_feed", "PatrolBank feed",
        patrol_route_ok ? LinkKind230::PatrolRoute : LinkKind230::OceanRoute,
        main_channel_class, "command_bench_node", "patrol_bank", 5000, 2000,
        70000, service_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link230(
        "sea_bank_tie", "SeaBank connector", LinkKind230::SeaConnector,
        connector_channel_class, "sealed_gear_lane_node", "sea_bank_node", 3000, 2000,
        70000, service_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link230(
        "harbour_gate_supply_route", "HarbourGate supply link", LinkKind230::SupplyRoute,
        marine_reserve_station ? ChannelClass230::HeavyOceanDispatch
             : (kind == FacilityKind230::OceanCenter
                    ? ChannelClass230::SupplyAccess
                    : ChannelClass230::PatrolVessel),
        "patrol_bank", "harbour_gate_node", 1000, 2000, 70000, service_span,
        share, 1000000, 2000000, scheduling_loss));
    return facility;
  };

  Facility230 north = standard(
      "north_ocean_center", FacilityKind230::OceanCenter, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Facility230 city = standard(
      "coastal_sea_surveillance_station", FacilityKind230::SeaSurveillanceStation, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Facility230 harbor = standard(
      "offshore_island_station", FacilityKind230::IslandStation, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Facility230 ridge = standard(
      "ridge_ocean_observation_station", FacilityKind230::OceanObservationStation, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Facility230 marine_reserve_station_site = standard(
      "marine_reserve_station_site", FacilityKind230::MarineReserveStation, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Facility230 broken = standard(
      "broken_main", FacilityKind230::SeaSurveillanceStation, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Facility230 categoryless = standard(
      "categoryless_island_station", FacilityKind230::IslandStation, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Facility230 imbalanced = standard(
      "imbalanced_sea_surveillance_station", FacilityKind230::SeaSurveillanceStation,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Facility230 dangling = standard(
      "dangling_sea_surveillance_station", FacilityKind230::SeaSurveillanceStation,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link230(
      "ghost_supply_route", "Ghost supply link", LinkKind230::SupplyRoute,
      ChannelClass230::PatrolVessel, "sealed_gear_lane_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Facility230 split = standard(
      "disconnected_sea_surveillance_station", FacilityKind230::SeaSurveillanceStation,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: supply_kiosk/sealed_gear_lane/command_bench and
  // patrol_bank/sea_bank/harbour_gate (the
  // dangling facility carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "patrol_bank";
  split.links[2].to_node = "sea_bank_node";
  split.links[3].from_node = "sea_bank_node";
  split.links[3].to_node = "harbour_gate_node";

  state.facilities.push_back(north);
  state.facilities.push_back(city);
  state.facilities.push_back(harbor);
  state.facilities.push_back(ridge);
  state.facilities.push_back(marine_reserve_station_site);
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
inline bool safe_byte230(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text230(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte230(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text230(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte230(static_cast<unsigned char>(c)))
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
    if (safe_byte230(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines230(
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
inline std::vector<std::string> split_fields230(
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
inline bool field_value230(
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
inline bool parse_u64_230(const std::string& text,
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
inline bool parse_i64_230(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_230(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag230(const std::string& text, bool* out) {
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
inline std::string malformed230(const std::string& where) {
  return err230("Malformed", where);
}
inline bool facility_kind_from230(const std::string& name,
                             FacilityKind230* out) {
  const FacilityKind230 all[] = {
      FacilityKind230::OceanCenter,   FacilityKind230::SeaSurveillanceStation,
      FacilityKind230::IslandStation, FacilityKind230::FishingPortSupervisionStation,
      FacilityKind230::OceanObservationStation,     FacilityKind230::SearchRescueCoordinationStation,
      FacilityKind230::MarineReserveStation,    FacilityKind230::FisheryAdministrationStation};
  for (FacilityKind230 value : all)
    if (name == facility_kind_name230(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from230(const std::string& name,
                              NodeKind230* out) {
  const NodeKind230 all[] = {
      NodeKind230::DutyOffice,    NodeKind230::HarbourGate,
      NodeKind230::CommandBench,      NodeKind230::ReserveStagingYard,
      NodeKind230::SealedGearLane, NodeKind230::SupplyKiosk,
      NodeKind230::PatrolBank,      NodeKind230::SeaBank};
  for (NodeKind230 value : all)
    if (name == node_kind_name230(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from230(const std::string& name,
                                 LinkKind230* out) {
  const LinkKind230 all[] = {
      LinkKind230::OceanRoute, LinkKind230::PatrolRoute,
      LinkKind230::SeaConnector, LinkKind230::HarbourRoad,
      LinkKind230::BackupPatrolRoute,   LinkKind230::SupplyRoute};
  for (LinkKind230 value : all)
    if (name == link_kind_name230(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool channel_class_from230(const std::string& name,
                            ChannelClass230* out) {
  const ChannelClass230 all[] = {
      ChannelClass230::PatrolVessel, ChannelClass230::CrewBoat,
      ChannelClass230::GearContainer,  ChannelClass230::SupplyAccess,
      ChannelClass230::HeavyOceanDispatch,    ChannelClass230::SeaTelemetry};
  for (ChannelClass230 value : all)
    if (name == channel_class_name230(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool sea_category_from230(const std::string& name,
                         SeaCategory230* out) {
  const SeaCategory230 all[] = {
      SeaCategory230::Empty,   SeaCategory230::SeaPatrol,
      SeaCategory230::RescueResponse,     SeaCategory230::HabitatRestoration,
      SeaCategory230::AquacultureTending,  SeaCategory230::FisheryEnforcement,
      SeaCategory230::FishingHarvest, SeaCategory230::SeaProduct};
  for (SeaCategory230 value : all)
    if (name == sea_category_name230(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link230(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed230(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_230(link.substr(prefix.size()), &parsed)) {
    *error = malformed230(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed230(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize230(const State230& state) {
  std::string out = "weftforge-ocean230 1\n";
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
  for (const Facility230& facility : state.facilities) {
    out += "facility id=" + facility.id;
    out += " name=" + detail::encode_text230(facility.name);
    out += " facility_kind=";
    out += facility_kind_name230(facility.kind);
    out += " service_span_milli_km=" +
           std::to_string(facility.service_span_milli_km);
    out += " site_area_milli_m2=" +
           std::to_string(facility.site_area_milli_m2);
    out += " patrol_power_milli_kw=" +
           std::to_string(facility.patrol_power_milli_kw);
    out += " daily_patrol_demand_milli_units=" +
           std::to_string(facility.daily_patrol_demand_milli_units);
    out += " daily_patrol_capacity_milli_units=" +
           std::to_string(
               facility.daily_patrol_capacity_milli_units);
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
    for (const Node230& node : facility.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text230(node.name);
      out += " kind=";
      out += node_kind_name230(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " patrol_readiness_share_milli_permille=" +
             std::to_string(node.patrol_readiness_share_milli_permille);
      out += " scheduling_capacity_milli_units_day=" +
             std::to_string(node.scheduling_capacity_milli_units_day);
      out += " net_resource_transfer_milli_units_day=" +
             std::to_string(node.net_resource_transfer_milli_units_day);
      out += " assigned_officers_milli_units=" +
             std::to_string(node.assigned_officers_milli_units);
      out += " officer_capacity_milli_units=" +
             std::to_string(node.officer_capacity_milli_units);
      out += " sea_category=";
      out += sea_category_name230(node.sea_category);
      out += " patrol_stage_milli=" +
             std::to_string(node.patrol_stage_milli);
      out += " scheduling_need_milli_units_day=" +
             std::to_string(node.scheduling_need_milli_units_day);
      out += " officer_need_milli_units_day=" +
             std::to_string(
                 node.officer_need_milli_units_day);
      out += " temp_min_milli_c=" +
             std::to_string(node.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(node.temp_max_milli_c);
      out += "\n";
    }
    for (const Link230& link : facility.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text230(link.name);
      out += " kind=";
      out += link_kind_name230(link.kind);
      out += " channel_class=";
      out += channel_class_name230(link.channel_class);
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
      out += " scheduling_transfer_milli_units_day=" +
             std::to_string(link.scheduling_transfer_milli_units_day);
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
inline std::string deserialize230(const std::string& text,
                                  State230* target) {
  if (target == nullptr)
    return detail::err230("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines230(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-ocean230 1")
    return detail::malformed230("header");
  State230 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields230(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value230(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value230(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value230(fields, 3,
                                "max_nodes_per_facility",
                                &max_nodes) ||
        !detail::field_value230(fields, 4,
                                "max_links_per_facility",
                                &max_links) ||
        !detail::field_value230(
            fields, 5, "max_total_length_per_facility",
            &max_length))
      return detail::malformed230("settings");
    bool authored_only = false;
    if (!detail::parse_flag230(authored, &authored_only))
      return detail::malformed230("settings_authored_only");
    if (!authored_only)
      return detail::err230("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_230(capacity, &parsed) ||
        parsed > kMaxFacilitys230)
      return detail::malformed230("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_230(max_nodes, &parsed) ||
        parsed > kMaxNodesPerFacility230)
      return detail::malformed230("settings_max_nodes");
    candidate.max_nodes_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_230(max_links, &parsed) ||
        parsed > kMaxLinksPerFacility230)
      return detail::malformed230("settings_max_links");
    candidate.max_links_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_230(
            max_length, &candidate.max_total_length_per_facility))
      return detail::malformed230("settings_max_length");
  }
  std::size_t facility_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link230(next(), "facilities",
                                     kMaxFacilitys230,
                                     &facility_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < facility_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields230(next());
    if (fields.size() != 16 || fields[0] != "facility")
      return detail::malformed230("facility_shape");
    Facility230 facility;
    std::string value;
    if (!detail::field_value230(fields, 1, "id", &facility.id))
      return detail::malformed230("facility_id_field");
    if (!detail::field_value230(fields, 2, "name", &value) ||
        !detail::decode_text230(value, &facility.name))
      return detail::malformed230("facility_name_escape");
    if (!detail::field_value230(fields, 3, "facility_kind",
                                &value) ||
        !detail::facility_kind_from230(value, &facility.kind))
      return detail::malformed230("facility_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value230(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_230(value, out);
    };
    if (!number(4, "service_span_milli_km",
                &facility.service_span_milli_km))
      return detail::malformed230("facility_service_span");
    if (!number(5, "site_area_milli_m2",
                &facility.site_area_milli_m2))
      return detail::malformed230("facility_site_area");
    if (!number(6, "patrol_power_milli_kw",
                &facility.patrol_power_milli_kw))
      return detail::malformed230("facility_annual_patrol_power");
    if (!number(7, "daily_patrol_demand_milli_units",
                &facility.daily_patrol_demand_milli_units))
      return detail::malformed230("facility_daily_patrol_demand");
    if (!number(8, "daily_patrol_capacity_milli_units",
                &facility.daily_patrol_capacity_milli_units))
      return detail::malformed230("facility_daily_patrol_capacity");
    if (!number(9, "resource_inbound_milli_units_day",
                &facility.resource_inbound_milli_units_day))
      return detail::malformed230("facility_resource_inbound");
    if (!number(10, "resource_outbound_milli_units_day",
                &facility.resource_outbound_milli_units_day))
      return detail::malformed230("facility_resource_outbound");
    if (!number(11, "resource_losses_milli_units_day",
                &facility.resource_losses_milli_units_day))
      return detail::malformed230("facility_resource_losses");
    if (!number(12, "availability_share_milli_permille",
                &facility.availability_share_milli_permille))
      return detail::malformed230("facility_availability_share");
    if (!number(13, "temperature_milli_c",
                &facility.temperature_milli_c))
      return detail::malformed230("facility_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value230(fields, 14, "nodes", &value) ||
        !detail::parse_u64_230(value, &node_count) ||
        node_count > kMaxNodesPerFacility230)
      return detail::malformed230("facility_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value230(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_230(value, &link_count) ||
        link_count > kMaxLinksPerFacility230)
      return detail::malformed230("facility_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields230(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed230("node_shape");
      Node230 node;
      if (!detail::field_value230(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed230("node_id_field");
      if (!detail::field_value230(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text230(value, &node.name))
        return detail::malformed230("node_name_escape");
      if (!detail::field_value230(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from230(value, &node.kind))
        return detail::malformed230("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value230(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_230(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed230("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed230("node_y");
      if (!node_number(6, "patrol_readiness_share_milli_permille",
                       &node.patrol_readiness_share_milli_permille))
        return detail::malformed230("node_patrol_readiness_share");
      if (!node_number(7, "scheduling_capacity_milli_units_day",
                       &node.scheduling_capacity_milli_units_day))
        return detail::malformed230("node_scheduling_capacity");
      if (!node_number(8, "net_resource_transfer_milli_units_day",
                       &node.net_resource_transfer_milli_units_day))
        return detail::malformed230("node_net_transfer");
      if (!node_number(9, "assigned_officers_milli_units",
                       &node.assigned_officers_milli_units))
        return detail::malformed230("node_assigned_officers");
      if (!node_number(10, "officer_capacity_milli_units",
                       &node.officer_capacity_milli_units))
        return detail::malformed230("node_officer_capacity");
      if (!detail::field_value230(node_fields, 11, "sea_category",
                                  &value) ||
          !detail::sea_category_from230(value, &node.sea_category))
        return detail::malformed230("node_sea_category");
      if (!node_number(12, "patrol_stage_milli",
                       &node.patrol_stage_milli))
        return detail::malformed230("node_patrol_stage");
      if (!node_number(13, "scheduling_need_milli_units_day",
                       &node.scheduling_need_milli_units_day))
        return detail::malformed230("node_scheduling_need");
      if (!node_number(14, "officer_need_milli_units_day",
                       &node.officer_need_milli_units_day))
        return detail::malformed230("node_officer_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed230("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed230("node_temp_max");
      facility.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields230(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed230("link_shape");
      Link230 link;
      if (!detail::field_value230(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed230("link_id_field");
      if (!detail::field_value230(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text230(value, &link.name))
        return detail::malformed230("link_name_escape");
      if (!detail::field_value230(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from230(value, &link.kind))
        return detail::malformed230("link_kind");
      if (!detail::field_value230(link_fields, 4, "channel_class",
                                  &value) ||
          !detail::channel_class_from230(value, &link.channel_class))
        return detail::malformed230("link_channel_class");
      if (!detail::field_value230(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed230("link_from_node_field");
      if (!detail::field_value230(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed230("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value230(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_230(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed230("link_length");
      if (!link_number(8, "leg_count_milli",
                          &link.leg_count_milli))
        return detail::malformed230("link_leg_count");
      if (!link_number(9, "crew_capacity_milli_persons",
                          &link.crew_capacity_milli_persons))
        return detail::malformed230("link_section");
      if (!link_number(10, "service_radius_milli_km",
                          &link.service_radius_milli_km))
        return detail::malformed230("link_pressure_rating");
      if (!link_number(11, "scheduling_loss_share_milli_permille",
                          &link.scheduling_loss_share_milli_permille))
        return detail::malformed230("link_scheduling_loss_share");
      if (!link_number(12, "scheduling_transfer_milli_units_day",
                          &link.scheduling_transfer_milli_units_day))
        return detail::malformed230("link_transfer");
      if (!link_number(13, "scheduling_capacity_milli_units_day",
                          &link.scheduling_capacity_milli_units_day))
        return detail::malformed230("link_scheduling_capacity");
      if (!link_number(14, "scheduling_loss_milli_units_day",
                          &link.scheduling_loss_milli_units_day))
        return detail::malformed230("link_scheduling_loss");
      facility.links.push_back(link);
    }
    candidate.facilities.push_back(facility);
  }
  if (next() != "end") return detail::malformed230("missing_end");
  if (at != links.size()) return detail::malformed230("trailing");
  const std::string error = validate_state230(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity230(
    const Diagnostic230& diagnostic) {
  return std::string(diagnostic_kind_name230(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit230(State230* state,
                             State230 candidate) {
  const std::string error = validate_state230(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic230& diagnostic : diagnostics230(*state))
    ++before[diagnostic_identity230(diagnostic)];
  for (const Diagnostic230& diagnostic :
       diagnostics230(candidate)) {
    const std::string identity =
        diagnostic_identity230(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err230("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Facility230* mutable_facility230(State230* state,
                                      const std::string& id) {
  for (Facility230& facility : state->facilities)
    if (facility.id == id) return &facility;
  return nullptr;
}
inline Node230* mutable_node230(Facility230* facility,
                                const std::string& node_id) {
  for (Node230& node : facility->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link230* mutable_link230(
    Facility230* facility, const std::string& link_id) {
  for (Link230& link : facility->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string facility_unknown230(const std::string& id) {
  return err230("FacilityUnknown", "facility=" + id);
}
inline std::string node_unknown230(const std::string& id,
                                   const std::string& node_id) {
  return err230("NodeUnknown",
                "facility=" + id + ":node=" + node_id);
}
inline std::string link_unknown230(
    const std::string& id, const std::string& link_id) {
  return err230("LinkUnknown",
                "facility=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_facility230(State230* state,
                                  const Facility230& facility) {
  if (state == nullptr)
    return detail::err230("NullTarget", "add_facility");
  State230 candidate = *state;
  candidate.facilities.push_back(facility);
  return detail::commit230(state, std::move(candidate));
}

inline std::string remove_facility230(State230* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err230("NullTarget", "remove_facility");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown230(id);
  State230 candidate = *state;
  candidate.facilities.erase(
      std::remove_if(candidate.facilities.begin(),
                     candidate.facilities.end(),
                     [&id](const Facility230& facility) {
                       return facility.id == id;
                     }),
      candidate.facilities.end());
  return detail::commit230(state, std::move(candidate));
}

inline std::string rename_facility_id230(
    State230* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err230("NullTarget", "rename_facility_id");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown230(id);
  State230 candidate = *state;
  detail::mutable_facility230(&candidate, id)->id = new_id;
  return detail::commit230(state, std::move(candidate));
}

inline std::string set_facility_name230(State230* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err230("NullTarget", "set_facility_name");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown230(id);
  State230 candidate = *state;
  detail::mutable_facility230(&candidate, id)->name = name;
  return detail::commit230(state, std::move(candidate));
}

// Facility kind and every facility parameter atomically,
// so no intermediate FacilityKindConflict or
// ResourceImbalance is created.
inline std::string set_facility_params230(
    State230* state, const std::string& id, FacilityKind230 kind,
    std::int64_t service_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t patrol_power_milli_kw,
    std::int64_t daily_patrol_demand_milli_units,
    std::int64_t daily_patrol_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err230("NullTarget", "set_facility_params");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown230(id);
  State230 candidate = *state;
  Facility230* facility = detail::mutable_facility230(&candidate, id);
  facility->kind = kind;
  facility->service_span_milli_km = service_span_milli_km;
  facility->site_area_milli_m2 = site_area_milli_m2;
  facility->patrol_power_milli_kw = patrol_power_milli_kw;
  facility->daily_patrol_demand_milli_units =
      daily_patrol_demand_milli_units;
  facility->daily_patrol_capacity_milli_units =
      daily_patrol_capacity_milli_units;
  facility->resource_inbound_milli_units_day = resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day = resource_outbound_milli_units_day;
  facility->resource_losses_milli_units_day =
      resource_losses_milli_units_day;
  facility->availability_share_milli_permille =
      availability_share_milli_permille;
  facility->temperature_milli_c = temperature_milli_c;
  return detail::commit230(state, std::move(candidate));
}

inline std::string add_node230(State230* state,
                               const std::string& facility_id,
                               const Node230& node) {
  if (state == nullptr)
    return detail::err230("NullTarget", "add_node");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown230(facility_id);
  State230 candidate = *state;
  detail::mutable_facility230(&candidate, facility_id)
      ->nodes.push_back(node);
  return detail::commit230(state, std::move(candidate));
}

inline std::string remove_node230(State230* state,
                                  const std::string& facility_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err230("NullTarget", "remove_node");
  const Facility230* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown230(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown230(facility_id, node_id);
  State230 candidate = *state;
  Facility230* target =
      detail::mutable_facility230(&candidate, facility_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node230& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit230(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same facility, in the
// same candidate.
inline std::string rename_node_id230(
    State230* state, const std::string& facility_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err230("NullTarget", "rename_node_id");
  const Facility230* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown230(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown230(facility_id, node_id);
  State230 candidate = *state;
  Facility230* target =
      detail::mutable_facility230(&candidate, facility_id);
  detail::mutable_node230(target, node_id)->id = new_id;
  for (Link230& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit230(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node230(State230* state,
                               const std::string& facility_id,
                               const Node230& node) {
  if (state == nullptr)
    return detail::err230("NullTarget", "set_node");
  const Facility230* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown230(facility_id);
  if (facility->find_node(node.id) == nullptr)
    return detail::node_unknown230(facility_id, node.id);
  State230 candidate = *state;
  *detail::mutable_node230(
      detail::mutable_facility230(&candidate, facility_id),
      node.id) = node;
  return detail::commit230(state, std::move(candidate));
}

inline std::string add_link230(State230* state,
                                  const std::string& facility_id,
                                  const Link230& link) {
  if (state == nullptr)
    return detail::err230("NullTarget", "add_link");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown230(facility_id);
  State230 candidate = *state;
  detail::mutable_facility230(&candidate, facility_id)
      ->links.push_back(link);
  return detail::commit230(state, std::move(candidate));
}

inline std::string remove_link230(
    State230* state, const std::string& facility_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err230("NullTarget", "remove_link");
  const Facility230* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown230(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown230(facility_id, link_id);
  State230 candidate = *state;
  Facility230* target =
      detail::mutable_facility230(&candidate, facility_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link230& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit230(state, std::move(candidate));
}

inline std::string rename_link_id230(
    State230* state, const std::string& facility_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err230("NullTarget", "rename_link_id");
  const Facility230* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown230(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown230(facility_id, link_id);
  State230 candidate = *state;
  detail::mutable_link230(
      detail::mutable_facility230(&candidate, facility_id),
      link_id)
      ->id = new_id;
  return detail::commit230(state, std::move(candidate));
}

// Kind, channel_class, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or SchedulingLossConflict is
// created.
inline std::string set_link230(State230* state,
                                  const std::string& facility_id,
                                  const Link230& link) {
  if (state == nullptr)
    return detail::err230("NullTarget", "set_link");
  const Facility230* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown230(facility_id);
  if (facility->find_link(link.id) == nullptr)
    return detail::link_unknown230(facility_id, link.id);
  State230 candidate = *state;
  *detail::mutable_link230(
      detail::mutable_facility230(&candidate, facility_id),
      link.id) = link;
  return detail::commit230(state, std::move(candidate));
}

inline std::string swap_link230(State230* state,
                                   const std::string& facility_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err230("NullTarget", "swap_link");
  const Facility230* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown230(facility_id);
  if (facility->find_link(first_id) == nullptr)
    return detail::link_unknown230(facility_id, first_id);
  if (facility->find_link(second_id) == nullptr)
    return detail::link_unknown230(facility_id, second_id);
  State230 candidate = *state;
  Facility230* target =
      detail::mutable_facility230(&candidate, facility_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit230(state, std::move(candidate));
}

inline std::string set_capacity230(State230* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err230("NullTarget", "set_capacity");
  State230 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit230(state, std::move(candidate));
}

inline std::string set_limits230(
    State230* state, std::size_t max_nodes_per_facility,
    std::size_t max_links_per_facility,
    std::int64_t max_total_length_per_facility) {
  if (state == nullptr)
    return detail::err230("NullTarget", "set_limits");
  State230 candidate = *state;
  candidate.max_nodes_per_facility = max_nodes_per_facility;
  candidate.max_links_per_facility = max_links_per_facility;
  candidate.max_total_length_per_facility =
      max_total_length_per_facility;
  return detail::commit230(state, std::move(candidate));
}

inline std::string load_demo230(State230* state) {
  if (state == nullptr)
    return detail::err230("NullTarget", "load_demo");
  State230 candidate = make_demo_state230();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear230(State230* state) {
  if (state == nullptr)
    return detail::err230("NullTarget", "clear");
  State230 candidate = *state;
  candidate.facilities.clear();
  return detail::commit230(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a facility_kind clamp unbalancing duty_office, a
// link clamp breaking loss time, a connector
// landing on an harbour_gate) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* facility_field230(
    Facility230* facility, const std::string& field) {
  if (field == "service_span_milli_km")
    return &facility->service_span_milli_km;
  if (field == "site_area_milli_m2")
    return &facility->site_area_milli_m2;
  if (field == "patrol_power_milli_kw")
    return &facility->patrol_power_milli_kw;
  if (field == "daily_patrol_demand_milli_units")
    return &facility->daily_patrol_demand_milli_units;
  if (field == "daily_patrol_capacity_milli_units")
    return &facility->daily_patrol_capacity_milli_units;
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
inline std::int64_t* node_field230(Node230* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "patrol_readiness_share_milli_permille")
    return &node->patrol_readiness_share_milli_permille;
  if (field == "scheduling_capacity_milli_units_day")
    return &node->scheduling_capacity_milli_units_day;
  if (field == "net_resource_transfer_milli_units_day")
    return &node->net_resource_transfer_milli_units_day;
  if (field == "assigned_officers_milli_units")
    return &node->assigned_officers_milli_units;
  if (field == "officer_capacity_milli_units")
    return &node->officer_capacity_milli_units;
  if (field == "patrol_stage_milli")
    return &node->patrol_stage_milli;
  if (field == "scheduling_need_milli_units_day")
    return &node->scheduling_need_milli_units_day;
  if (field == "officer_need_milli_units_day")
    return &node->officer_need_milli_units_day;
  if (field == "temp_min_milli_c")
    return &node->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &node->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* link_field230(
    Link230* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "leg_count_milli")
    return &link->leg_count_milli;
  if (field == "crew_capacity_milli_persons") return &link->crew_capacity_milli_persons;
  if (field == "service_radius_milli_km")
    return &link->service_radius_milli_km;
  if (field == "scheduling_loss_share_milli_permille")
    return &link->scheduling_loss_share_milli_permille;
  if (field == "scheduling_transfer_milli_units_day")
    return &link->scheduling_transfer_milli_units_day;
  if (field == "scheduling_capacity_milli_units_day")
    return &link->scheduling_capacity_milli_units_day;
  if (field == "scheduling_loss_milli_units_day")
    return &link->scheduling_loss_milli_units_day;
  return nullptr;
}
// Rebalance authored sea_category exactly: resource outbound
// use takes resource inbound minus resource losses;
// resource losses above resource inbound are trimmed to
// resource inbound with zero resource outbound.
inline void rebalance_sea_category230(Facility230* facility) {
  facility->resource_inbound_milli_units_day = clamp230(
      facility->resource_inbound_milli_units_day, 0,
      kMaxSeaCategoryMilliUnitsDay230);
  facility->resource_losses_milli_units_day = clamp230(
      facility->resource_losses_milli_units_day, 0,
      kMaxSeaCategoryMilliUnitsDay230);
  if (facility->resource_losses_milli_units_day >
      facility->resource_inbound_milli_units_day)
    facility->resource_losses_milli_units_day =
        facility->resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day =
      facility->resource_inbound_milli_units_day -
      facility->resource_losses_milli_units_day;
}
// Clamp the facility_kind-window fields into the
// window, rebalance sea_category, raise daily capacity
// to the authored daily demand and raise link
// service radiuss to a raised facility
// length,
// so a facility heal creates no FacilityKindConflict,
// ResourceImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_facility230(Facility230* facility) {
  const FacilityKindRange230 range =
      facility_kind_range230(facility->kind);
  facility->site_area_milli_m2 = clamp230(
      facility->site_area_milli_m2, range.area_lo,
      range.area_hi);
  facility->patrol_power_milli_kw = clamp230(
      facility->patrol_power_milli_kw, range.patrol_power_lo,
      range.patrol_power_hi);
  facility->availability_share_milli_permille = clamp230(
      facility->availability_share_milli_permille, range.availability_window_lo,
      range.availability_window_hi);
  facility->service_span_milli_km = clamp230(
      facility->service_span_milli_km, range.length_lo,
      range.length_hi);
  facility->temperature_milli_c = clamp230(
      facility->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_sea_category230(facility);
  if (facility->daily_patrol_demand_milli_units >
      facility->daily_patrol_capacity_milli_units) {
    facility->daily_patrol_capacity_milli_units =
        std::min<std::int64_t>(
            kMaxDailyPatrolMilliUnits230,
            facility->daily_patrol_demand_milli_units);
    if (facility->daily_patrol_demand_milli_units >
        facility->daily_patrol_capacity_milli_units)
      facility->daily_patrol_demand_milli_units =
          facility->daily_patrol_capacity_milli_units;
  }
  for (Link230& link : facility->links)
    if (link.service_radius_milli_km >= 0 &&
        link.service_radius_milli_km <
            facility->service_span_milli_km)
      link.service_radius_milli_km =
          facility->service_span_milli_km;
  // Widen sea_category temperature windows to the
  // settled ambient temperature so a facility heal
  // creates no TemperatureConflict.
  for (Node230& node : facility->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if ((node.kind == NodeKind230::SeaBank ||
         node.kind == NodeKind230::PatrolBank) &&
        node.sea_category != SeaCategory230::Empty) {
      if (facility->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = facility->temperature_milli_c;
      if (facility->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = facility->temperature_milli_c;
    }
  }
}
// Settle a node net resource transfer / sea_bank / sea_category
// state: clamp domains, net resource transfer sign matches
// the kind, net resource transfer within scheduling capacity,
// assigned officers only on a sea_bank node and
// never above sea_bank capacity, sea-category definition
// matches the kind, patrol_readiness_share settled out
// of congestion and officer_saturation, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// CongestionRisk, OfficerSaturationRisk or
// TemperatureConflict.
inline void settle_node230(
    Node230* node,
    FacilityKind230 facility_kind =
        FacilityKind230::SeaSurveillanceStation) {
  node->x_milli_m = clamp230(node->x_milli_m,
                            -kMaxCoordinateMilliM230,
                            kMaxCoordinateMilliM230);
  node->y_milli_m = clamp230(node->y_milli_m,
                            -kMaxCoordinateMilliM230,
                            kMaxCoordinateMilliM230);
  node->patrol_readiness_share_milli_permille = clamp230(
      node->patrol_readiness_share_milli_permille,
      kMinPatrolReadinessShareMilliPermille230,
      kMaxPatrolReadinessShareMilliPermille230);
  node->scheduling_capacity_milli_units_day = clamp230(
      node->scheduling_capacity_milli_units_day, 0,
      kMaxNodeLineCapacityMilliUnitsDay230);
  node->net_resource_transfer_milli_units_day = clamp230(
      node->net_resource_transfer_milli_units_day, -kMaxNetResourceTransferMilliUnitsDay230,
      kMaxNetResourceTransferMilliUnitsDay230);
  node->assigned_officers_milli_units = clamp230(
      node->assigned_officers_milli_units, 0,
      kMaxOccupiedOfficerMilliUnits230);
  node->officer_capacity_milli_units = clamp230(
      node->officer_capacity_milli_units, 0,
      kMaxOccupiedOfficerMilliUnits230);
  if (node->kind == NodeKind230::SupplyKiosk &&
      node->net_resource_transfer_milli_units_day < 0)
    node->net_resource_transfer_milli_units_day = 0;
  if (node->kind == NodeKind230::PatrolBank &&
      node->net_resource_transfer_milli_units_day > 0)
    node->net_resource_transfer_milli_units_day = 0;
  if (node->kind != NodeKind230::SupplyKiosk &&
      node->kind != NodeKind230::PatrolBank &&
      node->kind != NodeKind230::SeaBank)
    node->net_resource_transfer_milli_units_day = 0;
  node->net_resource_transfer_milli_units_day = clamp230(
      node->net_resource_transfer_milli_units_day, -node->scheduling_capacity_milli_units_day,
      node->scheduling_capacity_milli_units_day);
  if (node->kind != NodeKind230::SeaBank) {
    node->assigned_officers_milli_units = 0;
    node->officer_capacity_milli_units = 0;
  } else {
    if (node->officer_capacity_milli_units <
        node->assigned_officers_milli_units)
      node->officer_capacity_milli_units =
          node->assigned_officers_milli_units;
    if (node->net_resource_transfer_milli_units_day != 0 &&
        node->officer_capacity_milli_units == 0)
      node->officer_capacity_milli_units =
          node->net_resource_transfer_milli_units_day > 0
              ? node->net_resource_transfer_milli_units_day
              : -node->net_resource_transfer_milli_units_day;
  }
  node->patrol_stage_milli = clamp230(
      node->patrol_stage_milli, 0, kMaxHandlingStageMilli230);
  node->scheduling_need_milli_units_day = clamp230(
      node->scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay230);
  node->officer_need_milli_units_day = clamp230(
      node->officer_need_milli_units_day, 0,
      kMaxOfficerNeedMilliUnitsDay230);
  node->temp_min_milli_c = clamp230(
      node->temp_min_milli_c, kMinTemperatureMilliC230,
      kMaxTemperatureMilliC230);
  node->temp_max_milli_c = clamp230(
      node->temp_max_milli_c, kMinTemperatureMilliC230,
      kMaxTemperatureMilliC230);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind230::SeaBank ||
      node->kind == NodeKind230::PatrolBank) {
    if (node->sea_category == SeaCategory230::Empty)
      node->sea_category = SeaCategory230::SeaPatrol;
    if (node->patrol_stage_milli < 1000)
      node->patrol_stage_milli = 3000;
    if (node->scheduling_need_milli_units_day <= 0)
      node->scheduling_need_milli_units_day = 5000;
    if (node->officer_need_milli_units_day <= 0)
      node->officer_need_milli_units_day = 8000;
    const std::int64_t congestion_floor =
        node->scheduling_need_milli_units_day *
        kCongestionPerSchedulingNeed230;
    if (node->patrol_readiness_share_milli_permille < congestion_floor)
      node->patrol_readiness_share_milli_permille = congestion_floor;
    if (node->kind == NodeKind230::SeaBank &&
        node->sea_category != SeaCategory230::RescueResponse &&
        facility_kind != FacilityKind230::MarineReserveStation &&
        node->officer_capacity_milli_units > 0 &&
        node->assigned_officers_milli_units * 1000 >
            kOfficerSaturationOccupancyPermille230 *
                node->officer_capacity_milli_units)
      node->assigned_officers_milli_units =
          kOfficerSaturationOccupancyPermille230 *
              node->officer_capacity_milli_units / 1000;
  } else {
    node->sea_category = SeaCategory230::Empty;
    node->patrol_stage_milli = 0;
    node->scheduling_need_milli_units_day = 0;
    node->officer_need_milli_units_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// harbour_gate), excluding the given id; "" when none.
inline std::string anchor_node230(const Facility230& facility,
                                  const std::string& exclude) {
  for (const Node230* node : distinct_nodes230(facility))
    if (node->id != exclude &&
        node->kind != NodeKind230::HarbourGate)
      return node->id;
  return "";
}
inline std::string unique_link_id230(
    const Facility230& facility, const std::string& base) {
  if (facility.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id230(
    const Facility230& facility, const std::string& base) {
  if (facility.find_node(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_node(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / channel_class / facility_kind contradictions
// and settle scheduling_loss on scheduling transfer times scheduling_loss
// share, so a
// link heal creates no TopologyConflict,
// SchedulingLossConflict or CapacityExceeded.
inline void settle_link230(Facility230* facility, Link230* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node230(*facility, link->from_node);
    if (target.empty()) {
      for (const Node230* node : distinct_nodes230(*facility))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id230(*facility, "heal_gate");
      facility->nodes.push_back(make_node230(
          target, "Heal harbour_gate", NodeKind230::HarbourGate, 0, 0,
          facility->service_span_milli_km, 1000000, 0));
    } else {
      Node230* node = mutable_node230(facility, target);
      if (node != nullptr && node->kind == NodeKind230::HarbourGate &&
          node_degree230(*facility, target) >= 1) {
        node->kind = NodeKind230::DutyOffice;
        settle_node230(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind230::PatrolRoute &&
      facility->kind != FacilityKind230::SeaSurveillanceStation &&
      facility->kind != FacilityKind230::IslandStation &&
      facility->kind != FacilityKind230::OceanObservationStation &&
      facility->kind != FacilityKind230::SearchRescueCoordinationStation)
    link->kind = LinkKind230::SeaConnector;
  if (link->channel_class == ChannelClass230::HeavyOceanDispatch &&
      facility->kind != FacilityKind230::MarineReserveStation &&
      facility->kind != FacilityKind230::IslandStation &&
      facility->kind != FacilityKind230::OceanObservationStation)
    link->channel_class = ChannelClass230::PatrolVessel;
  if (facility->kind == FacilityKind230::MarineReserveStation &&
      link->channel_class != ChannelClass230::HeavyOceanDispatch)
    link->channel_class = ChannelClass230::HeavyOceanDispatch;
  link->length_milli_km =
      clamp230(link->length_milli_km, 1, kMaxLengthMilliKm230);
  link->leg_count_milli = clamp230(
      (link->leg_count_milli + 500) / 1000 * 1000,
      kMinLegCountMilli230, kMaxLegCountMilli230);
  link->crew_capacity_milli_persons = clamp230(
      link->crew_capacity_milli_persons,
      kMinCrewCapacityMilliPersons230,
      kMaxCrewCapacityMilliPersons230);
  link->service_radius_milli_km = clamp230(
      link->service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm230);
  std::int64_t rating_cap = kMaxServiceRadiusMilliDm230;
  if (facility->kind == FacilityKind230::FishingPortSupervisionStation)
    rating_cap = kMaxFishingPortSupervisionStationServiceRadiusMilliDm230;
  if (facility->kind == FacilityKind230::FisheryAdministrationStation)
    rating_cap = kMaxFisheryAdministrationStationServiceRadiusMilliDm230;
  if (link->service_radius_milli_km > rating_cap)
    link->service_radius_milli_km = rating_cap;
  if (link->service_radius_milli_km <
          facility->service_span_milli_km &&
      facility->service_span_milli_km <= rating_cap &&
      facility->service_span_milli_km >=
          kMinServiceSpanMilliKm230)
    link->service_radius_milli_km =
        facility->service_span_milli_km;
  link->scheduling_loss_share_milli_permille = clamp230(
      link->scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille230);
  if (facility->kind == FacilityKind230::MarineReserveStation &&
      link->scheduling_loss_share_milli_permille >
          kMaxMarineReserveStationSchedulingLossShareMilliPermille230)
    link->scheduling_loss_share_milli_permille =
        kMaxMarineReserveStationSchedulingLossShareMilliPermille230;
  link->scheduling_transfer_milli_units_day =
      clamp230(link->scheduling_transfer_milli_units_day, 0, kMaxLinkTransferMilliUnitsDay230);
  link->scheduling_capacity_milli_units_day =
      clamp230(link->scheduling_capacity_milli_units_day, 0, kMaxLinkTransferMilliUnitsDay230);
  if (link->scheduling_transfer_milli_units_day > link->scheduling_capacity_milli_units_day)
    link->scheduling_capacity_milli_units_day = link->scheduling_transfer_milli_units_day;
  const Node230* from = facility->find_node(link->from_node);
  const Node230* to = facility->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind230::HarbourRoad &&
        from->kind != NodeKind230::CommandBench &&
        to->kind != NodeKind230::CommandBench)
      link->kind = LinkKind230::SeaConnector;
    if (link->kind == LinkKind230::BackupPatrolRoute &&
        from->kind != NodeKind230::ReserveStagingYard &&
        from->kind != NodeKind230::SealedGearLane &&
        to->kind != NodeKind230::ReserveStagingYard &&
        to->kind != NodeKind230::SealedGearLane)
      link->kind = LinkKind230::SeaConnector;
  }
  link->scheduling_loss_milli_units_day = clamp230(expected_scheduling_loss230(*link), 0,
                                 kMaxSchedulingLossMilliUnitsDay230);
}
// Placeholder connector link between two nodes, authored
// clean for the facility kind (kind, channel_class,
// service radius at service span,
// scheduling_loss settled, transfer
// under capacity, signature new in the facility).
inline Link230 placeholder_connector_link230(
    const Facility230& facility, const std::string& from,
    const std::string& to) {
  ChannelClass230 channel_class = ChannelClass230::PatrolVessel;
  std::int64_t circuits = 2000;
  if (facility.kind == FacilityKind230::MarineReserveStation)
    channel_class = ChannelClass230::HeavyOceanDispatch;
  if (facility.kind == FacilityKind230::FishingPortSupervisionStation) {
    channel_class = ChannelClass230::SupplyAccess;
    circuits = 1000;
  }
  if (facility.kind == FacilityKind230::FisheryAdministrationStation) {
    channel_class = ChannelClass230::SeaTelemetry;
    circuits = 1000;
  }
  const std::int64_t rating = clamp230(
      facility.service_span_milli_km,
      kMinServiceSpanMilliKm230,
      kMaxServiceRadiusMilliDm230);
  const std::int64_t share =
      facility.kind == FacilityKind230::MarineReserveStation ? 10000 : 20000;
  Link230 link = make_link230(
      unique_link_id230(facility, "heal_tie"), "Heal connector",
      LinkKind230::SeaConnector, channel_class, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link230* existing : distinct_links230(facility))
    signatures.insert(link_signature230(*existing));
  while (signatures.find(link_signature230(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-harbour_gate node per component where one
// exists), in node-table sea-category.
inline std::vector<std::string> component_anchors230(
    const Facility230& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node230* node : distinct_nodes230(facility))
    node_ids.insert(node->id);
  for (const Link230* link :
       distinct_links230(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> valid;
  for (const Node230* node : distinct_nodes230(facility)) {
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
      const Node230* workload_node = facility.find_node(member);
      if (workload_node != nullptr &&
          workload_node->kind != NodeKind230::HarbourGate) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first230(State230* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err230("NullTarget", "heal_first");
  const std::vector<Diagnostic230> diagnostics =
      diagnostics230(*state);
  if (diagnostics.empty())
    return detail::err230("NoDiagnostic", "heal_first");
  const Diagnostic230 first = diagnostics.front();
  State230 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind230::CapacityExceeded: {
      if (first.entity == "facilities") {
        candidate.capacity = std::min<std::size_t>(
            kMaxFacilitys230, candidate.facilities.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Facility230& facility = candidate.facilities[first.index];
        Link230& link =
            facility.links[first.sub_index];
        const std::int64_t was =
            link.scheduling_capacity_milli_units_day;
        detail::settle_link230(&facility, &link);
        action = "raised placeholder "
                 "scheduling_capacity_milli_units_day to " +
                 std::to_string(
                     link.scheduling_capacity_milli_units_day) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Facility230& facility = candidate.facilities[first.index];
        Node230& node = facility.nodes[first.sub_index];
        const std::int64_t was_net_transfer =
            node.net_resource_transfer_milli_units_day;
        const std::int64_t was_stored =
            node.assigned_officers_milli_units;
        detail::settle_node230(&node);
        action = "settled placeholder net_resource_transfer_milli_units_day " +
                 std::to_string(node.net_resource_transfer_milli_units_day) +
                 " and assigned_officers_milli_units " +
                 std::to_string(node.assigned_officers_milli_units) +
                 " within authored capacity for node " +
                 node.id + " in " + facility.id + " (was net resource transfer " +
                 std::to_string(was_net_transfer) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_facility =
            std::min<std::size_t>(
                kMaxNodesPerFacility230,
                candidate.facilities[first.index].nodes.size());
        action = "raised authored max_nodes_per_facility to " +
                 std::to_string(
                     candidate.max_nodes_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_facility =
            std::min<std::size_t>(
                kMaxLinksPerFacility230,
                candidate.facilities[first.index]
                    .links.size());
        action = "raised authored max_links_per_facility "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length230(candidate.facilities[first.index]);
        candidate.max_total_length_per_facility =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_facility to " +
            std::to_string(
                candidate.max_total_length_per_facility) +
            " (disclosed placeholder)";
      } else {
        Facility230& facility = candidate.facilities[first.index];
        const std::int64_t was =
            facility.daily_patrol_capacity_milli_units;
        detail::settle_facility230(&facility);
        action = "raised placeholder "
                 "daily_patrol_capacity_milli_units to " +
                 std::to_string(
                     facility.daily_patrol_capacity_milli_units) +
                 " for " + facility.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind230::DuplicateFacilityId: {
      action = "dropped duplicate facility row " + first.subject +
               " (disclosed placeholder)";
      candidate.facilities.erase(
          candidate.facilities.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind230::EmptyFacilityName: {
      Facility230& facility = candidate.facilities[first.index];
      facility.name = "Unnamed facility";
      action = "authored placeholder facility name for " +
               facility.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind230::ParameterOutOfRange: {
      Facility230& facility = candidate.facilities[first.index];
      if (first.entity == "facility") {
        for (const detail::ParamDomain230& domain :
             detail::facility_domains230(facility)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::facility_field230(&facility, domain.field);
          const std::int64_t placeholder = detail::clamp230(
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
        detail::settle_facility230(&facility);
      } else if (first.entity == "node") {
        Node230& node = facility.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain230& domain :
             detail::node_domains230(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field230(&node, domain.field);
          const std::int64_t placeholder = detail::clamp230(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node230(&node);
      } else {
        Link230& link =
            facility.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain230& domain :
             detail::link_domains230(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field230(&link, domain.field);
          const std::int64_t placeholder = detail::clamp230(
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
        detail::settle_link230(&facility, &link);
      }
      break;
    }
    case DiagnosticKind230::FacilityKindConflict: {
      Facility230& facility = candidate.facilities[first.index];
      const FacilityKindRange230 range =
          facility_kind_range230(facility.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp230(*target, lo, hi);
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
      fix("patrol_power_milli_kw",
          &facility.patrol_power_milli_kw, range.patrol_power_lo,
          range.patrol_power_hi);
      fix("availability_share_milli_permille",
          &facility.availability_share_milli_permille, range.availability_window_lo,
          range.availability_window_hi);
      fix("service_span_milli_km",
          &facility.service_span_milli_km, range.length_lo,
          range.length_hi);
      fix("temperature_milli_c", &facility.temperature_milli_c,
          range.temperature_lo, range.temperature_hi);
      detail::settle_facility230(&facility);
      action = "authored placeholder " + fixes + " for " +
               facility.id + " facility_kind " +
               facility_kind_name230(facility.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind230::DuplicateNodeId: {
      Facility230& facility = candidate.facilities[first.index];
      action = "dropped duplicate node row " +
               facility.nodes[first.sub_index].id + " in " +
               facility.id + " (disclosed placeholder)";
      facility.nodes.erase(facility.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind230::DuplicateLink: {
      Facility230& facility = candidate.facilities[first.index];
      Link230& link = facility.links[first.sub_index];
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
            signatures.insert(detail::link_signature230(
                facility.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm230; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link230 probe = link;
          if (up <= kMaxLengthMilliKm230) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature230(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature230(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link230(&facility, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", scheduling_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind230::TopologyConflict:
    case DiagnosticKind230::SchedulingLossConflict: {
      Facility230& facility = candidate.facilities[first.index];
      if (first.entity == "node") {
        Node230& node = facility.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind230 was = node.kind;
          node.kind = was == NodeKind230::HarbourGate
                          ? NodeKind230::DutyOffice
                          : NodeKind230::HarbourGate;
          detail::settle_node230(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name230(node.kind)) +
                   " for node " + node.id + " in " + facility.id +
                   " (was " + node_kind_name230(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_transfer =
              node.net_resource_transfer_milli_units_day;
          detail::settle_node230(&node);
          action = "settled placeholder net-duty_office/sea_bank/sea_category "
                   "for node " +
                   node.id + " in " + facility.id +
                   " (net_resource_transfer_milli_units_day " +
                   std::to_string(node.net_resource_transfer_milli_units_day) +
                   " was " + std::to_string(was_net_transfer) +
                   ", assigned_officers_milli_units " +
                   std::to_string(
                       node.assigned_officers_milli_units) +
                   ", officer_capacity_milli_units " +
                   std::to_string(
                       node.officer_capacity_milli_units) +
                   ", disclosed placeholder)";
        }
      } else {
        Link230& link =
            facility.links[first.sub_index];
        detail::settle_link230(&facility, &link);
        action = "authored placeholder kind/channel_class/"
                 "rating/loss-share/circuit/loss billing "
                 "for link " +
                 link.id + " in " + facility.id + " (kind " +
                 link_kind_name230(link.kind) +
                 ", channel_class " +
                 channel_class_name230(link.channel_class) +
                 ", scheduling_loss_milli_units_day " +
                 std::to_string(link.scheduling_loss_milli_units_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind230::ResourceImbalance: {
      Facility230& facility = candidate.facilities[first.index];
      const std::int64_t was_consumption =
          facility.resource_outbound_milli_units_day;
      detail::rebalance_sea_category230(&facility);
      action = "rebalanced placeholder "
               "resource_outbound_milli_units_day to " +
               std::to_string(facility.resource_outbound_milli_units_day) +
               " for " + facility.id + " (was " +
               std::to_string(was_consumption) +
               ", resource inbound equals resource outbound plus resource losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind230::DanglingNode: {
      Facility230& facility = candidate.facilities[first.index];
      Link230& link = facility.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&facility](std::string* meter,
                                      const std::string& other) {
        if (facility.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node230(facility, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // harbour_gate (degree one once attached).
          facility.nodes.push_back(make_node230(
              *meter, *meter, NodeKind230::HarbourGate, 0, 0,
              facility.service_span_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link230(&facility, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + facility.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind230::IsolatedNode: {
      Facility230& facility = candidate.facilities[first.index];
      Node230& node = facility.nodes[first.sub_index];
      std::string target =
          detail::anchor_node230(facility, node.id);
      if (target.empty()) {
        for (const Node230* other : distinct_nodes230(facility))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id230(facility,
                                           "heal_gate");
        facility.nodes.push_back(make_node230(
            target, "Heal harbour_gate", NodeKind230::HarbourGate, 0,
            0, facility.service_span_milli_km, 1000000, 0));
      }
      const Link230 tie =
          detail::placeholder_connector_link230(facility, node.id,
                                           target);
      facility.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind230::DutyOffice) {
        node.kind = NodeKind230::HarbourGate;
        detail::settle_node230(&node);
        rekind = ", node rekinded duty_office to harbour_gate";
      }
      Node230* target_node =
          detail::mutable_node230(&facility, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind230::HarbourGate &&
          node_degree230(facility, target) > 1) {
        target_node->kind = NodeKind230::DutyOffice;
        detail::settle_node230(target_node);
        rekind += ", target rekinded harbour_gate to duty_office";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind230::DisconnectedComponent: {
      Facility230& facility = candidate.facilities[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors230(facility);
      const Link230 tie =
          detail::placeholder_connector_link230(facility, anchors[0],
                                           anchors[1]);
      facility.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node230* anchor =
            detail::mutable_node230(&facility, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind230::HarbourGate &&
            node_degree230(facility, anchors[a]) > 1) {
          anchor->kind = NodeKind230::DutyOffice;
          detail::settle_node230(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded harbour_gate to duty_office";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind230::CongestionRisk:
    case DiagnosticKind230::OfficerSaturationRisk:
    case DiagnosticKind230::TemperatureConflict: {
      Facility230& facility = candidate.facilities[first.index];
      Node230& node = facility.nodes[first.sub_index];
      const std::int64_t was_patrol_readiness_share =
          node.patrol_readiness_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node230(&node, facility.kind);
      if (node.kind == NodeKind230::SeaBank &&
          node.sea_category != SeaCategory230::Empty) {
        if (facility.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = facility.temperature_milli_c;
        if (facility.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = facility.temperature_milli_c;
      }
      action =
          std::string("settled placeholder sea_category "
                      "definition for node ") +
          node.id + " in " + facility.id +
          " (patrol_readiness_share_milli_permille " +
          std::to_string(
              node.patrol_readiness_share_milli_permille) +
          " was " + std::to_string(was_patrol_readiness_share) +
          ", temp window " +
          std::to_string(node.temp_min_milli_c) + ".." +
          std::to_string(node.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state230(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count230(candidate) >= diagnostics.size())
    return detail::err230(
        "HealNotReducing",
        std::string(diagnostic_kind_name230(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name230(first.kind)) +
              ": " + action;
  return "";
}

inline std::string refuse_runtime_marine_surveillance_fishery_scheduling230() {
  return detail::err230(
      "RuntimeMarineSurveillanceFisherySchedulingRefused",
      "authored_only=true:runtime_marine_surveillance_fishery_scheduling=NOT_DONE");
}
inline std::string refuse_runtime_sea_area_simulation230() {
  return detail::err230(
      "RuntimeTransferSimulationRefused",
      "authored_only=true:runtime_sea_area_simulation=NOT_DONE");
}
inline std::string refuse_persistence230() {
  return detail::err230("PersistenceRefused",
                        "serialize230=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string refuse_real_window230() {
  return detail::err230("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe230(const State230& state) {
  const Summary230 summary = summary230(state);
  return "Ocean230 facilities=" +
         std::to_string(summary.facility_count) + " distinct=" +
         std::to_string(summary.distinct_facility_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_patrol_demand_milli_units=" +
         std::to_string(
             summary.total_daily_patrol_demand_milli_units) +
         " mean_daily_patrol_demand_milli_units=" +
         std::to_string(
             summary.mean_daily_patrol_demand_milli_units) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " sea_banks=" +
         std::to_string(summary.sea_bank_count) +
         " mean_patrol_stage_milli=" +
         std::to_string(summary.mean_patrol_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_marine_surveillance_fishery_scheduling=NOT_DONE "
         "runtime_sea_area_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe230 {
  bool drawn = false;
  std::string title;
  std::vector<FacilityRow230> facility_rows;
  std::vector<LinkRow230> link_rows;
  std::vector<NodeRow230> node_rows;
  std::vector<Diagnostic230> diagnostics;
  Summary230 summary;
  std::size_t facility_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_patrol_demand_milli_units = 0;
  std::int64_t mean_daily_patrol_demand_milli_units = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t patrol_bank_count = 0;
  std::int64_t mean_patrol_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult230 {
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
inline void apply_edit230(State230* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text230(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_facility_id230(
    const State230& state, const std::string& base) {
  if (state.find_facility(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_facility(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note230(
    const FacilityEvaluation230& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateFacilityId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult230 render_section230(
    State230* state, Probe230* probe = nullptr) {
  SectionResult230 result;
  Probe230 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe230();
  if (state == nullptr) {
    result.error = detail::err230("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Ocean/fishery-administration facilities (230)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Ocean/fishery-administration facilities (230)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "enwindow157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174/rail175/airport176/basestation177/waterworks178/firerescue179/hospital180/school181/police182/tourism183/retail185/food186/hotel187/office188/residential189/factory190/powerplant191/recycling192/park193/cemetery194/worship195/theatre196/library197/museum198/zoo199/amusement200/cinema201/fitness202/beauty203/pet204/autorepair205/fuelstation206/parking207/transit209/taxi210/courier211/bank212/civic213/court214/prison216/insurance217/telecom218/media219/datacenter220/ecommerce221/freight222/coldchain223/customs224/quality225/meteorology226/seismic227/hydrology228; authored_only, "
      "runtime marine-surveillance/fishery scheduling NOT_DONE, "
      "runtime sea-area simulation NOT_DONE, real "
      "window/click/GPU NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##230"))
    detail::apply_edit230(
        state, load_demo230(state),
        "loaded authored demo (11 facility rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or dispatched)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##230"))
    detail::apply_edit230(state, clear230(state),
                          "cleared to no facility "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##230")) {
    std::string healed;
    const std::string error = heal_first230(state, &healed);
    detail::apply_edit230(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Sea Ranger Station Facility##230")) {
    const std::string id =
        detail::unique_facility_id230(*state, "sea_surveillance_station");
    Facility230 facility = make_facility230(
        id, id, FacilityKind230::SeaSurveillanceStation, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    facility.nodes.push_back(make_node230(
        "supply_kiosk_node", "SupplyKiosk", NodeKind230::SupplyKiosk,
        -12000000, 0, 10000, 5000000, 4000000));
    facility.nodes.push_back(make_node230(
        "sealed_gear_lane_node", "SealedGearLane", NodeKind230::SealedGearLane,
        0, 0, 10000, 6000000, 0));
    facility.nodes.push_back(make_node230(
        "patrol_bank", "PatrolBank", NodeKind230::PatrolBank, 10000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node230(
        "sea_bank_node", "SeaBank", NodeKind230::SeaBank, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    facility.links.push_back(make_link230(
        "inbound_resource", "Inbound resource route", LinkKind230::OceanRoute,
        ChannelClass230::PatrolVessel, "supply_kiosk_node", "sealed_gear_lane_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link230(
        "patrol_bank_feed", "PatrolBank feed", LinkKind230::PatrolRoute,
        ChannelClass230::PatrolVessel, "sealed_gear_lane_node", "patrol_bank", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link230(
        "sea_bank_tie", "SeaBank connector", LinkKind230::SeaConnector,
        ChannelClass230::GearContainer, "sealed_gear_lane_node", "sea_bank_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit230(
        state, add_facility230(state, facility),
        "added sea_surveillance_station facility " + id +
            " (supply_kiosk/sealed_gear_lane/patrol_bank/sea_bank nodes, "
            "ocean_route/patrol_route/sea_connector links)");
  }

  const std::vector<FacilityRow230> facility_rows =
      facility_rows230(*state);
  const std::vector<LinkRow230> link_rows =
      link_rows230(*state);
  const std::vector<NodeRow230> node_rows =
      node_rows230(*state);
  const std::vector<Diagnostic230> diagnostics =
      diagnostics230(*state);
  const Summary230 summary = summary230(*state);
  probe->facility_rows = facility_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->facility_count = summary.facility_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_patrol_demand_milli_units =
      summary.total_daily_patrol_demand_milli_units;
  probe->mean_daily_patrol_demand_milli_units =
      summary.mean_daily_patrol_demand_milli_units;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->patrol_bank_count = summary.patrol_bank_count;
  probe->mean_patrol_stage_milli =
      summary.mean_patrol_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu facility definitions (%zu distinct, known "
      "total daily patrol demand %lld milli units, mean "
      "daily patrol demand %lld, total site area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu transfer-bank nodes, mean patrol stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu facility, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.facility_count, summary.distinct_facility_count,
      static_cast<long long>(
          summary.total_daily_patrol_demand_milli_units),
      static_cast<long long>(
          summary.mean_daily_patrol_demand_milli_units),
      static_cast<long long>(summary.total_site_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_facility_count, summary.node_count,
      summary.sea_bank_count,
      static_cast<long long>(
          summary.mean_patrol_stage_milli),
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
            "##ocean230_connectivity", ImVec2(0.0f, canvas_h),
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
                    IM_COL32(215, 220, 230, 255),
                    "facility (kind, site area, "
                    "patrol power)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 220, 230, 255),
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
        const Facility230& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation230 evaluation =
            evaluate_facility230(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, patrol_power %lld)",
            facility.id.c_str(),
            facility_kind_name230(facility.kind),
            static_cast<long long>(
                facility.site_area_milli_m2),
            static_cast<long long>(
                facility.patrol_power_milli_kw));
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 220, 230, 255), label);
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
              detail::withheld_note230(evaluation, duplicate);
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
              std::to_string(evaluation.sea_bank_count) +
              " transfer-bank nodes, mean patrol stage " +
              std::to_string(
                  evaluation.mean_patrol_stage_milli);
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s", note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 220, 230, 255), note);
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
            "##ocean230_links", ImVec2(0.0f, canvas_h), true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float node_x = origin.x + label_w;
      const float node_w = std::max(
          80.0f,
          ImGui::GetContentRegionAvail().x - label_w - 500.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 220, 230, 255),
                    "facility (nodes, links, components)");
      draw->AddText(ImVec2(node_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 220, 230, 255),
                    "link blocks by kind, width = length");
      const ImU32 kind_colors[6] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 212, 90, 255),
          IM_COL32(90, 192, 230, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility230& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation230 evaluation =
            evaluate_facility230(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu nodes, %zu links, %zu components)",
            facility.id.c_str(), evaluation.node_count,
            evaluation.link_count, evaluation.component_count);
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 220, 230, 255), label);
        const ImVec2 node_min(node_x, y + 4.0f);
        const ImVec2 node_max(node_x + node_w, y + strip_h - 6.0f);
        draw->AddRectFilled(node_min, node_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld &&
            evaluation.total_length_milli_km > 0) {
          float cursor = node_x;
          for (const Link230* link :
               distinct_links230(facility)) {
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
              detail::withheld_note230(evaluation, duplicate);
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
                      IM_COL32(215, 220, 230, 255), note);
        ++result.link_strips_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Link strips: authored links only "
        "(ocean_route orange, patrol_route yellow, "
        "sea_connector blue, harbour_road grey, "
        "backup_patrol_route purple, supply_route red); "
        "withheld facilities are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic230& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!facility_rows.empty() &&
      ImGui::BeginTable("##ocean230_facilities_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Facility",
                            ImGuiTableColumnFlags_WidthFixed,
                            192.0f);
    ImGui::TableSetupColumn("Kind",
                            ImGuiTableColumnFlags_WidthFixed,
                            130.0f);
    ImGui::TableSetupColumn("Area / patrol power",
                            ImGuiTableColumnFlags_WidthFixed,
                            240.0f);
    ImGui::TableSetupColumn("Daily resource demand",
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
    for (const FacilityRow230& row : facility_rows) {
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
                      row.patrol_power_milli_kw));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli units",
          static_cast<long long>(
              row.daily_patrol_demand_milli_units));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text230(row.status);
      ++result.facility_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##ocean230_links_table", 7,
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
    ImGui::TableSetupColumn("Ocean-category / resource transfer",
                            ImGuiTableColumnFlags_WidthFixed,
                            230.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LinkRow230& row : link_rows) {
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
          static_cast<long long>(row.scheduling_transfer_milli_units_day));
      ImGui::TableSetColumnIndex(6);
      detail::status_text230(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Sea-control-bank table: authored sea-category definitions
  // (sea_category, patrol stage, patrol readiness share, congestion /
  // officer need, temperature window) per sea_category
  // node; empty nodes are in the node rows.
  {
    std::size_t sea_category_rows = 0;
    for (const NodeRow230& row : node_rows)
      if (row.kind == "sea_bank") ++sea_category_rows;
    if (sea_category_rows > 0 &&
        ImGui::BeginTable("##ocean230_sea_banks_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Facility",
                              ImGuiTableColumnFlags_WidthFixed,
                              192.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("SeaCategory",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / patrol readiness share",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Ocean-category / officer need",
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
      for (const NodeRow230& row : node_rows) {
        if (row.kind != "sea_bank") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.facility_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.sea_category.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.patrol_stage_milli),
            static_cast<long long>(
                row.patrol_readiness_share_milli_permille));
        ImGui::TableSetColumnIndex(4);
        ImGui::Text(
            "%lld milli units/day, %lld milli h/day",
            static_cast<long long>(
                row.scheduling_need_milli_units_day),
            static_cast<long long>(
                row.officer_need_milli_units_day));
        ImGui::TableSetColumnIndex(5);
        ImGui::Text(
            "%lld..%lld milli C",
            static_cast<long long>(row.temp_min_milli_c),
            static_cast<long long>(row.temp_max_milli_c));
        ImGui::TableSetColumnIndex(6);
        ImGui::TextUnformatted(row.kind.c_str());
        ImGui::TableSetColumnIndex(7);
        detail::status_text230(row.status);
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
  probe->footer = describe230(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::ocean230
