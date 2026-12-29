#pragma once

// Shuttleforge editor, 214th cut B group
// (2026-12-29): editor court / judicial
// upgrade (court facility network definitions, node table with
// authored case-class definitions, case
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
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section and the firerescue179 fire/rescue section and the hospital180 hospital section and the school181 school section and the police182 police section and the tourism183 tourism section, the retail185 retail section, the food186 food section and the hotel187 hotel section, the office188 office section and the residential189 residential section and the factory190 factory section and the powerplant191 powerplant section and the recycling192 recycling section and the park193 park section, the cemetery194 cemetery section, the worship195 worship section and the theatre196 theatre section and the library197 library section and the museum198 museum section, the zoo199 zoo section and the amusement200 amusement section and the cinema201 cinema section and the fitness202 fitness section and the beauty203 beauty section and the pet204 pet section and the autorepair205 auto-repair section and the fuelstation206 section and the parking207 section and the transit209 section, the taxi210 section, the courier211 section, the bank212 section and the civic213 section), not a new panel: court facilities
// carry what the ecology / agriculture
// / fisheries / mining / logistics / port
// sections author, so the court facility definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a court facility; no node table, no case-class
// definition, no case link and no
// resource balance exists in the editor):
//   - facility definitions: id / name / kind
//     (administrative_court, supreme_court, intellectual_property_court,
//     district_court, maritime_court, high_court,
//     family_court or mediation_center) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- catchment span in
//     milli km [100, 1000000], site area
//     in milli m2 [1, 400000000000],
//     operational power in milli kW [0, 300000],
//     daily hearing demand and authored daily hearing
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
//     facility_kind_range214: a district_court
//     authors catchment span at least 10000 milli km
//     (10 km) and operational power at least
//     30000 milli kW, an intellectual_property_court catchment span at
//     most 35000 milli km (35 km intellectual_property_court
//     courtroom) and at least ten percent availability
//     share, a mediation_center ambient at most
//     5 deg C (cold mediation-center window), an administrative_court catchment span at
//     least 110000 milli km (110 km)), else
//     FacilityKindConflict. Authored resource must
//     conserve exactly: resource inbound equals
//     resource outbound plus resource losses, else
//     ResourceImbalance; authored daily hearing
//     demand over the authored daily hearing
//     capacity is CapacityExceeded;
//   - a node table per facility: node id, name,
//     kind (court_hall / security_gate / filing_curb /
//     archive_hall / hearing_lane / self_service_kiosk /
//     courtroom_bank / case_bank), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], hearing_readiness_share
//     in milli permille [100, 1000000], scheduling
//     capacity in milli units/day [0, 1000000000],
//     signed net resource flow in milli units/day
//     [-1000000000, 1000000000] (positive =
//     self_service_kiosk supply or case_bank release,
//     negative = courtroom_bank draw or case_bank
//     filling), assigned judge and judge capacity
//     in milli units [0, 1000000000000], and an
//     authored case-class definition: case_class (empty /
//     standard_case / priority_case / civil_case / criminal_case / administrative_case
//     / accessible_case / reserve_case), hearing stage in
//     milli stages [0, 5000] (1000 installed, 2000
//     arranged, 3000 ready, 4000 in hearing, 5000
//     complete), scheduling need in milli
//     units/day [0, 20000], judge need in milli
//     hours/day [0, 24000] and a temperature
//     courtroom temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a case_bank or
//     courtroom_bank authors a non-empty case class (with stage at least 1000
//     and positive scheduling / judge need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. A case_class
//     node whose hearing_readiness_share is below twenty
//     milli permille per milli units/day of hearing
//     need is CongestionRisk; assigned judges above
//     900 permille of judge capacity
//     (priority_case case_class and family_court facilities
//     exempt) is JudgeSaturationRisk; an inverted temperature
//     courtroom, or facility ambient temperature
//     outside the case-class courtroom, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; an security_gate with degree
//     above one or a court_hall with degree below
//     two is TopologyConflict. Net resource flow must
//     agree with the node kind (an self_service_kiosk
//     never authors negative net resource flow, a
//     courtroom_bank never positive, court_hall /
//     security_gate / filing_curb / archive_hall /
//     hearing_lane author exactly zero, a
//     case_bank may fill or release), else
//     TopologyConflict; net resource flow beyond the
//     authored scheduling capacity is
//     CapacityExceeded. Only a case_bank may
//     author assigned judges or judge capacity,
//     assigned judges over judge capacity is
//     CapacityExceeded, and a case_bank flowing
//     with no judge capacity is
//     TopologyConflict;
//   - a case link table per facility:
//     link id, name, kind (case_route /
//     guidance_route / connector / hearing_trunk /
//     archive_route / access_route), channel_class
//     (on_demand_hearing / judge_shuttle / document_vehicle /
//     litigant_access / control_console / remote_monitoring), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], leg count in
//     milli legs [1000, 20000], crew capacity
//     in milli persons [1000, 200000], hearing radius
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
//     facility-kind contradictions (an guidance_route
//     outside a supreme_court / intellectual_property_court / maritime_court
//     / high_court facility, a control_console outside
//     a family_court / intellectual_property_court / maritime_court facility
//     or a non-control_console channel_class inside a family_court,
//     a district_court link hearing over 30000 or a
//     mediation_center link over 10000 milli km, a
//     family_court scheduling-loss share over 40000 milli
//     permille, a fractional leg count, a
//     self-loop, a hearing radius under the
//     catchment span, a hearing_trunk
//     touching no filing_curb node, a archive_route
//     touching no archive_hall or hearing_lane node)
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
//     self_service_kiosk / courtroom_bank / case_bank node
//     counts, total signed net resource flow, total
//     assigned judge and judge capacity, occupancy
//     fill in permille, mea hearing stage and
//     mean judge need over case-bank / courtroom-bank
//     authoring nodes, total case scheduling need, total link length,
//     mean hearing radius, total link resource flow
//     and scheduling capacity, resource balance residual,
//     demand ratio in permille (daily case
//     demand over authored daily hearing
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
//     authored-data arithmetic, not a courtroom / judge or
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
//     assigned judge),
//     congestion risk, judge_saturation and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed link;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize214).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; facility kind and
//     every facility parameter are authored
//     atomically, a node kind, case-class definition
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
// Honest limits: runtime hearing/case scheduling
// NOT_DONE (nothing here schedules a hearing,
// assigns a case, advances a hearing stage or
// touches a solver),
// hearing simulation NOT_DONE (no resource
// moves over time, no assigned judges fill or
// release, no hearing_readiness_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize214 is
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

namespace wf::editor::court214 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeHearingSchedulingDone = false;
inline constexpr bool kHearingSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredFacilityOnly = true;
inline constexpr std::size_t kAppPanelCount214 = 68;
inline constexpr std::size_t kI18nEntryCount214 = 114;
inline constexpr std::size_t kCjkMergeCount214 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxFacilitys214 = 256;
inline constexpr std::size_t kMaxNodesPerFacility214 = 1024;
inline constexpr std::size_t kMaxLinksPerFacility214 = 2048;
inline constexpr std::size_t kMaxIdLength214 = 64;
inline constexpr std::size_t kMaxNodeIdLength214 = 48;
inline constexpr std::size_t kMaxNameLength214 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinJurisdictionSpanMilliKm214 = 100;
inline constexpr std::int64_t kMaxJurisdictionSpanMilliKm214 =
    1000000;
inline constexpr std::int64_t kMaxSiteAreaMilliM2214 =
    400000000000LL;
inline constexpr std::int64_t kMaxOperatingPowerMilliKw214 = 300000;
inline constexpr std::int64_t kMaxDailyHearingMilliUnits214 =
    2000000000000LL;
inline constexpr std::int64_t kMaxCaseClassMilliUnitsDay214 =
    2000000000000LL;
inline constexpr std::int64_t kMaxAvailabilityShareMilliPermille214 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC214 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC214 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM214 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliUnitsDay214 =
    1000000000;
inline constexpr std::int64_t kMaxNetResourceFlowMilliUnitsDay214 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm214 = 10000000;
inline constexpr std::int64_t kMinLegCountMilli214 = 1000;
inline constexpr std::int64_t kMaxLegCountMilli214 = 20000;
inline constexpr std::int64_t kMinCrewCapacityMilliPersons214 = 1000;
inline constexpr std::int64_t kMaxCrewCapacityMilliPersons214 = 200000;
inline constexpr std::int64_t kMaxHearingRadiusMilliDm214 =
    1000000;
inline constexpr std::int64_t kMaxSchedulingLossShareMilliPermille214 = 200000;
inline constexpr std::int64_t kMaxLinkFlowMilliUnitsDay214 =
    1000000000;
inline constexpr std::int64_t kMaxSchedulingLossMilliUnitsDay214 = 1000000000;
inline constexpr std::int64_t
    kMaxOccupiedJudgeMilliUnits214 = 1000000000000LL;
inline constexpr std::int64_t kMaxDistrictCourtHearingRadiusMilliDm214 = 30000;
inline constexpr std::int64_t kMaxMediationCenterHearingRadiusMilliDm214 =
    10000;
inline constexpr std::int64_t kMaxFamilyCourtSchedulingLossShareMilliPermille214 =
    40000;
inline constexpr std::int64_t kMinHearingReadinessShareMilliPermille214 = 100;
inline constexpr std::int64_t kMaxHearingReadinessShareMilliPermille214 =
    1000000;
inline constexpr std::int64_t kMaxHearingStageMilli214 = 5000;
inline constexpr std::int64_t kMaxSchedulingNeedMilliUnitsDay214 = 20000;
inline constexpr std::int64_t kMaxJudgeNeedMilliUnitsDay214 = 24000;
// Low-grade threshold: hearing readiness share (milli
// permille) below this factor times the case_class
// scheduling need (milli units/day) is CongestionRisk.
inline constexpr std::int64_t kCongestionPerSchedulingNeed214 = 20;
inline constexpr std::int64_t
    kJudgeSaturationOccupancyPermille214 = 900;

enum class FacilityKind214 {
  AdministrativeCourt,
  SupremeCourt,
  IntellectualPropertyCourt,
  DistrictCourt,
  MaritimeCourt,
  HighCourt,
  FamilyCourt,
  MediationCenter,
};

inline const char* facility_kind_name214(FacilityKind214 facility_kind) {
  switch (facility_kind) {
    case FacilityKind214::AdministrativeCourt: return "administrative_court";
    case FacilityKind214::SupremeCourt: return "supreme_court";
    case FacilityKind214::IntellectualPropertyCourt: return "intellectual_property_court";
    case FacilityKind214::DistrictCourt: return "district_court";
    case FacilityKind214::MaritimeCourt: return "maritime_court";
    case FacilityKind214::HighCourt: return "high_court";
    case FacilityKind214::FamilyCourt: return "family_court";
    case FacilityKind214::MediationCenter: return "mediation_center";
  }
  return "administrative_court";
}

// Courtroom that defines a facility_kind. A facility
// authored outside its courtroom is a
// FacilityKindConflict; heal clamps every broken
// field back into the courtroom (disclosed).
struct FacilityKindRange214 {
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

inline FacilityKindRange214 facility_kind_range214(
    FacilityKind214 facility_kind) {
  switch (facility_kind) {
    case FacilityKind214::AdministrativeCourt:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case FacilityKind214::SupremeCourt:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case FacilityKind214::IntellectualPropertyCourt:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case FacilityKind214::DistrictCourt:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case FacilityKind214::MaritimeCourt:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case FacilityKind214::HighCourt:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case FacilityKind214::FamilyCourt:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case FacilityKind214::MediationCenter:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind214 {
  CourtHall,
  SecurityGate,
  FilingCurb,
  ArchiveHall,
  HearingLane,
  SelfServiceKiosk,
  CourtroomBank,
  CaseBank,
};

inline const char* node_kind_name214(NodeKind214 kind) {
  switch (kind) {
    case NodeKind214::CourtHall: return "court_hall";
    case NodeKind214::SecurityGate: return "security_gate";
    case NodeKind214::FilingCurb:
      return "filing_curb";
    case NodeKind214::ArchiveHall: return "archive_hall";
    case NodeKind214::HearingLane: return "hearing_lane";
    case NodeKind214::SelfServiceKiosk: return "self_service_kiosk";
    case NodeKind214::CourtroomBank: return "courtroom_bank";
    case NodeKind214::CaseBank: return "case_bank";
  }
  return "court_hall";
}

enum class LinkKind214 {
  CaseRoute,
  GuidanceRoute,
  Connector,
  HearingTrunk,
  ArchiveRoute,
  AccessRoute,
};

inline const char* link_kind_name214(LinkKind214 kind) {
  switch (kind) {
    case LinkKind214::CaseRoute: return "case_route";
    case LinkKind214::GuidanceRoute: return "guidance_route";
    case LinkKind214::Connector: return "connector";
    case LinkKind214::HearingTrunk:
      return "hearing_trunk";
    case LinkKind214::ArchiveRoute:
      return "archive_route";
    case LinkKind214::AccessRoute: return "access_route";
  }
  return "case_route";
}

enum class ChannelClass214 {
  OnDemandHearing,
  JudgeShuttle,
  DocumentVehicle,
  LitigantAccess,
  ControlConsole,
  RemoteMonitoring,
};

inline const char* channel_class_name214(ChannelClass214 channel_class) {
  switch (channel_class) {
    case ChannelClass214::OnDemandHearing: return "on_demand_hearing";
    case ChannelClass214::JudgeShuttle: return "judge_shuttle";
    case ChannelClass214::DocumentVehicle: return "document_vehicle";
    case ChannelClass214::LitigantAccess: return "litigant_access";
    case ChannelClass214::ControlConsole: return "control_console";
    case ChannelClass214::RemoteMonitoring: return "remote_monitoring";
  }
  return "on_demand_hearing";
}

enum class CaseClass214 {
  Empty,
  StandardCase,
  PriorityCase,
  CivilCase,
  CriminalCase,
  AdministrativeCase,
  AccessibleCase,
  ReserveCase,
};

inline const char* case_class_name214(CaseClass214 case_class) {
  switch (case_class) {
    case CaseClass214::Empty: return "empty";
    case CaseClass214::StandardCase: return "standard_case";
    case CaseClass214::PriorityCase: return "priority_case";
    case CaseClass214::CivilCase: return "civil_case";
    case CaseClass214::CriminalCase: return "criminal_case";
    case CaseClass214::AdministrativeCase: return "administrative_case";
    case CaseClass214::AccessibleCase: return "accessible_case";
    case CaseClass214::ReserveCase: return "reserve_case";
  }
  return "empty";
}

enum class DiagnosticKind214 {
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
  JudgeSaturationRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name214(
    DiagnosticKind214 kind) {
  switch (kind) {
    case DiagnosticKind214::DuplicateFacilityId:
      return "DuplicateFacilityId";
    case DiagnosticKind214::EmptyFacilityName:
      return "EmptyFacilityName";
    case DiagnosticKind214::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind214::FacilityKindConflict:
      return "FacilityKindConflict";
    case DiagnosticKind214::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind214::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind214::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind214::SchedulingLossConflict:
      return "SchedulingLossConflict";
    case DiagnosticKind214::ResourceImbalance:
      return "ResourceImbalance";
    case DiagnosticKind214::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind214::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind214::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind214::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind214::CongestionRisk:
      return "CongestionRisk";
    case DiagnosticKind214::JudgeSaturationRisk:
      return "JudgeSaturationRisk";
    case DiagnosticKind214::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err214(const char* name,
                          const std::string& detail) {
  return std::string("Court214") + name + ":" + detail;
}
inline bool valid_id214(const std::string& id,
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
inline bool blank214(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free214(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp214(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node214 {
  std::string id;
  std::string name;
  NodeKind214 kind = NodeKind214::CourtHall;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t hearing_readiness_share_milli_permille = 10000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  // Signed net resource flow: positive self_service_kiosk
  // response or case_bank release, negative case_class
  // uptake or case_bank filling, zero for
  // passive node kinds.
  std::int64_t net_resource_flow_milli_units_day = 0;
  // CaseBank only: assigned judge never above
  // case_bank capacity (CapacityExceeded).
  std::int64_t assigned_judges_milli_units = 0;
  std::int64_t judge_capacity_milli_units = 0;
  // Authored case-class definition. Only a case_bank
  // or courtroom_bank authors a non-empty case class;
  // every other node authors empty with zero stage
  // and needs.
  CaseClass214 case_class = CaseClass214::Empty;
  std::int64_t hearing_stage_milli = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t judge_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node214& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           hearing_readiness_share_milli_permille == o.hearing_readiness_share_milli_permille &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           net_resource_flow_milli_units_day == o.net_resource_flow_milli_units_day &&
           assigned_judges_milli_units ==
               o.assigned_judges_milli_units &&
           judge_capacity_milli_units ==
               o.judge_capacity_milli_units &&
           case_class == o.case_class &&
           hearing_stage_milli == o.hearing_stage_milli &&
           scheduling_need_milli_units_day ==
               o.scheduling_need_milli_units_day &&
           judge_need_milli_units_day ==
               o.judge_need_milli_units_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link214 {
  std::string id;
  std::string name;
  LinkKind214 kind = LinkKind214::CaseRoute;
  ChannelClass214 channel_class = ChannelClass214::OnDemandHearing;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t leg_count_milli = 2000;
  std::int64_t crew_capacity_milli_persons = 70000;
  std::int64_t hearing_radius_milli_km = 35000;
  std::int64_t scheduling_loss_share_milli_permille = 20000;
  std::int64_t scheduling_flow_milli_units_day = 1000000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  std::int64_t scheduling_loss_milli_units_day = 20000;
  bool operator==(const Link214& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           channel_class == o.channel_class && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           leg_count_milli == o.leg_count_milli &&
           crew_capacity_milli_persons == o.crew_capacity_milli_persons &&
           hearing_radius_milli_km == o.hearing_radius_milli_km &&
           scheduling_loss_share_milli_permille == o.scheduling_loss_share_milli_permille &&
           scheduling_flow_milli_units_day == o.scheduling_flow_milli_units_day &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           scheduling_loss_milli_units_day == o.scheduling_loss_milli_units_day;
  }
};

struct Facility214 {
  std::string id;
  std::string name;
  FacilityKind214 kind = FacilityKind214::SupremeCourt;
  std::int64_t catchment_span_milli_km = 10000;
  std::int64_t site_area_milli_m2 = 5000000;
  std::int64_t operational_power_milli_kw = 50000;
  std::int64_t daily_hearing_demand_milli_units = 60000000;
  // Authored daily capacity, milli units per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_hearing_capacity_milli_units = 120000000;
  std::int64_t resource_inbound_milli_units_day = 70000000;
  std::int64_t resource_outbound_milli_units_day = 60000000;
  std::int64_t resource_losses_milli_units_day = 10000000;
  std::int64_t availability_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node214> nodes;
  std::vector<Link214> links;
  const Node214* find_node(const std::string& node_id) const {
    for (const Node214& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link214* find_link(
      const std::string& link_id) const {
    for (const Link214& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Facility214& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           catchment_span_milli_km == o.catchment_span_milli_km &&
           site_area_milli_m2 == o.site_area_milli_m2 &&
           operational_power_milli_kw == o.operational_power_milli_kw &&
           daily_hearing_demand_milli_units ==
               o.daily_hearing_demand_milli_units &&
           daily_hearing_capacity_milli_units ==
               o.daily_hearing_capacity_milli_units &&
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

struct State214 {
  std::size_t capacity = 64;  // authored facility rows
  // Authored node / link bounds per facility.
  std::size_t max_nodes_per_facility = 128;
  std::size_t max_links_per_facility = 256;
  // Authored total-length bound per facility, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_facility = 100000000;
  std::vector<Facility214> facilities;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateFacilityId diagnostic, never used.
  const Facility214* find_facility(const std::string& id) const {
    for (const Facility214& facility : facilities)
      if (facility.id == id) return &facility;
    return nullptr;
  }
  bool operator==(const State214& o) const {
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

inline State214 make_default_state214() { return State214(); }

inline Node214 make_node214(
    const std::string& id, const std::string& name,
    NodeKind214 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t hearing_readiness_share_milli_permille,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t net_resource_flow_milli_units_day,
    std::int64_t assigned_judges_milli_units = 0,
    std::int64_t judge_capacity_milli_units = 0) {
  Node214 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.hearing_readiness_share_milli_permille = hearing_readiness_share_milli_permille;
  node.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  node.net_resource_flow_milli_units_day = net_resource_flow_milli_units_day;
  node.assigned_judges_milli_units = assigned_judges_milli_units;
  node.judge_capacity_milli_units = judge_capacity_milli_units;
  if (kind == NodeKind214::CaseBank ||
      kind == NodeKind214::CourtroomBank) {
    // Standard case-class definition for an courtroom-bank
    // or case-bank authoring node; set_node214
    // authors it atomically when a different case
    // class is wanted.
    node.case_class = CaseClass214::StandardCase;
    node.hearing_stage_milli = 3000;
    node.scheduling_need_milli_units_day = 5000;
    node.judge_need_milli_units_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link214 make_link214(
    const std::string& id, const std::string& name,
    LinkKind214 kind, ChannelClass214 channel_class,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t leg_count_milli, std::int64_t crew_capacity_milli_persons,
    std::int64_t hearing_radius_milli_km,
    std::int64_t scheduling_loss_share_milli_permille,
    std::int64_t scheduling_flow_milli_units_day,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t scheduling_loss_milli_units_day) {
  Link214 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.channel_class = channel_class;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.leg_count_milli = leg_count_milli;
  link.crew_capacity_milli_persons = crew_capacity_milli_persons;
  link.hearing_radius_milli_km = hearing_radius_milli_km;
  link.scheduling_loss_share_milli_permille = scheduling_loss_share_milli_permille;
  link.scheduling_flow_milli_units_day = scheduling_flow_milli_units_day;
  link.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  link.scheduling_loss_milli_units_day = scheduling_loss_milli_units_day;
  return link;
}

inline Facility214 make_facility214(
    const std::string& id, const std::string& name,
    FacilityKind214 kind, std::int64_t catchment_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t operational_power_milli_kw,
    std::int64_t daily_hearing_demand_milli_units,
    std::int64_t daily_hearing_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Facility214 facility;
  facility.id = id;
  facility.name = name;
  facility.kind = kind;
  facility.catchment_span_milli_km = catchment_span_milli_km;
  facility.site_area_milli_m2 = site_area_milli_m2;
  facility.operational_power_milli_kw = operational_power_milli_kw;
  facility.daily_hearing_demand_milli_units =
      daily_hearing_demand_milli_units;
  facility.daily_hearing_capacity_milli_units =
      daily_hearing_capacity_milli_units;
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
inline std::vector<const Node214*> distinct_nodes214(
    const Facility214& facility) {
  std::vector<const Node214*> out;
  std::set<std::string> seen;
  for (const Node214& node : facility.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link214*> distinct_links214(
    const Facility214& facility) {
  std::vector<const Link214*> out;
  std::set<std::string> seen;
  for (const Link214& link : facility.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree214(const Facility214& facility,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node214* node : distinct_nodes214(facility))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link214* link :
       distinct_links214(facility)) {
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
inline std::size_t component_count214(
    const Facility214& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node214* node : distinct_nodes214(facility))
    node_ids.insert(node->id);
  for (const Link214* link :
       distinct_links214(facility)) {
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

inline std::size_t node_kind_count214(const Facility214& facility,
                                      NodeKind214 kind) {
  std::size_t count = 0;
  for (const Node214* node : distinct_nodes214(facility))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count214(
    const Facility214& facility, LinkKind214 kind) {
  std::size_t count = 0;
  for (const Link214* link :
       distinct_links214(facility))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count214(
    const Facility214& facility) {
  std::set<int> seen;
  for (const Node214* node : distinct_nodes214(facility))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count214(
    const Facility214& facility) {
  std::set<int> seen;
  for (const Link214* link :
       distinct_links214(facility))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_channel_class_count214(
    const Facility214& facility) {
  std::set<int> seen;
  for (const Link214* link :
       distinct_links214(facility))
    seen.insert(static_cast<int>(link->channel_class));
  return seen.size();
}

inline std::int64_t total_length214(
    const Facility214& facility) {
  std::int64_t total = 0;
  for (const Link214* link :
       distinct_links214(facility))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_scheduling_flow214(
    const Facility214& facility) {
  std::int64_t total = 0;
  for (const Link214* link :
       distinct_links214(facility))
    total += link->scheduling_flow_milli_units_day;
  return total;
}

inline std::int64_t total_link_scheduling_capacity214(
    const Facility214& facility) {
  std::int64_t total = 0;
  for (const Link214* link :
       distinct_links214(facility))
    total += link->scheduling_capacity_milli_units_day;
  return total;
}

// Mean link hearing radius, milli km; zero with
// no links.
inline std::int64_t mean_hearing_radius214(
    const Facility214& facility) {
  const std::size_t count = distinct_links214(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link214* link :
       distinct_links214(facility))
    total += link->hearing_radius_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_leg_count214(
    const Facility214& facility) {
  const std::size_t count = distinct_links214(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link214* link :
       distinct_links214(facility))
    total += link->leg_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// CaseClass inbound minus resource outbound minus resource losses
// losses,
// milli units per day; zero is exact authored
// resource conservation.
inline std::int64_t resource_residual214(
    const Facility214& facility) {
  return facility.resource_inbound_milli_units_day -
         facility.resource_outbound_milli_units_day -
         facility.resource_losses_milli_units_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille214(
    const Facility214& facility) {
  if (facility.daily_hearing_capacity_milli_units <= 0) return 0;
  return facility.daily_hearing_demand_milli_units * 1000 /
         facility.daily_hearing_capacity_milli_units;
}

// Authored scheduling_loss at the authored court_hall and scheduling_loss
// share, milli units/day: scheduling_flow_milli_units_day *
// scheduling_loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored scheduling_loss is returned so no
// scheduling_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_scheduling_loss214(const Link214& link) {
  if (link.scheduling_flow_milli_units_day < 0 ||
      link.scheduling_flow_milli_units_day > kMaxLinkFlowMilliUnitsDay214 ||
      link.scheduling_loss_share_milli_permille < 0 ||
      link.scheduling_loss_share_milli_permille >
          kMaxSchedulingLossShareMilliPermille214)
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
inline std::int64_t connectivity_permille214(
    const Facility214& facility) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links214(facility).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count214(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count214(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_channel_class_count214(facility)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count214(facility);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille214(
    const Facility214& facility) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille214(facility) / 2);
  const std::int64_t score =
      connectivity_permille214(facility) - penalty;
  return score < 0 ? 0 : score;
}

// Mea hearing stage over distinct courtroom-bank /
// case-bank authoring nodes, milli stages; zero
// with no authoring node.
inline std::int64_t mean_hearing_stage214(
    const Facility214& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node214* node : distinct_nodes214(facility))
    if (node->kind == NodeKind214::CaseBank ||
        node->kind == NodeKind214::CourtroomBank) {
      total += node->hearing_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock scheduling need over distinct
// case-bank / case-bank authoring nodes, milli
// units/day.
inline std::int64_t total_scheduling_need214(
    const Facility214& facility) {
  std::int64_t total = 0;
  for (const Node214* node : distinct_nodes214(facility))
    if (node->kind == NodeKind214::CaseBank ||
        node->kind == NodeKind214::CourtroomBank)
      total += node->scheduling_need_milli_units_day;
  return total;
}

// Mean judge need over distinct courtroom-bank /
// case-bank authoring nodes, milli units/day;
// zero with no authoring node.
inline std::int64_t mean_judge_need214(
    const Facility214& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node214* node : distinct_nodes214(facility))
    if (node->kind == NodeKind214::CaseBank ||
        node->kind == NodeKind214::CourtroomBank) {
      total += node->judge_need_milli_units_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state214(const State214& state) {
  if (!state.authored_only)
    return detail::err214("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxFacilitys214)
    return detail::err214(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_facility < 1 ||
      state.max_nodes_per_facility > kMaxNodesPerFacility214)
    return detail::err214(
        "MaxNodesInvalid",
        "max_nodes_per_facility=" +
            std::to_string(state.max_nodes_per_facility));
  if (state.max_links_per_facility < 1 ||
      state.max_links_per_facility >
          kMaxLinksPerFacility214)
    return detail::err214(
        "MaxLinksInvalid",
        "max_links_per_facility=" +
            std::to_string(state.max_links_per_facility));
  if (state.max_total_length_per_facility < 1 ||
      state.max_total_length_per_facility > 4000000000000LL)
    return detail::err214(
        "MaxTotalLengthInvalid",
        "max_total_length_per_facility=" +
            std::to_string(state.max_total_length_per_facility));
  if (state.facilities.size() > kMaxFacilitys214)
    return detail::err214(
        "FacilityCountOverCap",
        "count=" + std::to_string(state.facilities.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Facility214& facility : state.facilities) {
    if (!detail::valid_id214(facility.id, kMaxIdLength214))
      return detail::err214("FacilityIdInvalid",
                            "id=" + facility.id);
    if (facility.name.size() > kMaxNameLength214 ||
        !detail::control_free214(facility.name))
      return detail::err214("FacilityNameInvalid",
                            "id=" + facility.id);
    if (!wide(facility.catchment_span_milli_km) ||
        !wide(facility.site_area_milli_m2) ||
        !wide(facility.operational_power_milli_kw) ||
        !wide(facility.daily_hearing_demand_milli_units) ||
        !wide(facility.daily_hearing_capacity_milli_units) ||
        !wide(facility.resource_inbound_milli_units_day) ||
        !wide(facility.resource_outbound_milli_units_day) ||
        !wide(facility.resource_losses_milli_units_day) ||
        !wide(facility.availability_share_milli_permille) ||
        !wide(facility.temperature_milli_c))
      return detail::err214("FacilityParameterInvalid",
                            "id=" + facility.id);
    if (facility.nodes.size() > kMaxNodesPerFacility214)
      return detail::err214(
          "NodeCountOverCap",
          "id=" + facility.id +
              ":count=" + std::to_string(facility.nodes.size()));
    for (const Node214& node : facility.nodes) {
      if (!detail::valid_id214(node.id, kMaxNodeIdLength214))
        return detail::err214(
            "NodeIdInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength214 ||
          !detail::control_free214(node.name))
        return detail::err214(
            "NodeNameInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.hearing_readiness_share_milli_permille) ||
          !wide(node.scheduling_capacity_milli_units_day) ||
          !wide(node.net_resource_flow_milli_units_day) ||
          !wide(node.assigned_judges_milli_units) ||
          !wide(node.judge_capacity_milli_units) ||
          !wide(node.hearing_stage_milli) ||
          !wide(node.scheduling_need_milli_units_day) ||
          !wide(node.judge_need_milli_units_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err214(
            "NodeParameterInvalid",
            "facility=" + facility.id + ":node=" + node.id);
    }
    if (facility.links.size() > kMaxLinksPerFacility214)
      return detail::err214(
          "LinkCountOverCap",
          "id=" + facility.id + ":count=" +
              std::to_string(facility.links.size()));
    for (const Link214& link : facility.links) {
      if (!detail::valid_id214(link.id, kMaxNodeIdLength214))
        return detail::err214(
            "LinkIdInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength214 ||
          !detail::control_free214(link.name))
        return detail::err214(
            "LinkNameInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (!detail::valid_id214(link.from_node,
                               kMaxNodeIdLength214) ||
          !detail::valid_id214(link.to_node,
                               kMaxNodeIdLength214))
        return detail::err214(
            "LinkNodeInvalid",
            "facility=" + facility.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.leg_count_milli) ||
          !wide(link.crew_capacity_milli_persons) ||
          !wide(link.hearing_radius_milli_km) ||
          !wide(link.scheduling_loss_share_milli_permille) ||
          !wide(link.scheduling_flow_milli_units_day) ||
          !wide(link.scheduling_capacity_milli_units_day) ||
          !wide(link.scheduling_loss_milli_units_day))
        return detail::err214(
            "LinkParameterInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic214 {
  DiagnosticKind214 kind =
      DiagnosticKind214::ParameterOutOfRange;
  std::string entity;     // facility / node / link / facilities
  std::string subject;    // facility id (or facilities)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // facility row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic214 make_diagnostic214(
    DiagnosticKind214 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic214 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err214(diagnostic_kind_name214(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain214 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain214> facility_domains214(
    const Facility214& facility) {
  std::vector<ParamDomain214> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain214 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("catchment_span_milli_km", facility.catchment_span_milli_km,
      kMinJurisdictionSpanMilliKm214, kMaxJurisdictionSpanMilliKm214);
  add("site_area_milli_m2", facility.site_area_milli_m2,
      1, kMaxSiteAreaMilliM2214);
  add("operational_power_milli_kw", facility.operational_power_milli_kw,
      0, kMaxOperatingPowerMilliKw214);
  add("daily_hearing_demand_milli_units",
      facility.daily_hearing_demand_milli_units, 0,
      kMaxDailyHearingMilliUnits214);
  add("daily_hearing_capacity_milli_units",
      facility.daily_hearing_capacity_milli_units, 0,
      kMaxDailyHearingMilliUnits214);
  add("resource_inbound_milli_units_day",
      facility.resource_inbound_milli_units_day, 0,
      kMaxCaseClassMilliUnitsDay214);
  add("resource_outbound_milli_units_day",
      facility.resource_outbound_milli_units_day, 0, kMaxCaseClassMilliUnitsDay214);
  add("resource_losses_milli_units_day",
      facility.resource_losses_milli_units_day, 0,
      kMaxCaseClassMilliUnitsDay214);
  add("availability_share_milli_permille",
      facility.availability_share_milli_permille, 0,
      kMaxAvailabilityShareMilliPermille214);
  add("temperature_milli_c", facility.temperature_milli_c,
      kMinTemperatureMilliC214, kMaxTemperatureMilliC214);
  return domains;
}
inline std::vector<ParamDomain214> node_domains214(
    const Node214& node) {
  std::vector<ParamDomain214> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain214 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM214,
      kMaxCoordinateMilliM214);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM214,
      kMaxCoordinateMilliM214);
  add("hearing_readiness_share_milli_permille",
      node.hearing_readiness_share_milli_permille,
      kMinHearingReadinessShareMilliPermille214,
      kMaxHearingReadinessShareMilliPermille214);
  add("scheduling_capacity_milli_units_day", node.scheduling_capacity_milli_units_day,
      0, kMaxNodeLineCapacityMilliUnitsDay214);
  add("net_resource_flow_milli_units_day", node.net_resource_flow_milli_units_day,
      -kMaxNetResourceFlowMilliUnitsDay214, kMaxNetResourceFlowMilliUnitsDay214);
  add("assigned_judges_milli_units", node.assigned_judges_milli_units,
      0, kMaxOccupiedJudgeMilliUnits214);
  add("judge_capacity_milli_units",
      node.judge_capacity_milli_units, 0,
      kMaxOccupiedJudgeMilliUnits214);
  add("hearing_stage_milli", node.hearing_stage_milli, 0,
      kMaxHearingStageMilli214);
  add("scheduling_need_milli_units_day",
      node.scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay214);
  add("judge_need_milli_units_day",
      node.judge_need_milli_units_day, 0,
      kMaxJudgeNeedMilliUnitsDay214);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC214, kMaxTemperatureMilliC214);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC214, kMaxTemperatureMilliC214);
  return domains;
}
inline std::vector<ParamDomain214> link_domains214(
    const Link214& link) {
  std::vector<ParamDomain214> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain214 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm214);
  add("leg_count_milli", link.leg_count_milli,
      kMinLegCountMilli214, kMaxLegCountMilli214);
  add("crew_capacity_milli_persons", link.crew_capacity_milli_persons, kMinCrewCapacityMilliPersons214,
      kMaxCrewCapacityMilliPersons214);
  add("hearing_radius_milli_km", link.hearing_radius_milli_km, 0,
      kMaxHearingRadiusMilliDm214);
  add("scheduling_loss_share_milli_permille",
      link.scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille214);
  add("scheduling_flow_milli_units_day", link.scheduling_flow_milli_units_day, 0,
      kMaxLinkFlowMilliUnitsDay214);
  add("scheduling_capacity_milli_units_day",
      link.scheduling_capacity_milli_units_day, 0,
      kMaxLinkFlowMilliUnitsDay214);
  add("scheduling_loss_milli_units_day", link.scheduling_loss_milli_units_day, 0,
      kMaxSchedulingLossMilliUnitsDay214);
  return domains;
}
// First facility_kind rule the facility breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string facility_kind_conflict214(
    const Facility214& facility, std::string* field) {
  const FacilityKindRange214 range =
      facility_kind_range214(facility.kind);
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
inline std::string link_conflict214(
    const Facility214& facility, const Link214& link,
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
  if (link.kind == LinkKind214::GuidanceRoute &&
      facility.kind != FacilityKind214::SupremeCourt &&
      facility.kind != FacilityKind214::IntellectualPropertyCourt &&
      facility.kind != FacilityKind214::MaritimeCourt &&
      facility.kind != FacilityKind214::HighCourt)
    return conflict(
        "kind",
        std::string("kind=guidance_route:facility_kind=") +
            facility_kind_name214(facility.kind) +
            ":expected=supreme_court_or_intellectual_property_court_or_"
            "maritime_court_or_high_court");
  if (link.channel_class == ChannelClass214::ControlConsole &&
      facility.kind != FacilityKind214::FamilyCourt &&
      facility.kind != FacilityKind214::IntellectualPropertyCourt &&
      facility.kind != FacilityKind214::MaritimeCourt)
    return conflict(
        "channel_class",
        std::string("channel_class=control_console:facility_kind=") +
            facility_kind_name214(facility.kind) +
            ":expected=family_court_or_intellectual_property_court_or_"
            "maritime_court");
  if (facility.kind == FacilityKind214::FamilyCourt &&
      link.channel_class != ChannelClass214::ControlConsole)
    return conflict(
        "channel_class",
        std::string("channel_class=") +
            channel_class_name214(link.channel_class) +
            ":facility_kind=family_court:expected=control_console");
  if (facility.kind == FacilityKind214::DistrictCourt &&
      link.hearing_radius_milli_km >
          kMaxDistrictCourtHearingRadiusMilliDm214)
    return conflict(
        "hearing_radius_milli_km",
        "facility_kind=district_court:hearing_radius_milli_km=" +
            std::to_string(link.hearing_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxDistrictCourtHearingRadiusMilliDm214));
  if (facility.kind == FacilityKind214::MediationCenter &&
      link.hearing_radius_milli_km >
          kMaxMediationCenterHearingRadiusMilliDm214)
    return conflict(
        "hearing_radius_milli_km",
        "facility_kind=mediation_center:hearing_radius_milli_km=" +
            std::to_string(link.hearing_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxMediationCenterHearingRadiusMilliDm214));
  if (facility.kind == FacilityKind214::FamilyCourt &&
      link.scheduling_loss_share_milli_permille >
          kMaxFamilyCourtSchedulingLossShareMilliPermille214)
    return conflict(
        "scheduling_loss_share_milli_permille",
        "facility_kind=family_court:scheduling_loss_share_milli_permille=" +
            std::to_string(link.scheduling_loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxFamilyCourtSchedulingLossShareMilliPermille214));
  if (link.hearing_radius_milli_km >= 0 &&
      link.hearing_radius_milli_km <
          facility.catchment_span_milli_km &&
      facility.catchment_span_milli_km >=
          kMinJurisdictionSpanMilliKm214 &&
      facility.catchment_span_milli_km <=
          kMaxJurisdictionSpanMilliKm214)
    return conflict(
        "hearing_radius_milli_km",
        "hearing_radius_milli_km=" +
            std::to_string(link.hearing_radius_milli_km) +
            ":catchment_span_milli_km=" +
            std::to_string(facility.catchment_span_milli_km) +
            ":expected=rating_at_least_nominal");
  if (link.leg_count_milli % 1000 != 0)
    return conflict(
        "leg_count_milli",
        "leg_count_milli=" +
            std::to_string(link.leg_count_milli) +
            ":expected=whole_segments");
  const Node214* from = facility.find_node(link.from_node);
  const Node214* to = facility.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind214::HearingTrunk &&
        from->kind != NodeKind214::FilingCurb &&
        to->kind != NodeKind214::FilingCurb)
      return conflict(
          "kind",
          "kind=hearing_trunk:from_kind=" +
              std::string(node_kind_name214(from->kind)) +
              ":to_kind=" + node_kind_name214(to->kind) +
              ":expected=filing_curb_node_at_an_end");
    if (link.kind == LinkKind214::ArchiveRoute &&
        from->kind != NodeKind214::ArchiveHall &&
        from->kind != NodeKind214::HearingLane &&
        to->kind != NodeKind214::ArchiveHall &&
        to->kind != NodeKind214::HearingLane)
      return conflict(
          "kind",
          "kind=archive_route:from_kind=" +
              std::string(node_kind_name214(from->kind)) +
              ":to_kind=" + node_kind_name214(to->kind) +
              ":expected=archive_hall_or_hearing_lane_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored scheduling_loss disagrees with scheduling flow times
// scheduling-loss share; empty when it agrees within ten
// percent plus 1000 milli units/day.
inline std::string scheduling_loss_conflict214(
    const Link214& link, std::string* field) {
  const std::int64_t expected =
      expected_scheduling_loss214(link);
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
inline std::string link_signature214(
    const Link214& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name214(link.kind) + "|" +
         channel_class_name214(link.channel_class) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.leg_count_milli) + "|" +
         std::to_string(link.crew_capacity_milli_persons) + "|" +
         std::to_string(link.hearing_radius_milli_km) + "|" +
         std::to_string(link.scheduling_loss_share_milli_permille) + "|" +
         std::to_string(link.scheduling_flow_milli_units_day) + "|" +
         std::to_string(link.scheduling_capacity_milli_units_day) + "|" +
         std::to_string(link.scheduling_loss_milli_units_day);
}
}  // namespace detail

inline std::vector<Diagnostic214> diagnostics214(
    const State214& state) {
  std::vector<Diagnostic214> out;
  if (state.facilities.size() > state.capacity) {
    out.push_back(detail::make_diagnostic214(
        DiagnosticKind214::CapacityExceeded, "facilities",
        "facilities", "capacity", state.facilities.size(), 0,
        "facilities=" + std::to_string(state.facilities.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility214& facility = state.facilities[i];
    if (!seen_facilities.insert(facility.id).second) {
      out.push_back(detail::make_diagnostic214(
          DiagnosticKind214::DuplicateFacilityId, "facility",
          facility.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank214(facility.name)) {
      out.push_back(detail::make_diagnostic214(
          DiagnosticKind214::EmptyFacilityName, "facility",
          facility.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain214& domain :
         detail::facility_domains214(facility)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic214(
          DiagnosticKind214::ParameterOutOfRange, "facility",
          facility.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::facility_kind_conflict214(facility, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic214(
          DiagnosticKind214::FacilityKindConflict, "facility",
          facility.id, conflict_field, i, 0,
          std::string("facility_kind=") +
              facility_kind_name214(facility.kind) + ":" +
              conflict));
    }
    if (resource_residual214(facility) != 0) {
      out.push_back(detail::make_diagnostic214(
          DiagnosticKind214::ResourceImbalance, "facility",
          facility.id, "resource_inbound_milli_units_day", i, 0,
          "resource_inbound_milli_units_day=" +
              std::to_string(facility.resource_inbound_milli_units_day) +
              ":resource_outbound_milli_units_day=" +
              std::to_string(facility.resource_outbound_milli_units_day) +
              ":resource_losses_milli_units_day=" +
              std::to_string(
                  facility.resource_losses_milli_units_day) +
              ":residual=" +
              std::to_string(resource_residual214(facility)) +
              ":expected=resource_inbound_equals_outbound_plus_losses"));
    }
    if (facility.daily_hearing_demand_milli_units >
        facility.daily_hearing_capacity_milli_units) {
      out.push_back(detail::make_diagnostic214(
          DiagnosticKind214::CapacityExceeded, "facility",
          facility.id, "daily_hearing_capacity_milli_units", i, 0,
          "daily_hearing_demand_milli_units=" +
              std::to_string(
                  facility.daily_hearing_demand_milli_units) +
              ":daily_hearing_capacity_milli_units=" +
              std::to_string(
                  facility.daily_hearing_capacity_milli_units)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node214& node : facility.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node214& node = facility.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::DuplicateNodeId, "node",
            facility.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain214& domain :
           detail::node_domains214(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::ParameterOutOfRange, "node",
            facility.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree214(facility, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::IsolatedNode, "node", facility.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name214(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind214::SecurityGate &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=security_gate:degree=" +
                std::to_string(degree) +
                ":expected=security_gate_degree_one"));
      } else if (node.kind == NodeKind214::CourtHall &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=court_hall:degree=" +
                std::to_string(degree) +
                ":expected=scheduling_degree_at_least_two"));
      }
      // Net resource flow sign must agree with the node kind:
      // self_service_kiosk >= 0, courtroom_bank <= 0, passive
      // exactly 0, case_bank either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind214::SelfServiceKiosk &&
          node.kind != NodeKind214::CourtroomBank &&
          node.kind != NodeKind214::CaseBank;
      if ((node.kind == NodeKind214::SelfServiceKiosk &&
           node.net_resource_flow_milli_units_day < 0) ||
          (node.kind == NodeKind214::CourtroomBank &&
           node.net_resource_flow_milli_units_day > 0) ||
          (passive && node.net_resource_flow_milli_units_day != 0)) {
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::TopologyConflict, "node",
            facility.id, node.id + ":net_resource_flow_milli_units_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name214(node.kind) +
                ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":expected=net_flow_sign_matches_kind"));
      }
      if (node.net_resource_flow_milli_units_day >
              node.scheduling_capacity_milli_units_day ||
          node.net_resource_flow_milli_units_day <
              -node.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::CapacityExceeded, "node",
            facility.id, node.id + ":scheduling_capacity_milli_units_day",
            i, s,
            "node=" + node.id + ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":scheduling_capacity_milli_units_day=" +
                std::to_string(node.scheduling_capacity_milli_units_day)));
      }
      if (node.kind != NodeKind214::CaseBank &&
          (node.assigned_judges_milli_units != 0 ||
           node.judge_capacity_milli_units != 0)) {
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::TopologyConflict, "node",
            facility.id, node.id + ":assigned_judges_milli_units",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name214(node.kind) +
                ":assigned_judges_milli_units=" +
                std::to_string(node.assigned_judges_milli_units) +
                ":judge_capacity_milli_units=" +
                std::to_string(
                    node.judge_capacity_milli_units) +
                ":expected=case_bank_node_only"));
      }
      if (node.kind == NodeKind214::CaseBank &&
          node.net_resource_flow_milli_units_day != 0 &&
          node.judge_capacity_milli_units == 0) {
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::TopologyConflict, "node",
            facility.id, node.id + ":judge_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":kind=case_bank:net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":judge_capacity_milli_units=0"
                ":expected=judge_capacity_for_net_flow"));
      }
      if (node.assigned_judges_milli_units >
          node.judge_capacity_milli_units) {
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::CapacityExceeded, "node",
            facility.id, node.id + ":judge_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":assigned_judges_milli_units=" +
                std::to_string(node.assigned_judges_milli_units) +
                ":judge_capacity_milli_units=" +
                std::to_string(
                    node.judge_capacity_milli_units)));
      }
      // CaseClass definition agreement, congestion,
      // judge_saturation and temperature window. Only
      // case_bank / courtroom_bank author a case class.
      const bool authoring =
          node.kind == NodeKind214::CaseBank ||
          node.kind == NodeKind214::CourtroomBank;
      if ((authoring && node.case_class == CaseClass214::Empty) ||
          (!authoring && node.case_class != CaseClass214::Empty) ||
          (authoring &&
           (node.hearing_stage_milli < 1000 ||
            node.scheduling_need_milli_units_day <= 0 ||
            node.judge_need_milli_units_day <= 0)) ||
          (!authoring &&
           (node.hearing_stage_milli != 0 ||
            node.scheduling_need_milli_units_day != 0 ||
            node.judge_need_milli_units_day != 0))) {
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::TopologyConflict, "node",
            facility.id, node.id + ":case_class", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name214(node.kind) +
                ":case_class=" + case_class_name214(node.case_class) +
                ":hearing_stage_milli=" +
                std::to_string(node.hearing_stage_milli) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":judge_need_milli_units_day=" +
                std::to_string(
                    node.judge_need_milli_units_day) +
                ":expected=case_class_definition_matches_kind"));
      }
      if (authoring && node.case_class != CaseClass214::Empty &&
          node.scheduling_need_milli_units_day > 0 &&
          node.hearing_readiness_share_milli_permille <
              node.scheduling_need_milli_units_day *
                  kCongestionPerSchedulingNeed214) {
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::CongestionRisk, "node", facility.id,
            node.id + ":hearing_readiness_share_milli_permille", i, s,
            "node=" + node.id +
                ":case_class=" + case_class_name214(node.case_class) +
                ":hearing_readiness_share_milli_permille=" +
                std::to_string(
                    node.hearing_readiness_share_milli_permille) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":expected=hearing_readiness_share_at_least_twenty_per_"
                "scheduling_need"));
      }
      // JudgeSaturation: assigned judges above 900 permille
      // of judge capacity; priority_case case_class and
      // family_court facilities are exempt.
      if (node.kind == NodeKind214::CaseBank &&
          node.case_class != CaseClass214::Empty &&
          node.case_class != CaseClass214::PriorityCase &&
          facility.kind != FacilityKind214::FamilyCourt &&
          node.judge_capacity_milli_units > 0 &&
          node.assigned_judges_milli_units * 1000 >
              kJudgeSaturationOccupancyPermille214 *
                  node.judge_capacity_milli_units) {
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::JudgeSaturationRisk, "node", facility.id,
            node.id + ":assigned_judges_milli_units", i, s,
            "node=" + node.id +
                ":case_class=" + case_class_name214(node.case_class) +
                ":assigned_judges_milli_units=" +
                std::to_string(node.assigned_judges_milli_units) +
                ":judge_capacity_milli_units=" +
                std::to_string(
                    node.judge_capacity_milli_units) +
                ":expected=stored_at_most_900_permille_of_"
                "judge_capacity_or_priority_case_or_"
                "family_court_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (authoring && node.case_class != CaseClass214::Empty &&
           (facility.temperature_milli_c <
                node.temp_min_milli_c ||
            facility.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::TemperatureConflict, "node",
            facility.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":case_class=" + case_class_name214(node.case_class) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":facility_temperature_milli_c=" +
                std::to_string(facility.temperature_milli_c) +
                ":expected=ambient_inside_case_class_courtroom"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link214& link = facility.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::DuplicateLink, "link",
            facility.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature214(link))
               .second) {
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::DuplicateLink, "link",
            facility.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain214& domain :
           detail::link_domains214(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::ParameterOutOfRange, "link",
            facility.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict214(facility, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::TopologyConflict, "link",
            facility.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::scheduling_loss_conflict214(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::SchedulingLossConflict, "link",
            facility.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.scheduling_flow_milli_units_day >
          link.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::CapacityExceeded, "link",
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
        out.push_back(detail::make_diagnostic214(
            DiagnosticKind214::DanglingNode, "link",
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
    const std::size_t components = component_count214(facility);
    if (components > 1) {
      out.push_back(detail::make_diagnostic214(
          DiagnosticKind214::DisconnectedComponent, "facility",
          facility.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (facility.nodes.size() > state.max_nodes_per_facility) {
      out.push_back(detail::make_diagnostic214(
          DiagnosticKind214::CapacityExceeded, "facility",
          facility.id, "nodes", i, facility.nodes.size(),
          "nodes=" + std::to_string(facility.nodes.size()) +
              ":max_nodes_per_facility=" +
              std::to_string(state.max_nodes_per_facility)));
    }
    if (facility.links.size() >
        state.max_links_per_facility) {
      out.push_back(detail::make_diagnostic214(
          DiagnosticKind214::CapacityExceeded, "facility",
          facility.id, "links", i, facility.links.size(),
          "links=" +
              std::to_string(facility.links.size()) +
              ":max_links_per_facility=" +
              std::to_string(state.max_links_per_facility)));
    }
    const std::int64_t total = total_length214(facility);
    if (total > state.max_total_length_per_facility) {
      out.push_back(detail::make_diagnostic214(
          DiagnosticKind214::CapacityExceeded, "facility",
          facility.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_facility=" +
              std::to_string(state.max_total_length_per_facility)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count214(const State214& state) {
  return diagnostics214(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, facility_kind conflict, court_hall imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason214(
    const State214& state, const std::string& facility_id) {
  std::size_t rows = 0;
  for (const Facility214& row : state.facilities)
    if (row.id == facility_id) ++rows;
  if (rows > 1) return "DuplicateFacilityId";
  for (const Diagnostic214& diagnostic :
       diagnostics214(state)) {
    if (diagnostic.subject != facility_id) continue;
    if (diagnostic.kind == DiagnosticKind214::EmptyFacilityName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind214::DuplicateFacilityId)
      continue;
    return diagnostic_kind_name214(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct FacilityEvaluation214 {
  std::string facility_id;
  bool known = false;
  bool withheld = true;
  FacilityKind214 kind = FacilityKind214::SupremeCourt;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t scheduling_count = 0;
  std::size_t self_service_kiosk_count = 0;
  std::size_t courtroom_bank_count = 0;
  std::size_t case_bank_count = 0;
  std::int64_t total_net_resource_flow_milli_units_day = 0;
  std::int64_t total_assigned_judges_milli_units = 0;
  std::int64_t total_judge_capacity_milli_units = 0;
  std::int64_t case_fill_permille = 0;
  std::int64_t mean_hearing_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::int64_t mean_judge_need_milli_units_day = 0;
  std::size_t distinct_node_kind_count = 0;
  std::size_t distinct_link_kind_count = 0;
  std::size_t distinct_channel_class_count = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_link_scheduling_flow_milli_units_day = 0;
  std::int64_t total_link_scheduling_capacity_milli_units_day = 0;
  std::int64_t mean_hearing_radius_milli_km = 0;
  std::int64_t mean_leg_count_milli = 0;
  std::int64_t resource_residual_milli_units_day = 0;
  std::int64_t demand_ratio_permille = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t health_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline FacilityEvaluation214 evaluate_facility214(
    const State214& state, const std::string& facility_id) {
  FacilityEvaluation214 evaluation;
  evaluation.facility_id = facility_id;
  const Facility214* facility = state.find_facility(facility_id);
  if (facility == nullptr) {
    evaluation.status = detail::err214(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=UnknownFacility");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = facility->kind;
  evaluation.node_count = distinct_nodes214(*facility).size();
  evaluation.link_count =
      distinct_links214(*facility).size();
  evaluation.component_count = component_count214(*facility);
  evaluation.scheduling_count =
      node_kind_count214(*facility, NodeKind214::CourtHall);
  evaluation.self_service_kiosk_count =
      node_kind_count214(*facility, NodeKind214::SelfServiceKiosk);
  evaluation.courtroom_bank_count =
      node_kind_count214(*facility, NodeKind214::CourtroomBank);
  evaluation.case_bank_count =
      node_kind_count214(*facility, NodeKind214::CaseBank);
  for (const Node214* node : distinct_nodes214(*facility)) {
    evaluation.total_net_resource_flow_milli_units_day +=
        node->net_resource_flow_milli_units_day;
    evaluation.total_assigned_judges_milli_units +=
        node->assigned_judges_milli_units;
    evaluation.total_judge_capacity_milli_units +=
        node->judge_capacity_milli_units;
  }
  if (evaluation.total_judge_capacity_milli_units > 0)
    evaluation.case_fill_permille =
        evaluation.total_assigned_judges_milli_units * 1000 /
        evaluation.total_judge_capacity_milli_units;
  evaluation.mean_hearing_stage_milli =
      mean_hearing_stage214(*facility);
  evaluation.total_scheduling_need_milli_units_day =
      total_scheduling_need214(*facility);
  evaluation.mean_judge_need_milli_units_day =
      mean_judge_need214(*facility);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count214(*facility);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count214(*facility);
  evaluation.distinct_channel_class_count =
      distinct_channel_class_count214(*facility);
  evaluation.total_length_milli_km = total_length214(*facility);
  evaluation.total_link_scheduling_flow_milli_units_day =
      total_link_scheduling_flow214(*facility);
  evaluation.total_link_scheduling_capacity_milli_units_day =
      total_link_scheduling_capacity214(*facility);
  evaluation.mean_hearing_radius_milli_km =
      mean_hearing_radius214(*facility);
  evaluation.mean_leg_count_milli =
      mean_leg_count214(*facility);
  evaluation.resource_residual_milli_units_day =
      resource_residual214(*facility);
  evaluation.demand_ratio_permille =
      demand_ratio_permille214(*facility);
  evaluation.connectivity_permille =
      connectivity_permille214(*facility);
  evaluation.health_permille = health_permille214(*facility);
  const std::string reason =
      detail::withheld_reason214(state, facility_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err214(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct FacilityRow214 {
  std::string facility_id;
  std::string name;
  std::string kind;
  std::int64_t site_area_milli_m2 = 0;
  std::int64_t operational_power_milli_kw = 0;
  std::int64_t daily_hearing_demand_milli_units = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t courtroom_bank_count = 0;
  std::int64_t mean_hearing_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<FacilityRow214> facility_rows214(
    const State214& state) {
  const std::vector<Diagnostic214> diagnostics =
      diagnostics214(state);
  std::vector<FacilityRow214> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility214& facility = state.facilities[i];
    FacilityRow214 row;
    row.facility_id = facility.id;
    row.name = facility.name;
    row.kind = facility_kind_name214(facility.kind);
    row.site_area_milli_m2 = facility.site_area_milli_m2;
    row.operational_power_milli_kw = facility.operational_power_milli_kw;
    row.daily_hearing_demand_milli_units =
        facility.daily_hearing_demand_milli_units;
    row.node_count = distinct_nodes214(facility).size();
    row.link_count = distinct_links214(facility).size();
    row.courtroom_bank_count =
        node_kind_count214(facility, NodeKind214::CourtroomBank);
    row.mean_hearing_stage_milli =
        mean_hearing_stage214(facility);
    row.connectivity_permille =
        connectivity_permille214(facility);
    row.demand_ratio_permille =
        demand_ratio_permille214(facility);
    row.status = "ok";
    for (const Diagnostic214& diagnostic : diagnostics) {
      if (diagnostic.subject == facility.id &&
          diagnostic.index == i &&
          diagnostic.entity != "facilities") {
        row.status = diagnostic_kind_name214(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(facility.id).second && row.status == "ok")
      row.status = "DuplicateFacilityId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow214 {
  std::string facility_id;
  std::string link_id;
  std::string kind;
  std::string channel_class;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 0;
  std::int64_t hearing_radius_milli_km = 0;
  std::int64_t scheduling_flow_milli_units_day = 0;
  std::string status;
};

inline std::vector<LinkRow214> link_rows214(
    const State214& state) {
  const std::vector<Diagnostic214> diagnostics =
      diagnostics214(state);
  std::vector<LinkRow214> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility214& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link214& link = facility.links[s];
      LinkRow214 row;
      row.facility_id = facility.id;
      row.link_id = link.id;
      row.kind = link_kind_name214(link.kind);
      row.channel_class = channel_class_name214(link.channel_class);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.hearing_radius_milli_km = link.hearing_radius_milli_km;
      row.scheduling_flow_milli_units_day = link.scheduling_flow_milli_units_day;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic214& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name214(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow214 {
  std::string facility_id;
  std::string node_id;
  std::string kind;
  std::string case_class;
  std::int64_t hearing_stage_milli = 0;
  std::int64_t hearing_readiness_share_milli_permille = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t judge_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow214> node_rows214(
    const State214& state) {
  const std::vector<Diagnostic214> diagnostics =
      diagnostics214(state);
  std::vector<NodeRow214> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility214& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node214& node = facility.nodes[s];
      NodeRow214 row;
      row.facility_id = facility.id;
      row.node_id = node.id;
      row.kind = node_kind_name214(node.kind);
      row.case_class = case_class_name214(node.case_class);
      row.hearing_stage_milli = node.hearing_stage_milli;
      row.hearing_readiness_share_milli_permille =
          node.hearing_readiness_share_milli_permille;
      row.scheduling_need_milli_units_day =
          node.scheduling_need_milli_units_day;
      row.judge_need_milli_units_day =
          node.judge_need_milli_units_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic214& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name214(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary214 {
  std::size_t facility_count = 0;
  std::size_t distinct_facility_count = 0;
  std::size_t node_count = 0;     // distinct facilities/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct facilities (a
  // withheld facility still contributes its authored
  // numbers here, as in road167; the per-facility
  // evaluation is what withholds).
  std::int64_t total_daily_hearing_demand_milli_units = 0;
  std::int64_t mean_daily_hearing_demand_milli_units = 0;
  std::int64_t total_site_area_milli_m2 = 0;
  std::int64_t mean_site_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_resource_outbound_milli_units_day = 0;
  std::int64_t total_resource_inbound_milli_units_day = 0;
  std::int64_t total_resource_losses_milli_units_day = 0;
  std::int64_t total_assigned_judges_milli_units = 0;
  std::int64_t total_judge_capacity_milli_units = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t courtroom_bank_count = 0;
  std::size_t case_bank_count = 0;
  std::int64_t mean_hearing_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::size_t withheld_facility_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t facility_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary214 summary214(const State214& state) {
  Summary214 summary;
  summary.facility_count = state.facilities.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t hearing_stage_sum = 0;
  std::set<std::string> seen;
  for (const Facility214& facility : state.facilities) {
    if (!seen.insert(facility.id).second) continue;
    ++summary.distinct_facility_count;
    summary.node_count += distinct_nodes214(facility).size();
    summary.link_count +=
        distinct_links214(facility).size();
    summary.total_daily_hearing_demand_milli_units +=
        facility.daily_hearing_demand_milli_units;
    summary.total_site_area_milli_m2 +=
        facility.site_area_milli_m2;
    summary.total_length_milli_km += total_length214(facility);
    summary.total_resource_outbound_milli_units_day +=
        facility.resource_outbound_milli_units_day;
    summary.total_resource_inbound_milli_units_day +=
        facility.resource_inbound_milli_units_day;
    summary.total_resource_losses_milli_units_day +=
        facility.resource_losses_milli_units_day;
    for (const Node214* node : distinct_nodes214(facility)) {
      summary.total_assigned_judges_milli_units +=
          node->assigned_judges_milli_units;
      summary.total_judge_capacity_milli_units +=
          node->judge_capacity_milli_units;
    }
    temperature_sum += facility.temperature_milli_c;
    connectivity_sum += connectivity_permille214(facility);
    summary.courtroom_bank_count +=
        node_kind_count214(facility, NodeKind214::CourtroomBank);
    summary.case_bank_count +=
        node_kind_count214(facility, NodeKind214::CaseBank);
    summary.total_scheduling_need_milli_units_day +=
        total_scheduling_need214(facility);
    for (const Node214* node : distinct_nodes214(facility))
      if (node->kind == NodeKind214::CaseBank ||
          node->kind == NodeKind214::CourtroomBank)
        hearing_stage_sum += node->hearing_stage_milli;
    if (evaluate_facility214(state, facility.id).withheld)
      ++summary.withheld_facility_count;
  }
  if (summary.distinct_facility_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_facility_count);
    summary.mean_daily_hearing_demand_milli_units =
        summary.total_daily_hearing_demand_milli_units / distinct;
    summary.mean_site_area_milli_m2 =
        summary.total_site_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.case_bank_count +
          summary.courtroom_bank_count >
      0)
    summary.mean_hearing_stage_milli =
        hearing_stage_sum /
        static_cast<std::int64_t>(summary.case_bank_count +
                                  summary.courtroom_bank_count);
  const std::vector<Diagnostic214> diagnostics =
      diagnostics214(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic214& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind214::CapacityExceeded)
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
// on its payment_case link (ParameterOutOfRange);
// courtroomless_intellectual_property_court authors an availability
// share under the intellectual_property_court window
// (FacilityKindConflict); imbalanced_supreme_court
// authors resource inbound above resource outbound
// plus resource losses (ResourceImbalance);
// dangling_supreme_court authors a access_case link
// into a node that does not
// exist (DanglingNode); disconnected_supreme_court
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_administrative_court row stands last
// (DuplicateFacilityId). north_administrative_court,
// coastal_supreme_court, harbor_intellectual_property_court,
// river_maritime_court and family_court_site are clean.
// Known total daily hearing demand 380000000
// milli units, mean daily hearing demand 38000000,
// total site area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct facilities; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the availability share
// into the intellectual_property_court window, rebalances
// resource outbound to resource inbound minus resource losses
// losses, repoints the dangling access_route at
// the self_service_kiosk node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten facilities, 60 nodes, 51 links,
// total length 219001 milli km, total
// resource outbound 390000000 milli units per day,
// mean connectivity 856 permille.
inline State214 make_demo_state214() {
  State214 state;
  state.capacity = 64;
  state.max_nodes_per_facility = 128;
  state.max_links_per_facility = 256;
  state.max_total_length_per_facility = 100000000;

  // Standard six-node / five-link facility:
  // self_service_kiosk, hearing_lane, filing_curb,
  // courtroom_bank, case_bank (standard_case case_class,
  // established hearing stage),
  // case_bank and security_gate nodes; case_route,
  // hearing_trunk, guidance_route (case_route outside
  // guidance_route facility kinds), connector and
  // access_case links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, FacilityKind214 kind,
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
    Facility214 facility = make_facility214(
        id, id, kind, catchment_span, area, operational_power, demand,
        capacity, inbound, resource_outbound, resource_losses, availability_window,
        temperature);
    const bool guidance_route_ok =
        kind == FacilityKind214::SupremeCourt ||
        kind == FacilityKind214::IntellectualPropertyCourt ||
        kind == FacilityKind214::MaritimeCourt ||
        kind == FacilityKind214::HighCourt;
    const bool family_court = kind == FacilityKind214::FamilyCourt;
    const std::int64_t share = family_court ? 10000 : 20000;
    const std::int64_t scheduling_loss = 1000000 * share / 1000000;
    const ChannelClass214 main_channel_class =
        family_court ? ChannelClass214::ControlConsole
             : (kind == FacilityKind214::AdministrativeCourt
                    ? ChannelClass214::DocumentVehicle
                    : ChannelClass214::OnDemandHearing);
    const ChannelClass214 connector_channel_class =
        family_court ? ChannelClass214::ControlConsole : ChannelClass214::DocumentVehicle;
    facility.nodes.push_back(make_node214(
        "self_service_kiosk_node", "SelfServiceKiosk", NodeKind214::SelfServiceKiosk,
        -12000000, 0, catchment_span, 5000000, 4000000));
    facility.nodes.push_back(make_node214(
        "hearing_lane_node", "HearingLane", NodeKind214::HearingLane,
        -4000000, 0, catchment_span, 6000000, 0));
    facility.nodes.push_back(make_node214(
        "filing_curb_node", "FilingCurb",
        NodeKind214::FilingCurb, 0, 0, catchment_span, 4000000, 0));
    facility.nodes.push_back(make_node214(
        "courtroom_bank", "CourtroomBank", NodeKind214::CourtroomBank, 6000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node214(
        "case_bank_node", "CaseBank", NodeKind214::CaseBank,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    facility.nodes.push_back(make_node214(
        "security_gate_node", "SecurityGate", NodeKind214::SecurityGate, 10000000,
        0, catchment_span, 1000000, 0));
    facility.links.push_back(make_link214(
        "inbound_resource", "Inbound resource route", LinkKind214::CaseRoute,
        main_channel_class, "self_service_kiosk_node", "hearing_lane_node", 12000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link214(
        "hearing_trunk", "Access link",
        LinkKind214::HearingTrunk,
        family_court ? ChannelClass214::ControlConsole : ChannelClass214::JudgeShuttle,
        "hearing_lane_node", "filing_curb_node", 2000, 2000, 70000, catchment_span,
        share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link214(
        "courtroom_bank_feed", "CourtroomBank feed",
        guidance_route_ok ? LinkKind214::GuidanceRoute : LinkKind214::CaseRoute,
        main_channel_class, "filing_curb_node", "courtroom_bank", 5000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link214(
        "case_bank_tie", "CaseBank connector", LinkKind214::Connector,
        connector_channel_class, "hearing_lane_node", "case_bank_node", 3000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link214(
        "security_gate_access_route", "SecurityGate access_case link", LinkKind214::AccessRoute,
        family_court ? ChannelClass214::ControlConsole
             : (kind == FacilityKind214::AdministrativeCourt
                    ? ChannelClass214::LitigantAccess
                    : ChannelClass214::OnDemandHearing),
        "courtroom_bank", "security_gate_node", 1000, 2000, 70000, catchment_span,
        share, 1000000, 2000000, scheduling_loss));
    return facility;
  };

  Facility214 north = standard(
      "north_administrative_court", FacilityKind214::AdministrativeCourt, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Facility214 city = standard(
      "coastal_supreme_court", FacilityKind214::SupremeCourt, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Facility214 harbor = standard(
      "harbor_intellectual_property_court", FacilityKind214::IntellectualPropertyCourt, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Facility214 river = standard(
      "river_maritime_court", FacilityKind214::MaritimeCourt, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Facility214 family_court_site = standard(
      "family_court_site", FacilityKind214::FamilyCourt, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Facility214 broken = standard(
      "broken_main", FacilityKind214::SupremeCourt, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Facility214 courtroomless = standard(
      "courtroomless_intellectual_property_court", FacilityKind214::IntellectualPropertyCourt, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Facility214 imbalanced = standard(
      "imbalanced_supreme_court", FacilityKind214::SupremeCourt,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Facility214 dangling = standard(
      "dangling_supreme_court", FacilityKind214::SupremeCourt,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link214(
      "ghost_access_route", "Ghost access_case link", LinkKind214::AccessRoute,
      ChannelClass214::OnDemandHearing, "hearing_lane_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Facility214 split = standard(
      "disconnected_supreme_court", FacilityKind214::SupremeCourt,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: self_service_kiosk/hearing_lane/filing_curb and
  // courtroom_bank/case_bank/security_gate (the
  // dangling facility carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "courtroom_bank";
  split.links[2].to_node = "case_bank_node";
  split.links[3].from_node = "case_bank_node";
  split.links[3].to_node = "security_gate_node";

  state.facilities.push_back(north);
  state.facilities.push_back(city);
  state.facilities.push_back(harbor);
  state.facilities.push_back(river);
  state.facilities.push_back(family_court_site);
  state.facilities.push_back(broken);
  state.facilities.push_back(courtroomless);
  state.facilities.push_back(imbalanced);
  state.facilities.push_back(dangling);
  state.facilities.push_back(split);
  state.facilities.push_back(north);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte214(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text214(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte214(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text214(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte214(static_cast<unsigned char>(c)))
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
    if (safe_byte214(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines214(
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
inline std::vector<std::string> split_fields214(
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
inline bool field_value214(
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
inline bool parse_u64_214(const std::string& text,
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
inline bool parse_i64_214(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_214(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag214(const std::string& text, bool* out) {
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
inline std::string malformed214(const std::string& where) {
  return err214("Malformed", where);
}
inline bool facility_kind_from214(const std::string& name,
                             FacilityKind214* out) {
  const FacilityKind214 all[] = {
      FacilityKind214::AdministrativeCourt,   FacilityKind214::SupremeCourt,
      FacilityKind214::IntellectualPropertyCourt, FacilityKind214::DistrictCourt,
      FacilityKind214::MaritimeCourt,     FacilityKind214::HighCourt,
      FacilityKind214::FamilyCourt,    FacilityKind214::MediationCenter};
  for (FacilityKind214 value : all)
    if (name == facility_kind_name214(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from214(const std::string& name,
                              NodeKind214* out) {
  const NodeKind214 all[] = {
      NodeKind214::CourtHall,    NodeKind214::SecurityGate,
      NodeKind214::FilingCurb,      NodeKind214::ArchiveHall,
      NodeKind214::HearingLane, NodeKind214::SelfServiceKiosk,
      NodeKind214::CourtroomBank,      NodeKind214::CaseBank};
  for (NodeKind214 value : all)
    if (name == node_kind_name214(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from214(const std::string& name,
                                 LinkKind214* out) {
  const LinkKind214 all[] = {
      LinkKind214::CaseRoute, LinkKind214::GuidanceRoute,
      LinkKind214::Connector, LinkKind214::HearingTrunk,
      LinkKind214::ArchiveRoute,   LinkKind214::AccessRoute};
  for (LinkKind214 value : all)
    if (name == link_kind_name214(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool channel_class_from214(const std::string& name,
                            ChannelClass214* out) {
  const ChannelClass214 all[] = {
      ChannelClass214::OnDemandHearing, ChannelClass214::JudgeShuttle,
      ChannelClass214::DocumentVehicle,  ChannelClass214::LitigantAccess,
      ChannelClass214::ControlConsole,    ChannelClass214::RemoteMonitoring};
  for (ChannelClass214 value : all)
    if (name == channel_class_name214(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool case_class_from214(const std::string& name,
                         CaseClass214* out) {
  const CaseClass214 all[] = {
      CaseClass214::Empty,   CaseClass214::StandardCase,
      CaseClass214::PriorityCase,     CaseClass214::CivilCase,
      CaseClass214::CriminalCase,  CaseClass214::AdministrativeCase,
      CaseClass214::AccessibleCase, CaseClass214::ReserveCase};
  for (CaseClass214 value : all)
    if (name == case_class_name214(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link214(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed214(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_214(link.substr(prefix.size()), &parsed)) {
    *error = malformed214(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed214(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize214(const State214& state) {
  std::string out = "weftforge-court214 1\n";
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
  for (const Facility214& facility : state.facilities) {
    out += "facility id=" + facility.id;
    out += " name=" + detail::encode_text214(facility.name);
    out += " facility_kind=";
    out += facility_kind_name214(facility.kind);
    out += " catchment_span_milli_km=" +
           std::to_string(facility.catchment_span_milli_km);
    out += " site_area_milli_m2=" +
           std::to_string(facility.site_area_milli_m2);
    out += " operational_power_milli_kw=" +
           std::to_string(facility.operational_power_milli_kw);
    out += " daily_hearing_demand_milli_units=" +
           std::to_string(facility.daily_hearing_demand_milli_units);
    out += " daily_hearing_capacity_milli_units=" +
           std::to_string(
               facility.daily_hearing_capacity_milli_units);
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
    for (const Node214& node : facility.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text214(node.name);
      out += " kind=";
      out += node_kind_name214(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " hearing_readiness_share_milli_permille=" +
             std::to_string(node.hearing_readiness_share_milli_permille);
      out += " scheduling_capacity_milli_units_day=" +
             std::to_string(node.scheduling_capacity_milli_units_day);
      out += " net_resource_flow_milli_units_day=" +
             std::to_string(node.net_resource_flow_milli_units_day);
      out += " assigned_judges_milli_units=" +
             std::to_string(node.assigned_judges_milli_units);
      out += " judge_capacity_milli_units=" +
             std::to_string(node.judge_capacity_milli_units);
      out += " case_class=";
      out += case_class_name214(node.case_class);
      out += " hearing_stage_milli=" +
             std::to_string(node.hearing_stage_milli);
      out += " scheduling_need_milli_units_day=" +
             std::to_string(node.scheduling_need_milli_units_day);
      out += " judge_need_milli_units_day=" +
             std::to_string(
                 node.judge_need_milli_units_day);
      out += " temp_min_milli_c=" +
             std::to_string(node.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(node.temp_max_milli_c);
      out += "\n";
    }
    for (const Link214& link : facility.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text214(link.name);
      out += " kind=";
      out += link_kind_name214(link.kind);
      out += " channel_class=";
      out += channel_class_name214(link.channel_class);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " leg_count_milli=" +
             std::to_string(link.leg_count_milli);
      out += " crew_capacity_milli_persons=" +
             std::to_string(link.crew_capacity_milli_persons);
      out += " hearing_radius_milli_km=" +
             std::to_string(link.hearing_radius_milli_km);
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
inline std::string deserialize214(const std::string& text,
                                  State214* target) {
  if (target == nullptr)
    return detail::err214("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines214(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-court214 1")
    return detail::malformed214("header");
  State214 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields214(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value214(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value214(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value214(fields, 3,
                                "max_nodes_per_facility",
                                &max_nodes) ||
        !detail::field_value214(fields, 4,
                                "max_links_per_facility",
                                &max_links) ||
        !detail::field_value214(
            fields, 5, "max_total_length_per_facility",
            &max_length))
      return detail::malformed214("settings");
    bool authored_only = false;
    if (!detail::parse_flag214(authored, &authored_only))
      return detail::malformed214("settings_authored_only");
    if (!authored_only)
      return detail::err214("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_214(capacity, &parsed) ||
        parsed > kMaxFacilitys214)
      return detail::malformed214("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_214(max_nodes, &parsed) ||
        parsed > kMaxNodesPerFacility214)
      return detail::malformed214("settings_max_nodes");
    candidate.max_nodes_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_214(max_links, &parsed) ||
        parsed > kMaxLinksPerFacility214)
      return detail::malformed214("settings_max_links");
    candidate.max_links_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_214(
            max_length, &candidate.max_total_length_per_facility))
      return detail::malformed214("settings_max_length");
  }
  std::size_t facility_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link214(next(), "facilities",
                                     kMaxFacilitys214,
                                     &facility_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < facility_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields214(next());
    if (fields.size() != 16 || fields[0] != "facility")
      return detail::malformed214("facility_shape");
    Facility214 facility;
    std::string value;
    if (!detail::field_value214(fields, 1, "id", &facility.id))
      return detail::malformed214("facility_id_field");
    if (!detail::field_value214(fields, 2, "name", &value) ||
        !detail::decode_text214(value, &facility.name))
      return detail::malformed214("facility_name_escape");
    if (!detail::field_value214(fields, 3, "facility_kind",
                                &value) ||
        !detail::facility_kind_from214(value, &facility.kind))
      return detail::malformed214("facility_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value214(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_214(value, out);
    };
    if (!number(4, "catchment_span_milli_km",
                &facility.catchment_span_milli_km))
      return detail::malformed214("facility_catchment_span");
    if (!number(5, "site_area_milli_m2",
                &facility.site_area_milli_m2))
      return detail::malformed214("facility_site_area");
    if (!number(6, "operational_power_milli_kw",
                &facility.operational_power_milli_kw))
      return detail::malformed214("facility_annual_operational_power");
    if (!number(7, "daily_hearing_demand_milli_units",
                &facility.daily_hearing_demand_milli_units))
      return detail::malformed214("facility_daily_hearing_demand");
    if (!number(8, "daily_hearing_capacity_milli_units",
                &facility.daily_hearing_capacity_milli_units))
      return detail::malformed214("facility_daily_hearing_capacity");
    if (!number(9, "resource_inbound_milli_units_day",
                &facility.resource_inbound_milli_units_day))
      return detail::malformed214("facility_resource_inbound");
    if (!number(10, "resource_outbound_milli_units_day",
                &facility.resource_outbound_milli_units_day))
      return detail::malformed214("facility_resource_outbound");
    if (!number(11, "resource_losses_milli_units_day",
                &facility.resource_losses_milli_units_day))
      return detail::malformed214("facility_resource_losses");
    if (!number(12, "availability_share_milli_permille",
                &facility.availability_share_milli_permille))
      return detail::malformed214("facility_availability_share");
    if (!number(13, "temperature_milli_c",
                &facility.temperature_milli_c))
      return detail::malformed214("facility_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value214(fields, 14, "nodes", &value) ||
        !detail::parse_u64_214(value, &node_count) ||
        node_count > kMaxNodesPerFacility214)
      return detail::malformed214("facility_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value214(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_214(value, &link_count) ||
        link_count > kMaxLinksPerFacility214)
      return detail::malformed214("facility_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields214(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed214("node_shape");
      Node214 node;
      if (!detail::field_value214(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed214("node_id_field");
      if (!detail::field_value214(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text214(value, &node.name))
        return detail::malformed214("node_name_escape");
      if (!detail::field_value214(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from214(value, &node.kind))
        return detail::malformed214("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value214(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_214(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed214("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed214("node_y");
      if (!node_number(6, "hearing_readiness_share_milli_permille",
                       &node.hearing_readiness_share_milli_permille))
        return detail::malformed214("node_hearing_readiness_share");
      if (!node_number(7, "scheduling_capacity_milli_units_day",
                       &node.scheduling_capacity_milli_units_day))
        return detail::malformed214("node_scheduling_capacity");
      if (!node_number(8, "net_resource_flow_milli_units_day",
                       &node.net_resource_flow_milli_units_day))
        return detail::malformed214("node_net_flow");
      if (!node_number(9, "assigned_judges_milli_units",
                       &node.assigned_judges_milli_units))
        return detail::malformed214("node_assigned_judges");
      if (!node_number(10, "judge_capacity_milli_units",
                       &node.judge_capacity_milli_units))
        return detail::malformed214("node_judge_capacity");
      if (!detail::field_value214(node_fields, 11, "case_class",
                                  &value) ||
          !detail::case_class_from214(value, &node.case_class))
        return detail::malformed214("node_case_class");
      if (!node_number(12, "hearing_stage_milli",
                       &node.hearing_stage_milli))
        return detail::malformed214("node_hearing_stage");
      if (!node_number(13, "scheduling_need_milli_units_day",
                       &node.scheduling_need_milli_units_day))
        return detail::malformed214("node_scheduling_need");
      if (!node_number(14, "judge_need_milli_units_day",
                       &node.judge_need_milli_units_day))
        return detail::malformed214("node_judge_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed214("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed214("node_temp_max");
      facility.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields214(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed214("link_shape");
      Link214 link;
      if (!detail::field_value214(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed214("link_id_field");
      if (!detail::field_value214(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text214(value, &link.name))
        return detail::malformed214("link_name_escape");
      if (!detail::field_value214(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from214(value, &link.kind))
        return detail::malformed214("link_kind");
      if (!detail::field_value214(link_fields, 4, "channel_class",
                                  &value) ||
          !detail::channel_class_from214(value, &link.channel_class))
        return detail::malformed214("link_channel_class");
      if (!detail::field_value214(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed214("link_from_node_field");
      if (!detail::field_value214(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed214("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value214(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_214(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed214("link_length");
      if (!link_number(8, "leg_count_milli",
                          &link.leg_count_milli))
        return detail::malformed214("link_leg_count");
      if (!link_number(9, "crew_capacity_milli_persons",
                          &link.crew_capacity_milli_persons))
        return detail::malformed214("link_section");
      if (!link_number(10, "hearing_radius_milli_km",
                          &link.hearing_radius_milli_km))
        return detail::malformed214("link_pressure_rating");
      if (!link_number(11, "scheduling_loss_share_milli_permille",
                          &link.scheduling_loss_share_milli_permille))
        return detail::malformed214("link_scheduling_loss_share");
      if (!link_number(12, "scheduling_flow_milli_units_day",
                          &link.scheduling_flow_milli_units_day))
        return detail::malformed214("link_flow");
      if (!link_number(13, "scheduling_capacity_milli_units_day",
                          &link.scheduling_capacity_milli_units_day))
        return detail::malformed214("link_scheduling_capacity");
      if (!link_number(14, "scheduling_loss_milli_units_day",
                          &link.scheduling_loss_milli_units_day))
        return detail::malformed214("link_scheduling_loss");
      facility.links.push_back(link);
    }
    candidate.facilities.push_back(facility);
  }
  if (next() != "end") return detail::malformed214("missing_end");
  if (at != links.size()) return detail::malformed214("trailing");
  const std::string error = validate_state214(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity214(
    const Diagnostic214& diagnostic) {
  return std::string(diagnostic_kind_name214(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit214(State214* state,
                             State214 candidate) {
  const std::string error = validate_state214(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic214& diagnostic : diagnostics214(*state))
    ++before[diagnostic_identity214(diagnostic)];
  for (const Diagnostic214& diagnostic :
       diagnostics214(candidate)) {
    const std::string identity =
        diagnostic_identity214(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err214("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Facility214* mutable_facility214(State214* state,
                                      const std::string& id) {
  for (Facility214& facility : state->facilities)
    if (facility.id == id) return &facility;
  return nullptr;
}
inline Node214* mutable_node214(Facility214* facility,
                                const std::string& node_id) {
  for (Node214& node : facility->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link214* mutable_link214(
    Facility214* facility, const std::string& link_id) {
  for (Link214& link : facility->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string facility_unknown214(const std::string& id) {
  return err214("FacilityUnknown", "facility=" + id);
}
inline std::string node_unknown214(const std::string& id,
                                   const std::string& node_id) {
  return err214("NodeUnknown",
                "facility=" + id + ":node=" + node_id);
}
inline std::string link_unknown214(
    const std::string& id, const std::string& link_id) {
  return err214("LinkUnknown",
                "facility=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_facility214(State214* state,
                                  const Facility214& facility) {
  if (state == nullptr)
    return detail::err214("NullTarget", "add_facility");
  State214 candidate = *state;
  candidate.facilities.push_back(facility);
  return detail::commit214(state, std::move(candidate));
}

inline std::string remove_facility214(State214* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err214("NullTarget", "remove_facility");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown214(id);
  State214 candidate = *state;
  candidate.facilities.erase(
      std::remove_if(candidate.facilities.begin(),
                     candidate.facilities.end(),
                     [&id](const Facility214& facility) {
                       return facility.id == id;
                     }),
      candidate.facilities.end());
  return detail::commit214(state, std::move(candidate));
}

inline std::string rename_facility_id214(
    State214* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err214("NullTarget", "rename_facility_id");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown214(id);
  State214 candidate = *state;
  detail::mutable_facility214(&candidate, id)->id = new_id;
  return detail::commit214(state, std::move(candidate));
}

inline std::string set_facility_name214(State214* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err214("NullTarget", "set_facility_name");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown214(id);
  State214 candidate = *state;
  detail::mutable_facility214(&candidate, id)->name = name;
  return detail::commit214(state, std::move(candidate));
}

// Facility kind and every facility parameter atomically,
// so no intermediate FacilityKindConflict or
// ResourceImbalance is created.
inline std::string set_facility_params214(
    State214* state, const std::string& id, FacilityKind214 kind,
    std::int64_t catchment_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t operational_power_milli_kw,
    std::int64_t daily_hearing_demand_milli_units,
    std::int64_t daily_hearing_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err214("NullTarget", "set_facility_params");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown214(id);
  State214 candidate = *state;
  Facility214* facility = detail::mutable_facility214(&candidate, id);
  facility->kind = kind;
  facility->catchment_span_milli_km = catchment_span_milli_km;
  facility->site_area_milli_m2 = site_area_milli_m2;
  facility->operational_power_milli_kw = operational_power_milli_kw;
  facility->daily_hearing_demand_milli_units =
      daily_hearing_demand_milli_units;
  facility->daily_hearing_capacity_milli_units =
      daily_hearing_capacity_milli_units;
  facility->resource_inbound_milli_units_day = resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day = resource_outbound_milli_units_day;
  facility->resource_losses_milli_units_day =
      resource_losses_milli_units_day;
  facility->availability_share_milli_permille =
      availability_share_milli_permille;
  facility->temperature_milli_c = temperature_milli_c;
  return detail::commit214(state, std::move(candidate));
}

inline std::string add_node214(State214* state,
                               const std::string& facility_id,
                               const Node214& node) {
  if (state == nullptr)
    return detail::err214("NullTarget", "add_node");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown214(facility_id);
  State214 candidate = *state;
  detail::mutable_facility214(&candidate, facility_id)
      ->nodes.push_back(node);
  return detail::commit214(state, std::move(candidate));
}

inline std::string remove_node214(State214* state,
                                  const std::string& facility_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err214("NullTarget", "remove_node");
  const Facility214* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown214(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown214(facility_id, node_id);
  State214 candidate = *state;
  Facility214* target =
      detail::mutable_facility214(&candidate, facility_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node214& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit214(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same facility, in the
// same candidate.
inline std::string rename_node_id214(
    State214* state, const std::string& facility_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err214("NullTarget", "rename_node_id");
  const Facility214* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown214(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown214(facility_id, node_id);
  State214 candidate = *state;
  Facility214* target =
      detail::mutable_facility214(&candidate, facility_id);
  detail::mutable_node214(target, node_id)->id = new_id;
  for (Link214& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit214(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node214(State214* state,
                               const std::string& facility_id,
                               const Node214& node) {
  if (state == nullptr)
    return detail::err214("NullTarget", "set_node");
  const Facility214* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown214(facility_id);
  if (facility->find_node(node.id) == nullptr)
    return detail::node_unknown214(facility_id, node.id);
  State214 candidate = *state;
  *detail::mutable_node214(
      detail::mutable_facility214(&candidate, facility_id),
      node.id) = node;
  return detail::commit214(state, std::move(candidate));
}

inline std::string add_link214(State214* state,
                                  const std::string& facility_id,
                                  const Link214& link) {
  if (state == nullptr)
    return detail::err214("NullTarget", "add_link");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown214(facility_id);
  State214 candidate = *state;
  detail::mutable_facility214(&candidate, facility_id)
      ->links.push_back(link);
  return detail::commit214(state, std::move(candidate));
}

inline std::string remove_link214(
    State214* state, const std::string& facility_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err214("NullTarget", "remove_link");
  const Facility214* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown214(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown214(facility_id, link_id);
  State214 candidate = *state;
  Facility214* target =
      detail::mutable_facility214(&candidate, facility_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link214& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit214(state, std::move(candidate));
}

inline std::string rename_link_id214(
    State214* state, const std::string& facility_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err214("NullTarget", "rename_link_id");
  const Facility214* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown214(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown214(facility_id, link_id);
  State214 candidate = *state;
  detail::mutable_link214(
      detail::mutable_facility214(&candidate, facility_id),
      link_id)
      ->id = new_id;
  return detail::commit214(state, std::move(candidate));
}

// Kind, channel_class, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or SchedulingLossConflict is
// created.
inline std::string set_link214(State214* state,
                                  const std::string& facility_id,
                                  const Link214& link) {
  if (state == nullptr)
    return detail::err214("NullTarget", "set_link");
  const Facility214* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown214(facility_id);
  if (facility->find_link(link.id) == nullptr)
    return detail::link_unknown214(facility_id, link.id);
  State214 candidate = *state;
  *detail::mutable_link214(
      detail::mutable_facility214(&candidate, facility_id),
      link.id) = link;
  return detail::commit214(state, std::move(candidate));
}

inline std::string swap_link214(State214* state,
                                   const std::string& facility_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err214("NullTarget", "swap_link");
  const Facility214* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown214(facility_id);
  if (facility->find_link(first_id) == nullptr)
    return detail::link_unknown214(facility_id, first_id);
  if (facility->find_link(second_id) == nullptr)
    return detail::link_unknown214(facility_id, second_id);
  State214 candidate = *state;
  Facility214* target =
      detail::mutable_facility214(&candidate, facility_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit214(state, std::move(candidate));
}

inline std::string set_capacity214(State214* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err214("NullTarget", "set_capacity");
  State214 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit214(state, std::move(candidate));
}

inline std::string set_limits214(
    State214* state, std::size_t max_nodes_per_facility,
    std::size_t max_links_per_facility,
    std::int64_t max_total_length_per_facility) {
  if (state == nullptr)
    return detail::err214("NullTarget", "set_limits");
  State214 candidate = *state;
  candidate.max_nodes_per_facility = max_nodes_per_facility;
  candidate.max_links_per_facility = max_links_per_facility;
  candidate.max_total_length_per_facility =
      max_total_length_per_facility;
  return detail::commit214(state, std::move(candidate));
}

inline std::string load_demo214(State214* state) {
  if (state == nullptr)
    return detail::err214("NullTarget", "load_demo");
  State214 candidate = make_demo_state214();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear214(State214* state) {
  if (state == nullptr)
    return detail::err214("NullTarget", "clear");
  State214 candidate = *state;
  candidate.facilities.clear();
  return detail::commit214(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a facility_kind clamp unbalancing court_hall, a
// link clamp breaking loss time, a connector
// landing on an security_gate) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* facility_field214(
    Facility214* facility, const std::string& field) {
  if (field == "catchment_span_milli_km")
    return &facility->catchment_span_milli_km;
  if (field == "site_area_milli_m2")
    return &facility->site_area_milli_m2;
  if (field == "operational_power_milli_kw")
    return &facility->operational_power_milli_kw;
  if (field == "daily_hearing_demand_milli_units")
    return &facility->daily_hearing_demand_milli_units;
  if (field == "daily_hearing_capacity_milli_units")
    return &facility->daily_hearing_capacity_milli_units;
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
inline std::int64_t* node_field214(Node214* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "hearing_readiness_share_milli_permille")
    return &node->hearing_readiness_share_milli_permille;
  if (field == "scheduling_capacity_milli_units_day")
    return &node->scheduling_capacity_milli_units_day;
  if (field == "net_resource_flow_milli_units_day")
    return &node->net_resource_flow_milli_units_day;
  if (field == "assigned_judges_milli_units")
    return &node->assigned_judges_milli_units;
  if (field == "judge_capacity_milli_units")
    return &node->judge_capacity_milli_units;
  if (field == "hearing_stage_milli")
    return &node->hearing_stage_milli;
  if (field == "scheduling_need_milli_units_day")
    return &node->scheduling_need_milli_units_day;
  if (field == "judge_need_milli_units_day")
    return &node->judge_need_milli_units_day;
  if (field == "temp_min_milli_c")
    return &node->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &node->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* link_field214(
    Link214* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "leg_count_milli")
    return &link->leg_count_milli;
  if (field == "crew_capacity_milli_persons") return &link->crew_capacity_milli_persons;
  if (field == "hearing_radius_milli_km")
    return &link->hearing_radius_milli_km;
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
// Rebalance authored case_class exactly: resource outbound
// use takes resource inbound minus resource losses;
// resource losses above resource inbound are trimmed to
// resource inbound with zero resource outbound.
inline void rebalance_case_class214(Facility214* facility) {
  facility->resource_inbound_milli_units_day = clamp214(
      facility->resource_inbound_milli_units_day, 0,
      kMaxCaseClassMilliUnitsDay214);
  facility->resource_losses_milli_units_day = clamp214(
      facility->resource_losses_milli_units_day, 0,
      kMaxCaseClassMilliUnitsDay214);
  if (facility->resource_losses_milli_units_day >
      facility->resource_inbound_milli_units_day)
    facility->resource_losses_milli_units_day =
        facility->resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day =
      facility->resource_inbound_milli_units_day -
      facility->resource_losses_milli_units_day;
}
// Clamp the facility_kind-courtroom fields into the
// courtroom, rebalance case_class, raise daily capacity
// to the authored daily demand and raise link
// hearing radiuss to a raised facility
// length,
// so a facility heal creates no FacilityKindConflict,
// ResourceImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_facility214(Facility214* facility) {
  const FacilityKindRange214 range =
      facility_kind_range214(facility->kind);
  facility->site_area_milli_m2 = clamp214(
      facility->site_area_milli_m2, range.area_lo,
      range.area_hi);
  facility->operational_power_milli_kw = clamp214(
      facility->operational_power_milli_kw, range.operational_power_lo,
      range.operational_power_hi);
  facility->availability_share_milli_permille = clamp214(
      facility->availability_share_milli_permille, range.availability_window_lo,
      range.availability_window_hi);
  facility->catchment_span_milli_km = clamp214(
      facility->catchment_span_milli_km, range.length_lo,
      range.length_hi);
  facility->temperature_milli_c = clamp214(
      facility->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_case_class214(facility);
  if (facility->daily_hearing_demand_milli_units >
      facility->daily_hearing_capacity_milli_units) {
    facility->daily_hearing_capacity_milli_units =
        std::min<std::int64_t>(
            kMaxDailyHearingMilliUnits214,
            facility->daily_hearing_demand_milli_units);
    if (facility->daily_hearing_demand_milli_units >
        facility->daily_hearing_capacity_milli_units)
      facility->daily_hearing_demand_milli_units =
          facility->daily_hearing_capacity_milli_units;
  }
  for (Link214& link : facility->links)
    if (link.hearing_radius_milli_km >= 0 &&
        link.hearing_radius_milli_km <
            facility->catchment_span_milli_km)
      link.hearing_radius_milli_km =
          facility->catchment_span_milli_km;
  // Widen case_class temperature windows to the
  // settled ambient temperature so a facility heal
  // creates no TemperatureConflict.
  for (Node214& node : facility->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if ((node.kind == NodeKind214::CaseBank ||
         node.kind == NodeKind214::CourtroomBank) &&
        node.case_class != CaseClass214::Empty) {
      if (facility->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = facility->temperature_milli_c;
      if (facility->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = facility->temperature_milli_c;
    }
  }
}
// Settle a node net resource flow / case_bank / case_class
// state: clamp domains, net resource flow sign matches
// the kind, net resource flow within scheduling capacity,
// assigned judges only on a case_bank node and
// never above case_bank capacity, case-class definition
// matches the kind, hearing_readiness_share settled out
// of congestion and judge_saturation, temperature
// courtroom ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// CongestionRisk, JudgeSaturationRisk or
// TemperatureConflict.
inline void settle_node214(
    Node214* node,
    FacilityKind214 facility_kind =
        FacilityKind214::SupremeCourt) {
  node->x_milli_m = clamp214(node->x_milli_m,
                            -kMaxCoordinateMilliM214,
                            kMaxCoordinateMilliM214);
  node->y_milli_m = clamp214(node->y_milli_m,
                            -kMaxCoordinateMilliM214,
                            kMaxCoordinateMilliM214);
  node->hearing_readiness_share_milli_permille = clamp214(
      node->hearing_readiness_share_milli_permille,
      kMinHearingReadinessShareMilliPermille214,
      kMaxHearingReadinessShareMilliPermille214);
  node->scheduling_capacity_milli_units_day = clamp214(
      node->scheduling_capacity_milli_units_day, 0,
      kMaxNodeLineCapacityMilliUnitsDay214);
  node->net_resource_flow_milli_units_day = clamp214(
      node->net_resource_flow_milli_units_day, -kMaxNetResourceFlowMilliUnitsDay214,
      kMaxNetResourceFlowMilliUnitsDay214);
  node->assigned_judges_milli_units = clamp214(
      node->assigned_judges_milli_units, 0,
      kMaxOccupiedJudgeMilliUnits214);
  node->judge_capacity_milli_units = clamp214(
      node->judge_capacity_milli_units, 0,
      kMaxOccupiedJudgeMilliUnits214);
  if (node->kind == NodeKind214::SelfServiceKiosk &&
      node->net_resource_flow_milli_units_day < 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind == NodeKind214::CourtroomBank &&
      node->net_resource_flow_milli_units_day > 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind != NodeKind214::SelfServiceKiosk &&
      node->kind != NodeKind214::CourtroomBank &&
      node->kind != NodeKind214::CaseBank)
    node->net_resource_flow_milli_units_day = 0;
  node->net_resource_flow_milli_units_day = clamp214(
      node->net_resource_flow_milli_units_day, -node->scheduling_capacity_milli_units_day,
      node->scheduling_capacity_milli_units_day);
  if (node->kind != NodeKind214::CaseBank) {
    node->assigned_judges_milli_units = 0;
    node->judge_capacity_milli_units = 0;
  } else {
    if (node->judge_capacity_milli_units <
        node->assigned_judges_milli_units)
      node->judge_capacity_milli_units =
          node->assigned_judges_milli_units;
    if (node->net_resource_flow_milli_units_day != 0 &&
        node->judge_capacity_milli_units == 0)
      node->judge_capacity_milli_units =
          node->net_resource_flow_milli_units_day > 0
              ? node->net_resource_flow_milli_units_day
              : -node->net_resource_flow_milli_units_day;
  }
  node->hearing_stage_milli = clamp214(
      node->hearing_stage_milli, 0, kMaxHearingStageMilli214);
  node->scheduling_need_milli_units_day = clamp214(
      node->scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay214);
  node->judge_need_milli_units_day = clamp214(
      node->judge_need_milli_units_day, 0,
      kMaxJudgeNeedMilliUnitsDay214);
  node->temp_min_milli_c = clamp214(
      node->temp_min_milli_c, kMinTemperatureMilliC214,
      kMaxTemperatureMilliC214);
  node->temp_max_milli_c = clamp214(
      node->temp_max_milli_c, kMinTemperatureMilliC214,
      kMaxTemperatureMilliC214);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind214::CaseBank ||
      node->kind == NodeKind214::CourtroomBank) {
    if (node->case_class == CaseClass214::Empty)
      node->case_class = CaseClass214::StandardCase;
    if (node->hearing_stage_milli < 1000)
      node->hearing_stage_milli = 3000;
    if (node->scheduling_need_milli_units_day <= 0)
      node->scheduling_need_milli_units_day = 5000;
    if (node->judge_need_milli_units_day <= 0)
      node->judge_need_milli_units_day = 8000;
    const std::int64_t congestion_floor =
        node->scheduling_need_milli_units_day *
        kCongestionPerSchedulingNeed214;
    if (node->hearing_readiness_share_milli_permille < congestion_floor)
      node->hearing_readiness_share_milli_permille = congestion_floor;
    if (node->kind == NodeKind214::CaseBank &&
        node->case_class != CaseClass214::PriorityCase &&
        facility_kind != FacilityKind214::FamilyCourt &&
        node->judge_capacity_milli_units > 0 &&
        node->assigned_judges_milli_units * 1000 >
            kJudgeSaturationOccupancyPermille214 *
                node->judge_capacity_milli_units)
      node->assigned_judges_milli_units =
          kJudgeSaturationOccupancyPermille214 *
              node->judge_capacity_milli_units / 1000;
  } else {
    node->case_class = CaseClass214::Empty;
    node->hearing_stage_milli = 0;
    node->scheduling_need_milli_units_day = 0;
    node->judge_need_milli_units_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// security_gate), excluding the given id; "" when none.
inline std::string anchor_node214(const Facility214& facility,
                                  const std::string& exclude) {
  for (const Node214* node : distinct_nodes214(facility))
    if (node->id != exclude &&
        node->kind != NodeKind214::SecurityGate)
      return node->id;
  return "";
}
inline std::string unique_link_id214(
    const Facility214& facility, const std::string& base) {
  if (facility.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id214(
    const Facility214& facility, const std::string& base) {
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
inline void settle_link214(Facility214* facility, Link214* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node214(*facility, link->from_node);
    if (target.empty()) {
      for (const Node214* node : distinct_nodes214(*facility))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id214(*facility, "heal_meter");
      facility->nodes.push_back(make_node214(
          target, "Heal security_gate", NodeKind214::SecurityGate, 0, 0,
          facility->catchment_span_milli_km, 1000000, 0));
    } else {
      Node214* node = mutable_node214(facility, target);
      if (node != nullptr && node->kind == NodeKind214::SecurityGate &&
          node_degree214(*facility, target) >= 1) {
        node->kind = NodeKind214::CourtHall;
        settle_node214(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind214::GuidanceRoute &&
      facility->kind != FacilityKind214::SupremeCourt &&
      facility->kind != FacilityKind214::IntellectualPropertyCourt &&
      facility->kind != FacilityKind214::MaritimeCourt &&
      facility->kind != FacilityKind214::HighCourt)
    link->kind = LinkKind214::Connector;
  if (link->channel_class == ChannelClass214::ControlConsole &&
      facility->kind != FacilityKind214::FamilyCourt &&
      facility->kind != FacilityKind214::IntellectualPropertyCourt &&
      facility->kind != FacilityKind214::MaritimeCourt)
    link->channel_class = ChannelClass214::OnDemandHearing;
  if (facility->kind == FacilityKind214::FamilyCourt &&
      link->channel_class != ChannelClass214::ControlConsole)
    link->channel_class = ChannelClass214::ControlConsole;
  link->length_milli_km =
      clamp214(link->length_milli_km, 1, kMaxLengthMilliKm214);
  link->leg_count_milli = clamp214(
      (link->leg_count_milli + 500) / 1000 * 1000,
      kMinLegCountMilli214, kMaxLegCountMilli214);
  link->crew_capacity_milli_persons = clamp214(
      link->crew_capacity_milli_persons,
      kMinCrewCapacityMilliPersons214,
      kMaxCrewCapacityMilliPersons214);
  link->hearing_radius_milli_km = clamp214(
      link->hearing_radius_milli_km, 0,
      kMaxHearingRadiusMilliDm214);
  std::int64_t rating_cap = kMaxHearingRadiusMilliDm214;
  if (facility->kind == FacilityKind214::DistrictCourt)
    rating_cap = kMaxDistrictCourtHearingRadiusMilliDm214;
  if (facility->kind == FacilityKind214::MediationCenter)
    rating_cap = kMaxMediationCenterHearingRadiusMilliDm214;
  if (link->hearing_radius_milli_km > rating_cap)
    link->hearing_radius_milli_km = rating_cap;
  if (link->hearing_radius_milli_km <
          facility->catchment_span_milli_km &&
      facility->catchment_span_milli_km <= rating_cap &&
      facility->catchment_span_milli_km >=
          kMinJurisdictionSpanMilliKm214)
    link->hearing_radius_milli_km =
        facility->catchment_span_milli_km;
  link->scheduling_loss_share_milli_permille = clamp214(
      link->scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille214);
  if (facility->kind == FacilityKind214::FamilyCourt &&
      link->scheduling_loss_share_milli_permille >
          kMaxFamilyCourtSchedulingLossShareMilliPermille214)
    link->scheduling_loss_share_milli_permille =
        kMaxFamilyCourtSchedulingLossShareMilliPermille214;
  link->scheduling_flow_milli_units_day =
      clamp214(link->scheduling_flow_milli_units_day, 0, kMaxLinkFlowMilliUnitsDay214);
  link->scheduling_capacity_milli_units_day =
      clamp214(link->scheduling_capacity_milli_units_day, 0, kMaxLinkFlowMilliUnitsDay214);
  if (link->scheduling_flow_milli_units_day > link->scheduling_capacity_milli_units_day)
    link->scheduling_capacity_milli_units_day = link->scheduling_flow_milli_units_day;
  const Node214* from = facility->find_node(link->from_node);
  const Node214* to = facility->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind214::HearingTrunk &&
        from->kind != NodeKind214::FilingCurb &&
        to->kind != NodeKind214::FilingCurb)
      link->kind = LinkKind214::Connector;
    if (link->kind == LinkKind214::ArchiveRoute &&
        from->kind != NodeKind214::ArchiveHall &&
        from->kind != NodeKind214::HearingLane &&
        to->kind != NodeKind214::ArchiveHall &&
        to->kind != NodeKind214::HearingLane)
      link->kind = LinkKind214::Connector;
  }
  link->scheduling_loss_milli_units_day = clamp214(expected_scheduling_loss214(*link), 0,
                                 kMaxSchedulingLossMilliUnitsDay214);
}
// Placeholder connector link between two nodes, authored
// clean for the facility kind (kind, channel_class,
// hearing radius at catchment span,
// scheduling_loss settled, flow
// under capacity, signature new in the facility).
inline Link214 placeholder_connector_link214(
    const Facility214& facility, const std::string& from,
    const std::string& to) {
  ChannelClass214 channel_class = ChannelClass214::OnDemandHearing;
  std::int64_t circuits = 2000;
  if (facility.kind == FacilityKind214::FamilyCourt)
    channel_class = ChannelClass214::ControlConsole;
  if (facility.kind == FacilityKind214::DistrictCourt) {
    channel_class = ChannelClass214::LitigantAccess;
    circuits = 1000;
  }
  if (facility.kind == FacilityKind214::MediationCenter) {
    channel_class = ChannelClass214::RemoteMonitoring;
    circuits = 1000;
  }
  const std::int64_t rating = clamp214(
      facility.catchment_span_milli_km,
      kMinJurisdictionSpanMilliKm214,
      kMaxHearingRadiusMilliDm214);
  const std::int64_t share =
      facility.kind == FacilityKind214::FamilyCourt ? 10000 : 20000;
  Link214 link = make_link214(
      unique_link_id214(facility, "heal_tie"), "Heal connector",
      LinkKind214::Connector, channel_class, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link214* existing : distinct_links214(facility))
    signatures.insert(link_signature214(*existing));
  while (signatures.find(link_signature214(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-security_gate node per component where one
// exists), in node-table order.
inline std::vector<std::string> component_anchors214(
    const Facility214& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node214* node : distinct_nodes214(facility))
    node_ids.insert(node->id);
  for (const Link214* link :
       distinct_links214(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> valid;
  for (const Node214* node : distinct_nodes214(facility)) {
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
      const Node214* case_node = facility.find_node(member);
      if (case_node != nullptr &&
          case_node->kind != NodeKind214::SecurityGate) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first214(State214* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err214("NullTarget", "heal_first");
  const std::vector<Diagnostic214> diagnostics =
      diagnostics214(*state);
  if (diagnostics.empty())
    return detail::err214("NoDiagnostic", "heal_first");
  const Diagnostic214 first = diagnostics.front();
  State214 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind214::CapacityExceeded: {
      if (first.entity == "facilities") {
        candidate.capacity = std::min<std::size_t>(
            kMaxFacilitys214, candidate.facilities.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Facility214& facility = candidate.facilities[first.index];
        Link214& link =
            facility.links[first.sub_index];
        const std::int64_t was =
            link.scheduling_capacity_milli_units_day;
        detail::settle_link214(&facility, &link);
        action = "raised placeholder "
                 "scheduling_capacity_milli_units_day to " +
                 std::to_string(
                     link.scheduling_capacity_milli_units_day) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Facility214& facility = candidate.facilities[first.index];
        Node214& node = facility.nodes[first.sub_index];
        const std::int64_t was_net_flow =
            node.net_resource_flow_milli_units_day;
        const std::int64_t was_stored =
            node.assigned_judges_milli_units;
        detail::settle_node214(&node);
        action = "settled placeholder net_resource_flow_milli_units_day " +
                 std::to_string(node.net_resource_flow_milli_units_day) +
                 " and assigned_judges_milli_units " +
                 std::to_string(node.assigned_judges_milli_units) +
                 " within authored capacity for node " +
                 node.id + " in " + facility.id + " (was net resource flow " +
                 std::to_string(was_net_flow) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_facility =
            std::min<std::size_t>(
                kMaxNodesPerFacility214,
                candidate.facilities[first.index].nodes.size());
        action = "raised authored max_nodes_per_facility to " +
                 std::to_string(
                     candidate.max_nodes_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_facility =
            std::min<std::size_t>(
                kMaxLinksPerFacility214,
                candidate.facilities[first.index]
                    .links.size());
        action = "raised authored max_links_per_facility "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length214(candidate.facilities[first.index]);
        candidate.max_total_length_per_facility =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_facility to " +
            std::to_string(
                candidate.max_total_length_per_facility) +
            " (disclosed placeholder)";
      } else {
        Facility214& facility = candidate.facilities[first.index];
        const std::int64_t was =
            facility.daily_hearing_capacity_milli_units;
        detail::settle_facility214(&facility);
        action = "raised placeholder "
                 "daily_hearing_capacity_milli_units to " +
                 std::to_string(
                     facility.daily_hearing_capacity_milli_units) +
                 " for " + facility.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind214::DuplicateFacilityId: {
      action = "dropped duplicate facility row " + first.subject +
               " (disclosed placeholder)";
      candidate.facilities.erase(
          candidate.facilities.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind214::EmptyFacilityName: {
      Facility214& facility = candidate.facilities[first.index];
      facility.name = "Unnamed facility";
      action = "authored placeholder facility name for " +
               facility.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind214::ParameterOutOfRange: {
      Facility214& facility = candidate.facilities[first.index];
      if (first.entity == "facility") {
        for (const detail::ParamDomain214& domain :
             detail::facility_domains214(facility)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::facility_field214(&facility, domain.field);
          const std::int64_t placeholder = detail::clamp214(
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
        detail::settle_facility214(&facility);
      } else if (first.entity == "node") {
        Node214& node = facility.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain214& domain :
             detail::node_domains214(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field214(&node, domain.field);
          const std::int64_t placeholder = detail::clamp214(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node214(&node);
      } else {
        Link214& link =
            facility.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain214& domain :
             detail::link_domains214(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field214(&link, domain.field);
          const std::int64_t placeholder = detail::clamp214(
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
        detail::settle_link214(&facility, &link);
      }
      break;
    }
    case DiagnosticKind214::FacilityKindConflict: {
      Facility214& facility = candidate.facilities[first.index];
      const FacilityKindRange214 range =
          facility_kind_range214(facility.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp214(*target, lo, hi);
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
      detail::settle_facility214(&facility);
      action = "authored placeholder " + fixes + " for " +
               facility.id + " facility_kind " +
               facility_kind_name214(facility.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind214::DuplicateNodeId: {
      Facility214& facility = candidate.facilities[first.index];
      action = "dropped duplicate node row " +
               facility.nodes[first.sub_index].id + " in " +
               facility.id + " (disclosed placeholder)";
      facility.nodes.erase(facility.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind214::DuplicateLink: {
      Facility214& facility = candidate.facilities[first.index];
      Link214& link = facility.links[first.sub_index];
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
            signatures.insert(detail::link_signature214(
                facility.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm214; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link214 probe = link;
          if (up <= kMaxLengthMilliKm214) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature214(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature214(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link214(&facility, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", scheduling_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind214::TopologyConflict:
    case DiagnosticKind214::SchedulingLossConflict: {
      Facility214& facility = candidate.facilities[first.index];
      if (first.entity == "node") {
        Node214& node = facility.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind214 was = node.kind;
          node.kind = was == NodeKind214::SecurityGate
                          ? NodeKind214::CourtHall
                          : NodeKind214::SecurityGate;
          detail::settle_node214(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name214(node.kind)) +
                   " for node " + node.id + " in " + facility.id +
                   " (was " + node_kind_name214(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_flow =
              node.net_resource_flow_milli_units_day;
          detail::settle_node214(&node);
          action = "settled placeholder net-court_hall/case_bank/case_class "
                   "for node " +
                   node.id + " in " + facility.id +
                   " (net_resource_flow_milli_units_day " +
                   std::to_string(node.net_resource_flow_milli_units_day) +
                   " was " + std::to_string(was_net_flow) +
                   ", assigned_judges_milli_units " +
                   std::to_string(
                       node.assigned_judges_milli_units) +
                   ", judge_capacity_milli_units " +
                   std::to_string(
                       node.judge_capacity_milli_units) +
                   ", disclosed placeholder)";
        }
      } else {
        Link214& link =
            facility.links[first.sub_index];
        detail::settle_link214(&facility, &link);
        action = "authored placeholder kind/channel_class/"
                 "rating/loss-share/circuit/loss settlement "
                 "for link " +
                 link.id + " in " + facility.id + " (kind " +
                 link_kind_name214(link.kind) +
                 ", channel_class " +
                 channel_class_name214(link.channel_class) +
                 ", scheduling_loss_milli_units_day " +
                 std::to_string(link.scheduling_loss_milli_units_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind214::ResourceImbalance: {
      Facility214& facility = candidate.facilities[first.index];
      const std::int64_t was_consumption =
          facility.resource_outbound_milli_units_day;
      detail::rebalance_case_class214(&facility);
      action = "rebalanced placeholder "
               "resource_outbound_milli_units_day to " +
               std::to_string(facility.resource_outbound_milli_units_day) +
               " for " + facility.id + " (was " +
               std::to_string(was_consumption) +
               ", resource inbound equals resource outbound plus resource losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind214::DanglingNode: {
      Facility214& facility = candidate.facilities[first.index];
      Link214& link = facility.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&facility](std::string* meter,
                                      const std::string& other) {
        if (facility.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node214(facility, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // security_gate (degree one once attached).
          facility.nodes.push_back(make_node214(
              *meter, *meter, NodeKind214::SecurityGate, 0, 0,
              facility.catchment_span_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link214(&facility, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + facility.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind214::IsolatedNode: {
      Facility214& facility = candidate.facilities[first.index];
      Node214& node = facility.nodes[first.sub_index];
      std::string target =
          detail::anchor_node214(facility, node.id);
      if (target.empty()) {
        for (const Node214* other : distinct_nodes214(facility))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id214(facility,
                                           "heal_meter");
        facility.nodes.push_back(make_node214(
            target, "Heal security_gate", NodeKind214::SecurityGate, 0,
            0, facility.catchment_span_milli_km, 1000000, 0));
      }
      const Link214 tie =
          detail::placeholder_connector_link214(facility, node.id,
                                           target);
      facility.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind214::CourtHall) {
        node.kind = NodeKind214::SecurityGate;
        detail::settle_node214(&node);
        rekind = ", node rekinded court_hall to security_gate";
      }
      Node214* target_node =
          detail::mutable_node214(&facility, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind214::SecurityGate &&
          node_degree214(facility, target) > 1) {
        target_node->kind = NodeKind214::CourtHall;
        detail::settle_node214(target_node);
        rekind += ", target rekinded security_gate to court_hall";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind214::DisconnectedComponent: {
      Facility214& facility = candidate.facilities[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors214(facility);
      const Link214 tie =
          detail::placeholder_connector_link214(facility, anchors[0],
                                           anchors[1]);
      facility.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node214* anchor =
            detail::mutable_node214(&facility, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind214::SecurityGate &&
            node_degree214(facility, anchors[a]) > 1) {
          anchor->kind = NodeKind214::CourtHall;
          detail::settle_node214(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded security_gate to court_hall";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind214::CongestionRisk:
    case DiagnosticKind214::JudgeSaturationRisk:
    case DiagnosticKind214::TemperatureConflict: {
      Facility214& facility = candidate.facilities[first.index];
      Node214& node = facility.nodes[first.sub_index];
      const std::int64_t was_hearing_readiness_share =
          node.hearing_readiness_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node214(&node, facility.kind);
      if (node.kind == NodeKind214::CaseBank &&
          node.case_class != CaseClass214::Empty) {
        if (facility.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = facility.temperature_milli_c;
        if (facility.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = facility.temperature_milli_c;
      }
      action =
          std::string("settled placeholder case_class "
                      "definition for node ") +
          node.id + " in " + facility.id +
          " (hearing_readiness_share_milli_permille " +
          std::to_string(
              node.hearing_readiness_share_milli_permille) +
          " was " + std::to_string(was_hearing_readiness_share) +
          ", temp window " +
          std::to_string(node.temp_min_milli_c) + ".." +
          std::to_string(node.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state214(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count214(candidate) >= diagnostics.size())
    return detail::err214(
        "HealNotReducing",
        std::string(diagnostic_kind_name214(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name214(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_hearing_scheduling214() {
  return detail::err214(
      "RuntimeSchedulingDispatchRefused",
      "authored_only=true:runtime_hearing_scheduling=NOT_DONE");
}
inline std::string claim_hearing_simulation214() {
  return detail::err214(
      "HearingSimulationRefused",
      "authored_only=true:hearing_simulation=NOT_DONE");
}
inline std::string claim_persistence214() {
  return detail::err214("PersistenceRefused",
                        "serialize214=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window214() {
  return detail::err214("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe214(const State214& state) {
  const Summary214 summary = summary214(state);
  return "Court214 facilities=" +
         std::to_string(summary.facility_count) + " distinct=" +
         std::to_string(summary.distinct_facility_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_hearing_demand_milli_units=" +
         std::to_string(
             summary.total_daily_hearing_demand_milli_units) +
         " mean_daily_hearing_demand_milli_units=" +
         std::to_string(
             summary.mean_daily_hearing_demand_milli_units) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " case_banks=" +
         std::to_string(summary.case_bank_count) +
         " mean_hearing_stage_milli=" +
         std::to_string(summary.mean_hearing_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_hearing_scheduling=NOT_DONE "
         "hearing_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe214 {
  bool drawn = false;
  std::string title;
  std::vector<FacilityRow214> facility_rows;
  std::vector<LinkRow214> link_rows;
  std::vector<NodeRow214> node_rows;
  std::vector<Diagnostic214> diagnostics;
  Summary214 summary;
  std::size_t facility_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_hearing_demand_milli_units = 0;
  std::int64_t mean_daily_hearing_demand_milli_units = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t courtroom_bank_count = 0;
  std::int64_t mean_hearing_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult214 {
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
inline void apply_edit214(State214* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text214(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_facility_id214(
    const State214& state, const std::string& base) {
  if (state.find_facility(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_facility(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note214(
    const FacilityEvaluation214& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateFacilityId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult214 render_section214(
    State214* state, Probe214* probe = nullptr) {
  SectionResult214 result;
  Probe214 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe214();
  if (state == nullptr) {
    result.error = detail::err214("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Court facilities (214)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Court facilities (214)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "enwindow157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174/rail175/airport176/basestation177/waterworks178/firerescue179/hospital180/school181/police182/tourism183/retail185/food186/hotel187/office188/residential189/factory190/powerplant191/recycling192/park193/cemetery194/worship195/theatre196/library197/museum198/zoo199/amusement200/cinema201/fitness202/beauty203/pet204/autorepair205/fuelstation206/parking207/transit209/taxi210/courier211/bank212/civic213; authored_only, "
      "runtime hearing/case scheduling NOT_DONE, "
      "hearing simulation NOT_DONE, real "
      "window/click/GPU NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##214"))
    detail::apply_edit214(
        state, load_demo214(state),
        "loaded authored demo (11 facility rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or energized)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##214"))
    detail::apply_edit214(state, clear214(state),
                          "cleared to no facility "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##214")) {
    std::string healed;
    const std::string error = heal_first214(state, &healed);
    detail::apply_edit214(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add SupremeCourt Facility##214")) {
    const std::string id =
        detail::unique_facility_id214(*state, "supreme_court");
    Facility214 facility = make_facility214(
        id, id, FacilityKind214::SupremeCourt, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    facility.nodes.push_back(make_node214(
        "self_service_kiosk_node", "SelfServiceKiosk", NodeKind214::SelfServiceKiosk,
        -12000000, 0, 10000, 5000000, 4000000));
    facility.nodes.push_back(make_node214(
        "hearing_lane_node", "HearingLane", NodeKind214::HearingLane,
        0, 0, 10000, 6000000, 0));
    facility.nodes.push_back(make_node214(
        "courtroom_bank", "CourtroomBank", NodeKind214::CourtroomBank, 10000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node214(
        "case_bank_node", "CaseBank", NodeKind214::CaseBank, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    facility.links.push_back(make_link214(
        "inbound_resource", "Inbound resource route", LinkKind214::CaseRoute,
        ChannelClass214::OnDemandHearing, "self_service_kiosk_node", "hearing_lane_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link214(
        "courtroom_bank_feed", "CourtroomBank feed", LinkKind214::GuidanceRoute,
        ChannelClass214::OnDemandHearing, "hearing_lane_node", "courtroom_bank", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link214(
        "case_bank_tie", "CaseBank connector", LinkKind214::Connector,
        ChannelClass214::DocumentVehicle, "hearing_lane_node", "case_bank_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit214(
        state, add_facility214(state, facility),
        "added supreme_court facility " + id +
            " (self_service_kiosk/hearing_lane/courtroom_bank/case_bank nodes, "
            "case_route/guidance_route/connector links)");
  }

  const std::vector<FacilityRow214> facility_rows =
      facility_rows214(*state);
  const std::vector<LinkRow214> link_rows =
      link_rows214(*state);
  const std::vector<NodeRow214> node_rows =
      node_rows214(*state);
  const std::vector<Diagnostic214> diagnostics =
      diagnostics214(*state);
  const Summary214 summary = summary214(*state);
  probe->facility_rows = facility_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->facility_count = summary.facility_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_hearing_demand_milli_units =
      summary.total_daily_hearing_demand_milli_units;
  probe->mean_daily_hearing_demand_milli_units =
      summary.mean_daily_hearing_demand_milli_units;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->courtroom_bank_count = summary.courtroom_bank_count;
  probe->mean_hearing_stage_milli =
      summary.mean_hearing_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu facility definitions (%zu distinct, known "
      "total daily hearing demand %lld milli units, mean "
      "daily hearing demand %lld, total site area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu case-bank nodes, mean readiness stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu facility, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.facility_count, summary.distinct_facility_count,
      static_cast<long long>(
          summary.total_daily_hearing_demand_milli_units),
      static_cast<long long>(
          summary.mean_daily_hearing_demand_milli_units),
      static_cast<long long>(summary.total_site_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_facility_count, summary.node_count,
      summary.case_bank_count,
      static_cast<long long>(
          summary.mean_hearing_stage_milli),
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
            "##court214_connectivity", ImVec2(0.0f, canvas_h),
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
        const Facility214& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation214 evaluation =
            evaluate_facility214(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, operational_power %lld)",
            facility.id.c_str(),
            facility_kind_name214(facility.kind),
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
                        IM_COL32(250, 212, 90, 255), 2.0f);
        }
        draw->AddRect(bar_min, bar_max, IM_COL32(20, 22, 28, 255),
                      0.0f, 0, 1.0f);
        std::string note_text;
        if (duplicate || evaluation.withheld) {
          note_text =
              detail::withheld_note214(evaluation, duplicate);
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
              " case-bank nodes, mean readiness stage " +
              std::to_string(
                  evaluation.mean_hearing_stage_milli);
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
            "##court214_links", ImVec2(0.0f, canvas_h), true,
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
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 212, 90, 255),
          IM_COL32(90, 192, 230, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility214& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation214 evaluation =
            evaluate_facility214(*state, facility.id);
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
          for (const Link214* link :
               distinct_links214(facility)) {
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
              detail::withheld_note214(evaluation, duplicate);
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
        "(case_route orange, guidance_route yellow, "
        "connector blue, hearing_trunk grey, "
        "archive_route purple, access_route red); "
        "withheld facilities are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic214& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!facility_rows.empty() &&
      ImGui::BeginTable("##court214_facilities_table", 7,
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
                            214.0f);
    ImGui::TableSetupColumn("Connectivity",
                            ImGuiTableColumnFlags_WidthFixed,
                            192.0f);
    ImGui::TableSetupColumn("Nodes / links",
                            ImGuiTableColumnFlags_WidthFixed,
                            150.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const FacilityRow214& row : facility_rows) {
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
              row.daily_hearing_demand_milli_units));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text214(row.status);
      ++result.facility_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##court214_links_table", 7,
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
    ImGui::TableSetupColumn("Hearing / resource flow",
                            ImGuiTableColumnFlags_WidthFixed,
                            230.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LinkRow214& row : link_rows) {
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
          static_cast<long long>(row.hearing_radius_milli_km),
          static_cast<long long>(row.scheduling_flow_milli_units_day));
      ImGui::TableSetColumnIndex(6);
      detail::status_text214(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Route-court table: authored case-class definitions
  // (case_class, hearing stage, hearing readiness share, congestion /
  // judge need, temperature window) per case_class
  // node; empty nodes are in the node rows.
  {
    std::size_t case_class_rows = 0;
    for (const NodeRow214& row : node_rows)
      if (row.kind == "case_bank") ++case_class_rows;
    if (case_class_rows > 0 &&
        ImGui::BeginTable("##court214_case_banks_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Facility",
                              ImGuiTableColumnFlags_WidthFixed,
                              192.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("CaseClass",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / hearing readiness share",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Hearing / judge need",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Temp courtroom",
                              ImGuiTableColumnFlags_WidthFixed,
                              200.0f);
      ImGui::TableSetupColumn("Kind",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Status",
                              ImGuiTableColumnFlags_WidthStretch);
      ImGui::TableHeadersRow();
      for (const NodeRow214& row : node_rows) {
        if (row.kind != "case_bank") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.facility_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.case_class.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.hearing_stage_milli),
            static_cast<long long>(
                row.hearing_readiness_share_milli_permille));
        ImGui::TableSetColumnIndex(4);
        ImGui::Text(
            "%lld milli units/day, %lld milli h/day",
            static_cast<long long>(
                row.scheduling_need_milli_units_day),
            static_cast<long long>(
                row.judge_need_milli_units_day));
        ImGui::TableSetColumnIndex(5);
        ImGui::Text(
            "%lld..%lld milli C",
            static_cast<long long>(row.temp_min_milli_c),
            static_cast<long long>(row.temp_max_milli_c));
        ImGui::TableSetColumnIndex(6);
        ImGui::TextUnformatted(row.kind.c_str());
        ImGui::TableSetColumnIndex(7);
        detail::status_text214(row.status);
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
  probe->footer = describe214(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::court214
