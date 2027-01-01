#pragma once

// Shuttleforge editor, 240th cut B group
// (2027-01-01): editor civil affairs / relief
// data layer (civil-affairs/relief facility network definitions, node table with
// authored relief-category definitions, civil-affairs/relief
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
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section and the firerescue179 fire/rescue section and the hospital180 hospital section and the school181 school section and the police182 police section and the tourism183 tourism section, the retail185 retail section, the food186 food section and the hotel187 hotel section, the office188 office section and the residential189 residential section and the factory190 factory section and the powerplant191 powerplant section and the recycling192 recycling section and the park193 park section, the cemetery194 cemetery section, the worship195 worship section and the theatre196 theatre section and the library197 library section and the museum198 museum section, the zoo199 zoo section and the amusement200 amusement section and the cinema201 cinema section and the fitness202 fitness section and the beauty203 beauty section and the pet204 pet section and the autorepair205 auto-repair section and the fuelstation206 section and the parking207 section and the transit209 section, the taxi210 section, the courier211 section, the bank212 section, the civic213 section and the court214 section, the prison216 section, the insurance217 section and the telecom218 section and the media219 section and the datacenter220 section and the ecommerce221 section and the freight222 section and the coldchain223 section and the customs224 section and the quality225 section, the meteorology226 section and the seismic227 section and the hydrology228 section and the forestry229 section and the ocean230 section and the miningadmin231 section and the ecoadmin232 section and the emergency233 section and the safety234 section and the market235 section and the traffic236 section and the urban237 section and the health238 section and the education_admin239 section), not a new panel: civil-affairs/relief facilities
// carry what the ecology / agriculture
// / fisheries / emergency / logistics / customs
// sections author, so the civil-affairs/relief facility definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a civil-affairs/relief facility; no node table, no relief-category
// definition, no civil-affairs/relief link and no
// resource balance exists in the editor):
//   - facility definitions: id / name / kind
//     (civil_affairs_bureau, relief_station, marriage_registry_station,
//     funeral_service_station, community_service_station, welfare_home,
//     disaster_relief_supply_station or subsistence_review_station) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- service span in
//     milli km [100, 1000000], site area
//     in milli m2 [1, 400000000000],
//     response power in milli kW [0, 300000],
//     daily relief demand and authored daily relief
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
//     facility_kind_range240: a funeral_service_station
//     authors service span at least 10000 milli km
//     (10 km) and response power at least
//     30000 milli kW, a marriage_registry_station service span at
//     most 35000 milli km (35 km marriage_registry_station
//     window) and at least ten percent availability
//     share, a subsistence_review_station ambient at most
//     5 deg C (cold-environment community window), a civil_affairs_bureau service span at
//     least 110000 milli km (110 km)), else
//     FacilityKindConflict. Authored resource must
//     conserve exactly: resource inbound equals
//     resource outbound plus resource losses, else
//     ResourceImbalance; authored daily relief
//     demand over the authored daily relief
//     capacity is CapacityExceeded;
//   - a node table per facility: node id, name,
//     kind (relief_office / registry_gate / case_review_bench /
//     relief_archive_yard / assistance_lane / service_kiosk /
//     registry_bank / relief_bank), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], relief_readiness_share
//     in milli permille [100, 1000000], scheduling
//     capacity in milli units/day [0, 1000000000],
//     signed net resource transfer in milli units/day
//     [-1000000000, 1000000000] (positive =
//     service_kiosk dispatch or relief_bank release,
//     negative = registry_bank draw or relief_bank
//     filling), assigned caseworker and caseworker capacity
//     in milli units [0, 1000000000000], and an
//     authored relief-category definition: relief_category (empty /
//     temporary_assistance_category / subsistence_allowance_category / marriage_registration_category / funeral_assistance_category / disaster_relief_category
//     / welfare_placement_category / unclassified_category), relief stage in
//     milli stages [0, 5000] (1000 booked, 2000
//     scheduled, 3000 ready, 4000 loaded, 5000
//     complete), scheduling need in milli
//     units/day [0, 20000], caseworker need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a relief_bank or
//     registry_bank authors a non-empty relief category (with stage at least 1000
//     and positive scheduling / caseworker need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. A relief_category
//     node whose relief_readiness_share is below twenty
//     milli permille per milli units/day of relief-category
//     need is BacklogRisk; assigned caseworkers above
//     900 permille of caseworker capacity
//     (subsistence_allowance_category relief_category and disaster_relief_supply_station facilities
//     exempt) is CaseworkerSaturationRisk; an inverted temperature
//     window, or facility ambient temperature
//     outside the relief-category window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a registry_gate with degree
//     above one or a relief_office with degree below
//     two is TopologyConflict. Net resource transfer must
//     agree with the node kind (a service_kiosk
//     never authors negative net resource transfer, a
//     registry_bank never positive, relief_office /
//     registry_gate / case_review_bench / relief_archive_yard /
//     assistance_lane author exactly zero, a
//     relief_bank may fill or release), else
//     TopologyConflict; net resource transfer beyond the
//     authored scheduling capacity is
//     CapacityExceeded. Only a relief_bank may
//     author assigned caseworkers or caseworker capacity,
//     assigned caseworkers over caseworker capacity is
//     CapacityExceeded, and a relief_bank transferring
//     with no caseworker capacity is
//     TopologyConflict;
//   - a civil-affairs/relief link table per facility:
//     link id, name, kind (relief_dispatch_route /
//     registry_route / relief_connector / civil_station_road /
//     backup_registry_route / assistance_route), channel_class
//     (relief_vehicle / caseworker_shuttle / records_container /
//     registry_access / emergency_relief_dispatch / civil_telemetry), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], leg count in
//     milli legs [1000, 20000], caseworker capacity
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
//     facility-kind contradictions (a registry_route
//     outside a relief_station / marriage_registry_station / community_service_station
//     / welfare_home facility, an emergency_relief_dispatch outside
//     a disaster_relief_supply_station / marriage_registry_station / community_service_station facility
//     or a non-emergency_relief_dispatch channel_class inside a disaster_relief_supply_station,
//     a funeral_service_station link service radius over 30000 or an
//     subsistence_review_station link service radius over 10000 milli km, a
//     disaster_relief_supply_station scheduling-loss share over 40000 milli
//     permille, a fractional leg count, a
//     self-loop, a service radius under the
//     service span, a civil_station_road
//     touching no case_review_bench node, a backup_registry_route
//     touching no relief_archive_yard or assistance_lane node)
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
//     service_kiosk / registry_bank / relief_bank node
//     counts, total signed net resource transfer, total
//     assigned caseworker and caseworker capacity, occupancy
//     fill in permille, mean relief stage and
//     mean caseworker need over transfer-bank / relief-bank
//     authoring nodes, total relief-category scheduling need, total link length,
//     mean service radius, total link resource transfer
//     and scheduling capacity, resource balance residual,
//     demand ratio in permille (daily relief
//     demand over authored daily relief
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
//     authored-data arithmetic, not a relief-category / caseworker or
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
//     link, topology conflict, scheduling_loss
//     conflict, resource imbalance, dangling node,
//     isolated node, disconnected component,
//     authored capacity exceeded (facility rows,
//     nodes per facility, links per facility, total
//     length per facility, link resource transfer, daily
//     relief demand, node net resource transfer,
//     assigned caseworker),
//     backlog risk, caseworker_saturation and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed link;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize240).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; facility kind and
//     every facility parameter are authored
//     atomically, a node kind, relief-category definition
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
// Honest limits: runtime civil-affairs scheduling
// NOT_DONE (nothing here runs a civil-affairs/relief facility,
// schedules civil-affairs handling, assigns a relief category,
// advances a relief stage or touches a solver),
// runtime relief simulation NOT_DONE (no resource
// moves over time, no assigned caseworkers fill or
// release, no relief_readiness_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize240 is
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

namespace wf::editor::civil_affairs240 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeCivilAffairsSchedulingDone = false;
inline constexpr bool kRuntimeReliefSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredFacilityOnly = true;
inline constexpr std::size_t kAppPanelCount240 = 68;
inline constexpr std::size_t kI18nEntryCount240 = 114;
inline constexpr std::size_t kCjkMergeCount240 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr bool kClaimsSuperior = false;
inline constexpr bool kClaimsParity = false;
inline constexpr std::size_t kMaxFacilitys240 = 256;
inline constexpr std::size_t kMaxNodesPerFacility240 = 1024;
inline constexpr std::size_t kMaxLinksPerFacility240 = 2048;
inline constexpr std::size_t kMaxIdLength240 = 64;
inline constexpr std::size_t kMaxNodeIdLength240 = 48;
inline constexpr std::size_t kMaxNameLength240 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinServiceSpanMilliKm240 = 100;
inline constexpr std::int64_t kMaxServiceSpanMilliKm240 =
    1000000;
inline constexpr std::int64_t kMaxSiteAreaMilliM2240 =
    400000000000LL;
inline constexpr std::int64_t kMaxOperatingPowerMilliKw240 = 300000;
inline constexpr std::int64_t kMaxDailyReliefMilliUnits240 =
    2000000000000LL;
inline constexpr std::int64_t kMaxReliefCategoryMilliUnitsDay240 =
    2000000000000LL;
inline constexpr std::int64_t kMaxAvailabilityShareMilliPermille240 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC240 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC240 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM240 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliUnitsDay240 =
    1000000000;
inline constexpr std::int64_t kMaxNetResourceTransferMilliUnitsDay240 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm240 = 10000000;
inline constexpr std::int64_t kMinLegCountMilli240 = 1000;
inline constexpr std::int64_t kMaxLegCountMilli240 = 20000;
inline constexpr std::int64_t kMinCaseworkerCapacityMilliPersons240 = 1000;
inline constexpr std::int64_t kMaxCaseworkerCapacityMilliPersons240 = 200000;
inline constexpr std::int64_t kMaxServiceRadiusMilliDm240 =
    1000000;
inline constexpr std::int64_t kMaxSchedulingLossShareMilliPermille240 = 200000;
inline constexpr std::int64_t kMaxLinkTransferMilliUnitsDay240 =
    1000000000;
inline constexpr std::int64_t kMaxSchedulingLossMilliUnitsDay240 = 1000000000;
inline constexpr std::int64_t
    kMaxOccupiedCaseworkerMilliUnits240 = 1000000000000LL;
inline constexpr std::int64_t kMaxFuneralServiceStationServiceRadiusMilliDm240 = 30000;
inline constexpr std::int64_t kMaxSubsistenceReviewStationServiceRadiusMilliDm240 =
    10000;
inline constexpr std::int64_t kMaxDisasterReliefSupplyStationSchedulingLossShareMilliPermille240 =
    40000;
inline constexpr std::int64_t kMinReliefReadinessShareMilliPermille240 = 100;
inline constexpr std::int64_t kMaxReliefReadinessShareMilliPermille240 =
    1000000;
inline constexpr std::int64_t kMaxHandlingStageMilli240 = 5000;
inline constexpr std::int64_t kMaxSchedulingNeedMilliUnitsDay240 = 20000;
inline constexpr std::int64_t kMaxCaseworkerNeedMilliUnitsDay240 = 24000;
// Low-grade threshold: civil-affairs readiness share (milli
// permille) below this factor times the relief_category
// scheduling need (milli units/day) is BacklogRisk.
inline constexpr std::int64_t kBacklogPerSchedulingNeed240 = 20;
inline constexpr std::int64_t
    kCaseworkerSaturationOccupancyPermille240 = 900;

enum class FacilityKind240 {
  CivilAffairsBureau,
  ReliefStation,
  MarriageRegistryStation,
  FuneralServiceStation,
  CommunityServiceStation,
  WelfareHome,
  DisasterReliefSupplyStation,
  SubsistenceReviewStation,
};

inline const char* facility_kind_name240(FacilityKind240 facility_kind) {
  switch (facility_kind) {
    case FacilityKind240::CivilAffairsBureau: return "civil_affairs_bureau";
    case FacilityKind240::ReliefStation: return "relief_station";
    case FacilityKind240::MarriageRegistryStation: return "marriage_registry_station";
    case FacilityKind240::FuneralServiceStation: return "funeral_service_station";
    case FacilityKind240::CommunityServiceStation: return "community_service_station";
    case FacilityKind240::WelfareHome: return "welfare_home";
    case FacilityKind240::DisasterReliefSupplyStation: return "disaster_relief_supply_station";
    case FacilityKind240::SubsistenceReviewStation: return "subsistence_review_station";
  }
  return "civil_affairs_bureau";
}

// KindWindow that defines a facility_kind. A facility
// authored outside its window is a
// FacilityKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct FacilityKindRange240 {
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

inline FacilityKindRange240 facility_kind_range240(
    FacilityKind240 facility_kind) {
  switch (facility_kind) {
    case FacilityKind240::CivilAffairsBureau:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case FacilityKind240::ReliefStation:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case FacilityKind240::MarriageRegistryStation:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case FacilityKind240::FuneralServiceStation:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case FacilityKind240::CommunityServiceStation:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case FacilityKind240::WelfareHome:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case FacilityKind240::DisasterReliefSupplyStation:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case FacilityKind240::SubsistenceReviewStation:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind240 {
  ReliefOffice,
  RegistryGate,
  CaseReviewBench,
  ReliefArchiveYard,
  AssistanceLane,
  ServiceKiosk,
  RegistryBank,
  ReliefBank,
};

inline const char* node_kind_name240(NodeKind240 kind) {
  switch (kind) {
    case NodeKind240::ReliefOffice: return "relief_office";
    case NodeKind240::RegistryGate: return "registry_gate";
    case NodeKind240::CaseReviewBench:
      return "case_review_bench";
    case NodeKind240::ReliefArchiveYard: return "relief_archive_yard";
    case NodeKind240::AssistanceLane: return "assistance_lane";
    case NodeKind240::ServiceKiosk: return "service_kiosk";
    case NodeKind240::RegistryBank: return "registry_bank";
    case NodeKind240::ReliefBank: return "relief_bank";
  }
  return "relief_office";
}

enum class LinkKind240 {
  ReliefDispatchRoute,
  RegistryRoute,
  ReliefConnector,
  CivilStationRoad,
  BackupRegistryRoute,
  AssistanceRoute,
};

inline const char* link_kind_name240(LinkKind240 kind) {
  switch (kind) {
    case LinkKind240::ReliefDispatchRoute: return "relief_dispatch_route";
    case LinkKind240::RegistryRoute: return "registry_route";
    case LinkKind240::ReliefConnector: return "relief_connector";
    case LinkKind240::CivilStationRoad:
      return "civil_station_road";
    case LinkKind240::BackupRegistryRoute:
      return "backup_registry_route";
    case LinkKind240::AssistanceRoute: return "assistance_route";
  }
  return "relief_dispatch_route";
}

enum class ChannelClass240 {
  ReliefVehicle,
  CaseworkerShuttle,
  RecordsContainer,
  RegistryAccess,
  EmergencyReliefDispatch,
  CivilTelemetry,
};

inline const char* channel_class_name240(ChannelClass240 channel_class) {
  switch (channel_class) {
    case ChannelClass240::ReliefVehicle: return "relief_vehicle";
    case ChannelClass240::CaseworkerShuttle: return "caseworker_shuttle";
    case ChannelClass240::RecordsContainer: return "records_container";
    case ChannelClass240::RegistryAccess: return "registry_access";
    case ChannelClass240::EmergencyReliefDispatch: return "emergency_relief_dispatch";
    case ChannelClass240::CivilTelemetry: return "civil_telemetry";
  }
  return "relief_vehicle";
}

enum class ReliefCategory240 {
  Empty,
  TemporaryAssistanceCategory,
  SubsistenceAllowanceCategory,
  MarriageRegistrationCategory,
  FuneralAssistanceCategory,
  DisasterReliefCategory,
  WelfarePlacementCategory,
  UnclassifiedCategory,
};

inline const char* relief_category_name240(ReliefCategory240 relief_category) {
  switch (relief_category) {
    case ReliefCategory240::Empty: return "empty";
    case ReliefCategory240::TemporaryAssistanceCategory: return "temporary_assistance_category";
    case ReliefCategory240::SubsistenceAllowanceCategory: return "subsistence_allowance_category";
    case ReliefCategory240::MarriageRegistrationCategory: return "marriage_registration_category";
    case ReliefCategory240::FuneralAssistanceCategory: return "funeral_assistance_category";
    case ReliefCategory240::DisasterReliefCategory: return "disaster_relief_category";
    case ReliefCategory240::WelfarePlacementCategory: return "welfare_placement_category";
    case ReliefCategory240::UnclassifiedCategory: return "unclassified_category";
  }
  return "empty";
}

enum class DiagnosticKind240 {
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
  BacklogRisk,
  CaseworkerSaturationRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name240(
    DiagnosticKind240 kind) {
  switch (kind) {
    case DiagnosticKind240::DuplicateFacilityId:
      return "DuplicateFacilityId";
    case DiagnosticKind240::EmptyFacilityName:
      return "EmptyFacilityName";
    case DiagnosticKind240::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind240::FacilityKindConflict:
      return "FacilityKindConflict";
    case DiagnosticKind240::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind240::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind240::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind240::SchedulingLossConflict:
      return "SchedulingLossConflict";
    case DiagnosticKind240::ResourceImbalance:
      return "ResourceImbalance";
    case DiagnosticKind240::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind240::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind240::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind240::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind240::BacklogRisk:
      return "BacklogRisk";
    case DiagnosticKind240::CaseworkerSaturationRisk:
      return "CaseworkerSaturationRisk";
    case DiagnosticKind240::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err240(const char* name,
                          const std::string& detail) {
  return std::string("CivilAffairs240") + name + ":" + detail;
}
inline bool valid_id240(const std::string& id,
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
inline bool blank240(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free240(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp240(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node240 {
  std::string id;
  std::string name;
  NodeKind240 kind = NodeKind240::ReliefOffice;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t relief_readiness_share_milli_permille = 10000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  // Signed net resource transfer: positive service_kiosk
  // response or relief_bank release, negative relief_category
  // uptake or relief_bank filling, zero for
  // passive node kinds.
  std::int64_t net_resource_transfer_milli_units_day = 0;
  // ReliefBank only: assigned caseworker never above
  // relief_bank capacity (CapacityExceeded).
  std::int64_t assigned_caseworkers_milli_units = 0;
  std::int64_t caseworker_capacity_milli_units = 0;
  // Authored relief-category definition. Only a relief_bank
  // or registry_bank authors a non-empty relief category;
  // every other node authors empty with zero stage
  // and needs.
  ReliefCategory240 relief_category = ReliefCategory240::Empty;
  std::int64_t relief_stage_milli = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t caseworker_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node240& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           relief_readiness_share_milli_permille == o.relief_readiness_share_milli_permille &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           net_resource_transfer_milli_units_day == o.net_resource_transfer_milli_units_day &&
           assigned_caseworkers_milli_units ==
               o.assigned_caseworkers_milli_units &&
           caseworker_capacity_milli_units ==
               o.caseworker_capacity_milli_units &&
           relief_category == o.relief_category &&
           relief_stage_milli == o.relief_stage_milli &&
           scheduling_need_milli_units_day ==
               o.scheduling_need_milli_units_day &&
           caseworker_need_milli_units_day ==
               o.caseworker_need_milli_units_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link240 {
  std::string id;
  std::string name;
  LinkKind240 kind = LinkKind240::ReliefDispatchRoute;
  ChannelClass240 channel_class = ChannelClass240::ReliefVehicle;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t leg_count_milli = 2000;
  std::int64_t caseworker_capacity_milli_persons = 70000;
  std::int64_t service_radius_milli_km = 35000;
  std::int64_t scheduling_loss_share_milli_permille = 20000;
  std::int64_t scheduling_transfer_milli_units_day = 1000000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  std::int64_t scheduling_loss_milli_units_day = 20000;
  bool operator==(const Link240& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           channel_class == o.channel_class && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           leg_count_milli == o.leg_count_milli &&
           caseworker_capacity_milli_persons == o.caseworker_capacity_milli_persons &&
           service_radius_milli_km == o.service_radius_milli_km &&
           scheduling_loss_share_milli_permille == o.scheduling_loss_share_milli_permille &&
           scheduling_transfer_milli_units_day == o.scheduling_transfer_milli_units_day &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           scheduling_loss_milli_units_day == o.scheduling_loss_milli_units_day;
  }
};

struct Facility240 {
  std::string id;
  std::string name;
  FacilityKind240 kind = FacilityKind240::ReliefStation;
  std::int64_t service_span_milli_km = 10000;
  std::int64_t site_area_milli_m2 = 5000000;
  std::int64_t response_power_milli_kw = 50000;
  std::int64_t daily_relief_demand_milli_units = 60000000;
  // Authored daily capacity, milli units per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_relief_capacity_milli_units = 120000000;
  std::int64_t resource_inbound_milli_units_day = 70000000;
  std::int64_t resource_outbound_milli_units_day = 60000000;
  std::int64_t resource_losses_milli_units_day = 10000000;
  std::int64_t availability_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node240> nodes;
  std::vector<Link240> links;
  const Node240* find_node(const std::string& node_id) const {
    for (const Node240& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link240* find_link(
      const std::string& link_id) const {
    for (const Link240& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Facility240& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           service_span_milli_km == o.service_span_milli_km &&
           site_area_milli_m2 == o.site_area_milli_m2 &&
           response_power_milli_kw == o.response_power_milli_kw &&
           daily_relief_demand_milli_units ==
               o.daily_relief_demand_milli_units &&
           daily_relief_capacity_milli_units ==
               o.daily_relief_capacity_milli_units &&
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

struct State240 {
  std::size_t capacity = 64;  // authored facility rows
  // Authored node / link bounds per facility.
  std::size_t max_nodes_per_facility = 128;
  std::size_t max_links_per_facility = 256;
  // Authored total-length bound per facility, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_facility = 100000000;
  std::vector<Facility240> facilities;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateFacilityId diagnostic, never used.
  const Facility240* find_facility(const std::string& id) const {
    for (const Facility240& facility : facilities)
      if (facility.id == id) return &facility;
    return nullptr;
  }
  bool operator==(const State240& o) const {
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

inline State240 make_default_state240() { return State240(); }

inline Node240 make_node240(
    const std::string& id, const std::string& name,
    NodeKind240 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t relief_readiness_share_milli_permille,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t net_resource_transfer_milli_units_day,
    std::int64_t assigned_caseworkers_milli_units = 0,
    std::int64_t caseworker_capacity_milli_units = 0) {
  Node240 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.relief_readiness_share_milli_permille = relief_readiness_share_milli_permille;
  node.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  node.net_resource_transfer_milli_units_day = net_resource_transfer_milli_units_day;
  node.assigned_caseworkers_milli_units = assigned_caseworkers_milli_units;
  node.caseworker_capacity_milli_units = caseworker_capacity_milli_units;
  if (kind == NodeKind240::ReliefBank ||
      kind == NodeKind240::RegistryBank) {
    // Standard relief-category definition for a relief-bank
    // or transfer-bank authoring node; set_node240
    // authors it atomically when a different relief category
    // class is wanted.
    node.relief_category = ReliefCategory240::TemporaryAssistanceCategory;
    node.relief_stage_milli = 3000;
    node.scheduling_need_milli_units_day = 5000;
    node.caseworker_need_milli_units_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link240 make_link240(
    const std::string& id, const std::string& name,
    LinkKind240 kind, ChannelClass240 channel_class,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t leg_count_milli, std::int64_t caseworker_capacity_milli_persons,
    std::int64_t service_radius_milli_km,
    std::int64_t scheduling_loss_share_milli_permille,
    std::int64_t scheduling_transfer_milli_units_day,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t scheduling_loss_milli_units_day) {
  Link240 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.channel_class = channel_class;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.leg_count_milli = leg_count_milli;
  link.caseworker_capacity_milli_persons = caseworker_capacity_milli_persons;
  link.service_radius_milli_km = service_radius_milli_km;
  link.scheduling_loss_share_milli_permille = scheduling_loss_share_milli_permille;
  link.scheduling_transfer_milli_units_day = scheduling_transfer_milli_units_day;
  link.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  link.scheduling_loss_milli_units_day = scheduling_loss_milli_units_day;
  return link;
}

inline Facility240 make_facility240(
    const std::string& id, const std::string& name,
    FacilityKind240 kind, std::int64_t service_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t response_power_milli_kw,
    std::int64_t daily_relief_demand_milli_units,
    std::int64_t daily_relief_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Facility240 facility;
  facility.id = id;
  facility.name = name;
  facility.kind = kind;
  facility.service_span_milli_km = service_span_milli_km;
  facility.site_area_milli_m2 = site_area_milli_m2;
  facility.response_power_milli_kw = response_power_milli_kw;
  facility.daily_relief_demand_milli_units =
      daily_relief_demand_milli_units;
  facility.daily_relief_capacity_milli_units =
      daily_relief_capacity_milli_units;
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
inline std::vector<const Node240*> distinct_nodes240(
    const Facility240& facility) {
  std::vector<const Node240*> out;
  std::set<std::string> seen;
  for (const Node240& node : facility.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link240*> distinct_links240(
    const Facility240& facility) {
  std::vector<const Link240*> out;
  std::set<std::string> seen;
  for (const Link240& link : facility.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree240(const Facility240& facility,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node240* node : distinct_nodes240(facility))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link240* link :
       distinct_links240(facility)) {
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
inline std::size_t component_count240(
    const Facility240& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node240* node : distinct_nodes240(facility))
    node_ids.insert(node->id);
  for (const Link240* link :
       distinct_links240(facility)) {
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

inline std::size_t node_kind_count240(const Facility240& facility,
                                      NodeKind240 kind) {
  std::size_t count = 0;
  for (const Node240* node : distinct_nodes240(facility))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count240(
    const Facility240& facility, LinkKind240 kind) {
  std::size_t count = 0;
  for (const Link240* link :
       distinct_links240(facility))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count240(
    const Facility240& facility) {
  std::set<int> seen;
  for (const Node240* node : distinct_nodes240(facility))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count240(
    const Facility240& facility) {
  std::set<int> seen;
  for (const Link240* link :
       distinct_links240(facility))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_channel_class_count240(
    const Facility240& facility) {
  std::set<int> seen;
  for (const Link240* link :
       distinct_links240(facility))
    seen.insert(static_cast<int>(link->channel_class));
  return seen.size();
}

inline std::int64_t total_length240(
    const Facility240& facility) {
  std::int64_t total = 0;
  for (const Link240* link :
       distinct_links240(facility))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_scheduling_transfer240(
    const Facility240& facility) {
  std::int64_t total = 0;
  for (const Link240* link :
       distinct_links240(facility))
    total += link->scheduling_transfer_milli_units_day;
  return total;
}

inline std::int64_t total_link_scheduling_capacity240(
    const Facility240& facility) {
  std::int64_t total = 0;
  for (const Link240* link :
       distinct_links240(facility))
    total += link->scheduling_capacity_milli_units_day;
  return total;
}

// Mean link service radius, milli km; zero with
// no links.
inline std::int64_t mean_service_radius240(
    const Facility240& facility) {
  const std::size_t count = distinct_links240(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link240* link :
       distinct_links240(facility))
    total += link->service_radius_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_leg_count240(
    const Facility240& facility) {
  const std::size_t count = distinct_links240(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link240* link :
       distinct_links240(facility))
    total += link->leg_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// ReliefCategory inbound minus resource outbound minus resource losses
// losses,
// milli units per day; zero is exact authored
// resource conservation.
inline std::int64_t resource_residual240(
    const Facility240& facility) {
  return facility.resource_inbound_milli_units_day -
         facility.resource_outbound_milli_units_day -
         facility.resource_losses_milli_units_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille240(
    const Facility240& facility) {
  if (facility.daily_relief_capacity_milli_units <= 0) return 0;
  return facility.daily_relief_demand_milli_units * 1000 /
         facility.daily_relief_capacity_milli_units;
}

// Authored scheduling_loss at the authored relief_office and scheduling_loss
// share, milli units/day: scheduling_transfer_milli_units_day *
// scheduling_loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored scheduling_loss is returned so no
// scheduling_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_scheduling_loss240(const Link240& link) {
  if (link.scheduling_transfer_milli_units_day < 0 ||
      link.scheduling_transfer_milli_units_day > kMaxLinkTransferMilliUnitsDay240 ||
      link.scheduling_loss_share_milli_permille < 0 ||
      link.scheduling_loss_share_milli_permille >
          kMaxSchedulingLossShareMilliPermille240)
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
inline std::int64_t connectivity_permille240(
    const Facility240& facility) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links240(facility).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count240(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count240(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_channel_class_count240(facility)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count240(facility);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Quality figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t quality_permille240(
    const Facility240& facility) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille240(facility) / 2);
  const std::int64_t score =
      connectivity_permille240(facility) - penalty;
  return score < 0 ? 0 : score;
}

// Mean relief stage over distinct relief-bank /
// transfer-bank authoring nodes, milli stages; zero
// with no authoring node.
inline std::int64_t mean_relief_stage240(
    const Facility240& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node240* node : distinct_nodes240(facility))
    if (node->kind == NodeKind240::ReliefBank ||
        node->kind == NodeKind240::RegistryBank) {
      total += node->relief_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock scheduling need over distinct
// relief-bank / transfer-bank authoring nodes, milli
// units/day.
inline std::int64_t total_scheduling_need240(
    const Facility240& facility) {
  std::int64_t total = 0;
  for (const Node240* node : distinct_nodes240(facility))
    if (node->kind == NodeKind240::ReliefBank ||
        node->kind == NodeKind240::RegistryBank)
      total += node->scheduling_need_milli_units_day;
  return total;
}

// Mean caseworker need over distinct relief-bank /
// transfer-bank authoring nodes, milli units/day;
// zero with no authoring node.
inline std::int64_t mean_caseworker_need240(
    const Facility240& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node240* node : distinct_nodes240(facility))
    if (node->kind == NodeKind240::ReliefBank ||
        node->kind == NodeKind240::RegistryBank) {
      total += node->caseworker_need_milli_units_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state240(const State240& state) {
  if (!state.authored_only)
    return detail::err240("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxFacilitys240)
    return detail::err240(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_facility < 1 ||
      state.max_nodes_per_facility > kMaxNodesPerFacility240)
    return detail::err240(
        "MaxNodesInvalid",
        "max_nodes_per_facility=" +
            std::to_string(state.max_nodes_per_facility));
  if (state.max_links_per_facility < 1 ||
      state.max_links_per_facility >
          kMaxLinksPerFacility240)
    return detail::err240(
        "MaxLinksInvalid",
        "max_links_per_facility=" +
            std::to_string(state.max_links_per_facility));
  if (state.max_total_length_per_facility < 1 ||
      state.max_total_length_per_facility > 4000000000000LL)
    return detail::err240(
        "MaxTotalLengthInvalid",
        "max_total_length_per_facility=" +
            std::to_string(state.max_total_length_per_facility));
  if (state.facilities.size() > kMaxFacilitys240)
    return detail::err240(
        "FacilityCountOverCap",
        "count=" + std::to_string(state.facilities.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Facility240& facility : state.facilities) {
    if (!detail::valid_id240(facility.id, kMaxIdLength240))
      return detail::err240("FacilityIdInvalid",
                            "id=" + facility.id);
    if (facility.name.size() > kMaxNameLength240 ||
        !detail::control_free240(facility.name))
      return detail::err240("FacilityNameInvalid",
                            "id=" + facility.id);
    if (!wide(facility.service_span_milli_km) ||
        !wide(facility.site_area_milli_m2) ||
        !wide(facility.response_power_milli_kw) ||
        !wide(facility.daily_relief_demand_milli_units) ||
        !wide(facility.daily_relief_capacity_milli_units) ||
        !wide(facility.resource_inbound_milli_units_day) ||
        !wide(facility.resource_outbound_milli_units_day) ||
        !wide(facility.resource_losses_milli_units_day) ||
        !wide(facility.availability_share_milli_permille) ||
        !wide(facility.temperature_milli_c))
      return detail::err240("FacilityParameterInvalid",
                            "id=" + facility.id);
    if (facility.nodes.size() > kMaxNodesPerFacility240)
      return detail::err240(
          "NodeCountOverCap",
          "id=" + facility.id +
              ":count=" + std::to_string(facility.nodes.size()));
    for (const Node240& node : facility.nodes) {
      if (!detail::valid_id240(node.id, kMaxNodeIdLength240))
        return detail::err240(
            "NodeIdInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength240 ||
          !detail::control_free240(node.name))
        return detail::err240(
            "NodeNameInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.relief_readiness_share_milli_permille) ||
          !wide(node.scheduling_capacity_milli_units_day) ||
          !wide(node.net_resource_transfer_milli_units_day) ||
          !wide(node.assigned_caseworkers_milli_units) ||
          !wide(node.caseworker_capacity_milli_units) ||
          !wide(node.relief_stage_milli) ||
          !wide(node.scheduling_need_milli_units_day) ||
          !wide(node.caseworker_need_milli_units_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err240(
            "NodeParameterInvalid",
            "facility=" + facility.id + ":node=" + node.id);
    }
    if (facility.links.size() > kMaxLinksPerFacility240)
      return detail::err240(
          "LinkCountOverCap",
          "id=" + facility.id + ":count=" +
              std::to_string(facility.links.size()));
    for (const Link240& link : facility.links) {
      if (!detail::valid_id240(link.id, kMaxNodeIdLength240))
        return detail::err240(
            "LinkIdInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength240 ||
          !detail::control_free240(link.name))
        return detail::err240(
            "LinkNameInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (!detail::valid_id240(link.from_node,
                               kMaxNodeIdLength240) ||
          !detail::valid_id240(link.to_node,
                               kMaxNodeIdLength240))
        return detail::err240(
            "LinkNodeInvalid",
            "facility=" + facility.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.leg_count_milli) ||
          !wide(link.caseworker_capacity_milli_persons) ||
          !wide(link.service_radius_milli_km) ||
          !wide(link.scheduling_loss_share_milli_permille) ||
          !wide(link.scheduling_transfer_milli_units_day) ||
          !wide(link.scheduling_capacity_milli_units_day) ||
          !wide(link.scheduling_loss_milli_units_day))
        return detail::err240(
            "LinkParameterInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic240 {
  DiagnosticKind240 kind =
      DiagnosticKind240::ParameterOutOfRange;
  std::string entity;     // facility / node / link / facilities
  std::string subject;    // facility id (or facilities)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // facility row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic240 make_diagnostic240(
    DiagnosticKind240 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic240 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err240(diagnostic_kind_name240(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain240 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain240> facility_domains240(
    const Facility240& facility) {
  std::vector<ParamDomain240> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain240 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("service_span_milli_km", facility.service_span_milli_km,
      kMinServiceSpanMilliKm240, kMaxServiceSpanMilliKm240);
  add("site_area_milli_m2", facility.site_area_milli_m2,
      1, kMaxSiteAreaMilliM2240);
  add("response_power_milli_kw", facility.response_power_milli_kw,
      0, kMaxOperatingPowerMilliKw240);
  add("daily_relief_demand_milli_units",
      facility.daily_relief_demand_milli_units, 0,
      kMaxDailyReliefMilliUnits240);
  add("daily_relief_capacity_milli_units",
      facility.daily_relief_capacity_milli_units, 0,
      kMaxDailyReliefMilliUnits240);
  add("resource_inbound_milli_units_day",
      facility.resource_inbound_milli_units_day, 0,
      kMaxReliefCategoryMilliUnitsDay240);
  add("resource_outbound_milli_units_day",
      facility.resource_outbound_milli_units_day, 0, kMaxReliefCategoryMilliUnitsDay240);
  add("resource_losses_milli_units_day",
      facility.resource_losses_milli_units_day, 0,
      kMaxReliefCategoryMilliUnitsDay240);
  add("availability_share_milli_permille",
      facility.availability_share_milli_permille, 0,
      kMaxAvailabilityShareMilliPermille240);
  add("temperature_milli_c", facility.temperature_milli_c,
      kMinTemperatureMilliC240, kMaxTemperatureMilliC240);
  return domains;
}
inline std::vector<ParamDomain240> node_domains240(
    const Node240& node) {
  std::vector<ParamDomain240> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain240 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM240,
      kMaxCoordinateMilliM240);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM240,
      kMaxCoordinateMilliM240);
  add("relief_readiness_share_milli_permille",
      node.relief_readiness_share_milli_permille,
      kMinReliefReadinessShareMilliPermille240,
      kMaxReliefReadinessShareMilliPermille240);
  add("scheduling_capacity_milli_units_day", node.scheduling_capacity_milli_units_day,
      0, kMaxNodeLineCapacityMilliUnitsDay240);
  add("net_resource_transfer_milli_units_day", node.net_resource_transfer_milli_units_day,
      -kMaxNetResourceTransferMilliUnitsDay240, kMaxNetResourceTransferMilliUnitsDay240);
  add("assigned_caseworkers_milli_units", node.assigned_caseworkers_milli_units,
      0, kMaxOccupiedCaseworkerMilliUnits240);
  add("caseworker_capacity_milli_units",
      node.caseworker_capacity_milli_units, 0,
      kMaxOccupiedCaseworkerMilliUnits240);
  add("relief_stage_milli", node.relief_stage_milli, 0,
      kMaxHandlingStageMilli240);
  add("scheduling_need_milli_units_day",
      node.scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay240);
  add("caseworker_need_milli_units_day",
      node.caseworker_need_milli_units_day, 0,
      kMaxCaseworkerNeedMilliUnitsDay240);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC240, kMaxTemperatureMilliC240);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC240, kMaxTemperatureMilliC240);
  return domains;
}
inline std::vector<ParamDomain240> link_domains240(
    const Link240& link) {
  std::vector<ParamDomain240> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain240 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm240);
  add("leg_count_milli", link.leg_count_milli,
      kMinLegCountMilli240, kMaxLegCountMilli240);
  add("caseworker_capacity_milli_persons", link.caseworker_capacity_milli_persons, kMinCaseworkerCapacityMilliPersons240,
      kMaxCaseworkerCapacityMilliPersons240);
  add("service_radius_milli_km", link.service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm240);
  add("scheduling_loss_share_milli_permille",
      link.scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille240);
  add("scheduling_transfer_milli_units_day", link.scheduling_transfer_milli_units_day, 0,
      kMaxLinkTransferMilliUnitsDay240);
  add("scheduling_capacity_milli_units_day",
      link.scheduling_capacity_milli_units_day, 0,
      kMaxLinkTransferMilliUnitsDay240);
  add("scheduling_loss_milli_units_day", link.scheduling_loss_milli_units_day, 0,
      kMaxSchedulingLossMilliUnitsDay240);
  return domains;
}
// First facility_kind rule the facility breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string facility_kind_conflict240(
    const Facility240& facility, std::string* field) {
  const FacilityKindRange240 range =
      facility_kind_range240(facility.kind);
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
inline std::string link_conflict240(
    const Facility240& facility, const Link240& link,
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
  if (link.kind == LinkKind240::RegistryRoute &&
      facility.kind != FacilityKind240::ReliefStation &&
      facility.kind != FacilityKind240::MarriageRegistryStation &&
      facility.kind != FacilityKind240::CommunityServiceStation &&
      facility.kind != FacilityKind240::WelfareHome)
    return conflict(
        "kind",
        std::string("kind=registry_route:facility_kind=") +
            facility_kind_name240(facility.kind) +
            ":expected=relief_station_or_marriage_registry_station_or_"
            "community_service_station_or_welfare_home");
  if (link.channel_class == ChannelClass240::EmergencyReliefDispatch &&
      facility.kind != FacilityKind240::DisasterReliefSupplyStation &&
      facility.kind != FacilityKind240::MarriageRegistryStation &&
      facility.kind != FacilityKind240::CommunityServiceStation)
    return conflict(
        "channel_class",
        std::string("channel_class=emergency_relief_dispatch:facility_kind=") +
            facility_kind_name240(facility.kind) +
            ":expected=disaster_relief_supply_station_or_marriage_registry_station_or_"
            "community_service_station");
  if (facility.kind == FacilityKind240::DisasterReliefSupplyStation &&
      link.channel_class != ChannelClass240::EmergencyReliefDispatch)
    return conflict(
        "channel_class",
        std::string("channel_class=") +
            channel_class_name240(link.channel_class) +
            ":facility_kind=disaster_relief_supply_station:expected=emergency_relief_dispatch");
  if (facility.kind == FacilityKind240::FuneralServiceStation &&
      link.service_radius_milli_km >
          kMaxFuneralServiceStationServiceRadiusMilliDm240)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=funeral_service_station:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxFuneralServiceStationServiceRadiusMilliDm240));
  if (facility.kind == FacilityKind240::SubsistenceReviewStation &&
      link.service_radius_milli_km >
          kMaxSubsistenceReviewStationServiceRadiusMilliDm240)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=subsistence_review_station:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxSubsistenceReviewStationServiceRadiusMilliDm240));
  if (facility.kind == FacilityKind240::DisasterReliefSupplyStation &&
      link.scheduling_loss_share_milli_permille >
          kMaxDisasterReliefSupplyStationSchedulingLossShareMilliPermille240)
    return conflict(
        "scheduling_loss_share_milli_permille",
        "facility_kind=disaster_relief_supply_station:scheduling_loss_share_milli_permille=" +
            std::to_string(link.scheduling_loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxDisasterReliefSupplyStationSchedulingLossShareMilliPermille240));
  if (link.service_radius_milli_km >= 0 &&
      link.service_radius_milli_km <
          facility.service_span_milli_km &&
      facility.service_span_milli_km >=
          kMinServiceSpanMilliKm240 &&
      facility.service_span_milli_km <=
          kMaxServiceSpanMilliKm240)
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
  const Node240* from = facility.find_node(link.from_node);
  const Node240* to = facility.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind240::CivilStationRoad &&
        from->kind != NodeKind240::CaseReviewBench &&
        to->kind != NodeKind240::CaseReviewBench)
      return conflict(
          "kind",
          "kind=civil_station_road:from_kind=" +
              std::string(node_kind_name240(from->kind)) +
              ":to_kind=" + node_kind_name240(to->kind) +
              ":expected=case_review_bench_node_at_an_end");
    if (link.kind == LinkKind240::BackupRegistryRoute &&
        from->kind != NodeKind240::ReliefArchiveYard &&
        from->kind != NodeKind240::AssistanceLane &&
        to->kind != NodeKind240::ReliefArchiveYard &&
        to->kind != NodeKind240::AssistanceLane)
      return conflict(
          "kind",
          "kind=backup_registry_route:from_kind=" +
              std::string(node_kind_name240(from->kind)) +
              ":to_kind=" + node_kind_name240(to->kind) +
              ":expected=relief_archive_yard_or_assistance_lane_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored scheduling_loss disagrees with scheduling transfer times
// scheduling-loss share; empty when it agrees within ten
// percent plus 1000 milli units/day.
inline std::string scheduling_loss_conflict240(
    const Link240& link, std::string* field) {
  const std::int64_t expected =
      expected_scheduling_loss240(link);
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
inline std::string link_signature240(
    const Link240& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name240(link.kind) + "|" +
         channel_class_name240(link.channel_class) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.leg_count_milli) + "|" +
         std::to_string(link.caseworker_capacity_milli_persons) + "|" +
         std::to_string(link.service_radius_milli_km) + "|" +
         std::to_string(link.scheduling_loss_share_milli_permille) + "|" +
         std::to_string(link.scheduling_transfer_milli_units_day) + "|" +
         std::to_string(link.scheduling_capacity_milli_units_day) + "|" +
         std::to_string(link.scheduling_loss_milli_units_day);
}
}  // namespace detail

inline std::vector<Diagnostic240> diagnostics240(
    const State240& state) {
  std::vector<Diagnostic240> out;
  if (state.facilities.size() > state.capacity) {
    out.push_back(detail::make_diagnostic240(
        DiagnosticKind240::CapacityExceeded, "facilities",
        "facilities", "capacity", state.facilities.size(), 0,
        "facilities=" + std::to_string(state.facilities.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility240& facility = state.facilities[i];
    if (!seen_facilities.insert(facility.id).second) {
      out.push_back(detail::make_diagnostic240(
          DiagnosticKind240::DuplicateFacilityId, "facility",
          facility.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank240(facility.name)) {
      out.push_back(detail::make_diagnostic240(
          DiagnosticKind240::EmptyFacilityName, "facility",
          facility.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain240& domain :
         detail::facility_domains240(facility)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic240(
          DiagnosticKind240::ParameterOutOfRange, "facility",
          facility.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::facility_kind_conflict240(facility, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic240(
          DiagnosticKind240::FacilityKindConflict, "facility",
          facility.id, conflict_field, i, 0,
          std::string("facility_kind=") +
              facility_kind_name240(facility.kind) + ":" +
              conflict));
    }
    if (resource_residual240(facility) != 0) {
      out.push_back(detail::make_diagnostic240(
          DiagnosticKind240::ResourceImbalance, "facility",
          facility.id, "resource_inbound_milli_units_day", i, 0,
          "resource_inbound_milli_units_day=" +
              std::to_string(facility.resource_inbound_milli_units_day) +
              ":resource_outbound_milli_units_day=" +
              std::to_string(facility.resource_outbound_milli_units_day) +
              ":resource_losses_milli_units_day=" +
              std::to_string(
                  facility.resource_losses_milli_units_day) +
              ":residual=" +
              std::to_string(resource_residual240(facility)) +
              ":expected=resource_inbound_equals_outbound_plus_losses"));
    }
    if (facility.daily_relief_demand_milli_units >
        facility.daily_relief_capacity_milli_units) {
      out.push_back(detail::make_diagnostic240(
          DiagnosticKind240::CapacityExceeded, "facility",
          facility.id, "daily_relief_capacity_milli_units", i, 0,
          "daily_relief_demand_milli_units=" +
              std::to_string(
                  facility.daily_relief_demand_milli_units) +
              ":daily_relief_capacity_milli_units=" +
              std::to_string(
                  facility.daily_relief_capacity_milli_units)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node240& node : facility.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node240& node = facility.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::DuplicateNodeId, "node",
            facility.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain240& domain :
           detail::node_domains240(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::ParameterOutOfRange, "node",
            facility.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree240(facility, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::IsolatedNode, "node", facility.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name240(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind240::RegistryGate &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=registry_gate:degree=" +
                std::to_string(degree) +
                ":expected=registry_gate_degree_one"));
      } else if (node.kind == NodeKind240::ReliefOffice &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=relief_office:degree=" +
                std::to_string(degree) +
                ":expected=scheduling_degree_at_least_two"));
      }
      // Net resource transfer sign must agree with the node kind:
      // service_kiosk >= 0, registry_bank <= 0, passive
      // exactly 0, relief_bank either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind240::ServiceKiosk &&
          node.kind != NodeKind240::RegistryBank &&
          node.kind != NodeKind240::ReliefBank;
      if ((node.kind == NodeKind240::ServiceKiosk &&
           node.net_resource_transfer_milli_units_day < 0) ||
          (node.kind == NodeKind240::RegistryBank &&
           node.net_resource_transfer_milli_units_day > 0) ||
          (passive && node.net_resource_transfer_milli_units_day != 0)) {
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::TopologyConflict, "node",
            facility.id, node.id + ":net_resource_transfer_milli_units_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name240(node.kind) +
                ":net_resource_transfer_milli_units_day=" +
                std::to_string(node.net_resource_transfer_milli_units_day) +
                ":expected=net_transfer_sign_matches_kind"));
      }
      if (node.net_resource_transfer_milli_units_day >
              node.scheduling_capacity_milli_units_day ||
          node.net_resource_transfer_milli_units_day <
              -node.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::CapacityExceeded, "node",
            facility.id, node.id + ":scheduling_capacity_milli_units_day",
            i, s,
            "node=" + node.id + ":net_resource_transfer_milli_units_day=" +
                std::to_string(node.net_resource_transfer_milli_units_day) +
                ":scheduling_capacity_milli_units_day=" +
                std::to_string(node.scheduling_capacity_milli_units_day)));
      }
      if (node.kind != NodeKind240::ReliefBank &&
          (node.assigned_caseworkers_milli_units != 0 ||
           node.caseworker_capacity_milli_units != 0)) {
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::TopologyConflict, "node",
            facility.id, node.id + ":assigned_caseworkers_milli_units",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name240(node.kind) +
                ":assigned_caseworkers_milli_units=" +
                std::to_string(node.assigned_caseworkers_milli_units) +
                ":caseworker_capacity_milli_units=" +
                std::to_string(
                    node.caseworker_capacity_milli_units) +
                ":expected=relief_bank_node_only"));
      }
      if (node.kind == NodeKind240::ReliefBank &&
          node.net_resource_transfer_milli_units_day != 0 &&
          node.caseworker_capacity_milli_units == 0) {
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::TopologyConflict, "node",
            facility.id, node.id + ":caseworker_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":kind=relief_bank:net_resource_transfer_milli_units_day=" +
                std::to_string(node.net_resource_transfer_milli_units_day) +
                ":caseworker_capacity_milli_units=0"
                ":expected=caseworker_capacity_for_net_transfer"));
      }
      if (node.assigned_caseworkers_milli_units >
          node.caseworker_capacity_milli_units) {
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::CapacityExceeded, "node",
            facility.id, node.id + ":caseworker_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":assigned_caseworkers_milli_units=" +
                std::to_string(node.assigned_caseworkers_milli_units) +
                ":caseworker_capacity_milli_units=" +
                std::to_string(
                    node.caseworker_capacity_milli_units)));
      }
      // ReliefCategory definition agreement, backlog,
      // caseworker_saturation and temperature window. Only
      // relief_bank / registry_bank author a relief category.
      const bool authoring =
          node.kind == NodeKind240::ReliefBank ||
          node.kind == NodeKind240::RegistryBank;
      if ((authoring && node.relief_category == ReliefCategory240::Empty) ||
          (!authoring && node.relief_category != ReliefCategory240::Empty) ||
          (authoring &&
           (node.relief_stage_milli < 1000 ||
            node.scheduling_need_milli_units_day <= 0 ||
            node.caseworker_need_milli_units_day <= 0)) ||
          (!authoring &&
           (node.relief_stage_milli != 0 ||
            node.scheduling_need_milli_units_day != 0 ||
            node.caseworker_need_milli_units_day != 0))) {
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::TopologyConflict, "node",
            facility.id, node.id + ":relief_category", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name240(node.kind) +
                ":relief_category=" + relief_category_name240(node.relief_category) +
                ":relief_stage_milli=" +
                std::to_string(node.relief_stage_milli) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":caseworker_need_milli_units_day=" +
                std::to_string(
                    node.caseworker_need_milli_units_day) +
                ":expected=relief_category_definition_matches_kind"));
      }
      if (authoring && node.relief_category != ReliefCategory240::Empty &&
          node.scheduling_need_milli_units_day > 0 &&
          node.relief_readiness_share_milli_permille <
              node.scheduling_need_milli_units_day *
                  kBacklogPerSchedulingNeed240) {
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::BacklogRisk, "node", facility.id,
            node.id + ":relief_readiness_share_milli_permille", i, s,
            "node=" + node.id +
                ":relief_category=" + relief_category_name240(node.relief_category) +
                ":relief_readiness_share_milli_permille=" +
                std::to_string(
                    node.relief_readiness_share_milli_permille) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":expected=relief_readiness_share_at_least_twenty_per_"
                "scheduling_need"));
      }
      // CaseworkerSaturation: assigned caseworkers above 900 permille
      // of caseworker capacity; subsistence_allowance_category relief_category and
      // disaster_relief_supply_station facilities are exempt.
      if (node.kind == NodeKind240::ReliefBank &&
          node.relief_category != ReliefCategory240::Empty &&
          node.relief_category != ReliefCategory240::SubsistenceAllowanceCategory &&
          facility.kind != FacilityKind240::DisasterReliefSupplyStation &&
          node.caseworker_capacity_milli_units > 0 &&
          node.assigned_caseworkers_milli_units * 1000 >
              kCaseworkerSaturationOccupancyPermille240 *
                  node.caseworker_capacity_milli_units) {
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::CaseworkerSaturationRisk, "node", facility.id,
            node.id + ":assigned_caseworkers_milli_units", i, s,
            "node=" + node.id +
                ":relief_category=" + relief_category_name240(node.relief_category) +
                ":assigned_caseworkers_milli_units=" +
                std::to_string(node.assigned_caseworkers_milli_units) +
                ":caseworker_capacity_milli_units=" +
                std::to_string(
                    node.caseworker_capacity_milli_units) +
                ":expected=stored_at_most_900_permille_of_"
                "caseworker_capacity_or_subsistence_allowance_category_or_"
                "disaster_relief_supply_station_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (authoring && node.relief_category != ReliefCategory240::Empty &&
           (facility.temperature_milli_c <
                node.temp_min_milli_c ||
            facility.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::TemperatureConflict, "node",
            facility.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":relief_category=" + relief_category_name240(node.relief_category) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":facility_temperature_milli_c=" +
                std::to_string(facility.temperature_milli_c) +
                ":expected=ambient_inside_relief_category_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link240& link = facility.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::DuplicateLink, "link",
            facility.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature240(link))
               .second) {
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::DuplicateLink, "link",
            facility.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain240& domain :
           detail::link_domains240(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::ParameterOutOfRange, "link",
            facility.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict240(facility, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::TopologyConflict, "link",
            facility.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::scheduling_loss_conflict240(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::SchedulingLossConflict, "link",
            facility.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.scheduling_transfer_milli_units_day >
          link.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::CapacityExceeded, "link",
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
        out.push_back(detail::make_diagnostic240(
            DiagnosticKind240::DanglingNode, "link",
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
    const std::size_t components = component_count240(facility);
    if (components > 1) {
      out.push_back(detail::make_diagnostic240(
          DiagnosticKind240::DisconnectedComponent, "facility",
          facility.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (facility.nodes.size() > state.max_nodes_per_facility) {
      out.push_back(detail::make_diagnostic240(
          DiagnosticKind240::CapacityExceeded, "facility",
          facility.id, "nodes", i, facility.nodes.size(),
          "nodes=" + std::to_string(facility.nodes.size()) +
              ":max_nodes_per_facility=" +
              std::to_string(state.max_nodes_per_facility)));
    }
    if (facility.links.size() >
        state.max_links_per_facility) {
      out.push_back(detail::make_diagnostic240(
          DiagnosticKind240::CapacityExceeded, "facility",
          facility.id, "links", i, facility.links.size(),
          "links=" +
              std::to_string(facility.links.size()) +
              ":max_links_per_facility=" +
              std::to_string(state.max_links_per_facility)));
    }
    const std::int64_t total = total_length240(facility);
    if (total > state.max_total_length_per_facility) {
      out.push_back(detail::make_diagnostic240(
          DiagnosticKind240::CapacityExceeded, "facility",
          facility.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_facility=" +
              std::to_string(state.max_total_length_per_facility)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count240(const State240& state) {
  return diagnostics240(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, facility_kind conflict, relief_office imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason240(
    const State240& state, const std::string& facility_id) {
  std::size_t rows = 0;
  for (const Facility240& row : state.facilities)
    if (row.id == facility_id) ++rows;
  if (rows > 1) return "DuplicateFacilityId";
  for (const Diagnostic240& diagnostic :
       diagnostics240(state)) {
    if (diagnostic.subject != facility_id) continue;
    if (diagnostic.kind == DiagnosticKind240::EmptyFacilityName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind240::DuplicateFacilityId)
      continue;
    return diagnostic_kind_name240(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct FacilityEvaluation240 {
  std::string facility_id;
  bool known = false;
  bool withheld = true;
  FacilityKind240 kind = FacilityKind240::ReliefStation;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t scheduling_count = 0;
  std::size_t service_kiosk_count = 0;
  std::size_t registry_bank_count = 0;
  std::size_t relief_bank_count = 0;
  std::int64_t total_net_resource_transfer_milli_units_day = 0;
  std::int64_t total_assigned_caseworkers_milli_units = 0;
  std::int64_t total_caseworker_capacity_milli_units = 0;
  std::int64_t caseworker_fill_permille = 0;
  std::int64_t mean_relief_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::int64_t mean_caseworker_need_milli_units_day = 0;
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
  std::int64_t quality_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline FacilityEvaluation240 evaluate_facility240(
    const State240& state, const std::string& facility_id) {
  FacilityEvaluation240 evaluation;
  evaluation.facility_id = facility_id;
  const Facility240* facility = state.find_facility(facility_id);
  if (facility == nullptr) {
    evaluation.status = detail::err240(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=UnknownFacility");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = facility->kind;
  evaluation.node_count = distinct_nodes240(*facility).size();
  evaluation.link_count =
      distinct_links240(*facility).size();
  evaluation.component_count = component_count240(*facility);
  evaluation.scheduling_count =
      node_kind_count240(*facility, NodeKind240::ReliefOffice);
  evaluation.service_kiosk_count =
      node_kind_count240(*facility, NodeKind240::ServiceKiosk);
  evaluation.registry_bank_count =
      node_kind_count240(*facility, NodeKind240::RegistryBank);
  evaluation.relief_bank_count =
      node_kind_count240(*facility, NodeKind240::ReliefBank);
  for (const Node240* node : distinct_nodes240(*facility)) {
    evaluation.total_net_resource_transfer_milli_units_day +=
        node->net_resource_transfer_milli_units_day;
    evaluation.total_assigned_caseworkers_milli_units +=
        node->assigned_caseworkers_milli_units;
    evaluation.total_caseworker_capacity_milli_units +=
        node->caseworker_capacity_milli_units;
  }
  if (evaluation.total_caseworker_capacity_milli_units > 0)
    evaluation.caseworker_fill_permille =
        evaluation.total_assigned_caseworkers_milli_units * 1000 /
        evaluation.total_caseworker_capacity_milli_units;
  evaluation.mean_relief_stage_milli =
      mean_relief_stage240(*facility);
  evaluation.total_scheduling_need_milli_units_day =
      total_scheduling_need240(*facility);
  evaluation.mean_caseworker_need_milli_units_day =
      mean_caseworker_need240(*facility);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count240(*facility);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count240(*facility);
  evaluation.distinct_channel_class_count =
      distinct_channel_class_count240(*facility);
  evaluation.total_length_milli_km = total_length240(*facility);
  evaluation.total_link_scheduling_transfer_milli_units_day =
      total_link_scheduling_transfer240(*facility);
  evaluation.total_link_scheduling_capacity_milli_units_day =
      total_link_scheduling_capacity240(*facility);
  evaluation.mean_service_radius_milli_km =
      mean_service_radius240(*facility);
  evaluation.mean_leg_count_milli =
      mean_leg_count240(*facility);
  evaluation.resource_residual_milli_units_day =
      resource_residual240(*facility);
  evaluation.demand_ratio_permille =
      demand_ratio_permille240(*facility);
  evaluation.connectivity_permille =
      connectivity_permille240(*facility);
  evaluation.quality_permille = quality_permille240(*facility);
  const std::string reason =
      detail::withheld_reason240(state, facility_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err240(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct FacilityRow240 {
  std::string facility_id;
  std::string name;
  std::string kind;
  std::int64_t site_area_milli_m2 = 0;
  std::int64_t response_power_milli_kw = 0;
  std::int64_t daily_relief_demand_milli_units = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t registry_bank_count = 0;
  std::int64_t mean_relief_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<FacilityRow240> facility_rows240(
    const State240& state) {
  const std::vector<Diagnostic240> diagnostics =
      diagnostics240(state);
  std::vector<FacilityRow240> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility240& facility = state.facilities[i];
    FacilityRow240 row;
    row.facility_id = facility.id;
    row.name = facility.name;
    row.kind = facility_kind_name240(facility.kind);
    row.site_area_milli_m2 = facility.site_area_milli_m2;
    row.response_power_milli_kw = facility.response_power_milli_kw;
    row.daily_relief_demand_milli_units =
        facility.daily_relief_demand_milli_units;
    row.node_count = distinct_nodes240(facility).size();
    row.link_count = distinct_links240(facility).size();
    row.registry_bank_count =
        node_kind_count240(facility, NodeKind240::RegistryBank);
    row.mean_relief_stage_milli =
        mean_relief_stage240(facility);
    row.connectivity_permille =
        connectivity_permille240(facility);
    row.demand_ratio_permille =
        demand_ratio_permille240(facility);
    row.status = "ok";
    for (const Diagnostic240& diagnostic : diagnostics) {
      if (diagnostic.subject == facility.id &&
          diagnostic.index == i &&
          diagnostic.entity != "facilities") {
        row.status = diagnostic_kind_name240(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(facility.id).second && row.status == "ok")
      row.status = "DuplicateFacilityId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow240 {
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

inline std::vector<LinkRow240> link_rows240(
    const State240& state) {
  const std::vector<Diagnostic240> diagnostics =
      diagnostics240(state);
  std::vector<LinkRow240> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility240& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link240& link = facility.links[s];
      LinkRow240 row;
      row.facility_id = facility.id;
      row.link_id = link.id;
      row.kind = link_kind_name240(link.kind);
      row.channel_class = channel_class_name240(link.channel_class);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.service_radius_milli_km = link.service_radius_milli_km;
      row.scheduling_transfer_milli_units_day = link.scheduling_transfer_milli_units_day;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic240& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name240(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow240 {
  std::string facility_id;
  std::string node_id;
  std::string kind;
  std::string relief_category;
  std::int64_t relief_stage_milli = 0;
  std::int64_t relief_readiness_share_milli_permille = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t caseworker_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow240> node_rows240(
    const State240& state) {
  const std::vector<Diagnostic240> diagnostics =
      diagnostics240(state);
  std::vector<NodeRow240> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility240& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node240& node = facility.nodes[s];
      NodeRow240 row;
      row.facility_id = facility.id;
      row.node_id = node.id;
      row.kind = node_kind_name240(node.kind);
      row.relief_category = relief_category_name240(node.relief_category);
      row.relief_stage_milli = node.relief_stage_milli;
      row.relief_readiness_share_milli_permille =
          node.relief_readiness_share_milli_permille;
      row.scheduling_need_milli_units_day =
          node.scheduling_need_milli_units_day;
      row.caseworker_need_milli_units_day =
          node.caseworker_need_milli_units_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic240& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name240(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary240 {
  std::size_t facility_count = 0;
  std::size_t distinct_facility_count = 0;
  std::size_t node_count = 0;     // distinct facilities/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct facilities (a
  // withheld facility still contributes its authored
  // numbers here, as in road167; the per-facility
  // evaluation is what withholds).
  std::int64_t total_daily_relief_demand_milli_units = 0;
  std::int64_t mean_daily_relief_demand_milli_units = 0;
  std::int64_t total_site_area_milli_m2 = 0;
  std::int64_t mean_site_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_resource_outbound_milli_units_day = 0;
  std::int64_t total_resource_inbound_milli_units_day = 0;
  std::int64_t total_resource_losses_milli_units_day = 0;
  std::int64_t total_assigned_caseworkers_milli_units = 0;
  std::int64_t total_caseworker_capacity_milli_units = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t registry_bank_count = 0;
  std::size_t relief_bank_count = 0;
  std::int64_t mean_relief_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::size_t withheld_facility_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t facility_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary240 summary240(const State240& state) {
  Summary240 summary;
  summary.facility_count = state.facilities.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t relief_stage_sum = 0;
  std::set<std::string> seen;
  for (const Facility240& facility : state.facilities) {
    if (!seen.insert(facility.id).second) continue;
    ++summary.distinct_facility_count;
    summary.node_count += distinct_nodes240(facility).size();
    summary.link_count +=
        distinct_links240(facility).size();
    summary.total_daily_relief_demand_milli_units +=
        facility.daily_relief_demand_milli_units;
    summary.total_site_area_milli_m2 +=
        facility.site_area_milli_m2;
    summary.total_length_milli_km += total_length240(facility);
    summary.total_resource_outbound_milli_units_day +=
        facility.resource_outbound_milli_units_day;
    summary.total_resource_inbound_milli_units_day +=
        facility.resource_inbound_milli_units_day;
    summary.total_resource_losses_milli_units_day +=
        facility.resource_losses_milli_units_day;
    for (const Node240* node : distinct_nodes240(facility)) {
      summary.total_assigned_caseworkers_milli_units +=
          node->assigned_caseworkers_milli_units;
      summary.total_caseworker_capacity_milli_units +=
          node->caseworker_capacity_milli_units;
    }
    temperature_sum += facility.temperature_milli_c;
    connectivity_sum += connectivity_permille240(facility);
    summary.registry_bank_count +=
        node_kind_count240(facility, NodeKind240::RegistryBank);
    summary.relief_bank_count +=
        node_kind_count240(facility, NodeKind240::ReliefBank);
    summary.total_scheduling_need_milli_units_day +=
        total_scheduling_need240(facility);
    for (const Node240* node : distinct_nodes240(facility))
      if (node->kind == NodeKind240::ReliefBank ||
          node->kind == NodeKind240::RegistryBank)
        relief_stage_sum += node->relief_stage_milli;
    if (evaluate_facility240(state, facility.id).withheld)
      ++summary.withheld_facility_count;
  }
  if (summary.distinct_facility_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_facility_count);
    summary.mean_daily_relief_demand_milli_units =
        summary.total_daily_relief_demand_milli_units / distinct;
    summary.mean_site_area_milli_m2 =
        summary.total_site_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.relief_bank_count +
          summary.registry_bank_count >
      0)
    summary.mean_relief_stage_milli =
        relief_stage_sum /
        static_cast<std::int64_t>(summary.relief_bank_count +
                                  summary.registry_bank_count);
  const std::vector<Diagnostic240> diagnostics =
      diagnostics240(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic240& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind240::CapacityExceeded)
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
// on its first relief link (ParameterOutOfRange);
// categoryless_marriage_registry_station authors an availability
// share under the marriage_registry_station window
// (FacilityKindConflict); imbalanced_relief_station
// authors resource inbound above resource outbound
// plus resource losses (ResourceImbalance);
// dangling_relief_station authors a relief link
// into a node that does not
// exist (DanglingNode); disconnected_relief_station
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_civil_affairs_bureau row stands last
// (DuplicateFacilityId). north_civil_affairs_bureau,
// district_relief_station, remote_marriage_registry_station,
// ridge_community_service_station and disaster_relief_supply_station_site are clean.
// Known total daily relief demand 380000000
// milli units, mean daily relief demand 38000000,
// total site area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct facilities; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the availability share
// into the marriage_registry_station window, rebalances
// resource outbound to resource inbound minus resource losses
// losses, repoints the dangling assistance_route at
// the service_kiosk node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten facilities, 60 nodes, 51 links,
// total length 219001 milli km, total
// resource outbound 390000000 milli units per day,
// mean connectivity 856 permille.
inline State240 make_demo_state240() {
  State240 state;
  state.capacity = 64;
  state.max_nodes_per_facility = 128;
  state.max_links_per_facility = 256;
  state.max_total_length_per_facility = 100000000;

  // Standard six-node / five-link facility:
  // service_kiosk, assistance_lane, case_review_bench,
  // registry_bank, relief_bank (temporary_assistance_category relief_category,
  // established relief stage),
  // relief_bank and registry_gate nodes; relief_dispatch_route,
  // civil_station_road, registry_route (relief_dispatch_route outside
  // registry_route facility kinds), connector and
  // relief links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, FacilityKind240 kind,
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
    Facility240 facility = make_facility240(
        id, id, kind, service_span, area, response_power, demand,
        capacity, inbound, resource_outbound, resource_losses, availability_window,
        temperature);
    const bool registry_route_ok =
        kind == FacilityKind240::ReliefStation ||
        kind == FacilityKind240::MarriageRegistryStation ||
        kind == FacilityKind240::CommunityServiceStation ||
        kind == FacilityKind240::WelfareHome;
    const bool disaster_relief_supply_station = kind == FacilityKind240::DisasterReliefSupplyStation;
    const std::int64_t share = disaster_relief_supply_station ? 10000 : 20000;
    const std::int64_t scheduling_loss = 1000000 * share / 1000000;
    const ChannelClass240 main_channel_class =
        disaster_relief_supply_station ? ChannelClass240::EmergencyReliefDispatch
             : (kind == FacilityKind240::CivilAffairsBureau
                    ? ChannelClass240::RecordsContainer
                    : ChannelClass240::ReliefVehicle);
    const ChannelClass240 connector_channel_class =
        disaster_relief_supply_station ? ChannelClass240::EmergencyReliefDispatch : ChannelClass240::RecordsContainer;
    facility.nodes.push_back(make_node240(
        "service_kiosk_node", "ServiceKiosk", NodeKind240::ServiceKiosk,
        -12000000, 0, service_span, 5000000, 4000000));
    facility.nodes.push_back(make_node240(
        "assistance_lane_node", "AssistanceLane", NodeKind240::AssistanceLane,
        -4000000, 0, service_span, 6000000, 0));
    facility.nodes.push_back(make_node240(
        "case_review_bench_node", "CaseReviewBench",
        NodeKind240::CaseReviewBench, 0, 0, service_span, 4000000, 0));
    facility.nodes.push_back(make_node240(
        "registry_bank", "RegistryBank", NodeKind240::RegistryBank, 6000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node240(
        "relief_bank_node", "ReliefBank", NodeKind240::ReliefBank,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    facility.nodes.push_back(make_node240(
        "registry_gate_node", "RegistryGate", NodeKind240::RegistryGate, 10000000,
        0, service_span, 1000000, 0));
    facility.links.push_back(make_link240(
        "inbound_resource", "Inbound resource route", LinkKind240::ReliefDispatchRoute,
        main_channel_class, "service_kiosk_node", "assistance_lane_node", 12000, 2000,
        70000, service_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link240(
        "civil_station_road", "Access link",
        LinkKind240::CivilStationRoad,
        disaster_relief_supply_station ? ChannelClass240::EmergencyReliefDispatch : ChannelClass240::CaseworkerShuttle,
        "assistance_lane_node", "case_review_bench_node", 2000, 2000, 70000, service_span,
        share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link240(
        "registry_bank_feed", "RegistryBank feed",
        registry_route_ok ? LinkKind240::RegistryRoute : LinkKind240::ReliefDispatchRoute,
        main_channel_class, "case_review_bench_node", "registry_bank", 5000, 2000,
        70000, service_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link240(
        "relief_bank_tie", "ReliefBank connector", LinkKind240::ReliefConnector,
        connector_channel_class, "assistance_lane_node", "relief_bank_node", 3000, 2000,
        70000, service_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link240(
        "registry_gate_assistance_route", "RegistryGate relief link", LinkKind240::AssistanceRoute,
        disaster_relief_supply_station ? ChannelClass240::EmergencyReliefDispatch
             : (kind == FacilityKind240::CivilAffairsBureau
                    ? ChannelClass240::RegistryAccess
                    : ChannelClass240::ReliefVehicle),
        "registry_bank", "registry_gate_node", 1000, 2000, 70000, service_span,
        share, 1000000, 2000000, scheduling_loss));
    return facility;
  };

  Facility240 north = standard(
      "north_civil_affairs_bureau", FacilityKind240::CivilAffairsBureau, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Facility240 city = standard(
      "district_relief_station", FacilityKind240::ReliefStation, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Facility240 harbor = standard(
      "remote_marriage_registry_station", FacilityKind240::MarriageRegistryStation, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Facility240 ridge = standard(
      "ridge_community_service_station", FacilityKind240::CommunityServiceStation, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Facility240 disaster_relief_supply_station_site = standard(
      "disaster_relief_supply_station_site", FacilityKind240::DisasterReliefSupplyStation, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Facility240 broken = standard(
      "broken_main", FacilityKind240::ReliefStation, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Facility240 categoryless = standard(
      "categoryless_marriage_registry_station", FacilityKind240::MarriageRegistryStation, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Facility240 imbalanced = standard(
      "imbalanced_relief_station", FacilityKind240::ReliefStation,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Facility240 dangling = standard(
      "dangling_relief_station", FacilityKind240::ReliefStation,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link240(
      "ghost_assistance_route", "Ghost relief link", LinkKind240::AssistanceRoute,
      ChannelClass240::ReliefVehicle, "assistance_lane_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Facility240 split = standard(
      "disconnected_relief_station", FacilityKind240::ReliefStation,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: service_kiosk/assistance_lane/case_review_bench and
  // registry_bank/relief_bank/registry_gate (the
  // dangling facility carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "registry_bank";
  split.links[2].to_node = "relief_bank_node";
  split.links[3].from_node = "relief_bank_node";
  split.links[3].to_node = "registry_gate_node";

  state.facilities.push_back(north);
  state.facilities.push_back(city);
  state.facilities.push_back(harbor);
  state.facilities.push_back(ridge);
  state.facilities.push_back(disaster_relief_supply_station_site);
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
inline bool safe_byte240(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text240(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte240(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text240(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte240(static_cast<unsigned char>(c)))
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
    if (safe_byte240(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines240(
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
inline std::vector<std::string> split_fields240(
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
inline bool field_value240(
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
inline bool parse_u64_240(const std::string& text,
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
inline bool parse_i64_240(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_240(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag240(const std::string& text, bool* out) {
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
inline std::string malformed240(const std::string& where) {
  return err240("Malformed", where);
}
inline bool facility_kind_from240(const std::string& name,
                             FacilityKind240* out) {
  const FacilityKind240 all[] = {
      FacilityKind240::CivilAffairsBureau,   FacilityKind240::ReliefStation,
      FacilityKind240::MarriageRegistryStation, FacilityKind240::FuneralServiceStation,
      FacilityKind240::CommunityServiceStation,     FacilityKind240::WelfareHome,
      FacilityKind240::DisasterReliefSupplyStation,    FacilityKind240::SubsistenceReviewStation};
  for (FacilityKind240 value : all)
    if (name == facility_kind_name240(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from240(const std::string& name,
                              NodeKind240* out) {
  const NodeKind240 all[] = {
      NodeKind240::ReliefOffice,    NodeKind240::RegistryGate,
      NodeKind240::CaseReviewBench,      NodeKind240::ReliefArchiveYard,
      NodeKind240::AssistanceLane, NodeKind240::ServiceKiosk,
      NodeKind240::RegistryBank,      NodeKind240::ReliefBank};
  for (NodeKind240 value : all)
    if (name == node_kind_name240(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from240(const std::string& name,
                                 LinkKind240* out) {
  const LinkKind240 all[] = {
      LinkKind240::ReliefDispatchRoute, LinkKind240::RegistryRoute,
      LinkKind240::ReliefConnector, LinkKind240::CivilStationRoad,
      LinkKind240::BackupRegistryRoute,   LinkKind240::AssistanceRoute};
  for (LinkKind240 value : all)
    if (name == link_kind_name240(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool channel_class_from240(const std::string& name,
                            ChannelClass240* out) {
  const ChannelClass240 all[] = {
      ChannelClass240::ReliefVehicle, ChannelClass240::CaseworkerShuttle,
      ChannelClass240::RecordsContainer,  ChannelClass240::RegistryAccess,
      ChannelClass240::EmergencyReliefDispatch,    ChannelClass240::CivilTelemetry};
  for (ChannelClass240 value : all)
    if (name == channel_class_name240(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool relief_category_from240(const std::string& name,
                         ReliefCategory240* out) {
  const ReliefCategory240 all[] = {
      ReliefCategory240::Empty,   ReliefCategory240::TemporaryAssistanceCategory,
      ReliefCategory240::SubsistenceAllowanceCategory,     ReliefCategory240::MarriageRegistrationCategory,
      ReliefCategory240::FuneralAssistanceCategory,  ReliefCategory240::DisasterReliefCategory,
      ReliefCategory240::WelfarePlacementCategory, ReliefCategory240::UnclassifiedCategory};
  for (ReliefCategory240 value : all)
    if (name == relief_category_name240(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link240(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed240(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_240(link.substr(prefix.size()), &parsed)) {
    *error = malformed240(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed240(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize240(const State240& state) {
  std::string out = "weftforge-civil_affairs240 1\n";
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
  for (const Facility240& facility : state.facilities) {
    out += "facility id=" + facility.id;
    out += " name=" + detail::encode_text240(facility.name);
    out += " facility_kind=";
    out += facility_kind_name240(facility.kind);
    out += " service_span_milli_km=" +
           std::to_string(facility.service_span_milli_km);
    out += " site_area_milli_m2=" +
           std::to_string(facility.site_area_milli_m2);
    out += " response_power_milli_kw=" +
           std::to_string(facility.response_power_milli_kw);
    out += " daily_relief_demand_milli_units=" +
           std::to_string(facility.daily_relief_demand_milli_units);
    out += " daily_relief_capacity_milli_units=" +
           std::to_string(
               facility.daily_relief_capacity_milli_units);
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
    for (const Node240& node : facility.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text240(node.name);
      out += " kind=";
      out += node_kind_name240(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " relief_readiness_share_milli_permille=" +
             std::to_string(node.relief_readiness_share_milli_permille);
      out += " scheduling_capacity_milli_units_day=" +
             std::to_string(node.scheduling_capacity_milli_units_day);
      out += " net_resource_transfer_milli_units_day=" +
             std::to_string(node.net_resource_transfer_milli_units_day);
      out += " assigned_caseworkers_milli_units=" +
             std::to_string(node.assigned_caseworkers_milli_units);
      out += " caseworker_capacity_milli_units=" +
             std::to_string(node.caseworker_capacity_milli_units);
      out += " relief_category=";
      out += relief_category_name240(node.relief_category);
      out += " relief_stage_milli=" +
             std::to_string(node.relief_stage_milli);
      out += " scheduling_need_milli_units_day=" +
             std::to_string(node.scheduling_need_milli_units_day);
      out += " caseworker_need_milli_units_day=" +
             std::to_string(
                 node.caseworker_need_milli_units_day);
      out += " temp_min_milli_c=" +
             std::to_string(node.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(node.temp_max_milli_c);
      out += "\n";
    }
    for (const Link240& link : facility.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text240(link.name);
      out += " kind=";
      out += link_kind_name240(link.kind);
      out += " channel_class=";
      out += channel_class_name240(link.channel_class);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " leg_count_milli=" +
             std::to_string(link.leg_count_milli);
      out += " caseworker_capacity_milli_persons=" +
             std::to_string(link.caseworker_capacity_milli_persons);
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
inline std::string deserialize240(const std::string& text,
                                  State240* target) {
  if (target == nullptr)
    return detail::err240("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines240(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-civil_affairs240 1")
    return detail::malformed240("header");
  State240 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields240(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value240(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value240(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value240(fields, 3,
                                "max_nodes_per_facility",
                                &max_nodes) ||
        !detail::field_value240(fields, 4,
                                "max_links_per_facility",
                                &max_links) ||
        !detail::field_value240(
            fields, 5, "max_total_length_per_facility",
            &max_length))
      return detail::malformed240("settings");
    bool authored_only = false;
    if (!detail::parse_flag240(authored, &authored_only))
      return detail::malformed240("settings_authored_only");
    if (!authored_only)
      return detail::err240("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_240(capacity, &parsed) ||
        parsed > kMaxFacilitys240)
      return detail::malformed240("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_240(max_nodes, &parsed) ||
        parsed > kMaxNodesPerFacility240)
      return detail::malformed240("settings_max_nodes");
    candidate.max_nodes_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_240(max_links, &parsed) ||
        parsed > kMaxLinksPerFacility240)
      return detail::malformed240("settings_max_links");
    candidate.max_links_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_240(
            max_length, &candidate.max_total_length_per_facility))
      return detail::malformed240("settings_max_length");
  }
  std::size_t facility_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link240(next(), "facilities",
                                     kMaxFacilitys240,
                                     &facility_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < facility_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields240(next());
    if (fields.size() != 16 || fields[0] != "facility")
      return detail::malformed240("facility_shape");
    Facility240 facility;
    std::string value;
    if (!detail::field_value240(fields, 1, "id", &facility.id))
      return detail::malformed240("facility_id_field");
    if (!detail::field_value240(fields, 2, "name", &value) ||
        !detail::decode_text240(value, &facility.name))
      return detail::malformed240("facility_name_escape");
    if (!detail::field_value240(fields, 3, "facility_kind",
                                &value) ||
        !detail::facility_kind_from240(value, &facility.kind))
      return detail::malformed240("facility_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value240(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_240(value, out);
    };
    if (!number(4, "service_span_milli_km",
                &facility.service_span_milli_km))
      return detail::malformed240("facility_service_span");
    if (!number(5, "site_area_milli_m2",
                &facility.site_area_milli_m2))
      return detail::malformed240("facility_site_area");
    if (!number(6, "response_power_milli_kw",
                &facility.response_power_milli_kw))
      return detail::malformed240("facility_annual_response_power");
    if (!number(7, "daily_relief_demand_milli_units",
                &facility.daily_relief_demand_milli_units))
      return detail::malformed240("facility_daily_relief_demand");
    if (!number(8, "daily_relief_capacity_milli_units",
                &facility.daily_relief_capacity_milli_units))
      return detail::malformed240("facility_daily_relief_capacity");
    if (!number(9, "resource_inbound_milli_units_day",
                &facility.resource_inbound_milli_units_day))
      return detail::malformed240("facility_resource_inbound");
    if (!number(10, "resource_outbound_milli_units_day",
                &facility.resource_outbound_milli_units_day))
      return detail::malformed240("facility_resource_outbound");
    if (!number(11, "resource_losses_milli_units_day",
                &facility.resource_losses_milli_units_day))
      return detail::malformed240("facility_resource_losses");
    if (!number(12, "availability_share_milli_permille",
                &facility.availability_share_milli_permille))
      return detail::malformed240("facility_availability_share");
    if (!number(13, "temperature_milli_c",
                &facility.temperature_milli_c))
      return detail::malformed240("facility_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value240(fields, 14, "nodes", &value) ||
        !detail::parse_u64_240(value, &node_count) ||
        node_count > kMaxNodesPerFacility240)
      return detail::malformed240("facility_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value240(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_240(value, &link_count) ||
        link_count > kMaxLinksPerFacility240)
      return detail::malformed240("facility_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields240(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed240("node_shape");
      Node240 node;
      if (!detail::field_value240(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed240("node_id_field");
      if (!detail::field_value240(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text240(value, &node.name))
        return detail::malformed240("node_name_escape");
      if (!detail::field_value240(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from240(value, &node.kind))
        return detail::malformed240("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value240(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_240(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed240("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed240("node_y");
      if (!node_number(6, "relief_readiness_share_milli_permille",
                       &node.relief_readiness_share_milli_permille))
        return detail::malformed240("node_relief_readiness_share");
      if (!node_number(7, "scheduling_capacity_milli_units_day",
                       &node.scheduling_capacity_milli_units_day))
        return detail::malformed240("node_scheduling_capacity");
      if (!node_number(8, "net_resource_transfer_milli_units_day",
                       &node.net_resource_transfer_milli_units_day))
        return detail::malformed240("node_net_transfer");
      if (!node_number(9, "assigned_caseworkers_milli_units",
                       &node.assigned_caseworkers_milli_units))
        return detail::malformed240("node_assigned_caseworkers");
      if (!node_number(10, "caseworker_capacity_milli_units",
                       &node.caseworker_capacity_milli_units))
        return detail::malformed240("node_caseworker_capacity");
      if (!detail::field_value240(node_fields, 11, "relief_category",
                                  &value) ||
          !detail::relief_category_from240(value, &node.relief_category))
        return detail::malformed240("node_relief_category");
      if (!node_number(12, "relief_stage_milli",
                       &node.relief_stage_milli))
        return detail::malformed240("node_relief_stage");
      if (!node_number(13, "scheduling_need_milli_units_day",
                       &node.scheduling_need_milli_units_day))
        return detail::malformed240("node_scheduling_need");
      if (!node_number(14, "caseworker_need_milli_units_day",
                       &node.caseworker_need_milli_units_day))
        return detail::malformed240("node_caseworker_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed240("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed240("node_temp_max");
      facility.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields240(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed240("link_shape");
      Link240 link;
      if (!detail::field_value240(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed240("link_id_field");
      if (!detail::field_value240(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text240(value, &link.name))
        return detail::malformed240("link_name_escape");
      if (!detail::field_value240(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from240(value, &link.kind))
        return detail::malformed240("link_kind");
      if (!detail::field_value240(link_fields, 4, "channel_class",
                                  &value) ||
          !detail::channel_class_from240(value, &link.channel_class))
        return detail::malformed240("link_channel_class");
      if (!detail::field_value240(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed240("link_from_node_field");
      if (!detail::field_value240(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed240("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value240(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_240(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed240("link_length");
      if (!link_number(8, "leg_count_milli",
                          &link.leg_count_milli))
        return detail::malformed240("link_leg_count");
      if (!link_number(9, "caseworker_capacity_milli_persons",
                          &link.caseworker_capacity_milli_persons))
        return detail::malformed240("link_section");
      if (!link_number(10, "service_radius_milli_km",
                          &link.service_radius_milli_km))
        return detail::malformed240("link_pressure_rating");
      if (!link_number(11, "scheduling_loss_share_milli_permille",
                          &link.scheduling_loss_share_milli_permille))
        return detail::malformed240("link_scheduling_loss_share");
      if (!link_number(12, "scheduling_transfer_milli_units_day",
                          &link.scheduling_transfer_milli_units_day))
        return detail::malformed240("link_transfer");
      if (!link_number(13, "scheduling_capacity_milli_units_day",
                          &link.scheduling_capacity_milli_units_day))
        return detail::malformed240("link_scheduling_capacity");
      if (!link_number(14, "scheduling_loss_milli_units_day",
                          &link.scheduling_loss_milli_units_day))
        return detail::malformed240("link_scheduling_loss");
      facility.links.push_back(link);
    }
    candidate.facilities.push_back(facility);
  }
  if (next() != "end") return detail::malformed240("missing_end");
  if (at != links.size()) return detail::malformed240("trailing");
  const std::string error = validate_state240(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity240(
    const Diagnostic240& diagnostic) {
  return std::string(diagnostic_kind_name240(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit240(State240* state,
                             State240 candidate) {
  const std::string error = validate_state240(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic240& diagnostic : diagnostics240(*state))
    ++before[diagnostic_identity240(diagnostic)];
  for (const Diagnostic240& diagnostic :
       diagnostics240(candidate)) {
    const std::string identity =
        diagnostic_identity240(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err240("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Facility240* mutable_facility240(State240* state,
                                      const std::string& id) {
  for (Facility240& facility : state->facilities)
    if (facility.id == id) return &facility;
  return nullptr;
}
inline Node240* mutable_node240(Facility240* facility,
                                const std::string& node_id) {
  for (Node240& node : facility->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link240* mutable_link240(
    Facility240* facility, const std::string& link_id) {
  for (Link240& link : facility->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string facility_unknown240(const std::string& id) {
  return err240("FacilityUnknown", "facility=" + id);
}
inline std::string node_unknown240(const std::string& id,
                                   const std::string& node_id) {
  return err240("NodeUnknown",
                "facility=" + id + ":node=" + node_id);
}
inline std::string link_unknown240(
    const std::string& id, const std::string& link_id) {
  return err240("LinkUnknown",
                "facility=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_facility240(State240* state,
                                  const Facility240& facility) {
  if (state == nullptr)
    return detail::err240("NullTarget", "add_facility");
  State240 candidate = *state;
  candidate.facilities.push_back(facility);
  return detail::commit240(state, std::move(candidate));
}

inline std::string remove_facility240(State240* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err240("NullTarget", "remove_facility");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown240(id);
  State240 candidate = *state;
  candidate.facilities.erase(
      std::remove_if(candidate.facilities.begin(),
                     candidate.facilities.end(),
                     [&id](const Facility240& facility) {
                       return facility.id == id;
                     }),
      candidate.facilities.end());
  return detail::commit240(state, std::move(candidate));
}

inline std::string rename_facility_id240(
    State240* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err240("NullTarget", "rename_facility_id");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown240(id);
  State240 candidate = *state;
  detail::mutable_facility240(&candidate, id)->id = new_id;
  return detail::commit240(state, std::move(candidate));
}

inline std::string set_facility_name240(State240* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err240("NullTarget", "set_facility_name");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown240(id);
  State240 candidate = *state;
  detail::mutable_facility240(&candidate, id)->name = name;
  return detail::commit240(state, std::move(candidate));
}

// Facility kind and every facility parameter atomically,
// so no intermediate FacilityKindConflict or
// ResourceImbalance is created.
inline std::string set_facility_params240(
    State240* state, const std::string& id, FacilityKind240 kind,
    std::int64_t service_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t response_power_milli_kw,
    std::int64_t daily_relief_demand_milli_units,
    std::int64_t daily_relief_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err240("NullTarget", "set_facility_params");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown240(id);
  State240 candidate = *state;
  Facility240* facility = detail::mutable_facility240(&candidate, id);
  facility->kind = kind;
  facility->service_span_milli_km = service_span_milli_km;
  facility->site_area_milli_m2 = site_area_milli_m2;
  facility->response_power_milli_kw = response_power_milli_kw;
  facility->daily_relief_demand_milli_units =
      daily_relief_demand_milli_units;
  facility->daily_relief_capacity_milli_units =
      daily_relief_capacity_milli_units;
  facility->resource_inbound_milli_units_day = resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day = resource_outbound_milli_units_day;
  facility->resource_losses_milli_units_day =
      resource_losses_milli_units_day;
  facility->availability_share_milli_permille =
      availability_share_milli_permille;
  facility->temperature_milli_c = temperature_milli_c;
  return detail::commit240(state, std::move(candidate));
}

inline std::string add_node240(State240* state,
                               const std::string& facility_id,
                               const Node240& node) {
  if (state == nullptr)
    return detail::err240("NullTarget", "add_node");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown240(facility_id);
  State240 candidate = *state;
  detail::mutable_facility240(&candidate, facility_id)
      ->nodes.push_back(node);
  return detail::commit240(state, std::move(candidate));
}

inline std::string remove_node240(State240* state,
                                  const std::string& facility_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err240("NullTarget", "remove_node");
  const Facility240* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown240(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown240(facility_id, node_id);
  State240 candidate = *state;
  Facility240* target =
      detail::mutable_facility240(&candidate, facility_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node240& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit240(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same facility, in the
// same candidate.
inline std::string rename_node_id240(
    State240* state, const std::string& facility_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err240("NullTarget", "rename_node_id");
  const Facility240* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown240(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown240(facility_id, node_id);
  State240 candidate = *state;
  Facility240* target =
      detail::mutable_facility240(&candidate, facility_id);
  detail::mutable_node240(target, node_id)->id = new_id;
  for (Link240& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit240(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node240(State240* state,
                               const std::string& facility_id,
                               const Node240& node) {
  if (state == nullptr)
    return detail::err240("NullTarget", "set_node");
  const Facility240* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown240(facility_id);
  if (facility->find_node(node.id) == nullptr)
    return detail::node_unknown240(facility_id, node.id);
  State240 candidate = *state;
  *detail::mutable_node240(
      detail::mutable_facility240(&candidate, facility_id),
      node.id) = node;
  return detail::commit240(state, std::move(candidate));
}

inline std::string add_link240(State240* state,
                                  const std::string& facility_id,
                                  const Link240& link) {
  if (state == nullptr)
    return detail::err240("NullTarget", "add_link");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown240(facility_id);
  State240 candidate = *state;
  detail::mutable_facility240(&candidate, facility_id)
      ->links.push_back(link);
  return detail::commit240(state, std::move(candidate));
}

inline std::string remove_link240(
    State240* state, const std::string& facility_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err240("NullTarget", "remove_link");
  const Facility240* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown240(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown240(facility_id, link_id);
  State240 candidate = *state;
  Facility240* target =
      detail::mutable_facility240(&candidate, facility_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link240& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit240(state, std::move(candidate));
}

inline std::string rename_link_id240(
    State240* state, const std::string& facility_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err240("NullTarget", "rename_link_id");
  const Facility240* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown240(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown240(facility_id, link_id);
  State240 candidate = *state;
  detail::mutable_link240(
      detail::mutable_facility240(&candidate, facility_id),
      link_id)
      ->id = new_id;
  return detail::commit240(state, std::move(candidate));
}

// Kind, channel_class, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or SchedulingLossConflict is
// created.
inline std::string set_link240(State240* state,
                                  const std::string& facility_id,
                                  const Link240& link) {
  if (state == nullptr)
    return detail::err240("NullTarget", "set_link");
  const Facility240* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown240(facility_id);
  if (facility->find_link(link.id) == nullptr)
    return detail::link_unknown240(facility_id, link.id);
  State240 candidate = *state;
  *detail::mutable_link240(
      detail::mutable_facility240(&candidate, facility_id),
      link.id) = link;
  return detail::commit240(state, std::move(candidate));
}

inline std::string swap_link240(State240* state,
                                   const std::string& facility_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err240("NullTarget", "swap_link");
  const Facility240* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown240(facility_id);
  if (facility->find_link(first_id) == nullptr)
    return detail::link_unknown240(facility_id, first_id);
  if (facility->find_link(second_id) == nullptr)
    return detail::link_unknown240(facility_id, second_id);
  State240 candidate = *state;
  Facility240* target =
      detail::mutable_facility240(&candidate, facility_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit240(state, std::move(candidate));
}

inline std::string set_capacity240(State240* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err240("NullTarget", "set_capacity");
  State240 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit240(state, std::move(candidate));
}

inline std::string set_limits240(
    State240* state, std::size_t max_nodes_per_facility,
    std::size_t max_links_per_facility,
    std::int64_t max_total_length_per_facility) {
  if (state == nullptr)
    return detail::err240("NullTarget", "set_limits");
  State240 candidate = *state;
  candidate.max_nodes_per_facility = max_nodes_per_facility;
  candidate.max_links_per_facility = max_links_per_facility;
  candidate.max_total_length_per_facility =
      max_total_length_per_facility;
  return detail::commit240(state, std::move(candidate));
}

inline std::string load_demo240(State240* state) {
  if (state == nullptr)
    return detail::err240("NullTarget", "load_demo");
  State240 candidate = make_demo_state240();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear240(State240* state) {
  if (state == nullptr)
    return detail::err240("NullTarget", "clear");
  State240 candidate = *state;
  candidate.facilities.clear();
  return detail::commit240(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a facility_kind clamp unbalancing relief_office, a
// link clamp breaking loss time, a connector
// landing on a registry_gate) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* facility_field240(
    Facility240* facility, const std::string& field) {
  if (field == "service_span_milli_km")
    return &facility->service_span_milli_km;
  if (field == "site_area_milli_m2")
    return &facility->site_area_milli_m2;
  if (field == "response_power_milli_kw")
    return &facility->response_power_milli_kw;
  if (field == "daily_relief_demand_milli_units")
    return &facility->daily_relief_demand_milli_units;
  if (field == "daily_relief_capacity_milli_units")
    return &facility->daily_relief_capacity_milli_units;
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
inline std::int64_t* node_field240(Node240* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "relief_readiness_share_milli_permille")
    return &node->relief_readiness_share_milli_permille;
  if (field == "scheduling_capacity_milli_units_day")
    return &node->scheduling_capacity_milli_units_day;
  if (field == "net_resource_transfer_milli_units_day")
    return &node->net_resource_transfer_milli_units_day;
  if (field == "assigned_caseworkers_milli_units")
    return &node->assigned_caseworkers_milli_units;
  if (field == "caseworker_capacity_milli_units")
    return &node->caseworker_capacity_milli_units;
  if (field == "relief_stage_milli")
    return &node->relief_stage_milli;
  if (field == "scheduling_need_milli_units_day")
    return &node->scheduling_need_milli_units_day;
  if (field == "caseworker_need_milli_units_day")
    return &node->caseworker_need_milli_units_day;
  if (field == "temp_min_milli_c")
    return &node->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &node->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* link_field240(
    Link240* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "leg_count_milli")
    return &link->leg_count_milli;
  if (field == "caseworker_capacity_milli_persons") return &link->caseworker_capacity_milli_persons;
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
// Rebalance authored relief_category exactly: resource outbound
// use takes resource inbound minus resource losses;
// resource losses above resource inbound are trimmed to
// resource inbound with zero resource outbound.
inline void rebalance_relief_category240(Facility240* facility) {
  facility->resource_inbound_milli_units_day = clamp240(
      facility->resource_inbound_milli_units_day, 0,
      kMaxReliefCategoryMilliUnitsDay240);
  facility->resource_losses_milli_units_day = clamp240(
      facility->resource_losses_milli_units_day, 0,
      kMaxReliefCategoryMilliUnitsDay240);
  if (facility->resource_losses_milli_units_day >
      facility->resource_inbound_milli_units_day)
    facility->resource_losses_milli_units_day =
        facility->resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day =
      facility->resource_inbound_milli_units_day -
      facility->resource_losses_milli_units_day;
}
// Clamp the facility_kind-window fields into the
// window, rebalance relief_category, raise daily capacity
// to the authored daily demand and raise link
// service radiuss to a raised facility
// length,
// so a facility heal creates no FacilityKindConflict,
// ResourceImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_facility240(Facility240* facility) {
  const FacilityKindRange240 range =
      facility_kind_range240(facility->kind);
  facility->site_area_milli_m2 = clamp240(
      facility->site_area_milli_m2, range.area_lo,
      range.area_hi);
  facility->response_power_milli_kw = clamp240(
      facility->response_power_milli_kw, range.response_power_lo,
      range.response_power_hi);
  facility->availability_share_milli_permille = clamp240(
      facility->availability_share_milli_permille, range.availability_window_lo,
      range.availability_window_hi);
  facility->service_span_milli_km = clamp240(
      facility->service_span_milli_km, range.length_lo,
      range.length_hi);
  facility->temperature_milli_c = clamp240(
      facility->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_relief_category240(facility);
  if (facility->daily_relief_demand_milli_units >
      facility->daily_relief_capacity_milli_units) {
    facility->daily_relief_capacity_milli_units =
        std::min<std::int64_t>(
            kMaxDailyReliefMilliUnits240,
            facility->daily_relief_demand_milli_units);
    if (facility->daily_relief_demand_milli_units >
        facility->daily_relief_capacity_milli_units)
      facility->daily_relief_demand_milli_units =
          facility->daily_relief_capacity_milli_units;
  }
  for (Link240& link : facility->links)
    if (link.service_radius_milli_km >= 0 &&
        link.service_radius_milli_km <
            facility->service_span_milli_km)
      link.service_radius_milli_km =
          facility->service_span_milli_km;
  // Widen relief_category temperature windows to the
  // settled ambient temperature so a facility heal
  // creates no TemperatureConflict.
  for (Node240& node : facility->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if ((node.kind == NodeKind240::ReliefBank ||
         node.kind == NodeKind240::RegistryBank) &&
        node.relief_category != ReliefCategory240::Empty) {
      if (facility->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = facility->temperature_milli_c;
      if (facility->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = facility->temperature_milli_c;
    }
  }
}
// Settle a node net resource transfer / relief_bank / relief_category
// state: clamp domains, net resource transfer sign matches
// the kind, net resource transfer within scheduling capacity,
// assigned caseworkers only on a relief_bank node and
// never above relief_bank capacity, relief-category definition
// matches the kind, relief_readiness_share settled out
// of backlog and caseworker_saturation, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// BacklogRisk, CaseworkerSaturationRisk or
// TemperatureConflict.
inline void settle_node240(
    Node240* node,
    FacilityKind240 facility_kind =
        FacilityKind240::ReliefStation) {
  node->x_milli_m = clamp240(node->x_milli_m,
                            -kMaxCoordinateMilliM240,
                            kMaxCoordinateMilliM240);
  node->y_milli_m = clamp240(node->y_milli_m,
                            -kMaxCoordinateMilliM240,
                            kMaxCoordinateMilliM240);
  node->relief_readiness_share_milli_permille = clamp240(
      node->relief_readiness_share_milli_permille,
      kMinReliefReadinessShareMilliPermille240,
      kMaxReliefReadinessShareMilliPermille240);
  node->scheduling_capacity_milli_units_day = clamp240(
      node->scheduling_capacity_milli_units_day, 0,
      kMaxNodeLineCapacityMilliUnitsDay240);
  node->net_resource_transfer_milli_units_day = clamp240(
      node->net_resource_transfer_milli_units_day, -kMaxNetResourceTransferMilliUnitsDay240,
      kMaxNetResourceTransferMilliUnitsDay240);
  node->assigned_caseworkers_milli_units = clamp240(
      node->assigned_caseworkers_milli_units, 0,
      kMaxOccupiedCaseworkerMilliUnits240);
  node->caseworker_capacity_milli_units = clamp240(
      node->caseworker_capacity_milli_units, 0,
      kMaxOccupiedCaseworkerMilliUnits240);
  if (node->kind == NodeKind240::ServiceKiosk &&
      node->net_resource_transfer_milli_units_day < 0)
    node->net_resource_transfer_milli_units_day = 0;
  if (node->kind == NodeKind240::RegistryBank &&
      node->net_resource_transfer_milli_units_day > 0)
    node->net_resource_transfer_milli_units_day = 0;
  if (node->kind != NodeKind240::ServiceKiosk &&
      node->kind != NodeKind240::RegistryBank &&
      node->kind != NodeKind240::ReliefBank)
    node->net_resource_transfer_milli_units_day = 0;
  node->net_resource_transfer_milli_units_day = clamp240(
      node->net_resource_transfer_milli_units_day, -node->scheduling_capacity_milli_units_day,
      node->scheduling_capacity_milli_units_day);
  if (node->kind != NodeKind240::ReliefBank) {
    node->assigned_caseworkers_milli_units = 0;
    node->caseworker_capacity_milli_units = 0;
  } else {
    if (node->caseworker_capacity_milli_units <
        node->assigned_caseworkers_milli_units)
      node->caseworker_capacity_milli_units =
          node->assigned_caseworkers_milli_units;
    if (node->net_resource_transfer_milli_units_day != 0 &&
        node->caseworker_capacity_milli_units == 0)
      node->caseworker_capacity_milli_units =
          node->net_resource_transfer_milli_units_day > 0
              ? node->net_resource_transfer_milli_units_day
              : -node->net_resource_transfer_milli_units_day;
  }
  node->relief_stage_milli = clamp240(
      node->relief_stage_milli, 0, kMaxHandlingStageMilli240);
  node->scheduling_need_milli_units_day = clamp240(
      node->scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay240);
  node->caseworker_need_milli_units_day = clamp240(
      node->caseworker_need_milli_units_day, 0,
      kMaxCaseworkerNeedMilliUnitsDay240);
  node->temp_min_milli_c = clamp240(
      node->temp_min_milli_c, kMinTemperatureMilliC240,
      kMaxTemperatureMilliC240);
  node->temp_max_milli_c = clamp240(
      node->temp_max_milli_c, kMinTemperatureMilliC240,
      kMaxTemperatureMilliC240);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind240::ReliefBank ||
      node->kind == NodeKind240::RegistryBank) {
    if (node->relief_category == ReliefCategory240::Empty)
      node->relief_category = ReliefCategory240::TemporaryAssistanceCategory;
    if (node->relief_stage_milli < 1000)
      node->relief_stage_milli = 3000;
    if (node->scheduling_need_milli_units_day <= 0)
      node->scheduling_need_milli_units_day = 5000;
    if (node->caseworker_need_milli_units_day <= 0)
      node->caseworker_need_milli_units_day = 8000;
    const std::int64_t backlog_floor =
        node->scheduling_need_milli_units_day *
        kBacklogPerSchedulingNeed240;
    if (node->relief_readiness_share_milli_permille < backlog_floor)
      node->relief_readiness_share_milli_permille = backlog_floor;
    if (node->kind == NodeKind240::ReliefBank &&
        node->relief_category != ReliefCategory240::SubsistenceAllowanceCategory &&
        facility_kind != FacilityKind240::DisasterReliefSupplyStation &&
        node->caseworker_capacity_milli_units > 0 &&
        node->assigned_caseworkers_milli_units * 1000 >
            kCaseworkerSaturationOccupancyPermille240 *
                node->caseworker_capacity_milli_units)
      node->assigned_caseworkers_milli_units =
          kCaseworkerSaturationOccupancyPermille240 *
              node->caseworker_capacity_milli_units / 1000;
  } else {
    node->relief_category = ReliefCategory240::Empty;
    node->relief_stage_milli = 0;
    node->scheduling_need_milli_units_day = 0;
    node->caseworker_need_milli_units_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// registry_gate), excluding the given id; "" when none.
inline std::string anchor_node240(const Facility240& facility,
                                  const std::string& exclude) {
  for (const Node240* node : distinct_nodes240(facility))
    if (node->id != exclude &&
        node->kind != NodeKind240::RegistryGate)
      return node->id;
  return "";
}
inline std::string unique_link_id240(
    const Facility240& facility, const std::string& base) {
  if (facility.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id240(
    const Facility240& facility, const std::string& base) {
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
inline void settle_link240(Facility240* facility, Link240* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node240(*facility, link->from_node);
    if (target.empty()) {
      for (const Node240* node : distinct_nodes240(*facility))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id240(*facility, "heal_gate");
      facility->nodes.push_back(make_node240(
          target, "Heal registry_gate", NodeKind240::RegistryGate, 0, 0,
          facility->service_span_milli_km, 1000000, 0));
    } else {
      Node240* node = mutable_node240(facility, target);
      if (node != nullptr && node->kind == NodeKind240::RegistryGate &&
          node_degree240(*facility, target) >= 1) {
        node->kind = NodeKind240::ReliefOffice;
        settle_node240(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind240::RegistryRoute &&
      facility->kind != FacilityKind240::ReliefStation &&
      facility->kind != FacilityKind240::MarriageRegistryStation &&
      facility->kind != FacilityKind240::CommunityServiceStation &&
      facility->kind != FacilityKind240::WelfareHome)
    link->kind = LinkKind240::ReliefConnector;
  if (link->channel_class == ChannelClass240::EmergencyReliefDispatch &&
      facility->kind != FacilityKind240::DisasterReliefSupplyStation &&
      facility->kind != FacilityKind240::MarriageRegistryStation &&
      facility->kind != FacilityKind240::CommunityServiceStation)
    link->channel_class = ChannelClass240::ReliefVehicle;
  if (facility->kind == FacilityKind240::DisasterReliefSupplyStation &&
      link->channel_class != ChannelClass240::EmergencyReliefDispatch)
    link->channel_class = ChannelClass240::EmergencyReliefDispatch;
  link->length_milli_km =
      clamp240(link->length_milli_km, 1, kMaxLengthMilliKm240);
  link->leg_count_milli = clamp240(
      (link->leg_count_milli + 500) / 1000 * 1000,
      kMinLegCountMilli240, kMaxLegCountMilli240);
  link->caseworker_capacity_milli_persons = clamp240(
      link->caseworker_capacity_milli_persons,
      kMinCaseworkerCapacityMilliPersons240,
      kMaxCaseworkerCapacityMilliPersons240);
  link->service_radius_milli_km = clamp240(
      link->service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm240);
  std::int64_t rating_cap = kMaxServiceRadiusMilliDm240;
  if (facility->kind == FacilityKind240::FuneralServiceStation)
    rating_cap = kMaxFuneralServiceStationServiceRadiusMilliDm240;
  if (facility->kind == FacilityKind240::SubsistenceReviewStation)
    rating_cap = kMaxSubsistenceReviewStationServiceRadiusMilliDm240;
  if (link->service_radius_milli_km > rating_cap)
    link->service_radius_milli_km = rating_cap;
  if (link->service_radius_milli_km <
          facility->service_span_milli_km &&
      facility->service_span_milli_km <= rating_cap &&
      facility->service_span_milli_km >=
          kMinServiceSpanMilliKm240)
    link->service_radius_milli_km =
        facility->service_span_milli_km;
  link->scheduling_loss_share_milli_permille = clamp240(
      link->scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille240);
  if (facility->kind == FacilityKind240::DisasterReliefSupplyStation &&
      link->scheduling_loss_share_milli_permille >
          kMaxDisasterReliefSupplyStationSchedulingLossShareMilliPermille240)
    link->scheduling_loss_share_milli_permille =
        kMaxDisasterReliefSupplyStationSchedulingLossShareMilliPermille240;
  link->scheduling_transfer_milli_units_day =
      clamp240(link->scheduling_transfer_milli_units_day, 0, kMaxLinkTransferMilliUnitsDay240);
  link->scheduling_capacity_milli_units_day =
      clamp240(link->scheduling_capacity_milli_units_day, 0, kMaxLinkTransferMilliUnitsDay240);
  if (link->scheduling_transfer_milli_units_day > link->scheduling_capacity_milli_units_day)
    link->scheduling_capacity_milli_units_day = link->scheduling_transfer_milli_units_day;
  const Node240* from = facility->find_node(link->from_node);
  const Node240* to = facility->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind240::CivilStationRoad &&
        from->kind != NodeKind240::CaseReviewBench &&
        to->kind != NodeKind240::CaseReviewBench)
      link->kind = LinkKind240::ReliefConnector;
    if (link->kind == LinkKind240::BackupRegistryRoute &&
        from->kind != NodeKind240::ReliefArchiveYard &&
        from->kind != NodeKind240::AssistanceLane &&
        to->kind != NodeKind240::ReliefArchiveYard &&
        to->kind != NodeKind240::AssistanceLane)
      link->kind = LinkKind240::ReliefConnector;
  }
  link->scheduling_loss_milli_units_day = clamp240(expected_scheduling_loss240(*link), 0,
                                 kMaxSchedulingLossMilliUnitsDay240);
}
// Placeholder connector link between two nodes, authored
// clean for the facility kind (kind, channel_class,
// service radius at service span,
// scheduling_loss settled, transfer
// under capacity, signature new in the facility).
inline Link240 placeholder_connector_link240(
    const Facility240& facility, const std::string& from,
    const std::string& to) {
  ChannelClass240 channel_class = ChannelClass240::ReliefVehicle;
  std::int64_t circuits = 2000;
  if (facility.kind == FacilityKind240::DisasterReliefSupplyStation)
    channel_class = ChannelClass240::EmergencyReliefDispatch;
  if (facility.kind == FacilityKind240::FuneralServiceStation) {
    channel_class = ChannelClass240::RegistryAccess;
    circuits = 1000;
  }
  if (facility.kind == FacilityKind240::SubsistenceReviewStation) {
    channel_class = ChannelClass240::CivilTelemetry;
    circuits = 1000;
  }
  const std::int64_t rating = clamp240(
      facility.service_span_milli_km,
      kMinServiceSpanMilliKm240,
      kMaxServiceRadiusMilliDm240);
  const std::int64_t share =
      facility.kind == FacilityKind240::DisasterReliefSupplyStation ? 10000 : 20000;
  Link240 link = make_link240(
      unique_link_id240(facility, "heal_tie"), "Heal connector",
      LinkKind240::ReliefConnector, channel_class, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link240* existing : distinct_links240(facility))
    signatures.insert(link_signature240(*existing));
  while (signatures.find(link_signature240(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-registry_gate node per component where one
// exists), in node-table relief-category.
inline std::vector<std::string> component_anchors240(
    const Facility240& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node240* node : distinct_nodes240(facility))
    node_ids.insert(node->id);
  for (const Link240* link :
       distinct_links240(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> valid;
  for (const Node240* node : distinct_nodes240(facility)) {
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
      const Node240* workload_node = facility.find_node(member);
      if (workload_node != nullptr &&
          workload_node->kind != NodeKind240::RegistryGate) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first240(State240* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err240("NullTarget", "heal_first");
  const std::vector<Diagnostic240> diagnostics =
      diagnostics240(*state);
  if (diagnostics.empty())
    return detail::err240("NoDiagnostic", "heal_first");
  const Diagnostic240 first = diagnostics.front();
  State240 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind240::CapacityExceeded: {
      if (first.entity == "facilities") {
        candidate.capacity = std::min<std::size_t>(
            kMaxFacilitys240, candidate.facilities.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Facility240& facility = candidate.facilities[first.index];
        Link240& link =
            facility.links[first.sub_index];
        const std::int64_t was =
            link.scheduling_capacity_milli_units_day;
        detail::settle_link240(&facility, &link);
        action = "raised placeholder "
                 "scheduling_capacity_milli_units_day to " +
                 std::to_string(
                     link.scheduling_capacity_milli_units_day) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Facility240& facility = candidate.facilities[first.index];
        Node240& node = facility.nodes[first.sub_index];
        const std::int64_t was_net_transfer =
            node.net_resource_transfer_milli_units_day;
        const std::int64_t was_stored =
            node.assigned_caseworkers_milli_units;
        detail::settle_node240(&node);
        action = "settled placeholder net_resource_transfer_milli_units_day " +
                 std::to_string(node.net_resource_transfer_milli_units_day) +
                 " and assigned_caseworkers_milli_units " +
                 std::to_string(node.assigned_caseworkers_milli_units) +
                 " within authored capacity for node " +
                 node.id + " in " + facility.id + " (was net resource transfer " +
                 std::to_string(was_net_transfer) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_facility =
            std::min<std::size_t>(
                kMaxNodesPerFacility240,
                candidate.facilities[first.index].nodes.size());
        action = "raised authored max_nodes_per_facility to " +
                 std::to_string(
                     candidate.max_nodes_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_facility =
            std::min<std::size_t>(
                kMaxLinksPerFacility240,
                candidate.facilities[first.index]
                    .links.size());
        action = "raised authored max_links_per_facility "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length240(candidate.facilities[first.index]);
        candidate.max_total_length_per_facility =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_facility to " +
            std::to_string(
                candidate.max_total_length_per_facility) +
            " (disclosed placeholder)";
      } else {
        Facility240& facility = candidate.facilities[first.index];
        const std::int64_t was =
            facility.daily_relief_capacity_milli_units;
        detail::settle_facility240(&facility);
        action = "raised placeholder "
                 "daily_relief_capacity_milli_units to " +
                 std::to_string(
                     facility.daily_relief_capacity_milli_units) +
                 " for " + facility.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind240::DuplicateFacilityId: {
      action = "dropped duplicate facility row " + first.subject +
               " (disclosed placeholder)";
      candidate.facilities.erase(
          candidate.facilities.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind240::EmptyFacilityName: {
      Facility240& facility = candidate.facilities[first.index];
      facility.name = "Unnamed facility";
      action = "authored placeholder facility name for " +
               facility.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind240::ParameterOutOfRange: {
      Facility240& facility = candidate.facilities[first.index];
      if (first.entity == "facility") {
        for (const detail::ParamDomain240& domain :
             detail::facility_domains240(facility)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::facility_field240(&facility, domain.field);
          const std::int64_t placeholder = detail::clamp240(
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
        detail::settle_facility240(&facility);
      } else if (first.entity == "node") {
        Node240& node = facility.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain240& domain :
             detail::node_domains240(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field240(&node, domain.field);
          const std::int64_t placeholder = detail::clamp240(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node240(&node);
      } else {
        Link240& link =
            facility.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain240& domain :
             detail::link_domains240(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field240(&link, domain.field);
          const std::int64_t placeholder = detail::clamp240(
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
        detail::settle_link240(&facility, &link);
      }
      break;
    }
    case DiagnosticKind240::FacilityKindConflict: {
      Facility240& facility = candidate.facilities[first.index];
      const FacilityKindRange240 range =
          facility_kind_range240(facility.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp240(*target, lo, hi);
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
      detail::settle_facility240(&facility);
      action = "authored placeholder " + fixes + " for " +
               facility.id + " facility_kind " +
               facility_kind_name240(facility.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind240::DuplicateNodeId: {
      Facility240& facility = candidate.facilities[first.index];
      action = "dropped duplicate node row " +
               facility.nodes[first.sub_index].id + " in " +
               facility.id + " (disclosed placeholder)";
      facility.nodes.erase(facility.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind240::DuplicateLink: {
      Facility240& facility = candidate.facilities[first.index];
      Link240& link = facility.links[first.sub_index];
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
            signatures.insert(detail::link_signature240(
                facility.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm240; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link240 probe = link;
          if (up <= kMaxLengthMilliKm240) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature240(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature240(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link240(&facility, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", scheduling_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind240::TopologyConflict:
    case DiagnosticKind240::SchedulingLossConflict: {
      Facility240& facility = candidate.facilities[first.index];
      if (first.entity == "node") {
        Node240& node = facility.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind240 was = node.kind;
          node.kind = was == NodeKind240::RegistryGate
                          ? NodeKind240::ReliefOffice
                          : NodeKind240::RegistryGate;
          detail::settle_node240(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name240(node.kind)) +
                   " for node " + node.id + " in " + facility.id +
                   " (was " + node_kind_name240(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_transfer =
              node.net_resource_transfer_milli_units_day;
          detail::settle_node240(&node);
          action = "settled placeholder net-relief_office/relief_bank/relief_category "
                   "for node " +
                   node.id + " in " + facility.id +
                   " (net_resource_transfer_milli_units_day " +
                   std::to_string(node.net_resource_transfer_milli_units_day) +
                   " was " + std::to_string(was_net_transfer) +
                   ", assigned_caseworkers_milli_units " +
                   std::to_string(
                       node.assigned_caseworkers_milli_units) +
                   ", caseworker_capacity_milli_units " +
                   std::to_string(
                       node.caseworker_capacity_milli_units) +
                   ", disclosed placeholder)";
        }
      } else {
        Link240& link =
            facility.links[first.sub_index];
        detail::settle_link240(&facility, &link);
        action = "authored placeholder kind/channel_class/"
                 "rating/loss-share/circuit/loss billing "
                 "for link " +
                 link.id + " in " + facility.id + " (kind " +
                 link_kind_name240(link.kind) +
                 ", channel_class " +
                 channel_class_name240(link.channel_class) +
                 ", scheduling_loss_milli_units_day " +
                 std::to_string(link.scheduling_loss_milli_units_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind240::ResourceImbalance: {
      Facility240& facility = candidate.facilities[first.index];
      const std::int64_t was_consumption =
          facility.resource_outbound_milli_units_day;
      detail::rebalance_relief_category240(&facility);
      action = "rebalanced placeholder "
               "resource_outbound_milli_units_day to " +
               std::to_string(facility.resource_outbound_milli_units_day) +
               " for " + facility.id + " (was " +
               std::to_string(was_consumption) +
               ", resource inbound equals resource outbound plus resource losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind240::DanglingNode: {
      Facility240& facility = candidate.facilities[first.index];
      Link240& link = facility.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&facility](std::string* meter,
                                      const std::string& other) {
        if (facility.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node240(facility, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // registry_gate (degree one once attached).
          facility.nodes.push_back(make_node240(
              *meter, *meter, NodeKind240::RegistryGate, 0, 0,
              facility.service_span_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link240(&facility, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + facility.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind240::IsolatedNode: {
      Facility240& facility = candidate.facilities[first.index];
      Node240& node = facility.nodes[first.sub_index];
      std::string target =
          detail::anchor_node240(facility, node.id);
      if (target.empty()) {
        for (const Node240* other : distinct_nodes240(facility))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id240(facility,
                                           "heal_gate");
        facility.nodes.push_back(make_node240(
            target, "Heal registry_gate", NodeKind240::RegistryGate, 0,
            0, facility.service_span_milli_km, 1000000, 0));
      }
      const Link240 tie =
          detail::placeholder_connector_link240(facility, node.id,
                                           target);
      facility.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind240::ReliefOffice) {
        node.kind = NodeKind240::RegistryGate;
        detail::settle_node240(&node);
        rekind = ", node rekinded relief_office to registry_gate";
      }
      Node240* target_node =
          detail::mutable_node240(&facility, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind240::RegistryGate &&
          node_degree240(facility, target) > 1) {
        target_node->kind = NodeKind240::ReliefOffice;
        detail::settle_node240(target_node);
        rekind += ", target rekinded registry_gate to relief_office";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind240::DisconnectedComponent: {
      Facility240& facility = candidate.facilities[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors240(facility);
      const Link240 tie =
          detail::placeholder_connector_link240(facility, anchors[0],
                                           anchors[1]);
      facility.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node240* anchor =
            detail::mutable_node240(&facility, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind240::RegistryGate &&
            node_degree240(facility, anchors[a]) > 1) {
          anchor->kind = NodeKind240::ReliefOffice;
          detail::settle_node240(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded registry_gate to relief_office";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind240::BacklogRisk:
    case DiagnosticKind240::CaseworkerSaturationRisk:
    case DiagnosticKind240::TemperatureConflict: {
      Facility240& facility = candidate.facilities[first.index];
      Node240& node = facility.nodes[first.sub_index];
      const std::int64_t was_relief_readiness_share =
          node.relief_readiness_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node240(&node, facility.kind);
      if (node.kind == NodeKind240::ReliefBank &&
          node.relief_category != ReliefCategory240::Empty) {
        if (facility.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = facility.temperature_milli_c;
        if (facility.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = facility.temperature_milli_c;
      }
      action =
          std::string("settled placeholder relief_category "
                      "definition for node ") +
          node.id + " in " + facility.id +
          " (relief_readiness_share_milli_permille " +
          std::to_string(
              node.relief_readiness_share_milli_permille) +
          " was " + std::to_string(was_relief_readiness_share) +
          ", temp window " +
          std::to_string(node.temp_min_milli_c) + ".." +
          std::to_string(node.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state240(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count240(candidate) >= diagnostics.size())
    return detail::err240(
        "HealNotReducing",
        std::string(diagnostic_kind_name240(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name240(first.kind)) +
              ": " + action;
  return "";
}

inline std::string refuse_runtime_civil_affairs_scheduling240() {
  return detail::err240(
      "RuntimeCivilAffairsSchedulingRefused",
      "authored_only=true:runtime_civil_affairs_scheduling=NOT_DONE");
}
inline std::string refuse_runtime_relief_simulation240() {
  return detail::err240(
      "RuntimeReliefSimulationRefused",
      "authored_only=true:runtime_relief_simulation=NOT_DONE");
}
inline std::string refuse_persistence240() {
  return detail::err240("PersistenceRefused",
                        "serialize240=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string refuse_real_window240() {
  return detail::err240("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe240(const State240& state) {
  const Summary240 summary = summary240(state);
  return "CivilAffairs240 facilities=" +
         std::to_string(summary.facility_count) + " distinct=" +
         std::to_string(summary.distinct_facility_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_relief_demand_milli_units=" +
         std::to_string(
             summary.total_daily_relief_demand_milli_units) +
         " mean_daily_relief_demand_milli_units=" +
         std::to_string(
             summary.mean_daily_relief_demand_milli_units) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " relief_banks=" +
         std::to_string(summary.relief_bank_count) +
         " mean_relief_stage_milli=" +
         std::to_string(summary.mean_relief_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_civil_affairs_scheduling=NOT_DONE "
         "runtime_relief_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe240 {
  bool drawn = false;
  std::string title;
  std::vector<FacilityRow240> facility_rows;
  std::vector<LinkRow240> link_rows;
  std::vector<NodeRow240> node_rows;
  std::vector<Diagnostic240> diagnostics;
  Summary240 summary;
  std::size_t facility_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_relief_demand_milli_units = 0;
  std::int64_t mean_daily_relief_demand_milli_units = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t registry_bank_count = 0;
  std::int64_t mean_relief_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult240 {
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
inline void apply_edit240(State240* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text240(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_facility_id240(
    const State240& state, const std::string& base) {
  if (state.find_facility(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_facility(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note240(
    const FacilityEvaluation240& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateFacilityId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult240 render_section240(
    State240* state, Probe240* probe = nullptr) {
  SectionResult240 result;
  Probe240 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe240();
  if (state == nullptr) {
    result.error = detail::err240("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Civil-affairs/relief facilities (240)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Civil-affairs/relief facilities (240)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "enwindow157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174/rail175/airport176/basestation177/waterworks178/firerescue179/hospital180/school181/police182/tourism183/retail185/food186/hotel187/office188/residential189/factory190/powerplant191/recycling192/park193/cemetery194/worship195/theatre196/library197/museum198/zoo199/amusement200/cinema201/fitness202/beauty203/pet204/autorepair205/fuelstation206/parking207/transit209/taxi210/courier211/bank212/civic213/court214/prison216/insurance217/telecom218/media219/datacenter220/ecommerce221/freight222/coldchain223/customs224/quality225/meteorology226/seismic227/hydrology228/forestry229/ocean230/miningadmin231/ecoadmin232/emergency233/safety234/market235/traffic236/urban237/health238/education_admin239; authored_only, "
      "runtime civil-affairs scheduling NOT_DONE, "
      "runtime relief simulation NOT_DONE, real "
      "window/click/GPU NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##240"))
    detail::apply_edit240(
        state, load_demo240(state),
        "loaded authored demo (11 facility rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or processed)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##240"))
    detail::apply_edit240(state, clear240(state),
                          "cleared to no facility "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##240")) {
    std::string healed;
    const std::string error = heal_first240(state, &healed);
    detail::apply_edit240(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Registry Guidance Station Facility##240")) {
    const std::string id =
        detail::unique_facility_id240(*state, "relief_station");
    Facility240 facility = make_facility240(
        id, id, FacilityKind240::ReliefStation, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    facility.nodes.push_back(make_node240(
        "service_kiosk_node", "ServiceKiosk", NodeKind240::ServiceKiosk,
        -12000000, 0, 10000, 5000000, 4000000));
    facility.nodes.push_back(make_node240(
        "assistance_lane_node", "AssistanceLane", NodeKind240::AssistanceLane,
        0, 0, 10000, 6000000, 0));
    facility.nodes.push_back(make_node240(
        "registry_bank", "RegistryBank", NodeKind240::RegistryBank, 10000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node240(
        "relief_bank_node", "ReliefBank", NodeKind240::ReliefBank, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    facility.links.push_back(make_link240(
        "inbound_resource", "Inbound resource route", LinkKind240::ReliefDispatchRoute,
        ChannelClass240::ReliefVehicle, "service_kiosk_node", "assistance_lane_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link240(
        "registry_bank_feed", "RegistryBank feed", LinkKind240::RegistryRoute,
        ChannelClass240::ReliefVehicle, "assistance_lane_node", "registry_bank", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link240(
        "relief_bank_tie", "ReliefBank connector", LinkKind240::ReliefConnector,
        ChannelClass240::RecordsContainer, "assistance_lane_node", "relief_bank_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit240(
        state, add_facility240(state, facility),
        "added relief_station facility " + id +
            " (service_kiosk/assistance_lane/registry_bank/relief_bank nodes, "
            "relief_dispatch_route/registry_route/relief_connector links)");
  }

  const std::vector<FacilityRow240> facility_rows =
      facility_rows240(*state);
  const std::vector<LinkRow240> link_rows =
      link_rows240(*state);
  const std::vector<NodeRow240> node_rows =
      node_rows240(*state);
  const std::vector<Diagnostic240> diagnostics =
      diagnostics240(*state);
  const Summary240 summary = summary240(*state);
  probe->facility_rows = facility_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->facility_count = summary.facility_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_relief_demand_milli_units =
      summary.total_daily_relief_demand_milli_units;
  probe->mean_daily_relief_demand_milli_units =
      summary.mean_daily_relief_demand_milli_units;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->registry_bank_count = summary.registry_bank_count;
  probe->mean_relief_stage_milli =
      summary.mean_relief_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu facility definitions (%zu distinct, known "
      "total daily relief demand %lld milli units, mean "
      "daily relief demand %lld, total site area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu transfer-bank nodes, mean relief stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu facility, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.facility_count, summary.distinct_facility_count,
      static_cast<long long>(
          summary.total_daily_relief_demand_milli_units),
      static_cast<long long>(
          summary.mean_daily_relief_demand_milli_units),
      static_cast<long long>(summary.total_site_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_facility_count, summary.node_count,
      summary.relief_bank_count,
      static_cast<long long>(
          summary.mean_relief_stage_milli),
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
            "##civil_affairs240_connectivity", ImVec2(0.0f, canvas_h),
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
                    IM_COL32(215, 220, 240, 255),
                    "facility (kind, site area, "
                    "response power)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 220, 240, 255),
                    "connectivity permille (marker: demand "
                    "ratio)");
      const ImU32 facility_kind_colors[8] = {
          IM_COL32(240, 150, 60, 255),  IM_COL32(240, 192, 80, 255),
          IM_COL32(120, 200, 120, 255), IM_COL32(90, 192, 170, 255),
          IM_COL32(70, 170, 90, 255),   IM_COL32(170, 120, 220, 255),
          IM_COL32(80, 150, 240, 255),  IM_COL32(220, 220, 150, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility240& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation240 evaluation =
            evaluate_facility240(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, response_power %lld)",
            facility.id.c_str(),
            facility_kind_name240(facility.kind),
            static_cast<long long>(
                facility.site_area_milli_m2),
            static_cast<long long>(
                facility.response_power_milli_kw));
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 220, 240, 255), label);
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
              detail::withheld_note240(evaluation, duplicate);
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
              std::to_string(evaluation.relief_bank_count) +
              " transfer-bank nodes, mean relief stage " +
              std::to_string(
                  evaluation.mean_relief_stage_milli);
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s", note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 220, 240, 255), note);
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
            "##civil_affairs240_links", ImVec2(0.0f, canvas_h), true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float node_x = origin.x + label_w;
      const float node_w = std::max(
          80.0f,
          ImGui::GetContentRegionAvail().x - label_w - 500.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 220, 240, 255),
                    "facility (nodes, links, components)");
      draw->AddText(ImVec2(node_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 220, 240, 255),
                    "link blocks by kind, width = length");
      const ImU32 kind_colors[6] = {
          IM_COL32(240, 150, 60, 255),  IM_COL32(240, 212, 90, 255),
          IM_COL32(90, 192, 240, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility240& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation240 evaluation =
            evaluate_facility240(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu nodes, %zu links, %zu components)",
            facility.id.c_str(), evaluation.node_count,
            evaluation.link_count, evaluation.component_count);
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 220, 240, 255), label);
        const ImVec2 node_min(node_x, y + 4.0f);
        const ImVec2 node_max(node_x + node_w, y + strip_h - 6.0f);
        draw->AddRectFilled(node_min, node_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld &&
            evaluation.total_length_milli_km > 0) {
          float cursor = node_x;
          for (const Link240* link :
               distinct_links240(facility)) {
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
              detail::withheld_note240(evaluation, duplicate);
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
                      IM_COL32(215, 220, 240, 255), note);
        ++result.link_strips_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Link strips: authored links only "
        "(relief_dispatch_route orange, registry_route yellow, "
        "relief_connector blue, civil_station_road grey, "
        "backup_registry_route purple, assistance_route red); "
        "withheld facilities are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic240& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!facility_rows.empty() &&
      ImGui::BeginTable("##civil_affairs240_facilities_table", 7,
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
                            240.0f);
    ImGui::TableSetupColumn("Daily relief demand",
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
    for (const FacilityRow240& row : facility_rows) {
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
              row.daily_relief_demand_milli_units));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text240(row.status);
      ++result.facility_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##civil_affairs240_links_table", 7,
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
    ImGui::TableSetupColumn("Relief-category / resource transfer",
                            ImGuiTableColumnFlags_WidthFixed,
                            240.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LinkRow240& row : link_rows) {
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
      detail::status_text240(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Relief-bank table: authored relief-category definitions
  // (relief_category, relief stage, civil-affairs readiness share, backlog /
  // caseworker need, temperature window) per relief_category
  // node; empty nodes are in the node rows.
  {
    std::size_t relief_category_rows = 0;
    for (const NodeRow240& row : node_rows)
      if (row.kind == "relief_bank") ++relief_category_rows;
    if (relief_category_rows > 0 &&
        ImGui::BeginTable("##civil_affairs240_relief_banks_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Facility",
                              ImGuiTableColumnFlags_WidthFixed,
                              192.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("ReliefCategory",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / civil-affairs readiness share",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Relief-category / caseworker need",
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
      for (const NodeRow240& row : node_rows) {
        if (row.kind != "relief_bank") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.facility_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.relief_category.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.relief_stage_milli),
            static_cast<long long>(
                row.relief_readiness_share_milli_permille));
        ImGui::TableSetColumnIndex(4);
        ImGui::Text(
            "%lld milli units/day, %lld milli h/day",
            static_cast<long long>(
                row.scheduling_need_milli_units_day),
            static_cast<long long>(
                row.caseworker_need_milli_units_day));
        ImGui::TableSetColumnIndex(5);
        ImGui::Text(
            "%lld..%lld milli C",
            static_cast<long long>(row.temp_min_milli_c),
            static_cast<long long>(row.temp_max_milli_c));
        ImGui::TableSetColumnIndex(6);
        ImGui::TextUnformatted(row.kind.c_str());
        ImGui::TableSetColumnIndex(7);
        detail::status_text240(row.status);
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
  probe->footer = describe240(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::civil_affairs240
