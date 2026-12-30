#pragma once

// Shuttleforge editor, 225th cut B group
// (2026-12-30): editor quality / testing
// data layer (quality facility network definitions, node table with
// authored sample-category definitions, quality/testing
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
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section and the firerescue179 fire/rescue section and the hospital180 hospital section and the school181 school section and the police182 police section and the tourism183 tourism section, the retail185 retail section, the food186 food section and the hotel187 hotel section, the office188 office section and the residential189 residential section and the factory190 factory section and the powerplant191 powerplant section and the recycling192 recycling section and the park193 park section, the cemetery194 cemetery section, the worship195 worship section and the theatre196 theatre section and the library197 library section and the museum198 museum section, the zoo199 zoo section and the amusement200 amusement section and the cinema201 cinema section and the fitness202 fitness section and the beauty203 beauty section and the pet204 pet section and the autorepair205 auto-repair section and the fuelstation206 section and the parking207 section and the transit209 section, the taxi210 section, the courier211 section, the bank212 section, the civic213 section and the court214 section, the prison216 section, the insurance217 section and the telecom218 section and the media219 section and the datacenter220 section and the ecommerce221 section and the freight222 section and the coldchain223 section and the customs224 section), not a new panel: quality facilities
// carry what the ecology / agriculture
// / fisheries / mining / logistics / customs
// sections author, so the quality facility definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a quality facility; no node table, no sample-category
// definition, no quality/testing link and no
// resource balance exists in the editor):
//   - facility definitions: id / name / kind
//     (quality_center, testing_laboratory, metrology_center,
//     certification_center, food_safety_testing_station, environmental_monitoring_station,
//     special_equipment_inspection_institute or drug_inspection_institute) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- service span in
//     milli km [100, 1000000], site area
//     in milli m2 [1, 400000000000],
//     testing power in milli kW [0, 300000],
//     daily sample demand and authored daily sample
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
//     states a legal site-area / testing_power
//     / availability-share / service-span /
//     temperature window, see
//     facility_kind_range225: a certification_center
//     authors service span at least 10000 milli km
//     (10 km) and testing power at least
//     30000 milli kW, a metrology_center service span at
//     most 35000 milli km (35 km metrology_center
//     window) and at least ten percent availability
//     share, a drug_inspection_institute ambient at most
//     5 deg C (drug-inspection window), a quality_center service span at
//     least 110000 milli km (110 km)), else
//     FacilityKindConflict. Authored resource must
//     conserve exactly: resource inbound equals
//     resource outbound plus resource losses, else
//     ResourceImbalance; authored daily sample
//     demand over the authored daily sample
//     capacity is CapacityExceeded;
//   - a node table per facility: node id, name,
//     kind (reception_office / sample_gate / screening_bench /
//     overflow_sample_yard / sealed_transfer_lane / client_kiosk /
//     sample_bank / report_bank), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], testing_readiness_share
//     in milli permille [100, 1000000], scheduling
//     capacity in milli units/day [0, 1000000000],
//     signed net resource flow in milli units/day
//     [-1000000000, 1000000000] (positive =
//     client_kiosk supply or report_bank release,
//     negative = sample_bank draw or report_bank
//     filling), assigned analyst and analyst capacity
//     in milli units [0, 1000000000000], and an
//     authored sample-category definition: sample_category (empty /
//     general_product / food_sample / drug_sample / environmental_sample / special_equipment_sample
//     / metrology_instrument / certification_sample), sample stage in
//     milli stages [0, 5000] (1000 booked, 2000
//     scheduled, 3000 ready, 4000 loaded, 5000
//     complete), scheduling need in milli
//     units/day [0, 20000], analyst need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a report_bank or
//     sample_bank authors a non-empty sample category (with stage at least 1000
//     and positive scheduling / analyst need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. A sample_category
//     node whose testing_readiness_share is below twenty
//     milli permille per milli units/day of sample-category
//     need is CongestionRisk; assigned analysts above
//     900 permille of analyst capacity
//     (food_sample sample_category and special_equipment_inspection_institute facilities
//     exempt) is AnalystSaturationRisk; an inverted temperature
//     window, or facility ambient temperature
//     outside the sample-category window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; an sample_gate with degree
//     above one or a reception_office with degree below
//     two is TopologyConflict. Net resource flow must
//     agree with the node kind (a client_kiosk
//     never authors negative net resource flow, a
//     sample_bank never positive, reception_office /
//     sample_gate / screening_bench / overflow_sample_yard /
//     sealed_transfer_lane author exactly zero, a
//     report_bank may fill or release), else
//     TopologyConflict; net resource flow beyond the
//     authored scheduling capacity is
//     CapacityExceeded. Only a report_bank may
//     author assigned analysts or analyst capacity,
//     assigned analysts over analyst capacity is
//     CapacityExceeded, and a report_bank flowing
//     with no analyst capacity is
//     TopologyConflict;
//   - a quality/testing link table per facility:
//     link id, name, kind (quality_route /
//     testing_route / connector / trunk_route /
//     backup_route / client_route), channel_class
//     (sealed_sample_van / sealed_shuttle / sealed_container /
//     client_access / heavy_equipment_dispatch / testing_telemetry), from /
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
//     facility-kind contradictions (a testing_route
//     outside a testing_laboratory / metrology_center / food_safety_testing_station
//     / environmental_monitoring_station facility, a heavy_equipment_dispatch outside
//     a special_equipment_inspection_institute / metrology_center / food_safety_testing_station facility
//     or a non-heavy_equipment_dispatch channel_class inside a special_equipment_inspection_institute,
//     a certification_center link service radius over 30000 or a
//     drug_inspection_institute link service radius over 10000 milli km, a
//     special_equipment_inspection_institute scheduling-loss share over 40000 milli
//     permille, a fractional leg count, a
//     self-loop, a service radius under the
//     service span, a trunk_route
//     touching no screening_bench node, a backup_route
//     touching no overflow_sample_yard or sealed_transfer_lane node)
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
//     client_kiosk / sample_bank / report_bank node
//     counts, total signed net resource flow, total
//     assigned analyst and analyst capacity, occupancy
//     fill in permille, mean sample stage and
//     mean analyst need over sample-bank / testing-bank
//     authoring nodes, total sample-category scheduling need, total link length,
//     mean service radius, total link resource flow
//     and scheduling capacity, resource balance residual,
//     demand ratio in permille (daily sample
//     demand over authored daily sample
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
//     authored-data arithmetic, not a sample-category / analyst or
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
//     length per facility, link resource flow, daily
//     resource demand, node net resource flow,
//     assigned analyst),
//     congestion risk, analyst_saturation and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed link;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize225).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; facility kind and
//     every facility parameter are authored
//     atomically, a node kind, sample-category definition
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
// Honest limits: runtime testing scheduling
// NOT_DONE (nothing here runs a quality facility,
// schedules sample-clearance handling, assigns a sample category,
// advances a sample stage or touches a solver),
// runtime sample simulation NOT_DONE (no resource
// moves over time, no assigned analysts fill or
// release, no testing_readiness_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize225 is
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

namespace wf::editor::quality225 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeTestingSchedulingDone = false;
inline constexpr bool kRuntimeSampleSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredFacilityOnly = true;
inline constexpr std::size_t kAppPanelCount225 = 68;
inline constexpr std::size_t kI18nEntryCount225 = 114;
inline constexpr std::size_t kCjkMergeCount225 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr bool kClaimsSuperior = false;
inline constexpr bool kClaimsParity = false;
inline constexpr std::size_t kMaxFacilitys225 = 256;
inline constexpr std::size_t kMaxNodesPerFacility225 = 1024;
inline constexpr std::size_t kMaxLinksPerFacility225 = 2048;
inline constexpr std::size_t kMaxIdLength225 = 64;
inline constexpr std::size_t kMaxNodeIdLength225 = 48;
inline constexpr std::size_t kMaxNameLength225 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinServiceSpanMilliKm225 = 100;
inline constexpr std::int64_t kMaxServiceSpanMilliKm225 =
    1000000;
inline constexpr std::int64_t kMaxSiteAreaMilliM2225 =
    400000000000LL;
inline constexpr std::int64_t kMaxOperatingPowerMilliKw225 = 300000;
inline constexpr std::int64_t kMaxDailySampleMilliUnits225 =
    2000000000000LL;
inline constexpr std::int64_t kMaxSampleCategoryMilliUnitsDay225 =
    2000000000000LL;
inline constexpr std::int64_t kMaxAvailabilityShareMilliPermille225 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC225 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC225 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM225 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliUnitsDay225 =
    1000000000;
inline constexpr std::int64_t kMaxNetResourceFlowMilliUnitsDay225 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm225 = 10000000;
inline constexpr std::int64_t kMinLegCountMilli225 = 1000;
inline constexpr std::int64_t kMaxLegCountMilli225 = 20000;
inline constexpr std::int64_t kMinCrewCapacityMilliPersons225 = 1000;
inline constexpr std::int64_t kMaxCrewCapacityMilliPersons225 = 200000;
inline constexpr std::int64_t kMaxServiceRadiusMilliDm225 =
    1000000;
inline constexpr std::int64_t kMaxSchedulingLossShareMilliPermille225 = 200000;
inline constexpr std::int64_t kMaxLinkFlowMilliUnitsDay225 =
    1000000000;
inline constexpr std::int64_t kMaxSchedulingLossMilliUnitsDay225 = 1000000000;
inline constexpr std::int64_t
    kMaxOccupiedAnalystMilliUnits225 = 1000000000000LL;
inline constexpr std::int64_t kMaxCertificationCenterServiceRadiusMilliDm225 = 30000;
inline constexpr std::int64_t kMaxDrugInspectionInstituteServiceRadiusMilliDm225 =
    10000;
inline constexpr std::int64_t kMaxSpecialEquipmentInspectionInstituteSchedulingLossShareMilliPermille225 =
    40000;
inline constexpr std::int64_t kMinTestingReadinessShareMilliPermille225 = 100;
inline constexpr std::int64_t kMaxTestingReadinessShareMilliPermille225 =
    1000000;
inline constexpr std::int64_t kMaxHandlingStageMilli225 = 5000;
inline constexpr std::int64_t kMaxSchedulingNeedMilliUnitsDay225 = 20000;
inline constexpr std::int64_t kMaxAnalystNeedMilliUnitsDay225 = 24000;
// Low-grade threshold: testing readiness share (milli
// permille) below this factor times the sample_category
// scheduling need (milli units/day) is CongestionRisk.
inline constexpr std::int64_t kCongestionPerSchedulingNeed225 = 20;
inline constexpr std::int64_t
    kAnalystSaturationOccupancyPermille225 = 900;

enum class FacilityKind225 {
  QualityCenter,
  TestingLaboratory,
  MetrologyCenter,
  CertificationCenter,
  FoodSafetyTestingStation,
  EnvironmentalMonitoringStation,
  SpecialEquipmentInspectionInstitute,
  DrugInspectionInstitute,
};

inline const char* facility_kind_name225(FacilityKind225 facility_kind) {
  switch (facility_kind) {
    case FacilityKind225::QualityCenter: return "quality_center";
    case FacilityKind225::TestingLaboratory: return "testing_laboratory";
    case FacilityKind225::MetrologyCenter: return "metrology_center";
    case FacilityKind225::CertificationCenter: return "certification_center";
    case FacilityKind225::FoodSafetyTestingStation: return "food_safety_testing_station";
    case FacilityKind225::EnvironmentalMonitoringStation: return "environmental_monitoring_station";
    case FacilityKind225::SpecialEquipmentInspectionInstitute: return "special_equipment_inspection_institute";
    case FacilityKind225::DrugInspectionInstitute: return "drug_inspection_institute";
  }
  return "quality_center";
}

// KindWindow that defines a facility_kind. A facility
// authored outside its window is a
// FacilityKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct FacilityKindRange225 {
  std::int64_t area_lo;
  std::int64_t area_hi;
  std::int64_t testing_power_lo;
  std::int64_t testing_power_hi;
  std::int64_t availability_window_lo;
  std::int64_t availability_window_hi;
  std::int64_t length_lo;
  std::int64_t length_hi;
  std::int64_t temperature_lo;
  std::int64_t temperature_hi;
};

inline FacilityKindRange225 facility_kind_range225(
    FacilityKind225 facility_kind) {
  switch (facility_kind) {
    case FacilityKind225::QualityCenter:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case FacilityKind225::TestingLaboratory:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case FacilityKind225::MetrologyCenter:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case FacilityKind225::CertificationCenter:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case FacilityKind225::FoodSafetyTestingStation:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case FacilityKind225::EnvironmentalMonitoringStation:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case FacilityKind225::SpecialEquipmentInspectionInstitute:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case FacilityKind225::DrugInspectionInstitute:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind225 {
  ReceptionOffice,
  SampleGate,
  ScreeningBench,
  OverflowSampleYard,
  SealedTransferLane,
  ClientKiosk,
  SampleBank,
  ReportBank,
};

inline const char* node_kind_name225(NodeKind225 kind) {
  switch (kind) {
    case NodeKind225::ReceptionOffice: return "reception_office";
    case NodeKind225::SampleGate: return "sample_gate";
    case NodeKind225::ScreeningBench:
      return "screening_bench";
    case NodeKind225::OverflowSampleYard: return "overflow_sample_yard";
    case NodeKind225::SealedTransferLane: return "sealed_transfer_lane";
    case NodeKind225::ClientKiosk: return "client_kiosk";
    case NodeKind225::SampleBank: return "sample_bank";
    case NodeKind225::ReportBank: return "report_bank";
  }
  return "reception_office";
}

enum class LinkKind225 {
  QualityRoute,
  TestingRoute,
  Connector,
  TrunkRoute,
  BackupRoute,
  ClientRoute,
};

inline const char* link_kind_name225(LinkKind225 kind) {
  switch (kind) {
    case LinkKind225::QualityRoute: return "quality_route";
    case LinkKind225::TestingRoute: return "testing_route";
    case LinkKind225::Connector: return "connector";
    case LinkKind225::TrunkRoute:
      return "trunk_route";
    case LinkKind225::BackupRoute:
      return "backup_route";
    case LinkKind225::ClientRoute: return "client_route";
  }
  return "quality_route";
}

enum class ChannelClass225 {
  SealedSampleVan,
  SealedShuttle,
  SealedContainer,
  ClientAccess,
  HeavyEquipmentDispatch,
  TestingTelemetry,
};

inline const char* channel_class_name225(ChannelClass225 channel_class) {
  switch (channel_class) {
    case ChannelClass225::SealedSampleVan: return "sealed_sample_van";
    case ChannelClass225::SealedShuttle: return "sealed_shuttle";
    case ChannelClass225::SealedContainer: return "sealed_container";
    case ChannelClass225::ClientAccess: return "client_access";
    case ChannelClass225::HeavyEquipmentDispatch: return "heavy_equipment_dispatch";
    case ChannelClass225::TestingTelemetry: return "testing_telemetry";
  }
  return "sealed_sample_van";
}

enum class SampleCategory225 {
  Empty,
  GeneralProduct,
  FoodSample,
  DrugSample,
  EnvironmentalSample,
  SpecialEquipmentSample,
  MetrologyInstrument,
  CertificationSample,
};

inline const char* sample_category_name225(SampleCategory225 sample_category) {
  switch (sample_category) {
    case SampleCategory225::Empty: return "empty";
    case SampleCategory225::GeneralProduct: return "general_product";
    case SampleCategory225::FoodSample: return "food_sample";
    case SampleCategory225::DrugSample: return "drug_sample";
    case SampleCategory225::EnvironmentalSample: return "environmental_sample";
    case SampleCategory225::SpecialEquipmentSample: return "special_equipment_sample";
    case SampleCategory225::MetrologyInstrument: return "metrology_instrument";
    case SampleCategory225::CertificationSample: return "certification_sample";
  }
  return "empty";
}

enum class DiagnosticKind225 {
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
  AnalystSaturationRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name225(
    DiagnosticKind225 kind) {
  switch (kind) {
    case DiagnosticKind225::DuplicateFacilityId:
      return "DuplicateFacilityId";
    case DiagnosticKind225::EmptyFacilityName:
      return "EmptyFacilityName";
    case DiagnosticKind225::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind225::FacilityKindConflict:
      return "FacilityKindConflict";
    case DiagnosticKind225::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind225::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind225::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind225::SchedulingLossConflict:
      return "SchedulingLossConflict";
    case DiagnosticKind225::ResourceImbalance:
      return "ResourceImbalance";
    case DiagnosticKind225::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind225::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind225::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind225::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind225::CongestionRisk:
      return "CongestionRisk";
    case DiagnosticKind225::AnalystSaturationRisk:
      return "AnalystSaturationRisk";
    case DiagnosticKind225::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err225(const char* name,
                          const std::string& detail) {
  return std::string("Quality225") + name + ":" + detail;
}
inline bool valid_id225(const std::string& id,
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
inline bool blank225(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free225(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp225(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node225 {
  std::string id;
  std::string name;
  NodeKind225 kind = NodeKind225::ReceptionOffice;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t testing_readiness_share_milli_permille = 10000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  // Signed net resource flow: positive client_kiosk
  // response or report_bank release, negative sample_category
  // uptake or report_bank filling, zero for
  // passive node kinds.
  std::int64_t net_resource_flow_milli_units_day = 0;
  // ReportBank only: assigned analyst never above
  // report_bank capacity (CapacityExceeded).
  std::int64_t assigned_analysts_milli_units = 0;
  std::int64_t analyst_capacity_milli_units = 0;
  // Authored sample-category definition. Only a report_bank
  // or sample_bank authors a non-empty sample category;
  // every other node authors empty with zero stage
  // and needs.
  SampleCategory225 sample_category = SampleCategory225::Empty;
  std::int64_t sample_stage_milli = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t analyst_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node225& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           testing_readiness_share_milli_permille == o.testing_readiness_share_milli_permille &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           net_resource_flow_milli_units_day == o.net_resource_flow_milli_units_day &&
           assigned_analysts_milli_units ==
               o.assigned_analysts_milli_units &&
           analyst_capacity_milli_units ==
               o.analyst_capacity_milli_units &&
           sample_category == o.sample_category &&
           sample_stage_milli == o.sample_stage_milli &&
           scheduling_need_milli_units_day ==
               o.scheduling_need_milli_units_day &&
           analyst_need_milli_units_day ==
               o.analyst_need_milli_units_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link225 {
  std::string id;
  std::string name;
  LinkKind225 kind = LinkKind225::QualityRoute;
  ChannelClass225 channel_class = ChannelClass225::SealedSampleVan;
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
  bool operator==(const Link225& o) const {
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

struct Facility225 {
  std::string id;
  std::string name;
  FacilityKind225 kind = FacilityKind225::TestingLaboratory;
  std::int64_t service_span_milli_km = 10000;
  std::int64_t site_area_milli_m2 = 5000000;
  std::int64_t testing_power_milli_kw = 50000;
  std::int64_t daily_sample_demand_milli_units = 60000000;
  // Authored daily capacity, milli units per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_sample_capacity_milli_units = 120000000;
  std::int64_t resource_inbound_milli_units_day = 70000000;
  std::int64_t resource_outbound_milli_units_day = 60000000;
  std::int64_t resource_losses_milli_units_day = 10000000;
  std::int64_t availability_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node225> nodes;
  std::vector<Link225> links;
  const Node225* find_node(const std::string& node_id) const {
    for (const Node225& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link225* find_link(
      const std::string& link_id) const {
    for (const Link225& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Facility225& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           service_span_milli_km == o.service_span_milli_km &&
           site_area_milli_m2 == o.site_area_milli_m2 &&
           testing_power_milli_kw == o.testing_power_milli_kw &&
           daily_sample_demand_milli_units ==
               o.daily_sample_demand_milli_units &&
           daily_sample_capacity_milli_units ==
               o.daily_sample_capacity_milli_units &&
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

struct State225 {
  std::size_t capacity = 64;  // authored facility rows
  // Authored node / link bounds per facility.
  std::size_t max_nodes_per_facility = 128;
  std::size_t max_links_per_facility = 256;
  // Authored total-length bound per facility, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_facility = 100000000;
  std::vector<Facility225> facilities;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateFacilityId diagnostic, never used.
  const Facility225* find_facility(const std::string& id) const {
    for (const Facility225& facility : facilities)
      if (facility.id == id) return &facility;
    return nullptr;
  }
  bool operator==(const State225& o) const {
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

inline State225 make_default_state225() { return State225(); }

inline Node225 make_node225(
    const std::string& id, const std::string& name,
    NodeKind225 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t testing_readiness_share_milli_permille,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t net_resource_flow_milli_units_day,
    std::int64_t assigned_analysts_milli_units = 0,
    std::int64_t analyst_capacity_milli_units = 0) {
  Node225 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.testing_readiness_share_milli_permille = testing_readiness_share_milli_permille;
  node.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  node.net_resource_flow_milli_units_day = net_resource_flow_milli_units_day;
  node.assigned_analysts_milli_units = assigned_analysts_milli_units;
  node.analyst_capacity_milli_units = analyst_capacity_milli_units;
  if (kind == NodeKind225::ReportBank ||
      kind == NodeKind225::SampleBank) {
    // Standard sample-category definition for an testing-bank
    // or sample-bank authoring node; set_node225
    // authors it atomically when a different sample category
    // class is wanted.
    node.sample_category = SampleCategory225::GeneralProduct;
    node.sample_stage_milli = 3000;
    node.scheduling_need_milli_units_day = 5000;
    node.analyst_need_milli_units_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link225 make_link225(
    const std::string& id, const std::string& name,
    LinkKind225 kind, ChannelClass225 channel_class,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t leg_count_milli, std::int64_t crew_capacity_milli_persons,
    std::int64_t service_radius_milli_km,
    std::int64_t scheduling_loss_share_milli_permille,
    std::int64_t scheduling_flow_milli_units_day,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t scheduling_loss_milli_units_day) {
  Link225 link;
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

inline Facility225 make_facility225(
    const std::string& id, const std::string& name,
    FacilityKind225 kind, std::int64_t service_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t testing_power_milli_kw,
    std::int64_t daily_sample_demand_milli_units,
    std::int64_t daily_sample_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Facility225 facility;
  facility.id = id;
  facility.name = name;
  facility.kind = kind;
  facility.service_span_milli_km = service_span_milli_km;
  facility.site_area_milli_m2 = site_area_milli_m2;
  facility.testing_power_milli_kw = testing_power_milli_kw;
  facility.daily_sample_demand_milli_units =
      daily_sample_demand_milli_units;
  facility.daily_sample_capacity_milli_units =
      daily_sample_capacity_milli_units;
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
inline std::vector<const Node225*> distinct_nodes225(
    const Facility225& facility) {
  std::vector<const Node225*> out;
  std::set<std::string> seen;
  for (const Node225& node : facility.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link225*> distinct_links225(
    const Facility225& facility) {
  std::vector<const Link225*> out;
  std::set<std::string> seen;
  for (const Link225& link : facility.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree225(const Facility225& facility,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node225* node : distinct_nodes225(facility))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link225* link :
       distinct_links225(facility)) {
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
inline std::size_t component_count225(
    const Facility225& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node225* node : distinct_nodes225(facility))
    node_ids.insert(node->id);
  for (const Link225* link :
       distinct_links225(facility)) {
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

inline std::size_t node_kind_count225(const Facility225& facility,
                                      NodeKind225 kind) {
  std::size_t count = 0;
  for (const Node225* node : distinct_nodes225(facility))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count225(
    const Facility225& facility, LinkKind225 kind) {
  std::size_t count = 0;
  for (const Link225* link :
       distinct_links225(facility))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count225(
    const Facility225& facility) {
  std::set<int> seen;
  for (const Node225* node : distinct_nodes225(facility))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count225(
    const Facility225& facility) {
  std::set<int> seen;
  for (const Link225* link :
       distinct_links225(facility))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_channel_class_count225(
    const Facility225& facility) {
  std::set<int> seen;
  for (const Link225* link :
       distinct_links225(facility))
    seen.insert(static_cast<int>(link->channel_class));
  return seen.size();
}

inline std::int64_t total_length225(
    const Facility225& facility) {
  std::int64_t total = 0;
  for (const Link225* link :
       distinct_links225(facility))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_scheduling_flow225(
    const Facility225& facility) {
  std::int64_t total = 0;
  for (const Link225* link :
       distinct_links225(facility))
    total += link->scheduling_flow_milli_units_day;
  return total;
}

inline std::int64_t total_link_scheduling_capacity225(
    const Facility225& facility) {
  std::int64_t total = 0;
  for (const Link225* link :
       distinct_links225(facility))
    total += link->scheduling_capacity_milli_units_day;
  return total;
}

// Mean link service radius, milli km; zero with
// no links.
inline std::int64_t mean_service_radius225(
    const Facility225& facility) {
  const std::size_t count = distinct_links225(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link225* link :
       distinct_links225(facility))
    total += link->service_radius_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_leg_count225(
    const Facility225& facility) {
  const std::size_t count = distinct_links225(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link225* link :
       distinct_links225(facility))
    total += link->leg_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// SampleCategory inbound minus resource outbound minus resource losses
// losses,
// milli units per day; zero is exact authored
// resource conservation.
inline std::int64_t resource_residual225(
    const Facility225& facility) {
  return facility.resource_inbound_milli_units_day -
         facility.resource_outbound_milli_units_day -
         facility.resource_losses_milli_units_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille225(
    const Facility225& facility) {
  if (facility.daily_sample_capacity_milli_units <= 0) return 0;
  return facility.daily_sample_demand_milli_units * 1000 /
         facility.daily_sample_capacity_milli_units;
}

// Authored scheduling_loss at the authored reception_office and scheduling_loss
// share, milli units/day: scheduling_flow_milli_units_day *
// scheduling_loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored scheduling_loss is returned so no
// scheduling_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_scheduling_loss225(const Link225& link) {
  if (link.scheduling_flow_milli_units_day < 0 ||
      link.scheduling_flow_milli_units_day > kMaxLinkFlowMilliUnitsDay225 ||
      link.scheduling_loss_share_milli_permille < 0 ||
      link.scheduling_loss_share_milli_permille >
          kMaxSchedulingLossShareMilliPermille225)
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
inline std::int64_t connectivity_permille225(
    const Facility225& facility) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links225(facility).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count225(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count225(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_channel_class_count225(facility)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count225(facility);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille225(
    const Facility225& facility) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille225(facility) / 2);
  const std::int64_t score =
      connectivity_permille225(facility) - penalty;
  return score < 0 ? 0 : score;
}

// Mea sample stage over distinct testing-bank /
// sample-bank authoring nodes, milli stages; zero
// with no authoring node.
inline std::int64_t mean_sample_stage225(
    const Facility225& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node225* node : distinct_nodes225(facility))
    if (node->kind == NodeKind225::ReportBank ||
        node->kind == NodeKind225::SampleBank) {
      total += node->sample_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock scheduling need over distinct
// sample-bank / sample-bank authoring nodes, milli
// units/day.
inline std::int64_t total_scheduling_need225(
    const Facility225& facility) {
  std::int64_t total = 0;
  for (const Node225* node : distinct_nodes225(facility))
    if (node->kind == NodeKind225::ReportBank ||
        node->kind == NodeKind225::SampleBank)
      total += node->scheduling_need_milli_units_day;
  return total;
}

// Mean analyst need over distinct testing-bank /
// sample-bank authoring nodes, milli units/day;
// zero with no authoring node.
inline std::int64_t mean_analyst_need225(
    const Facility225& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node225* node : distinct_nodes225(facility))
    if (node->kind == NodeKind225::ReportBank ||
        node->kind == NodeKind225::SampleBank) {
      total += node->analyst_need_milli_units_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state225(const State225& state) {
  if (!state.authored_only)
    return detail::err225("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxFacilitys225)
    return detail::err225(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_facility < 1 ||
      state.max_nodes_per_facility > kMaxNodesPerFacility225)
    return detail::err225(
        "MaxNodesInvalid",
        "max_nodes_per_facility=" +
            std::to_string(state.max_nodes_per_facility));
  if (state.max_links_per_facility < 1 ||
      state.max_links_per_facility >
          kMaxLinksPerFacility225)
    return detail::err225(
        "MaxLinksInvalid",
        "max_links_per_facility=" +
            std::to_string(state.max_links_per_facility));
  if (state.max_total_length_per_facility < 1 ||
      state.max_total_length_per_facility > 4000000000000LL)
    return detail::err225(
        "MaxTotalLengthInvalid",
        "max_total_length_per_facility=" +
            std::to_string(state.max_total_length_per_facility));
  if (state.facilities.size() > kMaxFacilitys225)
    return detail::err225(
        "FacilityCountOverCap",
        "count=" + std::to_string(state.facilities.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Facility225& facility : state.facilities) {
    if (!detail::valid_id225(facility.id, kMaxIdLength225))
      return detail::err225("FacilityIdInvalid",
                            "id=" + facility.id);
    if (facility.name.size() > kMaxNameLength225 ||
        !detail::control_free225(facility.name))
      return detail::err225("FacilityNameInvalid",
                            "id=" + facility.id);
    if (!wide(facility.service_span_milli_km) ||
        !wide(facility.site_area_milli_m2) ||
        !wide(facility.testing_power_milli_kw) ||
        !wide(facility.daily_sample_demand_milli_units) ||
        !wide(facility.daily_sample_capacity_milli_units) ||
        !wide(facility.resource_inbound_milli_units_day) ||
        !wide(facility.resource_outbound_milli_units_day) ||
        !wide(facility.resource_losses_milli_units_day) ||
        !wide(facility.availability_share_milli_permille) ||
        !wide(facility.temperature_milli_c))
      return detail::err225("FacilityParameterInvalid",
                            "id=" + facility.id);
    if (facility.nodes.size() > kMaxNodesPerFacility225)
      return detail::err225(
          "NodeCountOverCap",
          "id=" + facility.id +
              ":count=" + std::to_string(facility.nodes.size()));
    for (const Node225& node : facility.nodes) {
      if (!detail::valid_id225(node.id, kMaxNodeIdLength225))
        return detail::err225(
            "NodeIdInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength225 ||
          !detail::control_free225(node.name))
        return detail::err225(
            "NodeNameInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.testing_readiness_share_milli_permille) ||
          !wide(node.scheduling_capacity_milli_units_day) ||
          !wide(node.net_resource_flow_milli_units_day) ||
          !wide(node.assigned_analysts_milli_units) ||
          !wide(node.analyst_capacity_milli_units) ||
          !wide(node.sample_stage_milli) ||
          !wide(node.scheduling_need_milli_units_day) ||
          !wide(node.analyst_need_milli_units_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err225(
            "NodeParameterInvalid",
            "facility=" + facility.id + ":node=" + node.id);
    }
    if (facility.links.size() > kMaxLinksPerFacility225)
      return detail::err225(
          "LinkCountOverCap",
          "id=" + facility.id + ":count=" +
              std::to_string(facility.links.size()));
    for (const Link225& link : facility.links) {
      if (!detail::valid_id225(link.id, kMaxNodeIdLength225))
        return detail::err225(
            "LinkIdInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength225 ||
          !detail::control_free225(link.name))
        return detail::err225(
            "LinkNameInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (!detail::valid_id225(link.from_node,
                               kMaxNodeIdLength225) ||
          !detail::valid_id225(link.to_node,
                               kMaxNodeIdLength225))
        return detail::err225(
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
        return detail::err225(
            "LinkParameterInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic225 {
  DiagnosticKind225 kind =
      DiagnosticKind225::ParameterOutOfRange;
  std::string entity;     // facility / node / link / facilities
  std::string subject;    // facility id (or facilities)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // facility row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic225 make_diagnostic225(
    DiagnosticKind225 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic225 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err225(diagnostic_kind_name225(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain225 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain225> facility_domains225(
    const Facility225& facility) {
  std::vector<ParamDomain225> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain225 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("service_span_milli_km", facility.service_span_milli_km,
      kMinServiceSpanMilliKm225, kMaxServiceSpanMilliKm225);
  add("site_area_milli_m2", facility.site_area_milli_m2,
      1, kMaxSiteAreaMilliM2225);
  add("testing_power_milli_kw", facility.testing_power_milli_kw,
      0, kMaxOperatingPowerMilliKw225);
  add("daily_sample_demand_milli_units",
      facility.daily_sample_demand_milli_units, 0,
      kMaxDailySampleMilliUnits225);
  add("daily_sample_capacity_milli_units",
      facility.daily_sample_capacity_milli_units, 0,
      kMaxDailySampleMilliUnits225);
  add("resource_inbound_milli_units_day",
      facility.resource_inbound_milli_units_day, 0,
      kMaxSampleCategoryMilliUnitsDay225);
  add("resource_outbound_milli_units_day",
      facility.resource_outbound_milli_units_day, 0, kMaxSampleCategoryMilliUnitsDay225);
  add("resource_losses_milli_units_day",
      facility.resource_losses_milli_units_day, 0,
      kMaxSampleCategoryMilliUnitsDay225);
  add("availability_share_milli_permille",
      facility.availability_share_milli_permille, 0,
      kMaxAvailabilityShareMilliPermille225);
  add("temperature_milli_c", facility.temperature_milli_c,
      kMinTemperatureMilliC225, kMaxTemperatureMilliC225);
  return domains;
}
inline std::vector<ParamDomain225> node_domains225(
    const Node225& node) {
  std::vector<ParamDomain225> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain225 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM225,
      kMaxCoordinateMilliM225);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM225,
      kMaxCoordinateMilliM225);
  add("testing_readiness_share_milli_permille",
      node.testing_readiness_share_milli_permille,
      kMinTestingReadinessShareMilliPermille225,
      kMaxTestingReadinessShareMilliPermille225);
  add("scheduling_capacity_milli_units_day", node.scheduling_capacity_milli_units_day,
      0, kMaxNodeLineCapacityMilliUnitsDay225);
  add("net_resource_flow_milli_units_day", node.net_resource_flow_milli_units_day,
      -kMaxNetResourceFlowMilliUnitsDay225, kMaxNetResourceFlowMilliUnitsDay225);
  add("assigned_analysts_milli_units", node.assigned_analysts_milli_units,
      0, kMaxOccupiedAnalystMilliUnits225);
  add("analyst_capacity_milli_units",
      node.analyst_capacity_milli_units, 0,
      kMaxOccupiedAnalystMilliUnits225);
  add("sample_stage_milli", node.sample_stage_milli, 0,
      kMaxHandlingStageMilli225);
  add("scheduling_need_milli_units_day",
      node.scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay225);
  add("analyst_need_milli_units_day",
      node.analyst_need_milli_units_day, 0,
      kMaxAnalystNeedMilliUnitsDay225);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC225, kMaxTemperatureMilliC225);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC225, kMaxTemperatureMilliC225);
  return domains;
}
inline std::vector<ParamDomain225> link_domains225(
    const Link225& link) {
  std::vector<ParamDomain225> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain225 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm225);
  add("leg_count_milli", link.leg_count_milli,
      kMinLegCountMilli225, kMaxLegCountMilli225);
  add("crew_capacity_milli_persons", link.crew_capacity_milli_persons, kMinCrewCapacityMilliPersons225,
      kMaxCrewCapacityMilliPersons225);
  add("service_radius_milli_km", link.service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm225);
  add("scheduling_loss_share_milli_permille",
      link.scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille225);
  add("scheduling_flow_milli_units_day", link.scheduling_flow_milli_units_day, 0,
      kMaxLinkFlowMilliUnitsDay225);
  add("scheduling_capacity_milli_units_day",
      link.scheduling_capacity_milli_units_day, 0,
      kMaxLinkFlowMilliUnitsDay225);
  add("scheduling_loss_milli_units_day", link.scheduling_loss_milli_units_day, 0,
      kMaxSchedulingLossMilliUnitsDay225);
  return domains;
}
// First facility_kind rule the facility breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string facility_kind_conflict225(
    const Facility225& facility, std::string* field) {
  const FacilityKindRange225 range =
      facility_kind_range225(facility.kind);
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
  conflict = check("testing_power_milli_kw",
                   facility.testing_power_milli_kw, range.testing_power_lo,
                   range.testing_power_hi);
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
inline std::string link_conflict225(
    const Facility225& facility, const Link225& link,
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
  if (link.kind == LinkKind225::TestingRoute &&
      facility.kind != FacilityKind225::TestingLaboratory &&
      facility.kind != FacilityKind225::MetrologyCenter &&
      facility.kind != FacilityKind225::FoodSafetyTestingStation &&
      facility.kind != FacilityKind225::EnvironmentalMonitoringStation)
    return conflict(
        "kind",
        std::string("kind=testing_route:facility_kind=") +
            facility_kind_name225(facility.kind) +
            ":expected=testing_laboratory_or_metrology_center_or_"
            "food_safety_testing_station_or_environmental_monitoring_station");
  if (link.channel_class == ChannelClass225::HeavyEquipmentDispatch &&
      facility.kind != FacilityKind225::SpecialEquipmentInspectionInstitute &&
      facility.kind != FacilityKind225::MetrologyCenter &&
      facility.kind != FacilityKind225::FoodSafetyTestingStation)
    return conflict(
        "channel_class",
        std::string("channel_class=heavy_equipment_dispatch:facility_kind=") +
            facility_kind_name225(facility.kind) +
            ":expected=special_equipment_inspection_institute_or_metrology_center_or_"
            "food_safety_testing_station");
  if (facility.kind == FacilityKind225::SpecialEquipmentInspectionInstitute &&
      link.channel_class != ChannelClass225::HeavyEquipmentDispatch)
    return conflict(
        "channel_class",
        std::string("channel_class=") +
            channel_class_name225(link.channel_class) +
            ":facility_kind=special_equipment_inspection_institute:expected=heavy_equipment_dispatch");
  if (facility.kind == FacilityKind225::CertificationCenter &&
      link.service_radius_milli_km >
          kMaxCertificationCenterServiceRadiusMilliDm225)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=certification_center:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxCertificationCenterServiceRadiusMilliDm225));
  if (facility.kind == FacilityKind225::DrugInspectionInstitute &&
      link.service_radius_milli_km >
          kMaxDrugInspectionInstituteServiceRadiusMilliDm225)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=drug_inspection_institute:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxDrugInspectionInstituteServiceRadiusMilliDm225));
  if (facility.kind == FacilityKind225::SpecialEquipmentInspectionInstitute &&
      link.scheduling_loss_share_milli_permille >
          kMaxSpecialEquipmentInspectionInstituteSchedulingLossShareMilliPermille225)
    return conflict(
        "scheduling_loss_share_milli_permille",
        "facility_kind=special_equipment_inspection_institute:scheduling_loss_share_milli_permille=" +
            std::to_string(link.scheduling_loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxSpecialEquipmentInspectionInstituteSchedulingLossShareMilliPermille225));
  if (link.service_radius_milli_km >= 0 &&
      link.service_radius_milli_km <
          facility.service_span_milli_km &&
      facility.service_span_milli_km >=
          kMinServiceSpanMilliKm225 &&
      facility.service_span_milli_km <=
          kMaxServiceSpanMilliKm225)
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
  const Node225* from = facility.find_node(link.from_node);
  const Node225* to = facility.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind225::TrunkRoute &&
        from->kind != NodeKind225::ScreeningBench &&
        to->kind != NodeKind225::ScreeningBench)
      return conflict(
          "kind",
          "kind=trunk_route:from_kind=" +
              std::string(node_kind_name225(from->kind)) +
              ":to_kind=" + node_kind_name225(to->kind) +
              ":expected=screening_bench_node_at_an_end");
    if (link.kind == LinkKind225::BackupRoute &&
        from->kind != NodeKind225::OverflowSampleYard &&
        from->kind != NodeKind225::SealedTransferLane &&
        to->kind != NodeKind225::OverflowSampleYard &&
        to->kind != NodeKind225::SealedTransferLane)
      return conflict(
          "kind",
          "kind=backup_route:from_kind=" +
              std::string(node_kind_name225(from->kind)) +
              ":to_kind=" + node_kind_name225(to->kind) +
              ":expected=overflow_sample_yard_or_sealed_transfer_lane_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored scheduling_loss disagrees with scheduling flow times
// scheduling-loss share; empty when it agrees within ten
// percent plus 1000 milli units/day.
inline std::string scheduling_loss_conflict225(
    const Link225& link, std::string* field) {
  const std::int64_t expected =
      expected_scheduling_loss225(link);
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
inline std::string link_signature225(
    const Link225& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name225(link.kind) + "|" +
         channel_class_name225(link.channel_class) + "|" +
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

inline std::vector<Diagnostic225> diagnostics225(
    const State225& state) {
  std::vector<Diagnostic225> out;
  if (state.facilities.size() > state.capacity) {
    out.push_back(detail::make_diagnostic225(
        DiagnosticKind225::CapacityExceeded, "facilities",
        "facilities", "capacity", state.facilities.size(), 0,
        "facilities=" + std::to_string(state.facilities.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility225& facility = state.facilities[i];
    if (!seen_facilities.insert(facility.id).second) {
      out.push_back(detail::make_diagnostic225(
          DiagnosticKind225::DuplicateFacilityId, "facility",
          facility.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank225(facility.name)) {
      out.push_back(detail::make_diagnostic225(
          DiagnosticKind225::EmptyFacilityName, "facility",
          facility.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain225& domain :
         detail::facility_domains225(facility)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic225(
          DiagnosticKind225::ParameterOutOfRange, "facility",
          facility.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::facility_kind_conflict225(facility, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic225(
          DiagnosticKind225::FacilityKindConflict, "facility",
          facility.id, conflict_field, i, 0,
          std::string("facility_kind=") +
              facility_kind_name225(facility.kind) + ":" +
              conflict));
    }
    if (resource_residual225(facility) != 0) {
      out.push_back(detail::make_diagnostic225(
          DiagnosticKind225::ResourceImbalance, "facility",
          facility.id, "resource_inbound_milli_units_day", i, 0,
          "resource_inbound_milli_units_day=" +
              std::to_string(facility.resource_inbound_milli_units_day) +
              ":resource_outbound_milli_units_day=" +
              std::to_string(facility.resource_outbound_milli_units_day) +
              ":resource_losses_milli_units_day=" +
              std::to_string(
                  facility.resource_losses_milli_units_day) +
              ":residual=" +
              std::to_string(resource_residual225(facility)) +
              ":expected=resource_inbound_equals_outbound_plus_losses"));
    }
    if (facility.daily_sample_demand_milli_units >
        facility.daily_sample_capacity_milli_units) {
      out.push_back(detail::make_diagnostic225(
          DiagnosticKind225::CapacityExceeded, "facility",
          facility.id, "daily_sample_capacity_milli_units", i, 0,
          "daily_sample_demand_milli_units=" +
              std::to_string(
                  facility.daily_sample_demand_milli_units) +
              ":daily_sample_capacity_milli_units=" +
              std::to_string(
                  facility.daily_sample_capacity_milli_units)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node225& node : facility.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node225& node = facility.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::DuplicateNodeId, "node",
            facility.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain225& domain :
           detail::node_domains225(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::ParameterOutOfRange, "node",
            facility.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree225(facility, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::IsolatedNode, "node", facility.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name225(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind225::SampleGate &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=sample_gate:degree=" +
                std::to_string(degree) +
                ":expected=sample_gate_degree_one"));
      } else if (node.kind == NodeKind225::ReceptionOffice &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=reception_office:degree=" +
                std::to_string(degree) +
                ":expected=scheduling_degree_at_least_two"));
      }
      // Net resource flow sign must agree with the node kind:
      // client_kiosk >= 0, sample_bank <= 0, passive
      // exactly 0, report_bank either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind225::ClientKiosk &&
          node.kind != NodeKind225::SampleBank &&
          node.kind != NodeKind225::ReportBank;
      if ((node.kind == NodeKind225::ClientKiosk &&
           node.net_resource_flow_milli_units_day < 0) ||
          (node.kind == NodeKind225::SampleBank &&
           node.net_resource_flow_milli_units_day > 0) ||
          (passive && node.net_resource_flow_milli_units_day != 0)) {
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::TopologyConflict, "node",
            facility.id, node.id + ":net_resource_flow_milli_units_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name225(node.kind) +
                ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":expected=net_flow_sign_matches_kind"));
      }
      if (node.net_resource_flow_milli_units_day >
              node.scheduling_capacity_milli_units_day ||
          node.net_resource_flow_milli_units_day <
              -node.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::CapacityExceeded, "node",
            facility.id, node.id + ":scheduling_capacity_milli_units_day",
            i, s,
            "node=" + node.id + ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":scheduling_capacity_milli_units_day=" +
                std::to_string(node.scheduling_capacity_milli_units_day)));
      }
      if (node.kind != NodeKind225::ReportBank &&
          (node.assigned_analysts_milli_units != 0 ||
           node.analyst_capacity_milli_units != 0)) {
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::TopologyConflict, "node",
            facility.id, node.id + ":assigned_analysts_milli_units",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name225(node.kind) +
                ":assigned_analysts_milli_units=" +
                std::to_string(node.assigned_analysts_milli_units) +
                ":analyst_capacity_milli_units=" +
                std::to_string(
                    node.analyst_capacity_milli_units) +
                ":expected=report_bank_node_only"));
      }
      if (node.kind == NodeKind225::ReportBank &&
          node.net_resource_flow_milli_units_day != 0 &&
          node.analyst_capacity_milli_units == 0) {
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::TopologyConflict, "node",
            facility.id, node.id + ":analyst_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":kind=report_bank:net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":analyst_capacity_milli_units=0"
                ":expected=analyst_capacity_for_net_flow"));
      }
      if (node.assigned_analysts_milli_units >
          node.analyst_capacity_milli_units) {
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::CapacityExceeded, "node",
            facility.id, node.id + ":analyst_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":assigned_analysts_milli_units=" +
                std::to_string(node.assigned_analysts_milli_units) +
                ":analyst_capacity_milli_units=" +
                std::to_string(
                    node.analyst_capacity_milli_units)));
      }
      // SampleCategory definition agreement, congestion,
      // analyst_saturation and temperature window. Only
      // report_bank / sample_bank author a sample category.
      const bool authoring =
          node.kind == NodeKind225::ReportBank ||
          node.kind == NodeKind225::SampleBank;
      if ((authoring && node.sample_category == SampleCategory225::Empty) ||
          (!authoring && node.sample_category != SampleCategory225::Empty) ||
          (authoring &&
           (node.sample_stage_milli < 1000 ||
            node.scheduling_need_milli_units_day <= 0 ||
            node.analyst_need_milli_units_day <= 0)) ||
          (!authoring &&
           (node.sample_stage_milli != 0 ||
            node.scheduling_need_milli_units_day != 0 ||
            node.analyst_need_milli_units_day != 0))) {
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::TopologyConflict, "node",
            facility.id, node.id + ":sample_category", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name225(node.kind) +
                ":sample_category=" + sample_category_name225(node.sample_category) +
                ":sample_stage_milli=" +
                std::to_string(node.sample_stage_milli) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":analyst_need_milli_units_day=" +
                std::to_string(
                    node.analyst_need_milli_units_day) +
                ":expected=sample_category_definition_matches_kind"));
      }
      if (authoring && node.sample_category != SampleCategory225::Empty &&
          node.scheduling_need_milli_units_day > 0 &&
          node.testing_readiness_share_milli_permille <
              node.scheduling_need_milli_units_day *
                  kCongestionPerSchedulingNeed225) {
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::CongestionRisk, "node", facility.id,
            node.id + ":testing_readiness_share_milli_permille", i, s,
            "node=" + node.id +
                ":sample_category=" + sample_category_name225(node.sample_category) +
                ":testing_readiness_share_milli_permille=" +
                std::to_string(
                    node.testing_readiness_share_milli_permille) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":expected=testing_readiness_share_at_least_twenty_per_"
                "scheduling_need"));
      }
      // AnalystSaturation: assigned analysts above 900 permille
      // of analyst capacity; food_sample sample_category and
      // special_equipment_inspection_institute facilities are exempt.
      if (node.kind == NodeKind225::ReportBank &&
          node.sample_category != SampleCategory225::Empty &&
          node.sample_category != SampleCategory225::FoodSample &&
          facility.kind != FacilityKind225::SpecialEquipmentInspectionInstitute &&
          node.analyst_capacity_milli_units > 0 &&
          node.assigned_analysts_milli_units * 1000 >
              kAnalystSaturationOccupancyPermille225 *
                  node.analyst_capacity_milli_units) {
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::AnalystSaturationRisk, "node", facility.id,
            node.id + ":assigned_analysts_milli_units", i, s,
            "node=" + node.id +
                ":sample_category=" + sample_category_name225(node.sample_category) +
                ":assigned_analysts_milli_units=" +
                std::to_string(node.assigned_analysts_milli_units) +
                ":analyst_capacity_milli_units=" +
                std::to_string(
                    node.analyst_capacity_milli_units) +
                ":expected=stored_at_most_900_permille_of_"
                "analyst_capacity_or_food_sample_or_"
                "special_equipment_inspection_institute_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (authoring && node.sample_category != SampleCategory225::Empty &&
           (facility.temperature_milli_c <
                node.temp_min_milli_c ||
            facility.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::TemperatureConflict, "node",
            facility.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":sample_category=" + sample_category_name225(node.sample_category) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":facility_temperature_milli_c=" +
                std::to_string(facility.temperature_milli_c) +
                ":expected=ambient_inside_sample_category_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link225& link = facility.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::DuplicateLink, "link",
            facility.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature225(link))
               .second) {
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::DuplicateLink, "link",
            facility.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain225& domain :
           detail::link_domains225(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::ParameterOutOfRange, "link",
            facility.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict225(facility, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::TopologyConflict, "link",
            facility.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::scheduling_loss_conflict225(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::SchedulingLossConflict, "link",
            facility.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.scheduling_flow_milli_units_day >
          link.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::CapacityExceeded, "link",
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
        out.push_back(detail::make_diagnostic225(
            DiagnosticKind225::DanglingNode, "link",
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
    const std::size_t components = component_count225(facility);
    if (components > 1) {
      out.push_back(detail::make_diagnostic225(
          DiagnosticKind225::DisconnectedComponent, "facility",
          facility.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (facility.nodes.size() > state.max_nodes_per_facility) {
      out.push_back(detail::make_diagnostic225(
          DiagnosticKind225::CapacityExceeded, "facility",
          facility.id, "nodes", i, facility.nodes.size(),
          "nodes=" + std::to_string(facility.nodes.size()) +
              ":max_nodes_per_facility=" +
              std::to_string(state.max_nodes_per_facility)));
    }
    if (facility.links.size() >
        state.max_links_per_facility) {
      out.push_back(detail::make_diagnostic225(
          DiagnosticKind225::CapacityExceeded, "facility",
          facility.id, "links", i, facility.links.size(),
          "links=" +
              std::to_string(facility.links.size()) +
              ":max_links_per_facility=" +
              std::to_string(state.max_links_per_facility)));
    }
    const std::int64_t total = total_length225(facility);
    if (total > state.max_total_length_per_facility) {
      out.push_back(detail::make_diagnostic225(
          DiagnosticKind225::CapacityExceeded, "facility",
          facility.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_facility=" +
              std::to_string(state.max_total_length_per_facility)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count225(const State225& state) {
  return diagnostics225(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, facility_kind conflict, reception_office imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason225(
    const State225& state, const std::string& facility_id) {
  std::size_t rows = 0;
  for (const Facility225& row : state.facilities)
    if (row.id == facility_id) ++rows;
  if (rows > 1) return "DuplicateFacilityId";
  for (const Diagnostic225& diagnostic :
       diagnostics225(state)) {
    if (diagnostic.subject != facility_id) continue;
    if (diagnostic.kind == DiagnosticKind225::EmptyFacilityName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind225::DuplicateFacilityId)
      continue;
    return diagnostic_kind_name225(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct FacilityEvaluation225 {
  std::string facility_id;
  bool known = false;
  bool withheld = true;
  FacilityKind225 kind = FacilityKind225::TestingLaboratory;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t scheduling_count = 0;
  std::size_t client_kiosk_count = 0;
  std::size_t sample_bank_count = 0;
  std::size_t report_bank_count = 0;
  std::int64_t total_net_resource_flow_milli_units_day = 0;
  std::int64_t total_assigned_analysts_milli_units = 0;
  std::int64_t total_analyst_capacity_milli_units = 0;
  std::int64_t analyst_fill_permille = 0;
  std::int64_t mean_sample_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::int64_t mean_analyst_need_milli_units_day = 0;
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

inline FacilityEvaluation225 evaluate_facility225(
    const State225& state, const std::string& facility_id) {
  FacilityEvaluation225 evaluation;
  evaluation.facility_id = facility_id;
  const Facility225* facility = state.find_facility(facility_id);
  if (facility == nullptr) {
    evaluation.status = detail::err225(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=UnknownFacility");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = facility->kind;
  evaluation.node_count = distinct_nodes225(*facility).size();
  evaluation.link_count =
      distinct_links225(*facility).size();
  evaluation.component_count = component_count225(*facility);
  evaluation.scheduling_count =
      node_kind_count225(*facility, NodeKind225::ReceptionOffice);
  evaluation.client_kiosk_count =
      node_kind_count225(*facility, NodeKind225::ClientKiosk);
  evaluation.sample_bank_count =
      node_kind_count225(*facility, NodeKind225::SampleBank);
  evaluation.report_bank_count =
      node_kind_count225(*facility, NodeKind225::ReportBank);
  for (const Node225* node : distinct_nodes225(*facility)) {
    evaluation.total_net_resource_flow_milli_units_day +=
        node->net_resource_flow_milli_units_day;
    evaluation.total_assigned_analysts_milli_units +=
        node->assigned_analysts_milli_units;
    evaluation.total_analyst_capacity_milli_units +=
        node->analyst_capacity_milli_units;
  }
  if (evaluation.total_analyst_capacity_milli_units > 0)
    evaluation.analyst_fill_permille =
        evaluation.total_assigned_analysts_milli_units * 1000 /
        evaluation.total_analyst_capacity_milli_units;
  evaluation.mean_sample_stage_milli =
      mean_sample_stage225(*facility);
  evaluation.total_scheduling_need_milli_units_day =
      total_scheduling_need225(*facility);
  evaluation.mean_analyst_need_milli_units_day =
      mean_analyst_need225(*facility);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count225(*facility);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count225(*facility);
  evaluation.distinct_channel_class_count =
      distinct_channel_class_count225(*facility);
  evaluation.total_length_milli_km = total_length225(*facility);
  evaluation.total_link_scheduling_flow_milli_units_day =
      total_link_scheduling_flow225(*facility);
  evaluation.total_link_scheduling_capacity_milli_units_day =
      total_link_scheduling_capacity225(*facility);
  evaluation.mean_service_radius_milli_km =
      mean_service_radius225(*facility);
  evaluation.mean_leg_count_milli =
      mean_leg_count225(*facility);
  evaluation.resource_residual_milli_units_day =
      resource_residual225(*facility);
  evaluation.demand_ratio_permille =
      demand_ratio_permille225(*facility);
  evaluation.connectivity_permille =
      connectivity_permille225(*facility);
  evaluation.health_permille = health_permille225(*facility);
  const std::string reason =
      detail::withheld_reason225(state, facility_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err225(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct FacilityRow225 {
  std::string facility_id;
  std::string name;
  std::string kind;
  std::int64_t site_area_milli_m2 = 0;
  std::int64_t testing_power_milli_kw = 0;
  std::int64_t daily_sample_demand_milli_units = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t sample_bank_count = 0;
  std::int64_t mean_sample_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<FacilityRow225> facility_rows225(
    const State225& state) {
  const std::vector<Diagnostic225> diagnostics =
      diagnostics225(state);
  std::vector<FacilityRow225> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility225& facility = state.facilities[i];
    FacilityRow225 row;
    row.facility_id = facility.id;
    row.name = facility.name;
    row.kind = facility_kind_name225(facility.kind);
    row.site_area_milli_m2 = facility.site_area_milli_m2;
    row.testing_power_milli_kw = facility.testing_power_milli_kw;
    row.daily_sample_demand_milli_units =
        facility.daily_sample_demand_milli_units;
    row.node_count = distinct_nodes225(facility).size();
    row.link_count = distinct_links225(facility).size();
    row.sample_bank_count =
        node_kind_count225(facility, NodeKind225::SampleBank);
    row.mean_sample_stage_milli =
        mean_sample_stage225(facility);
    row.connectivity_permille =
        connectivity_permille225(facility);
    row.demand_ratio_permille =
        demand_ratio_permille225(facility);
    row.status = "ok";
    for (const Diagnostic225& diagnostic : diagnostics) {
      if (diagnostic.subject == facility.id &&
          diagnostic.index == i &&
          diagnostic.entity != "facilities") {
        row.status = diagnostic_kind_name225(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(facility.id).second && row.status == "ok")
      row.status = "DuplicateFacilityId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow225 {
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

inline std::vector<LinkRow225> link_rows225(
    const State225& state) {
  const std::vector<Diagnostic225> diagnostics =
      diagnostics225(state);
  std::vector<LinkRow225> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility225& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link225& link = facility.links[s];
      LinkRow225 row;
      row.facility_id = facility.id;
      row.link_id = link.id;
      row.kind = link_kind_name225(link.kind);
      row.channel_class = channel_class_name225(link.channel_class);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.service_radius_milli_km = link.service_radius_milli_km;
      row.scheduling_flow_milli_units_day = link.scheduling_flow_milli_units_day;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic225& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name225(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow225 {
  std::string facility_id;
  std::string node_id;
  std::string kind;
  std::string sample_category;
  std::int64_t sample_stage_milli = 0;
  std::int64_t testing_readiness_share_milli_permille = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t analyst_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow225> node_rows225(
    const State225& state) {
  const std::vector<Diagnostic225> diagnostics =
      diagnostics225(state);
  std::vector<NodeRow225> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility225& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node225& node = facility.nodes[s];
      NodeRow225 row;
      row.facility_id = facility.id;
      row.node_id = node.id;
      row.kind = node_kind_name225(node.kind);
      row.sample_category = sample_category_name225(node.sample_category);
      row.sample_stage_milli = node.sample_stage_milli;
      row.testing_readiness_share_milli_permille =
          node.testing_readiness_share_milli_permille;
      row.scheduling_need_milli_units_day =
          node.scheduling_need_milli_units_day;
      row.analyst_need_milli_units_day =
          node.analyst_need_milli_units_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic225& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name225(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary225 {
  std::size_t facility_count = 0;
  std::size_t distinct_facility_count = 0;
  std::size_t node_count = 0;     // distinct facilities/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct facilities (a
  // withheld facility still contributes its authored
  // numbers here, as in road167; the per-facility
  // evaluation is what withholds).
  std::int64_t total_daily_sample_demand_milli_units = 0;
  std::int64_t mean_daily_sample_demand_milli_units = 0;
  std::int64_t total_site_area_milli_m2 = 0;
  std::int64_t mean_site_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_resource_outbound_milli_units_day = 0;
  std::int64_t total_resource_inbound_milli_units_day = 0;
  std::int64_t total_resource_losses_milli_units_day = 0;
  std::int64_t total_assigned_analysts_milli_units = 0;
  std::int64_t total_analyst_capacity_milli_units = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t sample_bank_count = 0;
  std::size_t report_bank_count = 0;
  std::int64_t mean_sample_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::size_t withheld_facility_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t facility_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary225 summary225(const State225& state) {
  Summary225 summary;
  summary.facility_count = state.facilities.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t sample_stage_sum = 0;
  std::set<std::string> seen;
  for (const Facility225& facility : state.facilities) {
    if (!seen.insert(facility.id).second) continue;
    ++summary.distinct_facility_count;
    summary.node_count += distinct_nodes225(facility).size();
    summary.link_count +=
        distinct_links225(facility).size();
    summary.total_daily_sample_demand_milli_units +=
        facility.daily_sample_demand_milli_units;
    summary.total_site_area_milli_m2 +=
        facility.site_area_milli_m2;
    summary.total_length_milli_km += total_length225(facility);
    summary.total_resource_outbound_milli_units_day +=
        facility.resource_outbound_milli_units_day;
    summary.total_resource_inbound_milli_units_day +=
        facility.resource_inbound_milli_units_day;
    summary.total_resource_losses_milli_units_day +=
        facility.resource_losses_milli_units_day;
    for (const Node225* node : distinct_nodes225(facility)) {
      summary.total_assigned_analysts_milli_units +=
          node->assigned_analysts_milli_units;
      summary.total_analyst_capacity_milli_units +=
          node->analyst_capacity_milli_units;
    }
    temperature_sum += facility.temperature_milli_c;
    connectivity_sum += connectivity_permille225(facility);
    summary.sample_bank_count +=
        node_kind_count225(facility, NodeKind225::SampleBank);
    summary.report_bank_count +=
        node_kind_count225(facility, NodeKind225::ReportBank);
    summary.total_scheduling_need_milli_units_day +=
        total_scheduling_need225(facility);
    for (const Node225* node : distinct_nodes225(facility))
      if (node->kind == NodeKind225::ReportBank ||
          node->kind == NodeKind225::SampleBank)
        sample_stage_sum += node->sample_stage_milli;
    if (evaluate_facility225(state, facility.id).withheld)
      ++summary.withheld_facility_count;
  }
  if (summary.distinct_facility_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_facility_count);
    summary.mean_daily_sample_demand_milli_units =
        summary.total_daily_sample_demand_milli_units / distinct;
    summary.mean_site_area_milli_m2 =
        summary.total_site_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.report_bank_count +
          summary.sample_bank_count >
      0)
    summary.mean_sample_stage_milli =
        sample_stage_sum /
        static_cast<std::int64_t>(summary.report_bank_count +
                                  summary.sample_bank_count);
  const std::vector<Diagnostic225> diagnostics =
      diagnostics225(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic225& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind225::CapacityExceeded)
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
// on its first quality link (ParameterOutOfRange);
// categoryless_metrology_center authors an availability
// share under the metrology_center window
// (FacilityKindConflict); imbalanced_testing_laboratory
// authors resource inbound above resource outbound
// plus resource losses (ResourceImbalance);
// dangling_testing_laboratory authors a client link
// into a node that does not
// exist (DanglingNode); disconnected_testing_laboratory
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_quality_center row stands last
// (DuplicateFacilityId). north_quality_center,
// coastal_testing_laboratory, harbor_metrology_center,
// river_food_safety_testing_station and special_equipment_inspection_institute_site are clean.
// Known total daily sample demand 380000000
// milli units, mean daily sample demand 38000000,
// total site area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct facilities; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the availability share
// into the metrology_center window, rebalances
// resource outbound to resource inbound minus resource losses
// losses, repoints the dangling client_route at
// the client_kiosk node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten facilities, 60 nodes, 51 links,
// total length 219001 milli km, total
// resource outbound 390000000 milli units per day,
// mean connectivity 856 permille.
inline State225 make_demo_state225() {
  State225 state;
  state.capacity = 64;
  state.max_nodes_per_facility = 128;
  state.max_links_per_facility = 256;
  state.max_total_length_per_facility = 100000000;

  // Standard six-node / five-link facility:
  // client_kiosk, sealed_transfer_lane, screening_bench,
  // sample_bank, report_bank (general_product sample_category,
  // established sample stage),
  // report_bank and sample_gate nodes; quality_route,
  // trunk_route, testing_route (quality_route outside
  // testing_route facility kinds), connector and
  // client links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, FacilityKind225 kind,
                           std::int64_t service_span,
                           std::int64_t area,
                           std::int64_t testing_power,
                           std::int64_t demand,
                           std::int64_t capacity,
                           std::int64_t inbound,
                           std::int64_t resource_outbound,
                           std::int64_t resource_losses,
                           std::int64_t availability_window,
                           std::int64_t temperature) {
    Facility225 facility = make_facility225(
        id, id, kind, service_span, area, testing_power, demand,
        capacity, inbound, resource_outbound, resource_losses, availability_window,
        temperature);
    const bool testing_route_ok =
        kind == FacilityKind225::TestingLaboratory ||
        kind == FacilityKind225::MetrologyCenter ||
        kind == FacilityKind225::FoodSafetyTestingStation ||
        kind == FacilityKind225::EnvironmentalMonitoringStation;
    const bool special_equipment_inspection_institute = kind == FacilityKind225::SpecialEquipmentInspectionInstitute;
    const std::int64_t share = special_equipment_inspection_institute ? 10000 : 20000;
    const std::int64_t scheduling_loss = 1000000 * share / 1000000;
    const ChannelClass225 main_channel_class =
        special_equipment_inspection_institute ? ChannelClass225::HeavyEquipmentDispatch
             : (kind == FacilityKind225::QualityCenter
                    ? ChannelClass225::SealedContainer
                    : ChannelClass225::SealedSampleVan);
    const ChannelClass225 connector_channel_class =
        special_equipment_inspection_institute ? ChannelClass225::HeavyEquipmentDispatch : ChannelClass225::SealedContainer;
    facility.nodes.push_back(make_node225(
        "client_kiosk_node", "ClientKiosk", NodeKind225::ClientKiosk,
        -12000000, 0, service_span, 5000000, 4000000));
    facility.nodes.push_back(make_node225(
        "sealed_transfer_lane_node", "SealedTransferLane", NodeKind225::SealedTransferLane,
        -4000000, 0, service_span, 6000000, 0));
    facility.nodes.push_back(make_node225(
        "screening_bench_node", "ScreeningBench",
        NodeKind225::ScreeningBench, 0, 0, service_span, 4000000, 0));
    facility.nodes.push_back(make_node225(
        "sample_bank", "SampleBank", NodeKind225::SampleBank, 6000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node225(
        "report_bank_node", "ReportBank", NodeKind225::ReportBank,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    facility.nodes.push_back(make_node225(
        "sample_gate_node", "SampleGate", NodeKind225::SampleGate, 10000000,
        0, service_span, 1000000, 0));
    facility.links.push_back(make_link225(
        "inbound_resource", "Inbound resource route", LinkKind225::QualityRoute,
        main_channel_class, "client_kiosk_node", "sealed_transfer_lane_node", 12000, 2000,
        70000, service_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link225(
        "trunk_route", "Access link",
        LinkKind225::TrunkRoute,
        special_equipment_inspection_institute ? ChannelClass225::HeavyEquipmentDispatch : ChannelClass225::SealedShuttle,
        "sealed_transfer_lane_node", "screening_bench_node", 2000, 2000, 70000, service_span,
        share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link225(
        "sample_bank_feed", "SampleBank feed",
        testing_route_ok ? LinkKind225::TestingRoute : LinkKind225::QualityRoute,
        main_channel_class, "screening_bench_node", "sample_bank", 5000, 2000,
        70000, service_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link225(
        "report_bank_tie", "ReportBank connector", LinkKind225::Connector,
        connector_channel_class, "sealed_transfer_lane_node", "report_bank_node", 3000, 2000,
        70000, service_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link225(
        "sample_gate_client_route", "SampleGate client link", LinkKind225::ClientRoute,
        special_equipment_inspection_institute ? ChannelClass225::HeavyEquipmentDispatch
             : (kind == FacilityKind225::QualityCenter
                    ? ChannelClass225::ClientAccess
                    : ChannelClass225::SealedSampleVan),
        "sample_bank", "sample_gate_node", 1000, 2000, 70000, service_span,
        share, 1000000, 2000000, scheduling_loss));
    return facility;
  };

  Facility225 north = standard(
      "north_quality_center", FacilityKind225::QualityCenter, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Facility225 city = standard(
      "coastal_testing_laboratory", FacilityKind225::TestingLaboratory, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Facility225 harbor = standard(
      "harbor_metrology_center", FacilityKind225::MetrologyCenter, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Facility225 river = standard(
      "river_food_safety_testing_station", FacilityKind225::FoodSafetyTestingStation, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Facility225 special_equipment_inspection_institute_site = standard(
      "special_equipment_inspection_institute_site", FacilityKind225::SpecialEquipmentInspectionInstitute, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Facility225 broken = standard(
      "broken_main", FacilityKind225::TestingLaboratory, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Facility225 categoryless = standard(
      "categoryless_metrology_center", FacilityKind225::MetrologyCenter, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Facility225 imbalanced = standard(
      "imbalanced_testing_laboratory", FacilityKind225::TestingLaboratory,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Facility225 dangling = standard(
      "dangling_testing_laboratory", FacilityKind225::TestingLaboratory,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link225(
      "ghost_client_route", "Ghost client link", LinkKind225::ClientRoute,
      ChannelClass225::SealedSampleVan, "sealed_transfer_lane_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Facility225 split = standard(
      "disconnected_testing_laboratory", FacilityKind225::TestingLaboratory,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: client_kiosk/sealed_transfer_lane/screening_bench and
  // sample_bank/report_bank/sample_gate (the
  // dangling facility carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "sample_bank";
  split.links[2].to_node = "report_bank_node";
  split.links[3].from_node = "report_bank_node";
  split.links[3].to_node = "sample_gate_node";

  state.facilities.push_back(north);
  state.facilities.push_back(city);
  state.facilities.push_back(harbor);
  state.facilities.push_back(river);
  state.facilities.push_back(special_equipment_inspection_institute_site);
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
inline bool safe_byte225(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text225(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte225(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text225(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte225(static_cast<unsigned char>(c)))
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
    if (safe_byte225(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines225(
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
inline std::vector<std::string> split_fields225(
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
inline bool field_value225(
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
inline bool parse_u64_225(const std::string& text,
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
inline bool parse_i64_225(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_225(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag225(const std::string& text, bool* out) {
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
inline std::string malformed225(const std::string& where) {
  return err225("Malformed", where);
}
inline bool facility_kind_from225(const std::string& name,
                             FacilityKind225* out) {
  const FacilityKind225 all[] = {
      FacilityKind225::QualityCenter,   FacilityKind225::TestingLaboratory,
      FacilityKind225::MetrologyCenter, FacilityKind225::CertificationCenter,
      FacilityKind225::FoodSafetyTestingStation,     FacilityKind225::EnvironmentalMonitoringStation,
      FacilityKind225::SpecialEquipmentInspectionInstitute,    FacilityKind225::DrugInspectionInstitute};
  for (FacilityKind225 value : all)
    if (name == facility_kind_name225(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from225(const std::string& name,
                              NodeKind225* out) {
  const NodeKind225 all[] = {
      NodeKind225::ReceptionOffice,    NodeKind225::SampleGate,
      NodeKind225::ScreeningBench,      NodeKind225::OverflowSampleYard,
      NodeKind225::SealedTransferLane, NodeKind225::ClientKiosk,
      NodeKind225::SampleBank,      NodeKind225::ReportBank};
  for (NodeKind225 value : all)
    if (name == node_kind_name225(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from225(const std::string& name,
                                 LinkKind225* out) {
  const LinkKind225 all[] = {
      LinkKind225::QualityRoute, LinkKind225::TestingRoute,
      LinkKind225::Connector, LinkKind225::TrunkRoute,
      LinkKind225::BackupRoute,   LinkKind225::ClientRoute};
  for (LinkKind225 value : all)
    if (name == link_kind_name225(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool channel_class_from225(const std::string& name,
                            ChannelClass225* out) {
  const ChannelClass225 all[] = {
      ChannelClass225::SealedSampleVan, ChannelClass225::SealedShuttle,
      ChannelClass225::SealedContainer,  ChannelClass225::ClientAccess,
      ChannelClass225::HeavyEquipmentDispatch,    ChannelClass225::TestingTelemetry};
  for (ChannelClass225 value : all)
    if (name == channel_class_name225(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool sample_category_from225(const std::string& name,
                         SampleCategory225* out) {
  const SampleCategory225 all[] = {
      SampleCategory225::Empty,   SampleCategory225::GeneralProduct,
      SampleCategory225::FoodSample,     SampleCategory225::DrugSample,
      SampleCategory225::EnvironmentalSample,  SampleCategory225::SpecialEquipmentSample,
      SampleCategory225::MetrologyInstrument, SampleCategory225::CertificationSample};
  for (SampleCategory225 value : all)
    if (name == sample_category_name225(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link225(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed225(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_225(link.substr(prefix.size()), &parsed)) {
    *error = malformed225(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed225(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize225(const State225& state) {
  std::string out = "weftforge-quality225 1\n";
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
  for (const Facility225& facility : state.facilities) {
    out += "facility id=" + facility.id;
    out += " name=" + detail::encode_text225(facility.name);
    out += " facility_kind=";
    out += facility_kind_name225(facility.kind);
    out += " service_span_milli_km=" +
           std::to_string(facility.service_span_milli_km);
    out += " site_area_milli_m2=" +
           std::to_string(facility.site_area_milli_m2);
    out += " testing_power_milli_kw=" +
           std::to_string(facility.testing_power_milli_kw);
    out += " daily_sample_demand_milli_units=" +
           std::to_string(facility.daily_sample_demand_milli_units);
    out += " daily_sample_capacity_milli_units=" +
           std::to_string(
               facility.daily_sample_capacity_milli_units);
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
    for (const Node225& node : facility.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text225(node.name);
      out += " kind=";
      out += node_kind_name225(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " testing_readiness_share_milli_permille=" +
             std::to_string(node.testing_readiness_share_milli_permille);
      out += " scheduling_capacity_milli_units_day=" +
             std::to_string(node.scheduling_capacity_milli_units_day);
      out += " net_resource_flow_milli_units_day=" +
             std::to_string(node.net_resource_flow_milli_units_day);
      out += " assigned_analysts_milli_units=" +
             std::to_string(node.assigned_analysts_milli_units);
      out += " analyst_capacity_milli_units=" +
             std::to_string(node.analyst_capacity_milli_units);
      out += " sample_category=";
      out += sample_category_name225(node.sample_category);
      out += " sample_stage_milli=" +
             std::to_string(node.sample_stage_milli);
      out += " scheduling_need_milli_units_day=" +
             std::to_string(node.scheduling_need_milli_units_day);
      out += " analyst_need_milli_units_day=" +
             std::to_string(
                 node.analyst_need_milli_units_day);
      out += " temp_min_milli_c=" +
             std::to_string(node.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(node.temp_max_milli_c);
      out += "\n";
    }
    for (const Link225& link : facility.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text225(link.name);
      out += " kind=";
      out += link_kind_name225(link.kind);
      out += " channel_class=";
      out += channel_class_name225(link.channel_class);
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
inline std::string deserialize225(const std::string& text,
                                  State225* target) {
  if (target == nullptr)
    return detail::err225("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines225(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-quality225 1")
    return detail::malformed225("header");
  State225 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields225(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value225(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value225(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value225(fields, 3,
                                "max_nodes_per_facility",
                                &max_nodes) ||
        !detail::field_value225(fields, 4,
                                "max_links_per_facility",
                                &max_links) ||
        !detail::field_value225(
            fields, 5, "max_total_length_per_facility",
            &max_length))
      return detail::malformed225("settings");
    bool authored_only = false;
    if (!detail::parse_flag225(authored, &authored_only))
      return detail::malformed225("settings_authored_only");
    if (!authored_only)
      return detail::err225("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_225(capacity, &parsed) ||
        parsed > kMaxFacilitys225)
      return detail::malformed225("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_225(max_nodes, &parsed) ||
        parsed > kMaxNodesPerFacility225)
      return detail::malformed225("settings_max_nodes");
    candidate.max_nodes_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_225(max_links, &parsed) ||
        parsed > kMaxLinksPerFacility225)
      return detail::malformed225("settings_max_links");
    candidate.max_links_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_225(
            max_length, &candidate.max_total_length_per_facility))
      return detail::malformed225("settings_max_length");
  }
  std::size_t facility_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link225(next(), "facilities",
                                     kMaxFacilitys225,
                                     &facility_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < facility_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields225(next());
    if (fields.size() != 16 || fields[0] != "facility")
      return detail::malformed225("facility_shape");
    Facility225 facility;
    std::string value;
    if (!detail::field_value225(fields, 1, "id", &facility.id))
      return detail::malformed225("facility_id_field");
    if (!detail::field_value225(fields, 2, "name", &value) ||
        !detail::decode_text225(value, &facility.name))
      return detail::malformed225("facility_name_escape");
    if (!detail::field_value225(fields, 3, "facility_kind",
                                &value) ||
        !detail::facility_kind_from225(value, &facility.kind))
      return detail::malformed225("facility_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value225(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_225(value, out);
    };
    if (!number(4, "service_span_milli_km",
                &facility.service_span_milli_km))
      return detail::malformed225("facility_service_span");
    if (!number(5, "site_area_milli_m2",
                &facility.site_area_milli_m2))
      return detail::malformed225("facility_site_area");
    if (!number(6, "testing_power_milli_kw",
                &facility.testing_power_milli_kw))
      return detail::malformed225("facility_annual_testing_power");
    if (!number(7, "daily_sample_demand_milli_units",
                &facility.daily_sample_demand_milli_units))
      return detail::malformed225("facility_daily_sample_demand");
    if (!number(8, "daily_sample_capacity_milli_units",
                &facility.daily_sample_capacity_milli_units))
      return detail::malformed225("facility_daily_sample_capacity");
    if (!number(9, "resource_inbound_milli_units_day",
                &facility.resource_inbound_milli_units_day))
      return detail::malformed225("facility_resource_inbound");
    if (!number(10, "resource_outbound_milli_units_day",
                &facility.resource_outbound_milli_units_day))
      return detail::malformed225("facility_resource_outbound");
    if (!number(11, "resource_losses_milli_units_day",
                &facility.resource_losses_milli_units_day))
      return detail::malformed225("facility_resource_losses");
    if (!number(12, "availability_share_milli_permille",
                &facility.availability_share_milli_permille))
      return detail::malformed225("facility_availability_share");
    if (!number(13, "temperature_milli_c",
                &facility.temperature_milli_c))
      return detail::malformed225("facility_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value225(fields, 14, "nodes", &value) ||
        !detail::parse_u64_225(value, &node_count) ||
        node_count > kMaxNodesPerFacility225)
      return detail::malformed225("facility_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value225(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_225(value, &link_count) ||
        link_count > kMaxLinksPerFacility225)
      return detail::malformed225("facility_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields225(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed225("node_shape");
      Node225 node;
      if (!detail::field_value225(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed225("node_id_field");
      if (!detail::field_value225(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text225(value, &node.name))
        return detail::malformed225("node_name_escape");
      if (!detail::field_value225(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from225(value, &node.kind))
        return detail::malformed225("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value225(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_225(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed225("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed225("node_y");
      if (!node_number(6, "testing_readiness_share_milli_permille",
                       &node.testing_readiness_share_milli_permille))
        return detail::malformed225("node_testing_readiness_share");
      if (!node_number(7, "scheduling_capacity_milli_units_day",
                       &node.scheduling_capacity_milli_units_day))
        return detail::malformed225("node_scheduling_capacity");
      if (!node_number(8, "net_resource_flow_milli_units_day",
                       &node.net_resource_flow_milli_units_day))
        return detail::malformed225("node_net_flow");
      if (!node_number(9, "assigned_analysts_milli_units",
                       &node.assigned_analysts_milli_units))
        return detail::malformed225("node_assigned_analysts");
      if (!node_number(10, "analyst_capacity_milli_units",
                       &node.analyst_capacity_milli_units))
        return detail::malformed225("node_analyst_capacity");
      if (!detail::field_value225(node_fields, 11, "sample_category",
                                  &value) ||
          !detail::sample_category_from225(value, &node.sample_category))
        return detail::malformed225("node_sample_category");
      if (!node_number(12, "sample_stage_milli",
                       &node.sample_stage_milli))
        return detail::malformed225("node_sample_stage");
      if (!node_number(13, "scheduling_need_milli_units_day",
                       &node.scheduling_need_milli_units_day))
        return detail::malformed225("node_scheduling_need");
      if (!node_number(14, "analyst_need_milli_units_day",
                       &node.analyst_need_milli_units_day))
        return detail::malformed225("node_analyst_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed225("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed225("node_temp_max");
      facility.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields225(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed225("link_shape");
      Link225 link;
      if (!detail::field_value225(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed225("link_id_field");
      if (!detail::field_value225(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text225(value, &link.name))
        return detail::malformed225("link_name_escape");
      if (!detail::field_value225(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from225(value, &link.kind))
        return detail::malformed225("link_kind");
      if (!detail::field_value225(link_fields, 4, "channel_class",
                                  &value) ||
          !detail::channel_class_from225(value, &link.channel_class))
        return detail::malformed225("link_channel_class");
      if (!detail::field_value225(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed225("link_from_node_field");
      if (!detail::field_value225(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed225("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value225(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_225(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed225("link_length");
      if (!link_number(8, "leg_count_milli",
                          &link.leg_count_milli))
        return detail::malformed225("link_leg_count");
      if (!link_number(9, "crew_capacity_milli_persons",
                          &link.crew_capacity_milli_persons))
        return detail::malformed225("link_section");
      if (!link_number(10, "service_radius_milli_km",
                          &link.service_radius_milli_km))
        return detail::malformed225("link_pressure_rating");
      if (!link_number(11, "scheduling_loss_share_milli_permille",
                          &link.scheduling_loss_share_milli_permille))
        return detail::malformed225("link_scheduling_loss_share");
      if (!link_number(12, "scheduling_flow_milli_units_day",
                          &link.scheduling_flow_milli_units_day))
        return detail::malformed225("link_flow");
      if (!link_number(13, "scheduling_capacity_milli_units_day",
                          &link.scheduling_capacity_milli_units_day))
        return detail::malformed225("link_scheduling_capacity");
      if (!link_number(14, "scheduling_loss_milli_units_day",
                          &link.scheduling_loss_milli_units_day))
        return detail::malformed225("link_scheduling_loss");
      facility.links.push_back(link);
    }
    candidate.facilities.push_back(facility);
  }
  if (next() != "end") return detail::malformed225("missing_end");
  if (at != links.size()) return detail::malformed225("trailing");
  const std::string error = validate_state225(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity225(
    const Diagnostic225& diagnostic) {
  return std::string(diagnostic_kind_name225(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit225(State225* state,
                             State225 candidate) {
  const std::string error = validate_state225(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic225& diagnostic : diagnostics225(*state))
    ++before[diagnostic_identity225(diagnostic)];
  for (const Diagnostic225& diagnostic :
       diagnostics225(candidate)) {
    const std::string identity =
        diagnostic_identity225(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err225("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Facility225* mutable_facility225(State225* state,
                                      const std::string& id) {
  for (Facility225& facility : state->facilities)
    if (facility.id == id) return &facility;
  return nullptr;
}
inline Node225* mutable_node225(Facility225* facility,
                                const std::string& node_id) {
  for (Node225& node : facility->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link225* mutable_link225(
    Facility225* facility, const std::string& link_id) {
  for (Link225& link : facility->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string facility_unknown225(const std::string& id) {
  return err225("FacilityUnknown", "facility=" + id);
}
inline std::string node_unknown225(const std::string& id,
                                   const std::string& node_id) {
  return err225("NodeUnknown",
                "facility=" + id + ":node=" + node_id);
}
inline std::string link_unknown225(
    const std::string& id, const std::string& link_id) {
  return err225("LinkUnknown",
                "facility=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_facility225(State225* state,
                                  const Facility225& facility) {
  if (state == nullptr)
    return detail::err225("NullTarget", "add_facility");
  State225 candidate = *state;
  candidate.facilities.push_back(facility);
  return detail::commit225(state, std::move(candidate));
}

inline std::string remove_facility225(State225* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err225("NullTarget", "remove_facility");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown225(id);
  State225 candidate = *state;
  candidate.facilities.erase(
      std::remove_if(candidate.facilities.begin(),
                     candidate.facilities.end(),
                     [&id](const Facility225& facility) {
                       return facility.id == id;
                     }),
      candidate.facilities.end());
  return detail::commit225(state, std::move(candidate));
}

inline std::string rename_facility_id225(
    State225* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err225("NullTarget", "rename_facility_id");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown225(id);
  State225 candidate = *state;
  detail::mutable_facility225(&candidate, id)->id = new_id;
  return detail::commit225(state, std::move(candidate));
}

inline std::string set_facility_name225(State225* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err225("NullTarget", "set_facility_name");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown225(id);
  State225 candidate = *state;
  detail::mutable_facility225(&candidate, id)->name = name;
  return detail::commit225(state, std::move(candidate));
}

// Facility kind and every facility parameter atomically,
// so no intermediate FacilityKindConflict or
// ResourceImbalance is created.
inline std::string set_facility_params225(
    State225* state, const std::string& id, FacilityKind225 kind,
    std::int64_t service_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t testing_power_milli_kw,
    std::int64_t daily_sample_demand_milli_units,
    std::int64_t daily_sample_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err225("NullTarget", "set_facility_params");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown225(id);
  State225 candidate = *state;
  Facility225* facility = detail::mutable_facility225(&candidate, id);
  facility->kind = kind;
  facility->service_span_milli_km = service_span_milli_km;
  facility->site_area_milli_m2 = site_area_milli_m2;
  facility->testing_power_milli_kw = testing_power_milli_kw;
  facility->daily_sample_demand_milli_units =
      daily_sample_demand_milli_units;
  facility->daily_sample_capacity_milli_units =
      daily_sample_capacity_milli_units;
  facility->resource_inbound_milli_units_day = resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day = resource_outbound_milli_units_day;
  facility->resource_losses_milli_units_day =
      resource_losses_milli_units_day;
  facility->availability_share_milli_permille =
      availability_share_milli_permille;
  facility->temperature_milli_c = temperature_milli_c;
  return detail::commit225(state, std::move(candidate));
}

inline std::string add_node225(State225* state,
                               const std::string& facility_id,
                               const Node225& node) {
  if (state == nullptr)
    return detail::err225("NullTarget", "add_node");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown225(facility_id);
  State225 candidate = *state;
  detail::mutable_facility225(&candidate, facility_id)
      ->nodes.push_back(node);
  return detail::commit225(state, std::move(candidate));
}

inline std::string remove_node225(State225* state,
                                  const std::string& facility_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err225("NullTarget", "remove_node");
  const Facility225* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown225(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown225(facility_id, node_id);
  State225 candidate = *state;
  Facility225* target =
      detail::mutable_facility225(&candidate, facility_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node225& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit225(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same facility, in the
// same candidate.
inline std::string rename_node_id225(
    State225* state, const std::string& facility_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err225("NullTarget", "rename_node_id");
  const Facility225* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown225(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown225(facility_id, node_id);
  State225 candidate = *state;
  Facility225* target =
      detail::mutable_facility225(&candidate, facility_id);
  detail::mutable_node225(target, node_id)->id = new_id;
  for (Link225& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit225(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node225(State225* state,
                               const std::string& facility_id,
                               const Node225& node) {
  if (state == nullptr)
    return detail::err225("NullTarget", "set_node");
  const Facility225* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown225(facility_id);
  if (facility->find_node(node.id) == nullptr)
    return detail::node_unknown225(facility_id, node.id);
  State225 candidate = *state;
  *detail::mutable_node225(
      detail::mutable_facility225(&candidate, facility_id),
      node.id) = node;
  return detail::commit225(state, std::move(candidate));
}

inline std::string add_link225(State225* state,
                                  const std::string& facility_id,
                                  const Link225& link) {
  if (state == nullptr)
    return detail::err225("NullTarget", "add_link");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown225(facility_id);
  State225 candidate = *state;
  detail::mutable_facility225(&candidate, facility_id)
      ->links.push_back(link);
  return detail::commit225(state, std::move(candidate));
}

inline std::string remove_link225(
    State225* state, const std::string& facility_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err225("NullTarget", "remove_link");
  const Facility225* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown225(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown225(facility_id, link_id);
  State225 candidate = *state;
  Facility225* target =
      detail::mutable_facility225(&candidate, facility_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link225& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit225(state, std::move(candidate));
}

inline std::string rename_link_id225(
    State225* state, const std::string& facility_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err225("NullTarget", "rename_link_id");
  const Facility225* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown225(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown225(facility_id, link_id);
  State225 candidate = *state;
  detail::mutable_link225(
      detail::mutable_facility225(&candidate, facility_id),
      link_id)
      ->id = new_id;
  return detail::commit225(state, std::move(candidate));
}

// Kind, channel_class, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or SchedulingLossConflict is
// created.
inline std::string set_link225(State225* state,
                                  const std::string& facility_id,
                                  const Link225& link) {
  if (state == nullptr)
    return detail::err225("NullTarget", "set_link");
  const Facility225* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown225(facility_id);
  if (facility->find_link(link.id) == nullptr)
    return detail::link_unknown225(facility_id, link.id);
  State225 candidate = *state;
  *detail::mutable_link225(
      detail::mutable_facility225(&candidate, facility_id),
      link.id) = link;
  return detail::commit225(state, std::move(candidate));
}

inline std::string swap_link225(State225* state,
                                   const std::string& facility_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err225("NullTarget", "swap_link");
  const Facility225* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown225(facility_id);
  if (facility->find_link(first_id) == nullptr)
    return detail::link_unknown225(facility_id, first_id);
  if (facility->find_link(second_id) == nullptr)
    return detail::link_unknown225(facility_id, second_id);
  State225 candidate = *state;
  Facility225* target =
      detail::mutable_facility225(&candidate, facility_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit225(state, std::move(candidate));
}

inline std::string set_capacity225(State225* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err225("NullTarget", "set_capacity");
  State225 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit225(state, std::move(candidate));
}

inline std::string set_limits225(
    State225* state, std::size_t max_nodes_per_facility,
    std::size_t max_links_per_facility,
    std::int64_t max_total_length_per_facility) {
  if (state == nullptr)
    return detail::err225("NullTarget", "set_limits");
  State225 candidate = *state;
  candidate.max_nodes_per_facility = max_nodes_per_facility;
  candidate.max_links_per_facility = max_links_per_facility;
  candidate.max_total_length_per_facility =
      max_total_length_per_facility;
  return detail::commit225(state, std::move(candidate));
}

inline std::string load_demo225(State225* state) {
  if (state == nullptr)
    return detail::err225("NullTarget", "load_demo");
  State225 candidate = make_demo_state225();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear225(State225* state) {
  if (state == nullptr)
    return detail::err225("NullTarget", "clear");
  State225 candidate = *state;
  candidate.facilities.clear();
  return detail::commit225(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a facility_kind clamp unbalancing reception_office, a
// link clamp breaking loss time, a connector
// landing on an sample_gate) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* facility_field225(
    Facility225* facility, const std::string& field) {
  if (field == "service_span_milli_km")
    return &facility->service_span_milli_km;
  if (field == "site_area_milli_m2")
    return &facility->site_area_milli_m2;
  if (field == "testing_power_milli_kw")
    return &facility->testing_power_milli_kw;
  if (field == "daily_sample_demand_milli_units")
    return &facility->daily_sample_demand_milli_units;
  if (field == "daily_sample_capacity_milli_units")
    return &facility->daily_sample_capacity_milli_units;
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
inline std::int64_t* node_field225(Node225* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "testing_readiness_share_milli_permille")
    return &node->testing_readiness_share_milli_permille;
  if (field == "scheduling_capacity_milli_units_day")
    return &node->scheduling_capacity_milli_units_day;
  if (field == "net_resource_flow_milli_units_day")
    return &node->net_resource_flow_milli_units_day;
  if (field == "assigned_analysts_milli_units")
    return &node->assigned_analysts_milli_units;
  if (field == "analyst_capacity_milli_units")
    return &node->analyst_capacity_milli_units;
  if (field == "sample_stage_milli")
    return &node->sample_stage_milli;
  if (field == "scheduling_need_milli_units_day")
    return &node->scheduling_need_milli_units_day;
  if (field == "analyst_need_milli_units_day")
    return &node->analyst_need_milli_units_day;
  if (field == "temp_min_milli_c")
    return &node->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &node->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* link_field225(
    Link225* link, const std::string& field) {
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
// Rebalance authored sample_category exactly: resource outbound
// use takes resource inbound minus resource losses;
// resource losses above resource inbound are trimmed to
// resource inbound with zero resource outbound.
inline void rebalance_sample_category225(Facility225* facility) {
  facility->resource_inbound_milli_units_day = clamp225(
      facility->resource_inbound_milli_units_day, 0,
      kMaxSampleCategoryMilliUnitsDay225);
  facility->resource_losses_milli_units_day = clamp225(
      facility->resource_losses_milli_units_day, 0,
      kMaxSampleCategoryMilliUnitsDay225);
  if (facility->resource_losses_milli_units_day >
      facility->resource_inbound_milli_units_day)
    facility->resource_losses_milli_units_day =
        facility->resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day =
      facility->resource_inbound_milli_units_day -
      facility->resource_losses_milli_units_day;
}
// Clamp the facility_kind-window fields into the
// window, rebalance sample_category, raise daily capacity
// to the authored daily demand and raise link
// service radiuss to a raised facility
// length,
// so a facility heal creates no FacilityKindConflict,
// ResourceImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_facility225(Facility225* facility) {
  const FacilityKindRange225 range =
      facility_kind_range225(facility->kind);
  facility->site_area_milli_m2 = clamp225(
      facility->site_area_milli_m2, range.area_lo,
      range.area_hi);
  facility->testing_power_milli_kw = clamp225(
      facility->testing_power_milli_kw, range.testing_power_lo,
      range.testing_power_hi);
  facility->availability_share_milli_permille = clamp225(
      facility->availability_share_milli_permille, range.availability_window_lo,
      range.availability_window_hi);
  facility->service_span_milli_km = clamp225(
      facility->service_span_milli_km, range.length_lo,
      range.length_hi);
  facility->temperature_milli_c = clamp225(
      facility->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_sample_category225(facility);
  if (facility->daily_sample_demand_milli_units >
      facility->daily_sample_capacity_milli_units) {
    facility->daily_sample_capacity_milli_units =
        std::min<std::int64_t>(
            kMaxDailySampleMilliUnits225,
            facility->daily_sample_demand_milli_units);
    if (facility->daily_sample_demand_milli_units >
        facility->daily_sample_capacity_milli_units)
      facility->daily_sample_demand_milli_units =
          facility->daily_sample_capacity_milli_units;
  }
  for (Link225& link : facility->links)
    if (link.service_radius_milli_km >= 0 &&
        link.service_radius_milli_km <
            facility->service_span_milli_km)
      link.service_radius_milli_km =
          facility->service_span_milli_km;
  // Widen sample_category temperature windows to the
  // settled ambient temperature so a facility heal
  // creates no TemperatureConflict.
  for (Node225& node : facility->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if ((node.kind == NodeKind225::ReportBank ||
         node.kind == NodeKind225::SampleBank) &&
        node.sample_category != SampleCategory225::Empty) {
      if (facility->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = facility->temperature_milli_c;
      if (facility->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = facility->temperature_milli_c;
    }
  }
}
// Settle a node net resource flow / report_bank / sample_category
// state: clamp domains, net resource flow sign matches
// the kind, net resource flow within scheduling capacity,
// assigned analysts only on a report_bank node and
// never above report_bank capacity, sample-category definition
// matches the kind, testing_readiness_share settled out
// of congestion and analyst_saturation, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// CongestionRisk, AnalystSaturationRisk or
// TemperatureConflict.
inline void settle_node225(
    Node225* node,
    FacilityKind225 facility_kind =
        FacilityKind225::TestingLaboratory) {
  node->x_milli_m = clamp225(node->x_milli_m,
                            -kMaxCoordinateMilliM225,
                            kMaxCoordinateMilliM225);
  node->y_milli_m = clamp225(node->y_milli_m,
                            -kMaxCoordinateMilliM225,
                            kMaxCoordinateMilliM225);
  node->testing_readiness_share_milli_permille = clamp225(
      node->testing_readiness_share_milli_permille,
      kMinTestingReadinessShareMilliPermille225,
      kMaxTestingReadinessShareMilliPermille225);
  node->scheduling_capacity_milli_units_day = clamp225(
      node->scheduling_capacity_milli_units_day, 0,
      kMaxNodeLineCapacityMilliUnitsDay225);
  node->net_resource_flow_milli_units_day = clamp225(
      node->net_resource_flow_milli_units_day, -kMaxNetResourceFlowMilliUnitsDay225,
      kMaxNetResourceFlowMilliUnitsDay225);
  node->assigned_analysts_milli_units = clamp225(
      node->assigned_analysts_milli_units, 0,
      kMaxOccupiedAnalystMilliUnits225);
  node->analyst_capacity_milli_units = clamp225(
      node->analyst_capacity_milli_units, 0,
      kMaxOccupiedAnalystMilliUnits225);
  if (node->kind == NodeKind225::ClientKiosk &&
      node->net_resource_flow_milli_units_day < 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind == NodeKind225::SampleBank &&
      node->net_resource_flow_milli_units_day > 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind != NodeKind225::ClientKiosk &&
      node->kind != NodeKind225::SampleBank &&
      node->kind != NodeKind225::ReportBank)
    node->net_resource_flow_milli_units_day = 0;
  node->net_resource_flow_milli_units_day = clamp225(
      node->net_resource_flow_milli_units_day, -node->scheduling_capacity_milli_units_day,
      node->scheduling_capacity_milli_units_day);
  if (node->kind != NodeKind225::ReportBank) {
    node->assigned_analysts_milli_units = 0;
    node->analyst_capacity_milli_units = 0;
  } else {
    if (node->analyst_capacity_milli_units <
        node->assigned_analysts_milli_units)
      node->analyst_capacity_milli_units =
          node->assigned_analysts_milli_units;
    if (node->net_resource_flow_milli_units_day != 0 &&
        node->analyst_capacity_milli_units == 0)
      node->analyst_capacity_milli_units =
          node->net_resource_flow_milli_units_day > 0
              ? node->net_resource_flow_milli_units_day
              : -node->net_resource_flow_milli_units_day;
  }
  node->sample_stage_milli = clamp225(
      node->sample_stage_milli, 0, kMaxHandlingStageMilli225);
  node->scheduling_need_milli_units_day = clamp225(
      node->scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay225);
  node->analyst_need_milli_units_day = clamp225(
      node->analyst_need_milli_units_day, 0,
      kMaxAnalystNeedMilliUnitsDay225);
  node->temp_min_milli_c = clamp225(
      node->temp_min_milli_c, kMinTemperatureMilliC225,
      kMaxTemperatureMilliC225);
  node->temp_max_milli_c = clamp225(
      node->temp_max_milli_c, kMinTemperatureMilliC225,
      kMaxTemperatureMilliC225);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind225::ReportBank ||
      node->kind == NodeKind225::SampleBank) {
    if (node->sample_category == SampleCategory225::Empty)
      node->sample_category = SampleCategory225::GeneralProduct;
    if (node->sample_stage_milli < 1000)
      node->sample_stage_milli = 3000;
    if (node->scheduling_need_milli_units_day <= 0)
      node->scheduling_need_milli_units_day = 5000;
    if (node->analyst_need_milli_units_day <= 0)
      node->analyst_need_milli_units_day = 8000;
    const std::int64_t congestion_floor =
        node->scheduling_need_milli_units_day *
        kCongestionPerSchedulingNeed225;
    if (node->testing_readiness_share_milli_permille < congestion_floor)
      node->testing_readiness_share_milli_permille = congestion_floor;
    if (node->kind == NodeKind225::ReportBank &&
        node->sample_category != SampleCategory225::FoodSample &&
        facility_kind != FacilityKind225::SpecialEquipmentInspectionInstitute &&
        node->analyst_capacity_milli_units > 0 &&
        node->assigned_analysts_milli_units * 1000 >
            kAnalystSaturationOccupancyPermille225 *
                node->analyst_capacity_milli_units)
      node->assigned_analysts_milli_units =
          kAnalystSaturationOccupancyPermille225 *
              node->analyst_capacity_milli_units / 1000;
  } else {
    node->sample_category = SampleCategory225::Empty;
    node->sample_stage_milli = 0;
    node->scheduling_need_milli_units_day = 0;
    node->analyst_need_milli_units_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// sample_gate), excluding the given id; "" when none.
inline std::string anchor_node225(const Facility225& facility,
                                  const std::string& exclude) {
  for (const Node225* node : distinct_nodes225(facility))
    if (node->id != exclude &&
        node->kind != NodeKind225::SampleGate)
      return node->id;
  return "";
}
inline std::string unique_link_id225(
    const Facility225& facility, const std::string& base) {
  if (facility.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id225(
    const Facility225& facility, const std::string& base) {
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
inline void settle_link225(Facility225* facility, Link225* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node225(*facility, link->from_node);
    if (target.empty()) {
      for (const Node225* node : distinct_nodes225(*facility))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id225(*facility, "heal_gate");
      facility->nodes.push_back(make_node225(
          target, "Heal sample_gate", NodeKind225::SampleGate, 0, 0,
          facility->service_span_milli_km, 1000000, 0));
    } else {
      Node225* node = mutable_node225(facility, target);
      if (node != nullptr && node->kind == NodeKind225::SampleGate &&
          node_degree225(*facility, target) >= 1) {
        node->kind = NodeKind225::ReceptionOffice;
        settle_node225(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind225::TestingRoute &&
      facility->kind != FacilityKind225::TestingLaboratory &&
      facility->kind != FacilityKind225::MetrologyCenter &&
      facility->kind != FacilityKind225::FoodSafetyTestingStation &&
      facility->kind != FacilityKind225::EnvironmentalMonitoringStation)
    link->kind = LinkKind225::Connector;
  if (link->channel_class == ChannelClass225::HeavyEquipmentDispatch &&
      facility->kind != FacilityKind225::SpecialEquipmentInspectionInstitute &&
      facility->kind != FacilityKind225::MetrologyCenter &&
      facility->kind != FacilityKind225::FoodSafetyTestingStation)
    link->channel_class = ChannelClass225::SealedSampleVan;
  if (facility->kind == FacilityKind225::SpecialEquipmentInspectionInstitute &&
      link->channel_class != ChannelClass225::HeavyEquipmentDispatch)
    link->channel_class = ChannelClass225::HeavyEquipmentDispatch;
  link->length_milli_km =
      clamp225(link->length_milli_km, 1, kMaxLengthMilliKm225);
  link->leg_count_milli = clamp225(
      (link->leg_count_milli + 500) / 1000 * 1000,
      kMinLegCountMilli225, kMaxLegCountMilli225);
  link->crew_capacity_milli_persons = clamp225(
      link->crew_capacity_milli_persons,
      kMinCrewCapacityMilliPersons225,
      kMaxCrewCapacityMilliPersons225);
  link->service_radius_milli_km = clamp225(
      link->service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm225);
  std::int64_t rating_cap = kMaxServiceRadiusMilliDm225;
  if (facility->kind == FacilityKind225::CertificationCenter)
    rating_cap = kMaxCertificationCenterServiceRadiusMilliDm225;
  if (facility->kind == FacilityKind225::DrugInspectionInstitute)
    rating_cap = kMaxDrugInspectionInstituteServiceRadiusMilliDm225;
  if (link->service_radius_milli_km > rating_cap)
    link->service_radius_milli_km = rating_cap;
  if (link->service_radius_milli_km <
          facility->service_span_milli_km &&
      facility->service_span_milli_km <= rating_cap &&
      facility->service_span_milli_km >=
          kMinServiceSpanMilliKm225)
    link->service_radius_milli_km =
        facility->service_span_milli_km;
  link->scheduling_loss_share_milli_permille = clamp225(
      link->scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille225);
  if (facility->kind == FacilityKind225::SpecialEquipmentInspectionInstitute &&
      link->scheduling_loss_share_milli_permille >
          kMaxSpecialEquipmentInspectionInstituteSchedulingLossShareMilliPermille225)
    link->scheduling_loss_share_milli_permille =
        kMaxSpecialEquipmentInspectionInstituteSchedulingLossShareMilliPermille225;
  link->scheduling_flow_milli_units_day =
      clamp225(link->scheduling_flow_milli_units_day, 0, kMaxLinkFlowMilliUnitsDay225);
  link->scheduling_capacity_milli_units_day =
      clamp225(link->scheduling_capacity_milli_units_day, 0, kMaxLinkFlowMilliUnitsDay225);
  if (link->scheduling_flow_milli_units_day > link->scheduling_capacity_milli_units_day)
    link->scheduling_capacity_milli_units_day = link->scheduling_flow_milli_units_day;
  const Node225* from = facility->find_node(link->from_node);
  const Node225* to = facility->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind225::TrunkRoute &&
        from->kind != NodeKind225::ScreeningBench &&
        to->kind != NodeKind225::ScreeningBench)
      link->kind = LinkKind225::Connector;
    if (link->kind == LinkKind225::BackupRoute &&
        from->kind != NodeKind225::OverflowSampleYard &&
        from->kind != NodeKind225::SealedTransferLane &&
        to->kind != NodeKind225::OverflowSampleYard &&
        to->kind != NodeKind225::SealedTransferLane)
      link->kind = LinkKind225::Connector;
  }
  link->scheduling_loss_milli_units_day = clamp225(expected_scheduling_loss225(*link), 0,
                                 kMaxSchedulingLossMilliUnitsDay225);
}
// Placeholder connector link between two nodes, authored
// clean for the facility kind (kind, channel_class,
// service radius at service span,
// scheduling_loss settled, flow
// under capacity, signature new in the facility).
inline Link225 placeholder_connector_link225(
    const Facility225& facility, const std::string& from,
    const std::string& to) {
  ChannelClass225 channel_class = ChannelClass225::SealedSampleVan;
  std::int64_t circuits = 2000;
  if (facility.kind == FacilityKind225::SpecialEquipmentInspectionInstitute)
    channel_class = ChannelClass225::HeavyEquipmentDispatch;
  if (facility.kind == FacilityKind225::CertificationCenter) {
    channel_class = ChannelClass225::ClientAccess;
    circuits = 1000;
  }
  if (facility.kind == FacilityKind225::DrugInspectionInstitute) {
    channel_class = ChannelClass225::TestingTelemetry;
    circuits = 1000;
  }
  const std::int64_t rating = clamp225(
      facility.service_span_milli_km,
      kMinServiceSpanMilliKm225,
      kMaxServiceRadiusMilliDm225);
  const std::int64_t share =
      facility.kind == FacilityKind225::SpecialEquipmentInspectionInstitute ? 10000 : 20000;
  Link225 link = make_link225(
      unique_link_id225(facility, "heal_tie"), "Heal connector",
      LinkKind225::Connector, channel_class, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link225* existing : distinct_links225(facility))
    signatures.insert(link_signature225(*existing));
  while (signatures.find(link_signature225(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-sample_gate node per component where one
// exists), in node-table sample-category.
inline std::vector<std::string> component_anchors225(
    const Facility225& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node225* node : distinct_nodes225(facility))
    node_ids.insert(node->id);
  for (const Link225* link :
       distinct_links225(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> valid;
  for (const Node225* node : distinct_nodes225(facility)) {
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
      const Node225* workload_node = facility.find_node(member);
      if (workload_node != nullptr &&
          workload_node->kind != NodeKind225::SampleGate) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first225(State225* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err225("NullTarget", "heal_first");
  const std::vector<Diagnostic225> diagnostics =
      diagnostics225(*state);
  if (diagnostics.empty())
    return detail::err225("NoDiagnostic", "heal_first");
  const Diagnostic225 first = diagnostics.front();
  State225 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind225::CapacityExceeded: {
      if (first.entity == "facilities") {
        candidate.capacity = std::min<std::size_t>(
            kMaxFacilitys225, candidate.facilities.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Facility225& facility = candidate.facilities[first.index];
        Link225& link =
            facility.links[first.sub_index];
        const std::int64_t was =
            link.scheduling_capacity_milli_units_day;
        detail::settle_link225(&facility, &link);
        action = "raised placeholder "
                 "scheduling_capacity_milli_units_day to " +
                 std::to_string(
                     link.scheduling_capacity_milli_units_day) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Facility225& facility = candidate.facilities[first.index];
        Node225& node = facility.nodes[first.sub_index];
        const std::int64_t was_net_flow =
            node.net_resource_flow_milli_units_day;
        const std::int64_t was_stored =
            node.assigned_analysts_milli_units;
        detail::settle_node225(&node);
        action = "settled placeholder net_resource_flow_milli_units_day " +
                 std::to_string(node.net_resource_flow_milli_units_day) +
                 " and assigned_analysts_milli_units " +
                 std::to_string(node.assigned_analysts_milli_units) +
                 " within authored capacity for node " +
                 node.id + " in " + facility.id + " (was net resource flow " +
                 std::to_string(was_net_flow) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_facility =
            std::min<std::size_t>(
                kMaxNodesPerFacility225,
                candidate.facilities[first.index].nodes.size());
        action = "raised authored max_nodes_per_facility to " +
                 std::to_string(
                     candidate.max_nodes_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_facility =
            std::min<std::size_t>(
                kMaxLinksPerFacility225,
                candidate.facilities[first.index]
                    .links.size());
        action = "raised authored max_links_per_facility "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length225(candidate.facilities[first.index]);
        candidate.max_total_length_per_facility =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_facility to " +
            std::to_string(
                candidate.max_total_length_per_facility) +
            " (disclosed placeholder)";
      } else {
        Facility225& facility = candidate.facilities[first.index];
        const std::int64_t was =
            facility.daily_sample_capacity_milli_units;
        detail::settle_facility225(&facility);
        action = "raised placeholder "
                 "daily_sample_capacity_milli_units to " +
                 std::to_string(
                     facility.daily_sample_capacity_milli_units) +
                 " for " + facility.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind225::DuplicateFacilityId: {
      action = "dropped duplicate facility row " + first.subject +
               " (disclosed placeholder)";
      candidate.facilities.erase(
          candidate.facilities.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind225::EmptyFacilityName: {
      Facility225& facility = candidate.facilities[first.index];
      facility.name = "Unnamed facility";
      action = "authored placeholder facility name for " +
               facility.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind225::ParameterOutOfRange: {
      Facility225& facility = candidate.facilities[first.index];
      if (first.entity == "facility") {
        for (const detail::ParamDomain225& domain :
             detail::facility_domains225(facility)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::facility_field225(&facility, domain.field);
          const std::int64_t placeholder = detail::clamp225(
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
        detail::settle_facility225(&facility);
      } else if (first.entity == "node") {
        Node225& node = facility.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain225& domain :
             detail::node_domains225(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field225(&node, domain.field);
          const std::int64_t placeholder = detail::clamp225(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node225(&node);
      } else {
        Link225& link =
            facility.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain225& domain :
             detail::link_domains225(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field225(&link, domain.field);
          const std::int64_t placeholder = detail::clamp225(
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
        detail::settle_link225(&facility, &link);
      }
      break;
    }
    case DiagnosticKind225::FacilityKindConflict: {
      Facility225& facility = candidate.facilities[first.index];
      const FacilityKindRange225 range =
          facility_kind_range225(facility.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp225(*target, lo, hi);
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
      fix("testing_power_milli_kw",
          &facility.testing_power_milli_kw, range.testing_power_lo,
          range.testing_power_hi);
      fix("availability_share_milli_permille",
          &facility.availability_share_milli_permille, range.availability_window_lo,
          range.availability_window_hi);
      fix("service_span_milli_km",
          &facility.service_span_milli_km, range.length_lo,
          range.length_hi);
      fix("temperature_milli_c", &facility.temperature_milli_c,
          range.temperature_lo, range.temperature_hi);
      detail::settle_facility225(&facility);
      action = "authored placeholder " + fixes + " for " +
               facility.id + " facility_kind " +
               facility_kind_name225(facility.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind225::DuplicateNodeId: {
      Facility225& facility = candidate.facilities[first.index];
      action = "dropped duplicate node row " +
               facility.nodes[first.sub_index].id + " in " +
               facility.id + " (disclosed placeholder)";
      facility.nodes.erase(facility.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind225::DuplicateLink: {
      Facility225& facility = candidate.facilities[first.index];
      Link225& link = facility.links[first.sub_index];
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
            signatures.insert(detail::link_signature225(
                facility.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm225; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link225 probe = link;
          if (up <= kMaxLengthMilliKm225) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature225(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature225(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link225(&facility, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", scheduling_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind225::TopologyConflict:
    case DiagnosticKind225::SchedulingLossConflict: {
      Facility225& facility = candidate.facilities[first.index];
      if (first.entity == "node") {
        Node225& node = facility.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind225 was = node.kind;
          node.kind = was == NodeKind225::SampleGate
                          ? NodeKind225::ReceptionOffice
                          : NodeKind225::SampleGate;
          detail::settle_node225(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name225(node.kind)) +
                   " for node " + node.id + " in " + facility.id +
                   " (was " + node_kind_name225(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_flow =
              node.net_resource_flow_milli_units_day;
          detail::settle_node225(&node);
          action = "settled placeholder net-reception_office/report_bank/sample_category "
                   "for node " +
                   node.id + " in " + facility.id +
                   " (net_resource_flow_milli_units_day " +
                   std::to_string(node.net_resource_flow_milli_units_day) +
                   " was " + std::to_string(was_net_flow) +
                   ", assigned_analysts_milli_units " +
                   std::to_string(
                       node.assigned_analysts_milli_units) +
                   ", analyst_capacity_milli_units " +
                   std::to_string(
                       node.analyst_capacity_milli_units) +
                   ", disclosed placeholder)";
        }
      } else {
        Link225& link =
            facility.links[first.sub_index];
        detail::settle_link225(&facility, &link);
        action = "authored placeholder kind/channel_class/"
                 "rating/loss-share/circuit/loss billing "
                 "for link " +
                 link.id + " in " + facility.id + " (kind " +
                 link_kind_name225(link.kind) +
                 ", channel_class " +
                 channel_class_name225(link.channel_class) +
                 ", scheduling_loss_milli_units_day " +
                 std::to_string(link.scheduling_loss_milli_units_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind225::ResourceImbalance: {
      Facility225& facility = candidate.facilities[first.index];
      const std::int64_t was_consumption =
          facility.resource_outbound_milli_units_day;
      detail::rebalance_sample_category225(&facility);
      action = "rebalanced placeholder "
               "resource_outbound_milli_units_day to " +
               std::to_string(facility.resource_outbound_milli_units_day) +
               " for " + facility.id + " (was " +
               std::to_string(was_consumption) +
               ", resource inbound equals resource outbound plus resource losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind225::DanglingNode: {
      Facility225& facility = candidate.facilities[first.index];
      Link225& link = facility.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&facility](std::string* meter,
                                      const std::string& other) {
        if (facility.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node225(facility, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // sample_gate (degree one once attached).
          facility.nodes.push_back(make_node225(
              *meter, *meter, NodeKind225::SampleGate, 0, 0,
              facility.service_span_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link225(&facility, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + facility.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind225::IsolatedNode: {
      Facility225& facility = candidate.facilities[first.index];
      Node225& node = facility.nodes[first.sub_index];
      std::string target =
          detail::anchor_node225(facility, node.id);
      if (target.empty()) {
        for (const Node225* other : distinct_nodes225(facility))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id225(facility,
                                           "heal_gate");
        facility.nodes.push_back(make_node225(
            target, "Heal sample_gate", NodeKind225::SampleGate, 0,
            0, facility.service_span_milli_km, 1000000, 0));
      }
      const Link225 tie =
          detail::placeholder_connector_link225(facility, node.id,
                                           target);
      facility.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind225::ReceptionOffice) {
        node.kind = NodeKind225::SampleGate;
        detail::settle_node225(&node);
        rekind = ", node rekinded reception_office to sample_gate";
      }
      Node225* target_node =
          detail::mutable_node225(&facility, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind225::SampleGate &&
          node_degree225(facility, target) > 1) {
        target_node->kind = NodeKind225::ReceptionOffice;
        detail::settle_node225(target_node);
        rekind += ", target rekinded sample_gate to reception_office";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind225::DisconnectedComponent: {
      Facility225& facility = candidate.facilities[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors225(facility);
      const Link225 tie =
          detail::placeholder_connector_link225(facility, anchors[0],
                                           anchors[1]);
      facility.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node225* anchor =
            detail::mutable_node225(&facility, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind225::SampleGate &&
            node_degree225(facility, anchors[a]) > 1) {
          anchor->kind = NodeKind225::ReceptionOffice;
          detail::settle_node225(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded sample_gate to reception_office";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind225::CongestionRisk:
    case DiagnosticKind225::AnalystSaturationRisk:
    case DiagnosticKind225::TemperatureConflict: {
      Facility225& facility = candidate.facilities[first.index];
      Node225& node = facility.nodes[first.sub_index];
      const std::int64_t was_testing_readiness_share =
          node.testing_readiness_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node225(&node, facility.kind);
      if (node.kind == NodeKind225::ReportBank &&
          node.sample_category != SampleCategory225::Empty) {
        if (facility.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = facility.temperature_milli_c;
        if (facility.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = facility.temperature_milli_c;
      }
      action =
          std::string("settled placeholder sample_category "
                      "definition for node ") +
          node.id + " in " + facility.id +
          " (testing_readiness_share_milli_permille " +
          std::to_string(
              node.testing_readiness_share_milli_permille) +
          " was " + std::to_string(was_testing_readiness_share) +
          ", temp window " +
          std::to_string(node.temp_min_milli_c) + ".." +
          std::to_string(node.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state225(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count225(candidate) >= diagnostics.size())
    return detail::err225(
        "HealNotReducing",
        std::string(diagnostic_kind_name225(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name225(first.kind)) +
              ": " + action;
  return "";
}

inline std::string refuse_runtime_testing_scheduling225() {
  return detail::err225(
      "RuntimeTestingSchedulingRefused",
      "authored_only=true:runtime_testing_scheduling=NOT_DONE");
}
inline std::string refuse_runtime_sample_simulation225() {
  return detail::err225(
      "RuntimeSampleSimulationRefused",
      "authored_only=true:runtime_sample_simulation=NOT_DONE");
}
inline std::string refuse_persistence225() {
  return detail::err225("PersistenceRefused",
                        "serialize225=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string refuse_real_window225() {
  return detail::err225("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe225(const State225& state) {
  const Summary225 summary = summary225(state);
  return "Quality225 facilities=" +
         std::to_string(summary.facility_count) + " distinct=" +
         std::to_string(summary.distinct_facility_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_sample_demand_milli_units=" +
         std::to_string(
             summary.total_daily_sample_demand_milli_units) +
         " mean_daily_sample_demand_milli_units=" +
         std::to_string(
             summary.mean_daily_sample_demand_milli_units) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " report_banks=" +
         std::to_string(summary.report_bank_count) +
         " mean_sample_stage_milli=" +
         std::to_string(summary.mean_sample_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_testing_scheduling=NOT_DONE "
         "runtime_sample_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe225 {
  bool drawn = false;
  std::string title;
  std::vector<FacilityRow225> facility_rows;
  std::vector<LinkRow225> link_rows;
  std::vector<NodeRow225> node_rows;
  std::vector<Diagnostic225> diagnostics;
  Summary225 summary;
  std::size_t facility_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_sample_demand_milli_units = 0;
  std::int64_t mean_daily_sample_demand_milli_units = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t sample_bank_count = 0;
  std::int64_t mean_sample_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult225 {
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
inline void apply_edit225(State225* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text225(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_facility_id225(
    const State225& state, const std::string& base) {
  if (state.find_facility(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_facility(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note225(
    const FacilityEvaluation225& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateFacilityId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult225 render_section225(
    State225* state, Probe225* probe = nullptr) {
  SectionResult225 result;
  Probe225 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe225();
  if (state == nullptr) {
    result.error = detail::err225("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Quality facilities (225)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Quality facilities (225)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "enwindow157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174/rail175/airport176/basestation177/waterworks178/firerescue179/hospital180/school181/police182/tourism183/retail185/food186/hotel187/office188/residential189/factory190/powerplant191/recycling192/park193/cemetery194/worship195/theatre196/library197/museum198/zoo199/amusement200/cinema201/fitness202/beauty203/pet204/autorepair205/fuelstation206/parking207/transit209/taxi210/courier211/bank212/civic213/court214/prison216/insurance217/telecom218/media219/datacenter220/ecommerce221/freight222/coldchain223/customs224; authored_only, "
      "runtime testing scheduling NOT_DONE, "
      "runtime sample simulation NOT_DONE, real "
      "window/click/GPU NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##225"))
    detail::apply_edit225(
        state, load_demo225(state),
        "loaded authored demo (11 facility rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or dispatched)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##225"))
    detail::apply_edit225(state, clear225(state),
                          "cleared to no facility "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##225")) {
    std::string healed;
    const std::string error = heal_first225(state, &healed);
    detail::apply_edit225(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Port Quality Facility##225")) {
    const std::string id =
        detail::unique_facility_id225(*state, "testing_laboratory");
    Facility225 facility = make_facility225(
        id, id, FacilityKind225::TestingLaboratory, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    facility.nodes.push_back(make_node225(
        "client_kiosk_node", "ClientKiosk", NodeKind225::ClientKiosk,
        -12000000, 0, 10000, 5000000, 4000000));
    facility.nodes.push_back(make_node225(
        "sealed_transfer_lane_node", "SealedTransferLane", NodeKind225::SealedTransferLane,
        0, 0, 10000, 6000000, 0));
    facility.nodes.push_back(make_node225(
        "sample_bank", "SampleBank", NodeKind225::SampleBank, 10000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node225(
        "report_bank_node", "ReportBank", NodeKind225::ReportBank, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    facility.links.push_back(make_link225(
        "inbound_resource", "Inbound resource route", LinkKind225::QualityRoute,
        ChannelClass225::SealedSampleVan, "client_kiosk_node", "sealed_transfer_lane_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link225(
        "sample_bank_feed", "SampleBank feed", LinkKind225::TestingRoute,
        ChannelClass225::SealedSampleVan, "sealed_transfer_lane_node", "sample_bank", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link225(
        "report_bank_tie", "ReportBank connector", LinkKind225::Connector,
        ChannelClass225::SealedContainer, "sealed_transfer_lane_node", "report_bank_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit225(
        state, add_facility225(state, facility),
        "added testing_laboratory facility " + id +
            " (client_kiosk/sealed_transfer_lane/sample_bank/report_bank nodes, "
            "quality_route/testing_route/connector links)");
  }

  const std::vector<FacilityRow225> facility_rows =
      facility_rows225(*state);
  const std::vector<LinkRow225> link_rows =
      link_rows225(*state);
  const std::vector<NodeRow225> node_rows =
      node_rows225(*state);
  const std::vector<Diagnostic225> diagnostics =
      diagnostics225(*state);
  const Summary225 summary = summary225(*state);
  probe->facility_rows = facility_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->facility_count = summary.facility_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_sample_demand_milli_units =
      summary.total_daily_sample_demand_milli_units;
  probe->mean_daily_sample_demand_milli_units =
      summary.mean_daily_sample_demand_milli_units;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->sample_bank_count = summary.sample_bank_count;
  probe->mean_sample_stage_milli =
      summary.mean_sample_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu facility definitions (%zu distinct, known "
      "total daily sample demand %lld milli units, mean "
      "daily sample demand %lld, total site area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu sample-bank nodes, mean sample stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu facility, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.facility_count, summary.distinct_facility_count,
      static_cast<long long>(
          summary.total_daily_sample_demand_milli_units),
      static_cast<long long>(
          summary.mean_daily_sample_demand_milli_units),
      static_cast<long long>(summary.total_site_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_facility_count, summary.node_count,
      summary.report_bank_count,
      static_cast<long long>(
          summary.mean_sample_stage_milli),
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
            "##quality225_connectivity", ImVec2(0.0f, canvas_h),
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
                    IM_COL32(215, 220, 226, 255),
                    "facility (kind, site area, "
                    "testing power)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 220, 226, 255),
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
        const Facility225& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation225 evaluation =
            evaluate_facility225(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, testing_power %lld)",
            facility.id.c_str(),
            facility_kind_name225(facility.kind),
            static_cast<long long>(
                facility.site_area_milli_m2),
            static_cast<long long>(
                facility.testing_power_milli_kw));
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 220, 226, 255), label);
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
              detail::withheld_note225(evaluation, duplicate);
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
              std::to_string(evaluation.report_bank_count) +
              " sample-bank nodes, mean sample stage " +
              std::to_string(
                  evaluation.mean_sample_stage_milli);
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s", note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 220, 226, 255), note);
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
            "##quality225_links", ImVec2(0.0f, canvas_h), true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float node_x = origin.x + label_w;
      const float node_w = std::max(
          80.0f,
          ImGui::GetContentRegionAvail().x - label_w - 500.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 220, 226, 255),
                    "facility (nodes, links, components)");
      draw->AddText(ImVec2(node_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 220, 226, 255),
                    "link blocks by kind, width = length");
      const ImU32 kind_colors[6] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 212, 90, 255),
          IM_COL32(90, 192, 230, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility225& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation225 evaluation =
            evaluate_facility225(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu nodes, %zu links, %zu components)",
            facility.id.c_str(), evaluation.node_count,
            evaluation.link_count, evaluation.component_count);
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 220, 226, 255), label);
        const ImVec2 node_min(node_x, y + 4.0f);
        const ImVec2 node_max(node_x + node_w, y + strip_h - 6.0f);
        draw->AddRectFilled(node_min, node_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld &&
            evaluation.total_length_milli_km > 0) {
          float cursor = node_x;
          for (const Link225* link :
               distinct_links225(facility)) {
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
              detail::withheld_note225(evaluation, duplicate);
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
                      IM_COL32(215, 220, 226, 255), note);
        ++result.link_strips_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Link strips: authored links only "
        "(quality_route orange, testing_route yellow, "
        "connector blue, trunk_route grey, "
        "backup_route purple, client_route red); "
        "withheld facilities are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic225& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!facility_rows.empty() &&
      ImGui::BeginTable("##quality225_facilities_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Facility",
                            ImGuiTableColumnFlags_WidthFixed,
                            192.0f);
    ImGui::TableSetupColumn("Kind",
                            ImGuiTableColumnFlags_WidthFixed,
                            130.0f);
    ImGui::TableSetupColumn("Area / testing power",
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
    for (const FacilityRow225& row : facility_rows) {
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
                      row.testing_power_milli_kw));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli units",
          static_cast<long long>(
              row.daily_sample_demand_milli_units));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text225(row.status);
      ++result.facility_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##quality225_links_table", 7,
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
    ImGui::TableSetupColumn("Sample-category / resource flow",
                            ImGuiTableColumnFlags_WidthFixed,
                            230.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LinkRow225& row : link_rows) {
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
      detail::status_text225(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Route-quality table: authored sample-category definitions
  // (sample_category, sample stage, testing readiness share, congestion /
  // analyst need, temperature window) per sample_category
  // node; empty nodes are in the node rows.
  {
    std::size_t sample_category_rows = 0;
    for (const NodeRow225& row : node_rows)
      if (row.kind == "report_bank") ++sample_category_rows;
    if (sample_category_rows > 0 &&
        ImGui::BeginTable("##quality225_report_banks_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Facility",
                              ImGuiTableColumnFlags_WidthFixed,
                              192.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("SampleCategory",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / testing readiness share",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Sample-category / analyst need",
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
      for (const NodeRow225& row : node_rows) {
        if (row.kind != "report_bank") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.facility_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.sample_category.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.sample_stage_milli),
            static_cast<long long>(
                row.testing_readiness_share_milli_permille));
        ImGui::TableSetColumnIndex(4);
        ImGui::Text(
            "%lld milli units/day, %lld milli h/day",
            static_cast<long long>(
                row.scheduling_need_milli_units_day),
            static_cast<long long>(
                row.analyst_need_milli_units_day));
        ImGui::TableSetColumnIndex(5);
        ImGui::Text(
            "%lld..%lld milli C",
            static_cast<long long>(row.temp_min_milli_c),
            static_cast<long long>(row.temp_max_milli_c));
        ImGui::TableSetColumnIndex(6);
        ImGui::TextUnformatted(row.kind.c_str());
        ImGui::TableSetColumnIndex(7);
        detail::status_text225(row.status);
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
  probe->footer = describe225(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::quality225
