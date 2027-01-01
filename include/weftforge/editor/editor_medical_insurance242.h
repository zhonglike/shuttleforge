#pragma once

// Shuttleforge editor, 242nd cut B group
// (2027-01-01): editor medical insurance / settlement
// data layer (medical-insurance/settlement facility network definitions, node table with
// authored insurance-category definitions, medical-insurance/settlement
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
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section and the firerescue179 fire/rescue section and the hospital180 hospital section and the school181 school section and the police182 police section and the tourism183 tourism section, the retail185 retail section, the food186 food section and the hotel187 hotel section, the office188 office section and the residential189 residential section and the factory190 factory section and the powerplant191 powerplant section and the recycling192 recycling section and the park193 park section, the cemetery194 cemetery section, the worship195 worship section and the theatre196 theatre section and the library197 library section and the museum198 museum section, the zoo199 zoo section and the amusement200 amusement section and the cinema201 cinema section and the fitness202 fitness section and the beauty203 beauty section and the pet204 pet section and the autorepair205 auto-repair section and the fuelstation206 section and the parking207 section and the transit209 section, the taxi210 section, the courier211 section, the bank212 section, the civic213 section and the court214 section, the prison216 section, the insurance217 section and the telecom218 section and the media219 section and the datacenter220 section and the ecommerce221 section and the freight222 section and the coldchain223 section and the customs224 section and the quality225 section, the meteorology226 section and the seismic227 section and the hydrology228 section and the forestry229 section and the ocean230 section and the miningadmin231 section and the ecoadmin232 section and the emergency233 section and the safety234 section and the market235 section and the traffic236 section and the urban237 section and the health238 section and the education_admin239 section and the civil_affairs240 section and the human_resources241 section), not a new panel: medical-insurance/settlement facilities
// carry what the ecology / agriculture
// / fisheries / emergency / logistics / customs
// sections author, so the medical-insurance/settlement facility definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a medical-insurance/settlement facility; no node table, no insurance-category
// definition, no medical-insurance/settlement link and no
// resource balance exists in the editor):
//   - facility definitions: id / name / kind
//     (medical_insurance_bureau, settlement_center, insurance_review_station,
//     fund_audit_station, drug_catalog_station, remote_settlement_station,
//     emergency_medical_fund_center or community_medical_station) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- service span in
//     milli km [100, 1000000], site area
//     in milli m2 [1, 400000000000],
//     response power in milli kW [0, 300000],
//     daily settlement demand and authored daily settlement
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
//     facility_kind_range242: a fund_audit_station
//     authors service span at least 10000 milli km
//     (10 km) and response power at least
//     30000 milli kW, an insurance_review_station service span at
//     most 35000 milli km (35 km insurance_review_station
//     window) and at least ten percent availability
//     share, a community_medical_station ambient at most
//     5 deg C (cold-environment community-medical archive window), a medical_insurance_bureau service span at
//     least 110000 milli km (110 km)), else
//     FacilityKindConflict. Authored resource must
//     conserve exactly: resource inbound equals
//     resource outbound plus resource losses, else
//     ResourceImbalance; authored daily settlement
//     demand over the authored daily settlement
//     capacity is CapacityExceeded;
//   - a node table per facility: node id, name,
//     kind (settlement_office / review_gate / audit_review_bench /
//     claim_archive_yard / reimbursement_lane / settlement_kiosk /
//     review_bank / settlement_bank), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], settlement_readiness_share
//     in milli permille [100, 1000000], adjudication
//     capacity in milli units/day [0, 1000000000],
//     signed net resource transfer in milli units/day
//     [-1000000000, 1000000000] (positive =
//     settlement_kiosk dispatch or settlement_bank release,
//     negative = review_bank draw or settlement_bank
//     filling), assigned reviewer and reviewer capacity
//     in milli units [0, 1000000000000], and an
//     authored insurance-category definition: insurance_category (empty /
//     inpatient_settlement_category / outpatient_settlement_category / chronic_disease_category / work_injury_insurance_category / maternity_insurance_category
//     / drug_reimbursement_category / unclassified_category), settlement stage in
//     milli stages [0, 5000] (1000 booked, 2000
//     scheduled, 3000 ready, 4000 loaded, 5000
//     complete), adjudication need in milli
//     units/day [0, 20000], reviewer need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a settlement_bank or
//     review_bank authors a non-empty insurance category (with stage at least 1000
//     and positive adjudication / reviewer need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. An insurance_category
//     node whose settlement_readiness_share is below twenty
//     milli permille per milli units/day of insurance-category
//     need is BacklogRisk; assigned reviewers above
//     900 permille of reviewer capacity
//     (outpatient_settlement_category insurance_category and emergency_medical_fund_center facilities
//     exempt) is ReviewerSaturationRisk; an inverted temperature
//     window, or facility ambient temperature
//     outside the insurance-category window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a review_gate with degree
//     above one or a settlement_office with degree below
//     two is TopologyConflict. Net resource transfer must
//     agree with the node kind (a settlement_kiosk
//     never authors negative net resource transfer, a
//     review_bank never positive, settlement_office /
//     review_gate / audit_review_bench / claim_archive_yard /
//     reimbursement_lane author exactly zero, a
//     settlement_bank may fill or release), else
//     TopologyConflict; net resource transfer beyond the
//     authored adjudication capacity is
//     CapacityExceeded. Only a settlement_bank may
//     author assigned reviewers or reviewer capacity,
//     assigned reviewers over reviewer capacity is
//     CapacityExceeded, and a settlement_bank transferring
//     with no reviewer capacity is
//     TopologyConflict;
//   - a medical-insurance/settlement link table per facility:
//     link id, name, kind (settlement_dispatch_route /
//     insurance_review_route / settlement_connector / medical_insurance_station_road /
//     backup_review_route / reimbursement_route), channel_class
//     (settlement_vehicle / reviewer_shuttle / records_container /
//     review_access / emergency_settlement_dispatch / medical_insurance_telemetry), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], leg count in
//     milli legs [1000, 20000], reviewer capacity
//     in milli persons [1000, 200000], service radius
//     in milli km [0, 1000000], adjudication-loss share
//     in milli permille [0, 200000], adjudication transfer and
//     adjudication capacity in milli units/day
//     [0, 1000000000] and authored adjudication_loss in
//     milli units/day [0, 1000000000]. A from / to
//     naming no node in the facility is
//     DanglingNode; duplicate link ids and
//     duplicate link signatures (same
//     unordered nodes, kind, channel_class and
//     parameters) are named; kind / channel_class /
//     facility-kind contradictions (an insurance_review_route
//     outside a settlement_center / insurance_review_station / drug_catalog_station
//     / remote_settlement_station facility, an emergency_settlement_dispatch outside
//     an emergency_medical_fund_center / insurance_review_station / drug_catalog_station facility
//     or a non-emergency_settlement_dispatch channel_class inside an emergency_medical_fund_center,
//     a fund_audit_station link service radius over 30000 or an
//     community_medical_station link service radius over 10000 milli km, a
//     emergency_medical_fund_center adjudication-loss share over 40000 milli
//     permille, a fractional leg count, a
//     self-loop, a service radius under the
//     service span, a medical_insurance_station_road
//     touching no audit_review_bench node, a backup_review_route
//     touching no claim_archive_yard or reimbursement_lane node)
//     are TopologyConflict; authored adjudication_loss
//     that disagrees with adjudication transfer times adjudication-loss
//     share beyond ten percent plus 1000 milli
//     t/day is AdjudicationLossConflict; a link resource transfer
//     over its authored adjudication capacity is
//     CapacityExceeded; a facility whose touched
//     nodes split into more than one connected
//     component is DisconnectedComponent (one
//     diagnostic per facility);
//   - pure-function facility summary: node and
//     link totals, component count,
//     settlement_kiosk / review_bank / settlement_bank node
//     counts, total signed net resource transfer, total
//     assigned reviewer and reviewer capacity, occupancy
//     fill in permille, mean settlement stage and
//     mean reviewer need over transfer-bank / settlement-bank
//     authoring nodes, total insurance-category adjudication need, total link length,
//     mean service radius, total link resource transfer
//     and adjudication capacity, resource balance residual,
//     demand ratio in permille (daily settlement
//     demand over authored daily settlement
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
//     authored-data arithmetic, not an insurance-category / reviewer or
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
//     link, topology conflict, adjudication_loss
//     conflict, resource imbalance, dangling node,
//     isolated node, disconnected component,
//     authored capacity exceeded (facility rows,
//     nodes per facility, links per facility, total
//     length per facility, link resource transfer, daily
//     settlement demand, node net resource transfer,
//     assigned reviewer),
//     backlog risk, reviewer_saturation and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed link;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize242).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; facility kind and
//     every facility parameter are authored
//     atomically, a node kind, insurance-category definition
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
// Honest limits: runtime medical-insurance scheduling
// NOT_DONE (nothing here runs a medical-insurance/settlement facility,
// schedules medical-insurance handling, assigns an insurance category,
// advances a settlement stage or touches a solver),
// runtime settlement simulation NOT_DONE (no resource
// moves over time, no assigned reviewers fill or
// release, no settlement_readiness_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize242 is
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

namespace wf::editor::medical_insurance242 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeMedicalInsuranceSchedulingDone = false;
inline constexpr bool kRuntimeSettlementSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredFacilityOnly = true;
inline constexpr std::size_t kAppPanelCount242 = 68;
inline constexpr std::size_t kI18nEntryCount242 = 114;
inline constexpr std::size_t kCjkMergeCount242 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr bool kClaimsSuperior = false;
inline constexpr bool kClaimsParity = false;
inline constexpr std::size_t kMaxFacilitys242 = 256;
inline constexpr std::size_t kMaxNodesPerFacility242 = 1024;
inline constexpr std::size_t kMaxLinksPerFacility242 = 2048;
inline constexpr std::size_t kMaxIdLength242 = 64;
inline constexpr std::size_t kMaxNodeIdLength242 = 48;
inline constexpr std::size_t kMaxNameLength242 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinServiceSpanMilliKm242 = 100;
inline constexpr std::int64_t kMaxServiceSpanMilliKm242 =
    1000000;
inline constexpr std::int64_t kMaxSiteAreaMilliM2_242 =
    400000000000LL;
inline constexpr std::int64_t kMaxOperatingPowerMilliKw242 = 300000;
inline constexpr std::int64_t kMaxDailySettlementMilliUnits242 =
    2000000000000LL;
inline constexpr std::int64_t kMaxInsuranceCategoryMilliUnitsDay242 =
    2000000000000LL;
inline constexpr std::int64_t kMaxAvailabilityShareMilliPermille242 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC242 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC242 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM242 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliUnitsDay242 =
    1000000000;
inline constexpr std::int64_t kMaxNetResourceTransferMilliUnitsDay242 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm242 = 10000000;
inline constexpr std::int64_t kMinLegCountMilli242 = 1000;
inline constexpr std::int64_t kMaxLegCountMilli242 = 20000;
inline constexpr std::int64_t kMinReviewerCapacityMilliPersons242 = 1000;
inline constexpr std::int64_t kMaxReviewerCapacityMilliPersons242 = 200000;
inline constexpr std::int64_t kMaxServiceRadiusMilliDm242 =
    1000000;
inline constexpr std::int64_t kMaxAdjudicationLossShareMilliPermille242 = 200000;
inline constexpr std::int64_t kMaxLinkTransferMilliUnitsDay242 =
    1000000000;
inline constexpr std::int64_t kMaxAdjudicationLossMilliUnitsDay242 = 1000000000;
inline constexpr std::int64_t
    kMaxOccupiedReviewerMilliUnits242 = 1000000000000LL;
inline constexpr std::int64_t kMaxFundAuditStationServiceRadiusMilliDm242 = 30000;
inline constexpr std::int64_t kMaxCommunityMedicalStationServiceRadiusMilliDm242 =
    10000;
inline constexpr std::int64_t kMaxEmergencyMedicalFundCenterAdjudicationLossShareMilliPermille242 =
    40000;
inline constexpr std::int64_t kMinSettlementReadinessShareMilliPermille242 = 100;
inline constexpr std::int64_t kMaxSettlementReadinessShareMilliPermille242 =
    1000000;
inline constexpr std::int64_t kMaxHandlingStageMilli242 = 5000;
inline constexpr std::int64_t kMaxAdjudicationNeedMilliUnitsDay242 = 20000;
inline constexpr std::int64_t kMaxReviewerNeedMilliUnitsDay242 = 24000;
// Low-grade threshold: medical-insurance readiness share (milli
// permille) below this factor times the insurance_category
// adjudication need (milli units/day) is BacklogRisk.
inline constexpr std::int64_t kBacklogPerAdjudicationNeed242 = 20;
inline constexpr std::int64_t
    kReviewerSaturationOccupancyPermille242 = 900;

enum class FacilityKind242 {
  MedicalInsuranceBureau,
  SettlementCenter,
  InsuranceReviewStation,
  FundAuditStation,
  DrugCatalogStation,
  RemoteSettlementStation,
  EmergencyMedicalFundCenter,
  CommunityMedicalStation,
};

inline const char* facility_kind_name242(FacilityKind242 facility_kind) {
  switch (facility_kind) {
    case FacilityKind242::MedicalInsuranceBureau: return "medical_insurance_bureau";
    case FacilityKind242::SettlementCenter: return "settlement_center";
    case FacilityKind242::InsuranceReviewStation: return "insurance_review_station";
    case FacilityKind242::FundAuditStation: return "fund_audit_station";
    case FacilityKind242::DrugCatalogStation: return "drug_catalog_station";
    case FacilityKind242::RemoteSettlementStation: return "remote_settlement_station";
    case FacilityKind242::EmergencyMedicalFundCenter: return "emergency_medical_fund_center";
    case FacilityKind242::CommunityMedicalStation: return "community_medical_station";
  }
  return "medical_insurance_bureau";
}

// KindWindow that defines a facility_kind. A facility
// authored outside its window is a
// FacilityKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct FacilityKindRange242 {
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

inline FacilityKindRange242 facility_kind_range242(
    FacilityKind242 facility_kind) {
  switch (facility_kind) {
    case FacilityKind242::MedicalInsuranceBureau:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case FacilityKind242::SettlementCenter:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case FacilityKind242::InsuranceReviewStation:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case FacilityKind242::FundAuditStation:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case FacilityKind242::DrugCatalogStation:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case FacilityKind242::RemoteSettlementStation:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case FacilityKind242::EmergencyMedicalFundCenter:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case FacilityKind242::CommunityMedicalStation:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind242 {
  SettlementOffice,
  ReviewGate,
  AuditReviewBench,
  ClaimArchiveYard,
  ReimbursementLane,
  SettlementKiosk,
  ReviewBank,
  SettlementBank,
};

inline const char* node_kind_name242(NodeKind242 kind) {
  switch (kind) {
    case NodeKind242::SettlementOffice: return "settlement_office";
    case NodeKind242::ReviewGate: return "review_gate";
    case NodeKind242::AuditReviewBench:
      return "audit_review_bench";
    case NodeKind242::ClaimArchiveYard: return "claim_archive_yard";
    case NodeKind242::ReimbursementLane: return "reimbursement_lane";
    case NodeKind242::SettlementKiosk: return "settlement_kiosk";
    case NodeKind242::ReviewBank: return "review_bank";
    case NodeKind242::SettlementBank: return "settlement_bank";
  }
  return "settlement_office";
}

enum class LinkKind242 {
  SettlementDispatchRoute,
  InsuranceReviewRoute,
  SettlementConnector,
  MedicalInsuranceStationRoad,
  BackupReviewRoute,
  ReimbursementRoute,
};

inline const char* link_kind_name242(LinkKind242 kind) {
  switch (kind) {
    case LinkKind242::SettlementDispatchRoute: return "settlement_dispatch_route";
    case LinkKind242::InsuranceReviewRoute: return "insurance_review_route";
    case LinkKind242::SettlementConnector: return "settlement_connector";
    case LinkKind242::MedicalInsuranceStationRoad:
      return "medical_insurance_station_road";
    case LinkKind242::BackupReviewRoute:
      return "backup_review_route";
    case LinkKind242::ReimbursementRoute: return "reimbursement_route";
  }
  return "settlement_dispatch_route";
}

enum class ChannelClass242 {
  SettlementVehicle,
  ReviewerShuttle,
  RecordsContainer,
  ReviewAccess,
  EmergencySettlementDispatch,
  MedicalInsuranceTelemetry,
};

inline const char* channel_class_name242(ChannelClass242 channel_class) {
  switch (channel_class) {
    case ChannelClass242::SettlementVehicle: return "settlement_vehicle";
    case ChannelClass242::ReviewerShuttle: return "reviewer_shuttle";
    case ChannelClass242::RecordsContainer: return "records_container";
    case ChannelClass242::ReviewAccess: return "review_access";
    case ChannelClass242::EmergencySettlementDispatch: return "emergency_settlement_dispatch";
    case ChannelClass242::MedicalInsuranceTelemetry: return "medical_insurance_telemetry";
  }
  return "settlement_vehicle";
}

enum class InsuranceCategory242 {
  Empty,
  InpatientSettlementCategory,
  OutpatientSettlementCategory,
  ChronicDiseaseCategory,
  WorkInjuryInsuranceCategory,
  MaternityInsuranceCategory,
  DrugReimbursementCategory,
  UnclassifiedCategory,
};

inline const char* insurance_category_name242(InsuranceCategory242 insurance_category) {
  switch (insurance_category) {
    case InsuranceCategory242::Empty: return "empty";
    case InsuranceCategory242::InpatientSettlementCategory: return "inpatient_settlement_category";
    case InsuranceCategory242::OutpatientSettlementCategory: return "outpatient_settlement_category";
    case InsuranceCategory242::ChronicDiseaseCategory: return "chronic_disease_category";
    case InsuranceCategory242::WorkInjuryInsuranceCategory: return "work_injury_insurance_category";
    case InsuranceCategory242::MaternityInsuranceCategory: return "maternity_insurance_category";
    case InsuranceCategory242::DrugReimbursementCategory: return "drug_reimbursement_category";
    case InsuranceCategory242::UnclassifiedCategory: return "unclassified_category";
  }
  return "empty";
}

enum class DiagnosticKind242 {
  DuplicateFacilityId,
  EmptyFacilityName,
  ParameterOutOfRange,
  FacilityKindConflict,
  DuplicateNodeId,
  DuplicateLink,
  TopologyConflict,
  AdjudicationLossConflict,
  ResourceImbalance,
  DanglingNode,
  IsolatedNode,
  DisconnectedComponent,
  CapacityExceeded,
  BacklogRisk,
  ReviewerSaturationRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name242(
    DiagnosticKind242 kind) {
  switch (kind) {
    case DiagnosticKind242::DuplicateFacilityId:
      return "DuplicateFacilityId";
    case DiagnosticKind242::EmptyFacilityName:
      return "EmptyFacilityName";
    case DiagnosticKind242::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind242::FacilityKindConflict:
      return "FacilityKindConflict";
    case DiagnosticKind242::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind242::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind242::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind242::AdjudicationLossConflict:
      return "AdjudicationLossConflict";
    case DiagnosticKind242::ResourceImbalance:
      return "ResourceImbalance";
    case DiagnosticKind242::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind242::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind242::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind242::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind242::BacklogRisk:
      return "BacklogRisk";
    case DiagnosticKind242::ReviewerSaturationRisk:
      return "ReviewerSaturationRisk";
    case DiagnosticKind242::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err242(const char* name,
                          const std::string& detail) {
  return std::string("MedicalInsurance242") + name + ":" + detail;
}
inline bool valid_id242(const std::string& id,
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
inline bool blank242(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free242(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp242(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node242 {
  std::string id;
  std::string name;
  NodeKind242 kind = NodeKind242::SettlementOffice;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t settlement_readiness_share_milli_permille = 10000;
  std::int64_t adjudication_capacity_milli_units_day = 2000000;
  // Signed net resource transfer: positive settlement_kiosk
  // response or settlement_bank release, negative insurance_category
  // uptake or settlement_bank filling, zero for
  // passive node kinds.
  std::int64_t net_resource_transfer_milli_units_day = 0;
  // SettlementBank only: assigned reviewer never above
  // settlement_bank capacity (CapacityExceeded).
  std::int64_t assigned_reviewers_milli_units = 0;
  std::int64_t reviewer_capacity_milli_units = 0;
  // Authored insurance-category definition. Only a settlement_bank
  // or review_bank authors a non-empty insurance category;
  // every other node authors empty with zero stage
  // and needs.
  InsuranceCategory242 insurance_category = InsuranceCategory242::Empty;
  std::int64_t settlement_stage_milli = 0;
  std::int64_t adjudication_need_milli_units_day = 0;
  std::int64_t reviewer_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node242& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           settlement_readiness_share_milli_permille == o.settlement_readiness_share_milli_permille &&
           adjudication_capacity_milli_units_day ==
               o.adjudication_capacity_milli_units_day &&
           net_resource_transfer_milli_units_day == o.net_resource_transfer_milli_units_day &&
           assigned_reviewers_milli_units ==
               o.assigned_reviewers_milli_units &&
           reviewer_capacity_milli_units ==
               o.reviewer_capacity_milli_units &&
           insurance_category == o.insurance_category &&
           settlement_stage_milli == o.settlement_stage_milli &&
           adjudication_need_milli_units_day ==
               o.adjudication_need_milli_units_day &&
           reviewer_need_milli_units_day ==
               o.reviewer_need_milli_units_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link242 {
  std::string id;
  std::string name;
  LinkKind242 kind = LinkKind242::SettlementDispatchRoute;
  ChannelClass242 channel_class = ChannelClass242::SettlementVehicle;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t leg_count_milli = 2000;
  std::int64_t reviewer_capacity_milli_persons = 70000;
  std::int64_t service_radius_milli_km = 35000;
  std::int64_t adjudication_loss_share_milli_permille = 20000;
  std::int64_t adjudication_transfer_milli_units_day = 1000000;
  std::int64_t adjudication_capacity_milli_units_day = 2000000;
  std::int64_t adjudication_loss_milli_units_day = 20000;
  bool operator==(const Link242& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           channel_class == o.channel_class && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           leg_count_milli == o.leg_count_milli &&
           reviewer_capacity_milli_persons == o.reviewer_capacity_milli_persons &&
           service_radius_milli_km == o.service_radius_milli_km &&
           adjudication_loss_share_milli_permille == o.adjudication_loss_share_milli_permille &&
           adjudication_transfer_milli_units_day == o.adjudication_transfer_milli_units_day &&
           adjudication_capacity_milli_units_day ==
               o.adjudication_capacity_milli_units_day &&
           adjudication_loss_milli_units_day == o.adjudication_loss_milli_units_day;
  }
};

struct Facility242 {
  std::string id;
  std::string name;
  FacilityKind242 kind = FacilityKind242::SettlementCenter;
  std::int64_t service_span_milli_km = 10000;
  std::int64_t site_area_milli_m2 = 5000000;
  std::int64_t response_power_milli_kw = 50000;
  std::int64_t daily_settlement_demand_milli_units = 60000000;
  // Authored daily capacity, milli units per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_settlement_capacity_milli_units = 120000000;
  std::int64_t resource_inbound_milli_units_day = 70000000;
  std::int64_t resource_outbound_milli_units_day = 60000000;
  std::int64_t resource_losses_milli_units_day = 10000000;
  std::int64_t availability_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node242> nodes;
  std::vector<Link242> links;
  const Node242* find_node(const std::string& node_id) const {
    for (const Node242& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link242* find_link(
      const std::string& link_id) const {
    for (const Link242& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Facility242& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           service_span_milli_km == o.service_span_milli_km &&
           site_area_milli_m2 == o.site_area_milli_m2 &&
           response_power_milli_kw == o.response_power_milli_kw &&
           daily_settlement_demand_milli_units ==
               o.daily_settlement_demand_milli_units &&
           daily_settlement_capacity_milli_units ==
               o.daily_settlement_capacity_milli_units &&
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

struct State242 {
  std::size_t capacity = 64;  // authored facility rows
  // Authored node / link bounds per facility.
  std::size_t max_nodes_per_facility = 128;
  std::size_t max_links_per_facility = 256;
  // Authored total-length bound per facility, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_facility = 100000000;
  std::vector<Facility242> facilities;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateFacilityId diagnostic, never used.
  const Facility242* find_facility(const std::string& id) const {
    for (const Facility242& facility : facilities)
      if (facility.id == id) return &facility;
    return nullptr;
  }
  bool operator==(const State242& o) const {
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

inline State242 make_default_state242() { return State242(); }

inline Node242 make_node242(
    const std::string& id, const std::string& name,
    NodeKind242 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t settlement_readiness_share_milli_permille,
    std::int64_t adjudication_capacity_milli_units_day,
    std::int64_t net_resource_transfer_milli_units_day,
    std::int64_t assigned_reviewers_milli_units = 0,
    std::int64_t reviewer_capacity_milli_units = 0) {
  Node242 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.settlement_readiness_share_milli_permille = settlement_readiness_share_milli_permille;
  node.adjudication_capacity_milli_units_day = adjudication_capacity_milli_units_day;
  node.net_resource_transfer_milli_units_day = net_resource_transfer_milli_units_day;
  node.assigned_reviewers_milli_units = assigned_reviewers_milli_units;
  node.reviewer_capacity_milli_units = reviewer_capacity_milli_units;
  if (kind == NodeKind242::SettlementBank ||
      kind == NodeKind242::ReviewBank) {
    // Standard insurance-category definition for a settlement-bank
    // or transfer-bank authoring node; set_node242
    // authors it atomically when a different insurance category
    // class is wanted.
    node.insurance_category = InsuranceCategory242::InpatientSettlementCategory;
    node.settlement_stage_milli = 3000;
    node.adjudication_need_milli_units_day = 5000;
    node.reviewer_need_milli_units_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link242 make_link242(
    const std::string& id, const std::string& name,
    LinkKind242 kind, ChannelClass242 channel_class,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t leg_count_milli, std::int64_t reviewer_capacity_milli_persons,
    std::int64_t service_radius_milli_km,
    std::int64_t adjudication_loss_share_milli_permille,
    std::int64_t adjudication_transfer_milli_units_day,
    std::int64_t adjudication_capacity_milli_units_day,
    std::int64_t adjudication_loss_milli_units_day) {
  Link242 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.channel_class = channel_class;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.leg_count_milli = leg_count_milli;
  link.reviewer_capacity_milli_persons = reviewer_capacity_milli_persons;
  link.service_radius_milli_km = service_radius_milli_km;
  link.adjudication_loss_share_milli_permille = adjudication_loss_share_milli_permille;
  link.adjudication_transfer_milli_units_day = adjudication_transfer_milli_units_day;
  link.adjudication_capacity_milli_units_day = adjudication_capacity_milli_units_day;
  link.adjudication_loss_milli_units_day = adjudication_loss_milli_units_day;
  return link;
}

inline Facility242 make_facility242(
    const std::string& id, const std::string& name,
    FacilityKind242 kind, std::int64_t service_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t response_power_milli_kw,
    std::int64_t daily_settlement_demand_milli_units,
    std::int64_t daily_settlement_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Facility242 facility;
  facility.id = id;
  facility.name = name;
  facility.kind = kind;
  facility.service_span_milli_km = service_span_milli_km;
  facility.site_area_milli_m2 = site_area_milli_m2;
  facility.response_power_milli_kw = response_power_milli_kw;
  facility.daily_settlement_demand_milli_units =
      daily_settlement_demand_milli_units;
  facility.daily_settlement_capacity_milli_units =
      daily_settlement_capacity_milli_units;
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
inline std::vector<const Node242*> distinct_nodes242(
    const Facility242& facility) {
  std::vector<const Node242*> out;
  std::set<std::string> seen;
  for (const Node242& node : facility.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link242*> distinct_links242(
    const Facility242& facility) {
  std::vector<const Link242*> out;
  std::set<std::string> seen;
  for (const Link242& link : facility.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree242(const Facility242& facility,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node242* node : distinct_nodes242(facility))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link242* link :
       distinct_links242(facility)) {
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
inline std::size_t component_count242(
    const Facility242& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node242* node : distinct_nodes242(facility))
    node_ids.insert(node->id);
  for (const Link242* link :
       distinct_links242(facility)) {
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

inline std::size_t node_kind_count242(const Facility242& facility,
                                      NodeKind242 kind) {
  std::size_t count = 0;
  for (const Node242* node : distinct_nodes242(facility))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count242(
    const Facility242& facility, LinkKind242 kind) {
  std::size_t count = 0;
  for (const Link242* link :
       distinct_links242(facility))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count242(
    const Facility242& facility) {
  std::set<int> seen;
  for (const Node242* node : distinct_nodes242(facility))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count242(
    const Facility242& facility) {
  std::set<int> seen;
  for (const Link242* link :
       distinct_links242(facility))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_channel_class_count242(
    const Facility242& facility) {
  std::set<int> seen;
  for (const Link242* link :
       distinct_links242(facility))
    seen.insert(static_cast<int>(link->channel_class));
  return seen.size();
}

inline std::int64_t total_length242(
    const Facility242& facility) {
  std::int64_t total = 0;
  for (const Link242* link :
       distinct_links242(facility))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_adjudication_transfer242(
    const Facility242& facility) {
  std::int64_t total = 0;
  for (const Link242* link :
       distinct_links242(facility))
    total += link->adjudication_transfer_milli_units_day;
  return total;
}

inline std::int64_t total_link_adjudication_capacity242(
    const Facility242& facility) {
  std::int64_t total = 0;
  for (const Link242* link :
       distinct_links242(facility))
    total += link->adjudication_capacity_milli_units_day;
  return total;
}

// Mean link service radius, milli km; zero with
// no links.
inline std::int64_t mean_service_radius242(
    const Facility242& facility) {
  const std::size_t count = distinct_links242(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link242* link :
       distinct_links242(facility))
    total += link->service_radius_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_leg_count242(
    const Facility242& facility) {
  const std::size_t count = distinct_links242(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link242* link :
       distinct_links242(facility))
    total += link->leg_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// InsuranceCategory inbound minus resource outbound minus resource losses
// losses,
// milli units per day; zero is exact authored
// resource conservation.
inline std::int64_t resource_residual242(
    const Facility242& facility) {
  return facility.resource_inbound_milli_units_day -
         facility.resource_outbound_milli_units_day -
         facility.resource_losses_milli_units_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille242(
    const Facility242& facility) {
  if (facility.daily_settlement_capacity_milli_units <= 0) return 0;
  return facility.daily_settlement_demand_milli_units * 1000 /
         facility.daily_settlement_capacity_milli_units;
}

// Authored adjudication_loss at the authored settlement_office and adjudication_loss
// share, milli units/day: adjudication_transfer_milli_units_day *
// adjudication_loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored adjudication_loss is returned so no
// adjudication_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_adjudication_loss242(const Link242& link) {
  if (link.adjudication_transfer_milli_units_day < 0 ||
      link.adjudication_transfer_milli_units_day > kMaxLinkTransferMilliUnitsDay242 ||
      link.adjudication_loss_share_milli_permille < 0 ||
      link.adjudication_loss_share_milli_permille >
          kMaxAdjudicationLossShareMilliPermille242)
    return link.adjudication_loss_milli_units_day;
  return link.adjudication_transfer_milli_units_day *
         link.adjudication_loss_share_milli_permille / 1000000;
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
inline std::int64_t connectivity_permille242(
    const Facility242& facility) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links242(facility).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count242(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count242(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_channel_class_count242(facility)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count242(facility);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Quality figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t quality_permille242(
    const Facility242& facility) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille242(facility) / 2);
  const std::int64_t score =
      connectivity_permille242(facility) - penalty;
  return score < 0 ? 0 : score;
}

// Mean settlement stage over distinct settlement-bank /
// transfer-bank authoring nodes, milli stages; zero
// with no authoring node.
inline std::int64_t mean_settlement_stage242(
    const Facility242& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node242* node : distinct_nodes242(facility))
    if (node->kind == NodeKind242::SettlementBank ||
        node->kind == NodeKind242::ReviewBank) {
      total += node->settlement_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock adjudication need over distinct
// settlement-bank / transfer-bank authoring nodes, milli
// units/day.
inline std::int64_t total_adjudication_need242(
    const Facility242& facility) {
  std::int64_t total = 0;
  for (const Node242* node : distinct_nodes242(facility))
    if (node->kind == NodeKind242::SettlementBank ||
        node->kind == NodeKind242::ReviewBank)
      total += node->adjudication_need_milli_units_day;
  return total;
}

// Mean reviewer need over distinct settlement-bank /
// transfer-bank authoring nodes, milli units/day;
// zero with no authoring node.
inline std::int64_t mean_reviewer_need242(
    const Facility242& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node242* node : distinct_nodes242(facility))
    if (node->kind == NodeKind242::SettlementBank ||
        node->kind == NodeKind242::ReviewBank) {
      total += node->reviewer_need_milli_units_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state242(const State242& state) {
  if (!state.authored_only)
    return detail::err242("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxFacilitys242)
    return detail::err242(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_facility < 1 ||
      state.max_nodes_per_facility > kMaxNodesPerFacility242)
    return detail::err242(
        "MaxNodesInvalid",
        "max_nodes_per_facility=" +
            std::to_string(state.max_nodes_per_facility));
  if (state.max_links_per_facility < 1 ||
      state.max_links_per_facility >
          kMaxLinksPerFacility242)
    return detail::err242(
        "MaxLinksInvalid",
        "max_links_per_facility=" +
            std::to_string(state.max_links_per_facility));
  if (state.max_total_length_per_facility < 1 ||
      state.max_total_length_per_facility > 4000000000000LL)
    return detail::err242(
        "MaxTotalLengthInvalid",
        "max_total_length_per_facility=" +
            std::to_string(state.max_total_length_per_facility));
  if (state.facilities.size() > kMaxFacilitys242)
    return detail::err242(
        "FacilityCountOverCap",
        "count=" + std::to_string(state.facilities.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Facility242& facility : state.facilities) {
    if (!detail::valid_id242(facility.id, kMaxIdLength242))
      return detail::err242("FacilityIdInvalid",
                            "id=" + facility.id);
    if (facility.name.size() > kMaxNameLength242 ||
        !detail::control_free242(facility.name))
      return detail::err242("FacilityNameInvalid",
                            "id=" + facility.id);
    if (!wide(facility.service_span_milli_km) ||
        !wide(facility.site_area_milli_m2) ||
        !wide(facility.response_power_milli_kw) ||
        !wide(facility.daily_settlement_demand_milli_units) ||
        !wide(facility.daily_settlement_capacity_milli_units) ||
        !wide(facility.resource_inbound_milli_units_day) ||
        !wide(facility.resource_outbound_milli_units_day) ||
        !wide(facility.resource_losses_milli_units_day) ||
        !wide(facility.availability_share_milli_permille) ||
        !wide(facility.temperature_milli_c))
      return detail::err242("FacilityParameterInvalid",
                            "id=" + facility.id);
    if (facility.nodes.size() > kMaxNodesPerFacility242)
      return detail::err242(
          "NodeCountOverCap",
          "id=" + facility.id +
              ":count=" + std::to_string(facility.nodes.size()));
    for (const Node242& node : facility.nodes) {
      if (!detail::valid_id242(node.id, kMaxNodeIdLength242))
        return detail::err242(
            "NodeIdInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength242 ||
          !detail::control_free242(node.name))
        return detail::err242(
            "NodeNameInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.settlement_readiness_share_milli_permille) ||
          !wide(node.adjudication_capacity_milli_units_day) ||
          !wide(node.net_resource_transfer_milli_units_day) ||
          !wide(node.assigned_reviewers_milli_units) ||
          !wide(node.reviewer_capacity_milli_units) ||
          !wide(node.settlement_stage_milli) ||
          !wide(node.adjudication_need_milli_units_day) ||
          !wide(node.reviewer_need_milli_units_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err242(
            "NodeParameterInvalid",
            "facility=" + facility.id + ":node=" + node.id);
    }
    if (facility.links.size() > kMaxLinksPerFacility242)
      return detail::err242(
          "LinkCountOverCap",
          "id=" + facility.id + ":count=" +
              std::to_string(facility.links.size()));
    for (const Link242& link : facility.links) {
      if (!detail::valid_id242(link.id, kMaxNodeIdLength242))
        return detail::err242(
            "LinkIdInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength242 ||
          !detail::control_free242(link.name))
        return detail::err242(
            "LinkNameInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (!detail::valid_id242(link.from_node,
                               kMaxNodeIdLength242) ||
          !detail::valid_id242(link.to_node,
                               kMaxNodeIdLength242))
        return detail::err242(
            "LinkNodeInvalid",
            "facility=" + facility.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.leg_count_milli) ||
          !wide(link.reviewer_capacity_milli_persons) ||
          !wide(link.service_radius_milli_km) ||
          !wide(link.adjudication_loss_share_milli_permille) ||
          !wide(link.adjudication_transfer_milli_units_day) ||
          !wide(link.adjudication_capacity_milli_units_day) ||
          !wide(link.adjudication_loss_milli_units_day))
        return detail::err242(
            "LinkParameterInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic242 {
  DiagnosticKind242 kind =
      DiagnosticKind242::ParameterOutOfRange;
  std::string entity;     // facility / node / link / facilities
  std::string subject;    // facility id (or facilities)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // facility row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic242 make_diagnostic242(
    DiagnosticKind242 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic242 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err242(diagnostic_kind_name242(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain242 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain242> facility_domains242(
    const Facility242& facility) {
  std::vector<ParamDomain242> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain242 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("service_span_milli_km", facility.service_span_milli_km,
      kMinServiceSpanMilliKm242, kMaxServiceSpanMilliKm242);
  add("site_area_milli_m2", facility.site_area_milli_m2,
      1, kMaxSiteAreaMilliM2_242);
  add("response_power_milli_kw", facility.response_power_milli_kw,
      0, kMaxOperatingPowerMilliKw242);
  add("daily_settlement_demand_milli_units",
      facility.daily_settlement_demand_milli_units, 0,
      kMaxDailySettlementMilliUnits242);
  add("daily_settlement_capacity_milli_units",
      facility.daily_settlement_capacity_milli_units, 0,
      kMaxDailySettlementMilliUnits242);
  add("resource_inbound_milli_units_day",
      facility.resource_inbound_milli_units_day, 0,
      kMaxInsuranceCategoryMilliUnitsDay242);
  add("resource_outbound_milli_units_day",
      facility.resource_outbound_milli_units_day, 0, kMaxInsuranceCategoryMilliUnitsDay242);
  add("resource_losses_milli_units_day",
      facility.resource_losses_milli_units_day, 0,
      kMaxInsuranceCategoryMilliUnitsDay242);
  add("availability_share_milli_permille",
      facility.availability_share_milli_permille, 0,
      kMaxAvailabilityShareMilliPermille242);
  add("temperature_milli_c", facility.temperature_milli_c,
      kMinTemperatureMilliC242, kMaxTemperatureMilliC242);
  return domains;
}
inline std::vector<ParamDomain242> node_domains242(
    const Node242& node) {
  std::vector<ParamDomain242> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain242 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM242,
      kMaxCoordinateMilliM242);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM242,
      kMaxCoordinateMilliM242);
  add("settlement_readiness_share_milli_permille",
      node.settlement_readiness_share_milli_permille,
      kMinSettlementReadinessShareMilliPermille242,
      kMaxSettlementReadinessShareMilliPermille242);
  add("adjudication_capacity_milli_units_day", node.adjudication_capacity_milli_units_day,
      0, kMaxNodeLineCapacityMilliUnitsDay242);
  add("net_resource_transfer_milli_units_day", node.net_resource_transfer_milli_units_day,
      -kMaxNetResourceTransferMilliUnitsDay242, kMaxNetResourceTransferMilliUnitsDay242);
  add("assigned_reviewers_milli_units", node.assigned_reviewers_milli_units,
      0, kMaxOccupiedReviewerMilliUnits242);
  add("reviewer_capacity_milli_units",
      node.reviewer_capacity_milli_units, 0,
      kMaxOccupiedReviewerMilliUnits242);
  add("settlement_stage_milli", node.settlement_stage_milli, 0,
      kMaxHandlingStageMilli242);
  add("adjudication_need_milli_units_day",
      node.adjudication_need_milli_units_day, 0,
      kMaxAdjudicationNeedMilliUnitsDay242);
  add("reviewer_need_milli_units_day",
      node.reviewer_need_milli_units_day, 0,
      kMaxReviewerNeedMilliUnitsDay242);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC242, kMaxTemperatureMilliC242);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC242, kMaxTemperatureMilliC242);
  return domains;
}
inline std::vector<ParamDomain242> link_domains242(
    const Link242& link) {
  std::vector<ParamDomain242> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain242 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm242);
  add("leg_count_milli", link.leg_count_milli,
      kMinLegCountMilli242, kMaxLegCountMilli242);
  add("reviewer_capacity_milli_persons", link.reviewer_capacity_milli_persons, kMinReviewerCapacityMilliPersons242,
      kMaxReviewerCapacityMilliPersons242);
  add("service_radius_milli_km", link.service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm242);
  add("adjudication_loss_share_milli_permille",
      link.adjudication_loss_share_milli_permille, 0,
      kMaxAdjudicationLossShareMilliPermille242);
  add("adjudication_transfer_milli_units_day", link.adjudication_transfer_milli_units_day, 0,
      kMaxLinkTransferMilliUnitsDay242);
  add("adjudication_capacity_milli_units_day",
      link.adjudication_capacity_milli_units_day, 0,
      kMaxLinkTransferMilliUnitsDay242);
  add("adjudication_loss_milli_units_day", link.adjudication_loss_milli_units_day, 0,
      kMaxAdjudicationLossMilliUnitsDay242);
  return domains;
}
// First facility_kind rule the facility breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string facility_kind_conflict242(
    const Facility242& facility, std::string* field) {
  const FacilityKindRange242 range =
      facility_kind_range242(facility.kind);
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
inline std::string link_conflict242(
    const Facility242& facility, const Link242& link,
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
  if (link.kind == LinkKind242::InsuranceReviewRoute &&
      facility.kind != FacilityKind242::SettlementCenter &&
      facility.kind != FacilityKind242::InsuranceReviewStation &&
      facility.kind != FacilityKind242::DrugCatalogStation &&
      facility.kind != FacilityKind242::RemoteSettlementStation)
    return conflict(
        "kind",
        std::string("kind=insurance_review_route:facility_kind=") +
            facility_kind_name242(facility.kind) +
            ":expected=settlement_center_or_insurance_review_station_or_"
            "drug_catalog_station_or_remote_settlement_station");
  if (link.channel_class == ChannelClass242::EmergencySettlementDispatch &&
      facility.kind != FacilityKind242::EmergencyMedicalFundCenter &&
      facility.kind != FacilityKind242::InsuranceReviewStation &&
      facility.kind != FacilityKind242::DrugCatalogStation)
    return conflict(
        "channel_class",
        std::string("channel_class=emergency_settlement_dispatch:facility_kind=") +
            facility_kind_name242(facility.kind) +
            ":expected=emergency_medical_fund_center_or_insurance_review_station_or_"
            "drug_catalog_station");
  if (facility.kind == FacilityKind242::EmergencyMedicalFundCenter &&
      link.channel_class != ChannelClass242::EmergencySettlementDispatch)
    return conflict(
        "channel_class",
        std::string("channel_class=") +
            channel_class_name242(link.channel_class) +
            ":facility_kind=emergency_medical_fund_center:expected=emergency_settlement_dispatch");
  if (facility.kind == FacilityKind242::FundAuditStation &&
      link.service_radius_milli_km >
          kMaxFundAuditStationServiceRadiusMilliDm242)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=fund_audit_station:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxFundAuditStationServiceRadiusMilliDm242));
  if (facility.kind == FacilityKind242::CommunityMedicalStation &&
      link.service_radius_milli_km >
          kMaxCommunityMedicalStationServiceRadiusMilliDm242)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=community_medical_station:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxCommunityMedicalStationServiceRadiusMilliDm242));
  if (facility.kind == FacilityKind242::EmergencyMedicalFundCenter &&
      link.adjudication_loss_share_milli_permille >
          kMaxEmergencyMedicalFundCenterAdjudicationLossShareMilliPermille242)
    return conflict(
        "adjudication_loss_share_milli_permille",
        "facility_kind=emergency_medical_fund_center:adjudication_loss_share_milli_permille=" +
            std::to_string(link.adjudication_loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxEmergencyMedicalFundCenterAdjudicationLossShareMilliPermille242));
  if (link.service_radius_milli_km >= 0 &&
      link.service_radius_milli_km <
          facility.service_span_milli_km &&
      facility.service_span_milli_km >=
          kMinServiceSpanMilliKm242 &&
      facility.service_span_milli_km <=
          kMaxServiceSpanMilliKm242)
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
  const Node242* from = facility.find_node(link.from_node);
  const Node242* to = facility.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind242::MedicalInsuranceStationRoad &&
        from->kind != NodeKind242::AuditReviewBench &&
        to->kind != NodeKind242::AuditReviewBench)
      return conflict(
          "kind",
          "kind=medical_insurance_station_road:from_kind=" +
              std::string(node_kind_name242(from->kind)) +
              ":to_kind=" + node_kind_name242(to->kind) +
              ":expected=audit_review_bench_node_at_an_end");
    if (link.kind == LinkKind242::BackupReviewRoute &&
        from->kind != NodeKind242::ClaimArchiveYard &&
        from->kind != NodeKind242::ReimbursementLane &&
        to->kind != NodeKind242::ClaimArchiveYard &&
        to->kind != NodeKind242::ReimbursementLane)
      return conflict(
          "kind",
          "kind=backup_review_route:from_kind=" +
              std::string(node_kind_name242(from->kind)) +
              ":to_kind=" + node_kind_name242(to->kind) +
              ":expected=claim_archive_yard_or_reimbursement_lane_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored adjudication_loss disagrees with adjudication transfer times
// adjudication-loss share; empty when it agrees within ten
// percent plus 1000 milli units/day.
inline std::string adjudication_loss_conflict242(
    const Link242& link, std::string* field) {
  const std::int64_t expected =
      expected_adjudication_loss242(link);
  const std::int64_t tolerance =
      1000 + (expected > 0 ? expected / 10 : 0);
  const std::int64_t delta =
      link.adjudication_loss_milli_units_day > expected
          ? link.adjudication_loss_milli_units_day - expected
          : expected - link.adjudication_loss_milli_units_day;
  if (delta <= tolerance) {
    field->clear();
    return "";
  }
  *field = "adjudication_loss_milli_units_day";
  return "adjudication_loss_milli_units_day=" +
         std::to_string(link.adjudication_loss_milli_units_day) +
         ":load_times_adjudication_loss_share=" +
         std::to_string(expected) +
         ":tolerance=" + std::to_string(tolerance);
}
inline std::string link_signature242(
    const Link242& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name242(link.kind) + "|" +
         channel_class_name242(link.channel_class) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.leg_count_milli) + "|" +
         std::to_string(link.reviewer_capacity_milli_persons) + "|" +
         std::to_string(link.service_radius_milli_km) + "|" +
         std::to_string(link.adjudication_loss_share_milli_permille) + "|" +
         std::to_string(link.adjudication_transfer_milli_units_day) + "|" +
         std::to_string(link.adjudication_capacity_milli_units_day) + "|" +
         std::to_string(link.adjudication_loss_milli_units_day);
}
}  // namespace detail

inline std::vector<Diagnostic242> diagnostics242(
    const State242& state) {
  std::vector<Diagnostic242> out;
  if (state.facilities.size() > state.capacity) {
    out.push_back(detail::make_diagnostic242(
        DiagnosticKind242::CapacityExceeded, "facilities",
        "facilities", "capacity", state.facilities.size(), 0,
        "facilities=" + std::to_string(state.facilities.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility242& facility = state.facilities[i];
    if (!seen_facilities.insert(facility.id).second) {
      out.push_back(detail::make_diagnostic242(
          DiagnosticKind242::DuplicateFacilityId, "facility",
          facility.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank242(facility.name)) {
      out.push_back(detail::make_diagnostic242(
          DiagnosticKind242::EmptyFacilityName, "facility",
          facility.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain242& domain :
         detail::facility_domains242(facility)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic242(
          DiagnosticKind242::ParameterOutOfRange, "facility",
          facility.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::facility_kind_conflict242(facility, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic242(
          DiagnosticKind242::FacilityKindConflict, "facility",
          facility.id, conflict_field, i, 0,
          std::string("facility_kind=") +
              facility_kind_name242(facility.kind) + ":" +
              conflict));
    }
    if (resource_residual242(facility) != 0) {
      out.push_back(detail::make_diagnostic242(
          DiagnosticKind242::ResourceImbalance, "facility",
          facility.id, "resource_inbound_milli_units_day", i, 0,
          "resource_inbound_milli_units_day=" +
              std::to_string(facility.resource_inbound_milli_units_day) +
              ":resource_outbound_milli_units_day=" +
              std::to_string(facility.resource_outbound_milli_units_day) +
              ":resource_losses_milli_units_day=" +
              std::to_string(
                  facility.resource_losses_milli_units_day) +
              ":residual=" +
              std::to_string(resource_residual242(facility)) +
              ":expected=resource_inbound_equals_outbound_plus_losses"));
    }
    if (facility.daily_settlement_demand_milli_units >
        facility.daily_settlement_capacity_milli_units) {
      out.push_back(detail::make_diagnostic242(
          DiagnosticKind242::CapacityExceeded, "facility",
          facility.id, "daily_settlement_capacity_milli_units", i, 0,
          "daily_settlement_demand_milli_units=" +
              std::to_string(
                  facility.daily_settlement_demand_milli_units) +
              ":daily_settlement_capacity_milli_units=" +
              std::to_string(
                  facility.daily_settlement_capacity_milli_units)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node242& node : facility.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node242& node = facility.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::DuplicateNodeId, "node",
            facility.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain242& domain :
           detail::node_domains242(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::ParameterOutOfRange, "node",
            facility.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree242(facility, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::IsolatedNode, "node", facility.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name242(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind242::ReviewGate &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=review_gate:degree=" +
                std::to_string(degree) +
                ":expected=review_gate_degree_one"));
      } else if (node.kind == NodeKind242::SettlementOffice &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=settlement_office:degree=" +
                std::to_string(degree) +
                ":expected=adjudication_degree_at_least_two"));
      }
      // Net resource transfer sign must agree with the node kind:
      // settlement_kiosk >= 0, review_bank <= 0, passive
      // exactly 0, settlement_bank either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind242::SettlementKiosk &&
          node.kind != NodeKind242::ReviewBank &&
          node.kind != NodeKind242::SettlementBank;
      if ((node.kind == NodeKind242::SettlementKiosk &&
           node.net_resource_transfer_milli_units_day < 0) ||
          (node.kind == NodeKind242::ReviewBank &&
           node.net_resource_transfer_milli_units_day > 0) ||
          (passive && node.net_resource_transfer_milli_units_day != 0)) {
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::TopologyConflict, "node",
            facility.id, node.id + ":net_resource_transfer_milli_units_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name242(node.kind) +
                ":net_resource_transfer_milli_units_day=" +
                std::to_string(node.net_resource_transfer_milli_units_day) +
                ":expected=net_transfer_sign_matches_kind"));
      }
      if (node.net_resource_transfer_milli_units_day >
              node.adjudication_capacity_milli_units_day ||
          node.net_resource_transfer_milli_units_day <
              -node.adjudication_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::CapacityExceeded, "node",
            facility.id, node.id + ":adjudication_capacity_milli_units_day",
            i, s,
            "node=" + node.id + ":net_resource_transfer_milli_units_day=" +
                std::to_string(node.net_resource_transfer_milli_units_day) +
                ":adjudication_capacity_milli_units_day=" +
                std::to_string(node.adjudication_capacity_milli_units_day)));
      }
      if (node.kind != NodeKind242::SettlementBank &&
          (node.assigned_reviewers_milli_units != 0 ||
           node.reviewer_capacity_milli_units != 0)) {
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::TopologyConflict, "node",
            facility.id, node.id + ":assigned_reviewers_milli_units",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name242(node.kind) +
                ":assigned_reviewers_milli_units=" +
                std::to_string(node.assigned_reviewers_milli_units) +
                ":reviewer_capacity_milli_units=" +
                std::to_string(
                    node.reviewer_capacity_milli_units) +
                ":expected=settlement_bank_node_only"));
      }
      if (node.kind == NodeKind242::SettlementBank &&
          node.net_resource_transfer_milli_units_day != 0 &&
          node.reviewer_capacity_milli_units == 0) {
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::TopologyConflict, "node",
            facility.id, node.id + ":reviewer_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":kind=settlement_bank:net_resource_transfer_milli_units_day=" +
                std::to_string(node.net_resource_transfer_milli_units_day) +
                ":reviewer_capacity_milli_units=0"
                ":expected=reviewer_capacity_for_net_transfer"));
      }
      if (node.assigned_reviewers_milli_units >
          node.reviewer_capacity_milli_units) {
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::CapacityExceeded, "node",
            facility.id, node.id + ":reviewer_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":assigned_reviewers_milli_units=" +
                std::to_string(node.assigned_reviewers_milli_units) +
                ":reviewer_capacity_milli_units=" +
                std::to_string(
                    node.reviewer_capacity_milli_units)));
      }
      // InsuranceCategory definition agreement, backlog,
      // reviewer_saturation and temperature window. Only
      // settlement_bank / review_bank author an insurance category.
      const bool authoring =
          node.kind == NodeKind242::SettlementBank ||
          node.kind == NodeKind242::ReviewBank;
      if ((authoring && node.insurance_category == InsuranceCategory242::Empty) ||
          (!authoring && node.insurance_category != InsuranceCategory242::Empty) ||
          (authoring &&
           (node.settlement_stage_milli < 1000 ||
            node.adjudication_need_milli_units_day <= 0 ||
            node.reviewer_need_milli_units_day <= 0)) ||
          (!authoring &&
           (node.settlement_stage_milli != 0 ||
            node.adjudication_need_milli_units_day != 0 ||
            node.reviewer_need_milli_units_day != 0))) {
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::TopologyConflict, "node",
            facility.id, node.id + ":insurance_category", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name242(node.kind) +
                ":insurance_category=" + insurance_category_name242(node.insurance_category) +
                ":settlement_stage_milli=" +
                std::to_string(node.settlement_stage_milli) +
                ":adjudication_need_milli_units_day=" +
                std::to_string(
                    node.adjudication_need_milli_units_day) +
                ":reviewer_need_milli_units_day=" +
                std::to_string(
                    node.reviewer_need_milli_units_day) +
                ":expected=insurance_category_definition_matches_kind"));
      }
      if (authoring && node.insurance_category != InsuranceCategory242::Empty &&
          node.adjudication_need_milli_units_day > 0 &&
          node.settlement_readiness_share_milli_permille <
              node.adjudication_need_milli_units_day *
                  kBacklogPerAdjudicationNeed242) {
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::BacklogRisk, "node", facility.id,
            node.id + ":settlement_readiness_share_milli_permille", i, s,
            "node=" + node.id +
                ":insurance_category=" + insurance_category_name242(node.insurance_category) +
                ":settlement_readiness_share_milli_permille=" +
                std::to_string(
                    node.settlement_readiness_share_milli_permille) +
                ":adjudication_need_milli_units_day=" +
                std::to_string(
                    node.adjudication_need_milli_units_day) +
                ":expected=settlement_readiness_share_at_least_twenty_per_"
                "adjudication_need"));
      }
      // ReviewerSaturation: assigned reviewers above 900 permille
      // of reviewer capacity; outpatient_settlement_category insurance_category and
      // emergency_medical_fund_center facilities are exempt.
      if (node.kind == NodeKind242::SettlementBank &&
          node.insurance_category != InsuranceCategory242::Empty &&
          node.insurance_category != InsuranceCategory242::OutpatientSettlementCategory &&
          facility.kind != FacilityKind242::EmergencyMedicalFundCenter &&
          node.reviewer_capacity_milli_units > 0 &&
          node.assigned_reviewers_milli_units * 1000 >
              kReviewerSaturationOccupancyPermille242 *
                  node.reviewer_capacity_milli_units) {
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::ReviewerSaturationRisk, "node", facility.id,
            node.id + ":assigned_reviewers_milli_units", i, s,
            "node=" + node.id +
                ":insurance_category=" + insurance_category_name242(node.insurance_category) +
                ":assigned_reviewers_milli_units=" +
                std::to_string(node.assigned_reviewers_milli_units) +
                ":reviewer_capacity_milli_units=" +
                std::to_string(
                    node.reviewer_capacity_milli_units) +
                ":expected=stored_at_most_900_permille_of_"
                "reviewer_capacity_or_outpatient_settlement_category_or_"
                "emergency_medical_fund_center_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (authoring && node.insurance_category != InsuranceCategory242::Empty &&
           (facility.temperature_milli_c <
                node.temp_min_milli_c ||
            facility.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::TemperatureConflict, "node",
            facility.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":insurance_category=" + insurance_category_name242(node.insurance_category) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":facility_temperature_milli_c=" +
                std::to_string(facility.temperature_milli_c) +
                ":expected=ambient_inside_insurance_category_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link242& link = facility.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::DuplicateLink, "link",
            facility.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature242(link))
               .second) {
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::DuplicateLink, "link",
            facility.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain242& domain :
           detail::link_domains242(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::ParameterOutOfRange, "link",
            facility.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict242(facility, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::TopologyConflict, "link",
            facility.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::adjudication_loss_conflict242(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::AdjudicationLossConflict, "link",
            facility.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.adjudication_transfer_milli_units_day >
          link.adjudication_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::CapacityExceeded, "link",
            facility.id,
            link.id + ":adjudication_capacity_milli_units_day", i, s,
            "link=" + link.id +
                ":adjudication_transfer_milli_units_day=" +
                std::to_string(link.adjudication_transfer_milli_units_day) +
                ":adjudication_capacity_milli_units_day=" +
                std::to_string(
                    link.adjudication_capacity_milli_units_day)));
      }
      const bool from_missing =
          node_ids.find(link.from_node) == node_ids.end();
      const bool to_missing =
          node_ids.find(link.to_node) == node_ids.end();
      if (from_missing || to_missing) {
        out.push_back(detail::make_diagnostic242(
            DiagnosticKind242::DanglingNode, "link",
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
    const std::size_t components = component_count242(facility);
    if (components > 1) {
      out.push_back(detail::make_diagnostic242(
          DiagnosticKind242::DisconnectedComponent, "facility",
          facility.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (facility.nodes.size() > state.max_nodes_per_facility) {
      out.push_back(detail::make_diagnostic242(
          DiagnosticKind242::CapacityExceeded, "facility",
          facility.id, "nodes", i, facility.nodes.size(),
          "nodes=" + std::to_string(facility.nodes.size()) +
              ":max_nodes_per_facility=" +
              std::to_string(state.max_nodes_per_facility)));
    }
    if (facility.links.size() >
        state.max_links_per_facility) {
      out.push_back(detail::make_diagnostic242(
          DiagnosticKind242::CapacityExceeded, "facility",
          facility.id, "links", i, facility.links.size(),
          "links=" +
              std::to_string(facility.links.size()) +
              ":max_links_per_facility=" +
              std::to_string(state.max_links_per_facility)));
    }
    const std::int64_t total = total_length242(facility);
    if (total > state.max_total_length_per_facility) {
      out.push_back(detail::make_diagnostic242(
          DiagnosticKind242::CapacityExceeded, "facility",
          facility.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_facility=" +
              std::to_string(state.max_total_length_per_facility)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count242(const State242& state) {
  return diagnostics242(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, facility_kind conflict, settlement_office imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason242(
    const State242& state, const std::string& facility_id) {
  std::size_t rows = 0;
  for (const Facility242& row : state.facilities)
    if (row.id == facility_id) ++rows;
  if (rows > 1) return "DuplicateFacilityId";
  for (const Diagnostic242& diagnostic :
       diagnostics242(state)) {
    if (diagnostic.subject != facility_id) continue;
    if (diagnostic.kind == DiagnosticKind242::EmptyFacilityName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind242::DuplicateFacilityId)
      continue;
    return diagnostic_kind_name242(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct FacilityEvaluation242 {
  std::string facility_id;
  bool known = false;
  bool withheld = true;
  FacilityKind242 kind = FacilityKind242::SettlementCenter;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t adjudication_count = 0;
  std::size_t settlement_kiosk_count = 0;
  std::size_t review_bank_count = 0;
  std::size_t settlement_bank_count = 0;
  std::int64_t total_net_resource_transfer_milli_units_day = 0;
  std::int64_t total_assigned_reviewers_milli_units = 0;
  std::int64_t total_reviewer_capacity_milli_units = 0;
  std::int64_t reviewer_fill_permille = 0;
  std::int64_t mean_settlement_stage_milli = 0;
  std::int64_t total_adjudication_need_milli_units_day = 0;
  std::int64_t mean_reviewer_need_milli_units_day = 0;
  std::size_t distinct_node_kind_count = 0;
  std::size_t distinct_link_kind_count = 0;
  std::size_t distinct_channel_class_count = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_link_adjudication_transfer_milli_units_day = 0;
  std::int64_t total_link_adjudication_capacity_milli_units_day = 0;
  std::int64_t mean_service_radius_milli_km = 0;
  std::int64_t mean_leg_count_milli = 0;
  std::int64_t resource_residual_milli_units_day = 0;
  std::int64_t demand_ratio_permille = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t quality_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline FacilityEvaluation242 evaluate_facility242(
    const State242& state, const std::string& facility_id) {
  FacilityEvaluation242 evaluation;
  evaluation.facility_id = facility_id;
  const Facility242* facility = state.find_facility(facility_id);
  if (facility == nullptr) {
    evaluation.status = detail::err242(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=UnknownFacility");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = facility->kind;
  evaluation.node_count = distinct_nodes242(*facility).size();
  evaluation.link_count =
      distinct_links242(*facility).size();
  evaluation.component_count = component_count242(*facility);
  evaluation.adjudication_count =
      node_kind_count242(*facility, NodeKind242::SettlementOffice);
  evaluation.settlement_kiosk_count =
      node_kind_count242(*facility, NodeKind242::SettlementKiosk);
  evaluation.review_bank_count =
      node_kind_count242(*facility, NodeKind242::ReviewBank);
  evaluation.settlement_bank_count =
      node_kind_count242(*facility, NodeKind242::SettlementBank);
  for (const Node242* node : distinct_nodes242(*facility)) {
    evaluation.total_net_resource_transfer_milli_units_day +=
        node->net_resource_transfer_milli_units_day;
    evaluation.total_assigned_reviewers_milli_units +=
        node->assigned_reviewers_milli_units;
    evaluation.total_reviewer_capacity_milli_units +=
        node->reviewer_capacity_milli_units;
  }
  if (evaluation.total_reviewer_capacity_milli_units > 0)
    evaluation.reviewer_fill_permille =
        evaluation.total_assigned_reviewers_milli_units * 1000 /
        evaluation.total_reviewer_capacity_milli_units;
  evaluation.mean_settlement_stage_milli =
      mean_settlement_stage242(*facility);
  evaluation.total_adjudication_need_milli_units_day =
      total_adjudication_need242(*facility);
  evaluation.mean_reviewer_need_milli_units_day =
      mean_reviewer_need242(*facility);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count242(*facility);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count242(*facility);
  evaluation.distinct_channel_class_count =
      distinct_channel_class_count242(*facility);
  evaluation.total_length_milli_km = total_length242(*facility);
  evaluation.total_link_adjudication_transfer_milli_units_day =
      total_link_adjudication_transfer242(*facility);
  evaluation.total_link_adjudication_capacity_milli_units_day =
      total_link_adjudication_capacity242(*facility);
  evaluation.mean_service_radius_milli_km =
      mean_service_radius242(*facility);
  evaluation.mean_leg_count_milli =
      mean_leg_count242(*facility);
  evaluation.resource_residual_milli_units_day =
      resource_residual242(*facility);
  evaluation.demand_ratio_permille =
      demand_ratio_permille242(*facility);
  evaluation.connectivity_permille =
      connectivity_permille242(*facility);
  evaluation.quality_permille = quality_permille242(*facility);
  const std::string reason =
      detail::withheld_reason242(state, facility_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err242(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct FacilityRow242 {
  std::string facility_id;
  std::string name;
  std::string kind;
  std::int64_t site_area_milli_m2 = 0;
  std::int64_t response_power_milli_kw = 0;
  std::int64_t daily_settlement_demand_milli_units = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t review_bank_count = 0;
  std::int64_t mean_settlement_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<FacilityRow242> facility_rows242(
    const State242& state) {
  const std::vector<Diagnostic242> diagnostics =
      diagnostics242(state);
  std::vector<FacilityRow242> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility242& facility = state.facilities[i];
    FacilityRow242 row;
    row.facility_id = facility.id;
    row.name = facility.name;
    row.kind = facility_kind_name242(facility.kind);
    row.site_area_milli_m2 = facility.site_area_milli_m2;
    row.response_power_milli_kw = facility.response_power_milli_kw;
    row.daily_settlement_demand_milli_units =
        facility.daily_settlement_demand_milli_units;
    row.node_count = distinct_nodes242(facility).size();
    row.link_count = distinct_links242(facility).size();
    row.review_bank_count =
        node_kind_count242(facility, NodeKind242::ReviewBank);
    row.mean_settlement_stage_milli =
        mean_settlement_stage242(facility);
    row.connectivity_permille =
        connectivity_permille242(facility);
    row.demand_ratio_permille =
        demand_ratio_permille242(facility);
    row.status = "ok";
    for (const Diagnostic242& diagnostic : diagnostics) {
      if (diagnostic.subject == facility.id &&
          diagnostic.index == i &&
          diagnostic.entity != "facilities") {
        row.status = diagnostic_kind_name242(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(facility.id).second && row.status == "ok")
      row.status = "DuplicateFacilityId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow242 {
  std::string facility_id;
  std::string link_id;
  std::string kind;
  std::string channel_class;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 0;
  std::int64_t service_radius_milli_km = 0;
  std::int64_t adjudication_transfer_milli_units_day = 0;
  std::string status;
};

inline std::vector<LinkRow242> link_rows242(
    const State242& state) {
  const std::vector<Diagnostic242> diagnostics =
      diagnostics242(state);
  std::vector<LinkRow242> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility242& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link242& link = facility.links[s];
      LinkRow242 row;
      row.facility_id = facility.id;
      row.link_id = link.id;
      row.kind = link_kind_name242(link.kind);
      row.channel_class = channel_class_name242(link.channel_class);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.service_radius_milli_km = link.service_radius_milli_km;
      row.adjudication_transfer_milli_units_day = link.adjudication_transfer_milli_units_day;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic242& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name242(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow242 {
  std::string facility_id;
  std::string node_id;
  std::string kind;
  std::string insurance_category;
  std::int64_t settlement_stage_milli = 0;
  std::int64_t settlement_readiness_share_milli_permille = 0;
  std::int64_t adjudication_need_milli_units_day = 0;
  std::int64_t reviewer_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow242> node_rows242(
    const State242& state) {
  const std::vector<Diagnostic242> diagnostics =
      diagnostics242(state);
  std::vector<NodeRow242> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility242& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node242& node = facility.nodes[s];
      NodeRow242 row;
      row.facility_id = facility.id;
      row.node_id = node.id;
      row.kind = node_kind_name242(node.kind);
      row.insurance_category = insurance_category_name242(node.insurance_category);
      row.settlement_stage_milli = node.settlement_stage_milli;
      row.settlement_readiness_share_milli_permille =
          node.settlement_readiness_share_milli_permille;
      row.adjudication_need_milli_units_day =
          node.adjudication_need_milli_units_day;
      row.reviewer_need_milli_units_day =
          node.reviewer_need_milli_units_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic242& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name242(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary242 {
  std::size_t facility_count = 0;
  std::size_t distinct_facility_count = 0;
  std::size_t node_count = 0;     // distinct facilities/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct facilities (a
  // withheld facility still contributes its authored
  // numbers here, as in road167; the per-facility
  // evaluation is what withholds).
  std::int64_t total_daily_settlement_demand_milli_units = 0;
  std::int64_t mean_daily_settlement_demand_milli_units = 0;
  std::int64_t total_site_area_milli_m2 = 0;
  std::int64_t mean_site_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_resource_outbound_milli_units_day = 0;
  std::int64_t total_resource_inbound_milli_units_day = 0;
  std::int64_t total_resource_losses_milli_units_day = 0;
  std::int64_t total_assigned_reviewers_milli_units = 0;
  std::int64_t total_reviewer_capacity_milli_units = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t review_bank_count = 0;
  std::size_t settlement_bank_count = 0;
  std::int64_t mean_settlement_stage_milli = 0;
  std::int64_t total_adjudication_need_milli_units_day = 0;
  std::size_t withheld_facility_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t facility_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary242 summary242(const State242& state) {
  Summary242 summary;
  summary.facility_count = state.facilities.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t settlement_stage_sum = 0;
  std::set<std::string> seen;
  for (const Facility242& facility : state.facilities) {
    if (!seen.insert(facility.id).second) continue;
    ++summary.distinct_facility_count;
    summary.node_count += distinct_nodes242(facility).size();
    summary.link_count +=
        distinct_links242(facility).size();
    summary.total_daily_settlement_demand_milli_units +=
        facility.daily_settlement_demand_milli_units;
    summary.total_site_area_milli_m2 +=
        facility.site_area_milli_m2;
    summary.total_length_milli_km += total_length242(facility);
    summary.total_resource_outbound_milli_units_day +=
        facility.resource_outbound_milli_units_day;
    summary.total_resource_inbound_milli_units_day +=
        facility.resource_inbound_milli_units_day;
    summary.total_resource_losses_milli_units_day +=
        facility.resource_losses_milli_units_day;
    for (const Node242* node : distinct_nodes242(facility)) {
      summary.total_assigned_reviewers_milli_units +=
          node->assigned_reviewers_milli_units;
      summary.total_reviewer_capacity_milli_units +=
          node->reviewer_capacity_milli_units;
    }
    temperature_sum += facility.temperature_milli_c;
    connectivity_sum += connectivity_permille242(facility);
    summary.review_bank_count +=
        node_kind_count242(facility, NodeKind242::ReviewBank);
    summary.settlement_bank_count +=
        node_kind_count242(facility, NodeKind242::SettlementBank);
    summary.total_adjudication_need_milli_units_day +=
        total_adjudication_need242(facility);
    for (const Node242* node : distinct_nodes242(facility))
      if (node->kind == NodeKind242::SettlementBank ||
          node->kind == NodeKind242::ReviewBank)
        settlement_stage_sum += node->settlement_stage_milli;
    if (evaluate_facility242(state, facility.id).withheld)
      ++summary.withheld_facility_count;
  }
  if (summary.distinct_facility_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_facility_count);
    summary.mean_daily_settlement_demand_milli_units =
        summary.total_daily_settlement_demand_milli_units / distinct;
    summary.mean_site_area_milli_m2 =
        summary.total_site_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.settlement_bank_count +
          summary.review_bank_count >
      0)
    summary.mean_settlement_stage_milli =
        settlement_stage_sum /
        static_cast<std::int64_t>(summary.settlement_bank_count +
                                  summary.review_bank_count);
  const std::vector<Diagnostic242> diagnostics =
      diagnostics242(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic242& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind242::CapacityExceeded)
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
// on its first settlement link (ParameterOutOfRange);
// categoryless_insurance_review_station authors an availability
// share under the insurance_review_station window
// (FacilityKindConflict); imbalanced_settlement_center
// authors resource inbound above resource outbound
// plus resource losses (ResourceImbalance);
// dangling_settlement_center authors a settlement link
// into a node that does not
// exist (DanglingNode); disconnected_settlement_center
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_medical_insurance_bureau row stands last
// (DuplicateFacilityId). north_medical_insurance_bureau,
// district_settlement_center, remote_insurance_review_station,
// ridge_drug_catalog_station and emergency_medical_fund_center_site are clean.
// Known total daily settlement demand 380000000
// milli units, mean daily settlement demand 38000000,
// total site area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct facilities; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the availability share
// into the insurance_review_station window, rebalances
// resource outbound to resource inbound minus resource losses
// losses, repoints the dangling reimbursement_route at
// the settlement_kiosk node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten facilities, 60 nodes, 51 links,
// total length 219001 milli km, total
// resource outbound 390000000 milli units per day,
// mean connectivity 856 permille.
inline State242 make_demo_state242() {
  State242 state;
  state.capacity = 64;
  state.max_nodes_per_facility = 128;
  state.max_links_per_facility = 256;
  state.max_total_length_per_facility = 100000000;

  // Standard six-node / five-link facility:
  // settlement_kiosk, reimbursement_lane, audit_review_bench,
  // review_bank, settlement_bank (inpatient_settlement_category insurance_category,
  // established settlement stage),
  // settlement_bank and review_gate nodes; settlement_dispatch_route,
  // medical_insurance_station_road, insurance_review_route (settlement_dispatch_route outside
  // insurance_review_route facility kinds), connector and
  // settlement links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, FacilityKind242 kind,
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
    Facility242 facility = make_facility242(
        id, id, kind, service_span, area, response_power, demand,
        capacity, inbound, resource_outbound, resource_losses, availability_window,
        temperature);
    const bool insurance_review_route_ok =
        kind == FacilityKind242::SettlementCenter ||
        kind == FacilityKind242::InsuranceReviewStation ||
        kind == FacilityKind242::DrugCatalogStation ||
        kind == FacilityKind242::RemoteSettlementStation;
    const bool emergency_medical_fund_center = kind == FacilityKind242::EmergencyMedicalFundCenter;
    const std::int64_t share = emergency_medical_fund_center ? 10000 : 20000;
    const std::int64_t adjudication_loss = 1000000 * share / 1000000;
    const ChannelClass242 main_channel_class =
        emergency_medical_fund_center ? ChannelClass242::EmergencySettlementDispatch
             : (kind == FacilityKind242::MedicalInsuranceBureau
                    ? ChannelClass242::RecordsContainer
                    : ChannelClass242::SettlementVehicle);
    const ChannelClass242 connector_channel_class =
        emergency_medical_fund_center ? ChannelClass242::EmergencySettlementDispatch : ChannelClass242::RecordsContainer;
    facility.nodes.push_back(make_node242(
        "settlement_kiosk_node", "SettlementKiosk", NodeKind242::SettlementKiosk,
        -12000000, 0, service_span, 5000000, 4000000));
    facility.nodes.push_back(make_node242(
        "reimbursement_lane_node", "ReimbursementLane", NodeKind242::ReimbursementLane,
        -4000000, 0, service_span, 6000000, 0));
    facility.nodes.push_back(make_node242(
        "audit_review_bench_node", "AuditReviewBench",
        NodeKind242::AuditReviewBench, 0, 0, service_span, 4000000, 0));
    facility.nodes.push_back(make_node242(
        "review_bank", "ReviewBank", NodeKind242::ReviewBank, 6000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node242(
        "settlement_bank_node", "SettlementBank", NodeKind242::SettlementBank,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    facility.nodes.push_back(make_node242(
        "review_gate_node", "ReviewGate", NodeKind242::ReviewGate, 10000000,
        0, service_span, 1000000, 0));
    facility.links.push_back(make_link242(
        "inbound_resource", "Inbound resource route", LinkKind242::SettlementDispatchRoute,
        main_channel_class, "settlement_kiosk_node", "reimbursement_lane_node", 12000, 2000,
        70000, service_span, share, 1000000, 2000000, adjudication_loss));
    facility.links.push_back(make_link242(
        "medical_insurance_station_road", "Access link",
        LinkKind242::MedicalInsuranceStationRoad,
        emergency_medical_fund_center ? ChannelClass242::EmergencySettlementDispatch : ChannelClass242::ReviewerShuttle,
        "reimbursement_lane_node", "audit_review_bench_node", 2000, 2000, 70000, service_span,
        share, 1000000, 2000000, adjudication_loss));
    facility.links.push_back(make_link242(
        "review_bank_feed", "ReviewBank feed",
        insurance_review_route_ok ? LinkKind242::InsuranceReviewRoute : LinkKind242::SettlementDispatchRoute,
        main_channel_class, "audit_review_bench_node", "review_bank", 5000, 2000,
        70000, service_span, share, 1000000, 2000000, adjudication_loss));
    facility.links.push_back(make_link242(
        "settlement_bank_tie", "SettlementBank connector", LinkKind242::SettlementConnector,
        connector_channel_class, "reimbursement_lane_node", "settlement_bank_node", 3000, 2000,
        70000, service_span, share, 1000000, 2000000, adjudication_loss));
    facility.links.push_back(make_link242(
        "review_gate_reimbursement_route", "ReviewGate settlement link", LinkKind242::ReimbursementRoute,
        emergency_medical_fund_center ? ChannelClass242::EmergencySettlementDispatch
             : (kind == FacilityKind242::MedicalInsuranceBureau
                    ? ChannelClass242::ReviewAccess
                    : ChannelClass242::SettlementVehicle),
        "review_bank", "review_gate_node", 1000, 2000, 70000, service_span,
        share, 1000000, 2000000, adjudication_loss));
    return facility;
  };

  Facility242 north = standard(
      "north_medical_insurance_bureau", FacilityKind242::MedicalInsuranceBureau, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Facility242 city = standard(
      "district_settlement_center", FacilityKind242::SettlementCenter, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Facility242 harbor = standard(
      "remote_insurance_review_station", FacilityKind242::InsuranceReviewStation, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Facility242 ridge = standard(
      "ridge_drug_catalog_station", FacilityKind242::DrugCatalogStation, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Facility242 emergency_medical_fund_center_site = standard(
      "emergency_medical_fund_center_site", FacilityKind242::EmergencyMedicalFundCenter, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Facility242 broken = standard(
      "broken_main", FacilityKind242::SettlementCenter, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Facility242 categoryless = standard(
      "categoryless_insurance_review_station", FacilityKind242::InsuranceReviewStation, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Facility242 imbalanced = standard(
      "imbalanced_settlement_center", FacilityKind242::SettlementCenter,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Facility242 dangling = standard(
      "dangling_settlement_center", FacilityKind242::SettlementCenter,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link242(
      "ghost_reimbursement_route", "Ghost settlement link", LinkKind242::ReimbursementRoute,
      ChannelClass242::SettlementVehicle, "reimbursement_lane_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Facility242 split = standard(
      "disconnected_settlement_center", FacilityKind242::SettlementCenter,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: settlement_kiosk/reimbursement_lane/audit_review_bench and
  // review_bank/settlement_bank/review_gate (the
  // dangling facility carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "review_bank";
  split.links[2].to_node = "settlement_bank_node";
  split.links[3].from_node = "settlement_bank_node";
  split.links[3].to_node = "review_gate_node";

  state.facilities.push_back(north);
  state.facilities.push_back(city);
  state.facilities.push_back(harbor);
  state.facilities.push_back(ridge);
  state.facilities.push_back(emergency_medical_fund_center_site);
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
inline bool safe_byte242(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text242(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte242(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text242(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte242(static_cast<unsigned char>(c)))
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
    if (safe_byte242(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines242(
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
inline std::vector<std::string> split_fields242(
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
inline bool field_value242(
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
inline bool parse_u64_242(const std::string& text,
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
inline bool parse_i64_242(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_242(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag242(const std::string& text, bool* out) {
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
inline std::string malformed242(const std::string& where) {
  return err242("Malformed", where);
}
inline bool facility_kind_from242(const std::string& name,
                             FacilityKind242* out) {
  const FacilityKind242 all[] = {
      FacilityKind242::MedicalInsuranceBureau,   FacilityKind242::SettlementCenter,
      FacilityKind242::InsuranceReviewStation, FacilityKind242::FundAuditStation,
      FacilityKind242::DrugCatalogStation,     FacilityKind242::RemoteSettlementStation,
      FacilityKind242::EmergencyMedicalFundCenter,    FacilityKind242::CommunityMedicalStation};
  for (FacilityKind242 value : all)
    if (name == facility_kind_name242(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from242(const std::string& name,
                              NodeKind242* out) {
  const NodeKind242 all[] = {
      NodeKind242::SettlementOffice,    NodeKind242::ReviewGate,
      NodeKind242::AuditReviewBench,      NodeKind242::ClaimArchiveYard,
      NodeKind242::ReimbursementLane, NodeKind242::SettlementKiosk,
      NodeKind242::ReviewBank,      NodeKind242::SettlementBank};
  for (NodeKind242 value : all)
    if (name == node_kind_name242(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from242(const std::string& name,
                                 LinkKind242* out) {
  const LinkKind242 all[] = {
      LinkKind242::SettlementDispatchRoute, LinkKind242::InsuranceReviewRoute,
      LinkKind242::SettlementConnector, LinkKind242::MedicalInsuranceStationRoad,
      LinkKind242::BackupReviewRoute,   LinkKind242::ReimbursementRoute};
  for (LinkKind242 value : all)
    if (name == link_kind_name242(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool channel_class_from242(const std::string& name,
                            ChannelClass242* out) {
  const ChannelClass242 all[] = {
      ChannelClass242::SettlementVehicle, ChannelClass242::ReviewerShuttle,
      ChannelClass242::RecordsContainer,  ChannelClass242::ReviewAccess,
      ChannelClass242::EmergencySettlementDispatch,    ChannelClass242::MedicalInsuranceTelemetry};
  for (ChannelClass242 value : all)
    if (name == channel_class_name242(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool insurance_category_from242(const std::string& name,
                         InsuranceCategory242* out) {
  const InsuranceCategory242 all[] = {
      InsuranceCategory242::Empty,   InsuranceCategory242::InpatientSettlementCategory,
      InsuranceCategory242::OutpatientSettlementCategory,     InsuranceCategory242::ChronicDiseaseCategory,
      InsuranceCategory242::WorkInjuryInsuranceCategory,  InsuranceCategory242::MaternityInsuranceCategory,
      InsuranceCategory242::DrugReimbursementCategory, InsuranceCategory242::UnclassifiedCategory};
  for (InsuranceCategory242 value : all)
    if (name == insurance_category_name242(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link242(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed242(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_242(link.substr(prefix.size()), &parsed)) {
    *error = malformed242(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed242(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize242(const State242& state) {
  std::string out = "weftforge-medical_insurance242 1\n";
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
  for (const Facility242& facility : state.facilities) {
    out += "facility id=" + facility.id;
    out += " name=" + detail::encode_text242(facility.name);
    out += " facility_kind=";
    out += facility_kind_name242(facility.kind);
    out += " service_span_milli_km=" +
           std::to_string(facility.service_span_milli_km);
    out += " site_area_milli_m2=" +
           std::to_string(facility.site_area_milli_m2);
    out += " response_power_milli_kw=" +
           std::to_string(facility.response_power_milli_kw);
    out += " daily_settlement_demand_milli_units=" +
           std::to_string(facility.daily_settlement_demand_milli_units);
    out += " daily_settlement_capacity_milli_units=" +
           std::to_string(
               facility.daily_settlement_capacity_milli_units);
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
    for (const Node242& node : facility.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text242(node.name);
      out += " kind=";
      out += node_kind_name242(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " settlement_readiness_share_milli_permille=" +
             std::to_string(node.settlement_readiness_share_milli_permille);
      out += " adjudication_capacity_milli_units_day=" +
             std::to_string(node.adjudication_capacity_milli_units_day);
      out += " net_resource_transfer_milli_units_day=" +
             std::to_string(node.net_resource_transfer_milli_units_day);
      out += " assigned_reviewers_milli_units=" +
             std::to_string(node.assigned_reviewers_milli_units);
      out += " reviewer_capacity_milli_units=" +
             std::to_string(node.reviewer_capacity_milli_units);
      out += " insurance_category=";
      out += insurance_category_name242(node.insurance_category);
      out += " settlement_stage_milli=" +
             std::to_string(node.settlement_stage_milli);
      out += " adjudication_need_milli_units_day=" +
             std::to_string(node.adjudication_need_milli_units_day);
      out += " reviewer_need_milli_units_day=" +
             std::to_string(
                 node.reviewer_need_milli_units_day);
      out += " temp_min_milli_c=" +
             std::to_string(node.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(node.temp_max_milli_c);
      out += "\n";
    }
    for (const Link242& link : facility.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text242(link.name);
      out += " kind=";
      out += link_kind_name242(link.kind);
      out += " channel_class=";
      out += channel_class_name242(link.channel_class);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " leg_count_milli=" +
             std::to_string(link.leg_count_milli);
      out += " reviewer_capacity_milli_persons=" +
             std::to_string(link.reviewer_capacity_milli_persons);
      out += " service_radius_milli_km=" +
             std::to_string(link.service_radius_milli_km);
      out += " adjudication_loss_share_milli_permille=" +
             std::to_string(link.adjudication_loss_share_milli_permille);
      out += " adjudication_transfer_milli_units_day=" +
             std::to_string(link.adjudication_transfer_milli_units_day);
      out += " adjudication_capacity_milli_units_day=" +
             std::to_string(link.adjudication_capacity_milli_units_day);
      out += " adjudication_loss_milli_units_day=" +
             std::to_string(link.adjudication_loss_milli_units_day);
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
inline std::string deserialize242(const std::string& text,
                                  State242* target) {
  if (target == nullptr)
    return detail::err242("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines242(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-medical_insurance242 1")
    return detail::malformed242("header");
  State242 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields242(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value242(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value242(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value242(fields, 3,
                                "max_nodes_per_facility",
                                &max_nodes) ||
        !detail::field_value242(fields, 4,
                                "max_links_per_facility",
                                &max_links) ||
        !detail::field_value242(
            fields, 5, "max_total_length_per_facility",
            &max_length))
      return detail::malformed242("settings");
    bool authored_only = false;
    if (!detail::parse_flag242(authored, &authored_only))
      return detail::malformed242("settings_authored_only");
    if (!authored_only)
      return detail::err242("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_242(capacity, &parsed) ||
        parsed > kMaxFacilitys242)
      return detail::malformed242("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_242(max_nodes, &parsed) ||
        parsed > kMaxNodesPerFacility242)
      return detail::malformed242("settings_max_nodes");
    candidate.max_nodes_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_242(max_links, &parsed) ||
        parsed > kMaxLinksPerFacility242)
      return detail::malformed242("settings_max_links");
    candidate.max_links_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_242(
            max_length, &candidate.max_total_length_per_facility))
      return detail::malformed242("settings_max_length");
  }
  std::size_t facility_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link242(next(), "facilities",
                                     kMaxFacilitys242,
                                     &facility_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < facility_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields242(next());
    if (fields.size() != 16 || fields[0] != "facility")
      return detail::malformed242("facility_shape");
    Facility242 facility;
    std::string value;
    if (!detail::field_value242(fields, 1, "id", &facility.id))
      return detail::malformed242("facility_id_field");
    if (!detail::field_value242(fields, 2, "name", &value) ||
        !detail::decode_text242(value, &facility.name))
      return detail::malformed242("facility_name_escape");
    if (!detail::field_value242(fields, 3, "facility_kind",
                                &value) ||
        !detail::facility_kind_from242(value, &facility.kind))
      return detail::malformed242("facility_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value242(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_242(value, out);
    };
    if (!number(4, "service_span_milli_km",
                &facility.service_span_milli_km))
      return detail::malformed242("facility_service_span");
    if (!number(5, "site_area_milli_m2",
                &facility.site_area_milli_m2))
      return detail::malformed242("facility_site_area");
    if (!number(6, "response_power_milli_kw",
                &facility.response_power_milli_kw))
      return detail::malformed242("facility_annual_response_power");
    if (!number(7, "daily_settlement_demand_milli_units",
                &facility.daily_settlement_demand_milli_units))
      return detail::malformed242("facility_daily_settlement_demand");
    if (!number(8, "daily_settlement_capacity_milli_units",
                &facility.daily_settlement_capacity_milli_units))
      return detail::malformed242("facility_daily_settlement_capacity");
    if (!number(9, "resource_inbound_milli_units_day",
                &facility.resource_inbound_milli_units_day))
      return detail::malformed242("facility_resource_inbound");
    if (!number(10, "resource_outbound_milli_units_day",
                &facility.resource_outbound_milli_units_day))
      return detail::malformed242("facility_resource_outbound");
    if (!number(11, "resource_losses_milli_units_day",
                &facility.resource_losses_milli_units_day))
      return detail::malformed242("facility_resource_losses");
    if (!number(12, "availability_share_milli_permille",
                &facility.availability_share_milli_permille))
      return detail::malformed242("facility_availability_share");
    if (!number(13, "temperature_milli_c",
                &facility.temperature_milli_c))
      return detail::malformed242("facility_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value242(fields, 14, "nodes", &value) ||
        !detail::parse_u64_242(value, &node_count) ||
        node_count > kMaxNodesPerFacility242)
      return detail::malformed242("facility_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value242(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_242(value, &link_count) ||
        link_count > kMaxLinksPerFacility242)
      return detail::malformed242("facility_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields242(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed242("node_shape");
      Node242 node;
      if (!detail::field_value242(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed242("node_id_field");
      if (!detail::field_value242(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text242(value, &node.name))
        return detail::malformed242("node_name_escape");
      if (!detail::field_value242(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from242(value, &node.kind))
        return detail::malformed242("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value242(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_242(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed242("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed242("node_y");
      if (!node_number(6, "settlement_readiness_share_milli_permille",
                       &node.settlement_readiness_share_milli_permille))
        return detail::malformed242("node_settlement_readiness_share");
      if (!node_number(7, "adjudication_capacity_milli_units_day",
                       &node.adjudication_capacity_milli_units_day))
        return detail::malformed242("node_adjudication_capacity");
      if (!node_number(8, "net_resource_transfer_milli_units_day",
                       &node.net_resource_transfer_milli_units_day))
        return detail::malformed242("node_net_transfer");
      if (!node_number(9, "assigned_reviewers_milli_units",
                       &node.assigned_reviewers_milli_units))
        return detail::malformed242("node_assigned_reviewers");
      if (!node_number(10, "reviewer_capacity_milli_units",
                       &node.reviewer_capacity_milli_units))
        return detail::malformed242("node_reviewer_capacity");
      if (!detail::field_value242(node_fields, 11, "insurance_category",
                                  &value) ||
          !detail::insurance_category_from242(value, &node.insurance_category))
        return detail::malformed242("node_insurance_category");
      if (!node_number(12, "settlement_stage_milli",
                       &node.settlement_stage_milli))
        return detail::malformed242("node_settlement_stage");
      if (!node_number(13, "adjudication_need_milli_units_day",
                       &node.adjudication_need_milli_units_day))
        return detail::malformed242("node_adjudication_need");
      if (!node_number(14, "reviewer_need_milli_units_day",
                       &node.reviewer_need_milli_units_day))
        return detail::malformed242("node_reviewer_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed242("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed242("node_temp_max");
      facility.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields242(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed242("link_shape");
      Link242 link;
      if (!detail::field_value242(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed242("link_id_field");
      if (!detail::field_value242(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text242(value, &link.name))
        return detail::malformed242("link_name_escape");
      if (!detail::field_value242(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from242(value, &link.kind))
        return detail::malformed242("link_kind");
      if (!detail::field_value242(link_fields, 4, "channel_class",
                                  &value) ||
          !detail::channel_class_from242(value, &link.channel_class))
        return detail::malformed242("link_channel_class");
      if (!detail::field_value242(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed242("link_from_node_field");
      if (!detail::field_value242(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed242("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value242(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_242(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed242("link_length");
      if (!link_number(8, "leg_count_milli",
                          &link.leg_count_milli))
        return detail::malformed242("link_leg_count");
      if (!link_number(9, "reviewer_capacity_milli_persons",
                          &link.reviewer_capacity_milli_persons))
        return detail::malformed242("link_section");
      if (!link_number(10, "service_radius_milli_km",
                          &link.service_radius_milli_km))
        return detail::malformed242("link_pressure_rating");
      if (!link_number(11, "adjudication_loss_share_milli_permille",
                          &link.adjudication_loss_share_milli_permille))
        return detail::malformed242("link_adjudication_loss_share");
      if (!link_number(12, "adjudication_transfer_milli_units_day",
                          &link.adjudication_transfer_milli_units_day))
        return detail::malformed242("link_transfer");
      if (!link_number(13, "adjudication_capacity_milli_units_day",
                          &link.adjudication_capacity_milli_units_day))
        return detail::malformed242("link_adjudication_capacity");
      if (!link_number(14, "adjudication_loss_milli_units_day",
                          &link.adjudication_loss_milli_units_day))
        return detail::malformed242("link_adjudication_loss");
      facility.links.push_back(link);
    }
    candidate.facilities.push_back(facility);
  }
  if (next() != "end") return detail::malformed242("missing_end");
  if (at != links.size()) return detail::malformed242("trailing");
  const std::string error = validate_state242(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity242(
    const Diagnostic242& diagnostic) {
  return std::string(diagnostic_kind_name242(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit242(State242* state,
                             State242 candidate) {
  const std::string error = validate_state242(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic242& diagnostic : diagnostics242(*state))
    ++before[diagnostic_identity242(diagnostic)];
  for (const Diagnostic242& diagnostic :
       diagnostics242(candidate)) {
    const std::string identity =
        diagnostic_identity242(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err242("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Facility242* mutable_facility242(State242* state,
                                      const std::string& id) {
  for (Facility242& facility : state->facilities)
    if (facility.id == id) return &facility;
  return nullptr;
}
inline Node242* mutable_node242(Facility242* facility,
                                const std::string& node_id) {
  for (Node242& node : facility->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link242* mutable_link242(
    Facility242* facility, const std::string& link_id) {
  for (Link242& link : facility->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string facility_unknown242(const std::string& id) {
  return err242("FacilityUnknown", "facility=" + id);
}
inline std::string node_unknown242(const std::string& id,
                                   const std::string& node_id) {
  return err242("NodeUnknown",
                "facility=" + id + ":node=" + node_id);
}
inline std::string link_unknown242(
    const std::string& id, const std::string& link_id) {
  return err242("LinkUnknown",
                "facility=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_facility242(State242* state,
                                  const Facility242& facility) {
  if (state == nullptr)
    return detail::err242("NullTarget", "add_facility");
  State242 candidate = *state;
  candidate.facilities.push_back(facility);
  return detail::commit242(state, std::move(candidate));
}

inline std::string remove_facility242(State242* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err242("NullTarget", "remove_facility");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown242(id);
  State242 candidate = *state;
  candidate.facilities.erase(
      std::remove_if(candidate.facilities.begin(),
                     candidate.facilities.end(),
                     [&id](const Facility242& facility) {
                       return facility.id == id;
                     }),
      candidate.facilities.end());
  return detail::commit242(state, std::move(candidate));
}

inline std::string rename_facility_id242(
    State242* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err242("NullTarget", "rename_facility_id");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown242(id);
  State242 candidate = *state;
  detail::mutable_facility242(&candidate, id)->id = new_id;
  return detail::commit242(state, std::move(candidate));
}

inline std::string set_facility_name242(State242* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err242("NullTarget", "set_facility_name");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown242(id);
  State242 candidate = *state;
  detail::mutable_facility242(&candidate, id)->name = name;
  return detail::commit242(state, std::move(candidate));
}

// Facility kind and every facility parameter atomically,
// so no intermediate FacilityKindConflict or
// ResourceImbalance is created.
inline std::string set_facility_params242(
    State242* state, const std::string& id, FacilityKind242 kind,
    std::int64_t service_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t response_power_milli_kw,
    std::int64_t daily_settlement_demand_milli_units,
    std::int64_t daily_settlement_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err242("NullTarget", "set_facility_params");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown242(id);
  State242 candidate = *state;
  Facility242* facility = detail::mutable_facility242(&candidate, id);
  facility->kind = kind;
  facility->service_span_milli_km = service_span_milli_km;
  facility->site_area_milli_m2 = site_area_milli_m2;
  facility->response_power_milli_kw = response_power_milli_kw;
  facility->daily_settlement_demand_milli_units =
      daily_settlement_demand_milli_units;
  facility->daily_settlement_capacity_milli_units =
      daily_settlement_capacity_milli_units;
  facility->resource_inbound_milli_units_day = resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day = resource_outbound_milli_units_day;
  facility->resource_losses_milli_units_day =
      resource_losses_milli_units_day;
  facility->availability_share_milli_permille =
      availability_share_milli_permille;
  facility->temperature_milli_c = temperature_milli_c;
  return detail::commit242(state, std::move(candidate));
}

inline std::string add_node242(State242* state,
                               const std::string& facility_id,
                               const Node242& node) {
  if (state == nullptr)
    return detail::err242("NullTarget", "add_node");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown242(facility_id);
  State242 candidate = *state;
  detail::mutable_facility242(&candidate, facility_id)
      ->nodes.push_back(node);
  return detail::commit242(state, std::move(candidate));
}

inline std::string remove_node242(State242* state,
                                  const std::string& facility_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err242("NullTarget", "remove_node");
  const Facility242* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown242(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown242(facility_id, node_id);
  State242 candidate = *state;
  Facility242* target =
      detail::mutable_facility242(&candidate, facility_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node242& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit242(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same facility, in the
// same candidate.
inline std::string rename_node_id242(
    State242* state, const std::string& facility_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err242("NullTarget", "rename_node_id");
  const Facility242* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown242(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown242(facility_id, node_id);
  State242 candidate = *state;
  Facility242* target =
      detail::mutable_facility242(&candidate, facility_id);
  detail::mutable_node242(target, node_id)->id = new_id;
  for (Link242& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit242(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node242(State242* state,
                               const std::string& facility_id,
                               const Node242& node) {
  if (state == nullptr)
    return detail::err242("NullTarget", "set_node");
  const Facility242* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown242(facility_id);
  if (facility->find_node(node.id) == nullptr)
    return detail::node_unknown242(facility_id, node.id);
  State242 candidate = *state;
  *detail::mutable_node242(
      detail::mutable_facility242(&candidate, facility_id),
      node.id) = node;
  return detail::commit242(state, std::move(candidate));
}

inline std::string add_link242(State242* state,
                                  const std::string& facility_id,
                                  const Link242& link) {
  if (state == nullptr)
    return detail::err242("NullTarget", "add_link");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown242(facility_id);
  State242 candidate = *state;
  detail::mutable_facility242(&candidate, facility_id)
      ->links.push_back(link);
  return detail::commit242(state, std::move(candidate));
}

inline std::string remove_link242(
    State242* state, const std::string& facility_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err242("NullTarget", "remove_link");
  const Facility242* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown242(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown242(facility_id, link_id);
  State242 candidate = *state;
  Facility242* target =
      detail::mutable_facility242(&candidate, facility_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link242& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit242(state, std::move(candidate));
}

inline std::string rename_link_id242(
    State242* state, const std::string& facility_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err242("NullTarget", "rename_link_id");
  const Facility242* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown242(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown242(facility_id, link_id);
  State242 candidate = *state;
  detail::mutable_link242(
      detail::mutable_facility242(&candidate, facility_id),
      link_id)
      ->id = new_id;
  return detail::commit242(state, std::move(candidate));
}

// Kind, channel_class, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or AdjudicationLossConflict is
// created.
inline std::string set_link242(State242* state,
                                  const std::string& facility_id,
                                  const Link242& link) {
  if (state == nullptr)
    return detail::err242("NullTarget", "set_link");
  const Facility242* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown242(facility_id);
  if (facility->find_link(link.id) == nullptr)
    return detail::link_unknown242(facility_id, link.id);
  State242 candidate = *state;
  *detail::mutable_link242(
      detail::mutable_facility242(&candidate, facility_id),
      link.id) = link;
  return detail::commit242(state, std::move(candidate));
}

inline std::string swap_link242(State242* state,
                                   const std::string& facility_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err242("NullTarget", "swap_link");
  const Facility242* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown242(facility_id);
  if (facility->find_link(first_id) == nullptr)
    return detail::link_unknown242(facility_id, first_id);
  if (facility->find_link(second_id) == nullptr)
    return detail::link_unknown242(facility_id, second_id);
  State242 candidate = *state;
  Facility242* target =
      detail::mutable_facility242(&candidate, facility_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit242(state, std::move(candidate));
}

inline std::string set_capacity242(State242* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err242("NullTarget", "set_capacity");
  State242 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit242(state, std::move(candidate));
}

inline std::string set_limits242(
    State242* state, std::size_t max_nodes_per_facility,
    std::size_t max_links_per_facility,
    std::int64_t max_total_length_per_facility) {
  if (state == nullptr)
    return detail::err242("NullTarget", "set_limits");
  State242 candidate = *state;
  candidate.max_nodes_per_facility = max_nodes_per_facility;
  candidate.max_links_per_facility = max_links_per_facility;
  candidate.max_total_length_per_facility =
      max_total_length_per_facility;
  return detail::commit242(state, std::move(candidate));
}

inline std::string load_demo242(State242* state) {
  if (state == nullptr)
    return detail::err242("NullTarget", "load_demo");
  State242 candidate = make_demo_state242();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear242(State242* state) {
  if (state == nullptr)
    return detail::err242("NullTarget", "clear");
  State242 candidate = *state;
  candidate.facilities.clear();
  return detail::commit242(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a facility_kind clamp unbalancing settlement_office, a
// link clamp breaking loss time, a connector
// landing on a review_gate) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* facility_field242(
    Facility242* facility, const std::string& field) {
  if (field == "service_span_milli_km")
    return &facility->service_span_milli_km;
  if (field == "site_area_milli_m2")
    return &facility->site_area_milli_m2;
  if (field == "response_power_milli_kw")
    return &facility->response_power_milli_kw;
  if (field == "daily_settlement_demand_milli_units")
    return &facility->daily_settlement_demand_milli_units;
  if (field == "daily_settlement_capacity_milli_units")
    return &facility->daily_settlement_capacity_milli_units;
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
inline std::int64_t* node_field242(Node242* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "settlement_readiness_share_milli_permille")
    return &node->settlement_readiness_share_milli_permille;
  if (field == "adjudication_capacity_milli_units_day")
    return &node->adjudication_capacity_milli_units_day;
  if (field == "net_resource_transfer_milli_units_day")
    return &node->net_resource_transfer_milli_units_day;
  if (field == "assigned_reviewers_milli_units")
    return &node->assigned_reviewers_milli_units;
  if (field == "reviewer_capacity_milli_units")
    return &node->reviewer_capacity_milli_units;
  if (field == "settlement_stage_milli")
    return &node->settlement_stage_milli;
  if (field == "adjudication_need_milli_units_day")
    return &node->adjudication_need_milli_units_day;
  if (field == "reviewer_need_milli_units_day")
    return &node->reviewer_need_milli_units_day;
  if (field == "temp_min_milli_c")
    return &node->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &node->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* link_field242(
    Link242* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "leg_count_milli")
    return &link->leg_count_milli;
  if (field == "reviewer_capacity_milli_persons") return &link->reviewer_capacity_milli_persons;
  if (field == "service_radius_milli_km")
    return &link->service_radius_milli_km;
  if (field == "adjudication_loss_share_milli_permille")
    return &link->adjudication_loss_share_milli_permille;
  if (field == "adjudication_transfer_milli_units_day")
    return &link->adjudication_transfer_milli_units_day;
  if (field == "adjudication_capacity_milli_units_day")
    return &link->adjudication_capacity_milli_units_day;
  if (field == "adjudication_loss_milli_units_day")
    return &link->adjudication_loss_milli_units_day;
  return nullptr;
}
// Rebalance authored insurance_category exactly: resource outbound
// use takes resource inbound minus resource losses;
// resource losses above resource inbound are trimmed to
// resource inbound with zero resource outbound.
inline void rebalance_insurance_category242(Facility242* facility) {
  facility->resource_inbound_milli_units_day = clamp242(
      facility->resource_inbound_milli_units_day, 0,
      kMaxInsuranceCategoryMilliUnitsDay242);
  facility->resource_losses_milli_units_day = clamp242(
      facility->resource_losses_milli_units_day, 0,
      kMaxInsuranceCategoryMilliUnitsDay242);
  if (facility->resource_losses_milli_units_day >
      facility->resource_inbound_milli_units_day)
    facility->resource_losses_milli_units_day =
        facility->resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day =
      facility->resource_inbound_milli_units_day -
      facility->resource_losses_milli_units_day;
}
// Clamp the facility_kind-window fields into the
// window, rebalance insurance_category, raise daily capacity
// to the authored daily demand and raise link
// service radiuss to a raised facility
// length,
// so a facility heal creates no FacilityKindConflict,
// ResourceImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_facility242(Facility242* facility) {
  const FacilityKindRange242 range =
      facility_kind_range242(facility->kind);
  facility->site_area_milli_m2 = clamp242(
      facility->site_area_milli_m2, range.area_lo,
      range.area_hi);
  facility->response_power_milli_kw = clamp242(
      facility->response_power_milli_kw, range.response_power_lo,
      range.response_power_hi);
  facility->availability_share_milli_permille = clamp242(
      facility->availability_share_milli_permille, range.availability_window_lo,
      range.availability_window_hi);
  facility->service_span_milli_km = clamp242(
      facility->service_span_milli_km, range.length_lo,
      range.length_hi);
  facility->temperature_milli_c = clamp242(
      facility->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_insurance_category242(facility);
  if (facility->daily_settlement_demand_milli_units >
      facility->daily_settlement_capacity_milli_units) {
    facility->daily_settlement_capacity_milli_units =
        std::min<std::int64_t>(
            kMaxDailySettlementMilliUnits242,
            facility->daily_settlement_demand_milli_units);
    if (facility->daily_settlement_demand_milli_units >
        facility->daily_settlement_capacity_milli_units)
      facility->daily_settlement_demand_milli_units =
          facility->daily_settlement_capacity_milli_units;
  }
  for (Link242& link : facility->links)
    if (link.service_radius_milli_km >= 0 &&
        link.service_radius_milli_km <
            facility->service_span_milli_km)
      link.service_radius_milli_km =
          facility->service_span_milli_km;
  // Widen insurance_category temperature windows to the
  // settled ambient temperature so a facility heal
  // creates no TemperatureConflict.
  for (Node242& node : facility->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if ((node.kind == NodeKind242::SettlementBank ||
         node.kind == NodeKind242::ReviewBank) &&
        node.insurance_category != InsuranceCategory242::Empty) {
      if (facility->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = facility->temperature_milli_c;
      if (facility->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = facility->temperature_milli_c;
    }
  }
}
// Settle a node net resource transfer / settlement_bank / insurance_category
// state: clamp domains, net resource transfer sign matches
// the kind, net resource transfer within adjudication capacity,
// assigned reviewers only on a settlement_bank node and
// never above settlement_bank capacity, insurance-category definition
// matches the kind, settlement_readiness_share settled out
// of backlog and reviewer_saturation, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// BacklogRisk, ReviewerSaturationRisk or
// TemperatureConflict.
inline void settle_node242(
    Node242* node,
    FacilityKind242 facility_kind =
        FacilityKind242::SettlementCenter) {
  node->x_milli_m = clamp242(node->x_milli_m,
                            -kMaxCoordinateMilliM242,
                            kMaxCoordinateMilliM242);
  node->y_milli_m = clamp242(node->y_milli_m,
                            -kMaxCoordinateMilliM242,
                            kMaxCoordinateMilliM242);
  node->settlement_readiness_share_milli_permille = clamp242(
      node->settlement_readiness_share_milli_permille,
      kMinSettlementReadinessShareMilliPermille242,
      kMaxSettlementReadinessShareMilliPermille242);
  node->adjudication_capacity_milli_units_day = clamp242(
      node->adjudication_capacity_milli_units_day, 0,
      kMaxNodeLineCapacityMilliUnitsDay242);
  node->net_resource_transfer_milli_units_day = clamp242(
      node->net_resource_transfer_milli_units_day, -kMaxNetResourceTransferMilliUnitsDay242,
      kMaxNetResourceTransferMilliUnitsDay242);
  node->assigned_reviewers_milli_units = clamp242(
      node->assigned_reviewers_milli_units, 0,
      kMaxOccupiedReviewerMilliUnits242);
  node->reviewer_capacity_milli_units = clamp242(
      node->reviewer_capacity_milli_units, 0,
      kMaxOccupiedReviewerMilliUnits242);
  if (node->kind == NodeKind242::SettlementKiosk &&
      node->net_resource_transfer_milli_units_day < 0)
    node->net_resource_transfer_milli_units_day = 0;
  if (node->kind == NodeKind242::ReviewBank &&
      node->net_resource_transfer_milli_units_day > 0)
    node->net_resource_transfer_milli_units_day = 0;
  if (node->kind != NodeKind242::SettlementKiosk &&
      node->kind != NodeKind242::ReviewBank &&
      node->kind != NodeKind242::SettlementBank)
    node->net_resource_transfer_milli_units_day = 0;
  node->net_resource_transfer_milli_units_day = clamp242(
      node->net_resource_transfer_milli_units_day, -node->adjudication_capacity_milli_units_day,
      node->adjudication_capacity_milli_units_day);
  if (node->kind != NodeKind242::SettlementBank) {
    node->assigned_reviewers_milli_units = 0;
    node->reviewer_capacity_milli_units = 0;
  } else {
    if (node->reviewer_capacity_milli_units <
        node->assigned_reviewers_milli_units)
      node->reviewer_capacity_milli_units =
          node->assigned_reviewers_milli_units;
    if (node->net_resource_transfer_milli_units_day != 0 &&
        node->reviewer_capacity_milli_units == 0)
      node->reviewer_capacity_milli_units =
          node->net_resource_transfer_milli_units_day > 0
              ? node->net_resource_transfer_milli_units_day
              : -node->net_resource_transfer_milli_units_day;
  }
  node->settlement_stage_milli = clamp242(
      node->settlement_stage_milli, 0, kMaxHandlingStageMilli242);
  node->adjudication_need_milli_units_day = clamp242(
      node->adjudication_need_milli_units_day, 0,
      kMaxAdjudicationNeedMilliUnitsDay242);
  node->reviewer_need_milli_units_day = clamp242(
      node->reviewer_need_milli_units_day, 0,
      kMaxReviewerNeedMilliUnitsDay242);
  node->temp_min_milli_c = clamp242(
      node->temp_min_milli_c, kMinTemperatureMilliC242,
      kMaxTemperatureMilliC242);
  node->temp_max_milli_c = clamp242(
      node->temp_max_milli_c, kMinTemperatureMilliC242,
      kMaxTemperatureMilliC242);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind242::SettlementBank ||
      node->kind == NodeKind242::ReviewBank) {
    if (node->insurance_category == InsuranceCategory242::Empty)
      node->insurance_category = InsuranceCategory242::InpatientSettlementCategory;
    if (node->settlement_stage_milli < 1000)
      node->settlement_stage_milli = 3000;
    if (node->adjudication_need_milli_units_day <= 0)
      node->adjudication_need_milli_units_day = 5000;
    if (node->reviewer_need_milli_units_day <= 0)
      node->reviewer_need_milli_units_day = 8000;
    const std::int64_t backlog_floor =
        node->adjudication_need_milli_units_day *
        kBacklogPerAdjudicationNeed242;
    if (node->settlement_readiness_share_milli_permille < backlog_floor)
      node->settlement_readiness_share_milli_permille = backlog_floor;
    if (node->kind == NodeKind242::SettlementBank &&
        node->insurance_category != InsuranceCategory242::OutpatientSettlementCategory &&
        facility_kind != FacilityKind242::EmergencyMedicalFundCenter &&
        node->reviewer_capacity_milli_units > 0 &&
        node->assigned_reviewers_milli_units * 1000 >
            kReviewerSaturationOccupancyPermille242 *
                node->reviewer_capacity_milli_units)
      node->assigned_reviewers_milli_units =
          kReviewerSaturationOccupancyPermille242 *
              node->reviewer_capacity_milli_units / 1000;
  } else {
    node->insurance_category = InsuranceCategory242::Empty;
    node->settlement_stage_milli = 0;
    node->adjudication_need_milli_units_day = 0;
    node->reviewer_need_milli_units_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// review_gate), excluding the given id; "" when none.
inline std::string anchor_node242(const Facility242& facility,
                                  const std::string& exclude) {
  for (const Node242* node : distinct_nodes242(facility))
    if (node->id != exclude &&
        node->kind != NodeKind242::ReviewGate)
      return node->id;
  return "";
}
inline std::string unique_link_id242(
    const Facility242& facility, const std::string& base) {
  if (facility.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id242(
    const Facility242& facility, const std::string& base) {
  if (facility.find_node(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_node(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / channel_class / facility_kind contradictions
// and settle adjudication_loss on adjudication transfer times adjudication_loss
// share, so a
// link heal creates no TopologyConflict,
// AdjudicationLossConflict or CapacityExceeded.
inline void settle_link242(Facility242* facility, Link242* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node242(*facility, link->from_node);
    if (target.empty()) {
      for (const Node242* node : distinct_nodes242(*facility))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id242(*facility, "heal_gate");
      facility->nodes.push_back(make_node242(
          target, "Heal review_gate", NodeKind242::ReviewGate, 0, 0,
          facility->service_span_milli_km, 1000000, 0));
    } else {
      Node242* node = mutable_node242(facility, target);
      if (node != nullptr && node->kind == NodeKind242::ReviewGate &&
          node_degree242(*facility, target) >= 1) {
        node->kind = NodeKind242::SettlementOffice;
        settle_node242(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind242::InsuranceReviewRoute &&
      facility->kind != FacilityKind242::SettlementCenter &&
      facility->kind != FacilityKind242::InsuranceReviewStation &&
      facility->kind != FacilityKind242::DrugCatalogStation &&
      facility->kind != FacilityKind242::RemoteSettlementStation)
    link->kind = LinkKind242::SettlementConnector;
  if (link->channel_class == ChannelClass242::EmergencySettlementDispatch &&
      facility->kind != FacilityKind242::EmergencyMedicalFundCenter &&
      facility->kind != FacilityKind242::InsuranceReviewStation &&
      facility->kind != FacilityKind242::DrugCatalogStation)
    link->channel_class = ChannelClass242::SettlementVehicle;
  if (facility->kind == FacilityKind242::EmergencyMedicalFundCenter &&
      link->channel_class != ChannelClass242::EmergencySettlementDispatch)
    link->channel_class = ChannelClass242::EmergencySettlementDispatch;
  link->length_milli_km =
      clamp242(link->length_milli_km, 1, kMaxLengthMilliKm242);
  link->leg_count_milli = clamp242(
      (link->leg_count_milli + 500) / 1000 * 1000,
      kMinLegCountMilli242, kMaxLegCountMilli242);
  link->reviewer_capacity_milli_persons = clamp242(
      link->reviewer_capacity_milli_persons,
      kMinReviewerCapacityMilliPersons242,
      kMaxReviewerCapacityMilliPersons242);
  link->service_radius_milli_km = clamp242(
      link->service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm242);
  std::int64_t rating_cap = kMaxServiceRadiusMilliDm242;
  if (facility->kind == FacilityKind242::FundAuditStation)
    rating_cap = kMaxFundAuditStationServiceRadiusMilliDm242;
  if (facility->kind == FacilityKind242::CommunityMedicalStation)
    rating_cap = kMaxCommunityMedicalStationServiceRadiusMilliDm242;
  if (link->service_radius_milli_km > rating_cap)
    link->service_radius_milli_km = rating_cap;
  if (link->service_radius_milli_km <
          facility->service_span_milli_km &&
      facility->service_span_milli_km <= rating_cap &&
      facility->service_span_milli_km >=
          kMinServiceSpanMilliKm242)
    link->service_radius_milli_km =
        facility->service_span_milli_km;
  link->adjudication_loss_share_milli_permille = clamp242(
      link->adjudication_loss_share_milli_permille, 0,
      kMaxAdjudicationLossShareMilliPermille242);
  if (facility->kind == FacilityKind242::EmergencyMedicalFundCenter &&
      link->adjudication_loss_share_milli_permille >
          kMaxEmergencyMedicalFundCenterAdjudicationLossShareMilliPermille242)
    link->adjudication_loss_share_milli_permille =
        kMaxEmergencyMedicalFundCenterAdjudicationLossShareMilliPermille242;
  link->adjudication_transfer_milli_units_day =
      clamp242(link->adjudication_transfer_milli_units_day, 0, kMaxLinkTransferMilliUnitsDay242);
  link->adjudication_capacity_milli_units_day =
      clamp242(link->adjudication_capacity_milli_units_day, 0, kMaxLinkTransferMilliUnitsDay242);
  if (link->adjudication_transfer_milli_units_day > link->adjudication_capacity_milli_units_day)
    link->adjudication_capacity_milli_units_day = link->adjudication_transfer_milli_units_day;
  const Node242* from = facility->find_node(link->from_node);
  const Node242* to = facility->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind242::MedicalInsuranceStationRoad &&
        from->kind != NodeKind242::AuditReviewBench &&
        to->kind != NodeKind242::AuditReviewBench)
      link->kind = LinkKind242::SettlementConnector;
    if (link->kind == LinkKind242::BackupReviewRoute &&
        from->kind != NodeKind242::ClaimArchiveYard &&
        from->kind != NodeKind242::ReimbursementLane &&
        to->kind != NodeKind242::ClaimArchiveYard &&
        to->kind != NodeKind242::ReimbursementLane)
      link->kind = LinkKind242::SettlementConnector;
  }
  link->adjudication_loss_milli_units_day = clamp242(expected_adjudication_loss242(*link), 0,
                                 kMaxAdjudicationLossMilliUnitsDay242);
}
// Placeholder connector link between two nodes, authored
// clean for the facility kind (kind, channel_class,
// service radius at service span,
// adjudication_loss settled, transfer
// under capacity, signature new in the facility).
inline Link242 placeholder_connector_link242(
    const Facility242& facility, const std::string& from,
    const std::string& to) {
  ChannelClass242 channel_class = ChannelClass242::SettlementVehicle;
  std::int64_t circuits = 2000;
  if (facility.kind == FacilityKind242::EmergencyMedicalFundCenter)
    channel_class = ChannelClass242::EmergencySettlementDispatch;
  if (facility.kind == FacilityKind242::FundAuditStation) {
    channel_class = ChannelClass242::ReviewAccess;
    circuits = 1000;
  }
  if (facility.kind == FacilityKind242::CommunityMedicalStation) {
    channel_class = ChannelClass242::MedicalInsuranceTelemetry;
    circuits = 1000;
  }
  const std::int64_t rating = clamp242(
      facility.service_span_milli_km,
      kMinServiceSpanMilliKm242,
      kMaxServiceRadiusMilliDm242);
  const std::int64_t share =
      facility.kind == FacilityKind242::EmergencyMedicalFundCenter ? 10000 : 20000;
  Link242 link = make_link242(
      unique_link_id242(facility, "heal_tie"), "Heal connector",
      LinkKind242::SettlementConnector, channel_class, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link242* existing : distinct_links242(facility))
    signatures.insert(link_signature242(*existing));
  while (signatures.find(link_signature242(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-review_gate node per component where one
// exists), in node-table insurance-category.
inline std::vector<std::string> component_anchors242(
    const Facility242& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node242* node : distinct_nodes242(facility))
    node_ids.insert(node->id);
  for (const Link242* link :
       distinct_links242(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> valid;
  for (const Node242* node : distinct_nodes242(facility)) {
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
      const Node242* workload_node = facility.find_node(member);
      if (workload_node != nullptr &&
          workload_node->kind != NodeKind242::ReviewGate) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first242(State242* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err242("NullTarget", "heal_first");
  const std::vector<Diagnostic242> diagnostics =
      diagnostics242(*state);
  if (diagnostics.empty())
    return detail::err242("NoDiagnostic", "heal_first");
  const Diagnostic242 first = diagnostics.front();
  State242 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind242::CapacityExceeded: {
      if (first.entity == "facilities") {
        candidate.capacity = std::min<std::size_t>(
            kMaxFacilitys242, candidate.facilities.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Facility242& facility = candidate.facilities[first.index];
        Link242& link =
            facility.links[first.sub_index];
        const std::int64_t was =
            link.adjudication_capacity_milli_units_day;
        detail::settle_link242(&facility, &link);
        action = "raised placeholder "
                 "adjudication_capacity_milli_units_day to " +
                 std::to_string(
                     link.adjudication_capacity_milli_units_day) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Facility242& facility = candidate.facilities[first.index];
        Node242& node = facility.nodes[first.sub_index];
        const std::int64_t was_net_transfer =
            node.net_resource_transfer_milli_units_day;
        const std::int64_t was_stored =
            node.assigned_reviewers_milli_units;
        detail::settle_node242(&node);
        action = "settled placeholder net_resource_transfer_milli_units_day " +
                 std::to_string(node.net_resource_transfer_milli_units_day) +
                 " and assigned_reviewers_milli_units " +
                 std::to_string(node.assigned_reviewers_milli_units) +
                 " within authored capacity for node " +
                 node.id + " in " + facility.id + " (was net resource transfer " +
                 std::to_string(was_net_transfer) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_facility =
            std::min<std::size_t>(
                kMaxNodesPerFacility242,
                candidate.facilities[first.index].nodes.size());
        action = "raised authored max_nodes_per_facility to " +
                 std::to_string(
                     candidate.max_nodes_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_facility =
            std::min<std::size_t>(
                kMaxLinksPerFacility242,
                candidate.facilities[first.index]
                    .links.size());
        action = "raised authored max_links_per_facility "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length242(candidate.facilities[first.index]);
        candidate.max_total_length_per_facility =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_facility to " +
            std::to_string(
                candidate.max_total_length_per_facility) +
            " (disclosed placeholder)";
      } else {
        Facility242& facility = candidate.facilities[first.index];
        const std::int64_t was =
            facility.daily_settlement_capacity_milli_units;
        detail::settle_facility242(&facility);
        action = "raised placeholder "
                 "daily_settlement_capacity_milli_units to " +
                 std::to_string(
                     facility.daily_settlement_capacity_milli_units) +
                 " for " + facility.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind242::DuplicateFacilityId: {
      action = "dropped duplicate facility row " + first.subject +
               " (disclosed placeholder)";
      candidate.facilities.erase(
          candidate.facilities.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind242::EmptyFacilityName: {
      Facility242& facility = candidate.facilities[first.index];
      facility.name = "Unnamed facility";
      action = "authored placeholder facility name for " +
               facility.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind242::ParameterOutOfRange: {
      Facility242& facility = candidate.facilities[first.index];
      if (first.entity == "facility") {
        for (const detail::ParamDomain242& domain :
             detail::facility_domains242(facility)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::facility_field242(&facility, domain.field);
          const std::int64_t placeholder = detail::clamp242(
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
        detail::settle_facility242(&facility);
      } else if (first.entity == "node") {
        Node242& node = facility.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain242& domain :
             detail::node_domains242(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field242(&node, domain.field);
          const std::int64_t placeholder = detail::clamp242(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node242(&node);
      } else {
        Link242& link =
            facility.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain242& domain :
             detail::link_domains242(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field242(&link, domain.field);
          const std::int64_t placeholder = detail::clamp242(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) +
                   " for link " + link.id + " in " +
                   facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", adjudication_loss settled, disclosed "
                   "placeholder)";
          *target = placeholder;
        }
        detail::settle_link242(&facility, &link);
      }
      break;
    }
    case DiagnosticKind242::FacilityKindConflict: {
      Facility242& facility = candidate.facilities[first.index];
      const FacilityKindRange242 range =
          facility_kind_range242(facility.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp242(*target, lo, hi);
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
      detail::settle_facility242(&facility);
      action = "authored placeholder " + fixes + " for " +
               facility.id + " facility_kind " +
               facility_kind_name242(facility.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind242::DuplicateNodeId: {
      Facility242& facility = candidate.facilities[first.index];
      action = "dropped duplicate node row " +
               facility.nodes[first.sub_index].id + " in " +
               facility.id + " (disclosed placeholder)";
      facility.nodes.erase(facility.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind242::DuplicateLink: {
      Facility242& facility = candidate.facilities[first.index];
      Link242& link = facility.links[first.sub_index];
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
        // facility, adjudication_loss settled.
        std::set<std::string> signatures;
        for (std::size_t s = 0; s < facility.links.size();
             ++s)
          if (s != first.sub_index)
            signatures.insert(detail::link_signature242(
                facility.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm242; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link242 probe = link;
          if (up <= kMaxLengthMilliKm242) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature242(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature242(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link242(&facility, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", adjudication_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind242::TopologyConflict:
    case DiagnosticKind242::AdjudicationLossConflict: {
      Facility242& facility = candidate.facilities[first.index];
      if (first.entity == "node") {
        Node242& node = facility.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind242 was = node.kind;
          node.kind = was == NodeKind242::ReviewGate
                          ? NodeKind242::SettlementOffice
                          : NodeKind242::ReviewGate;
          detail::settle_node242(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name242(node.kind)) +
                   " for node " + node.id + " in " + facility.id +
                   " (was " + node_kind_name242(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_transfer =
              node.net_resource_transfer_milli_units_day;
          detail::settle_node242(&node);
          action = "settled placeholder net-settlement_office/settlement_bank/insurance_category "
                   "for node " +
                   node.id + " in " + facility.id +
                   " (net_resource_transfer_milli_units_day " +
                   std::to_string(node.net_resource_transfer_milli_units_day) +
                   " was " + std::to_string(was_net_transfer) +
                   ", assigned_reviewers_milli_units " +
                   std::to_string(
                       node.assigned_reviewers_milli_units) +
                   ", reviewer_capacity_milli_units " +
                   std::to_string(
                       node.reviewer_capacity_milli_units) +
                   ", disclosed placeholder)";
        }
      } else {
        Link242& link =
            facility.links[first.sub_index];
        detail::settle_link242(&facility, &link);
        action = "authored placeholder kind/channel_class/"
                 "rating/loss-share/circuit/loss billing "
                 "for link " +
                 link.id + " in " + facility.id + " (kind " +
                 link_kind_name242(link.kind) +
                 ", channel_class " +
                 channel_class_name242(link.channel_class) +
                 ", adjudication_loss_milli_units_day " +
                 std::to_string(link.adjudication_loss_milli_units_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind242::ResourceImbalance: {
      Facility242& facility = candidate.facilities[first.index];
      const std::int64_t was_consumption =
          facility.resource_outbound_milli_units_day;
      detail::rebalance_insurance_category242(&facility);
      action = "rebalanced placeholder "
               "resource_outbound_milli_units_day to " +
               std::to_string(facility.resource_outbound_milli_units_day) +
               " for " + facility.id + " (was " +
               std::to_string(was_consumption) +
               ", resource inbound equals resource outbound plus resource losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind242::DanglingNode: {
      Facility242& facility = candidate.facilities[first.index];
      Link242& link = facility.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&facility](std::string* meter,
                                      const std::string& other) {
        if (facility.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node242(facility, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // review_gate (degree one once attached).
          facility.nodes.push_back(make_node242(
              *meter, *meter, NodeKind242::ReviewGate, 0, 0,
              facility.service_span_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link242(&facility, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + facility.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind242::IsolatedNode: {
      Facility242& facility = candidate.facilities[first.index];
      Node242& node = facility.nodes[first.sub_index];
      std::string target =
          detail::anchor_node242(facility, node.id);
      if (target.empty()) {
        for (const Node242* other : distinct_nodes242(facility))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id242(facility,
                                           "heal_gate");
        facility.nodes.push_back(make_node242(
            target, "Heal review_gate", NodeKind242::ReviewGate, 0,
            0, facility.service_span_milli_km, 1000000, 0));
      }
      const Link242 tie =
          detail::placeholder_connector_link242(facility, node.id,
                                           target);
      facility.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind242::SettlementOffice) {
        node.kind = NodeKind242::ReviewGate;
        detail::settle_node242(&node);
        rekind = ", node rekinded settlement_office to review_gate";
      }
      Node242* target_node =
          detail::mutable_node242(&facility, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind242::ReviewGate &&
          node_degree242(facility, target) > 1) {
        target_node->kind = NodeKind242::SettlementOffice;
        detail::settle_node242(target_node);
        rekind += ", target rekinded review_gate to settlement_office";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind242::DisconnectedComponent: {
      Facility242& facility = candidate.facilities[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors242(facility);
      const Link242 tie =
          detail::placeholder_connector_link242(facility, anchors[0],
                                           anchors[1]);
      facility.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node242* anchor =
            detail::mutable_node242(&facility, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind242::ReviewGate &&
            node_degree242(facility, anchors[a]) > 1) {
          anchor->kind = NodeKind242::SettlementOffice;
          detail::settle_node242(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded review_gate to settlement_office";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind242::BacklogRisk:
    case DiagnosticKind242::ReviewerSaturationRisk:
    case DiagnosticKind242::TemperatureConflict: {
      Facility242& facility = candidate.facilities[first.index];
      Node242& node = facility.nodes[first.sub_index];
      const std::int64_t was_settlement_readiness_share =
          node.settlement_readiness_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node242(&node, facility.kind);
      if (node.kind == NodeKind242::SettlementBank &&
          node.insurance_category != InsuranceCategory242::Empty) {
        if (facility.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = facility.temperature_milli_c;
        if (facility.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = facility.temperature_milli_c;
      }
      action =
          std::string("settled placeholder insurance_category "
                      "definition for node ") +
          node.id + " in " + facility.id +
          " (settlement_readiness_share_milli_permille " +
          std::to_string(
              node.settlement_readiness_share_milli_permille) +
          " was " + std::to_string(was_settlement_readiness_share) +
          ", temp window " +
          std::to_string(node.temp_min_milli_c) + ".." +
          std::to_string(node.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state242(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count242(candidate) >= diagnostics.size())
    return detail::err242(
        "HealNotReducing",
        std::string(diagnostic_kind_name242(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name242(first.kind)) +
              ": " + action;
  return "";
}

inline std::string refuse_runtime_medical_insurance_scheduling242() {
  return detail::err242(
      "RuntimeMedicalInsuranceSchedulingRefused",
      "authored_only=true:runtime_medical_insurance_scheduling=NOT_DONE");
}
inline std::string refuse_runtime_settlement_simulation242() {
  return detail::err242(
      "RuntimeSettlementSimulationRefused",
      "authored_only=true:runtime_settlement_simulation=NOT_DONE");
}
inline std::string refuse_persistence242() {
  return detail::err242("PersistenceRefused",
                        "serialize242=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string refuse_real_window242() {
  return detail::err242("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe242(const State242& state) {
  const Summary242 summary = summary242(state);
  return "MedicalInsurance242 facilities=" +
         std::to_string(summary.facility_count) + " distinct=" +
         std::to_string(summary.distinct_facility_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_settlement_demand_milli_units=" +
         std::to_string(
             summary.total_daily_settlement_demand_milli_units) +
         " mean_daily_settlement_demand_milli_units=" +
         std::to_string(
             summary.mean_daily_settlement_demand_milli_units) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " settlement_banks=" +
         std::to_string(summary.settlement_bank_count) +
         " mean_settlement_stage_milli=" +
         std::to_string(summary.mean_settlement_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_medical_insurance_scheduling=NOT_DONE "
         "runtime_settlement_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe242 {
  bool drawn = false;
  std::string title;
  std::vector<FacilityRow242> facility_rows;
  std::vector<LinkRow242> link_rows;
  std::vector<NodeRow242> node_rows;
  std::vector<Diagnostic242> diagnostics;
  Summary242 summary;
  std::size_t facility_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_settlement_demand_milli_units = 0;
  std::int64_t mean_daily_settlement_demand_milli_units = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t review_bank_count = 0;
  std::int64_t mean_settlement_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult242 {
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
inline void apply_edit242(State242* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text242(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_facility_id242(
    const State242& state, const std::string& base) {
  if (state.find_facility(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_facility(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note242(
    const FacilityEvaluation242& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateFacilityId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult242 render_section242(
    State242* state, Probe242* probe = nullptr) {
  SectionResult242 result;
  Probe242 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe242();
  if (state == nullptr) {
    result.error = detail::err242("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "MedicalInsurance-affairs/settlement facilities (242)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "MedicalInsurance-affairs/settlement facilities (242)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "enwindow157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174/rail175/airport176/basestation177/waterworks178/firerescue179/hospital180/school181/police182/tourism183/retail185/food186/hotel187/office188/residential189/factory190/powerplant191/recycling192/park193/cemetery194/worship195/theatre196/library197/museum198/zoo199/amusement200/cinema201/fitness202/beauty203/pet204/autorepair205/fuelstation206/parking207/transit209/taxi210/courier211/bank212/civic213/court214/prison216/insurance217/telecom218/media219/datacenter220/ecommerce221/freight222/coldchain223/customs224/quality225/meteorology226/seismic227/hydrology228/forestry229/ocean230/miningadmin231/ecoadmin232/emergency233/safety234/market235/traffic236/urban237/health238/education_admin239/civil_affairs240/human_resources241; authored_only, "
      "runtime medical-insurance scheduling NOT_DONE, "
      "runtime settlement simulation NOT_DONE, real "
      "window/click/GPU NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##242"))
    detail::apply_edit242(
        state, load_demo242(state),
        "loaded authored demo (11 facility rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or processed)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##242"))
    detail::apply_edit242(state, clear242(state),
                          "cleared to no facility "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##242")) {
    std::string healed;
    const std::string error = heal_first242(state, &healed);
    detail::apply_edit242(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Review Guidance Station Facility##242")) {
    const std::string id =
        detail::unique_facility_id242(*state, "settlement_center");
    Facility242 facility = make_facility242(
        id, id, FacilityKind242::SettlementCenter, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    facility.nodes.push_back(make_node242(
        "settlement_kiosk_node", "SettlementKiosk", NodeKind242::SettlementKiosk,
        -12000000, 0, 10000, 5000000, 4000000));
    facility.nodes.push_back(make_node242(
        "reimbursement_lane_node", "ReimbursementLane", NodeKind242::ReimbursementLane,
        0, 0, 10000, 6000000, 0));
    facility.nodes.push_back(make_node242(
        "review_bank", "ReviewBank", NodeKind242::ReviewBank, 10000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node242(
        "settlement_bank_node", "SettlementBank", NodeKind242::SettlementBank, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    facility.links.push_back(make_link242(
        "inbound_resource", "Inbound resource route", LinkKind242::SettlementDispatchRoute,
        ChannelClass242::SettlementVehicle, "settlement_kiosk_node", "reimbursement_lane_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link242(
        "review_bank_feed", "ReviewBank feed", LinkKind242::InsuranceReviewRoute,
        ChannelClass242::SettlementVehicle, "reimbursement_lane_node", "review_bank", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link242(
        "settlement_bank_tie", "SettlementBank connector", LinkKind242::SettlementConnector,
        ChannelClass242::RecordsContainer, "reimbursement_lane_node", "settlement_bank_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit242(
        state, add_facility242(state, facility),
        "added settlement_center facility " + id +
            " (settlement_kiosk/reimbursement_lane/review_bank/settlement_bank nodes, "
            "settlement_dispatch_route/insurance_review_route/settlement_connector links)");
  }

  const std::vector<FacilityRow242> facility_rows =
      facility_rows242(*state);
  const std::vector<LinkRow242> link_rows =
      link_rows242(*state);
  const std::vector<NodeRow242> node_rows =
      node_rows242(*state);
  const std::vector<Diagnostic242> diagnostics =
      diagnostics242(*state);
  const Summary242 summary = summary242(*state);
  probe->facility_rows = facility_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->facility_count = summary.facility_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_settlement_demand_milli_units =
      summary.total_daily_settlement_demand_milli_units;
  probe->mean_daily_settlement_demand_milli_units =
      summary.mean_daily_settlement_demand_milli_units;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->review_bank_count = summary.review_bank_count;
  probe->mean_settlement_stage_milli =
      summary.mean_settlement_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu facility definitions (%zu distinct, known "
      "total daily settlement demand %lld milli units, mean "
      "daily settlement demand %lld, total site area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu transfer-bank nodes, mean settlement stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu facility, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.facility_count, summary.distinct_facility_count,
      static_cast<long long>(
          summary.total_daily_settlement_demand_milli_units),
      static_cast<long long>(
          summary.mean_daily_settlement_demand_milli_units),
      static_cast<long long>(summary.total_site_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_facility_count, summary.node_count,
      summary.settlement_bank_count,
      static_cast<long long>(
          summary.mean_settlement_stage_milli),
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
            "##medical_insurance242_connectivity", ImVec2(0.0f, canvas_h),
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
        const Facility242& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation242 evaluation =
            evaluate_facility242(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, response_power %lld)",
            facility.id.c_str(),
            facility_kind_name242(facility.kind),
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
              detail::withheld_note242(evaluation, duplicate);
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
              std::to_string(evaluation.settlement_bank_count) +
              " transfer-bank nodes, mean settlement stage " +
              std::to_string(
                  evaluation.mean_settlement_stage_milli);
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
            "##medical_insurance242_links", ImVec2(0.0f, canvas_h), true,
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
        const Facility242& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation242 evaluation =
            evaluate_facility242(*state, facility.id);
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
          for (const Link242* link :
               distinct_links242(facility)) {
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
              detail::withheld_note242(evaluation, duplicate);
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
        "(settlement_dispatch_route orange, insurance_review_route yellow, "
        "settlement_connector blue, medical_insurance_station_road grey, "
        "backup_review_route purple, reimbursement_route red); "
        "withheld facilities are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic242& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!facility_rows.empty() &&
      ImGui::BeginTable("##medical_insurance242_facilities_table", 7,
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
    ImGui::TableSetupColumn("Daily settlement demand",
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
    for (const FacilityRow242& row : facility_rows) {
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
              row.daily_settlement_demand_milli_units));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text242(row.status);
      ++result.facility_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##medical_insurance242_links_table", 7,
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
    ImGui::TableSetupColumn("Settlement-category / resource transfer",
                            ImGuiTableColumnFlags_WidthFixed,
                            242.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LinkRow242& row : link_rows) {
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
          static_cast<long long>(row.adjudication_transfer_milli_units_day));
      ImGui::TableSetColumnIndex(6);
      detail::status_text242(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Settlement-bank table: authored insurance-category definitions
  // (insurance_category, settlement stage, medical-insurance readiness share, backlog /
  // reviewer need, temperature window) per insurance_category
  // node; empty nodes are in the node rows.
  {
    std::size_t insurance_category_rows = 0;
    for (const NodeRow242& row : node_rows)
      if (row.kind == "settlement_bank") ++insurance_category_rows;
    if (insurance_category_rows > 0 &&
        ImGui::BeginTable("##medical_insurance242_settlement_banks_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Facility",
                              ImGuiTableColumnFlags_WidthFixed,
                              192.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("InsuranceCategory",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / medical-insurance readiness share",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Settlement-category / reviewer need",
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
      for (const NodeRow242& row : node_rows) {
        if (row.kind != "settlement_bank") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.facility_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.insurance_category.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.settlement_stage_milli),
            static_cast<long long>(
                row.settlement_readiness_share_milli_permille));
        ImGui::TableSetColumnIndex(4);
        ImGui::Text(
            "%lld milli units/day, %lld milli h/day",
            static_cast<long long>(
                row.adjudication_need_milli_units_day),
            static_cast<long long>(
                row.reviewer_need_milli_units_day));
        ImGui::TableSetColumnIndex(5);
        ImGui::Text(
            "%lld..%lld milli C",
            static_cast<long long>(row.temp_min_milli_c),
            static_cast<long long>(row.temp_max_milli_c));
        ImGui::TableSetColumnIndex(6);
        ImGui::TextUnformatted(row.kind.c_str());
        ImGui::TableSetColumnIndex(7);
        detail::status_text242(row.status);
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
  probe->footer = describe242(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::medical_insurance242
