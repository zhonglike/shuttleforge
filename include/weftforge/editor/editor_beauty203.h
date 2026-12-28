#pragma once

// Shuttleforge editor, 203rd cut B group
// (2026-12-28): editor beauty / personal-care
// upgrade (beauty facility network definitions, node table with
// authored station-class definitions, route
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
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section and the firerescue179 fire/rescue section and the hospital180 hospital section and the school181 school section and the police182 police section and the tourism183 tourism section, the retail185 retail section, the food186 food section and the hotel187 hotel section, the office188 office section and the residential189 residential section and the factory190 factory section and the powerplant191 powerplant section and the recycling192 recycling section and the park193 park section, the cemetery194 cemetery section, the worship195 worship section and the theatre196 theatre section and the library197 library section and the museum198 museum section, the zoo199 zoo section and the amusement200 amusement section and the cinema201 cinema section and the fitness202 fitness section), not a new panel: beauty facilities
// carry what the ecology / agriculture
// / fisheries / mining / logistics / port
// sections author, so the beauty facility definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a beauty facility; no node table, no station-class
// definition, no route link and no
// resource balance exists in the editor):
//   - facility definitions: id / name / kind
//     (beauty_salon, barbershop, nail_studio,
//     spa_center, skin_clinic, massage_center,
//     makeup_studio or wellness_salon) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- catchment span in
//     milli km [100, 1000000], site area
//     in milli m2 [1, 400000000000],
//     operational power in milli kW [0, 300000],
//     daily client demand and authored daily service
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
//     facility_kind_range203: a spa_center
//     authors catchment span at least 10000 milli km
//     (10 km) and operational power at least
//     30000 milli kW, a nail_studio catchment span at
//     most 35000 milli km (35 km nail_studio
//     window) and at least ten percent availability
//     share, a wellness_salon ambient at most
//     5 deg C (cold wellness-salon window), a beauty_salon catchment span at
//     least 110000 milli km (110 km)), else
//     FacilityKindConflict. Authored resource must
//     conserve exactly: resource inbound equals
//     resource outbound plus resource losses, else
//     ResourceImbalance; authored daily client
//     demand over the authored daily service
//     capacity is CapacityExceeded;
//   - a node table per facility: node id, name,
//     kind (welcome_lounge / checkin_gate / changing_gallery /
//     treatment_aisle / appointment_queue / supply_dock /
//     appointment_bank / station_bank), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], service_readiness_share
//     in milli permille [100, 1000000], scheduling
//     capacity in milli units/day [0, 1000000000],
//     signed net resource flow in milli units/day
//     [-1000000000, 1000000000] (positive =
//     supply_dock supply or station_bank release,
//     negative = appointment_bank draw or station_bank
//     filling), operating station and station capacity
//     in milli units [0, 1000000000000], and an
//     authored station-class definition: station_class (empty /
//     hair_station / private_treatment / nail_station / facial_station / group_treatment
//     / accessible_station / reserve_station), station stage in
//     milli stages [0, 5000] (1000 installed, 2000
//     arranged, 3000 ready, 4000 in service, 5000
//     complete), scheduling need in milli
//     units/day [0, 20000], therapist need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only an station_bank or
//     appointment_bank authors a non-empty station class (with stage at least 1000
//     and positive service / therapist need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. An station_class
//     node whose service_readiness_share is below twenty
//     milli permille per milli units/day of service
//     need is CongestionRisk; operating station above
//     900 permille of station capacity
//     (private_treatment station_class and makeup_studio facilities
//     exempt) is StationSaturationRisk; an inverted temperature
//     window, or facility ambient temperature
//     outside the station-class window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; an checkin_gate with degree
//     above one or a welcome_lounge with degree below
//     two is TopologyConflict. Net resource flow must
//     agree with the node kind (a supply_dock
//     never authors negative net resource flow, a
//     appointment_bank never positive, welcome_lounge /
//     checkin_gate / changing_gallery / treatment_aisle /
//     appointment_queue author exactly zero, a
//     station_bank may fill or release), else
//     TopologyConflict; net resource flow beyond the
//     authored scheduling capacity is
//     CapacityExceeded. Only an station_bank may
//     author operating station or station capacity,
//     operating station over station capacity is
//     CapacityExceeded, and an station_bank flowing
//     with no station capacity is
//     TopologyConflict;
//   - a route link table per facility:
//     link id, name, kind (entry_route /
//     staff_route / connector / client_route /
//     service_route / access_route), channel_class
//     (service_vehicle / staff_shuttle / supply_van /
//     client_access / control_console / remote_monitoring), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], leg count in
//     milli legs [1000, 20000], staff capacity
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
//     facility-kind contradictions (a staff_route
//     outside a barbershop / nail_studio / skin_clinic
//     / massage_center facility, a control_console outside
//     a makeup_studio / nail_studio / skin_clinic facility
//     or a non-control_console channel_class inside a makeup_studio,
//     a spa_center link service over 30000 or a
//     wellness_salon link over 10000 milli km, a
//     makeup_studio scheduling-loss share over 40000 milli
//     permille, a fractional leg count, a
//     self-loop, a service radius under the
//     catchment span, a client_route
//     touching no changing_gallery node, a service_route
//     touching no treatment_aisle or appointment_queue node)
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
//     supply_dock / appointment_bank / station_bank node
//     counts, total signed net resource flow, total
//     operating station and station capacity, occupancy
//     fill in permille, mean station stage and
//     mean therapist need over station-bank / appointment-bank
//     authoring nodes, total station scheduling need, total link length,
//     mean service radius, total link resource flow
//     and scheduling capacity, resource balance residual,
//     demand ratio in permille (daily client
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
//     authored-data arithmetic, not a beauty / staff or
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
//     operating station),
//     congestion risk, station_saturation and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed link;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize203).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; facility kind and
//     every facility parameter are authored
//     atomically, a node kind, station-class definition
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
// Honest limits: runtime beauty/appointment scheduling
// NOT_DONE (nothing here schedules an appointment,
// moves a station class, advances a station stage or
// touches a solver),
// beauty simulation NOT_DONE (no resource
// moves over time, no operating station fill or
// release, no service_readiness_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize203 is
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

namespace wf::editor::beauty203 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeBeautyAppointmentSchedulingDone = false;
inline constexpr bool kBeautySimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredFacilityOnly = true;
inline constexpr std::size_t kAppPanelCount203 = 68;
inline constexpr std::size_t kI18nEntryCount203 = 114;
inline constexpr std::size_t kCjkMergeCount203 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxFacilitys203 = 256;
inline constexpr std::size_t kMaxNodesPerFacility203 = 1024;
inline constexpr std::size_t kMaxLinksPerFacility203 = 2048;
inline constexpr std::size_t kMaxIdLength203 = 64;
inline constexpr std::size_t kMaxNodeIdLength203 = 48;
inline constexpr std::size_t kMaxNameLength203 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinServiceSpanMilliKm203 = 100;
inline constexpr std::int64_t kMaxServiceSpanMilliKm203 =
    1000000;
inline constexpr std::int64_t kMaxSiteAreaMilliM2200 =
    400000000000LL;
inline constexpr std::int64_t kMaxOperatingPowerMilliKw203 = 300000;
inline constexpr std::int64_t kMaxDailyClientMilliUnits203 =
    2000000000000LL;
inline constexpr std::int64_t kMaxStationClassMilliUnitsDay203 =
    2000000000000LL;
inline constexpr std::int64_t kMaxAvailabilityShareMilliPermille203 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC203 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC203 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM203 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliUnitsDay203 =
    1000000000;
inline constexpr std::int64_t kMaxNetResourceFlowMilliUnitsDay203 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm203 = 10000000;
inline constexpr std::int64_t kMinLegCountMilli203 = 1000;
inline constexpr std::int64_t kMaxLegCountMilli203 = 20000;
inline constexpr std::int64_t kMinShiftCapacityMilliPersons203 = 1000;
inline constexpr std::int64_t kMaxShiftCapacityMilliPersons203 = 200000;
inline constexpr std::int64_t kMaxServiceRadiusMilliDm203 =
    1000000;
inline constexpr std::int64_t kMaxSchedulingLossShareMilliPermille203 = 200000;
inline constexpr std::int64_t kMaxLinkFlowMilliUnitsDay203 =
    1000000000;
inline constexpr std::int64_t kMaxSchedulingLossMilliUnitsDay203 = 1000000000;
inline constexpr std::int64_t
    kMaxHousedStationMilliUnits203 = 1000000000000LL;
inline constexpr std::int64_t kMaxSpaCenterServiceRadiusMilliDm203 = 30000;
inline constexpr std::int64_t kMaxWellnessSalonServiceRadiusMilliDm203 =
    10000;
inline constexpr std::int64_t kMaxMakeupStudioSchedulingLossShareMilliPermille203 =
    40000;
inline constexpr std::int64_t kMinServiceReadinessShareMilliPermille203 = 100;
inline constexpr std::int64_t kMaxServiceReadinessShareMilliPermille203 =
    1000000;
inline constexpr std::int64_t kMaxStationStageMilli203 = 5000;
inline constexpr std::int64_t kMaxSchedulingNeedMilliUnitsDay203 = 20000;
inline constexpr std::int64_t kMaxTherapistNeedMilliUnitsDay203 = 24000;
// Low-grade threshold: service readiness share (milli
// permille) below this factor times the station_class
// scheduling need (milli units/day) is CongestionRisk.
inline constexpr std::int64_t kCongestionPerSchedulingNeed203 = 20;
inline constexpr std::int64_t
    kStationSaturationOccupancyPermille203 = 900;

enum class FacilityKind203 {
  BeautySalon,
  Barbershop,
  NailStudio,
  SpaCenter,
  SkinClinic,
  MassageCenter,
  MakeupStudio,
  WellnessSalon,
};

inline const char* facility_kind_name203(FacilityKind203 facility_kind) {
  switch (facility_kind) {
    case FacilityKind203::BeautySalon: return "beauty_salon";
    case FacilityKind203::Barbershop: return "barbershop";
    case FacilityKind203::NailStudio: return "nail_studio";
    case FacilityKind203::SpaCenter: return "spa_center";
    case FacilityKind203::SkinClinic: return "skin_clinic";
    case FacilityKind203::MassageCenter: return "massage_center";
    case FacilityKind203::MakeupStudio: return "makeup_studio";
    case FacilityKind203::WellnessSalon: return "wellness_salon";
  }
  return "beauty_salon";
}

// Window that defines a facility_kind. A facility
// authored outside its window is a
// FacilityKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct FacilityKindRange203 {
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

inline FacilityKindRange203 facility_kind_range203(
    FacilityKind203 facility_kind) {
  switch (facility_kind) {
    case FacilityKind203::BeautySalon:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case FacilityKind203::Barbershop:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case FacilityKind203::NailStudio:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case FacilityKind203::SpaCenter:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case FacilityKind203::SkinClinic:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case FacilityKind203::MassageCenter:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case FacilityKind203::MakeupStudio:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case FacilityKind203::WellnessSalon:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind203 {
  WelcomeLounge,
  CheckinGate,
  ChangingGallery,
  TreatmentAisle,
  AppointmentQueue,
  SupplyDock,
  AppointmentBank,
  StationBank,
};

inline const char* node_kind_name203(NodeKind203 kind) {
  switch (kind) {
    case NodeKind203::WelcomeLounge: return "welcome_lounge";
    case NodeKind203::CheckinGate: return "checkin_gate";
    case NodeKind203::ChangingGallery:
      return "changing_gallery";
    case NodeKind203::TreatmentAisle: return "treatment_aisle";
    case NodeKind203::AppointmentQueue: return "appointment_queue";
    case NodeKind203::SupplyDock: return "supply_dock";
    case NodeKind203::AppointmentBank: return "appointment_bank";
    case NodeKind203::StationBank: return "station_bank";
  }
  return "welcome_lounge";
}

enum class LinkKind203 {
  EntryRoute,
  StaffRoute,
  Connector,
  ClientRoute,
  ServiceRoute,
  AccessRoute,
};

inline const char* link_kind_name203(LinkKind203 kind) {
  switch (kind) {
    case LinkKind203::EntryRoute: return "entry_route";
    case LinkKind203::StaffRoute: return "staff_route";
    case LinkKind203::Connector: return "connector";
    case LinkKind203::ClientRoute:
      return "client_route";
    case LinkKind203::ServiceRoute:
      return "service_route";
    case LinkKind203::AccessRoute: return "access_route";
  }
  return "entry_route";
}

enum class ChannelClass203 {
  ServiceVehicle,
  StaffShuttle,
  SupplyVan,
  ClientAccess,
  ControlConsole,
  RemoteMonitoring,
};

inline const char* channel_class_name203(ChannelClass203 channel_class) {
  switch (channel_class) {
    case ChannelClass203::ServiceVehicle: return "service_vehicle";
    case ChannelClass203::StaffShuttle: return "staff_shuttle";
    case ChannelClass203::SupplyVan: return "supply_van";
    case ChannelClass203::ClientAccess: return "client_access";
    case ChannelClass203::ControlConsole: return "control_console";
    case ChannelClass203::RemoteMonitoring: return "remote_monitoring";
  }
  return "service_vehicle";
}

enum class StationClass203 {
  Empty,
  HairStation,
  PrivateTreatment,
  NailStation,
  FacialStation,
  GroupTreatment,
  AccessibleStation,
  ReserveStation,
};

inline const char* station_class_name203(StationClass203 station_class) {
  switch (station_class) {
    case StationClass203::Empty: return "empty";
    case StationClass203::HairStation: return "hair_station";
    case StationClass203::PrivateTreatment: return "private_treatment";
    case StationClass203::NailStation: return "nail_station";
    case StationClass203::FacialStation: return "facial_station";
    case StationClass203::GroupTreatment: return "group_treatment";
    case StationClass203::AccessibleStation: return "accessible_station";
    case StationClass203::ReserveStation: return "reserve_station";
  }
  return "empty";
}

enum class DiagnosticKind203 {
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
  StationSaturationRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name203(
    DiagnosticKind203 kind) {
  switch (kind) {
    case DiagnosticKind203::DuplicateFacilityId:
      return "DuplicateFacilityId";
    case DiagnosticKind203::EmptyFacilityName:
      return "EmptyFacilityName";
    case DiagnosticKind203::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind203::FacilityKindConflict:
      return "FacilityKindConflict";
    case DiagnosticKind203::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind203::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind203::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind203::SchedulingLossConflict:
      return "SchedulingLossConflict";
    case DiagnosticKind203::ResourceImbalance:
      return "ResourceImbalance";
    case DiagnosticKind203::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind203::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind203::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind203::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind203::CongestionRisk:
      return "CongestionRisk";
    case DiagnosticKind203::StationSaturationRisk:
      return "StationSaturationRisk";
    case DiagnosticKind203::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err203(const char* name,
                          const std::string& detail) {
  return std::string("Beauty203") + name + ":" + detail;
}
inline bool valid_id203(const std::string& id,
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
inline bool blank203(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free203(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp203(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node203 {
  std::string id;
  std::string name;
  NodeKind203 kind = NodeKind203::WelcomeLounge;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t service_readiness_share_milli_permille = 10000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  // Signed net resource flow: positive supply_dock
  // response or station_bank release, negative station_class
  // uptake or station_bank filling, zero for
  // passive node kinds.
  std::int64_t net_resource_flow_milli_units_day = 0;
  // StationBank only: operating station never above
  // station_bank capacity (CapacityExceeded).
  std::int64_t operating_stations_milli_units = 0;
  std::int64_t station_capacity_milli_units = 0;
  // Authored station-class definition. Only an station_bank
  // or appointment_bank authors a non-empty station class;
  // every other node authors empty with zero stage
  // and needs.
  StationClass203 station_class = StationClass203::Empty;
  std::int64_t station_stage_milli = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t therapist_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node203& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           service_readiness_share_milli_permille == o.service_readiness_share_milli_permille &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           net_resource_flow_milli_units_day == o.net_resource_flow_milli_units_day &&
           operating_stations_milli_units ==
               o.operating_stations_milli_units &&
           station_capacity_milli_units ==
               o.station_capacity_milli_units &&
           station_class == o.station_class &&
           station_stage_milli == o.station_stage_milli &&
           scheduling_need_milli_units_day ==
               o.scheduling_need_milli_units_day &&
           therapist_need_milli_units_day ==
               o.therapist_need_milli_units_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link203 {
  std::string id;
  std::string name;
  LinkKind203 kind = LinkKind203::EntryRoute;
  ChannelClass203 channel_class = ChannelClass203::ServiceVehicle;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t leg_count_milli = 2000;
  std::int64_t shift_capacity_milli_persons = 70000;
  std::int64_t service_radius_milli_km = 35000;
  std::int64_t scheduling_loss_share_milli_permille = 20000;
  std::int64_t scheduling_flow_milli_units_day = 1000000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  std::int64_t scheduling_loss_milli_units_day = 20000;
  bool operator==(const Link203& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           channel_class == o.channel_class && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           leg_count_milli == o.leg_count_milli &&
           shift_capacity_milli_persons == o.shift_capacity_milli_persons &&
           service_radius_milli_km == o.service_radius_milli_km &&
           scheduling_loss_share_milli_permille == o.scheduling_loss_share_milli_permille &&
           scheduling_flow_milli_units_day == o.scheduling_flow_milli_units_day &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           scheduling_loss_milli_units_day == o.scheduling_loss_milli_units_day;
  }
};

struct Facility203 {
  std::string id;
  std::string name;
  FacilityKind203 kind = FacilityKind203::Barbershop;
  std::int64_t catchment_span_milli_km = 10000;
  std::int64_t site_area_milli_m2 = 5000000;
  std::int64_t operational_power_milli_kw = 50000;
  std::int64_t daily_client_demand_milli_units = 60000000;
  // Authored daily capacity, milli units per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_service_capacity_milli_units = 120000000;
  std::int64_t resource_inbound_milli_units_day = 70000000;
  std::int64_t resource_outbound_milli_units_day = 60000000;
  std::int64_t resource_losses_milli_units_day = 10000000;
  std::int64_t availability_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node203> nodes;
  std::vector<Link203> links;
  const Node203* find_node(const std::string& node_id) const {
    for (const Node203& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link203* find_link(
      const std::string& link_id) const {
    for (const Link203& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Facility203& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           catchment_span_milli_km == o.catchment_span_milli_km &&
           site_area_milli_m2 == o.site_area_milli_m2 &&
           operational_power_milli_kw == o.operational_power_milli_kw &&
           daily_client_demand_milli_units ==
               o.daily_client_demand_milli_units &&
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

struct State203 {
  std::size_t capacity = 64;  // authored facility rows
  // Authored node / link bounds per facility.
  std::size_t max_nodes_per_facility = 128;
  std::size_t max_links_per_facility = 256;
  // Authored total-length bound per facility, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_facility = 100000000;
  std::vector<Facility203> facilities;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateFacilityId diagnostic, never used.
  const Facility203* find_facility(const std::string& id) const {
    for (const Facility203& facility : facilities)
      if (facility.id == id) return &facility;
    return nullptr;
  }
  bool operator==(const State203& o) const {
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

inline State203 make_default_state203() { return State203(); }

inline Node203 make_node203(
    const std::string& id, const std::string& name,
    NodeKind203 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t service_readiness_share_milli_permille,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t net_resource_flow_milli_units_day,
    std::int64_t operating_stations_milli_units = 0,
    std::int64_t station_capacity_milli_units = 0) {
  Node203 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.service_readiness_share_milli_permille = service_readiness_share_milli_permille;
  node.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  node.net_resource_flow_milli_units_day = net_resource_flow_milli_units_day;
  node.operating_stations_milli_units = operating_stations_milli_units;
  node.station_capacity_milli_units = station_capacity_milli_units;
  if (kind == NodeKind203::StationBank ||
      kind == NodeKind203::AppointmentBank) {
    // Standard station-class definition for a station-bank
    // or appointment-bank authoring node; set_node203
    // authors it atomically when a different station
    // class is wanted.
    node.station_class = StationClass203::HairStation;
    node.station_stage_milli = 3000;
    node.scheduling_need_milli_units_day = 5000;
    node.therapist_need_milli_units_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link203 make_link203(
    const std::string& id, const std::string& name,
    LinkKind203 kind, ChannelClass203 channel_class,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t leg_count_milli, std::int64_t shift_capacity_milli_persons,
    std::int64_t service_radius_milli_km,
    std::int64_t scheduling_loss_share_milli_permille,
    std::int64_t scheduling_flow_milli_units_day,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t scheduling_loss_milli_units_day) {
  Link203 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.channel_class = channel_class;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.leg_count_milli = leg_count_milli;
  link.shift_capacity_milli_persons = shift_capacity_milli_persons;
  link.service_radius_milli_km = service_radius_milli_km;
  link.scheduling_loss_share_milli_permille = scheduling_loss_share_milli_permille;
  link.scheduling_flow_milli_units_day = scheduling_flow_milli_units_day;
  link.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  link.scheduling_loss_milli_units_day = scheduling_loss_milli_units_day;
  return link;
}

inline Facility203 make_facility203(
    const std::string& id, const std::string& name,
    FacilityKind203 kind, std::int64_t catchment_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t operational_power_milli_kw,
    std::int64_t daily_client_demand_milli_units,
    std::int64_t daily_service_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Facility203 facility;
  facility.id = id;
  facility.name = name;
  facility.kind = kind;
  facility.catchment_span_milli_km = catchment_span_milli_km;
  facility.site_area_milli_m2 = site_area_milli_m2;
  facility.operational_power_milli_kw = operational_power_milli_kw;
  facility.daily_client_demand_milli_units =
      daily_client_demand_milli_units;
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
inline std::vector<const Node203*> distinct_nodes203(
    const Facility203& facility) {
  std::vector<const Node203*> out;
  std::set<std::string> seen;
  for (const Node203& node : facility.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link203*> distinct_links203(
    const Facility203& facility) {
  std::vector<const Link203*> out;
  std::set<std::string> seen;
  for (const Link203& link : facility.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree203(const Facility203& facility,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node203* node : distinct_nodes203(facility))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link203* link :
       distinct_links203(facility)) {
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
inline std::size_t component_count203(
    const Facility203& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node203* node : distinct_nodes203(facility))
    node_ids.insert(node->id);
  for (const Link203* link :
       distinct_links203(facility)) {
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

inline std::size_t node_kind_count203(const Facility203& facility,
                                      NodeKind203 kind) {
  std::size_t count = 0;
  for (const Node203* node : distinct_nodes203(facility))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count203(
    const Facility203& facility, LinkKind203 kind) {
  std::size_t count = 0;
  for (const Link203* link :
       distinct_links203(facility))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count203(
    const Facility203& facility) {
  std::set<int> seen;
  for (const Node203* node : distinct_nodes203(facility))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count203(
    const Facility203& facility) {
  std::set<int> seen;
  for (const Link203* link :
       distinct_links203(facility))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_channel_class_count203(
    const Facility203& facility) {
  std::set<int> seen;
  for (const Link203* link :
       distinct_links203(facility))
    seen.insert(static_cast<int>(link->channel_class));
  return seen.size();
}

inline std::int64_t total_length203(
    const Facility203& facility) {
  std::int64_t total = 0;
  for (const Link203* link :
       distinct_links203(facility))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_scheduling_flow203(
    const Facility203& facility) {
  std::int64_t total = 0;
  for (const Link203* link :
       distinct_links203(facility))
    total += link->scheduling_flow_milli_units_day;
  return total;
}

inline std::int64_t total_link_scheduling_capacity203(
    const Facility203& facility) {
  std::int64_t total = 0;
  for (const Link203* link :
       distinct_links203(facility))
    total += link->scheduling_capacity_milli_units_day;
  return total;
}

// Mean link service radius, milli km; zero with
// no links.
inline std::int64_t mean_service_radius203(
    const Facility203& facility) {
  const std::size_t count = distinct_links203(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link203* link :
       distinct_links203(facility))
    total += link->service_radius_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_leg_count203(
    const Facility203& facility) {
  const std::size_t count = distinct_links203(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link203* link :
       distinct_links203(facility))
    total += link->leg_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// StationClass inbound minus resource outbound minus resource losses
// losses,
// milli units per day; zero is exact authored
// resource conservation.
inline std::int64_t resource_residual203(
    const Facility203& facility) {
  return facility.resource_inbound_milli_units_day -
         facility.resource_outbound_milli_units_day -
         facility.resource_losses_milli_units_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille203(
    const Facility203& facility) {
  if (facility.daily_service_capacity_milli_units <= 0) return 0;
  return facility.daily_client_demand_milli_units * 1000 /
         facility.daily_service_capacity_milli_units;
}

// Authored scheduling_loss at the authored welcome_lounge and scheduling_loss
// share, milli units/day: scheduling_flow_milli_units_day *
// scheduling_loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored scheduling_loss is returned so no
// scheduling_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_scheduling_loss203(const Link203& link) {
  if (link.scheduling_flow_milli_units_day < 0 ||
      link.scheduling_flow_milli_units_day > kMaxLinkFlowMilliUnitsDay203 ||
      link.scheduling_loss_share_milli_permille < 0 ||
      link.scheduling_loss_share_milli_permille >
          kMaxSchedulingLossShareMilliPermille203)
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
inline std::int64_t connectivity_permille203(
    const Facility203& facility) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links203(facility).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count203(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count203(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_channel_class_count203(facility)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count203(facility);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille203(
    const Facility203& facility) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille203(facility) / 2);
  const std::int64_t score =
      connectivity_permille203(facility) - penalty;
  return score < 0 ? 0 : score;
}

// Mean station stage over distinct station-bank /
// appointment-bank authoring nodes, milli stages; zero
// with no authoring node.
inline std::int64_t mean_station_stage203(
    const Facility203& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node203* node : distinct_nodes203(facility))
    if (node->kind == NodeKind203::StationBank ||
        node->kind == NodeKind203::AppointmentBank) {
      total += node->station_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock scheduling need over distinct
// station-bank / appointment-bank authoring nodes, milli
// units/day.
inline std::int64_t total_scheduling_need203(
    const Facility203& facility) {
  std::int64_t total = 0;
  for (const Node203* node : distinct_nodes203(facility))
    if (node->kind == NodeKind203::StationBank ||
        node->kind == NodeKind203::AppointmentBank)
      total += node->scheduling_need_milli_units_day;
  return total;
}

// Mean therapist need over distinct station-bank /
// appointment-bank authoring nodes, milli units/day;
// zero with no authoring node.
inline std::int64_t mean_therapist_need203(
    const Facility203& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node203* node : distinct_nodes203(facility))
    if (node->kind == NodeKind203::StationBank ||
        node->kind == NodeKind203::AppointmentBank) {
      total += node->therapist_need_milli_units_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state203(const State203& state) {
  if (!state.authored_only)
    return detail::err203("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxFacilitys203)
    return detail::err203(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_facility < 1 ||
      state.max_nodes_per_facility > kMaxNodesPerFacility203)
    return detail::err203(
        "MaxNodesInvalid",
        "max_nodes_per_facility=" +
            std::to_string(state.max_nodes_per_facility));
  if (state.max_links_per_facility < 1 ||
      state.max_links_per_facility >
          kMaxLinksPerFacility203)
    return detail::err203(
        "MaxLinksInvalid",
        "max_links_per_facility=" +
            std::to_string(state.max_links_per_facility));
  if (state.max_total_length_per_facility < 1 ||
      state.max_total_length_per_facility > 4000000000000LL)
    return detail::err203(
        "MaxTotalLengthInvalid",
        "max_total_length_per_facility=" +
            std::to_string(state.max_total_length_per_facility));
  if (state.facilities.size() > kMaxFacilitys203)
    return detail::err203(
        "FacilityCountOverCap",
        "count=" + std::to_string(state.facilities.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Facility203& facility : state.facilities) {
    if (!detail::valid_id203(facility.id, kMaxIdLength203))
      return detail::err203("FacilityIdInvalid",
                            "id=" + facility.id);
    if (facility.name.size() > kMaxNameLength203 ||
        !detail::control_free203(facility.name))
      return detail::err203("FacilityNameInvalid",
                            "id=" + facility.id);
    if (!wide(facility.catchment_span_milli_km) ||
        !wide(facility.site_area_milli_m2) ||
        !wide(facility.operational_power_milli_kw) ||
        !wide(facility.daily_client_demand_milli_units) ||
        !wide(facility.daily_service_capacity_milli_units) ||
        !wide(facility.resource_inbound_milli_units_day) ||
        !wide(facility.resource_outbound_milli_units_day) ||
        !wide(facility.resource_losses_milli_units_day) ||
        !wide(facility.availability_share_milli_permille) ||
        !wide(facility.temperature_milli_c))
      return detail::err203("FacilityParameterInvalid",
                            "id=" + facility.id);
    if (facility.nodes.size() > kMaxNodesPerFacility203)
      return detail::err203(
          "NodeCountOverCap",
          "id=" + facility.id +
              ":count=" + std::to_string(facility.nodes.size()));
    for (const Node203& node : facility.nodes) {
      if (!detail::valid_id203(node.id, kMaxNodeIdLength203))
        return detail::err203(
            "NodeIdInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength203 ||
          !detail::control_free203(node.name))
        return detail::err203(
            "NodeNameInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.service_readiness_share_milli_permille) ||
          !wide(node.scheduling_capacity_milli_units_day) ||
          !wide(node.net_resource_flow_milli_units_day) ||
          !wide(node.operating_stations_milli_units) ||
          !wide(node.station_capacity_milli_units) ||
          !wide(node.station_stage_milli) ||
          !wide(node.scheduling_need_milli_units_day) ||
          !wide(node.therapist_need_milli_units_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err203(
            "NodeParameterInvalid",
            "facility=" + facility.id + ":node=" + node.id);
    }
    if (facility.links.size() > kMaxLinksPerFacility203)
      return detail::err203(
          "LinkCountOverCap",
          "id=" + facility.id + ":count=" +
              std::to_string(facility.links.size()));
    for (const Link203& link : facility.links) {
      if (!detail::valid_id203(link.id, kMaxNodeIdLength203))
        return detail::err203(
            "LinkIdInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength203 ||
          !detail::control_free203(link.name))
        return detail::err203(
            "LinkNameInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (!detail::valid_id203(link.from_node,
                               kMaxNodeIdLength203) ||
          !detail::valid_id203(link.to_node,
                               kMaxNodeIdLength203))
        return detail::err203(
            "LinkNodeInvalid",
            "facility=" + facility.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.leg_count_milli) ||
          !wide(link.shift_capacity_milli_persons) ||
          !wide(link.service_radius_milli_km) ||
          !wide(link.scheduling_loss_share_milli_permille) ||
          !wide(link.scheduling_flow_milli_units_day) ||
          !wide(link.scheduling_capacity_milli_units_day) ||
          !wide(link.scheduling_loss_milli_units_day))
        return detail::err203(
            "LinkParameterInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic203 {
  DiagnosticKind203 kind =
      DiagnosticKind203::ParameterOutOfRange;
  std::string entity;     // facility / node / link / facilities
  std::string subject;    // facility id (or facilities)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // facility row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic203 make_diagnostic203(
    DiagnosticKind203 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic203 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err203(diagnostic_kind_name203(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain203 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain203> facility_domains203(
    const Facility203& facility) {
  std::vector<ParamDomain203> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain203 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("catchment_span_milli_km", facility.catchment_span_milli_km,
      kMinServiceSpanMilliKm203, kMaxServiceSpanMilliKm203);
  add("site_area_milli_m2", facility.site_area_milli_m2,
      1, kMaxSiteAreaMilliM2200);
  add("operational_power_milli_kw", facility.operational_power_milli_kw,
      0, kMaxOperatingPowerMilliKw203);
  add("daily_client_demand_milli_units",
      facility.daily_client_demand_milli_units, 0,
      kMaxDailyClientMilliUnits203);
  add("daily_service_capacity_milli_units",
      facility.daily_service_capacity_milli_units, 0,
      kMaxDailyClientMilliUnits203);
  add("resource_inbound_milli_units_day",
      facility.resource_inbound_milli_units_day, 0,
      kMaxStationClassMilliUnitsDay203);
  add("resource_outbound_milli_units_day",
      facility.resource_outbound_milli_units_day, 0, kMaxStationClassMilliUnitsDay203);
  add("resource_losses_milli_units_day",
      facility.resource_losses_milli_units_day, 0,
      kMaxStationClassMilliUnitsDay203);
  add("availability_share_milli_permille",
      facility.availability_share_milli_permille, 0,
      kMaxAvailabilityShareMilliPermille203);
  add("temperature_milli_c", facility.temperature_milli_c,
      kMinTemperatureMilliC203, kMaxTemperatureMilliC203);
  return domains;
}
inline std::vector<ParamDomain203> node_domains203(
    const Node203& node) {
  std::vector<ParamDomain203> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain203 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM203,
      kMaxCoordinateMilliM203);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM203,
      kMaxCoordinateMilliM203);
  add("service_readiness_share_milli_permille",
      node.service_readiness_share_milli_permille,
      kMinServiceReadinessShareMilliPermille203,
      kMaxServiceReadinessShareMilliPermille203);
  add("scheduling_capacity_milli_units_day", node.scheduling_capacity_milli_units_day,
      0, kMaxNodeLineCapacityMilliUnitsDay203);
  add("net_resource_flow_milli_units_day", node.net_resource_flow_milli_units_day,
      -kMaxNetResourceFlowMilliUnitsDay203, kMaxNetResourceFlowMilliUnitsDay203);
  add("operating_stations_milli_units", node.operating_stations_milli_units,
      0, kMaxHousedStationMilliUnits203);
  add("station_capacity_milli_units",
      node.station_capacity_milli_units, 0,
      kMaxHousedStationMilliUnits203);
  add("station_stage_milli", node.station_stage_milli, 0,
      kMaxStationStageMilli203);
  add("scheduling_need_milli_units_day",
      node.scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay203);
  add("therapist_need_milli_units_day",
      node.therapist_need_milli_units_day, 0,
      kMaxTherapistNeedMilliUnitsDay203);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC203, kMaxTemperatureMilliC203);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC203, kMaxTemperatureMilliC203);
  return domains;
}
inline std::vector<ParamDomain203> link_domains203(
    const Link203& link) {
  std::vector<ParamDomain203> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain203 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm203);
  add("leg_count_milli", link.leg_count_milli,
      kMinLegCountMilli203, kMaxLegCountMilli203);
  add("shift_capacity_milli_persons", link.shift_capacity_milli_persons, kMinShiftCapacityMilliPersons203,
      kMaxShiftCapacityMilliPersons203);
  add("service_radius_milli_km", link.service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm203);
  add("scheduling_loss_share_milli_permille",
      link.scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille203);
  add("scheduling_flow_milli_units_day", link.scheduling_flow_milli_units_day, 0,
      kMaxLinkFlowMilliUnitsDay203);
  add("scheduling_capacity_milli_units_day",
      link.scheduling_capacity_milli_units_day, 0,
      kMaxLinkFlowMilliUnitsDay203);
  add("scheduling_loss_milli_units_day", link.scheduling_loss_milli_units_day, 0,
      kMaxSchedulingLossMilliUnitsDay203);
  return domains;
}
// First facility_kind rule the facility breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string facility_kind_conflict203(
    const Facility203& facility, std::string* field) {
  const FacilityKindRange203 range =
      facility_kind_range203(facility.kind);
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
inline std::string link_conflict203(
    const Facility203& facility, const Link203& link,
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
  if (link.kind == LinkKind203::StaffRoute &&
      facility.kind != FacilityKind203::Barbershop &&
      facility.kind != FacilityKind203::NailStudio &&
      facility.kind != FacilityKind203::SkinClinic &&
      facility.kind != FacilityKind203::MassageCenter)
    return conflict(
        "kind",
        std::string("kind=staff_route:facility_kind=") +
            facility_kind_name203(facility.kind) +
            ":expected=barbershop_or_nail_studio_or_"
            "skin_clinic_or_massage_center");
  if (link.channel_class == ChannelClass203::ControlConsole &&
      facility.kind != FacilityKind203::MakeupStudio &&
      facility.kind != FacilityKind203::NailStudio &&
      facility.kind != FacilityKind203::SkinClinic)
    return conflict(
        "channel_class",
        std::string("channel_class=control_console:facility_kind=") +
            facility_kind_name203(facility.kind) +
            ":expected=makeup_studio_or_nail_studio_or_"
            "skin_clinic");
  if (facility.kind == FacilityKind203::MakeupStudio &&
      link.channel_class != ChannelClass203::ControlConsole)
    return conflict(
        "channel_class",
        std::string("channel_class=") +
            channel_class_name203(link.channel_class) +
            ":facility_kind=makeup_studio:expected=control_console");
  if (facility.kind == FacilityKind203::SpaCenter &&
      link.service_radius_milli_km >
          kMaxSpaCenterServiceRadiusMilliDm203)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=spa_center:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxSpaCenterServiceRadiusMilliDm203));
  if (facility.kind == FacilityKind203::WellnessSalon &&
      link.service_radius_milli_km >
          kMaxWellnessSalonServiceRadiusMilliDm203)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=wellness_salon:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxWellnessSalonServiceRadiusMilliDm203));
  if (facility.kind == FacilityKind203::MakeupStudio &&
      link.scheduling_loss_share_milli_permille >
          kMaxMakeupStudioSchedulingLossShareMilliPermille203)
    return conflict(
        "scheduling_loss_share_milli_permille",
        "facility_kind=makeup_studio:scheduling_loss_share_milli_permille=" +
            std::to_string(link.scheduling_loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxMakeupStudioSchedulingLossShareMilliPermille203));
  if (link.service_radius_milli_km >= 0 &&
      link.service_radius_milli_km <
          facility.catchment_span_milli_km &&
      facility.catchment_span_milli_km >=
          kMinServiceSpanMilliKm203 &&
      facility.catchment_span_milli_km <=
          kMaxServiceSpanMilliKm203)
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
  const Node203* from = facility.find_node(link.from_node);
  const Node203* to = facility.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind203::ClientRoute &&
        from->kind != NodeKind203::ChangingGallery &&
        to->kind != NodeKind203::ChangingGallery)
      return conflict(
          "kind",
          "kind=client_route:from_kind=" +
              std::string(node_kind_name203(from->kind)) +
              ":to_kind=" + node_kind_name203(to->kind) +
              ":expected=changing_gallery_node_at_an_end");
    if (link.kind == LinkKind203::ServiceRoute &&
        from->kind != NodeKind203::TreatmentAisle &&
        from->kind != NodeKind203::AppointmentQueue &&
        to->kind != NodeKind203::TreatmentAisle &&
        to->kind != NodeKind203::AppointmentQueue)
      return conflict(
          "kind",
          "kind=service_route:from_kind=" +
              std::string(node_kind_name203(from->kind)) +
              ":to_kind=" + node_kind_name203(to->kind) +
              ":expected=treatment_aisle_or_appointment_queue_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored scheduling_loss disagrees with scheduling flow times
// scheduling-loss share; empty when it agrees within ten
// percent plus 1000 milli units/day.
inline std::string scheduling_loss_conflict203(
    const Link203& link, std::string* field) {
  const std::int64_t expected =
      expected_scheduling_loss203(link);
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
inline std::string link_signature203(
    const Link203& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name203(link.kind) + "|" +
         channel_class_name203(link.channel_class) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.leg_count_milli) + "|" +
         std::to_string(link.shift_capacity_milli_persons) + "|" +
         std::to_string(link.service_radius_milli_km) + "|" +
         std::to_string(link.scheduling_loss_share_milli_permille) + "|" +
         std::to_string(link.scheduling_flow_milli_units_day) + "|" +
         std::to_string(link.scheduling_capacity_milli_units_day) + "|" +
         std::to_string(link.scheduling_loss_milli_units_day);
}
}  // namespace detail

inline std::vector<Diagnostic203> diagnostics203(
    const State203& state) {
  std::vector<Diagnostic203> out;
  if (state.facilities.size() > state.capacity) {
    out.push_back(detail::make_diagnostic203(
        DiagnosticKind203::CapacityExceeded, "facilities",
        "facilities", "capacity", state.facilities.size(), 0,
        "facilities=" + std::to_string(state.facilities.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility203& facility = state.facilities[i];
    if (!seen_facilities.insert(facility.id).second) {
      out.push_back(detail::make_diagnostic203(
          DiagnosticKind203::DuplicateFacilityId, "facility",
          facility.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank203(facility.name)) {
      out.push_back(detail::make_diagnostic203(
          DiagnosticKind203::EmptyFacilityName, "facility",
          facility.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain203& domain :
         detail::facility_domains203(facility)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic203(
          DiagnosticKind203::ParameterOutOfRange, "facility",
          facility.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::facility_kind_conflict203(facility, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic203(
          DiagnosticKind203::FacilityKindConflict, "facility",
          facility.id, conflict_field, i, 0,
          std::string("facility_kind=") +
              facility_kind_name203(facility.kind) + ":" +
              conflict));
    }
    if (resource_residual203(facility) != 0) {
      out.push_back(detail::make_diagnostic203(
          DiagnosticKind203::ResourceImbalance, "facility",
          facility.id, "resource_inbound_milli_units_day", i, 0,
          "resource_inbound_milli_units_day=" +
              std::to_string(facility.resource_inbound_milli_units_day) +
              ":resource_outbound_milli_units_day=" +
              std::to_string(facility.resource_outbound_milli_units_day) +
              ":resource_losses_milli_units_day=" +
              std::to_string(
                  facility.resource_losses_milli_units_day) +
              ":residual=" +
              std::to_string(resource_residual203(facility)) +
              ":expected=resource_inbound_equals_outbound_plus_losses"));
    }
    if (facility.daily_client_demand_milli_units >
        facility.daily_service_capacity_milli_units) {
      out.push_back(detail::make_diagnostic203(
          DiagnosticKind203::CapacityExceeded, "facility",
          facility.id, "daily_service_capacity_milli_units", i, 0,
          "daily_client_demand_milli_units=" +
              std::to_string(
                  facility.daily_client_demand_milli_units) +
              ":daily_service_capacity_milli_units=" +
              std::to_string(
                  facility.daily_service_capacity_milli_units)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node203& node : facility.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node203& node = facility.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::DuplicateNodeId, "node",
            facility.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain203& domain :
           detail::node_domains203(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::ParameterOutOfRange, "node",
            facility.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree203(facility, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::IsolatedNode, "node", facility.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name203(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind203::CheckinGate &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=checkin_gate:degree=" +
                std::to_string(degree) +
                ":expected=checkin_gate_degree_one"));
      } else if (node.kind == NodeKind203::WelcomeLounge &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=welcome_lounge:degree=" +
                std::to_string(degree) +
                ":expected=scheduling_degree_at_least_two"));
      }
      // Net resource flow sign must agree with the node kind:
      // supply_dock >= 0, appointment_bank <= 0, passive
      // exactly 0, station_bank either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind203::SupplyDock &&
          node.kind != NodeKind203::AppointmentBank &&
          node.kind != NodeKind203::StationBank;
      if ((node.kind == NodeKind203::SupplyDock &&
           node.net_resource_flow_milli_units_day < 0) ||
          (node.kind == NodeKind203::AppointmentBank &&
           node.net_resource_flow_milli_units_day > 0) ||
          (passive && node.net_resource_flow_milli_units_day != 0)) {
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::TopologyConflict, "node",
            facility.id, node.id + ":net_resource_flow_milli_units_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name203(node.kind) +
                ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":expected=net_flow_sign_matches_kind"));
      }
      if (node.net_resource_flow_milli_units_day >
              node.scheduling_capacity_milli_units_day ||
          node.net_resource_flow_milli_units_day <
              -node.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::CapacityExceeded, "node",
            facility.id, node.id + ":scheduling_capacity_milli_units_day",
            i, s,
            "node=" + node.id + ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":scheduling_capacity_milli_units_day=" +
                std::to_string(node.scheduling_capacity_milli_units_day)));
      }
      if (node.kind != NodeKind203::StationBank &&
          (node.operating_stations_milli_units != 0 ||
           node.station_capacity_milli_units != 0)) {
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::TopologyConflict, "node",
            facility.id, node.id + ":operating_stations_milli_units",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name203(node.kind) +
                ":operating_stations_milli_units=" +
                std::to_string(node.operating_stations_milli_units) +
                ":station_capacity_milli_units=" +
                std::to_string(
                    node.station_capacity_milli_units) +
                ":expected=station_bank_node_only"));
      }
      if (node.kind == NodeKind203::StationBank &&
          node.net_resource_flow_milli_units_day != 0 &&
          node.station_capacity_milli_units == 0) {
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::TopologyConflict, "node",
            facility.id, node.id + ":station_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":kind=station_bank:net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":station_capacity_milli_units=0"
                ":expected=station_capacity_for_net_flow"));
      }
      if (node.operating_stations_milli_units >
          node.station_capacity_milli_units) {
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::CapacityExceeded, "node",
            facility.id, node.id + ":station_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":operating_stations_milli_units=" +
                std::to_string(node.operating_stations_milli_units) +
                ":station_capacity_milli_units=" +
                std::to_string(
                    node.station_capacity_milli_units)));
      }
      // StationClass definition agreement, congestion,
      // station_saturation and temperature window. Only
      // station_bank / appointment_bank author a station class.
      const bool authoring =
          node.kind == NodeKind203::StationBank ||
          node.kind == NodeKind203::AppointmentBank;
      if ((authoring && node.station_class == StationClass203::Empty) ||
          (!authoring && node.station_class != StationClass203::Empty) ||
          (authoring &&
           (node.station_stage_milli < 1000 ||
            node.scheduling_need_milli_units_day <= 0 ||
            node.therapist_need_milli_units_day <= 0)) ||
          (!authoring &&
           (node.station_stage_milli != 0 ||
            node.scheduling_need_milli_units_day != 0 ||
            node.therapist_need_milli_units_day != 0))) {
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::TopologyConflict, "node",
            facility.id, node.id + ":station_class", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name203(node.kind) +
                ":station_class=" + station_class_name203(node.station_class) +
                ":station_stage_milli=" +
                std::to_string(node.station_stage_milli) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":therapist_need_milli_units_day=" +
                std::to_string(
                    node.therapist_need_milli_units_day) +
                ":expected=station_class_definition_matches_kind"));
      }
      if (authoring && node.station_class != StationClass203::Empty &&
          node.scheduling_need_milli_units_day > 0 &&
          node.service_readiness_share_milli_permille <
              node.scheduling_need_milli_units_day *
                  kCongestionPerSchedulingNeed203) {
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::CongestionRisk, "node", facility.id,
            node.id + ":service_readiness_share_milli_permille", i, s,
            "node=" + node.id +
                ":station_class=" + station_class_name203(node.station_class) +
                ":service_readiness_share_milli_permille=" +
                std::to_string(
                    node.service_readiness_share_milli_permille) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":expected=service_readiness_share_at_least_twenty_per_"
                "scheduling_need"));
      }
      // StationSaturation: operating station above 900 permille
      // of station capacity; private_treatment station_class and
      // makeup_studio facilities are exempt.
      if (node.kind == NodeKind203::StationBank &&
          node.station_class != StationClass203::Empty &&
          node.station_class != StationClass203::PrivateTreatment &&
          facility.kind != FacilityKind203::MakeupStudio &&
          node.station_capacity_milli_units > 0 &&
          node.operating_stations_milli_units * 1000 >
              kStationSaturationOccupancyPermille203 *
                  node.station_capacity_milli_units) {
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::StationSaturationRisk, "node", facility.id,
            node.id + ":operating_stations_milli_units", i, s,
            "node=" + node.id +
                ":station_class=" + station_class_name203(node.station_class) +
                ":operating_stations_milli_units=" +
                std::to_string(node.operating_stations_milli_units) +
                ":station_capacity_milli_units=" +
                std::to_string(
                    node.station_capacity_milli_units) +
                ":expected=stored_at_most_900_permille_of_"
                "station_capacity_or_private_treatment_or_"
                "makeup_studio_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (authoring && node.station_class != StationClass203::Empty &&
           (facility.temperature_milli_c <
                node.temp_min_milli_c ||
            facility.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::TemperatureConflict, "node",
            facility.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":station_class=" + station_class_name203(node.station_class) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":facility_temperature_milli_c=" +
                std::to_string(facility.temperature_milli_c) +
                ":expected=ambient_inside_station_class_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link203& link = facility.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::DuplicateLink, "link",
            facility.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature203(link))
               .second) {
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::DuplicateLink, "link",
            facility.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain203& domain :
           detail::link_domains203(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::ParameterOutOfRange, "link",
            facility.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict203(facility, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::TopologyConflict, "link",
            facility.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::scheduling_loss_conflict203(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::SchedulingLossConflict, "link",
            facility.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.scheduling_flow_milli_units_day >
          link.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::CapacityExceeded, "link",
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
        out.push_back(detail::make_diagnostic203(
            DiagnosticKind203::DanglingNode, "link",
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
    const std::size_t components = component_count203(facility);
    if (components > 1) {
      out.push_back(detail::make_diagnostic203(
          DiagnosticKind203::DisconnectedComponent, "facility",
          facility.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (facility.nodes.size() > state.max_nodes_per_facility) {
      out.push_back(detail::make_diagnostic203(
          DiagnosticKind203::CapacityExceeded, "facility",
          facility.id, "nodes", i, facility.nodes.size(),
          "nodes=" + std::to_string(facility.nodes.size()) +
              ":max_nodes_per_facility=" +
              std::to_string(state.max_nodes_per_facility)));
    }
    if (facility.links.size() >
        state.max_links_per_facility) {
      out.push_back(detail::make_diagnostic203(
          DiagnosticKind203::CapacityExceeded, "facility",
          facility.id, "links", i, facility.links.size(),
          "links=" +
              std::to_string(facility.links.size()) +
              ":max_links_per_facility=" +
              std::to_string(state.max_links_per_facility)));
    }
    const std::int64_t total = total_length203(facility);
    if (total > state.max_total_length_per_facility) {
      out.push_back(detail::make_diagnostic203(
          DiagnosticKind203::CapacityExceeded, "facility",
          facility.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_facility=" +
              std::to_string(state.max_total_length_per_facility)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count203(const State203& state) {
  return diagnostics203(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, facility_kind conflict, welcome_lounge imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason203(
    const State203& state, const std::string& facility_id) {
  std::size_t rows = 0;
  for (const Facility203& row : state.facilities)
    if (row.id == facility_id) ++rows;
  if (rows > 1) return "DuplicateFacilityId";
  for (const Diagnostic203& diagnostic :
       diagnostics203(state)) {
    if (diagnostic.subject != facility_id) continue;
    if (diagnostic.kind == DiagnosticKind203::EmptyFacilityName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind203::DuplicateFacilityId)
      continue;
    return diagnostic_kind_name203(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct FacilityEvaluation203 {
  std::string facility_id;
  bool known = false;
  bool withheld = true;
  FacilityKind203 kind = FacilityKind203::Barbershop;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t scheduling_count = 0;
  std::size_t supply_dock_count = 0;
  std::size_t appointment_bank_count = 0;
  std::size_t station_bank_count = 0;
  std::int64_t total_net_resource_flow_milli_units_day = 0;
  std::int64_t total_operating_stations_milli_units = 0;
  std::int64_t total_station_capacity_milli_units = 0;
  std::int64_t case_fill_permille = 0;
  std::int64_t mean_station_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::int64_t mean_therapist_need_milli_units_day = 0;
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

inline FacilityEvaluation203 evaluate_facility203(
    const State203& state, const std::string& facility_id) {
  FacilityEvaluation203 evaluation;
  evaluation.facility_id = facility_id;
  const Facility203* facility = state.find_facility(facility_id);
  if (facility == nullptr) {
    evaluation.status = detail::err203(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=UnknownFacility");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = facility->kind;
  evaluation.node_count = distinct_nodes203(*facility).size();
  evaluation.link_count =
      distinct_links203(*facility).size();
  evaluation.component_count = component_count203(*facility);
  evaluation.scheduling_count =
      node_kind_count203(*facility, NodeKind203::WelcomeLounge);
  evaluation.supply_dock_count =
      node_kind_count203(*facility, NodeKind203::SupplyDock);
  evaluation.appointment_bank_count =
      node_kind_count203(*facility, NodeKind203::AppointmentBank);
  evaluation.station_bank_count =
      node_kind_count203(*facility, NodeKind203::StationBank);
  for (const Node203* node : distinct_nodes203(*facility)) {
    evaluation.total_net_resource_flow_milli_units_day +=
        node->net_resource_flow_milli_units_day;
    evaluation.total_operating_stations_milli_units +=
        node->operating_stations_milli_units;
    evaluation.total_station_capacity_milli_units +=
        node->station_capacity_milli_units;
  }
  if (evaluation.total_station_capacity_milli_units > 0)
    evaluation.case_fill_permille =
        evaluation.total_operating_stations_milli_units * 1000 /
        evaluation.total_station_capacity_milli_units;
  evaluation.mean_station_stage_milli =
      mean_station_stage203(*facility);
  evaluation.total_scheduling_need_milli_units_day =
      total_scheduling_need203(*facility);
  evaluation.mean_therapist_need_milli_units_day =
      mean_therapist_need203(*facility);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count203(*facility);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count203(*facility);
  evaluation.distinct_channel_class_count =
      distinct_channel_class_count203(*facility);
  evaluation.total_length_milli_km = total_length203(*facility);
  evaluation.total_link_scheduling_flow_milli_units_day =
      total_link_scheduling_flow203(*facility);
  evaluation.total_link_scheduling_capacity_milli_units_day =
      total_link_scheduling_capacity203(*facility);
  evaluation.mean_service_radius_milli_km =
      mean_service_radius203(*facility);
  evaluation.mean_leg_count_milli =
      mean_leg_count203(*facility);
  evaluation.resource_residual_milli_units_day =
      resource_residual203(*facility);
  evaluation.demand_ratio_permille =
      demand_ratio_permille203(*facility);
  evaluation.connectivity_permille =
      connectivity_permille203(*facility);
  evaluation.health_permille = health_permille203(*facility);
  const std::string reason =
      detail::withheld_reason203(state, facility_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err203(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct FacilityRow203 {
  std::string facility_id;
  std::string name;
  std::string kind;
  std::int64_t site_area_milli_m2 = 0;
  std::int64_t operational_power_milli_kw = 0;
  std::int64_t daily_client_demand_milli_units = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t appointment_bank_count = 0;
  std::int64_t mean_station_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<FacilityRow203> facility_rows203(
    const State203& state) {
  const std::vector<Diagnostic203> diagnostics =
      diagnostics203(state);
  std::vector<FacilityRow203> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility203& facility = state.facilities[i];
    FacilityRow203 row;
    row.facility_id = facility.id;
    row.name = facility.name;
    row.kind = facility_kind_name203(facility.kind);
    row.site_area_milli_m2 = facility.site_area_milli_m2;
    row.operational_power_milli_kw = facility.operational_power_milli_kw;
    row.daily_client_demand_milli_units =
        facility.daily_client_demand_milli_units;
    row.node_count = distinct_nodes203(facility).size();
    row.link_count = distinct_links203(facility).size();
    row.appointment_bank_count =
        node_kind_count203(facility, NodeKind203::AppointmentBank);
    row.mean_station_stage_milli =
        mean_station_stage203(facility);
    row.connectivity_permille =
        connectivity_permille203(facility);
    row.demand_ratio_permille =
        demand_ratio_permille203(facility);
    row.status = "ok";
    for (const Diagnostic203& diagnostic : diagnostics) {
      if (diagnostic.subject == facility.id &&
          diagnostic.index == i &&
          diagnostic.entity != "facilities") {
        row.status = diagnostic_kind_name203(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(facility.id).second && row.status == "ok")
      row.status = "DuplicateFacilityId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow203 {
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

inline std::vector<LinkRow203> link_rows203(
    const State203& state) {
  const std::vector<Diagnostic203> diagnostics =
      diagnostics203(state);
  std::vector<LinkRow203> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility203& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link203& link = facility.links[s];
      LinkRow203 row;
      row.facility_id = facility.id;
      row.link_id = link.id;
      row.kind = link_kind_name203(link.kind);
      row.channel_class = channel_class_name203(link.channel_class);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.service_radius_milli_km = link.service_radius_milli_km;
      row.scheduling_flow_milli_units_day = link.scheduling_flow_milli_units_day;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic203& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name203(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow203 {
  std::string facility_id;
  std::string node_id;
  std::string kind;
  std::string station_class;
  std::int64_t station_stage_milli = 0;
  std::int64_t service_readiness_share_milli_permille = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t therapist_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow203> node_rows203(
    const State203& state) {
  const std::vector<Diagnostic203> diagnostics =
      diagnostics203(state);
  std::vector<NodeRow203> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility203& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node203& node = facility.nodes[s];
      NodeRow203 row;
      row.facility_id = facility.id;
      row.node_id = node.id;
      row.kind = node_kind_name203(node.kind);
      row.station_class = station_class_name203(node.station_class);
      row.station_stage_milli = node.station_stage_milli;
      row.service_readiness_share_milli_permille =
          node.service_readiness_share_milli_permille;
      row.scheduling_need_milli_units_day =
          node.scheduling_need_milli_units_day;
      row.therapist_need_milli_units_day =
          node.therapist_need_milli_units_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic203& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name203(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary203 {
  std::size_t facility_count = 0;
  std::size_t distinct_facility_count = 0;
  std::size_t node_count = 0;     // distinct facilities/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct facilities (a
  // withheld facility still contributes its authored
  // numbers here, as in road167; the per-facility
  // evaluation is what withholds).
  std::int64_t total_daily_client_demand_milli_units = 0;
  std::int64_t mean_daily_client_demand_milli_units = 0;
  std::int64_t total_site_area_milli_m2 = 0;
  std::int64_t mean_site_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_resource_outbound_milli_units_day = 0;
  std::int64_t total_resource_inbound_milli_units_day = 0;
  std::int64_t total_resource_losses_milli_units_day = 0;
  std::int64_t total_operating_stations_milli_units = 0;
  std::int64_t total_station_capacity_milli_units = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t appointment_bank_count = 0;
  std::size_t station_bank_count = 0;
  std::int64_t mean_station_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::size_t withheld_facility_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t facility_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary203 summary203(const State203& state) {
  Summary203 summary;
  summary.facility_count = state.facilities.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t station_stage_sum = 0;
  std::set<std::string> seen;
  for (const Facility203& facility : state.facilities) {
    if (!seen.insert(facility.id).second) continue;
    ++summary.distinct_facility_count;
    summary.node_count += distinct_nodes203(facility).size();
    summary.link_count +=
        distinct_links203(facility).size();
    summary.total_daily_client_demand_milli_units +=
        facility.daily_client_demand_milli_units;
    summary.total_site_area_milli_m2 +=
        facility.site_area_milli_m2;
    summary.total_length_milli_km += total_length203(facility);
    summary.total_resource_outbound_milli_units_day +=
        facility.resource_outbound_milli_units_day;
    summary.total_resource_inbound_milli_units_day +=
        facility.resource_inbound_milli_units_day;
    summary.total_resource_losses_milli_units_day +=
        facility.resource_losses_milli_units_day;
    for (const Node203* node : distinct_nodes203(facility)) {
      summary.total_operating_stations_milli_units +=
          node->operating_stations_milli_units;
      summary.total_station_capacity_milli_units +=
          node->station_capacity_milli_units;
    }
    temperature_sum += facility.temperature_milli_c;
    connectivity_sum += connectivity_permille203(facility);
    summary.appointment_bank_count +=
        node_kind_count203(facility, NodeKind203::AppointmentBank);
    summary.station_bank_count +=
        node_kind_count203(facility, NodeKind203::StationBank);
    summary.total_scheduling_need_milli_units_day +=
        total_scheduling_need203(facility);
    for (const Node203* node : distinct_nodes203(facility))
      if (node->kind == NodeKind203::StationBank ||
          node->kind == NodeKind203::AppointmentBank)
        station_stage_sum += node->station_stage_milli;
    if (evaluate_facility203(state, facility.id).withheld)
      ++summary.withheld_facility_count;
  }
  if (summary.distinct_facility_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_facility_count);
    summary.mean_daily_client_demand_milli_units =
        summary.total_daily_client_demand_milli_units / distinct;
    summary.mean_site_area_milli_m2 =
        summary.total_site_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.station_bank_count +
          summary.appointment_bank_count >
      0)
    summary.mean_station_stage_milli =
        station_stage_sum /
        static_cast<std::int64_t>(summary.station_bank_count +
                                  summary.appointment_bank_count);
  const std::vector<Diagnostic203> diagnostics =
      diagnostics203(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic203& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind203::CapacityExceeded)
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
// on its entry_route link (ParameterOutOfRange);
// windowless_nail_studio authors an availability
// share under the nail_studio window
// (FacilityKindConflict); imbalanced_barbershop
// authors resource inbound above resource outbound
// plus resource losses (ResourceImbalance);
// dangling_barbershop authors a access_route link
// into a node that does not
// exist (DanglingNode); disconnected_barbershop
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_beauty_salon row stands last
// (DuplicateFacilityId). north_beauty_salon,
// coastal_barbershop, harbor_nail_studio,
// river_skin_clinic and makeup_studio_site are clean.
// Known total daily client demand 380000000
// milli units, mean daily client demand 38000000,
// total site area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct facilities; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the availability share
// into the nail_studio window, rebalances
// resource outbound to resource inbound minus resource losses
// losses, repoints the dangling access_route at
// the supply_dock node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten facilities, 60 nodes, 51 links,
// total length 219001 milli km, total
// resource outbound 390000000 milli units per day,
// mean connectivity 856 permille.
inline State203 make_demo_state203() {
  State203 state;
  state.capacity = 64;
  state.max_nodes_per_facility = 128;
  state.max_links_per_facility = 256;
  state.max_total_length_per_facility = 100000000;

  // Standard six-node / five-link facility:
  // supply_dock, appointment_queue, changing_gallery,
  // appointment_bank, station_bank (hair_station station_class,
  // established station stage),
  // station_bank and checkin_gate nodes; entry_route,
  // client_route, staff_route (entry_route outside
  // staff_route facility kinds), connector and
  // access_route links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, FacilityKind203 kind,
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
    Facility203 facility = make_facility203(
        id, id, kind, catchment_span, area, operational_power, demand,
        capacity, inbound, resource_outbound, resource_losses, availability_window,
        temperature);
    const bool staff_route_ok =
        kind == FacilityKind203::Barbershop ||
        kind == FacilityKind203::NailStudio ||
        kind == FacilityKind203::SkinClinic ||
        kind == FacilityKind203::MassageCenter;
    const bool makeup_studio = kind == FacilityKind203::MakeupStudio;
    const std::int64_t share = makeup_studio ? 10000 : 20000;
    const std::int64_t scheduling_loss = 1000000 * share / 1000000;
    const ChannelClass203 main_channel_class =
        makeup_studio ? ChannelClass203::ControlConsole
             : (kind == FacilityKind203::BeautySalon
                    ? ChannelClass203::SupplyVan
                    : ChannelClass203::ServiceVehicle);
    const ChannelClass203 connector_channel_class =
        makeup_studio ? ChannelClass203::ControlConsole : ChannelClass203::SupplyVan;
    facility.nodes.push_back(make_node203(
        "supply_dock_node", "SupplyDock", NodeKind203::SupplyDock,
        -12000000, 0, catchment_span, 5000000, 4000000));
    facility.nodes.push_back(make_node203(
        "appointment_queue_node", "AppointmentQueue", NodeKind203::AppointmentQueue,
        -4000000, 0, catchment_span, 6000000, 0));
    facility.nodes.push_back(make_node203(
        "changing_gallery_node", "ChangingGallery",
        NodeKind203::ChangingGallery, 0, 0, catchment_span, 4000000, 0));
    facility.nodes.push_back(make_node203(
        "appointment_bank", "AppointmentBank", NodeKind203::AppointmentBank, 6000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node203(
        "station_bank_node", "StationBank", NodeKind203::StationBank,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    facility.nodes.push_back(make_node203(
        "checkin_gate_node", "CheckinGate", NodeKind203::CheckinGate, 10000000,
        0, catchment_span, 1000000, 0));
    facility.links.push_back(make_link203(
        "inbound_resource", "Inbound resource route", LinkKind203::EntryRoute,
        main_channel_class, "supply_dock_node", "appointment_queue_node", 12000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link203(
        "client_route", "Access link",
        LinkKind203::ClientRoute,
        makeup_studio ? ChannelClass203::ControlConsole : ChannelClass203::StaffShuttle,
        "appointment_queue_node", "changing_gallery_node", 2000, 2000, 70000, catchment_span,
        share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link203(
        "appointment_bank_feed", "AppointmentBank feed",
        staff_route_ok ? LinkKind203::StaffRoute : LinkKind203::EntryRoute,
        main_channel_class, "changing_gallery_node", "appointment_bank", 5000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link203(
        "station_bank_tie", "StationBank connector", LinkKind203::Connector,
        connector_channel_class, "appointment_queue_node", "station_bank_node", 3000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link203(
        "checkin_gate_access_route", "CheckinGate access_route link", LinkKind203::AccessRoute,
        makeup_studio ? ChannelClass203::ControlConsole
             : (kind == FacilityKind203::BeautySalon
                    ? ChannelClass203::ClientAccess
                    : ChannelClass203::ServiceVehicle),
        "appointment_bank", "checkin_gate_node", 1000, 2000, 70000, catchment_span,
        share, 1000000, 2000000, scheduling_loss));
    return facility;
  };

  Facility203 north = standard(
      "north_beauty_salon", FacilityKind203::BeautySalon, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Facility203 city = standard(
      "coastal_barbershop", FacilityKind203::Barbershop, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Facility203 harbor = standard(
      "harbor_nail_studio", FacilityKind203::NailStudio, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Facility203 river = standard(
      "river_skin_clinic", FacilityKind203::SkinClinic, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Facility203 makeup_studio_site = standard(
      "makeup_studio_site", FacilityKind203::MakeupStudio, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Facility203 broken = standard(
      "broken_main", FacilityKind203::Barbershop, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Facility203 windowless = standard(
      "windowless_nail_studio", FacilityKind203::NailStudio, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Facility203 imbalanced = standard(
      "imbalanced_barbershop", FacilityKind203::Barbershop,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Facility203 dangling = standard(
      "dangling_barbershop", FacilityKind203::Barbershop,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link203(
      "ghost_access_route", "Ghost access_route link", LinkKind203::AccessRoute,
      ChannelClass203::ServiceVehicle, "appointment_queue_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Facility203 split = standard(
      "disconnected_barbershop", FacilityKind203::Barbershop,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: supply_dock/appointment_queue/changing_gallery and
  // appointment_bank/station_bank/checkin_gate (the
  // dangling facility carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "appointment_bank";
  split.links[2].to_node = "station_bank_node";
  split.links[3].from_node = "station_bank_node";
  split.links[3].to_node = "checkin_gate_node";

  state.facilities.push_back(north);
  state.facilities.push_back(city);
  state.facilities.push_back(harbor);
  state.facilities.push_back(river);
  state.facilities.push_back(makeup_studio_site);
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
inline bool safe_byte203(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text203(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte203(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text203(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte203(static_cast<unsigned char>(c)))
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
    if (safe_byte203(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines203(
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
inline std::vector<std::string> split_fields203(
    const std::string& link) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin <= link.size()) {
    const std::size_t space = link.find(' ', begin);
    if (space == std::string::npos) {
      fields.push_back(link.substr(begin));
      break;
    }
    fields.push_back(link.substr(begin, space - begin));
    begin = space + 1;
  }
  return fields;
}
inline bool field_value203(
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
inline bool parse_u64_203(const std::string& text,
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
inline bool parse_i64_203(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_203(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag203(const std::string& text, bool* out) {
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
inline std::string malformed203(const std::string& where) {
  return err203("Malformed", where);
}
inline bool facility_kind_from203(const std::string& name,
                             FacilityKind203* out) {
  const FacilityKind203 all[] = {
      FacilityKind203::BeautySalon,   FacilityKind203::Barbershop,
      FacilityKind203::NailStudio, FacilityKind203::SpaCenter,
      FacilityKind203::SkinClinic,     FacilityKind203::MassageCenter,
      FacilityKind203::MakeupStudio,    FacilityKind203::WellnessSalon};
  for (FacilityKind203 value : all)
    if (name == facility_kind_name203(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from203(const std::string& name,
                              NodeKind203* out) {
  const NodeKind203 all[] = {
      NodeKind203::WelcomeLounge,    NodeKind203::CheckinGate,
      NodeKind203::ChangingGallery,      NodeKind203::TreatmentAisle,
      NodeKind203::AppointmentQueue, NodeKind203::SupplyDock,
      NodeKind203::AppointmentBank,      NodeKind203::StationBank};
  for (NodeKind203 value : all)
    if (name == node_kind_name203(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from203(const std::string& name,
                                 LinkKind203* out) {
  const LinkKind203 all[] = {
      LinkKind203::EntryRoute, LinkKind203::StaffRoute,
      LinkKind203::Connector, LinkKind203::ClientRoute,
      LinkKind203::ServiceRoute,   LinkKind203::AccessRoute};
  for (LinkKind203 value : all)
    if (name == link_kind_name203(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool channel_class_from203(const std::string& name,
                            ChannelClass203* out) {
  const ChannelClass203 all[] = {
      ChannelClass203::ServiceVehicle, ChannelClass203::StaffShuttle,
      ChannelClass203::SupplyVan,  ChannelClass203::ClientAccess,
      ChannelClass203::ControlConsole,    ChannelClass203::RemoteMonitoring};
  for (ChannelClass203 value : all)
    if (name == channel_class_name203(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool station_class_from203(const std::string& name,
                         StationClass203* out) {
  const StationClass203 all[] = {
      StationClass203::Empty,   StationClass203::HairStation,
      StationClass203::PrivateTreatment,     StationClass203::NailStation,
      StationClass203::FacialStation,  StationClass203::GroupTreatment,
      StationClass203::AccessibleStation, StationClass203::ReserveStation};
  for (StationClass203 value : all)
    if (name == station_class_name203(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link203(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed203(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_203(link.substr(prefix.size()), &parsed)) {
    *error = malformed203(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed203(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize203(const State203& state) {
  std::string out = "weftforge-beauty203 1\n";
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
  for (const Facility203& facility : state.facilities) {
    out += "facility id=" + facility.id;
    out += " name=" + detail::encode_text203(facility.name);
    out += " facility_kind=";
    out += facility_kind_name203(facility.kind);
    out += " catchment_span_milli_km=" +
           std::to_string(facility.catchment_span_milli_km);
    out += " site_area_milli_m2=" +
           std::to_string(facility.site_area_milli_m2);
    out += " operational_power_milli_kw=" +
           std::to_string(facility.operational_power_milli_kw);
    out += " daily_client_demand_milli_units=" +
           std::to_string(facility.daily_client_demand_milli_units);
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
    for (const Node203& node : facility.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text203(node.name);
      out += " kind=";
      out += node_kind_name203(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " service_readiness_share_milli_permille=" +
             std::to_string(node.service_readiness_share_milli_permille);
      out += " scheduling_capacity_milli_units_day=" +
             std::to_string(node.scheduling_capacity_milli_units_day);
      out += " net_resource_flow_milli_units_day=" +
             std::to_string(node.net_resource_flow_milli_units_day);
      out += " operating_stations_milli_units=" +
             std::to_string(node.operating_stations_milli_units);
      out += " station_capacity_milli_units=" +
             std::to_string(node.station_capacity_milli_units);
      out += " station_class=";
      out += station_class_name203(node.station_class);
      out += " station_stage_milli=" +
             std::to_string(node.station_stage_milli);
      out += " scheduling_need_milli_units_day=" +
             std::to_string(node.scheduling_need_milli_units_day);
      out += " therapist_need_milli_units_day=" +
             std::to_string(
                 node.therapist_need_milli_units_day);
      out += " temp_min_milli_c=" +
             std::to_string(node.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(node.temp_max_milli_c);
      out += "\n";
    }
    for (const Link203& link : facility.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text203(link.name);
      out += " kind=";
      out += link_kind_name203(link.kind);
      out += " channel_class=";
      out += channel_class_name203(link.channel_class);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " leg_count_milli=" +
             std::to_string(link.leg_count_milli);
      out += " shift_capacity_milli_persons=" +
             std::to_string(link.shift_capacity_milli_persons);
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
inline std::string deserialize203(const std::string& text,
                                  State203* target) {
  if (target == nullptr)
    return detail::err203("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines203(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-beauty203 1")
    return detail::malformed203("header");
  State203 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields203(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value203(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value203(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value203(fields, 3,
                                "max_nodes_per_facility",
                                &max_nodes) ||
        !detail::field_value203(fields, 4,
                                "max_links_per_facility",
                                &max_links) ||
        !detail::field_value203(
            fields, 5, "max_total_length_per_facility",
            &max_length))
      return detail::malformed203("settings");
    bool authored_only = false;
    if (!detail::parse_flag203(authored, &authored_only))
      return detail::malformed203("settings_authored_only");
    if (!authored_only)
      return detail::err203("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_203(capacity, &parsed) ||
        parsed > kMaxFacilitys203)
      return detail::malformed203("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_203(max_nodes, &parsed) ||
        parsed > kMaxNodesPerFacility203)
      return detail::malformed203("settings_max_nodes");
    candidate.max_nodes_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_203(max_links, &parsed) ||
        parsed > kMaxLinksPerFacility203)
      return detail::malformed203("settings_max_links");
    candidate.max_links_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_203(
            max_length, &candidate.max_total_length_per_facility))
      return detail::malformed203("settings_max_length");
  }
  std::size_t facility_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link203(next(), "facilities",
                                     kMaxFacilitys203,
                                     &facility_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < facility_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields203(next());
    if (fields.size() != 16 || fields[0] != "facility")
      return detail::malformed203("facility_shape");
    Facility203 facility;
    std::string value;
    if (!detail::field_value203(fields, 1, "id", &facility.id))
      return detail::malformed203("facility_id_field");
    if (!detail::field_value203(fields, 2, "name", &value) ||
        !detail::decode_text203(value, &facility.name))
      return detail::malformed203("facility_name_escape");
    if (!detail::field_value203(fields, 3, "facility_kind",
                                &value) ||
        !detail::facility_kind_from203(value, &facility.kind))
      return detail::malformed203("facility_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value203(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_203(value, out);
    };
    if (!number(4, "catchment_span_milli_km",
                &facility.catchment_span_milli_km))
      return detail::malformed203("facility_catchment_span");
    if (!number(5, "site_area_milli_m2",
                &facility.site_area_milli_m2))
      return detail::malformed203("facility_site_area");
    if (!number(6, "operational_power_milli_kw",
                &facility.operational_power_milli_kw))
      return detail::malformed203("facility_annual_operational_power");
    if (!number(7, "daily_client_demand_milli_units",
                &facility.daily_client_demand_milli_units))
      return detail::malformed203("facility_daily_client_demand");
    if (!number(8, "daily_service_capacity_milli_units",
                &facility.daily_service_capacity_milli_units))
      return detail::malformed203("facility_daily_service_capacity");
    if (!number(9, "resource_inbound_milli_units_day",
                &facility.resource_inbound_milli_units_day))
      return detail::malformed203("facility_resource_inbound");
    if (!number(10, "resource_outbound_milli_units_day",
                &facility.resource_outbound_milli_units_day))
      return detail::malformed203("facility_resource_outbound");
    if (!number(11, "resource_losses_milli_units_day",
                &facility.resource_losses_milli_units_day))
      return detail::malformed203("facility_resource_losses");
    if (!number(12, "availability_share_milli_permille",
                &facility.availability_share_milli_permille))
      return detail::malformed203("facility_availability_share");
    if (!number(13, "temperature_milli_c",
                &facility.temperature_milli_c))
      return detail::malformed203("facility_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value203(fields, 14, "nodes", &value) ||
        !detail::parse_u64_203(value, &node_count) ||
        node_count > kMaxNodesPerFacility203)
      return detail::malformed203("facility_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value203(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_203(value, &link_count) ||
        link_count > kMaxLinksPerFacility203)
      return detail::malformed203("facility_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields203(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed203("node_shape");
      Node203 node;
      if (!detail::field_value203(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed203("node_id_field");
      if (!detail::field_value203(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text203(value, &node.name))
        return detail::malformed203("node_name_escape");
      if (!detail::field_value203(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from203(value, &node.kind))
        return detail::malformed203("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value203(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_203(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed203("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed203("node_y");
      if (!node_number(6, "service_readiness_share_milli_permille",
                       &node.service_readiness_share_milli_permille))
        return detail::malformed203("node_service_readiness_share");
      if (!node_number(7, "scheduling_capacity_milli_units_day",
                       &node.scheduling_capacity_milli_units_day))
        return detail::malformed203("node_scheduling_capacity");
      if (!node_number(8, "net_resource_flow_milli_units_day",
                       &node.net_resource_flow_milli_units_day))
        return detail::malformed203("node_net_flow");
      if (!node_number(9, "operating_stations_milli_units",
                       &node.operating_stations_milli_units))
        return detail::malformed203("node_operating_stations");
      if (!node_number(10, "station_capacity_milli_units",
                       &node.station_capacity_milli_units))
        return detail::malformed203("node_station_capacity");
      if (!detail::field_value203(node_fields, 11, "station_class",
                                  &value) ||
          !detail::station_class_from203(value, &node.station_class))
        return detail::malformed203("node_station_class");
      if (!node_number(12, "station_stage_milli",
                       &node.station_stage_milli))
        return detail::malformed203("node_station_stage");
      if (!node_number(13, "scheduling_need_milli_units_day",
                       &node.scheduling_need_milli_units_day))
        return detail::malformed203("node_scheduling_need");
      if (!node_number(14, "therapist_need_milli_units_day",
                       &node.therapist_need_milli_units_day))
        return detail::malformed203("node_therapist_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed203("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed203("node_temp_max");
      facility.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields203(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed203("link_shape");
      Link203 link;
      if (!detail::field_value203(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed203("link_id_field");
      if (!detail::field_value203(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text203(value, &link.name))
        return detail::malformed203("link_name_escape");
      if (!detail::field_value203(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from203(value, &link.kind))
        return detail::malformed203("link_kind");
      if (!detail::field_value203(link_fields, 4, "channel_class",
                                  &value) ||
          !detail::channel_class_from203(value, &link.channel_class))
        return detail::malformed203("link_channel_class");
      if (!detail::field_value203(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed203("link_from_node_field");
      if (!detail::field_value203(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed203("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value203(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_203(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed203("link_length");
      if (!link_number(8, "leg_count_milli",
                          &link.leg_count_milli))
        return detail::malformed203("link_leg_count");
      if (!link_number(9, "shift_capacity_milli_persons",
                          &link.shift_capacity_milli_persons))
        return detail::malformed203("link_section");
      if (!link_number(10, "service_radius_milli_km",
                          &link.service_radius_milli_km))
        return detail::malformed203("link_pressure_rating");
      if (!link_number(11, "scheduling_loss_share_milli_permille",
                          &link.scheduling_loss_share_milli_permille))
        return detail::malformed203("link_scheduling_loss_share");
      if (!link_number(12, "scheduling_flow_milli_units_day",
                          &link.scheduling_flow_milli_units_day))
        return detail::malformed203("link_flow");
      if (!link_number(13, "scheduling_capacity_milli_units_day",
                          &link.scheduling_capacity_milli_units_day))
        return detail::malformed203("link_scheduling_capacity");
      if (!link_number(14, "scheduling_loss_milli_units_day",
                          &link.scheduling_loss_milli_units_day))
        return detail::malformed203("link_scheduling_loss");
      facility.links.push_back(link);
    }
    candidate.facilities.push_back(facility);
  }
  if (next() != "end") return detail::malformed203("missing_end");
  if (at != links.size()) return detail::malformed203("trailing");
  const std::string error = validate_state203(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity203(
    const Diagnostic203& diagnostic) {
  return std::string(diagnostic_kind_name203(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit203(State203* state,
                             State203 candidate) {
  const std::string error = validate_state203(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic203& diagnostic : diagnostics203(*state))
    ++before[diagnostic_identity203(diagnostic)];
  for (const Diagnostic203& diagnostic :
       diagnostics203(candidate)) {
    const std::string identity =
        diagnostic_identity203(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err203("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Facility203* mutable_facility203(State203* state,
                                      const std::string& id) {
  for (Facility203& facility : state->facilities)
    if (facility.id == id) return &facility;
  return nullptr;
}
inline Node203* mutable_node203(Facility203* facility,
                                const std::string& node_id) {
  for (Node203& node : facility->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link203* mutable_link203(
    Facility203* facility, const std::string& link_id) {
  for (Link203& link : facility->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string facility_unknown203(const std::string& id) {
  return err203("FacilityUnknown", "facility=" + id);
}
inline std::string node_unknown203(const std::string& id,
                                   const std::string& node_id) {
  return err203("NodeUnknown",
                "facility=" + id + ":node=" + node_id);
}
inline std::string link_unknown203(
    const std::string& id, const std::string& link_id) {
  return err203("LinkUnknown",
                "facility=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_facility203(State203* state,
                                  const Facility203& facility) {
  if (state == nullptr)
    return detail::err203("NullTarget", "add_facility");
  State203 candidate = *state;
  candidate.facilities.push_back(facility);
  return detail::commit203(state, std::move(candidate));
}

inline std::string remove_facility203(State203* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err203("NullTarget", "remove_facility");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown203(id);
  State203 candidate = *state;
  candidate.facilities.erase(
      std::remove_if(candidate.facilities.begin(),
                     candidate.facilities.end(),
                     [&id](const Facility203& facility) {
                       return facility.id == id;
                     }),
      candidate.facilities.end());
  return detail::commit203(state, std::move(candidate));
}

inline std::string rename_facility_id203(
    State203* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err203("NullTarget", "rename_facility_id");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown203(id);
  State203 candidate = *state;
  detail::mutable_facility203(&candidate, id)->id = new_id;
  return detail::commit203(state, std::move(candidate));
}

inline std::string set_facility_name203(State203* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err203("NullTarget", "set_facility_name");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown203(id);
  State203 candidate = *state;
  detail::mutable_facility203(&candidate, id)->name = name;
  return detail::commit203(state, std::move(candidate));
}

// Facility kind and every facility parameter atomically,
// so no intermediate FacilityKindConflict or
// ResourceImbalance is created.
inline std::string set_facility_params203(
    State203* state, const std::string& id, FacilityKind203 kind,
    std::int64_t catchment_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t operational_power_milli_kw,
    std::int64_t daily_client_demand_milli_units,
    std::int64_t daily_service_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err203("NullTarget", "set_facility_params");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown203(id);
  State203 candidate = *state;
  Facility203* facility = detail::mutable_facility203(&candidate, id);
  facility->kind = kind;
  facility->catchment_span_milli_km = catchment_span_milli_km;
  facility->site_area_milli_m2 = site_area_milli_m2;
  facility->operational_power_milli_kw = operational_power_milli_kw;
  facility->daily_client_demand_milli_units =
      daily_client_demand_milli_units;
  facility->daily_service_capacity_milli_units =
      daily_service_capacity_milli_units;
  facility->resource_inbound_milli_units_day = resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day = resource_outbound_milli_units_day;
  facility->resource_losses_milli_units_day =
      resource_losses_milli_units_day;
  facility->availability_share_milli_permille =
      availability_share_milli_permille;
  facility->temperature_milli_c = temperature_milli_c;
  return detail::commit203(state, std::move(candidate));
}

inline std::string add_node203(State203* state,
                               const std::string& facility_id,
                               const Node203& node) {
  if (state == nullptr)
    return detail::err203("NullTarget", "add_node");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown203(facility_id);
  State203 candidate = *state;
  detail::mutable_facility203(&candidate, facility_id)
      ->nodes.push_back(node);
  return detail::commit203(state, std::move(candidate));
}

inline std::string remove_node203(State203* state,
                                  const std::string& facility_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err203("NullTarget", "remove_node");
  const Facility203* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown203(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown203(facility_id, node_id);
  State203 candidate = *state;
  Facility203* target =
      detail::mutable_facility203(&candidate, facility_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node203& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit203(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same facility, in the
// same candidate.
inline std::string rename_node_id203(
    State203* state, const std::string& facility_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err203("NullTarget", "rename_node_id");
  const Facility203* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown203(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown203(facility_id, node_id);
  State203 candidate = *state;
  Facility203* target =
      detail::mutable_facility203(&candidate, facility_id);
  detail::mutable_node203(target, node_id)->id = new_id;
  for (Link203& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit203(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node203(State203* state,
                               const std::string& facility_id,
                               const Node203& node) {
  if (state == nullptr)
    return detail::err203("NullTarget", "set_node");
  const Facility203* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown203(facility_id);
  if (facility->find_node(node.id) == nullptr)
    return detail::node_unknown203(facility_id, node.id);
  State203 candidate = *state;
  *detail::mutable_node203(
      detail::mutable_facility203(&candidate, facility_id),
      node.id) = node;
  return detail::commit203(state, std::move(candidate));
}

inline std::string add_link203(State203* state,
                                  const std::string& facility_id,
                                  const Link203& link) {
  if (state == nullptr)
    return detail::err203("NullTarget", "add_link");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown203(facility_id);
  State203 candidate = *state;
  detail::mutable_facility203(&candidate, facility_id)
      ->links.push_back(link);
  return detail::commit203(state, std::move(candidate));
}

inline std::string remove_link203(
    State203* state, const std::string& facility_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err203("NullTarget", "remove_link");
  const Facility203* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown203(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown203(facility_id, link_id);
  State203 candidate = *state;
  Facility203* target =
      detail::mutable_facility203(&candidate, facility_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link203& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit203(state, std::move(candidate));
}

inline std::string rename_link_id203(
    State203* state, const std::string& facility_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err203("NullTarget", "rename_link_id");
  const Facility203* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown203(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown203(facility_id, link_id);
  State203 candidate = *state;
  detail::mutable_link203(
      detail::mutable_facility203(&candidate, facility_id),
      link_id)
      ->id = new_id;
  return detail::commit203(state, std::move(candidate));
}

// Kind, channel_class, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or SchedulingLossConflict is
// created.
inline std::string set_link203(State203* state,
                                  const std::string& facility_id,
                                  const Link203& link) {
  if (state == nullptr)
    return detail::err203("NullTarget", "set_link");
  const Facility203* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown203(facility_id);
  if (facility->find_link(link.id) == nullptr)
    return detail::link_unknown203(facility_id, link.id);
  State203 candidate = *state;
  *detail::mutable_link203(
      detail::mutable_facility203(&candidate, facility_id),
      link.id) = link;
  return detail::commit203(state, std::move(candidate));
}

inline std::string swap_link203(State203* state,
                                   const std::string& facility_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err203("NullTarget", "swap_link");
  const Facility203* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown203(facility_id);
  if (facility->find_link(first_id) == nullptr)
    return detail::link_unknown203(facility_id, first_id);
  if (facility->find_link(second_id) == nullptr)
    return detail::link_unknown203(facility_id, second_id);
  State203 candidate = *state;
  Facility203* target =
      detail::mutable_facility203(&candidate, facility_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit203(state, std::move(candidate));
}

inline std::string set_capacity203(State203* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err203("NullTarget", "set_capacity");
  State203 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit203(state, std::move(candidate));
}

inline std::string set_limits203(
    State203* state, std::size_t max_nodes_per_facility,
    std::size_t max_links_per_facility,
    std::int64_t max_total_length_per_facility) {
  if (state == nullptr)
    return detail::err203("NullTarget", "set_limits");
  State203 candidate = *state;
  candidate.max_nodes_per_facility = max_nodes_per_facility;
  candidate.max_links_per_facility = max_links_per_facility;
  candidate.max_total_length_per_facility =
      max_total_length_per_facility;
  return detail::commit203(state, std::move(candidate));
}

inline std::string load_demo203(State203* state) {
  if (state == nullptr)
    return detail::err203("NullTarget", "load_demo");
  State203 candidate = make_demo_state203();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear203(State203* state) {
  if (state == nullptr)
    return detail::err203("NullTarget", "clear");
  State203 candidate = *state;
  candidate.facilities.clear();
  return detail::commit203(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a facility_kind clamp unbalancing welcome_lounge, a
// link clamp breaking loss time, a connector
// landing on an checkin_gate) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* facility_field203(
    Facility203* facility, const std::string& field) {
  if (field == "catchment_span_milli_km")
    return &facility->catchment_span_milli_km;
  if (field == "site_area_milli_m2")
    return &facility->site_area_milli_m2;
  if (field == "operational_power_milli_kw")
    return &facility->operational_power_milli_kw;
  if (field == "daily_client_demand_milli_units")
    return &facility->daily_client_demand_milli_units;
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
inline std::int64_t* node_field203(Node203* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "service_readiness_share_milli_permille")
    return &node->service_readiness_share_milli_permille;
  if (field == "scheduling_capacity_milli_units_day")
    return &node->scheduling_capacity_milli_units_day;
  if (field == "net_resource_flow_milli_units_day")
    return &node->net_resource_flow_milli_units_day;
  if (field == "operating_stations_milli_units")
    return &node->operating_stations_milli_units;
  if (field == "station_capacity_milli_units")
    return &node->station_capacity_milli_units;
  if (field == "station_stage_milli")
    return &node->station_stage_milli;
  if (field == "scheduling_need_milli_units_day")
    return &node->scheduling_need_milli_units_day;
  if (field == "therapist_need_milli_units_day")
    return &node->therapist_need_milli_units_day;
  if (field == "temp_min_milli_c")
    return &node->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &node->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* link_field203(
    Link203* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "leg_count_milli")
    return &link->leg_count_milli;
  if (field == "shift_capacity_milli_persons") return &link->shift_capacity_milli_persons;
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
// Rebalance authored station_class exactly: resource outbound
// use takes resource inbound minus resource losses;
// resource losses above resource inbound are trimmed to
// resource inbound with zero resource outbound.
inline void rebalance_station_class203(Facility203* facility) {
  facility->resource_inbound_milli_units_day = clamp203(
      facility->resource_inbound_milli_units_day, 0,
      kMaxStationClassMilliUnitsDay203);
  facility->resource_losses_milli_units_day = clamp203(
      facility->resource_losses_milli_units_day, 0,
      kMaxStationClassMilliUnitsDay203);
  if (facility->resource_losses_milli_units_day >
      facility->resource_inbound_milli_units_day)
    facility->resource_losses_milli_units_day =
        facility->resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day =
      facility->resource_inbound_milli_units_day -
      facility->resource_losses_milli_units_day;
}
// Clamp the facility_kind-window fields into the
// window, rebalance station_class, raise daily capacity
// to the authored daily demand and raise link
// service radiuss to a raised facility
// length,
// so a facility heal creates no FacilityKindConflict,
// ResourceImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_facility203(Facility203* facility) {
  const FacilityKindRange203 range =
      facility_kind_range203(facility->kind);
  facility->site_area_milli_m2 = clamp203(
      facility->site_area_milli_m2, range.area_lo,
      range.area_hi);
  facility->operational_power_milli_kw = clamp203(
      facility->operational_power_milli_kw, range.operational_power_lo,
      range.operational_power_hi);
  facility->availability_share_milli_permille = clamp203(
      facility->availability_share_milli_permille, range.availability_window_lo,
      range.availability_window_hi);
  facility->catchment_span_milli_km = clamp203(
      facility->catchment_span_milli_km, range.length_lo,
      range.length_hi);
  facility->temperature_milli_c = clamp203(
      facility->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_station_class203(facility);
  if (facility->daily_client_demand_milli_units >
      facility->daily_service_capacity_milli_units) {
    facility->daily_service_capacity_milli_units =
        std::min<std::int64_t>(
            kMaxDailyClientMilliUnits203,
            facility->daily_client_demand_milli_units);
    if (facility->daily_client_demand_milli_units >
        facility->daily_service_capacity_milli_units)
      facility->daily_client_demand_milli_units =
          facility->daily_service_capacity_milli_units;
  }
  for (Link203& link : facility->links)
    if (link.service_radius_milli_km >= 0 &&
        link.service_radius_milli_km <
            facility->catchment_span_milli_km)
      link.service_radius_milli_km =
          facility->catchment_span_milli_km;
  // Widen station_class temperature windows to the
  // settled ambient temperature so a facility heal
  // creates no TemperatureConflict.
  for (Node203& node : facility->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if ((node.kind == NodeKind203::StationBank ||
         node.kind == NodeKind203::AppointmentBank) &&
        node.station_class != StationClass203::Empty) {
      if (facility->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = facility->temperature_milli_c;
      if (facility->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = facility->temperature_milli_c;
    }
  }
}
// Settle a node net resource flow / station_bank / station_class
// state: clamp domains, net resource flow sign matches
// the kind, net resource flow within scheduling capacity,
// operating station only on an station_bank node and
// never above station_bank capacity, station-class definition
// matches the kind, service_readiness_share settled out
// of congestion and station_saturation, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// CongestionRisk, StationSaturationRisk or
// TemperatureConflict.
inline void settle_node203(
    Node203* node,
    FacilityKind203 facility_kind =
        FacilityKind203::Barbershop) {
  node->x_milli_m = clamp203(node->x_milli_m,
                            -kMaxCoordinateMilliM203,
                            kMaxCoordinateMilliM203);
  node->y_milli_m = clamp203(node->y_milli_m,
                            -kMaxCoordinateMilliM203,
                            kMaxCoordinateMilliM203);
  node->service_readiness_share_milli_permille = clamp203(
      node->service_readiness_share_milli_permille,
      kMinServiceReadinessShareMilliPermille203,
      kMaxServiceReadinessShareMilliPermille203);
  node->scheduling_capacity_milli_units_day = clamp203(
      node->scheduling_capacity_milli_units_day, 0,
      kMaxNodeLineCapacityMilliUnitsDay203);
  node->net_resource_flow_milli_units_day = clamp203(
      node->net_resource_flow_milli_units_day, -kMaxNetResourceFlowMilliUnitsDay203,
      kMaxNetResourceFlowMilliUnitsDay203);
  node->operating_stations_milli_units = clamp203(
      node->operating_stations_milli_units, 0,
      kMaxHousedStationMilliUnits203);
  node->station_capacity_milli_units = clamp203(
      node->station_capacity_milli_units, 0,
      kMaxHousedStationMilliUnits203);
  if (node->kind == NodeKind203::SupplyDock &&
      node->net_resource_flow_milli_units_day < 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind == NodeKind203::AppointmentBank &&
      node->net_resource_flow_milli_units_day > 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind != NodeKind203::SupplyDock &&
      node->kind != NodeKind203::AppointmentBank &&
      node->kind != NodeKind203::StationBank)
    node->net_resource_flow_milli_units_day = 0;
  node->net_resource_flow_milli_units_day = clamp203(
      node->net_resource_flow_milli_units_day, -node->scheduling_capacity_milli_units_day,
      node->scheduling_capacity_milli_units_day);
  if (node->kind != NodeKind203::StationBank) {
    node->operating_stations_milli_units = 0;
    node->station_capacity_milli_units = 0;
  } else {
    if (node->station_capacity_milli_units <
        node->operating_stations_milli_units)
      node->station_capacity_milli_units =
          node->operating_stations_milli_units;
    if (node->net_resource_flow_milli_units_day != 0 &&
        node->station_capacity_milli_units == 0)
      node->station_capacity_milli_units =
          node->net_resource_flow_milli_units_day > 0
              ? node->net_resource_flow_milli_units_day
              : -node->net_resource_flow_milli_units_day;
  }
  node->station_stage_milli = clamp203(
      node->station_stage_milli, 0, kMaxStationStageMilli203);
  node->scheduling_need_milli_units_day = clamp203(
      node->scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay203);
  node->therapist_need_milli_units_day = clamp203(
      node->therapist_need_milli_units_day, 0,
      kMaxTherapistNeedMilliUnitsDay203);
  node->temp_min_milli_c = clamp203(
      node->temp_min_milli_c, kMinTemperatureMilliC203,
      kMaxTemperatureMilliC203);
  node->temp_max_milli_c = clamp203(
      node->temp_max_milli_c, kMinTemperatureMilliC203,
      kMaxTemperatureMilliC203);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind203::StationBank ||
      node->kind == NodeKind203::AppointmentBank) {
    if (node->station_class == StationClass203::Empty)
      node->station_class = StationClass203::HairStation;
    if (node->station_stage_milli < 1000)
      node->station_stage_milli = 3000;
    if (node->scheduling_need_milli_units_day <= 0)
      node->scheduling_need_milli_units_day = 5000;
    if (node->therapist_need_milli_units_day <= 0)
      node->therapist_need_milli_units_day = 8000;
    const std::int64_t congestion_floor =
        node->scheduling_need_milli_units_day *
        kCongestionPerSchedulingNeed203;
    if (node->service_readiness_share_milli_permille < congestion_floor)
      node->service_readiness_share_milli_permille = congestion_floor;
    if (node->kind == NodeKind203::StationBank &&
        node->station_class != StationClass203::PrivateTreatment &&
        facility_kind != FacilityKind203::MakeupStudio &&
        node->station_capacity_milli_units > 0 &&
        node->operating_stations_milli_units * 1000 >
            kStationSaturationOccupancyPermille203 *
                node->station_capacity_milli_units)
      node->operating_stations_milli_units =
          kStationSaturationOccupancyPermille203 *
              node->station_capacity_milli_units / 1000;
  } else {
    node->station_class = StationClass203::Empty;
    node->station_stage_milli = 0;
    node->scheduling_need_milli_units_day = 0;
    node->therapist_need_milli_units_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// checkin_gate), excluding the given id; "" when none.
inline std::string anchor_node203(const Facility203& facility,
                                  const std::string& exclude) {
  for (const Node203* node : distinct_nodes203(facility))
    if (node->id != exclude &&
        node->kind != NodeKind203::CheckinGate)
      return node->id;
  return "";
}
inline std::string unique_link_id203(
    const Facility203& facility, const std::string& base) {
  if (facility.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id203(
    const Facility203& facility, const std::string& base) {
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
inline void settle_link203(Facility203* facility, Link203* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node203(*facility, link->from_node);
    if (target.empty()) {
      for (const Node203* node : distinct_nodes203(*facility))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id203(*facility, "heal_meter");
      facility->nodes.push_back(make_node203(
          target, "Heal checkin_gate", NodeKind203::CheckinGate, 0, 0,
          facility->catchment_span_milli_km, 1000000, 0));
    } else {
      Node203* node = mutable_node203(facility, target);
      if (node != nullptr && node->kind == NodeKind203::CheckinGate &&
          node_degree203(*facility, target) >= 1) {
        node->kind = NodeKind203::WelcomeLounge;
        settle_node203(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind203::StaffRoute &&
      facility->kind != FacilityKind203::Barbershop &&
      facility->kind != FacilityKind203::NailStudio &&
      facility->kind != FacilityKind203::SkinClinic &&
      facility->kind != FacilityKind203::MassageCenter)
    link->kind = LinkKind203::Connector;
  if (link->channel_class == ChannelClass203::ControlConsole &&
      facility->kind != FacilityKind203::MakeupStudio &&
      facility->kind != FacilityKind203::NailStudio &&
      facility->kind != FacilityKind203::SkinClinic)
    link->channel_class = ChannelClass203::ServiceVehicle;
  if (facility->kind == FacilityKind203::MakeupStudio &&
      link->channel_class != ChannelClass203::ControlConsole)
    link->channel_class = ChannelClass203::ControlConsole;
  link->length_milli_km =
      clamp203(link->length_milli_km, 1, kMaxLengthMilliKm203);
  link->leg_count_milli = clamp203(
      (link->leg_count_milli + 500) / 1000 * 1000,
      kMinLegCountMilli203, kMaxLegCountMilli203);
  link->shift_capacity_milli_persons = clamp203(
      link->shift_capacity_milli_persons,
      kMinShiftCapacityMilliPersons203,
      kMaxShiftCapacityMilliPersons203);
  link->service_radius_milli_km = clamp203(
      link->service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm203);
  std::int64_t rating_cap = kMaxServiceRadiusMilliDm203;
  if (facility->kind == FacilityKind203::SpaCenter)
    rating_cap = kMaxSpaCenterServiceRadiusMilliDm203;
  if (facility->kind == FacilityKind203::WellnessSalon)
    rating_cap = kMaxWellnessSalonServiceRadiusMilliDm203;
  if (link->service_radius_milli_km > rating_cap)
    link->service_radius_milli_km = rating_cap;
  if (link->service_radius_milli_km <
          facility->catchment_span_milli_km &&
      facility->catchment_span_milli_km <= rating_cap &&
      facility->catchment_span_milli_km >=
          kMinServiceSpanMilliKm203)
    link->service_radius_milli_km =
        facility->catchment_span_milli_km;
  link->scheduling_loss_share_milli_permille = clamp203(
      link->scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille203);
  if (facility->kind == FacilityKind203::MakeupStudio &&
      link->scheduling_loss_share_milli_permille >
          kMaxMakeupStudioSchedulingLossShareMilliPermille203)
    link->scheduling_loss_share_milli_permille =
        kMaxMakeupStudioSchedulingLossShareMilliPermille203;
  link->scheduling_flow_milli_units_day =
      clamp203(link->scheduling_flow_milli_units_day, 0, kMaxLinkFlowMilliUnitsDay203);
  link->scheduling_capacity_milli_units_day =
      clamp203(link->scheduling_capacity_milli_units_day, 0, kMaxLinkFlowMilliUnitsDay203);
  if (link->scheduling_flow_milli_units_day > link->scheduling_capacity_milli_units_day)
    link->scheduling_capacity_milli_units_day = link->scheduling_flow_milli_units_day;
  const Node203* from = facility->find_node(link->from_node);
  const Node203* to = facility->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind203::ClientRoute &&
        from->kind != NodeKind203::ChangingGallery &&
        to->kind != NodeKind203::ChangingGallery)
      link->kind = LinkKind203::Connector;
    if (link->kind == LinkKind203::ServiceRoute &&
        from->kind != NodeKind203::TreatmentAisle &&
        from->kind != NodeKind203::AppointmentQueue &&
        to->kind != NodeKind203::TreatmentAisle &&
        to->kind != NodeKind203::AppointmentQueue)
      link->kind = LinkKind203::Connector;
  }
  link->scheduling_loss_milli_units_day = clamp203(expected_scheduling_loss203(*link), 0,
                                 kMaxSchedulingLossMilliUnitsDay203);
}
// Placeholder connector link between two nodes, authored
// clean for the facility kind (kind, channel_class,
// service radius at catchment span,
// scheduling_loss settled, flow
// under capacity, signature new in the facility).
inline Link203 placeholder_connector_link203(
    const Facility203& facility, const std::string& from,
    const std::string& to) {
  ChannelClass203 channel_class = ChannelClass203::ServiceVehicle;
  std::int64_t circuits = 2000;
  if (facility.kind == FacilityKind203::MakeupStudio)
    channel_class = ChannelClass203::ControlConsole;
  if (facility.kind == FacilityKind203::SpaCenter) {
    channel_class = ChannelClass203::ClientAccess;
    circuits = 1000;
  }
  if (facility.kind == FacilityKind203::WellnessSalon) {
    channel_class = ChannelClass203::RemoteMonitoring;
    circuits = 1000;
  }
  const std::int64_t rating = clamp203(
      facility.catchment_span_milli_km,
      kMinServiceSpanMilliKm203,
      kMaxServiceRadiusMilliDm203);
  const std::int64_t share =
      facility.kind == FacilityKind203::MakeupStudio ? 10000 : 20000;
  Link203 link = make_link203(
      unique_link_id203(facility, "heal_tie"), "Heal connector",
      LinkKind203::Connector, channel_class, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link203* existing : distinct_links203(facility))
    signatures.insert(link_signature203(*existing));
  while (signatures.find(link_signature203(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-checkin_gate node per component where one
// exists), in node-table order.
inline std::vector<std::string> component_anchors203(
    const Facility203& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node203* node : distinct_nodes203(facility))
    node_ids.insert(node->id);
  for (const Link203* link :
       distinct_links203(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> valid;
  for (const Node203* node : distinct_nodes203(facility)) {
    if (adjacency.find(node->id) == adjacency.end()) continue;
    if (!valid.insert(node->id).second) continue;
    std::vector<std::string> clients;
    std::vector<std::string> stack;
    stack.push_back(node->id);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      clients.push_back(at);
      for (const std::string& next : adjacency[at])
        if (valid.insert(next).second) stack.push_back(next);
    }
    std::string anchor = clients.front();
    for (const std::string& client : clients) {
      const Node203* client_node = facility.find_node(client);
      if (client_node != nullptr &&
          client_node->kind != NodeKind203::CheckinGate) {
        anchor = client;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first203(State203* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err203("NullTarget", "heal_first");
  const std::vector<Diagnostic203> diagnostics =
      diagnostics203(*state);
  if (diagnostics.empty())
    return detail::err203("NoDiagnostic", "heal_first");
  const Diagnostic203 first = diagnostics.front();
  State203 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind203::CapacityExceeded: {
      if (first.entity == "facilities") {
        candidate.capacity = std::min<std::size_t>(
            kMaxFacilitys203, candidate.facilities.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Facility203& facility = candidate.facilities[first.index];
        Link203& link =
            facility.links[first.sub_index];
        const std::int64_t was =
            link.scheduling_capacity_milli_units_day;
        detail::settle_link203(&facility, &link);
        action = "raised placeholder "
                 "scheduling_capacity_milli_units_day to " +
                 std::to_string(
                     link.scheduling_capacity_milli_units_day) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Facility203& facility = candidate.facilities[first.index];
        Node203& node = facility.nodes[first.sub_index];
        const std::int64_t was_net_flow =
            node.net_resource_flow_milli_units_day;
        const std::int64_t was_stored =
            node.operating_stations_milli_units;
        detail::settle_node203(&node);
        action = "settled placeholder net_resource_flow_milli_units_day " +
                 std::to_string(node.net_resource_flow_milli_units_day) +
                 " and operating_stations_milli_units " +
                 std::to_string(node.operating_stations_milli_units) +
                 " within authored capacity for node " +
                 node.id + " in " + facility.id + " (was net resource flow " +
                 std::to_string(was_net_flow) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_facility =
            std::min<std::size_t>(
                kMaxNodesPerFacility203,
                candidate.facilities[first.index].nodes.size());
        action = "raised authored max_nodes_per_facility to " +
                 std::to_string(
                     candidate.max_nodes_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_facility =
            std::min<std::size_t>(
                kMaxLinksPerFacility203,
                candidate.facilities[first.index]
                    .links.size());
        action = "raised authored max_links_per_facility "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length203(candidate.facilities[first.index]);
        candidate.max_total_length_per_facility =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_facility to " +
            std::to_string(
                candidate.max_total_length_per_facility) +
            " (disclosed placeholder)";
      } else {
        Facility203& facility = candidate.facilities[first.index];
        const std::int64_t was =
            facility.daily_service_capacity_milli_units;
        detail::settle_facility203(&facility);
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
    case DiagnosticKind203::DuplicateFacilityId: {
      action = "dropped duplicate facility row " + first.subject +
               " (disclosed placeholder)";
      candidate.facilities.erase(
          candidate.facilities.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind203::EmptyFacilityName: {
      Facility203& facility = candidate.facilities[first.index];
      facility.name = "Unnamed facility";
      action = "authored placeholder facility name for " +
               facility.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind203::ParameterOutOfRange: {
      Facility203& facility = candidate.facilities[first.index];
      if (first.entity == "facility") {
        for (const detail::ParamDomain203& domain :
             detail::facility_domains203(facility)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::facility_field203(&facility, domain.field);
          const std::int64_t placeholder = detail::clamp203(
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
        detail::settle_facility203(&facility);
      } else if (first.entity == "node") {
        Node203& node = facility.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain203& domain :
             detail::node_domains203(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field203(&node, domain.field);
          const std::int64_t placeholder = detail::clamp203(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node203(&node);
      } else {
        Link203& link =
            facility.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain203& domain :
             detail::link_domains203(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field203(&link, domain.field);
          const std::int64_t placeholder = detail::clamp203(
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
        detail::settle_link203(&facility, &link);
      }
      break;
    }
    case DiagnosticKind203::FacilityKindConflict: {
      Facility203& facility = candidate.facilities[first.index];
      const FacilityKindRange203 range =
          facility_kind_range203(facility.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp203(*target, lo, hi);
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
      detail::settle_facility203(&facility);
      action = "authored placeholder " + fixes + " for " +
               facility.id + " facility_kind " +
               facility_kind_name203(facility.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind203::DuplicateNodeId: {
      Facility203& facility = candidate.facilities[first.index];
      action = "dropped duplicate node row " +
               facility.nodes[first.sub_index].id + " in " +
               facility.id + " (disclosed placeholder)";
      facility.nodes.erase(facility.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind203::DuplicateLink: {
      Facility203& facility = candidate.facilities[first.index];
      Link203& link = facility.links[first.sub_index];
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
            signatures.insert(detail::link_signature203(
                facility.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm203; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link203 probe = link;
          if (up <= kMaxLengthMilliKm203) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature203(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature203(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link203(&facility, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", scheduling_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind203::TopologyConflict:
    case DiagnosticKind203::SchedulingLossConflict: {
      Facility203& facility = candidate.facilities[first.index];
      if (first.entity == "node") {
        Node203& node = facility.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind203 was = node.kind;
          node.kind = was == NodeKind203::CheckinGate
                          ? NodeKind203::WelcomeLounge
                          : NodeKind203::CheckinGate;
          detail::settle_node203(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name203(node.kind)) +
                   " for node " + node.id + " in " + facility.id +
                   " (was " + node_kind_name203(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_flow =
              node.net_resource_flow_milli_units_day;
          detail::settle_node203(&node);
          action = "settled placeholder net-welcome_lounge/station_bank/station_class "
                   "for node " +
                   node.id + " in " + facility.id +
                   " (net_resource_flow_milli_units_day " +
                   std::to_string(node.net_resource_flow_milli_units_day) +
                   " was " + std::to_string(was_net_flow) +
                   ", operating_stations_milli_units " +
                   std::to_string(
                       node.operating_stations_milli_units) +
                   ", station_capacity_milli_units " +
                   std::to_string(
                       node.station_capacity_milli_units) +
                   ", disclosed placeholder)";
        }
      } else {
        Link203& link =
            facility.links[first.sub_index];
        detail::settle_link203(&facility, &link);
        action = "authored placeholder kind/channel_class/"
                 "rating/loss-share/circuit/loss settlement "
                 "for link " +
                 link.id + " in " + facility.id + " (kind " +
                 link_kind_name203(link.kind) +
                 ", channel_class " +
                 channel_class_name203(link.channel_class) +
                 ", scheduling_loss_milli_units_day " +
                 std::to_string(link.scheduling_loss_milli_units_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind203::ResourceImbalance: {
      Facility203& facility = candidate.facilities[first.index];
      const std::int64_t was_consumption =
          facility.resource_outbound_milli_units_day;
      detail::rebalance_station_class203(&facility);
      action = "rebalanced placeholder "
               "resource_outbound_milli_units_day to " +
               std::to_string(facility.resource_outbound_milli_units_day) +
               " for " + facility.id + " (was " +
               std::to_string(was_consumption) +
               ", resource inbound equals resource outbound plus resource losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind203::DanglingNode: {
      Facility203& facility = candidate.facilities[first.index];
      Link203& link = facility.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&facility](std::string* meter,
                                      const std::string& other) {
        if (facility.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node203(facility, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // checkin_gate (degree one once attached).
          facility.nodes.push_back(make_node203(
              *meter, *meter, NodeKind203::CheckinGate, 0, 0,
              facility.catchment_span_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link203(&facility, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + facility.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind203::IsolatedNode: {
      Facility203& facility = candidate.facilities[first.index];
      Node203& node = facility.nodes[first.sub_index];
      std::string target =
          detail::anchor_node203(facility, node.id);
      if (target.empty()) {
        for (const Node203* other : distinct_nodes203(facility))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id203(facility,
                                           "heal_meter");
        facility.nodes.push_back(make_node203(
            target, "Heal checkin_gate", NodeKind203::CheckinGate, 0,
            0, facility.catchment_span_milli_km, 1000000, 0));
      }
      const Link203 tie =
          detail::placeholder_connector_link203(facility, node.id,
                                           target);
      facility.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind203::WelcomeLounge) {
        node.kind = NodeKind203::CheckinGate;
        detail::settle_node203(&node);
        rekind = ", node rekinded welcome_lounge to checkin_gate";
      }
      Node203* target_node =
          detail::mutable_node203(&facility, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind203::CheckinGate &&
          node_degree203(facility, target) > 1) {
        target_node->kind = NodeKind203::WelcomeLounge;
        detail::settle_node203(target_node);
        rekind += ", target rekinded checkin_gate to welcome_lounge";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind203::DisconnectedComponent: {
      Facility203& facility = candidate.facilities[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors203(facility);
      const Link203 tie =
          detail::placeholder_connector_link203(facility, anchors[0],
                                           anchors[1]);
      facility.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node203* anchor =
            detail::mutable_node203(&facility, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind203::CheckinGate &&
            node_degree203(facility, anchors[a]) > 1) {
          anchor->kind = NodeKind203::WelcomeLounge;
          detail::settle_node203(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded checkin_gate to welcome_lounge";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind203::CongestionRisk:
    case DiagnosticKind203::StationSaturationRisk:
    case DiagnosticKind203::TemperatureConflict: {
      Facility203& facility = candidate.facilities[first.index];
      Node203& node = facility.nodes[first.sub_index];
      const std::int64_t was_service_readiness_share =
          node.service_readiness_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node203(&node, facility.kind);
      if (node.kind == NodeKind203::StationBank &&
          node.station_class != StationClass203::Empty) {
        if (facility.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = facility.temperature_milli_c;
        if (facility.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = facility.temperature_milli_c;
      }
      action =
          std::string("settled placeholder station_class "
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
  const std::string error = validate_state203(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count203(candidate) >= diagnostics.size())
    return detail::err203(
        "HealNotReducing",
        std::string(diagnostic_kind_name203(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name203(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_beauty_appointment_scheduling203() {
  return detail::err203(
      "RuntimeBeautyAppointmentSchedulingRefused",
      "authored_only=true:runtime_beauty_appointment_scheduling=NOT_DONE");
}
inline std::string claim_beauty_simulation203() {
  return detail::err203(
      "BeautySimulationRefused",
      "authored_only=true:beauty_simulation=NOT_DONE");
}
inline std::string claim_persistence203() {
  return detail::err203("PersistenceRefused",
                        "serialize203=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window203() {
  return detail::err203("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe203(const State203& state) {
  const Summary203 summary = summary203(state);
  return "Beauty203 facilities=" +
         std::to_string(summary.facility_count) + " distinct=" +
         std::to_string(summary.distinct_facility_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_client_demand_milli_units=" +
         std::to_string(
             summary.total_daily_client_demand_milli_units) +
         " mean_daily_client_demand_milli_units=" +
         std::to_string(
             summary.mean_daily_client_demand_milli_units) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " station_banks=" +
         std::to_string(summary.station_bank_count) +
         " mean_station_stage_milli=" +
         std::to_string(summary.mean_station_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_beauty_appointment_scheduling=NOT_DONE "
         "beauty_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe203 {
  bool drawn = false;
  std::string title;
  std::vector<FacilityRow203> facility_rows;
  std::vector<LinkRow203> link_rows;
  std::vector<NodeRow203> node_rows;
  std::vector<Diagnostic203> diagnostics;
  Summary203 summary;
  std::size_t facility_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_client_demand_milli_units = 0;
  std::int64_t mean_daily_client_demand_milli_units = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t appointment_bank_count = 0;
  std::int64_t mean_station_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult203 {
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
inline void apply_edit203(State203* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text203(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_facility_id203(
    const State203& state, const std::string& base) {
  if (state.find_facility(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_facility(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note203(
    const FacilityEvaluation203& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateFacilityId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult203 render_section203(
    State203* state, Probe203* probe = nullptr) {
  SectionResult203 result;
  Probe203 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe203();
  if (state == nullptr) {
    result.error = detail::err203("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Beauty facilities (203)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Beauty facilities (203)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "encounter157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174/rail175/airport176/basestation177/waterworks178/firerescue179/hospital180/school181/police182/tourism183/retail185/food186/hotel187/office188/residential189/factory190/powerplant191/recycling192/park193/cemetery194/worship195/theatre196/library197/museum198/zoo199/amusement200/cinema201; authored_only, "
      "runtime beauty/appointment scheduling NOT_DONE, "
      "beauty simulation NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##203"))
    detail::apply_edit203(
        state, load_demo203(state),
        "loaded authored demo (11 facility rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or energized)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##203"))
    detail::apply_edit203(state, clear203(state),
                          "cleared to no facility "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##203")) {
    std::string healed;
    const std::string error = heal_first203(state, &healed);
    detail::apply_edit203(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Barbershop Facility##203")) {
    const std::string id =
        detail::unique_facility_id203(*state, "barbershop");
    Facility203 facility = make_facility203(
        id, id, FacilityKind203::Barbershop, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    facility.nodes.push_back(make_node203(
        "supply_dock_node", "SupplyDock", NodeKind203::SupplyDock,
        -12000000, 0, 10000, 5000000, 4000000));
    facility.nodes.push_back(make_node203(
        "appointment_queue_node", "AppointmentQueue", NodeKind203::AppointmentQueue,
        0, 0, 10000, 6000000, 0));
    facility.nodes.push_back(make_node203(
        "appointment_bank", "AppointmentBank", NodeKind203::AppointmentBank, 10000000, 0,
        350000, 3000000, -2500000));
    facility.nodes.push_back(make_node203(
        "station_bank_node", "StationBank", NodeKind203::StationBank, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    facility.links.push_back(make_link203(
        "inbound_resource", "Inbound resource route", LinkKind203::EntryRoute,
        ChannelClass203::ServiceVehicle, "supply_dock_node", "appointment_queue_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link203(
        "appointment_bank_feed", "AppointmentBank feed", LinkKind203::StaffRoute,
        ChannelClass203::ServiceVehicle, "appointment_queue_node", "appointment_bank", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link203(
        "station_bank_tie", "StationBank connector", LinkKind203::Connector,
        ChannelClass203::SupplyVan, "appointment_queue_node", "station_bank_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit203(
        state, add_facility203(state, facility),
        "added barbershop facility " + id +
            " (supply_dock/appointment_queue/appointment_bank/station_bank nodes, "
            "entry_route/staff_route/connector links)");
  }

  const std::vector<FacilityRow203> facility_rows =
      facility_rows203(*state);
  const std::vector<LinkRow203> link_rows =
      link_rows203(*state);
  const std::vector<NodeRow203> node_rows =
      node_rows203(*state);
  const std::vector<Diagnostic203> diagnostics =
      diagnostics203(*state);
  const Summary203 summary = summary203(*state);
  probe->facility_rows = facility_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->facility_count = summary.facility_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_client_demand_milli_units =
      summary.total_daily_client_demand_milli_units;
  probe->mean_daily_client_demand_milli_units =
      summary.mean_daily_client_demand_milli_units;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->appointment_bank_count = summary.appointment_bank_count;
  probe->mean_station_stage_milli =
      summary.mean_station_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu facility definitions (%zu distinct, known "
      "total daily client demand %lld milli units, mean "
      "daily client demand %lld, total site area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu station-bank nodes, mean readiness stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu facility, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.facility_count, summary.distinct_facility_count,
      static_cast<long long>(
          summary.total_daily_client_demand_milli_units),
      static_cast<long long>(
          summary.mean_daily_client_demand_milli_units),
      static_cast<long long>(summary.total_site_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_facility_count, summary.node_count,
      summary.station_bank_count,
      static_cast<long long>(
          summary.mean_station_stage_milli),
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
            "##beauty203_connectivity", ImVec2(0.0f, canvas_h),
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
        const Facility203& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation203 evaluation =
            evaluate_facility203(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, operational_power %lld)",
            facility.id.c_str(),
            facility_kind_name203(facility.kind),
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
              detail::withheld_note203(evaluation, duplicate);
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
              std::to_string(evaluation.station_bank_count) +
              " station-bank nodes, mean readiness stage " +
              std::to_string(
                  evaluation.mean_station_stage_milli);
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
            "##beauty203_links", ImVec2(0.0f, canvas_h), true,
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
        const Facility203& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation203 evaluation =
            evaluate_facility203(*state, facility.id);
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
          for (const Link203* link :
               distinct_links203(facility)) {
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
              detail::withheld_note203(evaluation, duplicate);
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
        "(entry_route orange, staff_route yellow, "
        "connector blue, client_route grey, "
        "service_route purple, access_route red); "
        "withheld facilities are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic203& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!facility_rows.empty() &&
      ImGui::BeginTable("##beauty203_facilities_table", 7,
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
    for (const FacilityRow203& row : facility_rows) {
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
              row.daily_client_demand_milli_units));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text203(row.status);
      ++result.facility_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##beauty203_links_table", 7,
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
    for (const LinkRow203& row : link_rows) {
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
      detail::status_text203(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Station-bank table: authored station-class definitions
  // (station_class, station stage, service readiness share, congestion /
  // therapist need, temperature window) per station_class
  // node; empty nodes are in the node rows.
  {
    std::size_t station_class_rows = 0;
    for (const NodeRow203& row : node_rows)
      if (row.kind == "station_bank") ++station_class_rows;
    if (station_class_rows > 0 &&
        ImGui::BeginTable("##beauty203_station_banks_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Facility",
                              ImGuiTableColumnFlags_WidthFixed,
                              192.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("StationClass",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / service readiness share",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Service / therapist need",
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
      for (const NodeRow203& row : node_rows) {
        if (row.kind != "station_bank") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.facility_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.station_class.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.station_stage_milli),
            static_cast<long long>(
                row.service_readiness_share_milli_permille));
        ImGui::TableSetColumnIndex(4);
        ImGui::Text(
            "%lld milli units/day, %lld milli h/day",
            static_cast<long long>(
                row.scheduling_need_milli_units_day),
            static_cast<long long>(
                row.therapist_need_milli_units_day));
        ImGui::TableSetColumnIndex(5);
        ImGui::Text(
            "%lld..%lld milli C",
            static_cast<long long>(row.temp_min_milli_c),
            static_cast<long long>(row.temp_max_milli_c));
        ImGui::TableSetColumnIndex(6);
        ImGui::TextUnformatted(row.kind.c_str());
        ImGui::TableSetColumnIndex(7);
        detail::status_text203(row.status);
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
  probe->footer = describe203(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::beauty203
