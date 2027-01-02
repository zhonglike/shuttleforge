#pragma once

// Shuttleforge editor, 247th cut B group
// (2027-01-02): editor agriculture rural affairs / agricultural technology
// data layer (agriculture-rural/agritech facility network definitions, node table with
// authored agriculture-category definitions, agriculture-rural/agritech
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
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section and the firerescue179 fire/rescue section and the hospital180 hospital section and the school181 school section and the police182 police section and the tourism183 tourism section, the retail185 retail section, the food186 food section and the hotel187 hotel section, the office188 office section and the residential189 residential section and the factory190 factory section and the powerplant191 powerplant section and the recycling192 recycling section and the park193 park section, the cemetery194 cemetery section, the worship195 worship section and the theatre196 theatre section and the library197 library section and the museum198 museum section, the zoo199 zoo section and the amusement200 amusement section and the cinema201 cinema section and the fitness202 fitness section and the beauty203 beauty section and the pet204 pet section and the autorepair205 auto-repair section and the fuelstation206 section and the parking207 section and the transit209 section, the taxi210 section, the courier211 section, the bank212 section, the civic213 section and the court214 section, the prison216 section, the insurance217 section and the telecom218 section and the media219 section and the datacenter220 section and the ecommerce221 section and the freight222 section and the coldchain223 section and the customs224 section and the quality225 section, the meteorology226 section and the seismic227 section and the hydrology228 section and the forestry229 section and the ocean230 section and the miningadmin231 section and the ecoadmin232 section and the emergency233 section and the safety234 section and the market235 section and the traffic236 section and the urban237 section and the health238 section and the education_admin239 section and the civil_affairs240 section and the human_resources241 section and the medical_insurance242 section and the housing_construction243 section and the natural_resources_planning244 section and the transport_operations245 section and the water246 section), not a new panel: agriculture-rural/agritech facilities
// carry what the ecology / agriculture
// / fisheries / emergency / logistics / customs
// sections author, so the agriculture-rural/agritech facility definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a agriculture-rural/agritech facility; no node table, no agriculture-category
// definition, no agriculture-rural/agritech link and no
// resource balance exists in the editor):
//   - facility definitions: id / name / kind
//     (agriculture_rural_bureau, agricultural_technology_station, livestock_veterinary_station,
//     plant_protection_station, agricultural_machinery_station, seed_station,
//     emergency_agriculture_center or community_agriculture_station) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- service span in
//     milli km [100, 1000000], site area
//     in milli m2 [1, 400000000000],
//     response power in milli kW [0, 300000],
//     daily agriculture demand and authored daily agriculture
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
//     facility_kind_range247: a plant_protection_station
//     authors service span at least 10000 milli km
//     (10 km) and response power at least
//     30000 milli kW, a livestock_veterinary_station service span at
//     most 35000 milli km (35 km livestock_veterinary_station
//     window) and at least ten percent availability
//     share, a community_agriculture_station ambient at most
//     5 deg C (cold-environment community-agriculture archive window), a agriculture_rural_bureau service span at
//     least 110000 milli km (110 km)), else
//     FacilityKindConflict. Authored resource must
//     conserve exactly: resource inbound equals
//     resource outbound plus resource losses, else
//     ResourceImbalance; authored daily agriculture
//     demand over the authored daily agriculture
//     capacity is CapacityExceeded;
//   - a node table per facility: node id, name,
//     kind (agriculture_office / field_gate / agritech_review_bench /
//     seed_archive_yard / agriculture_permit_lane / agriculture_kiosk /
//     seed_bank / agritech_bank), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], agriculture_readiness_share
//     in milli permille [100, 1000000], agritech
//     capacity in milli units/day [0, 1000000000],
//     signed net resource transfer in milli units/day
//     [-1000000000, 1000000000] (positive =
//     agriculture_kiosk discharge or agritech_bank release,
//     negative = seed_bank draw or agritech_bank
//     filling), assigned keeper and keeper capacity
//     in milli units [0, 1000000000000], and an
//     authored agriculture-category definition: agriculture_category (empty /
//     crop_production_category / plant_protection_category / seed_supply_category / machinery_operation_category / livestock_monitoring_category
//     / community_agriculture_category / unclassified_category), agriculture stage in
//     milli stages [0, 5000] (1000 booked, 2000
//     scheduled, 3000 ready, 4000 loaded, 5000
//     complete), agritech need in milli
//     units/day [0, 20000], keeper need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a agritech_bank or
//     seed_bank authors a non-empty agriculture category (with stage at least 1000
//     and positive agritech / keeper need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. An agriculture_category
//     node whose agriculture_readiness_share is below twenty
//     milli permille per milli units/day of agriculture-category
//     need is BacklogRisk; assigned keepers above
//     900 permille of keeper capacity
//     (plant_protection_category agriculture_category and emergency_agriculture_center facilities
//     exempt) is KeeperSaturationRisk; an inverted temperature
//     window, or facility ambient temperature
//     outside the agriculture-category window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a field_gate with degree
//     above one or a agriculture_office with degree below
//     two is TopologyConflict. Net resource transfer must
//     agree with the node kind (a agriculture_kiosk
//     never authors negative net resource transfer, a
//     seed_bank never positive, agriculture_office /
//     field_gate / agritech_review_bench / seed_archive_yard /
//     agriculture_permit_lane author exactly zero, a
//     agritech_bank may fill or release), else
//     TopologyConflict; net resource transfer beyond the
//     authored agritech capacity is
//     CapacityExceeded. Only a agritech_bank may
//     author assigned keepers or keeper capacity,
//     assigned keepers over keeper capacity is
//     CapacityExceeded, and a agritech_bank transferring
//     with no keeper capacity is
//     TopologyConflict;
//   - a agriculture-rural/agritech link table per facility:
//     link id, name, kind (field_access_route /
//     agritech_review_route / agriculture_connector / agriculture_station_channel /
//     backup_agritech_route / agriculture_permit_route), channel_class
//     (field_vehicle / keeper_shuttle / supply_container /
//     agritech_access / emergency_agriculture_vehicle / agriculture_telemetry), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], leg count in
//     milli legs [1000, 20000], keeper capacity
//     in milli persons [1000, 200000], service radius
//     in milli km [0, 1000000], agritech-loss share
//     in milli permille [0, 200000], agritech transfer and
//     agritech capacity in milli units/day
//     [0, 1000000000] and authored agritech_loss in
//     milli units/day [0, 1000000000]. A from / to
//     naming no node in the facility is
//     DanglingNode; duplicate link ids and
//     duplicate link signatures (same
//     unordered nodes, kind, channel_class and
//     parameters) are named; kind / channel_class /
//     facility-kind contradictions (an agritech_review_route
//     outside a agricultural_technology_station / livestock_veterinary_station / agricultural_machinery_station
//     / seed_station facility, an emergency_agriculture_vehicle outside
//     an emergency_agriculture_center / livestock_veterinary_station / agricultural_machinery_station facility
//     or a non-emergency_agriculture_vehicle channel_class inside an emergency_agriculture_center,
//     a plant_protection_station link service radius over 30000 or an
//     community_agriculture_station link service radius over 10000 milli km, a
//     emergency_agriculture_center agritech-loss share over 40000 milli
//     permille, a fractional leg count, a
//     self-loop, a service radius under the
//     service span, a agriculture_station_channel
//     touching no agritech_review_bench node, a backup_agritech_route
//     touching no seed_archive_yard or agriculture_permit_lane node)
//     are TopologyConflict; authored agritech_loss
//     that disagrees with agritech transfer times agritech-loss
//     share beyond ten percent plus 1000 milli
//     t/day is AgritechLossConflict; a link resource transfer
//     over its authored agritech capacity is
//     CapacityExceeded; a facility whose touched
//     nodes split into more than one connected
//     component is DisconnectedComponent (one
//     diagnostic per facility);
//   - pure-function facility summary: node and
//     link totals, component count,
//     agriculture_kiosk / seed_bank / agritech_bank node
//     counts, total signed net resource transfer, total
//     assigned keeper and keeper capacity, occupancy
//     fill in permille, mea agriculture stage and
//     mean keeper need over transfer-bank / agriculture-bank
//     authoring nodes, total agriculture-category agritech need, total link length,
//     mean service radius, total link resource transfer
//     and agritech capacity, resource balance residual,
//     demand ratio in permille (daily agriculture
//     demand over authored daily agriculture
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
//     authored-data arithmetic, not a agriculture-category / keeper or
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
//     link, topology conflict, agritech_loss
//     conflict, resource imbalance, dangling node,
//     isolated node, disconnected component,
//     authored capacity exceeded (facility rows,
//     nodes per facility, links per facility, total
//     length per facility, link resource transfer, daily
//     agriculture demand, node net resource transfer,
//     assigned keeper),
//     backlog risk, keeper_saturation and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed link;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize247).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; facility kind and
//     every facility parameter are authored
//     atomically, a node kind, agriculture-category definition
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
// Honest limits: runtime agriculture-rural scheduling
// NOT_DONE (nothing here runs a agriculture-rural/agritech facility,
// schedules agriculture-rural handling, assigns a agriculture category,
// advances a agriculture stage or touches a solver),
// runtime agritech simulation NOT_DONE (no resource
// moves over time, no assigned keepers fill or
// release, no agriculture_readiness_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize247 is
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

namespace wf::editor::agriculture_rural247 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeAgricultureRuralSchedulingDone = false;
inline constexpr bool kRuntimeAgritechSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredFacilityOnly = true;
inline constexpr std::size_t kAppPanelCount247 = 68;
inline constexpr std::size_t kI18nEntryCount247 = 114;
inline constexpr std::size_t kCjkMergeCount247 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr bool kClaimsSuperior = false;
inline constexpr bool kClaimsParity = false;
inline constexpr std::size_t kMaxFacilitys247 = 256;
inline constexpr std::size_t kMaxNodesPerFacility247 = 1024;
inline constexpr std::size_t kMaxLinksPerFacility247 = 2048;
inline constexpr std::size_t kMaxIdLength247 = 64;
inline constexpr std::size_t kMaxNodeIdLength247 = 48;
inline constexpr std::size_t kMaxNameLength247 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinServiceSpanMilliKm247 = 100;
inline constexpr std::int64_t kMaxServiceSpanMilliKm247 =
    1000000;
inline constexpr std::int64_t kMaxSiteAreaMilliM2_247 =
    400000000000LL;
inline constexpr std::int64_t kMaxOperatingPowerMilliKw247 = 300000;
inline constexpr std::int64_t kMaxDailyAgricultureMilliUnits247 =
    2000000000000LL;
inline constexpr std::int64_t kMaxAgricultureCategoryMilliUnitsDay247 =
    2000000000000LL;
inline constexpr std::int64_t kMaxAvailabilityShareMilliPermille247 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC247 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC247 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM247 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliUnitsDay247 =
    1000000000;
inline constexpr std::int64_t kMaxNetResourceTransferMilliUnitsDay247 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm247 = 10000000;
inline constexpr std::int64_t kMinLegCountMilli247 = 1000;
inline constexpr std::int64_t kMaxLegCountMilli247 = 20000;
inline constexpr std::int64_t kMinKeeperCapacityMilliPersons247 = 1000;
inline constexpr std::int64_t kMaxKeeperCapacityMilliPersons247 = 200000;
inline constexpr std::int64_t kMaxServiceRadiusMilliDm247 =
    1000000;
inline constexpr std::int64_t kMaxAgritechLossShareMilliPermille247 = 200000;
inline constexpr std::int64_t kMaxLinkTransferMilliUnitsDay247 =
    1000000000;
inline constexpr std::int64_t kMaxAgritechLossMilliUnitsDay247 = 1000000000;
inline constexpr std::int64_t
    kMaxOccupiedKeeperMilliUnits247 = 1000000000000LL;
inline constexpr std::int64_t kMaxPlantProtectionStationServiceRadiusMilliDm247 = 30000;
inline constexpr std::int64_t kMaxCommunityAgricultureStationServiceRadiusMilliDm247 =
    10000;
inline constexpr std::int64_t kMaxEmergencyAgricultureCenterAgritechLossShareMilliPermille247 =
    40000;
inline constexpr std::int64_t kMinAgricultureReadinessShareMilliPermille247 = 100;
inline constexpr std::int64_t kMaxAgricultureReadinessShareMilliPermille247 =
    1000000;
inline constexpr std::int64_t kMaxHandlingStageMilli247 = 5000;
inline constexpr std::int64_t kMaxAgritechNeedMilliUnitsDay247 = 20000;
inline constexpr std::int64_t kMaxKeeperNeedMilliUnitsDay247 = 24000;
// Low-grade threshold: agriculture-rural readiness share (milli
// permille) below this factor times the agriculture_category
// agritech need (milli units/day) is BacklogRisk.
inline constexpr std::int64_t kBacklogPerAgritechNeed247 = 20;
inline constexpr std::int64_t
    kKeeperSaturationOccupancyPermille247 = 900;

enum class FacilityKind247 {
  AgricultureRuralBureau,
  AgriculturalTechnologyStation,
  LivestockVeterinaryStation,
  PlantProtectionStation,
  AgriculturalMachineryStation,
  SeedStation,
  EmergencyAgricultureCenter,
  CommunityAgricultureStation,
};

inline const char* facility_kind_name247(FacilityKind247 facility_kind) {
  switch (facility_kind) {
    case FacilityKind247::AgricultureRuralBureau: return "agriculture_rural_bureau";
    case FacilityKind247::AgriculturalTechnologyStation: return "agricultural_technology_station";
    case FacilityKind247::LivestockVeterinaryStation: return "livestock_veterinary_station";
    case FacilityKind247::PlantProtectionStation: return "plant_protection_station";
    case FacilityKind247::AgriculturalMachineryStation: return "agricultural_machinery_station";
    case FacilityKind247::SeedStation: return "seed_station";
    case FacilityKind247::EmergencyAgricultureCenter: return "emergency_agriculture_center";
    case FacilityKind247::CommunityAgricultureStation: return "community_agriculture_station";
  }
  return "agriculture_rural_bureau";
}

// KindWindow that defines a facility_kind. A facility
// authored outside its window is a
// FacilityKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct FacilityKindRange247 {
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

inline FacilityKindRange247 facility_kind_range247(
    FacilityKind247 facility_kind) {
  switch (facility_kind) {
    case FacilityKind247::AgricultureRuralBureau:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case FacilityKind247::AgriculturalTechnologyStation:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case FacilityKind247::LivestockVeterinaryStation:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case FacilityKind247::PlantProtectionStation:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case FacilityKind247::AgriculturalMachineryStation:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case FacilityKind247::SeedStation:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case FacilityKind247::EmergencyAgricultureCenter:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case FacilityKind247::CommunityAgricultureStation:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind247 {
  AgricultureOffice,
  FieldGate,
  AgritechReviewBench,
  SeedArchiveYard,
  AgriculturePermitLane,
  AgricultureKiosk,
  SeedBank,
  AgritechBank,
};

inline const char* node_kind_name247(NodeKind247 kind) {
  switch (kind) {
    case NodeKind247::AgricultureOffice: return "agriculture_office";
    case NodeKind247::FieldGate: return "field_gate";
    case NodeKind247::AgritechReviewBench:
      return "agritech_review_bench";
    case NodeKind247::SeedArchiveYard: return "seed_archive_yard";
    case NodeKind247::AgriculturePermitLane: return "agriculture_permit_lane";
    case NodeKind247::AgricultureKiosk: return "agriculture_kiosk";
    case NodeKind247::SeedBank: return "seed_bank";
    case NodeKind247::AgritechBank: return "agritech_bank";
  }
  return "agriculture_office";
}

enum class LinkKind247 {
  FieldAccessRoute,
  AgritechReviewRoute,
  AgricultureConnector,
  AgricultureStationChannel,
  BackupAgritechRoute,
  AgriculturePermitRoute,
};

inline const char* link_kind_name247(LinkKind247 kind) {
  switch (kind) {
    case LinkKind247::FieldAccessRoute: return "field_access_route";
    case LinkKind247::AgritechReviewRoute: return "agritech_review_route";
    case LinkKind247::AgricultureConnector: return "agriculture_connector";
    case LinkKind247::AgricultureStationChannel:
      return "agriculture_station_channel";
    case LinkKind247::BackupAgritechRoute:
      return "backup_agritech_route";
    case LinkKind247::AgriculturePermitRoute: return "agriculture_permit_route";
  }
  return "field_access_route";
}

enum class ChannelClass247 {
  FieldVehicle,
  KeeperShuttle,
  SupplyContainer,
  AgritechAccess,
  EmergencyAgricultureVehicle,
  AgricultureTelemetry,
};

inline const char* channel_class_name247(ChannelClass247 channel_class) {
  switch (channel_class) {
    case ChannelClass247::FieldVehicle: return "field_vehicle";
    case ChannelClass247::KeeperShuttle: return "keeper_shuttle";
    case ChannelClass247::SupplyContainer: return "supply_container";
    case ChannelClass247::AgritechAccess: return "agritech_access";
    case ChannelClass247::EmergencyAgricultureVehicle: return "emergency_agriculture_vehicle";
    case ChannelClass247::AgricultureTelemetry: return "agriculture_telemetry";
  }
  return "field_vehicle";
}

enum class AgricultureCategory247 {
  Empty,
  CropProductionCategory,
  PlantProtectionCategory,
  SeedSupplyCategory,
  MachineryOperationCategory,
  LivestockMonitoringCategory,
  CommunityAgricultureCategory,
  UnclassifiedCategory,
};

inline const char* agriculture_category_name247(AgricultureCategory247 agriculture_category) {
  switch (agriculture_category) {
    case AgricultureCategory247::Empty: return "empty";
    case AgricultureCategory247::CropProductionCategory: return "crop_production_category";
    case AgricultureCategory247::PlantProtectionCategory: return "plant_protection_category";
    case AgricultureCategory247::SeedSupplyCategory: return "seed_supply_category";
    case AgricultureCategory247::MachineryOperationCategory: return "machinery_operation_category";
    case AgricultureCategory247::LivestockMonitoringCategory: return "livestock_monitoring_category";
    case AgricultureCategory247::CommunityAgricultureCategory: return "community_agriculture_category";
    case AgricultureCategory247::UnclassifiedCategory: return "unclassified_category";
  }
  return "empty";
}

enum class DiagnosticKind247 {
  DuplicateFacilityId,
  EmptyFacilityName,
  ParameterOutOfRange,
  FacilityKindConflict,
  DuplicateNodeId,
  DuplicateLink,
  TopologyConflict,
  AgritechLossConflict,
  ResourceImbalance,
  DanglingNode,
  IsolatedNode,
  DisconnectedComponent,
  CapacityExceeded,
  BacklogRisk,
  KeeperSaturationRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name247(
    DiagnosticKind247 kind) {
  switch (kind) {
    case DiagnosticKind247::DuplicateFacilityId:
      return "DuplicateFacilityId";
    case DiagnosticKind247::EmptyFacilityName:
      return "EmptyFacilityName";
    case DiagnosticKind247::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind247::FacilityKindConflict:
      return "FacilityKindConflict";
    case DiagnosticKind247::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind247::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind247::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind247::AgritechLossConflict:
      return "AgritechLossConflict";
    case DiagnosticKind247::ResourceImbalance:
      return "ResourceImbalance";
    case DiagnosticKind247::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind247::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind247::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind247::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind247::BacklogRisk:
      return "BacklogRisk";
    case DiagnosticKind247::KeeperSaturationRisk:
      return "KeeperSaturationRisk";
    case DiagnosticKind247::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err247(const char* name,
                          const std::string& detail) {
  return std::string("AgricultureRural247") + name + ":" + detail;
}
inline bool valid_id247(const std::string& id,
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
inline bool blank247(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free247(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp247(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node247 {
  std::string id;
  std::string name;
  NodeKind247 kind = NodeKind247::AgricultureOffice;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t agriculture_readiness_share_milli_permille = 10000;
  std::int64_t agritech_capacity_milli_units_day = 2000000;
  // Signed net resource transfer: positive agriculture_kiosk
  // response or agritech_bank release, negative agriculture_category
  // uptake or agritech_bank filling, zero for
  // passive node kinds.
  std::int64_t net_resource_transfer_milli_units_day = 0;
  // AgritechBank only: assigned keeper never above
  // agritech_bank capacity (CapacityExceeded).
  std::int64_t assigned_keepers_milli_units = 0;
  std::int64_t keeper_capacity_milli_units = 0;
  // Authored agriculture-category definition. Only a agritech_bank
  // or seed_bank authors a non-empty agriculture category;
  // every other node authors empty with zero stage
  // and needs.
  AgricultureCategory247 agriculture_category = AgricultureCategory247::Empty;
  std::int64_t agriculture_stage_milli = 0;
  std::int64_t agritech_need_milli_units_day = 0;
  std::int64_t keeper_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node247& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           agriculture_readiness_share_milli_permille == o.agriculture_readiness_share_milli_permille &&
           agritech_capacity_milli_units_day ==
               o.agritech_capacity_milli_units_day &&
           net_resource_transfer_milli_units_day == o.net_resource_transfer_milli_units_day &&
           assigned_keepers_milli_units ==
               o.assigned_keepers_milli_units &&
           keeper_capacity_milli_units ==
               o.keeper_capacity_milli_units &&
           agriculture_category == o.agriculture_category &&
           agriculture_stage_milli == o.agriculture_stage_milli &&
           agritech_need_milli_units_day ==
               o.agritech_need_milli_units_day &&
           keeper_need_milli_units_day ==
               o.keeper_need_milli_units_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link247 {
  std::string id;
  std::string name;
  LinkKind247 kind = LinkKind247::FieldAccessRoute;
  ChannelClass247 channel_class = ChannelClass247::FieldVehicle;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t leg_count_milli = 2000;
  std::int64_t keeper_capacity_milli_persons = 70000;
  std::int64_t service_radius_milli_km = 35000;
  std::int64_t agritech_loss_share_milli_permille = 20000;
  std::int64_t agritech_transfer_milli_units_day = 1000000;
  std::int64_t agritech_capacity_milli_units_day = 2000000;
  std::int64_t agritech_loss_milli_units_day = 20000;
  bool operator==(const Link247& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           channel_class == o.channel_class && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           leg_count_milli == o.leg_count_milli &&
           keeper_capacity_milli_persons == o.keeper_capacity_milli_persons &&
           service_radius_milli_km == o.service_radius_milli_km &&
           agritech_loss_share_milli_permille == o.agritech_loss_share_milli_permille &&
           agritech_transfer_milli_units_day == o.agritech_transfer_milli_units_day &&
           agritech_capacity_milli_units_day ==
               o.agritech_capacity_milli_units_day &&
           agritech_loss_milli_units_day == o.agritech_loss_milli_units_day;
  }
};

struct Facility247 {
  std::string id;
  std::string name;
  FacilityKind247 kind = FacilityKind247::AgriculturalTechnologyStation;
  std::int64_t service_span_milli_km = 10000;
  std::int64_t site_area_milli_m2 = 5000000;
  std::int64_t response_power_milli_kw = 50000;
  std::int64_t daily_agriculture_demand_milli_units = 60000000;
  // Authored daily capacity, milli units per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_agriculture_capacity_milli_units = 120000000;
  std::int64_t resource_inbound_milli_units_day = 70000000;
  std::int64_t resource_outbound_milli_units_day = 60000000;
  std::int64_t resource_losses_milli_units_day = 10000000;
  std::int64_t availability_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node247> nodes;
  std::vector<Link247> links;
  const Node247* find_node(const std::string& node_id) const {
    for (const Node247& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link247* find_link(
      const std::string& link_id) const {
    for (const Link247& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Facility247& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           service_span_milli_km == o.service_span_milli_km &&
           site_area_milli_m2 == o.site_area_milli_m2 &&
           response_power_milli_kw == o.response_power_milli_kw &&
           daily_agriculture_demand_milli_units ==
               o.daily_agriculture_demand_milli_units &&
           daily_agriculture_capacity_milli_units ==
               o.daily_agriculture_capacity_milli_units &&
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

struct State247 {
  std::size_t capacity = 64;  // authored facility rows
  // Authored node / link bounds per facility.
  std::size_t max_nodes_per_facility = 128;
  std::size_t max_links_per_facility = 256;
  // Authored total-length bound per facility, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_facility = 100000000;
  std::vector<Facility247> facilities;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateFacilityId diagnostic, never used.
  const Facility247* find_facility(const std::string& id) const {
    for (const Facility247& facility : facilities)
      if (facility.id == id) return &facility;
    return nullptr;
  }
  bool operator==(const State247& o) const {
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

inline State247 make_default_state247() { return State247(); }

inline Node247 make_node247(
    const std::string& id, const std::string& name,
    NodeKind247 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t agriculture_readiness_share_milli_permille,
    std::int64_t agritech_capacity_milli_units_day,
    std::int64_t net_resource_transfer_milli_units_day,
    std::int64_t assigned_keepers_milli_units = 0,
    std::int64_t keeper_capacity_milli_units = 0) {
  Node247 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.agriculture_readiness_share_milli_permille = agriculture_readiness_share_milli_permille;
  node.agritech_capacity_milli_units_day = agritech_capacity_milli_units_day;
  node.net_resource_transfer_milli_units_day = net_resource_transfer_milli_units_day;
  node.assigned_keepers_milli_units = assigned_keepers_milli_units;
  node.keeper_capacity_milli_units = keeper_capacity_milli_units;
  if (kind == NodeKind247::AgritechBank ||
      kind == NodeKind247::SeedBank) {
    // Standard agriculture-category definition for a agriculture-bank
    // or transfer-bank authoring node; set_node247
    // authors it atomically when a different agriculture category
    // class is wanted.
    node.agriculture_category = AgricultureCategory247::CropProductionCategory;
    node.agriculture_stage_milli = 3000;
    node.agritech_need_milli_units_day = 5000;
    node.keeper_need_milli_units_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link247 make_link247(
    const std::string& id, const std::string& name,
    LinkKind247 kind, ChannelClass247 channel_class,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t leg_count_milli, std::int64_t keeper_capacity_milli_persons,
    std::int64_t service_radius_milli_km,
    std::int64_t agritech_loss_share_milli_permille,
    std::int64_t agritech_transfer_milli_units_day,
    std::int64_t agritech_capacity_milli_units_day,
    std::int64_t agritech_loss_milli_units_day) {
  Link247 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.channel_class = channel_class;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.leg_count_milli = leg_count_milli;
  link.keeper_capacity_milli_persons = keeper_capacity_milli_persons;
  link.service_radius_milli_km = service_radius_milli_km;
  link.agritech_loss_share_milli_permille = agritech_loss_share_milli_permille;
  link.agritech_transfer_milli_units_day = agritech_transfer_milli_units_day;
  link.agritech_capacity_milli_units_day = agritech_capacity_milli_units_day;
  link.agritech_loss_milli_units_day = agritech_loss_milli_units_day;
  return link;
}

inline Facility247 make_facility247(
    const std::string& id, const std::string& name,
    FacilityKind247 kind, std::int64_t service_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t response_power_milli_kw,
    std::int64_t daily_agriculture_demand_milli_units,
    std::int64_t daily_agriculture_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Facility247 facility;
  facility.id = id;
  facility.name = name;
  facility.kind = kind;
  facility.service_span_milli_km = service_span_milli_km;
  facility.site_area_milli_m2 = site_area_milli_m2;
  facility.response_power_milli_kw = response_power_milli_kw;
  facility.daily_agriculture_demand_milli_units =
      daily_agriculture_demand_milli_units;
  facility.daily_agriculture_capacity_milli_units =
      daily_agriculture_capacity_milli_units;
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
inline std::vector<const Node247*> distinct_nodes247(
    const Facility247& facility) {
  std::vector<const Node247*> out;
  std::set<std::string> seen;
  for (const Node247& node : facility.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link247*> distinct_links247(
    const Facility247& facility) {
  std::vector<const Link247*> out;
  std::set<std::string> seen;
  for (const Link247& link : facility.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree247(const Facility247& facility,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node247* node : distinct_nodes247(facility))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link247* link :
       distinct_links247(facility)) {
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
inline std::size_t component_count247(
    const Facility247& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node247* node : distinct_nodes247(facility))
    node_ids.insert(node->id);
  for (const Link247* link :
       distinct_links247(facility)) {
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

inline std::size_t node_kind_count247(const Facility247& facility,
                                      NodeKind247 kind) {
  std::size_t count = 0;
  for (const Node247* node : distinct_nodes247(facility))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count247(
    const Facility247& facility, LinkKind247 kind) {
  std::size_t count = 0;
  for (const Link247* link :
       distinct_links247(facility))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count247(
    const Facility247& facility) {
  std::set<int> seen;
  for (const Node247* node : distinct_nodes247(facility))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count247(
    const Facility247& facility) {
  std::set<int> seen;
  for (const Link247* link :
       distinct_links247(facility))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_channel_class_count247(
    const Facility247& facility) {
  std::set<int> seen;
  for (const Link247* link :
       distinct_links247(facility))
    seen.insert(static_cast<int>(link->channel_class));
  return seen.size();
}

inline std::int64_t total_length247(
    const Facility247& facility) {
  std::int64_t total = 0;
  for (const Link247* link :
       distinct_links247(facility))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_agritech_transfer247(
    const Facility247& facility) {
  std::int64_t total = 0;
  for (const Link247* link :
       distinct_links247(facility))
    total += link->agritech_transfer_milli_units_day;
  return total;
}

inline std::int64_t total_link_agritech_capacity247(
    const Facility247& facility) {
  std::int64_t total = 0;
  for (const Link247* link :
       distinct_links247(facility))
    total += link->agritech_capacity_milli_units_day;
  return total;
}

// Mean link service radius, milli km; zero with
// no links.
inline std::int64_t mean_service_radius247(
    const Facility247& facility) {
  const std::size_t count = distinct_links247(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link247* link :
       distinct_links247(facility))
    total += link->service_radius_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_leg_count247(
    const Facility247& facility) {
  const std::size_t count = distinct_links247(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link247* link :
       distinct_links247(facility))
    total += link->leg_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// AgricultureCategory inbound minus resource outbound minus resource losses
// losses,
// milli units per day; zero is exact authored
// resource conservation.
inline std::int64_t resource_residual247(
    const Facility247& facility) {
  return facility.resource_inbound_milli_units_day -
         facility.resource_outbound_milli_units_day -
         facility.resource_losses_milli_units_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille247(
    const Facility247& facility) {
  if (facility.daily_agriculture_capacity_milli_units <= 0) return 0;
  return facility.daily_agriculture_demand_milli_units * 1000 /
         facility.daily_agriculture_capacity_milli_units;
}

// Authored agritech_loss at the authored agriculture_office and agritech_loss
// share, milli units/day: agritech_transfer_milli_units_day *
// agritech_loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored agritech_loss is returned so no
// agritech_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_agritech_loss247(const Link247& link) {
  if (link.agritech_transfer_milli_units_day < 0 ||
      link.agritech_transfer_milli_units_day > kMaxLinkTransferMilliUnitsDay247 ||
      link.agritech_loss_share_milli_permille < 0 ||
      link.agritech_loss_share_milli_permille >
          kMaxAgritechLossShareMilliPermille247)
    return link.agritech_loss_milli_units_day;
  return link.agritech_transfer_milli_units_day *
         link.agritech_loss_share_milli_permille / 1000000;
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
inline std::int64_t connectivity_permille247(
    const Facility247& facility) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links247(facility).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count247(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count247(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_channel_class_count247(facility)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count247(facility);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Quality figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t quality_permille247(
    const Facility247& facility) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille247(facility) / 2);
  const std::int64_t score =
      connectivity_permille247(facility) - penalty;
  return score < 0 ? 0 : score;
}

// Mea agriculture stage over distinct agriculture-bank /
// transfer-bank authoring nodes, milli stages; zero
// with no authoring node.
inline std::int64_t mean_agriculture_stage247(
    const Facility247& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node247* node : distinct_nodes247(facility))
    if (node->kind == NodeKind247::AgritechBank ||
        node->kind == NodeKind247::SeedBank) {
      total += node->agriculture_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock agritech need over distinct
// agriculture-bank / transfer-bank authoring nodes, milli
// units/day.
inline std::int64_t total_agritech_need247(
    const Facility247& facility) {
  std::int64_t total = 0;
  for (const Node247* node : distinct_nodes247(facility))
    if (node->kind == NodeKind247::AgritechBank ||
        node->kind == NodeKind247::SeedBank)
      total += node->agritech_need_milli_units_day;
  return total;
}

// Mean keeper need over distinct agriculture-bank /
// transfer-bank authoring nodes, milli units/day;
// zero with no authoring node.
inline std::int64_t mean_keeper_need247(
    const Facility247& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node247* node : distinct_nodes247(facility))
    if (node->kind == NodeKind247::AgritechBank ||
        node->kind == NodeKind247::SeedBank) {
      total += node->keeper_need_milli_units_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state247(const State247& state) {
  if (!state.authored_only)
    return detail::err247("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxFacilitys247)
    return detail::err247(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_facility < 1 ||
      state.max_nodes_per_facility > kMaxNodesPerFacility247)
    return detail::err247(
        "MaxNodesInvalid",
        "max_nodes_per_facility=" +
            std::to_string(state.max_nodes_per_facility));
  if (state.max_links_per_facility < 1 ||
      state.max_links_per_facility >
          kMaxLinksPerFacility247)
    return detail::err247(
        "MaxLinksInvalid",
        "max_links_per_facility=" +
            std::to_string(state.max_links_per_facility));
  if (state.max_total_length_per_facility < 1 ||
      state.max_total_length_per_facility > 4000000000000LL)
    return detail::err247(
        "MaxTotalLengthInvalid",
        "max_total_length_per_facility=" +
            std::to_string(state.max_total_length_per_facility));
  if (state.facilities.size() > kMaxFacilitys247)
    return detail::err247(
        "FacilityCountOverCap",
        "count=" + std::to_string(state.facilities.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Facility247& facility : state.facilities) {
    if (!detail::valid_id247(facility.id, kMaxIdLength247))
      return detail::err247("FacilityIdInvalid",
                            "id=" + facility.id);
    if (facility.name.size() > kMaxNameLength247 ||
        !detail::control_free247(facility.name))
      return detail::err247("FacilityNameInvalid",
                            "id=" + facility.id);
    if (!wide(facility.service_span_milli_km) ||
        !wide(facility.site_area_milli_m2) ||
        !wide(facility.response_power_milli_kw) ||
        !wide(facility.daily_agriculture_demand_milli_units) ||
        !wide(facility.daily_agriculture_capacity_milli_units) ||
        !wide(facility.resource_inbound_milli_units_day) ||
        !wide(facility.resource_outbound_milli_units_day) ||
        !wide(facility.resource_losses_milli_units_day) ||
        !wide(facility.availability_share_milli_permille) ||
        !wide(facility.temperature_milli_c))
      return detail::err247("FacilityParameterInvalid",
                            "id=" + facility.id);
    if (facility.nodes.size() > kMaxNodesPerFacility247)
      return detail::err247(
          "NodeCountOverCap",
          "id=" + facility.id +
              ":count=" + std::to_string(facility.nodes.size()));
    for (const Node247& node : facility.nodes) {
      if (!detail::valid_id247(node.id, kMaxNodeIdLength247))
        return detail::err247(
            "NodeIdInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength247 ||
          !detail::control_free247(node.name))
        return detail::err247(
            "NodeNameInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.agriculture_readiness_share_milli_permille) ||
          !wide(node.agritech_capacity_milli_units_day) ||
          !wide(node.net_resource_transfer_milli_units_day) ||
          !wide(node.assigned_keepers_milli_units) ||
          !wide(node.keeper_capacity_milli_units) ||
          !wide(node.agriculture_stage_milli) ||
          !wide(node.agritech_need_milli_units_day) ||
          !wide(node.keeper_need_milli_units_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err247(
            "NodeParameterInvalid",
            "facility=" + facility.id + ":node=" + node.id);
    }
    if (facility.links.size() > kMaxLinksPerFacility247)
      return detail::err247(
          "LinkCountOverCap",
          "id=" + facility.id + ":count=" +
              std::to_string(facility.links.size()));
    for (const Link247& link : facility.links) {
      if (!detail::valid_id247(link.id, kMaxNodeIdLength247))
        return detail::err247(
            "LinkIdInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength247 ||
          !detail::control_free247(link.name))
        return detail::err247(
            "LinkNameInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (!detail::valid_id247(link.from_node,
                               kMaxNodeIdLength247) ||
          !detail::valid_id247(link.to_node,
                               kMaxNodeIdLength247))
        return detail::err247(
            "LinkNodeInvalid",
            "facility=" + facility.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.leg_count_milli) ||
          !wide(link.keeper_capacity_milli_persons) ||
          !wide(link.service_radius_milli_km) ||
          !wide(link.agritech_loss_share_milli_permille) ||
          !wide(link.agritech_transfer_milli_units_day) ||
          !wide(link.agritech_capacity_milli_units_day) ||
          !wide(link.agritech_loss_milli_units_day))
        return detail::err247(
            "LinkParameterInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic247 {
  DiagnosticKind247 kind =
      DiagnosticKind247::ParameterOutOfRange;
  std::string entity;     // facility / node / link / facilities
  std::string subject;    // facility id (or facilities)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // facility row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic247 make_diagnostic247(
    DiagnosticKind247 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic247 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err247(diagnostic_kind_name247(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain247 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain247> facility_domains247(
    const Facility247& facility) {
  std::vector<ParamDomain247> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain247 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("service_span_milli_km", facility.service_span_milli_km,
      kMinServiceSpanMilliKm247, kMaxServiceSpanMilliKm247);
  add("site_area_milli_m2", facility.site_area_milli_m2,
      1, kMaxSiteAreaMilliM2_247);
  add("response_power_milli_kw", facility.response_power_milli_kw,
      0, kMaxOperatingPowerMilliKw247);
  add("daily_agriculture_demand_milli_units",
      facility.daily_agriculture_demand_milli_units, 0,
      kMaxDailyAgricultureMilliUnits247);
  add("daily_agriculture_capacity_milli_units",
      facility.daily_agriculture_capacity_milli_units, 0,
      kMaxDailyAgricultureMilliUnits247);
  add("resource_inbound_milli_units_day",
      facility.resource_inbound_milli_units_day, 0,
      kMaxAgricultureCategoryMilliUnitsDay247);
  add("resource_outbound_milli_units_day",
      facility.resource_outbound_milli_units_day, 0, kMaxAgricultureCategoryMilliUnitsDay247);
  add("resource_losses_milli_units_day",
      facility.resource_losses_milli_units_day, 0,
      kMaxAgricultureCategoryMilliUnitsDay247);
  add("availability_share_milli_permille",
      facility.availability_share_milli_permille, 0,
      kMaxAvailabilityShareMilliPermille247);
  add("temperature_milli_c", facility.temperature_milli_c,
      kMinTemperatureMilliC247, kMaxTemperatureMilliC247);
  return domains;
}
inline std::vector<ParamDomain247> node_domains247(
    const Node247& node) {
  std::vector<ParamDomain247> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain247 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM247,
      kMaxCoordinateMilliM247);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM247,
      kMaxCoordinateMilliM247);
  add("agriculture_readiness_share_milli_permille",
      node.agriculture_readiness_share_milli_permille,
      kMinAgricultureReadinessShareMilliPermille247,
      kMaxAgricultureReadinessShareMilliPermille247);
  add("agritech_capacity_milli_units_day", node.agritech_capacity_milli_units_day,
      0, kMaxNodeLineCapacityMilliUnitsDay247);
  add("net_resource_transfer_milli_units_day", node.net_resource_transfer_milli_units_day,
      -kMaxNetResourceTransferMilliUnitsDay247, kMaxNetResourceTransferMilliUnitsDay247);
  add("assigned_keepers_milli_units", node.assigned_keepers_milli_units,
      0, kMaxOccupiedKeeperMilliUnits247);
  add("keeper_capacity_milli_units",
      node.keeper_capacity_milli_units, 0,
      kMaxOccupiedKeeperMilliUnits247);
  add("agriculture_stage_milli", node.agriculture_stage_milli, 0,
      kMaxHandlingStageMilli247);
  add("agritech_need_milli_units_day",
      node.agritech_need_milli_units_day, 0,
      kMaxAgritechNeedMilliUnitsDay247);
  add("keeper_need_milli_units_day",
      node.keeper_need_milli_units_day, 0,
      kMaxKeeperNeedMilliUnitsDay247);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC247, kMaxTemperatureMilliC247);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC247, kMaxTemperatureMilliC247);
  return domains;
}
inline std::vector<ParamDomain247> link_domains247(
    const Link247& link) {
  std::vector<ParamDomain247> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain247 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm247);
  add("leg_count_milli", link.leg_count_milli,
      kMinLegCountMilli247, kMaxLegCountMilli247);
  add("keeper_capacity_milli_persons", link.keeper_capacity_milli_persons, kMinKeeperCapacityMilliPersons247,
      kMaxKeeperCapacityMilliPersons247);
  add("service_radius_milli_km", link.service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm247);
  add("agritech_loss_share_milli_permille",
      link.agritech_loss_share_milli_permille, 0,
      kMaxAgritechLossShareMilliPermille247);
  add("agritech_transfer_milli_units_day", link.agritech_transfer_milli_units_day, 0,
      kMaxLinkTransferMilliUnitsDay247);
  add("agritech_capacity_milli_units_day",
      link.agritech_capacity_milli_units_day, 0,
      kMaxLinkTransferMilliUnitsDay247);
  add("agritech_loss_milli_units_day", link.agritech_loss_milli_units_day, 0,
      kMaxAgritechLossMilliUnitsDay247);
  return domains;
}
// First facility_kind rule the facility breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string facility_kind_conflict247(
    const Facility247& facility, std::string* field) {
  const FacilityKindRange247 range =
      facility_kind_range247(facility.kind);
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
inline std::string link_conflict247(
    const Facility247& facility, const Link247& link,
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
  if (link.kind == LinkKind247::AgritechReviewRoute &&
      facility.kind != FacilityKind247::AgriculturalTechnologyStation &&
      facility.kind != FacilityKind247::LivestockVeterinaryStation &&
      facility.kind != FacilityKind247::AgriculturalMachineryStation &&
      facility.kind != FacilityKind247::SeedStation)
    return conflict(
        "kind",
        std::string("kind=agritech_review_route:facility_kind=") +
            facility_kind_name247(facility.kind) +
            ":expected=agricultural_technology_station_or_livestock_veterinary_station_or_"
            "agricultural_machinery_station_or_seed_station");
  if (link.channel_class == ChannelClass247::EmergencyAgricultureVehicle &&
      facility.kind != FacilityKind247::EmergencyAgricultureCenter &&
      facility.kind != FacilityKind247::LivestockVeterinaryStation &&
      facility.kind != FacilityKind247::AgriculturalMachineryStation)
    return conflict(
        "channel_class",
        std::string("channel_class=emergency_agriculture_vehicle:facility_kind=") +
            facility_kind_name247(facility.kind) +
            ":expected=emergency_agriculture_center_or_livestock_veterinary_station_or_"
            "agricultural_machinery_station");
  if (facility.kind == FacilityKind247::EmergencyAgricultureCenter &&
      link.channel_class != ChannelClass247::EmergencyAgricultureVehicle)
    return conflict(
        "channel_class",
        std::string("channel_class=") +
            channel_class_name247(link.channel_class) +
            ":facility_kind=emergency_agriculture_center:expected=emergency_agriculture_vehicle");
  if (facility.kind == FacilityKind247::PlantProtectionStation &&
      link.service_radius_milli_km >
          kMaxPlantProtectionStationServiceRadiusMilliDm247)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=plant_protection_station:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxPlantProtectionStationServiceRadiusMilliDm247));
  if (facility.kind == FacilityKind247::CommunityAgricultureStation &&
      link.service_radius_milli_km >
          kMaxCommunityAgricultureStationServiceRadiusMilliDm247)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=community_agriculture_station:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxCommunityAgricultureStationServiceRadiusMilliDm247));
  if (facility.kind == FacilityKind247::EmergencyAgricultureCenter &&
      link.agritech_loss_share_milli_permille >
          kMaxEmergencyAgricultureCenterAgritechLossShareMilliPermille247)
    return conflict(
        "agritech_loss_share_milli_permille",
        "facility_kind=emergency_agriculture_center:agritech_loss_share_milli_permille=" +
            std::to_string(link.agritech_loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxEmergencyAgricultureCenterAgritechLossShareMilliPermille247));
  if (link.service_radius_milli_km >= 0 &&
      link.service_radius_milli_km <
          facility.service_span_milli_km &&
      facility.service_span_milli_km >=
          kMinServiceSpanMilliKm247 &&
      facility.service_span_milli_km <=
          kMaxServiceSpanMilliKm247)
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
  const Node247* from = facility.find_node(link.from_node);
  const Node247* to = facility.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind247::AgricultureStationChannel &&
        from->kind != NodeKind247::AgritechReviewBench &&
        to->kind != NodeKind247::AgritechReviewBench)
      return conflict(
          "kind",
          "kind=agriculture_station_channel:from_kind=" +
              std::string(node_kind_name247(from->kind)) +
              ":to_kind=" + node_kind_name247(to->kind) +
              ":expected=agritech_review_bench_node_at_an_end");
    if (link.kind == LinkKind247::BackupAgritechRoute &&
        from->kind != NodeKind247::SeedArchiveYard &&
        from->kind != NodeKind247::AgriculturePermitLane &&
        to->kind != NodeKind247::SeedArchiveYard &&
        to->kind != NodeKind247::AgriculturePermitLane)
      return conflict(
          "kind",
          "kind=backup_agritech_route:from_kind=" +
              std::string(node_kind_name247(from->kind)) +
              ":to_kind=" + node_kind_name247(to->kind) +
              ":expected=seed_archive_yard_or_agriculture_permit_lane_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored agritech_loss disagrees with agritech transfer times
// agritech-loss share; empty when it agrees within ten
// percent plus 1000 milli units/day.
inline std::string agritech_loss_conflict247(
    const Link247& link, std::string* field) {
  const std::int64_t expected =
      expected_agritech_loss247(link);
  const std::int64_t tolerance =
      1000 + (expected > 0 ? expected / 10 : 0);
  const std::int64_t delta =
      link.agritech_loss_milli_units_day > expected
          ? link.agritech_loss_milli_units_day - expected
          : expected - link.agritech_loss_milli_units_day;
  if (delta <= tolerance) {
    field->clear();
    return "";
  }
  *field = "agritech_loss_milli_units_day";
  return "agritech_loss_milli_units_day=" +
         std::to_string(link.agritech_loss_milli_units_day) +
         ":load_times_agritech_loss_share=" +
         std::to_string(expected) +
         ":tolerance=" + std::to_string(tolerance);
}
inline std::string link_signature247(
    const Link247& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name247(link.kind) + "|" +
         channel_class_name247(link.channel_class) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.leg_count_milli) + "|" +
         std::to_string(link.keeper_capacity_milli_persons) + "|" +
         std::to_string(link.service_radius_milli_km) + "|" +
         std::to_string(link.agritech_loss_share_milli_permille) + "|" +
         std::to_string(link.agritech_transfer_milli_units_day) + "|" +
         std::to_string(link.agritech_capacity_milli_units_day) + "|" +
         std::to_string(link.agritech_loss_milli_units_day);
}
}  // namespace detail

inline std::vector<Diagnostic247> diagnostics247(
    const State247& state) {
  std::vector<Diagnostic247> out;
  if (state.facilities.size() > state.capacity) {
    out.push_back(detail::make_diagnostic247(
        DiagnosticKind247::CapacityExceeded, "facilities",
        "facilities", "capacity", state.facilities.size(), 0,
        "facilities=" + std::to_string(state.facilities.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility247& facility = state.facilities[i];
    if (!seen_facilities.insert(facility.id).second) {
      out.push_back(detail::make_diagnostic247(
          DiagnosticKind247::DuplicateFacilityId, "facility",
          facility.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank247(facility.name)) {
      out.push_back(detail::make_diagnostic247(
          DiagnosticKind247::EmptyFacilityName, "facility",
          facility.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain247& domain :
         detail::facility_domains247(facility)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic247(
          DiagnosticKind247::ParameterOutOfRange, "facility",
          facility.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::facility_kind_conflict247(facility, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic247(
          DiagnosticKind247::FacilityKindConflict, "facility",
          facility.id, conflict_field, i, 0,
          std::string("facility_kind=") +
              facility_kind_name247(facility.kind) + ":" +
              conflict));
    }
    if (resource_residual247(facility) != 0) {
      out.push_back(detail::make_diagnostic247(
          DiagnosticKind247::ResourceImbalance, "facility",
          facility.id, "resource_inbound_milli_units_day", i, 0,
          "resource_inbound_milli_units_day=" +
              std::to_string(facility.resource_inbound_milli_units_day) +
              ":resource_outbound_milli_units_day=" +
              std::to_string(facility.resource_outbound_milli_units_day) +
              ":resource_losses_milli_units_day=" +
              std::to_string(
                  facility.resource_losses_milli_units_day) +
              ":residual=" +
              std::to_string(resource_residual247(facility)) +
              ":expected=resource_inbound_equals_outbound_plus_losses"));
    }
    if (facility.daily_agriculture_demand_milli_units >
        facility.daily_agriculture_capacity_milli_units) {
      out.push_back(detail::make_diagnostic247(
          DiagnosticKind247::CapacityExceeded, "facility",
          facility.id, "daily_agriculture_capacity_milli_units", i, 0,
          "daily_agriculture_demand_milli_units=" +
              std::to_string(
                  facility.daily_agriculture_demand_milli_units) +
              ":daily_agriculture_capacity_milli_units=" +
              std::to_string(
                  facility.daily_agriculture_capacity_milli_units)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node247& node : facility.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node247& node = facility.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::DuplicateNodeId, "node",
            facility.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain247& domain :
           detail::node_domains247(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::ParameterOutOfRange, "node",
            facility.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree247(facility, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::IsolatedNode, "node", facility.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name247(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind247::FieldGate &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=field_gate:degree=" +
                std::to_string(degree) +
                ":expected=field_gate_degree_one"));
      } else if (node.kind == NodeKind247::AgricultureOffice &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=agriculture_office:degree=" +
                std::to_string(degree) +
                ":expected=agritech_degree_at_least_two"));
      }
      // Net resource transfer sign must agree with the node kind:
      // agriculture_kiosk >= 0, seed_bank <= 0, passive
      // exactly 0, agritech_bank either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind247::AgricultureKiosk &&
          node.kind != NodeKind247::SeedBank &&
          node.kind != NodeKind247::AgritechBank;
      if ((node.kind == NodeKind247::AgricultureKiosk &&
           node.net_resource_transfer_milli_units_day < 0) ||
          (node.kind == NodeKind247::SeedBank &&
           node.net_resource_transfer_milli_units_day > 0) ||
          (passive && node.net_resource_transfer_milli_units_day != 0)) {
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::TopologyConflict, "node",
            facility.id, node.id + ":net_resource_transfer_milli_units_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name247(node.kind) +
                ":net_resource_transfer_milli_units_day=" +
                std::to_string(node.net_resource_transfer_milli_units_day) +
                ":expected=net_transfer_sign_matches_kind"));
      }
      if (node.net_resource_transfer_milli_units_day >
              node.agritech_capacity_milli_units_day ||
          node.net_resource_transfer_milli_units_day <
              -node.agritech_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::CapacityExceeded, "node",
            facility.id, node.id + ":agritech_capacity_milli_units_day",
            i, s,
            "node=" + node.id + ":net_resource_transfer_milli_units_day=" +
                std::to_string(node.net_resource_transfer_milli_units_day) +
                ":agritech_capacity_milli_units_day=" +
                std::to_string(node.agritech_capacity_milli_units_day)));
      }
      if (node.kind != NodeKind247::AgritechBank &&
          (node.assigned_keepers_milli_units != 0 ||
           node.keeper_capacity_milli_units != 0)) {
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::TopologyConflict, "node",
            facility.id, node.id + ":assigned_keepers_milli_units",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name247(node.kind) +
                ":assigned_keepers_milli_units=" +
                std::to_string(node.assigned_keepers_milli_units) +
                ":keeper_capacity_milli_units=" +
                std::to_string(
                    node.keeper_capacity_milli_units) +
                ":expected=agritech_bank_node_only"));
      }
      if (node.kind == NodeKind247::AgritechBank &&
          node.net_resource_transfer_milli_units_day != 0 &&
          node.keeper_capacity_milli_units == 0) {
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::TopologyConflict, "node",
            facility.id, node.id + ":keeper_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":kind=agritech_bank:net_resource_transfer_milli_units_day=" +
                std::to_string(node.net_resource_transfer_milli_units_day) +
                ":keeper_capacity_milli_units=0"
                ":expected=keeper_capacity_for_net_transfer"));
      }
      if (node.assigned_keepers_milli_units >
          node.keeper_capacity_milli_units) {
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::CapacityExceeded, "node",
            facility.id, node.id + ":keeper_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":assigned_keepers_milli_units=" +
                std::to_string(node.assigned_keepers_milli_units) +
                ":keeper_capacity_milli_units=" +
                std::to_string(
                    node.keeper_capacity_milli_units)));
      }
      // AgricultureCategory definition agreement, backlog,
      // keeper_saturation and temperature window. Only
      // agritech_bank / seed_bank author a agriculture category.
      const bool authoring =
          node.kind == NodeKind247::AgritechBank ||
          node.kind == NodeKind247::SeedBank;
      if ((authoring && node.agriculture_category == AgricultureCategory247::Empty) ||
          (!authoring && node.agriculture_category != AgricultureCategory247::Empty) ||
          (authoring &&
           (node.agriculture_stage_milli < 1000 ||
            node.agritech_need_milli_units_day <= 0 ||
            node.keeper_need_milli_units_day <= 0)) ||
          (!authoring &&
           (node.agriculture_stage_milli != 0 ||
            node.agritech_need_milli_units_day != 0 ||
            node.keeper_need_milli_units_day != 0))) {
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::TopologyConflict, "node",
            facility.id, node.id + ":agriculture_category", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name247(node.kind) +
                ":agriculture_category=" + agriculture_category_name247(node.agriculture_category) +
                ":agriculture_stage_milli=" +
                std::to_string(node.agriculture_stage_milli) +
                ":agritech_need_milli_units_day=" +
                std::to_string(
                    node.agritech_need_milli_units_day) +
                ":keeper_need_milli_units_day=" +
                std::to_string(
                    node.keeper_need_milli_units_day) +
                ":expected=agriculture_category_definition_matches_kind"));
      }
      if (authoring && node.agriculture_category != AgricultureCategory247::Empty &&
          node.agritech_need_milli_units_day > 0 &&
          node.agriculture_readiness_share_milli_permille <
              node.agritech_need_milli_units_day *
                  kBacklogPerAgritechNeed247) {
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::BacklogRisk, "node", facility.id,
            node.id + ":agriculture_readiness_share_milli_permille", i, s,
            "node=" + node.id +
                ":agriculture_category=" + agriculture_category_name247(node.agriculture_category) +
                ":agriculture_readiness_share_milli_permille=" +
                std::to_string(
                    node.agriculture_readiness_share_milli_permille) +
                ":agritech_need_milli_units_day=" +
                std::to_string(
                    node.agritech_need_milli_units_day) +
                ":expected=agriculture_readiness_share_at_least_twenty_per_"
                "agritech_need"));
      }
      // KeeperSaturation: assigned keepers above 900 permille
      // of keeper capacity; plant_protection_category agriculture_category and
      // emergency_agriculture_center facilities are exempt.
      if (node.kind == NodeKind247::AgritechBank &&
          node.agriculture_category != AgricultureCategory247::Empty &&
          node.agriculture_category != AgricultureCategory247::PlantProtectionCategory &&
          facility.kind != FacilityKind247::EmergencyAgricultureCenter &&
          node.keeper_capacity_milli_units > 0 &&
          node.assigned_keepers_milli_units * 1000 >
              kKeeperSaturationOccupancyPermille247 *
                  node.keeper_capacity_milli_units) {
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::KeeperSaturationRisk, "node", facility.id,
            node.id + ":assigned_keepers_milli_units", i, s,
            "node=" + node.id +
                ":agriculture_category=" + agriculture_category_name247(node.agriculture_category) +
                ":assigned_keepers_milli_units=" +
                std::to_string(node.assigned_keepers_milli_units) +
                ":keeper_capacity_milli_units=" +
                std::to_string(
                    node.keeper_capacity_milli_units) +
                ":expected=stored_at_most_900_permille_of_"
                "keeper_capacity_or_plant_protection_category_or_"
                "emergency_agriculture_center_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (authoring && node.agriculture_category != AgricultureCategory247::Empty &&
           (facility.temperature_milli_c <
                node.temp_min_milli_c ||
            facility.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::TemperatureConflict, "node",
            facility.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":agriculture_category=" + agriculture_category_name247(node.agriculture_category) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":facility_temperature_milli_c=" +
                std::to_string(facility.temperature_milli_c) +
                ":expected=ambient_inside_agriculture_category_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link247& link = facility.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::DuplicateLink, "link",
            facility.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature247(link))
               .second) {
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::DuplicateLink, "link",
            facility.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain247& domain :
           detail::link_domains247(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::ParameterOutOfRange, "link",
            facility.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict247(facility, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::TopologyConflict, "link",
            facility.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::agritech_loss_conflict247(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::AgritechLossConflict, "link",
            facility.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.agritech_transfer_milli_units_day >
          link.agritech_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::CapacityExceeded, "link",
            facility.id,
            link.id + ":agritech_capacity_milli_units_day", i, s,
            "link=" + link.id +
                ":agritech_transfer_milli_units_day=" +
                std::to_string(link.agritech_transfer_milli_units_day) +
                ":agritech_capacity_milli_units_day=" +
                std::to_string(
                    link.agritech_capacity_milli_units_day)));
      }
      const bool from_missing =
          node_ids.find(link.from_node) == node_ids.end();
      const bool to_missing =
          node_ids.find(link.to_node) == node_ids.end();
      if (from_missing || to_missing) {
        out.push_back(detail::make_diagnostic247(
            DiagnosticKind247::DanglingNode, "link",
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
    const std::size_t components = component_count247(facility);
    if (components > 1) {
      out.push_back(detail::make_diagnostic247(
          DiagnosticKind247::DisconnectedComponent, "facility",
          facility.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (facility.nodes.size() > state.max_nodes_per_facility) {
      out.push_back(detail::make_diagnostic247(
          DiagnosticKind247::CapacityExceeded, "facility",
          facility.id, "nodes", i, facility.nodes.size(),
          "nodes=" + std::to_string(facility.nodes.size()) +
              ":max_nodes_per_facility=" +
              std::to_string(state.max_nodes_per_facility)));
    }
    if (facility.links.size() >
        state.max_links_per_facility) {
      out.push_back(detail::make_diagnostic247(
          DiagnosticKind247::CapacityExceeded, "facility",
          facility.id, "links", i, facility.links.size(),
          "links=" +
              std::to_string(facility.links.size()) +
              ":max_links_per_facility=" +
              std::to_string(state.max_links_per_facility)));
    }
    const std::int64_t total = total_length247(facility);
    if (total > state.max_total_length_per_facility) {
      out.push_back(detail::make_diagnostic247(
          DiagnosticKind247::CapacityExceeded, "facility",
          facility.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_facility=" +
              std::to_string(state.max_total_length_per_facility)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count247(const State247& state) {
  return diagnostics247(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, facility_kind conflict, agriculture_office imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason247(
    const State247& state, const std::string& facility_id) {
  std::size_t rows = 0;
  for (const Facility247& row : state.facilities)
    if (row.id == facility_id) ++rows;
  if (rows > 1) return "DuplicateFacilityId";
  for (const Diagnostic247& diagnostic :
       diagnostics247(state)) {
    if (diagnostic.subject != facility_id) continue;
    if (diagnostic.kind == DiagnosticKind247::EmptyFacilityName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind247::DuplicateFacilityId)
      continue;
    return diagnostic_kind_name247(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct FacilityEvaluation247 {
  std::string facility_id;
  bool known = false;
  bool withheld = true;
  FacilityKind247 kind = FacilityKind247::AgriculturalTechnologyStation;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t agritech_count = 0;
  std::size_t agriculture_kiosk_count = 0;
  std::size_t seed_bank_count = 0;
  std::size_t agritech_bank_count = 0;
  std::int64_t total_net_resource_transfer_milli_units_day = 0;
  std::int64_t total_assigned_keepers_milli_units = 0;
  std::int64_t total_keeper_capacity_milli_units = 0;
  std::int64_t keeper_fill_permille = 0;
  std::int64_t mean_agriculture_stage_milli = 0;
  std::int64_t total_agritech_need_milli_units_day = 0;
  std::int64_t mean_keeper_need_milli_units_day = 0;
  std::size_t distinct_node_kind_count = 0;
  std::size_t distinct_link_kind_count = 0;
  std::size_t distinct_channel_class_count = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_link_agritech_transfer_milli_units_day = 0;
  std::int64_t total_link_agritech_capacity_milli_units_day = 0;
  std::int64_t mean_service_radius_milli_km = 0;
  std::int64_t mean_leg_count_milli = 0;
  std::int64_t resource_residual_milli_units_day = 0;
  std::int64_t demand_ratio_permille = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t quality_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline FacilityEvaluation247 evaluate_facility247(
    const State247& state, const std::string& facility_id) {
  FacilityEvaluation247 evaluation;
  evaluation.facility_id = facility_id;
  const Facility247* facility = state.find_facility(facility_id);
  if (facility == nullptr) {
    evaluation.status = detail::err247(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=UnknownFacility");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = facility->kind;
  evaluation.node_count = distinct_nodes247(*facility).size();
  evaluation.link_count =
      distinct_links247(*facility).size();
  evaluation.component_count = component_count247(*facility);
  evaluation.agritech_count =
      node_kind_count247(*facility, NodeKind247::AgricultureOffice);
  evaluation.agriculture_kiosk_count =
      node_kind_count247(*facility, NodeKind247::AgricultureKiosk);
  evaluation.seed_bank_count =
      node_kind_count247(*facility, NodeKind247::SeedBank);
  evaluation.agritech_bank_count =
      node_kind_count247(*facility, NodeKind247::AgritechBank);
  for (const Node247* node : distinct_nodes247(*facility)) {
    evaluation.total_net_resource_transfer_milli_units_day +=
        node->net_resource_transfer_milli_units_day;
    evaluation.total_assigned_keepers_milli_units +=
        node->assigned_keepers_milli_units;
    evaluation.total_keeper_capacity_milli_units +=
        node->keeper_capacity_milli_units;
  }
  if (evaluation.total_keeper_capacity_milli_units > 0)
    evaluation.keeper_fill_permille =
        evaluation.total_assigned_keepers_milli_units * 1000 /
        evaluation.total_keeper_capacity_milli_units;
  evaluation.mean_agriculture_stage_milli =
      mean_agriculture_stage247(*facility);
  evaluation.total_agritech_need_milli_units_day =
      total_agritech_need247(*facility);
  evaluation.mean_keeper_need_milli_units_day =
      mean_keeper_need247(*facility);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count247(*facility);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count247(*facility);
  evaluation.distinct_channel_class_count =
      distinct_channel_class_count247(*facility);
  evaluation.total_length_milli_km = total_length247(*facility);
  evaluation.total_link_agritech_transfer_milli_units_day =
      total_link_agritech_transfer247(*facility);
  evaluation.total_link_agritech_capacity_milli_units_day =
      total_link_agritech_capacity247(*facility);
  evaluation.mean_service_radius_milli_km =
      mean_service_radius247(*facility);
  evaluation.mean_leg_count_milli =
      mean_leg_count247(*facility);
  evaluation.resource_residual_milli_units_day =
      resource_residual247(*facility);
  evaluation.demand_ratio_permille =
      demand_ratio_permille247(*facility);
  evaluation.connectivity_permille =
      connectivity_permille247(*facility);
  evaluation.quality_permille = quality_permille247(*facility);
  const std::string reason =
      detail::withheld_reason247(state, facility_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err247(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct FacilityRow247 {
  std::string facility_id;
  std::string name;
  std::string kind;
  std::int64_t site_area_milli_m2 = 0;
  std::int64_t response_power_milli_kw = 0;
  std::int64_t daily_agriculture_demand_milli_units = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t seed_bank_count = 0;
  std::int64_t mean_agriculture_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<FacilityRow247> facility_rows247(
    const State247& state) {
  const std::vector<Diagnostic247> diagnostics =
      diagnostics247(state);
  std::vector<FacilityRow247> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility247& facility = state.facilities[i];
    FacilityRow247 row;
    row.facility_id = facility.id;
    row.name = facility.name;
    row.kind = facility_kind_name247(facility.kind);
    row.site_area_milli_m2 = facility.site_area_milli_m2;
    row.response_power_milli_kw = facility.response_power_milli_kw;
    row.daily_agriculture_demand_milli_units =
        facility.daily_agriculture_demand_milli_units;
    row.node_count = distinct_nodes247(facility).size();
    row.link_count = distinct_links247(facility).size();
    row.seed_bank_count =
        node_kind_count247(facility, NodeKind247::SeedBank);
    row.mean_agriculture_stage_milli =
        mean_agriculture_stage247(facility);
    row.connectivity_permille =
        connectivity_permille247(facility);
    row.demand_ratio_permille =
        demand_ratio_permille247(facility);
    row.status = "ok";
    for (const Diagnostic247& diagnostic : diagnostics) {
      if (diagnostic.subject == facility.id &&
          diagnostic.index == i &&
          diagnostic.entity != "facilities") {
        row.status = diagnostic_kind_name247(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(facility.id).second && row.status == "ok")
      row.status = "DuplicateFacilityId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow247 {
  std::string facility_id;
  std::string link_id;
  std::string kind;
  std::string channel_class;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 0;
  std::int64_t service_radius_milli_km = 0;
  std::int64_t agritech_transfer_milli_units_day = 0;
  std::string status;
};

inline std::vector<LinkRow247> link_rows247(
    const State247& state) {
  const std::vector<Diagnostic247> diagnostics =
      diagnostics247(state);
  std::vector<LinkRow247> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility247& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link247& link = facility.links[s];
      LinkRow247 row;
      row.facility_id = facility.id;
      row.link_id = link.id;
      row.kind = link_kind_name247(link.kind);
      row.channel_class = channel_class_name247(link.channel_class);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.service_radius_milli_km = link.service_radius_milli_km;
      row.agritech_transfer_milli_units_day = link.agritech_transfer_milli_units_day;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic247& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name247(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow247 {
  std::string facility_id;
  std::string node_id;
  std::string kind;
  std::string agriculture_category;
  std::int64_t agriculture_stage_milli = 0;
  std::int64_t agriculture_readiness_share_milli_permille = 0;
  std::int64_t agritech_need_milli_units_day = 0;
  std::int64_t keeper_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow247> node_rows247(
    const State247& state) {
  const std::vector<Diagnostic247> diagnostics =
      diagnostics247(state);
  std::vector<NodeRow247> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility247& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node247& node = facility.nodes[s];
      NodeRow247 row;
      row.facility_id = facility.id;
      row.node_id = node.id;
      row.kind = node_kind_name247(node.kind);
      row.agriculture_category = agriculture_category_name247(node.agriculture_category);
      row.agriculture_stage_milli = node.agriculture_stage_milli;
      row.agriculture_readiness_share_milli_permille =
          node.agriculture_readiness_share_milli_permille;
      row.agritech_need_milli_units_day =
          node.agritech_need_milli_units_day;
      row.keeper_need_milli_units_day =
          node.keeper_need_milli_units_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic247& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name247(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary247 {
  std::size_t facility_count = 0;
  std::size_t distinct_facility_count = 0;
  std::size_t node_count = 0;     // distinct facilities/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct facilities (a
  // withheld facility still contributes its authored
  // numbers here, as in road167; the per-facility
  // evaluation is what withholds).
  std::int64_t total_daily_agriculture_demand_milli_units = 0;
  std::int64_t mean_daily_agriculture_demand_milli_units = 0;
  std::int64_t total_site_area_milli_m2 = 0;
  std::int64_t mean_site_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_resource_outbound_milli_units_day = 0;
  std::int64_t total_resource_inbound_milli_units_day = 0;
  std::int64_t total_resource_losses_milli_units_day = 0;
  std::int64_t total_assigned_keepers_milli_units = 0;
  std::int64_t total_keeper_capacity_milli_units = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t seed_bank_count = 0;
  std::size_t agritech_bank_count = 0;
  std::int64_t mean_agriculture_stage_milli = 0;
  std::int64_t total_agritech_need_milli_units_day = 0;
  std::size_t withheld_facility_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t facility_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary247 summary247(const State247& state) {
  Summary247 summary;
  summary.facility_count = state.facilities.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t agriculture_stage_sum = 0;
  std::set<std::string> seen;
  for (const Facility247& facility : state.facilities) {
    if (!seen.insert(facility.id).second) continue;
    ++summary.distinct_facility_count;
    summary.node_count += distinct_nodes247(facility).size();
    summary.link_count +=
        distinct_links247(facility).size();
    summary.total_daily_agriculture_demand_milli_units +=
        facility.daily_agriculture_demand_milli_units;
    summary.total_site_area_milli_m2 +=
        facility.site_area_milli_m2;
    summary.total_length_milli_km += total_length247(facility);
    summary.total_resource_outbound_milli_units_day +=
        facility.resource_outbound_milli_units_day;
    summary.total_resource_inbound_milli_units_day +=
        facility.resource_inbound_milli_units_day;
    summary.total_resource_losses_milli_units_day +=
        facility.resource_losses_milli_units_day;
    for (const Node247* node : distinct_nodes247(facility)) {
      summary.total_assigned_keepers_milli_units +=
          node->assigned_keepers_milli_units;
      summary.total_keeper_capacity_milli_units +=
          node->keeper_capacity_milli_units;
    }
    temperature_sum += facility.temperature_milli_c;
    connectivity_sum += connectivity_permille247(facility);
    summary.seed_bank_count +=
        node_kind_count247(facility, NodeKind247::SeedBank);
    summary.agritech_bank_count +=
        node_kind_count247(facility, NodeKind247::AgritechBank);
    summary.total_agritech_need_milli_units_day +=
        total_agritech_need247(facility);
    for (const Node247* node : distinct_nodes247(facility))
      if (node->kind == NodeKind247::AgritechBank ||
          node->kind == NodeKind247::SeedBank)
        agriculture_stage_sum += node->agriculture_stage_milli;
    if (evaluate_facility247(state, facility.id).withheld)
      ++summary.withheld_facility_count;
  }
  if (summary.distinct_facility_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_facility_count);
    summary.mean_daily_agriculture_demand_milli_units =
        summary.total_daily_agriculture_demand_milli_units / distinct;
    summary.mean_site_area_milli_m2 =
        summary.total_site_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.agritech_bank_count +
          summary.seed_bank_count >
      0)
    summary.mean_agriculture_stage_milli =
        agriculture_stage_sum /
        static_cast<std::int64_t>(summary.agritech_bank_count +
                                  summary.seed_bank_count);
  const std::vector<Diagnostic247> diagnostics =
      diagnostics247(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic247& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind247::CapacityExceeded)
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
// on its first agriculture link (ParameterOutOfRange);
// categoryless_livestock_veterinary_station authors an availability
// share under the livestock_veterinary_station window
// (FacilityKindConflict); imbalanced_agricultural_technology_station
// authors resource inbound above resource outbound
// plus resource losses (ResourceImbalance);
// dangling_agricultural_technology_station authors a agriculture link
// into a node that does not
// exist (DanglingNode); disconnected_agricultural_technology_station
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_agriculture_rural_bureau row stands last
// (DuplicateFacilityId). north_agriculture_rural_bureau,
// district_agricultural_technology_station, remote_livestock_veterinary_station,
// ridge_agricultural_machinery_station and emergency_agriculture_center_site are clean.
// Known total daily agriculture demand 380000000
// milli units, mean daily agriculture demand 38000000,
// total site area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct facilities; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the availability share
// into the livestock_veterinary_station window, rebalances
// resource outbound to resource inbound minus resource losses
// losses, repoints the dangling agriculture_permit_route at
// the agriculture_kiosk node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten facilities, 60 nodes, 51 links,
// total length 219001 milli km, total
// resource outbound 390000000 milli units per day,
// mean connectivity 856 permille.
inline State247 make_demo_state247() {
  State247 state;
  state.capacity = 64;
  state.max_nodes_per_facility = 128;
  state.max_links_per_facility = 256;
  state.max_total_length_per_facility = 100000000;

  // Standard six-node / five-link facility:
  // agriculture_kiosk, agriculture_permit_lane, agritech_review_bench,
  // seed_bank, agritech_bank (crop_production_category agriculture_category,
  // established agriculture stage),
  // agritech_bank and field_gate nodes; field_access_route,
  // agriculture_station_channel, agritech_review_route (field_access_route outside
  // agritech_review_route facility kinds), connector and
  // agriculture links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, FacilityKind247 kind,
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
    Facility247 facility = make_facility247(
        id, id, kind, service_span, area, response_power, demand,
        capacity, inbound, resource_outbound, resource_losses, availability_window,
        temperature);
    const bool agritech_review_route_ok =
        kind == FacilityKind247::AgriculturalTechnologyStation ||
        kind == FacilityKind247::LivestockVeterinaryStation ||
        kind == FacilityKind247::AgriculturalMachineryStation ||
        kind == FacilityKind247::SeedStation;
    const bool emergency_agriculture_center = kind == FacilityKind247::EmergencyAgricultureCenter;
    const std::int64_t share = emergency_agriculture_center ? 10000 : 20000;
    const std::int64_t agritech_loss = 1000000 * share / 1000000;
    const ChannelClass247 main_channel_class =
        emergency_agriculture_center ? ChannelClass247::EmergencyAgricultureVehicle
             : (kind == FacilityKind247::AgricultureRuralBureau
                    ? ChannelClass247::SupplyContainer
                    : ChannelClass247::FieldVehicle);
    const ChannelClass247 connector_channel_class =
        emergency_agriculture_center ? ChannelClass247::EmergencyAgricultureVehicle : ChannelClass247::SupplyContainer;
    facility.nodes.push_back(make_node247(
        "agriculture_kiosk_node", "AgricultureKiosk", NodeKind247::AgricultureKiosk,
        -12000000, 0, service_span, 5000000, 4000000));
    facility.nodes.push_back(make_node247(
        "agriculture_permit_lane_node", "AgriculturePermitLane", NodeKind247::AgriculturePermitLane,
        -4000000, 0, service_span, 6000000, 0));
    facility.nodes.push_back(make_node247(
        "agritech_review_bench_node", "AgritechReviewBench",
        NodeKind247::AgritechReviewBench, 0, 0, service_span, 4000000, 0));
    facility.nodes.push_back(make_node247(
        "seed_bank", "SeedBank", NodeKind247::SeedBank, 6000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node247(
        "agritech_bank_node", "AgritechBank", NodeKind247::AgritechBank,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    facility.nodes.push_back(make_node247(
        "field_gate_node", "FieldGate", NodeKind247::FieldGate, 10000000,
        0, service_span, 1000000, 0));
    facility.links.push_back(make_link247(
        "inbound_resource", "Inbound resource route", LinkKind247::FieldAccessRoute,
        main_channel_class, "agriculture_kiosk_node", "agriculture_permit_lane_node", 12000, 2000,
        70000, service_span, share, 1000000, 2000000, agritech_loss));
    facility.links.push_back(make_link247(
        "agriculture_station_channel", "Access link",
        LinkKind247::AgricultureStationChannel,
        emergency_agriculture_center ? ChannelClass247::EmergencyAgricultureVehicle : ChannelClass247::KeeperShuttle,
        "agriculture_permit_lane_node", "agritech_review_bench_node", 2000, 2000, 70000, service_span,
        share, 1000000, 2000000, agritech_loss));
    facility.links.push_back(make_link247(
        "seed_bank_feed", "SeedBank feed",
        agritech_review_route_ok ? LinkKind247::AgritechReviewRoute : LinkKind247::FieldAccessRoute,
        main_channel_class, "agritech_review_bench_node", "seed_bank", 5000, 2000,
        70000, service_span, share, 1000000, 2000000, agritech_loss));
    facility.links.push_back(make_link247(
        "agritech_bank_tie", "AgritechBank connector", LinkKind247::AgricultureConnector,
        connector_channel_class, "agriculture_permit_lane_node", "agritech_bank_node", 3000, 2000,
        70000, service_span, share, 1000000, 2000000, agritech_loss));
    facility.links.push_back(make_link247(
        "field_gate_agriculture_permit_route", "FieldGate agriculture link", LinkKind247::AgriculturePermitRoute,
        emergency_agriculture_center ? ChannelClass247::EmergencyAgricultureVehicle
             : (kind == FacilityKind247::AgricultureRuralBureau
                    ? ChannelClass247::AgritechAccess
                    : ChannelClass247::FieldVehicle),
        "seed_bank", "field_gate_node", 1000, 2000, 70000, service_span,
        share, 1000000, 2000000, agritech_loss));
    return facility;
  };

  Facility247 north = standard(
      "north_agriculture_rural_bureau", FacilityKind247::AgricultureRuralBureau, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Facility247 city = standard(
      "district_agricultural_technology_station", FacilityKind247::AgriculturalTechnologyStation, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Facility247 harbor = standard(
      "remote_livestock_veterinary_station", FacilityKind247::LivestockVeterinaryStation, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Facility247 ridge = standard(
      "ridge_agricultural_machinery_station", FacilityKind247::AgriculturalMachineryStation, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Facility247 emergency_agriculture_center_site = standard(
      "emergency_agriculture_center_site", FacilityKind247::EmergencyAgricultureCenter, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Facility247 broken = standard(
      "broken_main", FacilityKind247::AgriculturalTechnologyStation, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Facility247 categoryless = standard(
      "categoryless_livestock_veterinary_station", FacilityKind247::LivestockVeterinaryStation, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Facility247 imbalanced = standard(
      "imbalanced_agricultural_technology_station", FacilityKind247::AgriculturalTechnologyStation,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Facility247 dangling = standard(
      "dangling_agricultural_technology_station", FacilityKind247::AgriculturalTechnologyStation,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link247(
      "ghost_agriculture_permit_route", "Ghost agriculture link", LinkKind247::AgriculturePermitRoute,
      ChannelClass247::FieldVehicle, "agriculture_permit_lane_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Facility247 split = standard(
      "disconnected_agricultural_technology_station", FacilityKind247::AgriculturalTechnologyStation,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: agriculture_kiosk/agriculture_permit_lane/agritech_review_bench and
  // seed_bank/agritech_bank/field_gate (the
  // dangling facility carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "seed_bank";
  split.links[2].to_node = "agritech_bank_node";
  split.links[3].from_node = "agritech_bank_node";
  split.links[3].to_node = "field_gate_node";

  state.facilities.push_back(north);
  state.facilities.push_back(city);
  state.facilities.push_back(harbor);
  state.facilities.push_back(ridge);
  state.facilities.push_back(emergency_agriculture_center_site);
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
inline bool safe_byte247(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text247(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte247(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text247(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte247(static_cast<unsigned char>(c)))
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
    if (safe_byte247(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines247(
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
inline std::vector<std::string> split_fields247(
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
inline bool field_value247(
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
inline bool parse_u64_247(const std::string& text,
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
inline bool parse_i64_247(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_247(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag247(const std::string& text, bool* out) {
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
inline std::string malformed247(const std::string& where) {
  return err247("Malformed", where);
}
inline bool facility_kind_from247(const std::string& name,
                             FacilityKind247* out) {
  const FacilityKind247 all[] = {
      FacilityKind247::AgricultureRuralBureau,   FacilityKind247::AgriculturalTechnologyStation,
      FacilityKind247::LivestockVeterinaryStation, FacilityKind247::PlantProtectionStation,
      FacilityKind247::AgriculturalMachineryStation,     FacilityKind247::SeedStation,
      FacilityKind247::EmergencyAgricultureCenter,    FacilityKind247::CommunityAgricultureStation};
  for (FacilityKind247 value : all)
    if (name == facility_kind_name247(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from247(const std::string& name,
                              NodeKind247* out) {
  const NodeKind247 all[] = {
      NodeKind247::AgricultureOffice,    NodeKind247::FieldGate,
      NodeKind247::AgritechReviewBench,      NodeKind247::SeedArchiveYard,
      NodeKind247::AgriculturePermitLane, NodeKind247::AgricultureKiosk,
      NodeKind247::SeedBank,      NodeKind247::AgritechBank};
  for (NodeKind247 value : all)
    if (name == node_kind_name247(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from247(const std::string& name,
                                 LinkKind247* out) {
  const LinkKind247 all[] = {
      LinkKind247::FieldAccessRoute, LinkKind247::AgritechReviewRoute,
      LinkKind247::AgricultureConnector, LinkKind247::AgricultureStationChannel,
      LinkKind247::BackupAgritechRoute,   LinkKind247::AgriculturePermitRoute};
  for (LinkKind247 value : all)
    if (name == link_kind_name247(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool channel_class_from247(const std::string& name,
                            ChannelClass247* out) {
  const ChannelClass247 all[] = {
      ChannelClass247::FieldVehicle, ChannelClass247::KeeperShuttle,
      ChannelClass247::SupplyContainer,  ChannelClass247::AgritechAccess,
      ChannelClass247::EmergencyAgricultureVehicle,    ChannelClass247::AgricultureTelemetry};
  for (ChannelClass247 value : all)
    if (name == channel_class_name247(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool agriculture_category_from247(const std::string& name,
                         AgricultureCategory247* out) {
  const AgricultureCategory247 all[] = {
      AgricultureCategory247::Empty,   AgricultureCategory247::CropProductionCategory,
      AgricultureCategory247::PlantProtectionCategory,     AgricultureCategory247::SeedSupplyCategory,
      AgricultureCategory247::MachineryOperationCategory,  AgricultureCategory247::LivestockMonitoringCategory,
      AgricultureCategory247::CommunityAgricultureCategory, AgricultureCategory247::UnclassifiedCategory};
  for (AgricultureCategory247 value : all)
    if (name == agriculture_category_name247(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link247(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed247(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_247(link.substr(prefix.size()), &parsed)) {
    *error = malformed247(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed247(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize247(const State247& state) {
  std::string out = "weftforge-agriculture_rural247 1\n";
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
  for (const Facility247& facility : state.facilities) {
    out += "facility id=" + facility.id;
    out += " name=" + detail::encode_text247(facility.name);
    out += " facility_kind=";
    out += facility_kind_name247(facility.kind);
    out += " service_span_milli_km=" +
           std::to_string(facility.service_span_milli_km);
    out += " site_area_milli_m2=" +
           std::to_string(facility.site_area_milli_m2);
    out += " response_power_milli_kw=" +
           std::to_string(facility.response_power_milli_kw);
    out += " daily_agriculture_demand_milli_units=" +
           std::to_string(facility.daily_agriculture_demand_milli_units);
    out += " daily_agriculture_capacity_milli_units=" +
           std::to_string(
               facility.daily_agriculture_capacity_milli_units);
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
    for (const Node247& node : facility.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text247(node.name);
      out += " kind=";
      out += node_kind_name247(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " agriculture_readiness_share_milli_permille=" +
             std::to_string(node.agriculture_readiness_share_milli_permille);
      out += " agritech_capacity_milli_units_day=" +
             std::to_string(node.agritech_capacity_milli_units_day);
      out += " net_resource_transfer_milli_units_day=" +
             std::to_string(node.net_resource_transfer_milli_units_day);
      out += " assigned_keepers_milli_units=" +
             std::to_string(node.assigned_keepers_milli_units);
      out += " keeper_capacity_milli_units=" +
             std::to_string(node.keeper_capacity_milli_units);
      out += " agriculture_category=";
      out += agriculture_category_name247(node.agriculture_category);
      out += " agriculture_stage_milli=" +
             std::to_string(node.agriculture_stage_milli);
      out += " agritech_need_milli_units_day=" +
             std::to_string(node.agritech_need_milli_units_day);
      out += " keeper_need_milli_units_day=" +
             std::to_string(
                 node.keeper_need_milli_units_day);
      out += " temp_min_milli_c=" +
             std::to_string(node.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(node.temp_max_milli_c);
      out += "\n";
    }
    for (const Link247& link : facility.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text247(link.name);
      out += " kind=";
      out += link_kind_name247(link.kind);
      out += " channel_class=";
      out += channel_class_name247(link.channel_class);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " leg_count_milli=" +
             std::to_string(link.leg_count_milli);
      out += " keeper_capacity_milli_persons=" +
             std::to_string(link.keeper_capacity_milli_persons);
      out += " service_radius_milli_km=" +
             std::to_string(link.service_radius_milli_km);
      out += " agritech_loss_share_milli_permille=" +
             std::to_string(link.agritech_loss_share_milli_permille);
      out += " agritech_transfer_milli_units_day=" +
             std::to_string(link.agritech_transfer_milli_units_day);
      out += " agritech_capacity_milli_units_day=" +
             std::to_string(link.agritech_capacity_milli_units_day);
      out += " agritech_loss_milli_units_day=" +
             std::to_string(link.agritech_loss_milli_units_day);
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
inline std::string deserialize247(const std::string& text,
                                  State247* target) {
  if (target == nullptr)
    return detail::err247("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines247(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-agriculture_rural247 1")
    return detail::malformed247("header");
  State247 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields247(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value247(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value247(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value247(fields, 3,
                                "max_nodes_per_facility",
                                &max_nodes) ||
        !detail::field_value247(fields, 4,
                                "max_links_per_facility",
                                &max_links) ||
        !detail::field_value247(
            fields, 5, "max_total_length_per_facility",
            &max_length))
      return detail::malformed247("settings");
    bool authored_only = false;
    if (!detail::parse_flag247(authored, &authored_only))
      return detail::malformed247("settings_authored_only");
    if (!authored_only)
      return detail::err247("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_247(capacity, &parsed) ||
        parsed > kMaxFacilitys247)
      return detail::malformed247("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_247(max_nodes, &parsed) ||
        parsed > kMaxNodesPerFacility247)
      return detail::malformed247("settings_max_nodes");
    candidate.max_nodes_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_247(max_links, &parsed) ||
        parsed > kMaxLinksPerFacility247)
      return detail::malformed247("settings_max_links");
    candidate.max_links_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_247(
            max_length, &candidate.max_total_length_per_facility))
      return detail::malformed247("settings_max_length");
  }
  std::size_t facility_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link247(next(), "facilities",
                                     kMaxFacilitys247,
                                     &facility_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < facility_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields247(next());
    if (fields.size() != 16 || fields[0] != "facility")
      return detail::malformed247("facility_shape");
    Facility247 facility;
    std::string value;
    if (!detail::field_value247(fields, 1, "id", &facility.id))
      return detail::malformed247("facility_id_field");
    if (!detail::field_value247(fields, 2, "name", &value) ||
        !detail::decode_text247(value, &facility.name))
      return detail::malformed247("facility_name_escape");
    if (!detail::field_value247(fields, 3, "facility_kind",
                                &value) ||
        !detail::facility_kind_from247(value, &facility.kind))
      return detail::malformed247("facility_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value247(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_247(value, out);
    };
    if (!number(4, "service_span_milli_km",
                &facility.service_span_milli_km))
      return detail::malformed247("facility_service_span");
    if (!number(5, "site_area_milli_m2",
                &facility.site_area_milli_m2))
      return detail::malformed247("facility_site_area");
    if (!number(6, "response_power_milli_kw",
                &facility.response_power_milli_kw))
      return detail::malformed247("facility_annual_response_power");
    if (!number(7, "daily_agriculture_demand_milli_units",
                &facility.daily_agriculture_demand_milli_units))
      return detail::malformed247("facility_daily_agriculture_demand");
    if (!number(8, "daily_agriculture_capacity_milli_units",
                &facility.daily_agriculture_capacity_milli_units))
      return detail::malformed247("facility_daily_agriculture_capacity");
    if (!number(9, "resource_inbound_milli_units_day",
                &facility.resource_inbound_milli_units_day))
      return detail::malformed247("facility_resource_inbound");
    if (!number(10, "resource_outbound_milli_units_day",
                &facility.resource_outbound_milli_units_day))
      return detail::malformed247("facility_resource_outbound");
    if (!number(11, "resource_losses_milli_units_day",
                &facility.resource_losses_milli_units_day))
      return detail::malformed247("facility_resource_losses");
    if (!number(12, "availability_share_milli_permille",
                &facility.availability_share_milli_permille))
      return detail::malformed247("facility_availability_share");
    if (!number(13, "temperature_milli_c",
                &facility.temperature_milli_c))
      return detail::malformed247("facility_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value247(fields, 14, "nodes", &value) ||
        !detail::parse_u64_247(value, &node_count) ||
        node_count > kMaxNodesPerFacility247)
      return detail::malformed247("facility_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value247(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_247(value, &link_count) ||
        link_count > kMaxLinksPerFacility247)
      return detail::malformed247("facility_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields247(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed247("node_shape");
      Node247 node;
      if (!detail::field_value247(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed247("node_id_field");
      if (!detail::field_value247(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text247(value, &node.name))
        return detail::malformed247("node_name_escape");
      if (!detail::field_value247(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from247(value, &node.kind))
        return detail::malformed247("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value247(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_247(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed247("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed247("node_y");
      if (!node_number(6, "agriculture_readiness_share_milli_permille",
                       &node.agriculture_readiness_share_milli_permille))
        return detail::malformed247("node_agriculture_readiness_share");
      if (!node_number(7, "agritech_capacity_milli_units_day",
                       &node.agritech_capacity_milli_units_day))
        return detail::malformed247("node_agritech_capacity");
      if (!node_number(8, "net_resource_transfer_milli_units_day",
                       &node.net_resource_transfer_milli_units_day))
        return detail::malformed247("node_net_transfer");
      if (!node_number(9, "assigned_keepers_milli_units",
                       &node.assigned_keepers_milli_units))
        return detail::malformed247("node_assigned_keepers");
      if (!node_number(10, "keeper_capacity_milli_units",
                       &node.keeper_capacity_milli_units))
        return detail::malformed247("node_keeper_capacity");
      if (!detail::field_value247(node_fields, 11, "agriculture_category",
                                  &value) ||
          !detail::agriculture_category_from247(value, &node.agriculture_category))
        return detail::malformed247("node_agriculture_category");
      if (!node_number(12, "agriculture_stage_milli",
                       &node.agriculture_stage_milli))
        return detail::malformed247("node_agriculture_stage");
      if (!node_number(13, "agritech_need_milli_units_day",
                       &node.agritech_need_milli_units_day))
        return detail::malformed247("node_agritech_need");
      if (!node_number(14, "keeper_need_milli_units_day",
                       &node.keeper_need_milli_units_day))
        return detail::malformed247("node_keeper_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed247("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed247("node_temp_max");
      facility.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields247(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed247("link_shape");
      Link247 link;
      if (!detail::field_value247(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed247("link_id_field");
      if (!detail::field_value247(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text247(value, &link.name))
        return detail::malformed247("link_name_escape");
      if (!detail::field_value247(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from247(value, &link.kind))
        return detail::malformed247("link_kind");
      if (!detail::field_value247(link_fields, 4, "channel_class",
                                  &value) ||
          !detail::channel_class_from247(value, &link.channel_class))
        return detail::malformed247("link_channel_class");
      if (!detail::field_value247(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed247("link_from_node_field");
      if (!detail::field_value247(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed247("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value247(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_247(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed247("link_length");
      if (!link_number(8, "leg_count_milli",
                          &link.leg_count_milli))
        return detail::malformed247("link_leg_count");
      if (!link_number(9, "keeper_capacity_milli_persons",
                          &link.keeper_capacity_milli_persons))
        return detail::malformed247("link_section");
      if (!link_number(10, "service_radius_milli_km",
                          &link.service_radius_milli_km))
        return detail::malformed247("link_pressure_rating");
      if (!link_number(11, "agritech_loss_share_milli_permille",
                          &link.agritech_loss_share_milli_permille))
        return detail::malformed247("link_agritech_loss_share");
      if (!link_number(12, "agritech_transfer_milli_units_day",
                          &link.agritech_transfer_milli_units_day))
        return detail::malformed247("link_transfer");
      if (!link_number(13, "agritech_capacity_milli_units_day",
                          &link.agritech_capacity_milli_units_day))
        return detail::malformed247("link_agritech_capacity");
      if (!link_number(14, "agritech_loss_milli_units_day",
                          &link.agritech_loss_milli_units_day))
        return detail::malformed247("link_agritech_loss");
      facility.links.push_back(link);
    }
    candidate.facilities.push_back(facility);
  }
  if (next() != "end") return detail::malformed247("missing_end");
  if (at != links.size()) return detail::malformed247("trailing");
  const std::string error = validate_state247(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity247(
    const Diagnostic247& diagnostic) {
  return std::string(diagnostic_kind_name247(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit247(State247* state,
                             State247 candidate) {
  const std::string error = validate_state247(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic247& diagnostic : diagnostics247(*state))
    ++before[diagnostic_identity247(diagnostic)];
  for (const Diagnostic247& diagnostic :
       diagnostics247(candidate)) {
    const std::string identity =
        diagnostic_identity247(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err247("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Facility247* mutable_facility247(State247* state,
                                      const std::string& id) {
  for (Facility247& facility : state->facilities)
    if (facility.id == id) return &facility;
  return nullptr;
}
inline Node247* mutable_node247(Facility247* facility,
                                const std::string& node_id) {
  for (Node247& node : facility->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link247* mutable_link247(
    Facility247* facility, const std::string& link_id) {
  for (Link247& link : facility->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string facility_unknown247(const std::string& id) {
  return err247("FacilityUnknown", "facility=" + id);
}
inline std::string node_unknown247(const std::string& id,
                                   const std::string& node_id) {
  return err247("NodeUnknown",
                "facility=" + id + ":node=" + node_id);
}
inline std::string link_unknown247(
    const std::string& id, const std::string& link_id) {
  return err247("LinkUnknown",
                "facility=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_facility247(State247* state,
                                  const Facility247& facility) {
  if (state == nullptr)
    return detail::err247("NullTarget", "add_facility");
  State247 candidate = *state;
  candidate.facilities.push_back(facility);
  return detail::commit247(state, std::move(candidate));
}

inline std::string remove_facility247(State247* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err247("NullTarget", "remove_facility");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown247(id);
  State247 candidate = *state;
  candidate.facilities.erase(
      std::remove_if(candidate.facilities.begin(),
                     candidate.facilities.end(),
                     [&id](const Facility247& facility) {
                       return facility.id == id;
                     }),
      candidate.facilities.end());
  return detail::commit247(state, std::move(candidate));
}

inline std::string rename_facility_id247(
    State247* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err247("NullTarget", "rename_facility_id");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown247(id);
  State247 candidate = *state;
  detail::mutable_facility247(&candidate, id)->id = new_id;
  return detail::commit247(state, std::move(candidate));
}

inline std::string set_facility_name247(State247* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err247("NullTarget", "set_facility_name");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown247(id);
  State247 candidate = *state;
  detail::mutable_facility247(&candidate, id)->name = name;
  return detail::commit247(state, std::move(candidate));
}

// Facility kind and every facility parameter atomically,
// so no intermediate FacilityKindConflict or
// ResourceImbalance is created.
inline std::string set_facility_params247(
    State247* state, const std::string& id, FacilityKind247 kind,
    std::int64_t service_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t response_power_milli_kw,
    std::int64_t daily_agriculture_demand_milli_units,
    std::int64_t daily_agriculture_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err247("NullTarget", "set_facility_params");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown247(id);
  State247 candidate = *state;
  Facility247* facility = detail::mutable_facility247(&candidate, id);
  facility->kind = kind;
  facility->service_span_milli_km = service_span_milli_km;
  facility->site_area_milli_m2 = site_area_milli_m2;
  facility->response_power_milli_kw = response_power_milli_kw;
  facility->daily_agriculture_demand_milli_units =
      daily_agriculture_demand_milli_units;
  facility->daily_agriculture_capacity_milli_units =
      daily_agriculture_capacity_milli_units;
  facility->resource_inbound_milli_units_day = resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day = resource_outbound_milli_units_day;
  facility->resource_losses_milli_units_day =
      resource_losses_milli_units_day;
  facility->availability_share_milli_permille =
      availability_share_milli_permille;
  facility->temperature_milli_c = temperature_milli_c;
  return detail::commit247(state, std::move(candidate));
}

inline std::string add_node247(State247* state,
                               const std::string& facility_id,
                               const Node247& node) {
  if (state == nullptr)
    return detail::err247("NullTarget", "add_node");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown247(facility_id);
  State247 candidate = *state;
  detail::mutable_facility247(&candidate, facility_id)
      ->nodes.push_back(node);
  return detail::commit247(state, std::move(candidate));
}

inline std::string remove_node247(State247* state,
                                  const std::string& facility_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err247("NullTarget", "remove_node");
  const Facility247* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown247(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown247(facility_id, node_id);
  State247 candidate = *state;
  Facility247* target =
      detail::mutable_facility247(&candidate, facility_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node247& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit247(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same facility, in the
// same candidate.
inline std::string rename_node_id247(
    State247* state, const std::string& facility_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err247("NullTarget", "rename_node_id");
  const Facility247* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown247(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown247(facility_id, node_id);
  State247 candidate = *state;
  Facility247* target =
      detail::mutable_facility247(&candidate, facility_id);
  detail::mutable_node247(target, node_id)->id = new_id;
  for (Link247& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit247(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node247(State247* state,
                               const std::string& facility_id,
                               const Node247& node) {
  if (state == nullptr)
    return detail::err247("NullTarget", "set_node");
  const Facility247* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown247(facility_id);
  if (facility->find_node(node.id) == nullptr)
    return detail::node_unknown247(facility_id, node.id);
  State247 candidate = *state;
  *detail::mutable_node247(
      detail::mutable_facility247(&candidate, facility_id),
      node.id) = node;
  return detail::commit247(state, std::move(candidate));
}

inline std::string add_link247(State247* state,
                                  const std::string& facility_id,
                                  const Link247& link) {
  if (state == nullptr)
    return detail::err247("NullTarget", "add_link");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown247(facility_id);
  State247 candidate = *state;
  detail::mutable_facility247(&candidate, facility_id)
      ->links.push_back(link);
  return detail::commit247(state, std::move(candidate));
}

inline std::string remove_link247(
    State247* state, const std::string& facility_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err247("NullTarget", "remove_link");
  const Facility247* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown247(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown247(facility_id, link_id);
  State247 candidate = *state;
  Facility247* target =
      detail::mutable_facility247(&candidate, facility_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link247& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit247(state, std::move(candidate));
}

inline std::string rename_link_id247(
    State247* state, const std::string& facility_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err247("NullTarget", "rename_link_id");
  const Facility247* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown247(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown247(facility_id, link_id);
  State247 candidate = *state;
  detail::mutable_link247(
      detail::mutable_facility247(&candidate, facility_id),
      link_id)
      ->id = new_id;
  return detail::commit247(state, std::move(candidate));
}

// Kind, channel_class, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or AgritechLossConflict is
// created.
inline std::string set_link247(State247* state,
                                  const std::string& facility_id,
                                  const Link247& link) {
  if (state == nullptr)
    return detail::err247("NullTarget", "set_link");
  const Facility247* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown247(facility_id);
  if (facility->find_link(link.id) == nullptr)
    return detail::link_unknown247(facility_id, link.id);
  State247 candidate = *state;
  *detail::mutable_link247(
      detail::mutable_facility247(&candidate, facility_id),
      link.id) = link;
  return detail::commit247(state, std::move(candidate));
}

inline std::string swap_link247(State247* state,
                                   const std::string& facility_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err247("NullTarget", "swap_link");
  const Facility247* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown247(facility_id);
  if (facility->find_link(first_id) == nullptr)
    return detail::link_unknown247(facility_id, first_id);
  if (facility->find_link(second_id) == nullptr)
    return detail::link_unknown247(facility_id, second_id);
  State247 candidate = *state;
  Facility247* target =
      detail::mutable_facility247(&candidate, facility_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit247(state, std::move(candidate));
}

inline std::string set_capacity247(State247* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err247("NullTarget", "set_capacity");
  State247 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit247(state, std::move(candidate));
}

inline std::string set_limits247(
    State247* state, std::size_t max_nodes_per_facility,
    std::size_t max_links_per_facility,
    std::int64_t max_total_length_per_facility) {
  if (state == nullptr)
    return detail::err247("NullTarget", "set_limits");
  State247 candidate = *state;
  candidate.max_nodes_per_facility = max_nodes_per_facility;
  candidate.max_links_per_facility = max_links_per_facility;
  candidate.max_total_length_per_facility =
      max_total_length_per_facility;
  return detail::commit247(state, std::move(candidate));
}

inline std::string load_demo247(State247* state) {
  if (state == nullptr)
    return detail::err247("NullTarget", "load_demo");
  State247 candidate = make_demo_state247();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear247(State247* state) {
  if (state == nullptr)
    return detail::err247("NullTarget", "clear");
  State247 candidate = *state;
  candidate.facilities.clear();
  return detail::commit247(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a facility_kind clamp unbalancing agriculture_office, a
// link clamp breaking loss time, a connector
// landing on a field_gate) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* facility_field247(
    Facility247* facility, const std::string& field) {
  if (field == "service_span_milli_km")
    return &facility->service_span_milli_km;
  if (field == "site_area_milli_m2")
    return &facility->site_area_milli_m2;
  if (field == "response_power_milli_kw")
    return &facility->response_power_milli_kw;
  if (field == "daily_agriculture_demand_milli_units")
    return &facility->daily_agriculture_demand_milli_units;
  if (field == "daily_agriculture_capacity_milli_units")
    return &facility->daily_agriculture_capacity_milli_units;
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
inline std::int64_t* node_field247(Node247* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "agriculture_readiness_share_milli_permille")
    return &node->agriculture_readiness_share_milli_permille;
  if (field == "agritech_capacity_milli_units_day")
    return &node->agritech_capacity_milli_units_day;
  if (field == "net_resource_transfer_milli_units_day")
    return &node->net_resource_transfer_milli_units_day;
  if (field == "assigned_keepers_milli_units")
    return &node->assigned_keepers_milli_units;
  if (field == "keeper_capacity_milli_units")
    return &node->keeper_capacity_milli_units;
  if (field == "agriculture_stage_milli")
    return &node->agriculture_stage_milli;
  if (field == "agritech_need_milli_units_day")
    return &node->agritech_need_milli_units_day;
  if (field == "keeper_need_milli_units_day")
    return &node->keeper_need_milli_units_day;
  if (field == "temp_min_milli_c")
    return &node->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &node->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* link_field247(
    Link247* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "leg_count_milli")
    return &link->leg_count_milli;
  if (field == "keeper_capacity_milli_persons") return &link->keeper_capacity_milli_persons;
  if (field == "service_radius_milli_km")
    return &link->service_radius_milli_km;
  if (field == "agritech_loss_share_milli_permille")
    return &link->agritech_loss_share_milli_permille;
  if (field == "agritech_transfer_milli_units_day")
    return &link->agritech_transfer_milli_units_day;
  if (field == "agritech_capacity_milli_units_day")
    return &link->agritech_capacity_milli_units_day;
  if (field == "agritech_loss_milli_units_day")
    return &link->agritech_loss_milli_units_day;
  return nullptr;
}
// Rebalance authored agriculture_category exactly: resource outbound
// use takes resource inbound minus resource losses;
// resource losses above resource inbound are trimmed to
// resource inbound with zero resource outbound.
inline void rebalance_agriculture_category247(Facility247* facility) {
  facility->resource_inbound_milli_units_day = clamp247(
      facility->resource_inbound_milli_units_day, 0,
      kMaxAgricultureCategoryMilliUnitsDay247);
  facility->resource_losses_milli_units_day = clamp247(
      facility->resource_losses_milli_units_day, 0,
      kMaxAgricultureCategoryMilliUnitsDay247);
  if (facility->resource_losses_milli_units_day >
      facility->resource_inbound_milli_units_day)
    facility->resource_losses_milli_units_day =
        facility->resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day =
      facility->resource_inbound_milli_units_day -
      facility->resource_losses_milli_units_day;
}
// Clamp the facility_kind-window fields into the
// window, rebalance agriculture_category, raise daily capacity
// to the authored daily demand and raise link
// service radiuss to a raised facility
// length,
// so a facility heal creates no FacilityKindConflict,
// ResourceImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_facility247(Facility247* facility) {
  const FacilityKindRange247 range =
      facility_kind_range247(facility->kind);
  facility->site_area_milli_m2 = clamp247(
      facility->site_area_milli_m2, range.area_lo,
      range.area_hi);
  facility->response_power_milli_kw = clamp247(
      facility->response_power_milli_kw, range.response_power_lo,
      range.response_power_hi);
  facility->availability_share_milli_permille = clamp247(
      facility->availability_share_milli_permille, range.availability_window_lo,
      range.availability_window_hi);
  facility->service_span_milli_km = clamp247(
      facility->service_span_milli_km, range.length_lo,
      range.length_hi);
  facility->temperature_milli_c = clamp247(
      facility->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_agriculture_category247(facility);
  if (facility->daily_agriculture_demand_milli_units >
      facility->daily_agriculture_capacity_milli_units) {
    facility->daily_agriculture_capacity_milli_units =
        std::min<std::int64_t>(
            kMaxDailyAgricultureMilliUnits247,
            facility->daily_agriculture_demand_milli_units);
    if (facility->daily_agriculture_demand_milli_units >
        facility->daily_agriculture_capacity_milli_units)
      facility->daily_agriculture_demand_milli_units =
          facility->daily_agriculture_capacity_milli_units;
  }
  for (Link247& link : facility->links)
    if (link.service_radius_milli_km >= 0 &&
        link.service_radius_milli_km <
            facility->service_span_milli_km)
      link.service_radius_milli_km =
          facility->service_span_milli_km;
  // Widen agriculture_category temperature windows to the
  // settled ambient temperature so a facility heal
  // creates no TemperatureConflict.
  for (Node247& node : facility->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if ((node.kind == NodeKind247::AgritechBank ||
         node.kind == NodeKind247::SeedBank) &&
        node.agriculture_category != AgricultureCategory247::Empty) {
      if (facility->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = facility->temperature_milli_c;
      if (facility->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = facility->temperature_milli_c;
    }
  }
}
// Settle a node net resource transfer / agritech_bank / agriculture_category
// state: clamp domains, net resource transfer sign matches
// the kind, net resource transfer within agritech capacity,
// assigned keepers only on a agritech_bank node and
// never above agritech_bank capacity, agriculture-category definition
// matches the kind, agriculture_readiness_share settled out
// of backlog and keeper_saturation, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// BacklogRisk, KeeperSaturationRisk or
// TemperatureConflict.
inline void settle_node247(
    Node247* node,
    FacilityKind247 facility_kind =
        FacilityKind247::AgriculturalTechnologyStation) {
  node->x_milli_m = clamp247(node->x_milli_m,
                            -kMaxCoordinateMilliM247,
                            kMaxCoordinateMilliM247);
  node->y_milli_m = clamp247(node->y_milli_m,
                            -kMaxCoordinateMilliM247,
                            kMaxCoordinateMilliM247);
  node->agriculture_readiness_share_milli_permille = clamp247(
      node->agriculture_readiness_share_milli_permille,
      kMinAgricultureReadinessShareMilliPermille247,
      kMaxAgricultureReadinessShareMilliPermille247);
  node->agritech_capacity_milli_units_day = clamp247(
      node->agritech_capacity_milli_units_day, 0,
      kMaxNodeLineCapacityMilliUnitsDay247);
  node->net_resource_transfer_milli_units_day = clamp247(
      node->net_resource_transfer_milli_units_day, -kMaxNetResourceTransferMilliUnitsDay247,
      kMaxNetResourceTransferMilliUnitsDay247);
  node->assigned_keepers_milli_units = clamp247(
      node->assigned_keepers_milli_units, 0,
      kMaxOccupiedKeeperMilliUnits247);
  node->keeper_capacity_milli_units = clamp247(
      node->keeper_capacity_milli_units, 0,
      kMaxOccupiedKeeperMilliUnits247);
  if (node->kind == NodeKind247::AgricultureKiosk &&
      node->net_resource_transfer_milli_units_day < 0)
    node->net_resource_transfer_milli_units_day = 0;
  if (node->kind == NodeKind247::SeedBank &&
      node->net_resource_transfer_milli_units_day > 0)
    node->net_resource_transfer_milli_units_day = 0;
  if (node->kind != NodeKind247::AgricultureKiosk &&
      node->kind != NodeKind247::SeedBank &&
      node->kind != NodeKind247::AgritechBank)
    node->net_resource_transfer_milli_units_day = 0;
  node->net_resource_transfer_milli_units_day = clamp247(
      node->net_resource_transfer_milli_units_day, -node->agritech_capacity_milli_units_day,
      node->agritech_capacity_milli_units_day);
  if (node->kind != NodeKind247::AgritechBank) {
    node->assigned_keepers_milli_units = 0;
    node->keeper_capacity_milli_units = 0;
  } else {
    if (node->keeper_capacity_milli_units <
        node->assigned_keepers_milli_units)
      node->keeper_capacity_milli_units =
          node->assigned_keepers_milli_units;
    if (node->net_resource_transfer_milli_units_day != 0 &&
        node->keeper_capacity_milli_units == 0)
      node->keeper_capacity_milli_units =
          node->net_resource_transfer_milli_units_day > 0
              ? node->net_resource_transfer_milli_units_day
              : -node->net_resource_transfer_milli_units_day;
  }
  node->agriculture_stage_milli = clamp247(
      node->agriculture_stage_milli, 0, kMaxHandlingStageMilli247);
  node->agritech_need_milli_units_day = clamp247(
      node->agritech_need_milli_units_day, 0,
      kMaxAgritechNeedMilliUnitsDay247);
  node->keeper_need_milli_units_day = clamp247(
      node->keeper_need_milli_units_day, 0,
      kMaxKeeperNeedMilliUnitsDay247);
  node->temp_min_milli_c = clamp247(
      node->temp_min_milli_c, kMinTemperatureMilliC247,
      kMaxTemperatureMilliC247);
  node->temp_max_milli_c = clamp247(
      node->temp_max_milli_c, kMinTemperatureMilliC247,
      kMaxTemperatureMilliC247);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind247::AgritechBank ||
      node->kind == NodeKind247::SeedBank) {
    if (node->agriculture_category == AgricultureCategory247::Empty)
      node->agriculture_category = AgricultureCategory247::CropProductionCategory;
    if (node->agriculture_stage_milli < 1000)
      node->agriculture_stage_milli = 3000;
    if (node->agritech_need_milli_units_day <= 0)
      node->agritech_need_milli_units_day = 5000;
    if (node->keeper_need_milli_units_day <= 0)
      node->keeper_need_milli_units_day = 8000;
    const std::int64_t backlog_floor =
        node->agritech_need_milli_units_day *
        kBacklogPerAgritechNeed247;
    if (node->agriculture_readiness_share_milli_permille < backlog_floor)
      node->agriculture_readiness_share_milli_permille = backlog_floor;
    if (node->kind == NodeKind247::AgritechBank &&
        node->agriculture_category != AgricultureCategory247::PlantProtectionCategory &&
        facility_kind != FacilityKind247::EmergencyAgricultureCenter &&
        node->keeper_capacity_milli_units > 0 &&
        node->assigned_keepers_milli_units * 1000 >
            kKeeperSaturationOccupancyPermille247 *
                node->keeper_capacity_milli_units)
      node->assigned_keepers_milli_units =
          kKeeperSaturationOccupancyPermille247 *
              node->keeper_capacity_milli_units / 1000;
  } else {
    node->agriculture_category = AgricultureCategory247::Empty;
    node->agriculture_stage_milli = 0;
    node->agritech_need_milli_units_day = 0;
    node->keeper_need_milli_units_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// field_gate), excluding the given id; "" when none.
inline std::string anchor_node247(const Facility247& facility,
                                  const std::string& exclude) {
  for (const Node247* node : distinct_nodes247(facility))
    if (node->id != exclude &&
        node->kind != NodeKind247::FieldGate)
      return node->id;
  return "";
}
inline std::string unique_link_id247(
    const Facility247& facility, const std::string& base) {
  if (facility.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id247(
    const Facility247& facility, const std::string& base) {
  if (facility.find_node(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_node(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / channel_class / facility_kind contradictions
// and settle agritech_loss on agritech transfer times agritech_loss
// share, so a
// link heal creates no TopologyConflict,
// AgritechLossConflict or CapacityExceeded.
inline void settle_link247(Facility247* facility, Link247* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node247(*facility, link->from_node);
    if (target.empty()) {
      for (const Node247* node : distinct_nodes247(*facility))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id247(*facility, "heal_gate");
      facility->nodes.push_back(make_node247(
          target, "Heal field_gate", NodeKind247::FieldGate, 0, 0,
          facility->service_span_milli_km, 1000000, 0));
    } else {
      Node247* node = mutable_node247(facility, target);
      if (node != nullptr && node->kind == NodeKind247::FieldGate &&
          node_degree247(*facility, target) >= 1) {
        node->kind = NodeKind247::AgricultureOffice;
        settle_node247(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind247::AgritechReviewRoute &&
      facility->kind != FacilityKind247::AgriculturalTechnologyStation &&
      facility->kind != FacilityKind247::LivestockVeterinaryStation &&
      facility->kind != FacilityKind247::AgriculturalMachineryStation &&
      facility->kind != FacilityKind247::SeedStation)
    link->kind = LinkKind247::AgricultureConnector;
  if (link->channel_class == ChannelClass247::EmergencyAgricultureVehicle &&
      facility->kind != FacilityKind247::EmergencyAgricultureCenter &&
      facility->kind != FacilityKind247::LivestockVeterinaryStation &&
      facility->kind != FacilityKind247::AgriculturalMachineryStation)
    link->channel_class = ChannelClass247::FieldVehicle;
  if (facility->kind == FacilityKind247::EmergencyAgricultureCenter &&
      link->channel_class != ChannelClass247::EmergencyAgricultureVehicle)
    link->channel_class = ChannelClass247::EmergencyAgricultureVehicle;
  link->length_milli_km =
      clamp247(link->length_milli_km, 1, kMaxLengthMilliKm247);
  link->leg_count_milli = clamp247(
      (link->leg_count_milli + 500) / 1000 * 1000,
      kMinLegCountMilli247, kMaxLegCountMilli247);
  link->keeper_capacity_milli_persons = clamp247(
      link->keeper_capacity_milli_persons,
      kMinKeeperCapacityMilliPersons247,
      kMaxKeeperCapacityMilliPersons247);
  link->service_radius_milli_km = clamp247(
      link->service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm247);
  std::int64_t rating_cap = kMaxServiceRadiusMilliDm247;
  if (facility->kind == FacilityKind247::PlantProtectionStation)
    rating_cap = kMaxPlantProtectionStationServiceRadiusMilliDm247;
  if (facility->kind == FacilityKind247::CommunityAgricultureStation)
    rating_cap = kMaxCommunityAgricultureStationServiceRadiusMilliDm247;
  if (link->service_radius_milli_km > rating_cap)
    link->service_radius_milli_km = rating_cap;
  if (link->service_radius_milli_km <
          facility->service_span_milli_km &&
      facility->service_span_milli_km <= rating_cap &&
      facility->service_span_milli_km >=
          kMinServiceSpanMilliKm247)
    link->service_radius_milli_km =
        facility->service_span_milli_km;
  link->agritech_loss_share_milli_permille = clamp247(
      link->agritech_loss_share_milli_permille, 0,
      kMaxAgritechLossShareMilliPermille247);
  if (facility->kind == FacilityKind247::EmergencyAgricultureCenter &&
      link->agritech_loss_share_milli_permille >
          kMaxEmergencyAgricultureCenterAgritechLossShareMilliPermille247)
    link->agritech_loss_share_milli_permille =
        kMaxEmergencyAgricultureCenterAgritechLossShareMilliPermille247;
  link->agritech_transfer_milli_units_day =
      clamp247(link->agritech_transfer_milli_units_day, 0, kMaxLinkTransferMilliUnitsDay247);
  link->agritech_capacity_milli_units_day =
      clamp247(link->agritech_capacity_milli_units_day, 0, kMaxLinkTransferMilliUnitsDay247);
  if (link->agritech_transfer_milli_units_day > link->agritech_capacity_milli_units_day)
    link->agritech_capacity_milli_units_day = link->agritech_transfer_milli_units_day;
  const Node247* from = facility->find_node(link->from_node);
  const Node247* to = facility->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind247::AgricultureStationChannel &&
        from->kind != NodeKind247::AgritechReviewBench &&
        to->kind != NodeKind247::AgritechReviewBench)
      link->kind = LinkKind247::AgricultureConnector;
    if (link->kind == LinkKind247::BackupAgritechRoute &&
        from->kind != NodeKind247::SeedArchiveYard &&
        from->kind != NodeKind247::AgriculturePermitLane &&
        to->kind != NodeKind247::SeedArchiveYard &&
        to->kind != NodeKind247::AgriculturePermitLane)
      link->kind = LinkKind247::AgricultureConnector;
  }
  link->agritech_loss_milli_units_day = clamp247(expected_agritech_loss247(*link), 0,
                                 kMaxAgritechLossMilliUnitsDay247);
}
// Placeholder connector link between two nodes, authored
// clean for the facility kind (kind, channel_class,
// service radius at service span,
// agritech_loss settled, transfer
// under capacity, signature new in the facility).
inline Link247 placeholder_connector_link247(
    const Facility247& facility, const std::string& from,
    const std::string& to) {
  ChannelClass247 channel_class = ChannelClass247::FieldVehicle;
  std::int64_t circuits = 2000;
  if (facility.kind == FacilityKind247::EmergencyAgricultureCenter)
    channel_class = ChannelClass247::EmergencyAgricultureVehicle;
  if (facility.kind == FacilityKind247::PlantProtectionStation) {
    channel_class = ChannelClass247::AgritechAccess;
    circuits = 1000;
  }
  if (facility.kind == FacilityKind247::CommunityAgricultureStation) {
    channel_class = ChannelClass247::AgricultureTelemetry;
    circuits = 1000;
  }
  const std::int64_t rating = clamp247(
      facility.service_span_milli_km,
      kMinServiceSpanMilliKm247,
      kMaxServiceRadiusMilliDm247);
  const std::int64_t share =
      facility.kind == FacilityKind247::EmergencyAgricultureCenter ? 10000 : 20000;
  Link247 link = make_link247(
      unique_link_id247(facility, "heal_tie"), "Heal connector",
      LinkKind247::AgricultureConnector, channel_class, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link247* existing : distinct_links247(facility))
    signatures.insert(link_signature247(*existing));
  while (signatures.find(link_signature247(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-field_gate node per component where one
// exists), in node-table agriculture-category.
inline std::vector<std::string> component_anchors247(
    const Facility247& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node247* node : distinct_nodes247(facility))
    node_ids.insert(node->id);
  for (const Link247* link :
       distinct_links247(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> valid;
  for (const Node247* node : distinct_nodes247(facility)) {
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
      const Node247* workload_node = facility.find_node(member);
      if (workload_node != nullptr &&
          workload_node->kind != NodeKind247::FieldGate) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first247(State247* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err247("NullTarget", "heal_first");
  const std::vector<Diagnostic247> diagnostics =
      diagnostics247(*state);
  if (diagnostics.empty())
    return detail::err247("NoDiagnostic", "heal_first");
  const Diagnostic247 first = diagnostics.front();
  State247 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind247::CapacityExceeded: {
      if (first.entity == "facilities") {
        candidate.capacity = std::min<std::size_t>(
            kMaxFacilitys247, candidate.facilities.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Facility247& facility = candidate.facilities[first.index];
        Link247& link =
            facility.links[first.sub_index];
        const std::int64_t was =
            link.agritech_capacity_milli_units_day;
        detail::settle_link247(&facility, &link);
        action = "raised placeholder "
                 "agritech_capacity_milli_units_day to " +
                 std::to_string(
                     link.agritech_capacity_milli_units_day) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Facility247& facility = candidate.facilities[first.index];
        Node247& node = facility.nodes[first.sub_index];
        const std::int64_t was_net_transfer =
            node.net_resource_transfer_milli_units_day;
        const std::int64_t was_stored =
            node.assigned_keepers_milli_units;
        detail::settle_node247(&node);
        action = "settled placeholder net_resource_transfer_milli_units_day " +
                 std::to_string(node.net_resource_transfer_milli_units_day) +
                 " and assigned_keepers_milli_units " +
                 std::to_string(node.assigned_keepers_milli_units) +
                 " within authored capacity for node " +
                 node.id + " in " + facility.id + " (was net resource transfer " +
                 std::to_string(was_net_transfer) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_facility =
            std::min<std::size_t>(
                kMaxNodesPerFacility247,
                candidate.facilities[first.index].nodes.size());
        action = "raised authored max_nodes_per_facility to " +
                 std::to_string(
                     candidate.max_nodes_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_facility =
            std::min<std::size_t>(
                kMaxLinksPerFacility247,
                candidate.facilities[first.index]
                    .links.size());
        action = "raised authored max_links_per_facility "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length247(candidate.facilities[first.index]);
        candidate.max_total_length_per_facility =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_facility to " +
            std::to_string(
                candidate.max_total_length_per_facility) +
            " (disclosed placeholder)";
      } else {
        Facility247& facility = candidate.facilities[first.index];
        const std::int64_t was =
            facility.daily_agriculture_capacity_milli_units;
        detail::settle_facility247(&facility);
        action = "raised placeholder "
                 "daily_agriculture_capacity_milli_units to " +
                 std::to_string(
                     facility.daily_agriculture_capacity_milli_units) +
                 " for " + facility.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind247::DuplicateFacilityId: {
      action = "dropped duplicate facility row " + first.subject +
               " (disclosed placeholder)";
      candidate.facilities.erase(
          candidate.facilities.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind247::EmptyFacilityName: {
      Facility247& facility = candidate.facilities[first.index];
      facility.name = "Unnamed facility";
      action = "authored placeholder facility name for " +
               facility.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind247::ParameterOutOfRange: {
      Facility247& facility = candidate.facilities[first.index];
      if (first.entity == "facility") {
        for (const detail::ParamDomain247& domain :
             detail::facility_domains247(facility)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::facility_field247(&facility, domain.field);
          const std::int64_t placeholder = detail::clamp247(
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
        detail::settle_facility247(&facility);
      } else if (first.entity == "node") {
        Node247& node = facility.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain247& domain :
             detail::node_domains247(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field247(&node, domain.field);
          const std::int64_t placeholder = detail::clamp247(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node247(&node);
      } else {
        Link247& link =
            facility.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain247& domain :
             detail::link_domains247(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field247(&link, domain.field);
          const std::int64_t placeholder = detail::clamp247(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) +
                   " for link " + link.id + " in " +
                   facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", agritech_loss settled, disclosed "
                   "placeholder)";
          *target = placeholder;
        }
        detail::settle_link247(&facility, &link);
      }
      break;
    }
    case DiagnosticKind247::FacilityKindConflict: {
      Facility247& facility = candidate.facilities[first.index];
      const FacilityKindRange247 range =
          facility_kind_range247(facility.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp247(*target, lo, hi);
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
      detail::settle_facility247(&facility);
      action = "authored placeholder " + fixes + " for " +
               facility.id + " facility_kind " +
               facility_kind_name247(facility.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind247::DuplicateNodeId: {
      Facility247& facility = candidate.facilities[first.index];
      action = "dropped duplicate node row " +
               facility.nodes[first.sub_index].id + " in " +
               facility.id + " (disclosed placeholder)";
      facility.nodes.erase(facility.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind247::DuplicateLink: {
      Facility247& facility = candidate.facilities[first.index];
      Link247& link = facility.links[first.sub_index];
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
        // facility, agritech_loss settled.
        std::set<std::string> signatures;
        for (std::size_t s = 0; s < facility.links.size();
             ++s)
          if (s != first.sub_index)
            signatures.insert(detail::link_signature247(
                facility.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm247; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link247 probe = link;
          if (up <= kMaxLengthMilliKm247) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature247(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature247(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link247(&facility, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", agritech_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind247::TopologyConflict:
    case DiagnosticKind247::AgritechLossConflict: {
      Facility247& facility = candidate.facilities[first.index];
      if (first.entity == "node") {
        Node247& node = facility.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind247 was = node.kind;
          node.kind = was == NodeKind247::FieldGate
                          ? NodeKind247::AgricultureOffice
                          : NodeKind247::FieldGate;
          detail::settle_node247(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name247(node.kind)) +
                   " for node " + node.id + " in " + facility.id +
                   " (was " + node_kind_name247(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_transfer =
              node.net_resource_transfer_milli_units_day;
          detail::settle_node247(&node);
          action = "settled placeholder net-agriculture_office/agritech_bank/agriculture_category "
                   "for node " +
                   node.id + " in " + facility.id +
                   " (net_resource_transfer_milli_units_day " +
                   std::to_string(node.net_resource_transfer_milli_units_day) +
                   " was " + std::to_string(was_net_transfer) +
                   ", assigned_keepers_milli_units " +
                   std::to_string(
                       node.assigned_keepers_milli_units) +
                   ", keeper_capacity_milli_units " +
                   std::to_string(
                       node.keeper_capacity_milli_units) +
                   ", disclosed placeholder)";
        }
      } else {
        Link247& link =
            facility.links[first.sub_index];
        detail::settle_link247(&facility, &link);
        action = "authored placeholder kind/channel_class/"
                 "rating/loss-share/circuit/loss billing "
                 "for link " +
                 link.id + " in " + facility.id + " (kind " +
                 link_kind_name247(link.kind) +
                 ", channel_class " +
                 channel_class_name247(link.channel_class) +
                 ", agritech_loss_milli_units_day " +
                 std::to_string(link.agritech_loss_milli_units_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind247::ResourceImbalance: {
      Facility247& facility = candidate.facilities[first.index];
      const std::int64_t was_consumption =
          facility.resource_outbound_milli_units_day;
      detail::rebalance_agriculture_category247(&facility);
      action = "rebalanced placeholder "
               "resource_outbound_milli_units_day to " +
               std::to_string(facility.resource_outbound_milli_units_day) +
               " for " + facility.id + " (was " +
               std::to_string(was_consumption) +
               ", resource inbound equals resource outbound plus resource losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind247::DanglingNode: {
      Facility247& facility = candidate.facilities[first.index];
      Link247& link = facility.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&facility](std::string* meter,
                                      const std::string& other) {
        if (facility.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node247(facility, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // field_gate (degree one once attached).
          facility.nodes.push_back(make_node247(
              *meter, *meter, NodeKind247::FieldGate, 0, 0,
              facility.service_span_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link247(&facility, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + facility.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind247::IsolatedNode: {
      Facility247& facility = candidate.facilities[first.index];
      Node247& node = facility.nodes[first.sub_index];
      std::string target =
          detail::anchor_node247(facility, node.id);
      if (target.empty()) {
        for (const Node247* other : distinct_nodes247(facility))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id247(facility,
                                           "heal_gate");
        facility.nodes.push_back(make_node247(
            target, "Heal field_gate", NodeKind247::FieldGate, 0,
            0, facility.service_span_milli_km, 1000000, 0));
      }
      const Link247 tie =
          detail::placeholder_connector_link247(facility, node.id,
                                           target);
      facility.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind247::AgricultureOffice) {
        node.kind = NodeKind247::FieldGate;
        detail::settle_node247(&node);
        rekind = ", node rekinded agriculture_office to field_gate";
      }
      Node247* target_node =
          detail::mutable_node247(&facility, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind247::FieldGate &&
          node_degree247(facility, target) > 1) {
        target_node->kind = NodeKind247::AgricultureOffice;
        detail::settle_node247(target_node);
        rekind += ", target rekinded field_gate to agriculture_office";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind247::DisconnectedComponent: {
      Facility247& facility = candidate.facilities[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors247(facility);
      const Link247 tie =
          detail::placeholder_connector_link247(facility, anchors[0],
                                           anchors[1]);
      facility.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node247* anchor =
            detail::mutable_node247(&facility, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind247::FieldGate &&
            node_degree247(facility, anchors[a]) > 1) {
          anchor->kind = NodeKind247::AgricultureOffice;
          detail::settle_node247(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded field_gate to agriculture_office";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind247::BacklogRisk:
    case DiagnosticKind247::KeeperSaturationRisk:
    case DiagnosticKind247::TemperatureConflict: {
      Facility247& facility = candidate.facilities[first.index];
      Node247& node = facility.nodes[first.sub_index];
      const std::int64_t was_agriculture_readiness_share =
          node.agriculture_readiness_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node247(&node, facility.kind);
      if (node.kind == NodeKind247::AgritechBank &&
          node.agriculture_category != AgricultureCategory247::Empty) {
        if (facility.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = facility.temperature_milli_c;
        if (facility.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = facility.temperature_milli_c;
      }
      action =
          std::string("settled placeholder agriculture_category "
                      "definition for node ") +
          node.id + " in " + facility.id +
          " (agriculture_readiness_share_milli_permille " +
          std::to_string(
              node.agriculture_readiness_share_milli_permille) +
          " was " + std::to_string(was_agriculture_readiness_share) +
          ", temp window " +
          std::to_string(node.temp_min_milli_c) + ".." +
          std::to_string(node.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state247(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count247(candidate) >= diagnostics.size())
    return detail::err247(
        "HealNotReducing",
        std::string(diagnostic_kind_name247(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name247(first.kind)) +
              ": " + action;
  return "";
}

inline std::string refuse_runtime_agriculture_rural_scheduling247() {
  return detail::err247(
      "RuntimeAgricultureRuralSchedulingRefused",
      "authored_only=true:runtime_agriculture_rural_scheduling=NOT_DONE");
}
inline std::string refuse_runtime_agritech_simulation247() {
  return detail::err247(
      "RuntimeAgritechSimulationRefused",
      "authored_only=true:runtime_agritech_simulation=NOT_DONE");
}
inline std::string refuse_persistence247() {
  return detail::err247("PersistenceRefused",
                        "serialize247=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string refuse_real_window247() {
  return detail::err247("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe247(const State247& state) {
  const Summary247 summary = summary247(state);
  return "AgricultureRural247 facilities=" +
         std::to_string(summary.facility_count) + " distinct=" +
         std::to_string(summary.distinct_facility_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_agriculture_demand_milli_units=" +
         std::to_string(
             summary.total_daily_agriculture_demand_milli_units) +
         " mean_daily_agriculture_demand_milli_units=" +
         std::to_string(
             summary.mean_daily_agriculture_demand_milli_units) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " agritech_banks=" +
         std::to_string(summary.agritech_bank_count) +
         " mean_agriculture_stage_milli=" +
         std::to_string(summary.mean_agriculture_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_agriculture_rural_scheduling=NOT_DONE "
         "runtime_agritech_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe247 {
  bool drawn = false;
  std::string title;
  std::vector<FacilityRow247> facility_rows;
  std::vector<LinkRow247> link_rows;
  std::vector<NodeRow247> node_rows;
  std::vector<Diagnostic247> diagnostics;
  Summary247 summary;
  std::size_t facility_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_agriculture_demand_milli_units = 0;
  std::int64_t mean_daily_agriculture_demand_milli_units = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t seed_bank_count = 0;
  std::int64_t mean_agriculture_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult247 {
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
inline void apply_edit247(State247* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text247(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_facility_id247(
    const State247& state, const std::string& base) {
  if (state.find_facility(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_facility(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note247(
    const FacilityEvaluation247& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateFacilityId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult247 render_section247(
    State247* state, Probe247* probe = nullptr) {
  SectionResult247 result;
  Probe247 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe247();
  if (state == nullptr) {
    result.error = detail::err247("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Agriculture-rural/agritech facilities (247)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Agriculture-rural/agritech facilities (247)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "enwindow157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174/rail175/airport176/basestation177/waterworks178/firerescue179/hospital180/school181/police182/tourism183/retail185/food186/hotel187/office188/residential189/factory190/powerplant191/recycling192/park193/cemetery194/worship195/theatre196/library197/museum198/zoo199/amusement200/cinema201/fitness202/beauty203/pet204/autorepair205/fuelstation206/parking207/transit209/taxi210/courier211/bank212/civic213/court214/prison216/insurance217/telecom218/media219/datacenter220/ecommerce221/freight222/coldchain223/customs224/quality225/meteorology226/seismic227/hydrology228/forestry229/ocean230/miningadmin231/ecoadmin232/emergency233/safety234/market235/traffic236/urban237/health238/education_admin239/civil_affairs240/human_resources241/medical_insurance242/housing_construction243/natural_resources_planning244/transport_operations245/water246; authored_only, "
      "runtime agriculture-rural scheduling NOT_DONE, "
      "runtime agritech simulation NOT_DONE, real "
      "window/click/GPU NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##247"))
    detail::apply_edit247(
        state, load_demo247(state),
        "loaded authored demo (11 facility rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or processed)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##247"))
    detail::apply_edit247(state, clear247(state),
                          "cleared to no facility "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##247")) {
    std::string healed;
    const std::string error = heal_first247(state, &healed);
    detail::apply_edit247(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Agricultural Technology Station Facility##247")) {
    const std::string id =
        detail::unique_facility_id247(*state, "agricultural_technology_station");
    Facility247 facility = make_facility247(
        id, id, FacilityKind247::AgriculturalTechnologyStation, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    facility.nodes.push_back(make_node247(
        "agriculture_kiosk_node", "AgricultureKiosk", NodeKind247::AgricultureKiosk,
        -12000000, 0, 10000, 5000000, 4000000));
    facility.nodes.push_back(make_node247(
        "agriculture_permit_lane_node", "AgriculturePermitLane", NodeKind247::AgriculturePermitLane,
        0, 0, 10000, 6000000, 0));
    facility.nodes.push_back(make_node247(
        "seed_bank", "SeedBank", NodeKind247::SeedBank, 10000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node247(
        "agritech_bank_node", "AgritechBank", NodeKind247::AgritechBank, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    facility.links.push_back(make_link247(
        "inbound_resource", "Inbound resource route", LinkKind247::FieldAccessRoute,
        ChannelClass247::FieldVehicle, "agriculture_kiosk_node", "agriculture_permit_lane_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link247(
        "seed_bank_feed", "SeedBank feed", LinkKind247::AgritechReviewRoute,
        ChannelClass247::FieldVehicle, "agriculture_permit_lane_node", "seed_bank", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link247(
        "agritech_bank_tie", "AgritechBank connector", LinkKind247::AgricultureConnector,
        ChannelClass247::SupplyContainer, "agriculture_permit_lane_node", "agritech_bank_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit247(
        state, add_facility247(state, facility),
        "added agricultural_technology_station facility " + id +
            " (agriculture_kiosk/agriculture_permit_lane/seed_bank/agritech_bank nodes, "
            "field_access_route/agritech_review_route/agriculture_connector links)");
  }

  const std::vector<FacilityRow247> facility_rows =
      facility_rows247(*state);
  const std::vector<LinkRow247> link_rows =
      link_rows247(*state);
  const std::vector<NodeRow247> node_rows =
      node_rows247(*state);
  const std::vector<Diagnostic247> diagnostics =
      diagnostics247(*state);
  const Summary247 summary = summary247(*state);
  probe->facility_rows = facility_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->facility_count = summary.facility_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_agriculture_demand_milli_units =
      summary.total_daily_agriculture_demand_milli_units;
  probe->mean_daily_agriculture_demand_milli_units =
      summary.mean_daily_agriculture_demand_milli_units;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->seed_bank_count = summary.seed_bank_count;
  probe->mean_agriculture_stage_milli =
      summary.mean_agriculture_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu facility definitions (%zu distinct, known "
      "total daily agriculture demand %lld milli units, mean "
      "daily agriculture demand %lld, total site area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu transfer-bank nodes, mea agriculture stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu facility, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.facility_count, summary.distinct_facility_count,
      static_cast<long long>(
          summary.total_daily_agriculture_demand_milli_units),
      static_cast<long long>(
          summary.mean_daily_agriculture_demand_milli_units),
      static_cast<long long>(summary.total_site_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_facility_count, summary.node_count,
      summary.agritech_bank_count,
      static_cast<long long>(
          summary.mean_agriculture_stage_milli),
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
            "##agriculture_rural247_connectivity", ImVec2(0.0f, canvas_h),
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
        const Facility247& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation247 evaluation =
            evaluate_facility247(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, response_power %lld)",
            facility.id.c_str(),
            facility_kind_name247(facility.kind),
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
              detail::withheld_note247(evaluation, duplicate);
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
              std::to_string(evaluation.agritech_bank_count) +
              " transfer-bank nodes, mea agriculture stage " +
              std::to_string(
                  evaluation.mean_agriculture_stage_milli);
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
            "##agriculture_rural247_links", ImVec2(0.0f, canvas_h), true,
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
        const Facility247& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation247 evaluation =
            evaluate_facility247(*state, facility.id);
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
          for (const Link247* link :
               distinct_links247(facility)) {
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
              detail::withheld_note247(evaluation, duplicate);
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
        "(field_access_route orange, agritech_review_route yellow, "
        "agriculture_connector blue, agriculture_station_channel grey, "
        "backup_agritech_route purple, agriculture_permit_route red); "
        "withheld facilities are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic247& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!facility_rows.empty() &&
      ImGui::BeginTable("##agriculture_rural247_facilities_table", 7,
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
    ImGui::TableSetupColumn("Daily agriculture demand",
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
    for (const FacilityRow247& row : facility_rows) {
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
              row.daily_agriculture_demand_milli_units));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text247(row.status);
      ++result.facility_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##agriculture_rural247_links_table", 7,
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
    ImGui::TableSetupColumn("Agriculture-category / resource transfer",
                            ImGuiTableColumnFlags_WidthFixed,
                            242.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LinkRow247& row : link_rows) {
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
          static_cast<long long>(row.agritech_transfer_milli_units_day));
      ImGui::TableSetColumnIndex(6);
      detail::status_text247(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Agriculture-bank table: authored agriculture-category definitions
  // (agriculture_category, agriculture stage, agriculture-rural readiness share, backlog /
  // keeper need, temperature window) per agriculture_category
  // node; empty nodes are in the node rows.
  {
    std::size_t agriculture_category_rows = 0;
    for (const NodeRow247& row : node_rows)
      if (row.kind == "agritech_bank") ++agriculture_category_rows;
    if (agriculture_category_rows > 0 &&
        ImGui::BeginTable("##agriculture_rural247_agritech_banks_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Facility",
                              ImGuiTableColumnFlags_WidthFixed,
                              192.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("AgricultureCategory",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / agriculture-rural readiness share",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Agriculture-category / keeper need",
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
      for (const NodeRow247& row : node_rows) {
        if (row.kind != "agritech_bank") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.facility_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.agriculture_category.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.agriculture_stage_milli),
            static_cast<long long>(
                row.agriculture_readiness_share_milli_permille));
        ImGui::TableSetColumnIndex(4);
        ImGui::Text(
            "%lld milli units/day, %lld milli h/day",
            static_cast<long long>(
                row.agritech_need_milli_units_day),
            static_cast<long long>(
                row.keeper_need_milli_units_day));
        ImGui::TableSetColumnIndex(5);
        ImGui::Text(
            "%lld..%lld milli C",
            static_cast<long long>(row.temp_min_milli_c),
            static_cast<long long>(row.temp_max_milli_c));
        ImGui::TableSetColumnIndex(6);
        ImGui::TextUnformatted(row.kind.c_str());
        ImGui::TableSetColumnIndex(7);
        detail::status_text247(row.status);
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
  probe->footer = describe247(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::agriculture_rural247
