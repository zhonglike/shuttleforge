#pragma once

// Shuttleforge editor, 237th cut B group
// (2027-01-01): editor urban-enforcement / city-appearance
// data layer (urban-enforcement/city-appearance facility network definitions, node table with
// authored case-category definitions, urban-enforcement/city-appearance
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
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section and the firerescue179 fire/rescue section and the hospital180 hospital section and the school181 school section and the police182 police section and the tourism183 tourism section, the retail185 retail section, the food186 food section and the hotel187 hotel section, the office188 office section and the residential189 residential section and the factory190 factory section and the powerplant191 powerplant section and the recycling192 recycling section and the park193 park section, the cemetery194 cemetery section, the worship195 worship section and the theatre196 theatre section and the library197 library section and the museum198 museum section, the zoo199 zoo section and the amusement200 amusement section and the cinema201 cinema section and the fitness202 fitness section and the beauty203 beauty section and the pet204 pet section and the autorepair205 auto-repair section and the fuelstation206 section and the parking207 section and the transit209 section, the taxi210 section, the courier211 section, the bank212 section, the civic213 section and the court214 section, the prison216 section, the insurance217 section and the telecom218 section and the media219 section and the datacenter220 section and the ecommerce221 section and the freight222 section and the coldchain223 section and the customs224 section and the quality225 section, the meteorology226 section and the seismic227 section and the hydrology228 section and the forestry229 section and the ocean230 section and the miningadmin231 section and the ecoadmin232 section and the emergency233 section and the safety234 section and the market235 section and the traffic236 section), not a new panel: urban-enforcement/city-appearance facilities
// carry what the ecology / agriculture
// / fisheries / emergency / logistics / customs
// sections author, so the urban-enforcement/city-appearance facility definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a urban-enforcement/city-appearance facility; no node table, no case-category
// definition, no urban-enforcement/city-appearance link and no
// resource balance exists in the editor):
//   - facility definitions: id / name / kind
//     (urban_enforcement_detachment, urban_enforcement_squadron, city_appearance_office,
//     illegal_construction_center, street_order_center, urban_command_center,
//     sanitation_inspection_station or market_order_station) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- service span in
//     milli km [100, 1000000], site area
//     in milli m2 [1, 400000000000],
//     enforcement power in milli kW [0, 300000],
//     daily enforcement demand and authored daily enforcement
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
//     states a legal site-area / enforcement_power
//     / availability-share / service-span /
//     temperature window, see
//     facility_kind_range237: a illegal_construction_center
//     authors service span at least 10000 milli km
//     (10 km) and enforcement power at least
//     30000 milli kW, a city_appearance_office service span at
//     most 35000 milli km (35 km city_appearance_office
//     window) and at least ten percent availability
//     share, a market_order_station ambient at most
//     5 deg C (cold-environment training window), a urban_enforcement_detachment service span at
//     least 110000 milli km (110 km)), else
//     FacilityKindConflict. Authored resource must
//     conserve exactly: resource inbound equals
//     resource outbound plus resource losses, else
//     ResourceImbalance; authored daily enforcement
//     demand over the authored daily enforcement
//     capacity is CapacityExceeded;
//   - a node table per facility: node id, name,
//     kind (enforcement_office / inspection_gate / case_review_bench /
//     seized_goods_yard / impounded_goods_lane / service_kiosk /
//     permit_bank / case_bank), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], enforcement_readiness_share
//     in milli permille [100, 1000000], scheduling
//     capacity in milli units/day [0, 1000000000],
//     signed net resource transfer in milli units/day
//     [-1000000000, 1000000000] (positive =
//     service_kiosk enforcement or case_bank release,
//     negative = permit_bank draw or case_bank
//     filling), assigned officer and officer capacity
//     in milli units [0, 1000000000000], and an
//     authored case-category definition: case_category (empty /
//     unlicensed_vending_case / illegal_construction_case / street_occupation_case / sanitation_breach_case / illegal_signage_case
//     / noise_disturbance_case / urban_enforcement_case), case stage in
//     milli stages [0, 5000] (1000 booked, 2000
//     scheduled, 3000 ready, 4000 loaded, 5000
//     complete), scheduling need in milli
//     units/day [0, 20000], officer need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a case_bank or
//     permit_bank authors a non-empty case category (with stage at least 1000
//     and positive scheduling / officer need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. A case_category
//     node whose enforcement_readiness_share is below twenty
//     milli permille per milli units/day of case-category
//     need is BacklogRisk; assigned officers above
//     900 permille of officer capacity
//     (illegal_construction_case case_category and sanitation_inspection_station facilities
//     exempt) is OfficerSaturationRisk; an inverted temperature
//     window, or facility ambient temperature
//     outside the case-category window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a inspection_gate with degree
//     above one or a enforcement_office with degree below
//     two is TopologyConflict. Net resource transfer must
//     agree with the node kind (a service_kiosk
//     never authors negative net resource transfer, a
//     permit_bank never positive, enforcement_office /
//     inspection_gate / case_review_bench / seized_goods_yard /
//     impounded_goods_lane author exactly zero, a
//     case_bank may fill or release), else
//     TopologyConflict; net resource transfer beyond the
//     authored scheduling capacity is
//     CapacityExceeded. Only a case_bank may
//     author assigned officers or officer capacity,
//     assigned officers over officer capacity is
//     CapacityExceeded, and a case_bank transferring
//     with no officer capacity is
//     TopologyConflict;
//   - a urban-enforcement/city-appearance link table per facility:
//     link id, name, kind (enforcement_dispatch_route /
//     patrol_route / case_connector / urban_station_road /
//     backup_patrol_route / rectification_route), channel_class
//     (patrol_vehicle / officer_shuttle / evidence_container /
//     inspection_access / removal_truck_dispatch / enforcement_telemetry), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], leg count in
//     milli legs [1000, 20000], officer capacity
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
//     outside a urban_enforcement_squadron / city_appearance_office / street_order_center
//     / urban_command_center facility, a removal_truck_dispatch outside
//     a sanitation_inspection_station / city_appearance_office / street_order_center facility
//     or a non-removal_truck_dispatch channel_class inside a sanitation_inspection_station,
//     a illegal_construction_center link service radius over 30000 or an
//     market_order_station link service radius over 10000 milli km, a
//     sanitation_inspection_station scheduling-loss share over 40000 milli
//     permille, a fractional leg count, a
//     self-loop, a service radius under the
//     service span, a urban_station_road
//     touching no case_review_bench node, a backup_patrol_route
//     touching no seized_goods_yard or impounded_goods_lane node)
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
//     service_kiosk / permit_bank / case_bank node
//     counts, total signed net resource transfer, total
//     assigned officer and officer capacity, occupancy
//     fill in permille, mean case stage and
//     mean officer need over transfer-bank / case-bank
//     authoring nodes, total case-category scheduling need, total link length,
//     mean service radius, total link resource transfer
//     and scheduling capacity, resource balance residual,
//     demand ratio in permille (daily enforcement
//     demand over authored daily enforcement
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
//     authored-data arithmetic, not a case-category / officer or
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
//     enforcement demand, node net resource transfer,
//     assigned officer),
//     backlog risk, officer_saturation and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed link;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize237).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; facility kind and
//     every facility parameter are authored
//     atomically, a node kind, case-category definition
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
// Honest limits: runtime urban enforcement scheduling
// NOT_DONE (nothing here runs a urban-enforcement/city-appearance facility,
// schedules urban-enforcement handling, assigns a case category,
// advances a case stage or touches a solver),
// runtime case simulation NOT_DONE (no resource
// moves over time, no assigned officers fill or
// release, no enforcement_readiness_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize237 is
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

namespace wf::editor::urban237 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeUrbanEnforcementSchedulingDone = false;
inline constexpr bool kRuntimeCaseSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredFacilityOnly = true;
inline constexpr std::size_t kAppPanelCount237 = 68;
inline constexpr std::size_t kI18nEntryCount237 = 114;
inline constexpr std::size_t kCjkMergeCount237 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr bool kClaimsSuperior = false;
inline constexpr bool kClaimsParity = false;
inline constexpr std::size_t kMaxFacilitys237 = 256;
inline constexpr std::size_t kMaxNodesPerFacility237 = 1024;
inline constexpr std::size_t kMaxLinksPerFacility237 = 2048;
inline constexpr std::size_t kMaxIdLength237 = 64;
inline constexpr std::size_t kMaxNodeIdLength237 = 48;
inline constexpr std::size_t kMaxNameLength237 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinServiceSpanMilliKm237 = 100;
inline constexpr std::int64_t kMaxServiceSpanMilliKm237 =
    1000000;
inline constexpr std::int64_t kMaxSiteAreaMilliM2237 =
    400000000000LL;
inline constexpr std::int64_t kMaxOperatingPowerMilliKw237 = 300000;
inline constexpr std::int64_t kMaxDailyEnforcementMilliUnits237 =
    2000000000000LL;
inline constexpr std::int64_t kMaxCaseCategoryMilliUnitsDay237 =
    2000000000000LL;
inline constexpr std::int64_t kMaxAvailabilityShareMilliPermille237 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC237 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC237 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM237 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliUnitsDay237 =
    1000000000;
inline constexpr std::int64_t kMaxNetResourceTransferMilliUnitsDay237 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm237 = 10000000;
inline constexpr std::int64_t kMinLegCountMilli237 = 1000;
inline constexpr std::int64_t kMaxLegCountMilli237 = 20000;
inline constexpr std::int64_t kMinOfficerCapacityMilliPersons237 = 1000;
inline constexpr std::int64_t kMaxOfficerCapacityMilliPersons237 = 200000;
inline constexpr std::int64_t kMaxServiceRadiusMilliDm237 =
    1000000;
inline constexpr std::int64_t kMaxSchedulingLossShareMilliPermille237 = 200000;
inline constexpr std::int64_t kMaxLinkTransferMilliUnitsDay237 =
    1000000000;
inline constexpr std::int64_t kMaxSchedulingLossMilliUnitsDay237 = 1000000000;
inline constexpr std::int64_t
    kMaxOccupiedOfficerMilliUnits237 = 1000000000000LL;
inline constexpr std::int64_t kMaxIllegalConstructionCenterServiceRadiusMilliDm237 = 30000;
inline constexpr std::int64_t kMaxMarketOrderStationServiceRadiusMilliDm237 =
    10000;
inline constexpr std::int64_t kMaxSanitationInspectionStationSchedulingLossShareMilliPermille237 =
    40000;
inline constexpr std::int64_t kMinEnforcementReadinessShareMilliPermille237 = 100;
inline constexpr std::int64_t kMaxEnforcementReadinessShareMilliPermille237 =
    1000000;
inline constexpr std::int64_t kMaxHandlingStageMilli237 = 5000;
inline constexpr std::int64_t kMaxSchedulingNeedMilliUnitsDay237 = 20000;
inline constexpr std::int64_t kMaxOfficerNeedMilliUnitsDay237 = 24000;
// Low-grade threshold: urban readiness share (milli
// permille) below this factor times the case_category
// scheduling need (milli units/day) is BacklogRisk.
inline constexpr std::int64_t kBacklogPerSchedulingNeed237 = 20;
inline constexpr std::int64_t
    kOfficerSaturationOccupancyPermille237 = 900;

enum class FacilityKind237 {
  UrbanEnforcementDetachment,
  UrbanEnforcementSquadron,
  CityAppearanceOffice,
  IllegalConstructionCenter,
  StreetOrderCenter,
  UrbanCommandCenter,
  SanitationInspectionStation,
  MarketOrderStation,
};

inline const char* facility_kind_name237(FacilityKind237 facility_kind) {
  switch (facility_kind) {
    case FacilityKind237::UrbanEnforcementDetachment: return "urban_enforcement_detachment";
    case FacilityKind237::UrbanEnforcementSquadron: return "urban_enforcement_squadron";
    case FacilityKind237::CityAppearanceOffice: return "city_appearance_office";
    case FacilityKind237::IllegalConstructionCenter: return "illegal_construction_center";
    case FacilityKind237::StreetOrderCenter: return "street_order_center";
    case FacilityKind237::UrbanCommandCenter: return "urban_command_center";
    case FacilityKind237::SanitationInspectionStation: return "sanitation_inspection_station";
    case FacilityKind237::MarketOrderStation: return "market_order_station";
  }
  return "urban_enforcement_detachment";
}

// KindWindow that defines a facility_kind. A facility
// authored outside its window is a
// FacilityKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct FacilityKindRange237 {
  std::int64_t area_lo;
  std::int64_t area_hi;
  std::int64_t enforcement_power_lo;
  std::int64_t enforcement_power_hi;
  std::int64_t availability_window_lo;
  std::int64_t availability_window_hi;
  std::int64_t length_lo;
  std::int64_t length_hi;
  std::int64_t temperature_lo;
  std::int64_t temperature_hi;
};

inline FacilityKindRange237 facility_kind_range237(
    FacilityKind237 facility_kind) {
  switch (facility_kind) {
    case FacilityKind237::UrbanEnforcementDetachment:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case FacilityKind237::UrbanEnforcementSquadron:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case FacilityKind237::CityAppearanceOffice:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case FacilityKind237::IllegalConstructionCenter:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case FacilityKind237::StreetOrderCenter:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case FacilityKind237::UrbanCommandCenter:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case FacilityKind237::SanitationInspectionStation:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case FacilityKind237::MarketOrderStation:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind237 {
  EnforcementOffice,
  InspectionGate,
  CaseReviewBench,
  SeizedGoodsYard,
  ImpoundedGoodsLane,
  ServiceKiosk,
  PermitBank,
  CaseBank,
};

inline const char* node_kind_name237(NodeKind237 kind) {
  switch (kind) {
    case NodeKind237::EnforcementOffice: return "enforcement_office";
    case NodeKind237::InspectionGate: return "inspection_gate";
    case NodeKind237::CaseReviewBench:
      return "case_review_bench";
    case NodeKind237::SeizedGoodsYard: return "seized_goods_yard";
    case NodeKind237::ImpoundedGoodsLane: return "impounded_goods_lane";
    case NodeKind237::ServiceKiosk: return "service_kiosk";
    case NodeKind237::PermitBank: return "permit_bank";
    case NodeKind237::CaseBank: return "case_bank";
  }
  return "enforcement_office";
}

enum class LinkKind237 {
  EnforcementDispatchRoute,
  PatrolRoute,
  CaseConnector,
  UrbanStationRoad,
  BackupPatrolRoute,
  RectificationRoute,
};

inline const char* link_kind_name237(LinkKind237 kind) {
  switch (kind) {
    case LinkKind237::EnforcementDispatchRoute: return "enforcement_dispatch_route";
    case LinkKind237::PatrolRoute: return "patrol_route";
    case LinkKind237::CaseConnector: return "case_connector";
    case LinkKind237::UrbanStationRoad:
      return "urban_station_road";
    case LinkKind237::BackupPatrolRoute:
      return "backup_patrol_route";
    case LinkKind237::RectificationRoute: return "rectification_route";
  }
  return "enforcement_dispatch_route";
}

enum class ChannelClass237 {
  PatrolVehicle,
  OfficerShuttle,
  EvidenceContainer,
  InspectionAccess,
  RemovalTruckDispatch,
  EnforcementTelemetry,
};

inline const char* channel_class_name237(ChannelClass237 channel_class) {
  switch (channel_class) {
    case ChannelClass237::PatrolVehicle: return "patrol_vehicle";
    case ChannelClass237::OfficerShuttle: return "officer_shuttle";
    case ChannelClass237::EvidenceContainer: return "evidence_container";
    case ChannelClass237::InspectionAccess: return "inspection_access";
    case ChannelClass237::RemovalTruckDispatch: return "removal_truck_dispatch";
    case ChannelClass237::EnforcementTelemetry: return "enforcement_telemetry";
  }
  return "patrol_vehicle";
}

enum class CaseCategory237 {
  Empty,
  UnlicensedVendingCase,
  IllegalConstructionCase,
  StreetOccupationCase,
  SanitationBreachCase,
  IllegalSignageCase,
  NoiseDisturbanceCase,
  UrbanEnforcementCase,
};

inline const char* case_category_name237(CaseCategory237 case_category) {
  switch (case_category) {
    case CaseCategory237::Empty: return "empty";
    case CaseCategory237::UnlicensedVendingCase: return "unlicensed_vending_case";
    case CaseCategory237::IllegalConstructionCase: return "illegal_construction_case";
    case CaseCategory237::StreetOccupationCase: return "street_occupation_case";
    case CaseCategory237::SanitationBreachCase: return "sanitation_breach_case";
    case CaseCategory237::IllegalSignageCase: return "illegal_signage_case";
    case CaseCategory237::NoiseDisturbanceCase: return "noise_disturbance_case";
    case CaseCategory237::UrbanEnforcementCase: return "urban_enforcement_case";
  }
  return "empty";
}

enum class DiagnosticKind237 {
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
  OfficerSaturationRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name237(
    DiagnosticKind237 kind) {
  switch (kind) {
    case DiagnosticKind237::DuplicateFacilityId:
      return "DuplicateFacilityId";
    case DiagnosticKind237::EmptyFacilityName:
      return "EmptyFacilityName";
    case DiagnosticKind237::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind237::FacilityKindConflict:
      return "FacilityKindConflict";
    case DiagnosticKind237::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind237::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind237::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind237::SchedulingLossConflict:
      return "SchedulingLossConflict";
    case DiagnosticKind237::ResourceImbalance:
      return "ResourceImbalance";
    case DiagnosticKind237::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind237::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind237::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind237::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind237::BacklogRisk:
      return "BacklogRisk";
    case DiagnosticKind237::OfficerSaturationRisk:
      return "OfficerSaturationRisk";
    case DiagnosticKind237::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err237(const char* name,
                          const std::string& detail) {
  return std::string("Urban237") + name + ":" + detail;
}
inline bool valid_id237(const std::string& id,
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
inline bool blank237(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free237(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp237(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node237 {
  std::string id;
  std::string name;
  NodeKind237 kind = NodeKind237::EnforcementOffice;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t enforcement_readiness_share_milli_permille = 10000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  // Signed net resource transfer: positive service_kiosk
  // response or case_bank release, negative case_category
  // uptake or case_bank filling, zero for
  // passive node kinds.
  std::int64_t net_resource_transfer_milli_units_day = 0;
  // CaseBank only: assigned officer never above
  // case_bank capacity (CapacityExceeded).
  std::int64_t assigned_officers_milli_units = 0;
  std::int64_t officer_capacity_milli_units = 0;
  // Authored case-category definition. Only a case_bank
  // or permit_bank authors a non-empty case category;
  // every other node authors empty with zero stage
  // and needs.
  CaseCategory237 case_category = CaseCategory237::Empty;
  std::int64_t case_stage_milli = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t officer_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node237& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           enforcement_readiness_share_milli_permille == o.enforcement_readiness_share_milli_permille &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           net_resource_transfer_milli_units_day == o.net_resource_transfer_milli_units_day &&
           assigned_officers_milli_units ==
               o.assigned_officers_milli_units &&
           officer_capacity_milli_units ==
               o.officer_capacity_milli_units &&
           case_category == o.case_category &&
           case_stage_milli == o.case_stage_milli &&
           scheduling_need_milli_units_day ==
               o.scheduling_need_milli_units_day &&
           officer_need_milli_units_day ==
               o.officer_need_milli_units_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link237 {
  std::string id;
  std::string name;
  LinkKind237 kind = LinkKind237::EnforcementDispatchRoute;
  ChannelClass237 channel_class = ChannelClass237::PatrolVehicle;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t leg_count_milli = 2000;
  std::int64_t officer_capacity_milli_persons = 70000;
  std::int64_t service_radius_milli_km = 35000;
  std::int64_t scheduling_loss_share_milli_permille = 20000;
  std::int64_t scheduling_transfer_milli_units_day = 1000000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  std::int64_t scheduling_loss_milli_units_day = 20000;
  bool operator==(const Link237& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           channel_class == o.channel_class && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           leg_count_milli == o.leg_count_milli &&
           officer_capacity_milli_persons == o.officer_capacity_milli_persons &&
           service_radius_milli_km == o.service_radius_milli_km &&
           scheduling_loss_share_milli_permille == o.scheduling_loss_share_milli_permille &&
           scheduling_transfer_milli_units_day == o.scheduling_transfer_milli_units_day &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           scheduling_loss_milli_units_day == o.scheduling_loss_milli_units_day;
  }
};

struct Facility237 {
  std::string id;
  std::string name;
  FacilityKind237 kind = FacilityKind237::UrbanEnforcementSquadron;
  std::int64_t service_span_milli_km = 10000;
  std::int64_t site_area_milli_m2 = 5000000;
  std::int64_t enforcement_power_milli_kw = 50000;
  std::int64_t daily_enforcement_demand_milli_units = 60000000;
  // Authored daily capacity, milli units per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_enforcement_capacity_milli_units = 120000000;
  std::int64_t resource_inbound_milli_units_day = 70000000;
  std::int64_t resource_outbound_milli_units_day = 60000000;
  std::int64_t resource_losses_milli_units_day = 10000000;
  std::int64_t availability_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node237> nodes;
  std::vector<Link237> links;
  const Node237* find_node(const std::string& node_id) const {
    for (const Node237& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link237* find_link(
      const std::string& link_id) const {
    for (const Link237& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Facility237& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           service_span_milli_km == o.service_span_milli_km &&
           site_area_milli_m2 == o.site_area_milli_m2 &&
           enforcement_power_milli_kw == o.enforcement_power_milli_kw &&
           daily_enforcement_demand_milli_units ==
               o.daily_enforcement_demand_milli_units &&
           daily_enforcement_capacity_milli_units ==
               o.daily_enforcement_capacity_milli_units &&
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

struct State237 {
  std::size_t capacity = 64;  // authored facility rows
  // Authored node / link bounds per facility.
  std::size_t max_nodes_per_facility = 128;
  std::size_t max_links_per_facility = 256;
  // Authored total-length bound per facility, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_facility = 100000000;
  std::vector<Facility237> facilities;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateFacilityId diagnostic, never used.
  const Facility237* find_facility(const std::string& id) const {
    for (const Facility237& facility : facilities)
      if (facility.id == id) return &facility;
    return nullptr;
  }
  bool operator==(const State237& o) const {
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

inline State237 make_default_state237() { return State237(); }

inline Node237 make_node237(
    const std::string& id, const std::string& name,
    NodeKind237 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t enforcement_readiness_share_milli_permille,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t net_resource_transfer_milli_units_day,
    std::int64_t assigned_officers_milli_units = 0,
    std::int64_t officer_capacity_milli_units = 0) {
  Node237 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.enforcement_readiness_share_milli_permille = enforcement_readiness_share_milli_permille;
  node.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  node.net_resource_transfer_milli_units_day = net_resource_transfer_milli_units_day;
  node.assigned_officers_milli_units = assigned_officers_milli_units;
  node.officer_capacity_milli_units = officer_capacity_milli_units;
  if (kind == NodeKind237::CaseBank ||
      kind == NodeKind237::PermitBank) {
    // Standard case-category definition for a case-bank
    // or transfer-bank authoring node; set_node237
    // authors it atomically when a different case category
    // class is wanted.
    node.case_category = CaseCategory237::UnlicensedVendingCase;
    node.case_stage_milli = 3000;
    node.scheduling_need_milli_units_day = 5000;
    node.officer_need_milli_units_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link237 make_link237(
    const std::string& id, const std::string& name,
    LinkKind237 kind, ChannelClass237 channel_class,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t leg_count_milli, std::int64_t officer_capacity_milli_persons,
    std::int64_t service_radius_milli_km,
    std::int64_t scheduling_loss_share_milli_permille,
    std::int64_t scheduling_transfer_milli_units_day,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t scheduling_loss_milli_units_day) {
  Link237 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.channel_class = channel_class;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.leg_count_milli = leg_count_milli;
  link.officer_capacity_milli_persons = officer_capacity_milli_persons;
  link.service_radius_milli_km = service_radius_milli_km;
  link.scheduling_loss_share_milli_permille = scheduling_loss_share_milli_permille;
  link.scheduling_transfer_milli_units_day = scheduling_transfer_milli_units_day;
  link.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  link.scheduling_loss_milli_units_day = scheduling_loss_milli_units_day;
  return link;
}

inline Facility237 make_facility237(
    const std::string& id, const std::string& name,
    FacilityKind237 kind, std::int64_t service_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t enforcement_power_milli_kw,
    std::int64_t daily_enforcement_demand_milli_units,
    std::int64_t daily_enforcement_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Facility237 facility;
  facility.id = id;
  facility.name = name;
  facility.kind = kind;
  facility.service_span_milli_km = service_span_milli_km;
  facility.site_area_milli_m2 = site_area_milli_m2;
  facility.enforcement_power_milli_kw = enforcement_power_milli_kw;
  facility.daily_enforcement_demand_milli_units =
      daily_enforcement_demand_milli_units;
  facility.daily_enforcement_capacity_milli_units =
      daily_enforcement_capacity_milli_units;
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
inline std::vector<const Node237*> distinct_nodes237(
    const Facility237& facility) {
  std::vector<const Node237*> out;
  std::set<std::string> seen;
  for (const Node237& node : facility.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link237*> distinct_links237(
    const Facility237& facility) {
  std::vector<const Link237*> out;
  std::set<std::string> seen;
  for (const Link237& link : facility.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree237(const Facility237& facility,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node237* node : distinct_nodes237(facility))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link237* link :
       distinct_links237(facility)) {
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
inline std::size_t component_count237(
    const Facility237& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node237* node : distinct_nodes237(facility))
    node_ids.insert(node->id);
  for (const Link237* link :
       distinct_links237(facility)) {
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

inline std::size_t node_kind_count237(const Facility237& facility,
                                      NodeKind237 kind) {
  std::size_t count = 0;
  for (const Node237* node : distinct_nodes237(facility))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count237(
    const Facility237& facility, LinkKind237 kind) {
  std::size_t count = 0;
  for (const Link237* link :
       distinct_links237(facility))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count237(
    const Facility237& facility) {
  std::set<int> seen;
  for (const Node237* node : distinct_nodes237(facility))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count237(
    const Facility237& facility) {
  std::set<int> seen;
  for (const Link237* link :
       distinct_links237(facility))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_channel_class_count237(
    const Facility237& facility) {
  std::set<int> seen;
  for (const Link237* link :
       distinct_links237(facility))
    seen.insert(static_cast<int>(link->channel_class));
  return seen.size();
}

inline std::int64_t total_length237(
    const Facility237& facility) {
  std::int64_t total = 0;
  for (const Link237* link :
       distinct_links237(facility))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_scheduling_transfer237(
    const Facility237& facility) {
  std::int64_t total = 0;
  for (const Link237* link :
       distinct_links237(facility))
    total += link->scheduling_transfer_milli_units_day;
  return total;
}

inline std::int64_t total_link_scheduling_capacity237(
    const Facility237& facility) {
  std::int64_t total = 0;
  for (const Link237* link :
       distinct_links237(facility))
    total += link->scheduling_capacity_milli_units_day;
  return total;
}

// Mean link service radius, milli km; zero with
// no links.
inline std::int64_t mean_service_radius237(
    const Facility237& facility) {
  const std::size_t count = distinct_links237(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link237* link :
       distinct_links237(facility))
    total += link->service_radius_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_leg_count237(
    const Facility237& facility) {
  const std::size_t count = distinct_links237(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link237* link :
       distinct_links237(facility))
    total += link->leg_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// CaseCategory inbound minus resource outbound minus resource losses
// losses,
// milli units per day; zero is exact authored
// resource conservation.
inline std::int64_t resource_residual237(
    const Facility237& facility) {
  return facility.resource_inbound_milli_units_day -
         facility.resource_outbound_milli_units_day -
         facility.resource_losses_milli_units_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille237(
    const Facility237& facility) {
  if (facility.daily_enforcement_capacity_milli_units <= 0) return 0;
  return facility.daily_enforcement_demand_milli_units * 1000 /
         facility.daily_enforcement_capacity_milli_units;
}

// Authored scheduling_loss at the authored enforcement_office and scheduling_loss
// share, milli units/day: scheduling_transfer_milli_units_day *
// scheduling_loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored scheduling_loss is returned so no
// scheduling_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_scheduling_loss237(const Link237& link) {
  if (link.scheduling_transfer_milli_units_day < 0 ||
      link.scheduling_transfer_milli_units_day > kMaxLinkTransferMilliUnitsDay237 ||
      link.scheduling_loss_share_milli_permille < 0 ||
      link.scheduling_loss_share_milli_permille >
          kMaxSchedulingLossShareMilliPermille237)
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
inline std::int64_t connectivity_permille237(
    const Facility237& facility) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links237(facility).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count237(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count237(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_channel_class_count237(facility)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count237(facility);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille237(
    const Facility237& facility) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille237(facility) / 2);
  const std::int64_t score =
      connectivity_permille237(facility) - penalty;
  return score < 0 ? 0 : score;
}

// Mean case stage over distinct case-bank /
// transfer-bank authoring nodes, milli stages; zero
// with no authoring node.
inline std::int64_t mean_case_stage237(
    const Facility237& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node237* node : distinct_nodes237(facility))
    if (node->kind == NodeKind237::CaseBank ||
        node->kind == NodeKind237::PermitBank) {
      total += node->case_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock scheduling need over distinct
// case-bank / transfer-bank authoring nodes, milli
// units/day.
inline std::int64_t total_scheduling_need237(
    const Facility237& facility) {
  std::int64_t total = 0;
  for (const Node237* node : distinct_nodes237(facility))
    if (node->kind == NodeKind237::CaseBank ||
        node->kind == NodeKind237::PermitBank)
      total += node->scheduling_need_milli_units_day;
  return total;
}

// Mean officer need over distinct case-bank /
// transfer-bank authoring nodes, milli units/day;
// zero with no authoring node.
inline std::int64_t mean_officer_need237(
    const Facility237& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node237* node : distinct_nodes237(facility))
    if (node->kind == NodeKind237::CaseBank ||
        node->kind == NodeKind237::PermitBank) {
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
inline std::string validate_state237(const State237& state) {
  if (!state.authored_only)
    return detail::err237("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxFacilitys237)
    return detail::err237(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_facility < 1 ||
      state.max_nodes_per_facility > kMaxNodesPerFacility237)
    return detail::err237(
        "MaxNodesInvalid",
        "max_nodes_per_facility=" +
            std::to_string(state.max_nodes_per_facility));
  if (state.max_links_per_facility < 1 ||
      state.max_links_per_facility >
          kMaxLinksPerFacility237)
    return detail::err237(
        "MaxLinksInvalid",
        "max_links_per_facility=" +
            std::to_string(state.max_links_per_facility));
  if (state.max_total_length_per_facility < 1 ||
      state.max_total_length_per_facility > 4000000000000LL)
    return detail::err237(
        "MaxTotalLengthInvalid",
        "max_total_length_per_facility=" +
            std::to_string(state.max_total_length_per_facility));
  if (state.facilities.size() > kMaxFacilitys237)
    return detail::err237(
        "FacilityCountOverCap",
        "count=" + std::to_string(state.facilities.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Facility237& facility : state.facilities) {
    if (!detail::valid_id237(facility.id, kMaxIdLength237))
      return detail::err237("FacilityIdInvalid",
                            "id=" + facility.id);
    if (facility.name.size() > kMaxNameLength237 ||
        !detail::control_free237(facility.name))
      return detail::err237("FacilityNameInvalid",
                            "id=" + facility.id);
    if (!wide(facility.service_span_milli_km) ||
        !wide(facility.site_area_milli_m2) ||
        !wide(facility.enforcement_power_milli_kw) ||
        !wide(facility.daily_enforcement_demand_milli_units) ||
        !wide(facility.daily_enforcement_capacity_milli_units) ||
        !wide(facility.resource_inbound_milli_units_day) ||
        !wide(facility.resource_outbound_milli_units_day) ||
        !wide(facility.resource_losses_milli_units_day) ||
        !wide(facility.availability_share_milli_permille) ||
        !wide(facility.temperature_milli_c))
      return detail::err237("FacilityParameterInvalid",
                            "id=" + facility.id);
    if (facility.nodes.size() > kMaxNodesPerFacility237)
      return detail::err237(
          "NodeCountOverCap",
          "id=" + facility.id +
              ":count=" + std::to_string(facility.nodes.size()));
    for (const Node237& node : facility.nodes) {
      if (!detail::valid_id237(node.id, kMaxNodeIdLength237))
        return detail::err237(
            "NodeIdInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength237 ||
          !detail::control_free237(node.name))
        return detail::err237(
            "NodeNameInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.enforcement_readiness_share_milli_permille) ||
          !wide(node.scheduling_capacity_milli_units_day) ||
          !wide(node.net_resource_transfer_milli_units_day) ||
          !wide(node.assigned_officers_milli_units) ||
          !wide(node.officer_capacity_milli_units) ||
          !wide(node.case_stage_milli) ||
          !wide(node.scheduling_need_milli_units_day) ||
          !wide(node.officer_need_milli_units_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err237(
            "NodeParameterInvalid",
            "facility=" + facility.id + ":node=" + node.id);
    }
    if (facility.links.size() > kMaxLinksPerFacility237)
      return detail::err237(
          "LinkCountOverCap",
          "id=" + facility.id + ":count=" +
              std::to_string(facility.links.size()));
    for (const Link237& link : facility.links) {
      if (!detail::valid_id237(link.id, kMaxNodeIdLength237))
        return detail::err237(
            "LinkIdInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength237 ||
          !detail::control_free237(link.name))
        return detail::err237(
            "LinkNameInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (!detail::valid_id237(link.from_node,
                               kMaxNodeIdLength237) ||
          !detail::valid_id237(link.to_node,
                               kMaxNodeIdLength237))
        return detail::err237(
            "LinkNodeInvalid",
            "facility=" + facility.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.leg_count_milli) ||
          !wide(link.officer_capacity_milli_persons) ||
          !wide(link.service_radius_milli_km) ||
          !wide(link.scheduling_loss_share_milli_permille) ||
          !wide(link.scheduling_transfer_milli_units_day) ||
          !wide(link.scheduling_capacity_milli_units_day) ||
          !wide(link.scheduling_loss_milli_units_day))
        return detail::err237(
            "LinkParameterInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic237 {
  DiagnosticKind237 kind =
      DiagnosticKind237::ParameterOutOfRange;
  std::string entity;     // facility / node / link / facilities
  std::string subject;    // facility id (or facilities)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // facility row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic237 make_diagnostic237(
    DiagnosticKind237 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic237 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err237(diagnostic_kind_name237(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain237 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain237> facility_domains237(
    const Facility237& facility) {
  std::vector<ParamDomain237> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain237 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("service_span_milli_km", facility.service_span_milli_km,
      kMinServiceSpanMilliKm237, kMaxServiceSpanMilliKm237);
  add("site_area_milli_m2", facility.site_area_milli_m2,
      1, kMaxSiteAreaMilliM2237);
  add("enforcement_power_milli_kw", facility.enforcement_power_milli_kw,
      0, kMaxOperatingPowerMilliKw237);
  add("daily_enforcement_demand_milli_units",
      facility.daily_enforcement_demand_milli_units, 0,
      kMaxDailyEnforcementMilliUnits237);
  add("daily_enforcement_capacity_milli_units",
      facility.daily_enforcement_capacity_milli_units, 0,
      kMaxDailyEnforcementMilliUnits237);
  add("resource_inbound_milli_units_day",
      facility.resource_inbound_milli_units_day, 0,
      kMaxCaseCategoryMilliUnitsDay237);
  add("resource_outbound_milli_units_day",
      facility.resource_outbound_milli_units_day, 0, kMaxCaseCategoryMilliUnitsDay237);
  add("resource_losses_milli_units_day",
      facility.resource_losses_milli_units_day, 0,
      kMaxCaseCategoryMilliUnitsDay237);
  add("availability_share_milli_permille",
      facility.availability_share_milli_permille, 0,
      kMaxAvailabilityShareMilliPermille237);
  add("temperature_milli_c", facility.temperature_milli_c,
      kMinTemperatureMilliC237, kMaxTemperatureMilliC237);
  return domains;
}
inline std::vector<ParamDomain237> node_domains237(
    const Node237& node) {
  std::vector<ParamDomain237> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain237 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM237,
      kMaxCoordinateMilliM237);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM237,
      kMaxCoordinateMilliM237);
  add("enforcement_readiness_share_milli_permille",
      node.enforcement_readiness_share_milli_permille,
      kMinEnforcementReadinessShareMilliPermille237,
      kMaxEnforcementReadinessShareMilliPermille237);
  add("scheduling_capacity_milli_units_day", node.scheduling_capacity_milli_units_day,
      0, kMaxNodeLineCapacityMilliUnitsDay237);
  add("net_resource_transfer_milli_units_day", node.net_resource_transfer_milli_units_day,
      -kMaxNetResourceTransferMilliUnitsDay237, kMaxNetResourceTransferMilliUnitsDay237);
  add("assigned_officers_milli_units", node.assigned_officers_milli_units,
      0, kMaxOccupiedOfficerMilliUnits237);
  add("officer_capacity_milli_units",
      node.officer_capacity_milli_units, 0,
      kMaxOccupiedOfficerMilliUnits237);
  add("case_stage_milli", node.case_stage_milli, 0,
      kMaxHandlingStageMilli237);
  add("scheduling_need_milli_units_day",
      node.scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay237);
  add("officer_need_milli_units_day",
      node.officer_need_milli_units_day, 0,
      kMaxOfficerNeedMilliUnitsDay237);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC237, kMaxTemperatureMilliC237);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC237, kMaxTemperatureMilliC237);
  return domains;
}
inline std::vector<ParamDomain237> link_domains237(
    const Link237& link) {
  std::vector<ParamDomain237> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain237 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm237);
  add("leg_count_milli", link.leg_count_milli,
      kMinLegCountMilli237, kMaxLegCountMilli237);
  add("officer_capacity_milli_persons", link.officer_capacity_milli_persons, kMinOfficerCapacityMilliPersons237,
      kMaxOfficerCapacityMilliPersons237);
  add("service_radius_milli_km", link.service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm237);
  add("scheduling_loss_share_milli_permille",
      link.scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille237);
  add("scheduling_transfer_milli_units_day", link.scheduling_transfer_milli_units_day, 0,
      kMaxLinkTransferMilliUnitsDay237);
  add("scheduling_capacity_milli_units_day",
      link.scheduling_capacity_milli_units_day, 0,
      kMaxLinkTransferMilliUnitsDay237);
  add("scheduling_loss_milli_units_day", link.scheduling_loss_milli_units_day, 0,
      kMaxSchedulingLossMilliUnitsDay237);
  return domains;
}
// First facility_kind rule the facility breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string facility_kind_conflict237(
    const Facility237& facility, std::string* field) {
  const FacilityKindRange237 range =
      facility_kind_range237(facility.kind);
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
  conflict = check("enforcement_power_milli_kw",
                   facility.enforcement_power_milli_kw, range.enforcement_power_lo,
                   range.enforcement_power_hi);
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
inline std::string link_conflict237(
    const Facility237& facility, const Link237& link,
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
  if (link.kind == LinkKind237::PatrolRoute &&
      facility.kind != FacilityKind237::UrbanEnforcementSquadron &&
      facility.kind != FacilityKind237::CityAppearanceOffice &&
      facility.kind != FacilityKind237::StreetOrderCenter &&
      facility.kind != FacilityKind237::UrbanCommandCenter)
    return conflict(
        "kind",
        std::string("kind=patrol_route:facility_kind=") +
            facility_kind_name237(facility.kind) +
            ":expected=urban_enforcement_squadron_or_city_appearance_office_or_"
            "street_order_center_or_urban_command_center");
  if (link.channel_class == ChannelClass237::RemovalTruckDispatch &&
      facility.kind != FacilityKind237::SanitationInspectionStation &&
      facility.kind != FacilityKind237::CityAppearanceOffice &&
      facility.kind != FacilityKind237::StreetOrderCenter)
    return conflict(
        "channel_class",
        std::string("channel_class=removal_truck_dispatch:facility_kind=") +
            facility_kind_name237(facility.kind) +
            ":expected=sanitation_inspection_station_or_city_appearance_office_or_"
            "street_order_center");
  if (facility.kind == FacilityKind237::SanitationInspectionStation &&
      link.channel_class != ChannelClass237::RemovalTruckDispatch)
    return conflict(
        "channel_class",
        std::string("channel_class=") +
            channel_class_name237(link.channel_class) +
            ":facility_kind=sanitation_inspection_station:expected=removal_truck_dispatch");
  if (facility.kind == FacilityKind237::IllegalConstructionCenter &&
      link.service_radius_milli_km >
          kMaxIllegalConstructionCenterServiceRadiusMilliDm237)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=illegal_construction_center:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxIllegalConstructionCenterServiceRadiusMilliDm237));
  if (facility.kind == FacilityKind237::MarketOrderStation &&
      link.service_radius_milli_km >
          kMaxMarketOrderStationServiceRadiusMilliDm237)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=market_order_station:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxMarketOrderStationServiceRadiusMilliDm237));
  if (facility.kind == FacilityKind237::SanitationInspectionStation &&
      link.scheduling_loss_share_milli_permille >
          kMaxSanitationInspectionStationSchedulingLossShareMilliPermille237)
    return conflict(
        "scheduling_loss_share_milli_permille",
        "facility_kind=sanitation_inspection_station:scheduling_loss_share_milli_permille=" +
            std::to_string(link.scheduling_loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxSanitationInspectionStationSchedulingLossShareMilliPermille237));
  if (link.service_radius_milli_km >= 0 &&
      link.service_radius_milli_km <
          facility.service_span_milli_km &&
      facility.service_span_milli_km >=
          kMinServiceSpanMilliKm237 &&
      facility.service_span_milli_km <=
          kMaxServiceSpanMilliKm237)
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
  const Node237* from = facility.find_node(link.from_node);
  const Node237* to = facility.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind237::UrbanStationRoad &&
        from->kind != NodeKind237::CaseReviewBench &&
        to->kind != NodeKind237::CaseReviewBench)
      return conflict(
          "kind",
          "kind=urban_station_road:from_kind=" +
              std::string(node_kind_name237(from->kind)) +
              ":to_kind=" + node_kind_name237(to->kind) +
              ":expected=case_review_bench_node_at_an_end");
    if (link.kind == LinkKind237::BackupPatrolRoute &&
        from->kind != NodeKind237::SeizedGoodsYard &&
        from->kind != NodeKind237::ImpoundedGoodsLane &&
        to->kind != NodeKind237::SeizedGoodsYard &&
        to->kind != NodeKind237::ImpoundedGoodsLane)
      return conflict(
          "kind",
          "kind=backup_patrol_route:from_kind=" +
              std::string(node_kind_name237(from->kind)) +
              ":to_kind=" + node_kind_name237(to->kind) +
              ":expected=seized_goods_yard_or_impounded_goods_lane_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored scheduling_loss disagrees with scheduling transfer times
// scheduling-loss share; empty when it agrees within ten
// percent plus 1000 milli units/day.
inline std::string scheduling_loss_conflict237(
    const Link237& link, std::string* field) {
  const std::int64_t expected =
      expected_scheduling_loss237(link);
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
inline std::string link_signature237(
    const Link237& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name237(link.kind) + "|" +
         channel_class_name237(link.channel_class) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.leg_count_milli) + "|" +
         std::to_string(link.officer_capacity_milli_persons) + "|" +
         std::to_string(link.service_radius_milli_km) + "|" +
         std::to_string(link.scheduling_loss_share_milli_permille) + "|" +
         std::to_string(link.scheduling_transfer_milli_units_day) + "|" +
         std::to_string(link.scheduling_capacity_milli_units_day) + "|" +
         std::to_string(link.scheduling_loss_milli_units_day);
}
}  // namespace detail

inline std::vector<Diagnostic237> diagnostics237(
    const State237& state) {
  std::vector<Diagnostic237> out;
  if (state.facilities.size() > state.capacity) {
    out.push_back(detail::make_diagnostic237(
        DiagnosticKind237::CapacityExceeded, "facilities",
        "facilities", "capacity", state.facilities.size(), 0,
        "facilities=" + std::to_string(state.facilities.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility237& facility = state.facilities[i];
    if (!seen_facilities.insert(facility.id).second) {
      out.push_back(detail::make_diagnostic237(
          DiagnosticKind237::DuplicateFacilityId, "facility",
          facility.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank237(facility.name)) {
      out.push_back(detail::make_diagnostic237(
          DiagnosticKind237::EmptyFacilityName, "facility",
          facility.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain237& domain :
         detail::facility_domains237(facility)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic237(
          DiagnosticKind237::ParameterOutOfRange, "facility",
          facility.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::facility_kind_conflict237(facility, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic237(
          DiagnosticKind237::FacilityKindConflict, "facility",
          facility.id, conflict_field, i, 0,
          std::string("facility_kind=") +
              facility_kind_name237(facility.kind) + ":" +
              conflict));
    }
    if (resource_residual237(facility) != 0) {
      out.push_back(detail::make_diagnostic237(
          DiagnosticKind237::ResourceImbalance, "facility",
          facility.id, "resource_inbound_milli_units_day", i, 0,
          "resource_inbound_milli_units_day=" +
              std::to_string(facility.resource_inbound_milli_units_day) +
              ":resource_outbound_milli_units_day=" +
              std::to_string(facility.resource_outbound_milli_units_day) +
              ":resource_losses_milli_units_day=" +
              std::to_string(
                  facility.resource_losses_milli_units_day) +
              ":residual=" +
              std::to_string(resource_residual237(facility)) +
              ":expected=resource_inbound_equals_outbound_plus_losses"));
    }
    if (facility.daily_enforcement_demand_milli_units >
        facility.daily_enforcement_capacity_milli_units) {
      out.push_back(detail::make_diagnostic237(
          DiagnosticKind237::CapacityExceeded, "facility",
          facility.id, "daily_enforcement_capacity_milli_units", i, 0,
          "daily_enforcement_demand_milli_units=" +
              std::to_string(
                  facility.daily_enforcement_demand_milli_units) +
              ":daily_enforcement_capacity_milli_units=" +
              std::to_string(
                  facility.daily_enforcement_capacity_milli_units)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node237& node : facility.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node237& node = facility.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::DuplicateNodeId, "node",
            facility.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain237& domain :
           detail::node_domains237(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::ParameterOutOfRange, "node",
            facility.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree237(facility, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::IsolatedNode, "node", facility.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name237(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind237::InspectionGate &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=inspection_gate:degree=" +
                std::to_string(degree) +
                ":expected=inspection_gate_degree_one"));
      } else if (node.kind == NodeKind237::EnforcementOffice &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=enforcement_office:degree=" +
                std::to_string(degree) +
                ":expected=scheduling_degree_at_least_two"));
      }
      // Net resource transfer sign must agree with the node kind:
      // service_kiosk >= 0, permit_bank <= 0, passive
      // exactly 0, case_bank either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind237::ServiceKiosk &&
          node.kind != NodeKind237::PermitBank &&
          node.kind != NodeKind237::CaseBank;
      if ((node.kind == NodeKind237::ServiceKiosk &&
           node.net_resource_transfer_milli_units_day < 0) ||
          (node.kind == NodeKind237::PermitBank &&
           node.net_resource_transfer_milli_units_day > 0) ||
          (passive && node.net_resource_transfer_milli_units_day != 0)) {
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::TopologyConflict, "node",
            facility.id, node.id + ":net_resource_transfer_milli_units_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name237(node.kind) +
                ":net_resource_transfer_milli_units_day=" +
                std::to_string(node.net_resource_transfer_milli_units_day) +
                ":expected=net_transfer_sign_matches_kind"));
      }
      if (node.net_resource_transfer_milli_units_day >
              node.scheduling_capacity_milli_units_day ||
          node.net_resource_transfer_milli_units_day <
              -node.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::CapacityExceeded, "node",
            facility.id, node.id + ":scheduling_capacity_milli_units_day",
            i, s,
            "node=" + node.id + ":net_resource_transfer_milli_units_day=" +
                std::to_string(node.net_resource_transfer_milli_units_day) +
                ":scheduling_capacity_milli_units_day=" +
                std::to_string(node.scheduling_capacity_milli_units_day)));
      }
      if (node.kind != NodeKind237::CaseBank &&
          (node.assigned_officers_milli_units != 0 ||
           node.officer_capacity_milli_units != 0)) {
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::TopologyConflict, "node",
            facility.id, node.id + ":assigned_officers_milli_units",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name237(node.kind) +
                ":assigned_officers_milli_units=" +
                std::to_string(node.assigned_officers_milli_units) +
                ":officer_capacity_milli_units=" +
                std::to_string(
                    node.officer_capacity_milli_units) +
                ":expected=case_bank_node_only"));
      }
      if (node.kind == NodeKind237::CaseBank &&
          node.net_resource_transfer_milli_units_day != 0 &&
          node.officer_capacity_milli_units == 0) {
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::TopologyConflict, "node",
            facility.id, node.id + ":officer_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":kind=case_bank:net_resource_transfer_milli_units_day=" +
                std::to_string(node.net_resource_transfer_milli_units_day) +
                ":officer_capacity_milli_units=0"
                ":expected=officer_capacity_for_net_transfer"));
      }
      if (node.assigned_officers_milli_units >
          node.officer_capacity_milli_units) {
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::CapacityExceeded, "node",
            facility.id, node.id + ":officer_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":assigned_officers_milli_units=" +
                std::to_string(node.assigned_officers_milli_units) +
                ":officer_capacity_milli_units=" +
                std::to_string(
                    node.officer_capacity_milli_units)));
      }
      // CaseCategory definition agreement, backlog,
      // officer_saturation and temperature window. Only
      // case_bank / permit_bank author a case category.
      const bool authoring =
          node.kind == NodeKind237::CaseBank ||
          node.kind == NodeKind237::PermitBank;
      if ((authoring && node.case_category == CaseCategory237::Empty) ||
          (!authoring && node.case_category != CaseCategory237::Empty) ||
          (authoring &&
           (node.case_stage_milli < 1000 ||
            node.scheduling_need_milli_units_day <= 0 ||
            node.officer_need_milli_units_day <= 0)) ||
          (!authoring &&
           (node.case_stage_milli != 0 ||
            node.scheduling_need_milli_units_day != 0 ||
            node.officer_need_milli_units_day != 0))) {
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::TopologyConflict, "node",
            facility.id, node.id + ":case_category", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name237(node.kind) +
                ":case_category=" + case_category_name237(node.case_category) +
                ":case_stage_milli=" +
                std::to_string(node.case_stage_milli) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":officer_need_milli_units_day=" +
                std::to_string(
                    node.officer_need_milli_units_day) +
                ":expected=case_category_definition_matches_kind"));
      }
      if (authoring && node.case_category != CaseCategory237::Empty &&
          node.scheduling_need_milli_units_day > 0 &&
          node.enforcement_readiness_share_milli_permille <
              node.scheduling_need_milli_units_day *
                  kBacklogPerSchedulingNeed237) {
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::BacklogRisk, "node", facility.id,
            node.id + ":enforcement_readiness_share_milli_permille", i, s,
            "node=" + node.id +
                ":case_category=" + case_category_name237(node.case_category) +
                ":enforcement_readiness_share_milli_permille=" +
                std::to_string(
                    node.enforcement_readiness_share_milli_permille) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":expected=enforcement_readiness_share_at_least_twenty_per_"
                "scheduling_need"));
      }
      // OfficerSaturation: assigned officers above 900 permille
      // of officer capacity; illegal_construction_case case_category and
      // sanitation_inspection_station facilities are exempt.
      if (node.kind == NodeKind237::CaseBank &&
          node.case_category != CaseCategory237::Empty &&
          node.case_category != CaseCategory237::IllegalConstructionCase &&
          facility.kind != FacilityKind237::SanitationInspectionStation &&
          node.officer_capacity_milli_units > 0 &&
          node.assigned_officers_milli_units * 1000 >
              kOfficerSaturationOccupancyPermille237 *
                  node.officer_capacity_milli_units) {
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::OfficerSaturationRisk, "node", facility.id,
            node.id + ":assigned_officers_milli_units", i, s,
            "node=" + node.id +
                ":case_category=" + case_category_name237(node.case_category) +
                ":assigned_officers_milli_units=" +
                std::to_string(node.assigned_officers_milli_units) +
                ":officer_capacity_milli_units=" +
                std::to_string(
                    node.officer_capacity_milli_units) +
                ":expected=stored_at_most_900_permille_of_"
                "officer_capacity_or_illegal_construction_case_or_"
                "sanitation_inspection_station_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (authoring && node.case_category != CaseCategory237::Empty &&
           (facility.temperature_milli_c <
                node.temp_min_milli_c ||
            facility.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::TemperatureConflict, "node",
            facility.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":case_category=" + case_category_name237(node.case_category) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":facility_temperature_milli_c=" +
                std::to_string(facility.temperature_milli_c) +
                ":expected=ambient_inside_case_category_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link237& link = facility.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::DuplicateLink, "link",
            facility.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature237(link))
               .second) {
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::DuplicateLink, "link",
            facility.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain237& domain :
           detail::link_domains237(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::ParameterOutOfRange, "link",
            facility.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict237(facility, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::TopologyConflict, "link",
            facility.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::scheduling_loss_conflict237(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::SchedulingLossConflict, "link",
            facility.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.scheduling_transfer_milli_units_day >
          link.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::CapacityExceeded, "link",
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
        out.push_back(detail::make_diagnostic237(
            DiagnosticKind237::DanglingNode, "link",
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
    const std::size_t components = component_count237(facility);
    if (components > 1) {
      out.push_back(detail::make_diagnostic237(
          DiagnosticKind237::DisconnectedComponent, "facility",
          facility.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (facility.nodes.size() > state.max_nodes_per_facility) {
      out.push_back(detail::make_diagnostic237(
          DiagnosticKind237::CapacityExceeded, "facility",
          facility.id, "nodes", i, facility.nodes.size(),
          "nodes=" + std::to_string(facility.nodes.size()) +
              ":max_nodes_per_facility=" +
              std::to_string(state.max_nodes_per_facility)));
    }
    if (facility.links.size() >
        state.max_links_per_facility) {
      out.push_back(detail::make_diagnostic237(
          DiagnosticKind237::CapacityExceeded, "facility",
          facility.id, "links", i, facility.links.size(),
          "links=" +
              std::to_string(facility.links.size()) +
              ":max_links_per_facility=" +
              std::to_string(state.max_links_per_facility)));
    }
    const std::int64_t total = total_length237(facility);
    if (total > state.max_total_length_per_facility) {
      out.push_back(detail::make_diagnostic237(
          DiagnosticKind237::CapacityExceeded, "facility",
          facility.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_facility=" +
              std::to_string(state.max_total_length_per_facility)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count237(const State237& state) {
  return diagnostics237(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, facility_kind conflict, enforcement_office imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason237(
    const State237& state, const std::string& facility_id) {
  std::size_t rows = 0;
  for (const Facility237& row : state.facilities)
    if (row.id == facility_id) ++rows;
  if (rows > 1) return "DuplicateFacilityId";
  for (const Diagnostic237& diagnostic :
       diagnostics237(state)) {
    if (diagnostic.subject != facility_id) continue;
    if (diagnostic.kind == DiagnosticKind237::EmptyFacilityName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind237::DuplicateFacilityId)
      continue;
    return diagnostic_kind_name237(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct FacilityEvaluation237 {
  std::string facility_id;
  bool known = false;
  bool withheld = true;
  FacilityKind237 kind = FacilityKind237::UrbanEnforcementSquadron;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t scheduling_count = 0;
  std::size_t service_kiosk_count = 0;
  std::size_t permit_bank_count = 0;
  std::size_t case_bank_count = 0;
  std::int64_t total_net_resource_transfer_milli_units_day = 0;
  std::int64_t total_assigned_officers_milli_units = 0;
  std::int64_t total_officer_capacity_milli_units = 0;
  std::int64_t officer_fill_permille = 0;
  std::int64_t mean_case_stage_milli = 0;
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

inline FacilityEvaluation237 evaluate_facility237(
    const State237& state, const std::string& facility_id) {
  FacilityEvaluation237 evaluation;
  evaluation.facility_id = facility_id;
  const Facility237* facility = state.find_facility(facility_id);
  if (facility == nullptr) {
    evaluation.status = detail::err237(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=UnknownFacility");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = facility->kind;
  evaluation.node_count = distinct_nodes237(*facility).size();
  evaluation.link_count =
      distinct_links237(*facility).size();
  evaluation.component_count = component_count237(*facility);
  evaluation.scheduling_count =
      node_kind_count237(*facility, NodeKind237::EnforcementOffice);
  evaluation.service_kiosk_count =
      node_kind_count237(*facility, NodeKind237::ServiceKiosk);
  evaluation.permit_bank_count =
      node_kind_count237(*facility, NodeKind237::PermitBank);
  evaluation.case_bank_count =
      node_kind_count237(*facility, NodeKind237::CaseBank);
  for (const Node237* node : distinct_nodes237(*facility)) {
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
  evaluation.mean_case_stage_milli =
      mean_case_stage237(*facility);
  evaluation.total_scheduling_need_milli_units_day =
      total_scheduling_need237(*facility);
  evaluation.mean_officer_need_milli_units_day =
      mean_officer_need237(*facility);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count237(*facility);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count237(*facility);
  evaluation.distinct_channel_class_count =
      distinct_channel_class_count237(*facility);
  evaluation.total_length_milli_km = total_length237(*facility);
  evaluation.total_link_scheduling_transfer_milli_units_day =
      total_link_scheduling_transfer237(*facility);
  evaluation.total_link_scheduling_capacity_milli_units_day =
      total_link_scheduling_capacity237(*facility);
  evaluation.mean_service_radius_milli_km =
      mean_service_radius237(*facility);
  evaluation.mean_leg_count_milli =
      mean_leg_count237(*facility);
  evaluation.resource_residual_milli_units_day =
      resource_residual237(*facility);
  evaluation.demand_ratio_permille =
      demand_ratio_permille237(*facility);
  evaluation.connectivity_permille =
      connectivity_permille237(*facility);
  evaluation.health_permille = health_permille237(*facility);
  const std::string reason =
      detail::withheld_reason237(state, facility_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err237(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct FacilityRow237 {
  std::string facility_id;
  std::string name;
  std::string kind;
  std::int64_t site_area_milli_m2 = 0;
  std::int64_t enforcement_power_milli_kw = 0;
  std::int64_t daily_enforcement_demand_milli_units = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t permit_bank_count = 0;
  std::int64_t mean_case_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<FacilityRow237> facility_rows237(
    const State237& state) {
  const std::vector<Diagnostic237> diagnostics =
      diagnostics237(state);
  std::vector<FacilityRow237> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility237& facility = state.facilities[i];
    FacilityRow237 row;
    row.facility_id = facility.id;
    row.name = facility.name;
    row.kind = facility_kind_name237(facility.kind);
    row.site_area_milli_m2 = facility.site_area_milli_m2;
    row.enforcement_power_milli_kw = facility.enforcement_power_milli_kw;
    row.daily_enforcement_demand_milli_units =
        facility.daily_enforcement_demand_milli_units;
    row.node_count = distinct_nodes237(facility).size();
    row.link_count = distinct_links237(facility).size();
    row.permit_bank_count =
        node_kind_count237(facility, NodeKind237::PermitBank);
    row.mean_case_stage_milli =
        mean_case_stage237(facility);
    row.connectivity_permille =
        connectivity_permille237(facility);
    row.demand_ratio_permille =
        demand_ratio_permille237(facility);
    row.status = "ok";
    for (const Diagnostic237& diagnostic : diagnostics) {
      if (diagnostic.subject == facility.id &&
          diagnostic.index == i &&
          diagnostic.entity != "facilities") {
        row.status = diagnostic_kind_name237(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(facility.id).second && row.status == "ok")
      row.status = "DuplicateFacilityId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow237 {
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

inline std::vector<LinkRow237> link_rows237(
    const State237& state) {
  const std::vector<Diagnostic237> diagnostics =
      diagnostics237(state);
  std::vector<LinkRow237> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility237& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link237& link = facility.links[s];
      LinkRow237 row;
      row.facility_id = facility.id;
      row.link_id = link.id;
      row.kind = link_kind_name237(link.kind);
      row.channel_class = channel_class_name237(link.channel_class);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.service_radius_milli_km = link.service_radius_milli_km;
      row.scheduling_transfer_milli_units_day = link.scheduling_transfer_milli_units_day;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic237& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name237(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow237 {
  std::string facility_id;
  std::string node_id;
  std::string kind;
  std::string case_category;
  std::int64_t case_stage_milli = 0;
  std::int64_t enforcement_readiness_share_milli_permille = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t officer_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow237> node_rows237(
    const State237& state) {
  const std::vector<Diagnostic237> diagnostics =
      diagnostics237(state);
  std::vector<NodeRow237> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility237& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node237& node = facility.nodes[s];
      NodeRow237 row;
      row.facility_id = facility.id;
      row.node_id = node.id;
      row.kind = node_kind_name237(node.kind);
      row.case_category = case_category_name237(node.case_category);
      row.case_stage_milli = node.case_stage_milli;
      row.enforcement_readiness_share_milli_permille =
          node.enforcement_readiness_share_milli_permille;
      row.scheduling_need_milli_units_day =
          node.scheduling_need_milli_units_day;
      row.officer_need_milli_units_day =
          node.officer_need_milli_units_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic237& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name237(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary237 {
  std::size_t facility_count = 0;
  std::size_t distinct_facility_count = 0;
  std::size_t node_count = 0;     // distinct facilities/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct facilities (a
  // withheld facility still contributes its authored
  // numbers here, as in road167; the per-facility
  // evaluation is what withholds).
  std::int64_t total_daily_enforcement_demand_milli_units = 0;
  std::int64_t mean_daily_enforcement_demand_milli_units = 0;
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
  std::size_t permit_bank_count = 0;
  std::size_t case_bank_count = 0;
  std::int64_t mean_case_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::size_t withheld_facility_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t facility_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary237 summary237(const State237& state) {
  Summary237 summary;
  summary.facility_count = state.facilities.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t case_stage_sum = 0;
  std::set<std::string> seen;
  for (const Facility237& facility : state.facilities) {
    if (!seen.insert(facility.id).second) continue;
    ++summary.distinct_facility_count;
    summary.node_count += distinct_nodes237(facility).size();
    summary.link_count +=
        distinct_links237(facility).size();
    summary.total_daily_enforcement_demand_milli_units +=
        facility.daily_enforcement_demand_milli_units;
    summary.total_site_area_milli_m2 +=
        facility.site_area_milli_m2;
    summary.total_length_milli_km += total_length237(facility);
    summary.total_resource_outbound_milli_units_day +=
        facility.resource_outbound_milli_units_day;
    summary.total_resource_inbound_milli_units_day +=
        facility.resource_inbound_milli_units_day;
    summary.total_resource_losses_milli_units_day +=
        facility.resource_losses_milli_units_day;
    for (const Node237* node : distinct_nodes237(facility)) {
      summary.total_assigned_officers_milli_units +=
          node->assigned_officers_milli_units;
      summary.total_officer_capacity_milli_units +=
          node->officer_capacity_milli_units;
    }
    temperature_sum += facility.temperature_milli_c;
    connectivity_sum += connectivity_permille237(facility);
    summary.permit_bank_count +=
        node_kind_count237(facility, NodeKind237::PermitBank);
    summary.case_bank_count +=
        node_kind_count237(facility, NodeKind237::CaseBank);
    summary.total_scheduling_need_milli_units_day +=
        total_scheduling_need237(facility);
    for (const Node237* node : distinct_nodes237(facility))
      if (node->kind == NodeKind237::CaseBank ||
          node->kind == NodeKind237::PermitBank)
        case_stage_sum += node->case_stage_milli;
    if (evaluate_facility237(state, facility.id).withheld)
      ++summary.withheld_facility_count;
  }
  if (summary.distinct_facility_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_facility_count);
    summary.mean_daily_enforcement_demand_milli_units =
        summary.total_daily_enforcement_demand_milli_units / distinct;
    summary.mean_site_area_milli_m2 =
        summary.total_site_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.case_bank_count +
          summary.permit_bank_count >
      0)
    summary.mean_case_stage_milli =
        case_stage_sum /
        static_cast<std::int64_t>(summary.case_bank_count +
                                  summary.permit_bank_count);
  const std::vector<Diagnostic237> diagnostics =
      diagnostics237(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic237& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind237::CapacityExceeded)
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
// on its first enforcement link (ParameterOutOfRange);
// categoryless_city_appearance_office authors an availability
// share under the city_appearance_office window
// (FacilityKindConflict); imbalanced_urban_enforcement_squadron
// authors resource inbound above resource outbound
// plus resource losses (ResourceImbalance);
// dangling_urban_enforcement_squadron authors a enforcement link
// into a node that does not
// exist (DanglingNode); disconnected_urban_enforcement_squadron
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_urban_enforcement_detachment row stands last
// (DuplicateFacilityId). north_urban_enforcement_detachment,
// district_urban_enforcement_squadron, remote_city_appearance_office,
// ridge_street_order_center and sanitation_inspection_station_site are clean.
// Known total daily enforcement demand 380000000
// milli units, mean daily enforcement demand 38000000,
// total site area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct facilities; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the availability share
// into the city_appearance_office window, rebalances
// resource outbound to resource inbound minus resource losses
// losses, repoints the dangling rectification_route at
// the service_kiosk node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten facilities, 60 nodes, 51 links,
// total length 219001 milli km, total
// resource outbound 390000000 milli units per day,
// mean connectivity 856 permille.
inline State237 make_demo_state237() {
  State237 state;
  state.capacity = 64;
  state.max_nodes_per_facility = 128;
  state.max_links_per_facility = 256;
  state.max_total_length_per_facility = 100000000;

  // Standard six-node / five-link facility:
  // service_kiosk, impounded_goods_lane, case_review_bench,
  // permit_bank, case_bank (unlicensed_vending_case case_category,
  // established case stage),
  // case_bank and inspection_gate nodes; enforcement_dispatch_route,
  // urban_station_road, patrol_route (enforcement_dispatch_route outside
  // patrol_route facility kinds), connector and
  // enforcement links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, FacilityKind237 kind,
                           std::int64_t service_span,
                           std::int64_t area,
                           std::int64_t enforcement_power,
                           std::int64_t demand,
                           std::int64_t capacity,
                           std::int64_t inbound,
                           std::int64_t resource_outbound,
                           std::int64_t resource_losses,
                           std::int64_t availability_window,
                           std::int64_t temperature) {
    Facility237 facility = make_facility237(
        id, id, kind, service_span, area, enforcement_power, demand,
        capacity, inbound, resource_outbound, resource_losses, availability_window,
        temperature);
    const bool patrol_route_ok =
        kind == FacilityKind237::UrbanEnforcementSquadron ||
        kind == FacilityKind237::CityAppearanceOffice ||
        kind == FacilityKind237::StreetOrderCenter ||
        kind == FacilityKind237::UrbanCommandCenter;
    const bool sanitation_inspection_station = kind == FacilityKind237::SanitationInspectionStation;
    const std::int64_t share = sanitation_inspection_station ? 10000 : 20000;
    const std::int64_t scheduling_loss = 1000000 * share / 1000000;
    const ChannelClass237 main_channel_class =
        sanitation_inspection_station ? ChannelClass237::RemovalTruckDispatch
             : (kind == FacilityKind237::UrbanEnforcementDetachment
                    ? ChannelClass237::EvidenceContainer
                    : ChannelClass237::PatrolVehicle);
    const ChannelClass237 connector_channel_class =
        sanitation_inspection_station ? ChannelClass237::RemovalTruckDispatch : ChannelClass237::EvidenceContainer;
    facility.nodes.push_back(make_node237(
        "service_kiosk_node", "ServiceKiosk", NodeKind237::ServiceKiosk,
        -12000000, 0, service_span, 5000000, 4000000));
    facility.nodes.push_back(make_node237(
        "impounded_goods_lane_node", "ImpoundedGoodsLane", NodeKind237::ImpoundedGoodsLane,
        -4000000, 0, service_span, 6000000, 0));
    facility.nodes.push_back(make_node237(
        "case_review_bench_node", "CaseReviewBench",
        NodeKind237::CaseReviewBench, 0, 0, service_span, 4000000, 0));
    facility.nodes.push_back(make_node237(
        "permit_bank", "PermitBank", NodeKind237::PermitBank, 6000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node237(
        "case_bank_node", "CaseBank", NodeKind237::CaseBank,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    facility.nodes.push_back(make_node237(
        "inspection_gate_node", "InspectionGate", NodeKind237::InspectionGate, 10000000,
        0, service_span, 1000000, 0));
    facility.links.push_back(make_link237(
        "inbound_resource", "Inbound resource route", LinkKind237::EnforcementDispatchRoute,
        main_channel_class, "service_kiosk_node", "impounded_goods_lane_node", 12000, 2000,
        70000, service_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link237(
        "urban_station_road", "Access link",
        LinkKind237::UrbanStationRoad,
        sanitation_inspection_station ? ChannelClass237::RemovalTruckDispatch : ChannelClass237::OfficerShuttle,
        "impounded_goods_lane_node", "case_review_bench_node", 2000, 2000, 70000, service_span,
        share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link237(
        "permit_bank_feed", "PermitBank feed",
        patrol_route_ok ? LinkKind237::PatrolRoute : LinkKind237::EnforcementDispatchRoute,
        main_channel_class, "case_review_bench_node", "permit_bank", 5000, 2000,
        70000, service_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link237(
        "case_bank_tie", "CaseBank connector", LinkKind237::CaseConnector,
        connector_channel_class, "impounded_goods_lane_node", "case_bank_node", 3000, 2000,
        70000, service_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link237(
        "inspection_gate_rectification_route", "InspectionGate enforcement link", LinkKind237::RectificationRoute,
        sanitation_inspection_station ? ChannelClass237::RemovalTruckDispatch
             : (kind == FacilityKind237::UrbanEnforcementDetachment
                    ? ChannelClass237::InspectionAccess
                    : ChannelClass237::PatrolVehicle),
        "permit_bank", "inspection_gate_node", 1000, 2000, 70000, service_span,
        share, 1000000, 2000000, scheduling_loss));
    return facility;
  };

  Facility237 north = standard(
      "north_urban_enforcement_detachment", FacilityKind237::UrbanEnforcementDetachment, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Facility237 city = standard(
      "district_urban_enforcement_squadron", FacilityKind237::UrbanEnforcementSquadron, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Facility237 harbor = standard(
      "remote_city_appearance_office", FacilityKind237::CityAppearanceOffice, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Facility237 ridge = standard(
      "ridge_street_order_center", FacilityKind237::StreetOrderCenter, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Facility237 sanitation_inspection_station_site = standard(
      "sanitation_inspection_station_site", FacilityKind237::SanitationInspectionStation, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Facility237 broken = standard(
      "broken_main", FacilityKind237::UrbanEnforcementSquadron, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Facility237 categoryless = standard(
      "categoryless_city_appearance_office", FacilityKind237::CityAppearanceOffice, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Facility237 imbalanced = standard(
      "imbalanced_urban_enforcement_squadron", FacilityKind237::UrbanEnforcementSquadron,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Facility237 dangling = standard(
      "dangling_urban_enforcement_squadron", FacilityKind237::UrbanEnforcementSquadron,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link237(
      "ghost_rectification_route", "Ghost enforcement link", LinkKind237::RectificationRoute,
      ChannelClass237::PatrolVehicle, "impounded_goods_lane_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Facility237 split = standard(
      "disconnected_urban_enforcement_squadron", FacilityKind237::UrbanEnforcementSquadron,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: service_kiosk/impounded_goods_lane/case_review_bench and
  // permit_bank/case_bank/inspection_gate (the
  // dangling facility carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "permit_bank";
  split.links[2].to_node = "case_bank_node";
  split.links[3].from_node = "case_bank_node";
  split.links[3].to_node = "inspection_gate_node";

  state.facilities.push_back(north);
  state.facilities.push_back(city);
  state.facilities.push_back(harbor);
  state.facilities.push_back(ridge);
  state.facilities.push_back(sanitation_inspection_station_site);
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
inline bool safe_byte237(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text237(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte237(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text237(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte237(static_cast<unsigned char>(c)))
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
    if (safe_byte237(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines237(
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
inline std::vector<std::string> split_fields237(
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
inline bool field_value237(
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
inline bool parse_u64_237(const std::string& text,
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
inline bool parse_i64_237(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_237(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag237(const std::string& text, bool* out) {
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
inline std::string malformed237(const std::string& where) {
  return err237("Malformed", where);
}
inline bool facility_kind_from237(const std::string& name,
                             FacilityKind237* out) {
  const FacilityKind237 all[] = {
      FacilityKind237::UrbanEnforcementDetachment,   FacilityKind237::UrbanEnforcementSquadron,
      FacilityKind237::CityAppearanceOffice, FacilityKind237::IllegalConstructionCenter,
      FacilityKind237::StreetOrderCenter,     FacilityKind237::UrbanCommandCenter,
      FacilityKind237::SanitationInspectionStation,    FacilityKind237::MarketOrderStation};
  for (FacilityKind237 value : all)
    if (name == facility_kind_name237(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from237(const std::string& name,
                              NodeKind237* out) {
  const NodeKind237 all[] = {
      NodeKind237::EnforcementOffice,    NodeKind237::InspectionGate,
      NodeKind237::CaseReviewBench,      NodeKind237::SeizedGoodsYard,
      NodeKind237::ImpoundedGoodsLane, NodeKind237::ServiceKiosk,
      NodeKind237::PermitBank,      NodeKind237::CaseBank};
  for (NodeKind237 value : all)
    if (name == node_kind_name237(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from237(const std::string& name,
                                 LinkKind237* out) {
  const LinkKind237 all[] = {
      LinkKind237::EnforcementDispatchRoute, LinkKind237::PatrolRoute,
      LinkKind237::CaseConnector, LinkKind237::UrbanStationRoad,
      LinkKind237::BackupPatrolRoute,   LinkKind237::RectificationRoute};
  for (LinkKind237 value : all)
    if (name == link_kind_name237(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool channel_class_from237(const std::string& name,
                            ChannelClass237* out) {
  const ChannelClass237 all[] = {
      ChannelClass237::PatrolVehicle, ChannelClass237::OfficerShuttle,
      ChannelClass237::EvidenceContainer,  ChannelClass237::InspectionAccess,
      ChannelClass237::RemovalTruckDispatch,    ChannelClass237::EnforcementTelemetry};
  for (ChannelClass237 value : all)
    if (name == channel_class_name237(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool case_category_from237(const std::string& name,
                         CaseCategory237* out) {
  const CaseCategory237 all[] = {
      CaseCategory237::Empty,   CaseCategory237::UnlicensedVendingCase,
      CaseCategory237::IllegalConstructionCase,     CaseCategory237::StreetOccupationCase,
      CaseCategory237::SanitationBreachCase,  CaseCategory237::IllegalSignageCase,
      CaseCategory237::NoiseDisturbanceCase, CaseCategory237::UrbanEnforcementCase};
  for (CaseCategory237 value : all)
    if (name == case_category_name237(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link237(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed237(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_237(link.substr(prefix.size()), &parsed)) {
    *error = malformed237(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed237(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize237(const State237& state) {
  std::string out = "weftforge-urban237 1\n";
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
  for (const Facility237& facility : state.facilities) {
    out += "facility id=" + facility.id;
    out += " name=" + detail::encode_text237(facility.name);
    out += " facility_kind=";
    out += facility_kind_name237(facility.kind);
    out += " service_span_milli_km=" +
           std::to_string(facility.service_span_milli_km);
    out += " site_area_milli_m2=" +
           std::to_string(facility.site_area_milli_m2);
    out += " enforcement_power_milli_kw=" +
           std::to_string(facility.enforcement_power_milli_kw);
    out += " daily_enforcement_demand_milli_units=" +
           std::to_string(facility.daily_enforcement_demand_milli_units);
    out += " daily_enforcement_capacity_milli_units=" +
           std::to_string(
               facility.daily_enforcement_capacity_milli_units);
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
    for (const Node237& node : facility.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text237(node.name);
      out += " kind=";
      out += node_kind_name237(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " enforcement_readiness_share_milli_permille=" +
             std::to_string(node.enforcement_readiness_share_milli_permille);
      out += " scheduling_capacity_milli_units_day=" +
             std::to_string(node.scheduling_capacity_milli_units_day);
      out += " net_resource_transfer_milli_units_day=" +
             std::to_string(node.net_resource_transfer_milli_units_day);
      out += " assigned_officers_milli_units=" +
             std::to_string(node.assigned_officers_milli_units);
      out += " officer_capacity_milli_units=" +
             std::to_string(node.officer_capacity_milli_units);
      out += " case_category=";
      out += case_category_name237(node.case_category);
      out += " case_stage_milli=" +
             std::to_string(node.case_stage_milli);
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
    for (const Link237& link : facility.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text237(link.name);
      out += " kind=";
      out += link_kind_name237(link.kind);
      out += " channel_class=";
      out += channel_class_name237(link.channel_class);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " leg_count_milli=" +
             std::to_string(link.leg_count_milli);
      out += " officer_capacity_milli_persons=" +
             std::to_string(link.officer_capacity_milli_persons);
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
inline std::string deserialize237(const std::string& text,
                                  State237* target) {
  if (target == nullptr)
    return detail::err237("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines237(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-urban237 1")
    return detail::malformed237("header");
  State237 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields237(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value237(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value237(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value237(fields, 3,
                                "max_nodes_per_facility",
                                &max_nodes) ||
        !detail::field_value237(fields, 4,
                                "max_links_per_facility",
                                &max_links) ||
        !detail::field_value237(
            fields, 5, "max_total_length_per_facility",
            &max_length))
      return detail::malformed237("settings");
    bool authored_only = false;
    if (!detail::parse_flag237(authored, &authored_only))
      return detail::malformed237("settings_authored_only");
    if (!authored_only)
      return detail::err237("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_237(capacity, &parsed) ||
        parsed > kMaxFacilitys237)
      return detail::malformed237("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_237(max_nodes, &parsed) ||
        parsed > kMaxNodesPerFacility237)
      return detail::malformed237("settings_max_nodes");
    candidate.max_nodes_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_237(max_links, &parsed) ||
        parsed > kMaxLinksPerFacility237)
      return detail::malformed237("settings_max_links");
    candidate.max_links_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_237(
            max_length, &candidate.max_total_length_per_facility))
      return detail::malformed237("settings_max_length");
  }
  std::size_t facility_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link237(next(), "facilities",
                                     kMaxFacilitys237,
                                     &facility_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < facility_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields237(next());
    if (fields.size() != 16 || fields[0] != "facility")
      return detail::malformed237("facility_shape");
    Facility237 facility;
    std::string value;
    if (!detail::field_value237(fields, 1, "id", &facility.id))
      return detail::malformed237("facility_id_field");
    if (!detail::field_value237(fields, 2, "name", &value) ||
        !detail::decode_text237(value, &facility.name))
      return detail::malformed237("facility_name_escape");
    if (!detail::field_value237(fields, 3, "facility_kind",
                                &value) ||
        !detail::facility_kind_from237(value, &facility.kind))
      return detail::malformed237("facility_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value237(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_237(value, out);
    };
    if (!number(4, "service_span_milli_km",
                &facility.service_span_milli_km))
      return detail::malformed237("facility_service_span");
    if (!number(5, "site_area_milli_m2",
                &facility.site_area_milli_m2))
      return detail::malformed237("facility_site_area");
    if (!number(6, "enforcement_power_milli_kw",
                &facility.enforcement_power_milli_kw))
      return detail::malformed237("facility_annual_enforcement_power");
    if (!number(7, "daily_enforcement_demand_milli_units",
                &facility.daily_enforcement_demand_milli_units))
      return detail::malformed237("facility_daily_enforcement_demand");
    if (!number(8, "daily_enforcement_capacity_milli_units",
                &facility.daily_enforcement_capacity_milli_units))
      return detail::malformed237("facility_daily_enforcement_capacity");
    if (!number(9, "resource_inbound_milli_units_day",
                &facility.resource_inbound_milli_units_day))
      return detail::malformed237("facility_resource_inbound");
    if (!number(10, "resource_outbound_milli_units_day",
                &facility.resource_outbound_milli_units_day))
      return detail::malformed237("facility_resource_outbound");
    if (!number(11, "resource_losses_milli_units_day",
                &facility.resource_losses_milli_units_day))
      return detail::malformed237("facility_resource_losses");
    if (!number(12, "availability_share_milli_permille",
                &facility.availability_share_milli_permille))
      return detail::malformed237("facility_availability_share");
    if (!number(13, "temperature_milli_c",
                &facility.temperature_milli_c))
      return detail::malformed237("facility_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value237(fields, 14, "nodes", &value) ||
        !detail::parse_u64_237(value, &node_count) ||
        node_count > kMaxNodesPerFacility237)
      return detail::malformed237("facility_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value237(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_237(value, &link_count) ||
        link_count > kMaxLinksPerFacility237)
      return detail::malformed237("facility_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields237(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed237("node_shape");
      Node237 node;
      if (!detail::field_value237(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed237("node_id_field");
      if (!detail::field_value237(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text237(value, &node.name))
        return detail::malformed237("node_name_escape");
      if (!detail::field_value237(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from237(value, &node.kind))
        return detail::malformed237("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value237(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_237(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed237("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed237("node_y");
      if (!node_number(6, "enforcement_readiness_share_milli_permille",
                       &node.enforcement_readiness_share_milli_permille))
        return detail::malformed237("node_enforcement_readiness_share");
      if (!node_number(7, "scheduling_capacity_milli_units_day",
                       &node.scheduling_capacity_milli_units_day))
        return detail::malformed237("node_scheduling_capacity");
      if (!node_number(8, "net_resource_transfer_milli_units_day",
                       &node.net_resource_transfer_milli_units_day))
        return detail::malformed237("node_net_transfer");
      if (!node_number(9, "assigned_officers_milli_units",
                       &node.assigned_officers_milli_units))
        return detail::malformed237("node_assigned_officers");
      if (!node_number(10, "officer_capacity_milli_units",
                       &node.officer_capacity_milli_units))
        return detail::malformed237("node_officer_capacity");
      if (!detail::field_value237(node_fields, 11, "case_category",
                                  &value) ||
          !detail::case_category_from237(value, &node.case_category))
        return detail::malformed237("node_case_category");
      if (!node_number(12, "case_stage_milli",
                       &node.case_stage_milli))
        return detail::malformed237("node_case_stage");
      if (!node_number(13, "scheduling_need_milli_units_day",
                       &node.scheduling_need_milli_units_day))
        return detail::malformed237("node_scheduling_need");
      if (!node_number(14, "officer_need_milli_units_day",
                       &node.officer_need_milli_units_day))
        return detail::malformed237("node_officer_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed237("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed237("node_temp_max");
      facility.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields237(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed237("link_shape");
      Link237 link;
      if (!detail::field_value237(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed237("link_id_field");
      if (!detail::field_value237(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text237(value, &link.name))
        return detail::malformed237("link_name_escape");
      if (!detail::field_value237(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from237(value, &link.kind))
        return detail::malformed237("link_kind");
      if (!detail::field_value237(link_fields, 4, "channel_class",
                                  &value) ||
          !detail::channel_class_from237(value, &link.channel_class))
        return detail::malformed237("link_channel_class");
      if (!detail::field_value237(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed237("link_from_node_field");
      if (!detail::field_value237(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed237("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value237(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_237(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed237("link_length");
      if (!link_number(8, "leg_count_milli",
                          &link.leg_count_milli))
        return detail::malformed237("link_leg_count");
      if (!link_number(9, "officer_capacity_milli_persons",
                          &link.officer_capacity_milli_persons))
        return detail::malformed237("link_section");
      if (!link_number(10, "service_radius_milli_km",
                          &link.service_radius_milli_km))
        return detail::malformed237("link_pressure_rating");
      if (!link_number(11, "scheduling_loss_share_milli_permille",
                          &link.scheduling_loss_share_milli_permille))
        return detail::malformed237("link_scheduling_loss_share");
      if (!link_number(12, "scheduling_transfer_milli_units_day",
                          &link.scheduling_transfer_milli_units_day))
        return detail::malformed237("link_transfer");
      if (!link_number(13, "scheduling_capacity_milli_units_day",
                          &link.scheduling_capacity_milli_units_day))
        return detail::malformed237("link_scheduling_capacity");
      if (!link_number(14, "scheduling_loss_milli_units_day",
                          &link.scheduling_loss_milli_units_day))
        return detail::malformed237("link_scheduling_loss");
      facility.links.push_back(link);
    }
    candidate.facilities.push_back(facility);
  }
  if (next() != "end") return detail::malformed237("missing_end");
  if (at != links.size()) return detail::malformed237("trailing");
  const std::string error = validate_state237(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity237(
    const Diagnostic237& diagnostic) {
  return std::string(diagnostic_kind_name237(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit237(State237* state,
                             State237 candidate) {
  const std::string error = validate_state237(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic237& diagnostic : diagnostics237(*state))
    ++before[diagnostic_identity237(diagnostic)];
  for (const Diagnostic237& diagnostic :
       diagnostics237(candidate)) {
    const std::string identity =
        diagnostic_identity237(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err237("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Facility237* mutable_facility237(State237* state,
                                      const std::string& id) {
  for (Facility237& facility : state->facilities)
    if (facility.id == id) return &facility;
  return nullptr;
}
inline Node237* mutable_node237(Facility237* facility,
                                const std::string& node_id) {
  for (Node237& node : facility->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link237* mutable_link237(
    Facility237* facility, const std::string& link_id) {
  for (Link237& link : facility->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string facility_unknown237(const std::string& id) {
  return err237("FacilityUnknown", "facility=" + id);
}
inline std::string node_unknown237(const std::string& id,
                                   const std::string& node_id) {
  return err237("NodeUnknown",
                "facility=" + id + ":node=" + node_id);
}
inline std::string link_unknown237(
    const std::string& id, const std::string& link_id) {
  return err237("LinkUnknown",
                "facility=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_facility237(State237* state,
                                  const Facility237& facility) {
  if (state == nullptr)
    return detail::err237("NullTarget", "add_facility");
  State237 candidate = *state;
  candidate.facilities.push_back(facility);
  return detail::commit237(state, std::move(candidate));
}

inline std::string remove_facility237(State237* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err237("NullTarget", "remove_facility");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown237(id);
  State237 candidate = *state;
  candidate.facilities.erase(
      std::remove_if(candidate.facilities.begin(),
                     candidate.facilities.end(),
                     [&id](const Facility237& facility) {
                       return facility.id == id;
                     }),
      candidate.facilities.end());
  return detail::commit237(state, std::move(candidate));
}

inline std::string rename_facility_id237(
    State237* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err237("NullTarget", "rename_facility_id");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown237(id);
  State237 candidate = *state;
  detail::mutable_facility237(&candidate, id)->id = new_id;
  return detail::commit237(state, std::move(candidate));
}

inline std::string set_facility_name237(State237* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err237("NullTarget", "set_facility_name");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown237(id);
  State237 candidate = *state;
  detail::mutable_facility237(&candidate, id)->name = name;
  return detail::commit237(state, std::move(candidate));
}

// Facility kind and every facility parameter atomically,
// so no intermediate FacilityKindConflict or
// ResourceImbalance is created.
inline std::string set_facility_params237(
    State237* state, const std::string& id, FacilityKind237 kind,
    std::int64_t service_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t enforcement_power_milli_kw,
    std::int64_t daily_enforcement_demand_milli_units,
    std::int64_t daily_enforcement_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err237("NullTarget", "set_facility_params");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown237(id);
  State237 candidate = *state;
  Facility237* facility = detail::mutable_facility237(&candidate, id);
  facility->kind = kind;
  facility->service_span_milli_km = service_span_milli_km;
  facility->site_area_milli_m2 = site_area_milli_m2;
  facility->enforcement_power_milli_kw = enforcement_power_milli_kw;
  facility->daily_enforcement_demand_milli_units =
      daily_enforcement_demand_milli_units;
  facility->daily_enforcement_capacity_milli_units =
      daily_enforcement_capacity_milli_units;
  facility->resource_inbound_milli_units_day = resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day = resource_outbound_milli_units_day;
  facility->resource_losses_milli_units_day =
      resource_losses_milli_units_day;
  facility->availability_share_milli_permille =
      availability_share_milli_permille;
  facility->temperature_milli_c = temperature_milli_c;
  return detail::commit237(state, std::move(candidate));
}

inline std::string add_node237(State237* state,
                               const std::string& facility_id,
                               const Node237& node) {
  if (state == nullptr)
    return detail::err237("NullTarget", "add_node");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown237(facility_id);
  State237 candidate = *state;
  detail::mutable_facility237(&candidate, facility_id)
      ->nodes.push_back(node);
  return detail::commit237(state, std::move(candidate));
}

inline std::string remove_node237(State237* state,
                                  const std::string& facility_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err237("NullTarget", "remove_node");
  const Facility237* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown237(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown237(facility_id, node_id);
  State237 candidate = *state;
  Facility237* target =
      detail::mutable_facility237(&candidate, facility_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node237& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit237(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same facility, in the
// same candidate.
inline std::string rename_node_id237(
    State237* state, const std::string& facility_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err237("NullTarget", "rename_node_id");
  const Facility237* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown237(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown237(facility_id, node_id);
  State237 candidate = *state;
  Facility237* target =
      detail::mutable_facility237(&candidate, facility_id);
  detail::mutable_node237(target, node_id)->id = new_id;
  for (Link237& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit237(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node237(State237* state,
                               const std::string& facility_id,
                               const Node237& node) {
  if (state == nullptr)
    return detail::err237("NullTarget", "set_node");
  const Facility237* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown237(facility_id);
  if (facility->find_node(node.id) == nullptr)
    return detail::node_unknown237(facility_id, node.id);
  State237 candidate = *state;
  *detail::mutable_node237(
      detail::mutable_facility237(&candidate, facility_id),
      node.id) = node;
  return detail::commit237(state, std::move(candidate));
}

inline std::string add_link237(State237* state,
                                  const std::string& facility_id,
                                  const Link237& link) {
  if (state == nullptr)
    return detail::err237("NullTarget", "add_link");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown237(facility_id);
  State237 candidate = *state;
  detail::mutable_facility237(&candidate, facility_id)
      ->links.push_back(link);
  return detail::commit237(state, std::move(candidate));
}

inline std::string remove_link237(
    State237* state, const std::string& facility_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err237("NullTarget", "remove_link");
  const Facility237* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown237(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown237(facility_id, link_id);
  State237 candidate = *state;
  Facility237* target =
      detail::mutable_facility237(&candidate, facility_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link237& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit237(state, std::move(candidate));
}

inline std::string rename_link_id237(
    State237* state, const std::string& facility_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err237("NullTarget", "rename_link_id");
  const Facility237* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown237(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown237(facility_id, link_id);
  State237 candidate = *state;
  detail::mutable_link237(
      detail::mutable_facility237(&candidate, facility_id),
      link_id)
      ->id = new_id;
  return detail::commit237(state, std::move(candidate));
}

// Kind, channel_class, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or SchedulingLossConflict is
// created.
inline std::string set_link237(State237* state,
                                  const std::string& facility_id,
                                  const Link237& link) {
  if (state == nullptr)
    return detail::err237("NullTarget", "set_link");
  const Facility237* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown237(facility_id);
  if (facility->find_link(link.id) == nullptr)
    return detail::link_unknown237(facility_id, link.id);
  State237 candidate = *state;
  *detail::mutable_link237(
      detail::mutable_facility237(&candidate, facility_id),
      link.id) = link;
  return detail::commit237(state, std::move(candidate));
}

inline std::string swap_link237(State237* state,
                                   const std::string& facility_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err237("NullTarget", "swap_link");
  const Facility237* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown237(facility_id);
  if (facility->find_link(first_id) == nullptr)
    return detail::link_unknown237(facility_id, first_id);
  if (facility->find_link(second_id) == nullptr)
    return detail::link_unknown237(facility_id, second_id);
  State237 candidate = *state;
  Facility237* target =
      detail::mutable_facility237(&candidate, facility_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit237(state, std::move(candidate));
}

inline std::string set_capacity237(State237* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err237("NullTarget", "set_capacity");
  State237 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit237(state, std::move(candidate));
}

inline std::string set_limits237(
    State237* state, std::size_t max_nodes_per_facility,
    std::size_t max_links_per_facility,
    std::int64_t max_total_length_per_facility) {
  if (state == nullptr)
    return detail::err237("NullTarget", "set_limits");
  State237 candidate = *state;
  candidate.max_nodes_per_facility = max_nodes_per_facility;
  candidate.max_links_per_facility = max_links_per_facility;
  candidate.max_total_length_per_facility =
      max_total_length_per_facility;
  return detail::commit237(state, std::move(candidate));
}

inline std::string load_demo237(State237* state) {
  if (state == nullptr)
    return detail::err237("NullTarget", "load_demo");
  State237 candidate = make_demo_state237();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear237(State237* state) {
  if (state == nullptr)
    return detail::err237("NullTarget", "clear");
  State237 candidate = *state;
  candidate.facilities.clear();
  return detail::commit237(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a facility_kind clamp unbalancing enforcement_office, a
// link clamp breaking loss time, a connector
// landing on a inspection_gate) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* facility_field237(
    Facility237* facility, const std::string& field) {
  if (field == "service_span_milli_km")
    return &facility->service_span_milli_km;
  if (field == "site_area_milli_m2")
    return &facility->site_area_milli_m2;
  if (field == "enforcement_power_milli_kw")
    return &facility->enforcement_power_milli_kw;
  if (field == "daily_enforcement_demand_milli_units")
    return &facility->daily_enforcement_demand_milli_units;
  if (field == "daily_enforcement_capacity_milli_units")
    return &facility->daily_enforcement_capacity_milli_units;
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
inline std::int64_t* node_field237(Node237* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "enforcement_readiness_share_milli_permille")
    return &node->enforcement_readiness_share_milli_permille;
  if (field == "scheduling_capacity_milli_units_day")
    return &node->scheduling_capacity_milli_units_day;
  if (field == "net_resource_transfer_milli_units_day")
    return &node->net_resource_transfer_milli_units_day;
  if (field == "assigned_officers_milli_units")
    return &node->assigned_officers_milli_units;
  if (field == "officer_capacity_milli_units")
    return &node->officer_capacity_milli_units;
  if (field == "case_stage_milli")
    return &node->case_stage_milli;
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
inline std::int64_t* link_field237(
    Link237* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "leg_count_milli")
    return &link->leg_count_milli;
  if (field == "officer_capacity_milli_persons") return &link->officer_capacity_milli_persons;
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
// Rebalance authored case_category exactly: resource outbound
// use takes resource inbound minus resource losses;
// resource losses above resource inbound are trimmed to
// resource inbound with zero resource outbound.
inline void rebalance_case_category237(Facility237* facility) {
  facility->resource_inbound_milli_units_day = clamp237(
      facility->resource_inbound_milli_units_day, 0,
      kMaxCaseCategoryMilliUnitsDay237);
  facility->resource_losses_milli_units_day = clamp237(
      facility->resource_losses_milli_units_day, 0,
      kMaxCaseCategoryMilliUnitsDay237);
  if (facility->resource_losses_milli_units_day >
      facility->resource_inbound_milli_units_day)
    facility->resource_losses_milli_units_day =
        facility->resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day =
      facility->resource_inbound_milli_units_day -
      facility->resource_losses_milli_units_day;
}
// Clamp the facility_kind-window fields into the
// window, rebalance case_category, raise daily capacity
// to the authored daily demand and raise link
// service radiuss to a raised facility
// length,
// so a facility heal creates no FacilityKindConflict,
// ResourceImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_facility237(Facility237* facility) {
  const FacilityKindRange237 range =
      facility_kind_range237(facility->kind);
  facility->site_area_milli_m2 = clamp237(
      facility->site_area_milli_m2, range.area_lo,
      range.area_hi);
  facility->enforcement_power_milli_kw = clamp237(
      facility->enforcement_power_milli_kw, range.enforcement_power_lo,
      range.enforcement_power_hi);
  facility->availability_share_milli_permille = clamp237(
      facility->availability_share_milli_permille, range.availability_window_lo,
      range.availability_window_hi);
  facility->service_span_milli_km = clamp237(
      facility->service_span_milli_km, range.length_lo,
      range.length_hi);
  facility->temperature_milli_c = clamp237(
      facility->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_case_category237(facility);
  if (facility->daily_enforcement_demand_milli_units >
      facility->daily_enforcement_capacity_milli_units) {
    facility->daily_enforcement_capacity_milli_units =
        std::min<std::int64_t>(
            kMaxDailyEnforcementMilliUnits237,
            facility->daily_enforcement_demand_milli_units);
    if (facility->daily_enforcement_demand_milli_units >
        facility->daily_enforcement_capacity_milli_units)
      facility->daily_enforcement_demand_milli_units =
          facility->daily_enforcement_capacity_milli_units;
  }
  for (Link237& link : facility->links)
    if (link.service_radius_milli_km >= 0 &&
        link.service_radius_milli_km <
            facility->service_span_milli_km)
      link.service_radius_milli_km =
          facility->service_span_milli_km;
  // Widen case_category temperature windows to the
  // settled ambient temperature so a facility heal
  // creates no TemperatureConflict.
  for (Node237& node : facility->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if ((node.kind == NodeKind237::CaseBank ||
         node.kind == NodeKind237::PermitBank) &&
        node.case_category != CaseCategory237::Empty) {
      if (facility->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = facility->temperature_milli_c;
      if (facility->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = facility->temperature_milli_c;
    }
  }
}
// Settle a node net resource transfer / case_bank / case_category
// state: clamp domains, net resource transfer sign matches
// the kind, net resource transfer within scheduling capacity,
// assigned officers only on a case_bank node and
// never above case_bank capacity, case-category definition
// matches the kind, enforcement_readiness_share settled out
// of backlog and officer_saturation, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// BacklogRisk, OfficerSaturationRisk or
// TemperatureConflict.
inline void settle_node237(
    Node237* node,
    FacilityKind237 facility_kind =
        FacilityKind237::UrbanEnforcementSquadron) {
  node->x_milli_m = clamp237(node->x_milli_m,
                            -kMaxCoordinateMilliM237,
                            kMaxCoordinateMilliM237);
  node->y_milli_m = clamp237(node->y_milli_m,
                            -kMaxCoordinateMilliM237,
                            kMaxCoordinateMilliM237);
  node->enforcement_readiness_share_milli_permille = clamp237(
      node->enforcement_readiness_share_milli_permille,
      kMinEnforcementReadinessShareMilliPermille237,
      kMaxEnforcementReadinessShareMilliPermille237);
  node->scheduling_capacity_milli_units_day = clamp237(
      node->scheduling_capacity_milli_units_day, 0,
      kMaxNodeLineCapacityMilliUnitsDay237);
  node->net_resource_transfer_milli_units_day = clamp237(
      node->net_resource_transfer_milli_units_day, -kMaxNetResourceTransferMilliUnitsDay237,
      kMaxNetResourceTransferMilliUnitsDay237);
  node->assigned_officers_milli_units = clamp237(
      node->assigned_officers_milli_units, 0,
      kMaxOccupiedOfficerMilliUnits237);
  node->officer_capacity_milli_units = clamp237(
      node->officer_capacity_milli_units, 0,
      kMaxOccupiedOfficerMilliUnits237);
  if (node->kind == NodeKind237::ServiceKiosk &&
      node->net_resource_transfer_milli_units_day < 0)
    node->net_resource_transfer_milli_units_day = 0;
  if (node->kind == NodeKind237::PermitBank &&
      node->net_resource_transfer_milli_units_day > 0)
    node->net_resource_transfer_milli_units_day = 0;
  if (node->kind != NodeKind237::ServiceKiosk &&
      node->kind != NodeKind237::PermitBank &&
      node->kind != NodeKind237::CaseBank)
    node->net_resource_transfer_milli_units_day = 0;
  node->net_resource_transfer_milli_units_day = clamp237(
      node->net_resource_transfer_milli_units_day, -node->scheduling_capacity_milli_units_day,
      node->scheduling_capacity_milli_units_day);
  if (node->kind != NodeKind237::CaseBank) {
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
  node->case_stage_milli = clamp237(
      node->case_stage_milli, 0, kMaxHandlingStageMilli237);
  node->scheduling_need_milli_units_day = clamp237(
      node->scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay237);
  node->officer_need_milli_units_day = clamp237(
      node->officer_need_milli_units_day, 0,
      kMaxOfficerNeedMilliUnitsDay237);
  node->temp_min_milli_c = clamp237(
      node->temp_min_milli_c, kMinTemperatureMilliC237,
      kMaxTemperatureMilliC237);
  node->temp_max_milli_c = clamp237(
      node->temp_max_milli_c, kMinTemperatureMilliC237,
      kMaxTemperatureMilliC237);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind237::CaseBank ||
      node->kind == NodeKind237::PermitBank) {
    if (node->case_category == CaseCategory237::Empty)
      node->case_category = CaseCategory237::UnlicensedVendingCase;
    if (node->case_stage_milli < 1000)
      node->case_stage_milli = 3000;
    if (node->scheduling_need_milli_units_day <= 0)
      node->scheduling_need_milli_units_day = 5000;
    if (node->officer_need_milli_units_day <= 0)
      node->officer_need_milli_units_day = 8000;
    const std::int64_t backlog_floor =
        node->scheduling_need_milli_units_day *
        kBacklogPerSchedulingNeed237;
    if (node->enforcement_readiness_share_milli_permille < backlog_floor)
      node->enforcement_readiness_share_milli_permille = backlog_floor;
    if (node->kind == NodeKind237::CaseBank &&
        node->case_category != CaseCategory237::IllegalConstructionCase &&
        facility_kind != FacilityKind237::SanitationInspectionStation &&
        node->officer_capacity_milli_units > 0 &&
        node->assigned_officers_milli_units * 1000 >
            kOfficerSaturationOccupancyPermille237 *
                node->officer_capacity_milli_units)
      node->assigned_officers_milli_units =
          kOfficerSaturationOccupancyPermille237 *
              node->officer_capacity_milli_units / 1000;
  } else {
    node->case_category = CaseCategory237::Empty;
    node->case_stage_milli = 0;
    node->scheduling_need_milli_units_day = 0;
    node->officer_need_milli_units_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// inspection_gate), excluding the given id; "" when none.
inline std::string anchor_node237(const Facility237& facility,
                                  const std::string& exclude) {
  for (const Node237* node : distinct_nodes237(facility))
    if (node->id != exclude &&
        node->kind != NodeKind237::InspectionGate)
      return node->id;
  return "";
}
inline std::string unique_link_id237(
    const Facility237& facility, const std::string& base) {
  if (facility.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id237(
    const Facility237& facility, const std::string& base) {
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
inline void settle_link237(Facility237* facility, Link237* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node237(*facility, link->from_node);
    if (target.empty()) {
      for (const Node237* node : distinct_nodes237(*facility))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id237(*facility, "heal_gate");
      facility->nodes.push_back(make_node237(
          target, "Heal inspection_gate", NodeKind237::InspectionGate, 0, 0,
          facility->service_span_milli_km, 1000000, 0));
    } else {
      Node237* node = mutable_node237(facility, target);
      if (node != nullptr && node->kind == NodeKind237::InspectionGate &&
          node_degree237(*facility, target) >= 1) {
        node->kind = NodeKind237::EnforcementOffice;
        settle_node237(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind237::PatrolRoute &&
      facility->kind != FacilityKind237::UrbanEnforcementSquadron &&
      facility->kind != FacilityKind237::CityAppearanceOffice &&
      facility->kind != FacilityKind237::StreetOrderCenter &&
      facility->kind != FacilityKind237::UrbanCommandCenter)
    link->kind = LinkKind237::CaseConnector;
  if (link->channel_class == ChannelClass237::RemovalTruckDispatch &&
      facility->kind != FacilityKind237::SanitationInspectionStation &&
      facility->kind != FacilityKind237::CityAppearanceOffice &&
      facility->kind != FacilityKind237::StreetOrderCenter)
    link->channel_class = ChannelClass237::PatrolVehicle;
  if (facility->kind == FacilityKind237::SanitationInspectionStation &&
      link->channel_class != ChannelClass237::RemovalTruckDispatch)
    link->channel_class = ChannelClass237::RemovalTruckDispatch;
  link->length_milli_km =
      clamp237(link->length_milli_km, 1, kMaxLengthMilliKm237);
  link->leg_count_milli = clamp237(
      (link->leg_count_milli + 500) / 1000 * 1000,
      kMinLegCountMilli237, kMaxLegCountMilli237);
  link->officer_capacity_milli_persons = clamp237(
      link->officer_capacity_milli_persons,
      kMinOfficerCapacityMilliPersons237,
      kMaxOfficerCapacityMilliPersons237);
  link->service_radius_milli_km = clamp237(
      link->service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm237);
  std::int64_t rating_cap = kMaxServiceRadiusMilliDm237;
  if (facility->kind == FacilityKind237::IllegalConstructionCenter)
    rating_cap = kMaxIllegalConstructionCenterServiceRadiusMilliDm237;
  if (facility->kind == FacilityKind237::MarketOrderStation)
    rating_cap = kMaxMarketOrderStationServiceRadiusMilliDm237;
  if (link->service_radius_milli_km > rating_cap)
    link->service_radius_milli_km = rating_cap;
  if (link->service_radius_milli_km <
          facility->service_span_milli_km &&
      facility->service_span_milli_km <= rating_cap &&
      facility->service_span_milli_km >=
          kMinServiceSpanMilliKm237)
    link->service_radius_milli_km =
        facility->service_span_milli_km;
  link->scheduling_loss_share_milli_permille = clamp237(
      link->scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille237);
  if (facility->kind == FacilityKind237::SanitationInspectionStation &&
      link->scheduling_loss_share_milli_permille >
          kMaxSanitationInspectionStationSchedulingLossShareMilliPermille237)
    link->scheduling_loss_share_milli_permille =
        kMaxSanitationInspectionStationSchedulingLossShareMilliPermille237;
  link->scheduling_transfer_milli_units_day =
      clamp237(link->scheduling_transfer_milli_units_day, 0, kMaxLinkTransferMilliUnitsDay237);
  link->scheduling_capacity_milli_units_day =
      clamp237(link->scheduling_capacity_milli_units_day, 0, kMaxLinkTransferMilliUnitsDay237);
  if (link->scheduling_transfer_milli_units_day > link->scheduling_capacity_milli_units_day)
    link->scheduling_capacity_milli_units_day = link->scheduling_transfer_milli_units_day;
  const Node237* from = facility->find_node(link->from_node);
  const Node237* to = facility->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind237::UrbanStationRoad &&
        from->kind != NodeKind237::CaseReviewBench &&
        to->kind != NodeKind237::CaseReviewBench)
      link->kind = LinkKind237::CaseConnector;
    if (link->kind == LinkKind237::BackupPatrolRoute &&
        from->kind != NodeKind237::SeizedGoodsYard &&
        from->kind != NodeKind237::ImpoundedGoodsLane &&
        to->kind != NodeKind237::SeizedGoodsYard &&
        to->kind != NodeKind237::ImpoundedGoodsLane)
      link->kind = LinkKind237::CaseConnector;
  }
  link->scheduling_loss_milli_units_day = clamp237(expected_scheduling_loss237(*link), 0,
                                 kMaxSchedulingLossMilliUnitsDay237);
}
// Placeholder connector link between two nodes, authored
// clean for the facility kind (kind, channel_class,
// service radius at service span,
// scheduling_loss settled, transfer
// under capacity, signature new in the facility).
inline Link237 placeholder_connector_link237(
    const Facility237& facility, const std::string& from,
    const std::string& to) {
  ChannelClass237 channel_class = ChannelClass237::PatrolVehicle;
  std::int64_t circuits = 2000;
  if (facility.kind == FacilityKind237::SanitationInspectionStation)
    channel_class = ChannelClass237::RemovalTruckDispatch;
  if (facility.kind == FacilityKind237::IllegalConstructionCenter) {
    channel_class = ChannelClass237::InspectionAccess;
    circuits = 1000;
  }
  if (facility.kind == FacilityKind237::MarketOrderStation) {
    channel_class = ChannelClass237::EnforcementTelemetry;
    circuits = 1000;
  }
  const std::int64_t rating = clamp237(
      facility.service_span_milli_km,
      kMinServiceSpanMilliKm237,
      kMaxServiceRadiusMilliDm237);
  const std::int64_t share =
      facility.kind == FacilityKind237::SanitationInspectionStation ? 10000 : 20000;
  Link237 link = make_link237(
      unique_link_id237(facility, "heal_tie"), "Heal connector",
      LinkKind237::CaseConnector, channel_class, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link237* existing : distinct_links237(facility))
    signatures.insert(link_signature237(*existing));
  while (signatures.find(link_signature237(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-inspection_gate node per component where one
// exists), in node-table case-category.
inline std::vector<std::string> component_anchors237(
    const Facility237& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node237* node : distinct_nodes237(facility))
    node_ids.insert(node->id);
  for (const Link237* link :
       distinct_links237(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> valid;
  for (const Node237* node : distinct_nodes237(facility)) {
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
      const Node237* workload_node = facility.find_node(member);
      if (workload_node != nullptr &&
          workload_node->kind != NodeKind237::InspectionGate) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first237(State237* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err237("NullTarget", "heal_first");
  const std::vector<Diagnostic237> diagnostics =
      diagnostics237(*state);
  if (diagnostics.empty())
    return detail::err237("NoDiagnostic", "heal_first");
  const Diagnostic237 first = diagnostics.front();
  State237 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind237::CapacityExceeded: {
      if (first.entity == "facilities") {
        candidate.capacity = std::min<std::size_t>(
            kMaxFacilitys237, candidate.facilities.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Facility237& facility = candidate.facilities[first.index];
        Link237& link =
            facility.links[first.sub_index];
        const std::int64_t was =
            link.scheduling_capacity_milli_units_day;
        detail::settle_link237(&facility, &link);
        action = "raised placeholder "
                 "scheduling_capacity_milli_units_day to " +
                 std::to_string(
                     link.scheduling_capacity_milli_units_day) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Facility237& facility = candidate.facilities[first.index];
        Node237& node = facility.nodes[first.sub_index];
        const std::int64_t was_net_transfer =
            node.net_resource_transfer_milli_units_day;
        const std::int64_t was_stored =
            node.assigned_officers_milli_units;
        detail::settle_node237(&node);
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
                kMaxNodesPerFacility237,
                candidate.facilities[first.index].nodes.size());
        action = "raised authored max_nodes_per_facility to " +
                 std::to_string(
                     candidate.max_nodes_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_facility =
            std::min<std::size_t>(
                kMaxLinksPerFacility237,
                candidate.facilities[first.index]
                    .links.size());
        action = "raised authored max_links_per_facility "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length237(candidate.facilities[first.index]);
        candidate.max_total_length_per_facility =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_facility to " +
            std::to_string(
                candidate.max_total_length_per_facility) +
            " (disclosed placeholder)";
      } else {
        Facility237& facility = candidate.facilities[first.index];
        const std::int64_t was =
            facility.daily_enforcement_capacity_milli_units;
        detail::settle_facility237(&facility);
        action = "raised placeholder "
                 "daily_enforcement_capacity_milli_units to " +
                 std::to_string(
                     facility.daily_enforcement_capacity_milli_units) +
                 " for " + facility.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind237::DuplicateFacilityId: {
      action = "dropped duplicate facility row " + first.subject +
               " (disclosed placeholder)";
      candidate.facilities.erase(
          candidate.facilities.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind237::EmptyFacilityName: {
      Facility237& facility = candidate.facilities[first.index];
      facility.name = "Unnamed facility";
      action = "authored placeholder facility name for " +
               facility.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind237::ParameterOutOfRange: {
      Facility237& facility = candidate.facilities[first.index];
      if (first.entity == "facility") {
        for (const detail::ParamDomain237& domain :
             detail::facility_domains237(facility)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::facility_field237(&facility, domain.field);
          const std::int64_t placeholder = detail::clamp237(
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
        detail::settle_facility237(&facility);
      } else if (first.entity == "node") {
        Node237& node = facility.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain237& domain :
             detail::node_domains237(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field237(&node, domain.field);
          const std::int64_t placeholder = detail::clamp237(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node237(&node);
      } else {
        Link237& link =
            facility.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain237& domain :
             detail::link_domains237(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field237(&link, domain.field);
          const std::int64_t placeholder = detail::clamp237(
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
        detail::settle_link237(&facility, &link);
      }
      break;
    }
    case DiagnosticKind237::FacilityKindConflict: {
      Facility237& facility = candidate.facilities[first.index];
      const FacilityKindRange237 range =
          facility_kind_range237(facility.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp237(*target, lo, hi);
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
      fix("enforcement_power_milli_kw",
          &facility.enforcement_power_milli_kw, range.enforcement_power_lo,
          range.enforcement_power_hi);
      fix("availability_share_milli_permille",
          &facility.availability_share_milli_permille, range.availability_window_lo,
          range.availability_window_hi);
      fix("service_span_milli_km",
          &facility.service_span_milli_km, range.length_lo,
          range.length_hi);
      fix("temperature_milli_c", &facility.temperature_milli_c,
          range.temperature_lo, range.temperature_hi);
      detail::settle_facility237(&facility);
      action = "authored placeholder " + fixes + " for " +
               facility.id + " facility_kind " +
               facility_kind_name237(facility.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind237::DuplicateNodeId: {
      Facility237& facility = candidate.facilities[first.index];
      action = "dropped duplicate node row " +
               facility.nodes[first.sub_index].id + " in " +
               facility.id + " (disclosed placeholder)";
      facility.nodes.erase(facility.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind237::DuplicateLink: {
      Facility237& facility = candidate.facilities[first.index];
      Link237& link = facility.links[first.sub_index];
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
            signatures.insert(detail::link_signature237(
                facility.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm237; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link237 probe = link;
          if (up <= kMaxLengthMilliKm237) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature237(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature237(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link237(&facility, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", scheduling_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind237::TopologyConflict:
    case DiagnosticKind237::SchedulingLossConflict: {
      Facility237& facility = candidate.facilities[first.index];
      if (first.entity == "node") {
        Node237& node = facility.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind237 was = node.kind;
          node.kind = was == NodeKind237::InspectionGate
                          ? NodeKind237::EnforcementOffice
                          : NodeKind237::InspectionGate;
          detail::settle_node237(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name237(node.kind)) +
                   " for node " + node.id + " in " + facility.id +
                   " (was " + node_kind_name237(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_transfer =
              node.net_resource_transfer_milli_units_day;
          detail::settle_node237(&node);
          action = "settled placeholder net-enforcement_office/case_bank/case_category "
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
        Link237& link =
            facility.links[first.sub_index];
        detail::settle_link237(&facility, &link);
        action = "authored placeholder kind/channel_class/"
                 "rating/loss-share/circuit/loss billing "
                 "for link " +
                 link.id + " in " + facility.id + " (kind " +
                 link_kind_name237(link.kind) +
                 ", channel_class " +
                 channel_class_name237(link.channel_class) +
                 ", scheduling_loss_milli_units_day " +
                 std::to_string(link.scheduling_loss_milli_units_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind237::ResourceImbalance: {
      Facility237& facility = candidate.facilities[first.index];
      const std::int64_t was_consumption =
          facility.resource_outbound_milli_units_day;
      detail::rebalance_case_category237(&facility);
      action = "rebalanced placeholder "
               "resource_outbound_milli_units_day to " +
               std::to_string(facility.resource_outbound_milli_units_day) +
               " for " + facility.id + " (was " +
               std::to_string(was_consumption) +
               ", resource inbound equals resource outbound plus resource losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind237::DanglingNode: {
      Facility237& facility = candidate.facilities[first.index];
      Link237& link = facility.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&facility](std::string* meter,
                                      const std::string& other) {
        if (facility.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node237(facility, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // inspection_gate (degree one once attached).
          facility.nodes.push_back(make_node237(
              *meter, *meter, NodeKind237::InspectionGate, 0, 0,
              facility.service_span_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link237(&facility, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + facility.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind237::IsolatedNode: {
      Facility237& facility = candidate.facilities[first.index];
      Node237& node = facility.nodes[first.sub_index];
      std::string target =
          detail::anchor_node237(facility, node.id);
      if (target.empty()) {
        for (const Node237* other : distinct_nodes237(facility))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id237(facility,
                                           "heal_gate");
        facility.nodes.push_back(make_node237(
            target, "Heal inspection_gate", NodeKind237::InspectionGate, 0,
            0, facility.service_span_milli_km, 1000000, 0));
      }
      const Link237 tie =
          detail::placeholder_connector_link237(facility, node.id,
                                           target);
      facility.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind237::EnforcementOffice) {
        node.kind = NodeKind237::InspectionGate;
        detail::settle_node237(&node);
        rekind = ", node rekinded enforcement_office to inspection_gate";
      }
      Node237* target_node =
          detail::mutable_node237(&facility, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind237::InspectionGate &&
          node_degree237(facility, target) > 1) {
        target_node->kind = NodeKind237::EnforcementOffice;
        detail::settle_node237(target_node);
        rekind += ", target rekinded inspection_gate to enforcement_office";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind237::DisconnectedComponent: {
      Facility237& facility = candidate.facilities[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors237(facility);
      const Link237 tie =
          detail::placeholder_connector_link237(facility, anchors[0],
                                           anchors[1]);
      facility.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node237* anchor =
            detail::mutable_node237(&facility, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind237::InspectionGate &&
            node_degree237(facility, anchors[a]) > 1) {
          anchor->kind = NodeKind237::EnforcementOffice;
          detail::settle_node237(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded inspection_gate to enforcement_office";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind237::BacklogRisk:
    case DiagnosticKind237::OfficerSaturationRisk:
    case DiagnosticKind237::TemperatureConflict: {
      Facility237& facility = candidate.facilities[first.index];
      Node237& node = facility.nodes[first.sub_index];
      const std::int64_t was_enforcement_readiness_share =
          node.enforcement_readiness_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node237(&node, facility.kind);
      if (node.kind == NodeKind237::CaseBank &&
          node.case_category != CaseCategory237::Empty) {
        if (facility.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = facility.temperature_milli_c;
        if (facility.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = facility.temperature_milli_c;
      }
      action =
          std::string("settled placeholder case_category "
                      "definition for node ") +
          node.id + " in " + facility.id +
          " (enforcement_readiness_share_milli_permille " +
          std::to_string(
              node.enforcement_readiness_share_milli_permille) +
          " was " + std::to_string(was_enforcement_readiness_share) +
          ", temp window " +
          std::to_string(node.temp_min_milli_c) + ".." +
          std::to_string(node.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state237(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count237(candidate) >= diagnostics.size())
    return detail::err237(
        "HealNotReducing",
        std::string(diagnostic_kind_name237(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name237(first.kind)) +
              ": " + action;
  return "";
}

inline std::string refuse_runtime_urban_enforcement_scheduling237() {
  return detail::err237(
      "RuntimeUrbanEnforcementSchedulingRefused",
      "authored_only=true:runtime_urban_enforcement_scheduling=NOT_DONE");
}
inline std::string refuse_runtime_case_simulation237() {
  return detail::err237(
      "RuntimeCaseSimulationRefused",
      "authored_only=true:runtime_case_simulation=NOT_DONE");
}
inline std::string refuse_persistence237() {
  return detail::err237("PersistenceRefused",
                        "serialize237=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string refuse_real_window237() {
  return detail::err237("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe237(const State237& state) {
  const Summary237 summary = summary237(state);
  return "Urban237 facilities=" +
         std::to_string(summary.facility_count) + " distinct=" +
         std::to_string(summary.distinct_facility_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_enforcement_demand_milli_units=" +
         std::to_string(
             summary.total_daily_enforcement_demand_milli_units) +
         " mean_daily_enforcement_demand_milli_units=" +
         std::to_string(
             summary.mean_daily_enforcement_demand_milli_units) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " case_banks=" +
         std::to_string(summary.case_bank_count) +
         " mean_case_stage_milli=" +
         std::to_string(summary.mean_case_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_urban_enforcement_scheduling=NOT_DONE "
         "runtime_case_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe237 {
  bool drawn = false;
  std::string title;
  std::vector<FacilityRow237> facility_rows;
  std::vector<LinkRow237> link_rows;
  std::vector<NodeRow237> node_rows;
  std::vector<Diagnostic237> diagnostics;
  Summary237 summary;
  std::size_t facility_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_enforcement_demand_milli_units = 0;
  std::int64_t mean_daily_enforcement_demand_milli_units = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t permit_bank_count = 0;
  std::int64_t mean_case_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult237 {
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
inline void apply_edit237(State237* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text237(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_facility_id237(
    const State237& state, const std::string& base) {
  if (state.find_facility(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_facility(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note237(
    const FacilityEvaluation237& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateFacilityId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult237 render_section237(
    State237* state, Probe237* probe = nullptr) {
  SectionResult237 result;
  Probe237 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe237();
  if (state == nullptr) {
    result.error = detail::err237("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Urban-enforcement/city-appearance facilities (237)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Urban-enforcement/city-appearance facilities (237)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "enwindow157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174/rail175/airport176/basestation177/waterworks178/firerescue179/hospital180/school181/police182/tourism183/retail185/food186/hotel187/office188/residential189/factory190/powerplant191/recycling192/park193/cemetery194/worship195/theatre196/library197/museum198/zoo199/amusement200/cinema201/fitness202/beauty203/pet204/autorepair205/fuelstation206/parking207/transit209/taxi210/courier211/bank212/civic213/court214/prison216/insurance217/telecom218/media219/datacenter220/ecommerce221/freight222/coldchain223/customs224/quality225/meteorology226/seismic227/hydrology228; authored_only, "
      "runtime urban enforcement scheduling NOT_DONE, "
      "runtime case simulation NOT_DONE, real "
      "window/click/GPU NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##237"))
    detail::apply_edit237(
        state, load_demo237(state),
        "loaded authored demo (11 facility rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or processed)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##237"))
    detail::apply_edit237(state, clear237(state),
                          "cleared to no facility "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##237")) {
    std::string healed;
    const std::string error = heal_first237(state, &healed);
    detail::apply_edit237(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Urban Police Post Facility##237")) {
    const std::string id =
        detail::unique_facility_id237(*state, "urban_enforcement_squadron");
    Facility237 facility = make_facility237(
        id, id, FacilityKind237::UrbanEnforcementSquadron, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    facility.nodes.push_back(make_node237(
        "service_kiosk_node", "ServiceKiosk", NodeKind237::ServiceKiosk,
        -12000000, 0, 10000, 5000000, 4000000));
    facility.nodes.push_back(make_node237(
        "impounded_goods_lane_node", "ImpoundedGoodsLane", NodeKind237::ImpoundedGoodsLane,
        0, 0, 10000, 6000000, 0));
    facility.nodes.push_back(make_node237(
        "permit_bank", "PermitBank", NodeKind237::PermitBank, 10000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node237(
        "case_bank_node", "CaseBank", NodeKind237::CaseBank, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    facility.links.push_back(make_link237(
        "inbound_resource", "Inbound resource route", LinkKind237::EnforcementDispatchRoute,
        ChannelClass237::PatrolVehicle, "service_kiosk_node", "impounded_goods_lane_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link237(
        "permit_bank_feed", "PermitBank feed", LinkKind237::PatrolRoute,
        ChannelClass237::PatrolVehicle, "impounded_goods_lane_node", "permit_bank", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link237(
        "case_bank_tie", "CaseBank connector", LinkKind237::CaseConnector,
        ChannelClass237::EvidenceContainer, "impounded_goods_lane_node", "case_bank_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit237(
        state, add_facility237(state, facility),
        "added urban_enforcement_squadron facility " + id +
            " (service_kiosk/impounded_goods_lane/permit_bank/case_bank nodes, "
            "enforcement_dispatch_route/patrol_route/case_connector links)");
  }

  const std::vector<FacilityRow237> facility_rows =
      facility_rows237(*state);
  const std::vector<LinkRow237> link_rows =
      link_rows237(*state);
  const std::vector<NodeRow237> node_rows =
      node_rows237(*state);
  const std::vector<Diagnostic237> diagnostics =
      diagnostics237(*state);
  const Summary237 summary = summary237(*state);
  probe->facility_rows = facility_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->facility_count = summary.facility_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_enforcement_demand_milli_units =
      summary.total_daily_enforcement_demand_milli_units;
  probe->mean_daily_enforcement_demand_milli_units =
      summary.mean_daily_enforcement_demand_milli_units;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->permit_bank_count = summary.permit_bank_count;
  probe->mean_case_stage_milli =
      summary.mean_case_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu facility definitions (%zu distinct, known "
      "total daily enforcement demand %lld milli units, mean "
      "daily enforcement demand %lld, total site area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu transfer-bank nodes, mean case stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu facility, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.facility_count, summary.distinct_facility_count,
      static_cast<long long>(
          summary.total_daily_enforcement_demand_milli_units),
      static_cast<long long>(
          summary.mean_daily_enforcement_demand_milli_units),
      static_cast<long long>(summary.total_site_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_facility_count, summary.node_count,
      summary.case_bank_count,
      static_cast<long long>(
          summary.mean_case_stage_milli),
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
            "##urban237_connectivity", ImVec2(0.0f, canvas_h),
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
                    IM_COL32(215, 220, 237, 255),
                    "facility (kind, site area, "
                    "enforcement power)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 220, 237, 255),
                    "connectivity permille (marker: demand "
                    "ratio)");
      const ImU32 facility_kind_colors[8] = {
          IM_COL32(237, 150, 60, 255),  IM_COL32(240, 192, 80, 255),
          IM_COL32(120, 200, 120, 255), IM_COL32(90, 192, 170, 255),
          IM_COL32(70, 170, 90, 255),   IM_COL32(170, 120, 220, 255),
          IM_COL32(80, 150, 237, 255),  IM_COL32(220, 220, 150, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility237& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation237 evaluation =
            evaluate_facility237(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, enforcement_power %lld)",
            facility.id.c_str(),
            facility_kind_name237(facility.kind),
            static_cast<long long>(
                facility.site_area_milli_m2),
            static_cast<long long>(
                facility.enforcement_power_milli_kw));
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 220, 237, 255), label);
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
              detail::withheld_note237(evaluation, duplicate);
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
              std::to_string(evaluation.case_bank_count) +
              " transfer-bank nodes, mean case stage " +
              std::to_string(
                  evaluation.mean_case_stage_milli);
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s", note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 220, 237, 255), note);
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
            "##urban237_links", ImVec2(0.0f, canvas_h), true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float node_x = origin.x + label_w;
      const float node_w = std::max(
          80.0f,
          ImGui::GetContentRegionAvail().x - label_w - 500.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 220, 237, 255),
                    "facility (nodes, links, components)");
      draw->AddText(ImVec2(node_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 220, 237, 255),
                    "link blocks by kind, width = length");
      const ImU32 kind_colors[6] = {
          IM_COL32(237, 150, 60, 255),  IM_COL32(240, 212, 90, 255),
          IM_COL32(90, 192, 237, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility237& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation237 evaluation =
            evaluate_facility237(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu nodes, %zu links, %zu components)",
            facility.id.c_str(), evaluation.node_count,
            evaluation.link_count, evaluation.component_count);
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 220, 237, 255), label);
        const ImVec2 node_min(node_x, y + 4.0f);
        const ImVec2 node_max(node_x + node_w, y + strip_h - 6.0f);
        draw->AddRectFilled(node_min, node_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld &&
            evaluation.total_length_milli_km > 0) {
          float cursor = node_x;
          for (const Link237* link :
               distinct_links237(facility)) {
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
              detail::withheld_note237(evaluation, duplicate);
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
                      IM_COL32(215, 220, 237, 255), note);
        ++result.link_strips_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Link strips: authored links only "
        "(enforcement_dispatch_route orange, patrol_route yellow, "
        "case_connector blue, urban_station_road grey, "
        "backup_patrol_route purple, rectification_route red); "
        "withheld facilities are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic237& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!facility_rows.empty() &&
      ImGui::BeginTable("##urban237_facilities_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Facility",
                            ImGuiTableColumnFlags_WidthFixed,
                            192.0f);
    ImGui::TableSetupColumn("Kind",
                            ImGuiTableColumnFlags_WidthFixed,
                            130.0f);
    ImGui::TableSetupColumn("Area / enforcement power",
                            ImGuiTableColumnFlags_WidthFixed,
                            240.0f);
    ImGui::TableSetupColumn("Daily enforcement demand",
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
    for (const FacilityRow237& row : facility_rows) {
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
                      row.enforcement_power_milli_kw));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli units",
          static_cast<long long>(
              row.daily_enforcement_demand_milli_units));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text237(row.status);
      ++result.facility_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##urban237_links_table", 7,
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
    ImGui::TableSetupColumn("Case-category / resource transfer",
                            ImGuiTableColumnFlags_WidthFixed,
                            237.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LinkRow237& row : link_rows) {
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
      detail::status_text237(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Enforcement-bank table: authored case-category definitions
  // (case_category, case stage, urban readiness share, backlog /
  // officer need, temperature window) per case_category
  // node; empty nodes are in the node rows.
  {
    std::size_t case_category_rows = 0;
    for (const NodeRow237& row : node_rows)
      if (row.kind == "case_bank") ++case_category_rows;
    if (case_category_rows > 0 &&
        ImGui::BeginTable("##urban237_case_banks_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Facility",
                              ImGuiTableColumnFlags_WidthFixed,
                              192.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("CaseCategory",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / urban readiness share",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Case-category / officer need",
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
      for (const NodeRow237& row : node_rows) {
        if (row.kind != "case_bank") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.facility_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.case_category.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.case_stage_milli),
            static_cast<long long>(
                row.enforcement_readiness_share_milli_permille));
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
        detail::status_text237(row.status);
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
  probe->footer = describe237(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::urban237
