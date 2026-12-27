#pragma once

// Shuttleforge editor, 195th cut B group
// (2026-12-28): editor worship
// upgrade (worship facility network definitions, node table with
// authored seat-class definitions, route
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
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section and the firerescue179 fire/rescue section and the hospital180 hospital section and the school181 school section and the police182 police section and the tourism183 tourism section, the retail185 retail section, the food186 food section and the hotel187 hotel section, the office188 office section and the residential189 residential section and the factory190 factory section and the powerplant191 powerplant section and the recycling192 recycling section and the park193 park section and the cemetery194 cemetery section), not a new panel: worship facilities
// carry what the ecology / agriculture
// / fisheries / mining / logistics / port
// sections author, so the worship facility definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a worship facility; no node table, no seat-class
// definition, no route link and no
// resource balance exists in the editor):
//   - facility definitions: id / name / kind
//     (temple, monastery, shrine,
//     church, mosque, prayer_hall, religious_school
//     or chapel) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- catchment span in
//     milli km [100, 1000000], site area
//     in milli m2 [1, 400000000000],
//     operational power in milli kW [0, 300000],
//     daily visit demand and authored daily service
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
//     facility_kind_range195: a mosque
//     authors catchment span at least 10000 milli km
//     (10 km) and operational power at least
//     30000 milli kW, a shrine catchment span at
//     most 35000 milli km (35 km shrine
//     window) and at least ten percent availability
//     share, a chapel ambient at most
//     5 deg C (cold-climate chapel window), a temple catchment span at
//     least 110000 milli km (110 km)), else
//     FacilityKindConflict. Authored resource must
//     conserve exactly: resource inbound equals
//     resource outbound plus resource losses, else
//     ResourceImbalance; authored daily visit
//     demand over the authored daily service
//     capacity is CapacityExceeded;
//   - a node table per facility: node id, name,
//     kind (worship_gate / reception_desk / assembly_hall /
//     aisle_corridor / queue_line / supply_dock /
//     service_bank / seat_bank), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], service_readiness_share
//     in milli permille [100, 1000000], scheduling
//     capacity in milli units/day [0, 1000000000],
//     signed net resource flow in milli units/day
//     [-1000000000, 1000000000] (positive =
//     supply_dock supply or seat_bank release,
//     negative = service_bank draw or seat_bank
//     filling), occupied seats and seat capacity
//     in milli units [0, 1000000000000], and an
//     authored seat-class definition: seat_class (empty /
//     standard_seat / alcove_seat / family_seat / member_seat / honor_seat
//     / accessible_seat / reserve_seat), seat stage in
//     milli stages [0, 5000] (1000 installed, 2000
//     arranged, 3000 ready, 4000 in service, 5000
//     complete), scheduling need in milli
//     units/day [0, 20000], staff need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a seat_bank authors a
//     non-empty seat class (with stage at least 1000
//     and positive service / staff need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. A seat_class
//     node whose service_readiness_share is below twenty
//     milli permille per milli units/day of service
//     need is CongestionRisk; occupied seats above
//     900 permille of seat capacity
//     (alcove_seat seat_class and prayer_hall facilities
//     exempt) is SeatSaturationRisk; an inverted temperature
//     window, or facility ambient temperature
//     outside the seat-class window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a reception_desk with degree
//     above one or an worship_gate with degree below
//     two is TopologyConflict. Net resource flow must
//     agree with the node kind (an supply_dock
//     never authors negative net resource flow, a
//     service_bank never positive, worship_gate /
//     reception_desk / assembly_hall / aisle_corridor /
//     queue_line author exactly zero, a
//     seat_bank may fill or release), else
//     TopologyConflict; net resource flow beyond the
//     authored scheduling capacity is
//     CapacityExceeded. Only a seat_bank may
//     author occupied seats or seat capacity,
//     occupied seats over seat capacity is
//     CapacityExceeded, and a seat_bank flowing
//     with no seat capacity is
//     TopologyConflict;
//   - a route link table per facility:
//     link id, name, kind (entry_route /
//     staff_route / connector / attendee_route /
//     service_route / access_route), channel_class
//     (service_vehicle / staff_shuttle / shuttle_van /
//     attendee_access / control_console / remote_monitoring), from /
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
//     outside a monastery / shrine / church
//     / religious_school facility, a control_console outside
//     an prayer_hall / shrine / church facility
//     or a non-control_console channel_class inside an prayer_hall,
//     a mosque link service over 30000 or a
//     chapel link over 10000 milli km, a
//     prayer_hall scheduling-loss share over 40000 milli
//     permille, a fractional leg count, a
//     self-loop, a service radius under the
//     catchment span, a attendee_route
//     touching no assembly_hall node, an service_route
//     touching no aisle_corridor or queue_line node)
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
//     supply_dock / service_bank / seat_bank node
//     counts, total signed net resource flow, total
//     occupied seats and seat capacity, occupancy
//     fill in permille, mean seat stage and
//     mean staff need over seat-bank nodes, total
//     seat scheduling need, total link length,
//     mean service radius, total link resource flow
//     and scheduling capacity, resource balance residual,
//     demand ratio in permille (daily visit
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
//     authored-data arithmetic, not a worship / staff or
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
//     occupied seats),
//     congestion risk, seat_saturation and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed link;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize195).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; facility kind and
//     every facility parameter are authored
//     atomically, a node kind, seat-class definition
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
// Honest limits: runtime worship/seat scheduling
// NOT_DONE (nothing here moves a seat class, advances
// a seat stage or touches a solver),
// worship simulation NOT_DONE (no resource
// moves over time, no occupied seats fill or
// releases, no service_readiness_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize195 is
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

namespace wf::editor::worship195 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeWorshipSchedulingDone = false;
inline constexpr bool kWorshipSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredFacilityOnly = true;
inline constexpr std::size_t kAppPanelCount195 = 68;
inline constexpr std::size_t kI18nEntryCount195 = 114;
inline constexpr std::size_t kCjkMergeCount195 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxFacilitys195 = 256;
inline constexpr std::size_t kMaxNodesPerFacility195 = 1024;
inline constexpr std::size_t kMaxLinksPerFacility195 = 2048;
inline constexpr std::size_t kMaxIdLength195 = 64;
inline constexpr std::size_t kMaxNodeIdLength195 = 48;
inline constexpr std::size_t kMaxNameLength195 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinServiceSpanMilliKm195 = 100;
inline constexpr std::int64_t kMaxServiceSpanMilliKm195 =
    1000000;
inline constexpr std::int64_t kMaxSiteAreaMilliM2195 =
    400000000000LL;
inline constexpr std::int64_t kMaxOperatingPowerMilliKw195 = 300000;
inline constexpr std::int64_t kMaxDailyVisitMilliUnits195 =
    2000000000000LL;
inline constexpr std::int64_t kMaxSeatClassMilliUnitsDay195 =
    2000000000000LL;
inline constexpr std::int64_t kMaxAvailabilityShareMilliPermille195 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC195 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC195 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM195 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliUnitsDay195 =
    1000000000;
inline constexpr std::int64_t kMaxNetResourceFlowMilliUnitsDay195 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm195 = 10000000;
inline constexpr std::int64_t kMinLegCountMilli195 = 1000;
inline constexpr std::int64_t kMaxLegCountMilli195 = 20000;
inline constexpr std::int64_t kMinShiftCapacityMilliPersons195 = 1000;
inline constexpr std::int64_t kMaxShiftCapacityMilliPersons195 = 200000;
inline constexpr std::int64_t kMaxServiceRadiusMilliDm195 =
    1000000;
inline constexpr std::int64_t kMaxSchedulingLossShareMilliPermille195 = 200000;
inline constexpr std::int64_t kMaxLinkFlowMilliUnitsDay195 =
    1000000000;
inline constexpr std::int64_t kMaxSchedulingLossMilliUnitsDay195 = 1000000000;
inline constexpr std::int64_t
    kMaxOccupiedSeatsMilliUnits195 = 1000000000000LL;
inline constexpr std::int64_t kMaxMosqueServiceRadiusMilliDm195 = 30000;
inline constexpr std::int64_t kMaxChapelServiceRadiusMilliDm195 =
    10000;
inline constexpr std::int64_t kMaxPrayerHallSchedulingLossShareMilliPermille195 =
    40000;
inline constexpr std::int64_t kMinServiceReadinessShareMilliPermille195 = 100;
inline constexpr std::int64_t kMaxServiceReadinessShareMilliPermille195 =
    1000000;
inline constexpr std::int64_t kMaxSeatStageMilli195 = 5000;
inline constexpr std::int64_t kMaxSchedulingNeedMilliUnitsDay195 = 20000;
inline constexpr std::int64_t kMaxStaffNeedMilliUnitsDay195 = 24000;
// Low-grade threshold: service readiness share (milli
// permille) below this factor times the seat_class
// scheduling need (milli units/day) is CongestionRisk.
inline constexpr std::int64_t kCongestionPerSchedulingNeed195 = 20;
inline constexpr std::int64_t
    kSeatSaturationOccupancyPermille195 = 900;

enum class FacilityKind195 {
  Temple,
  Monastery,
  Shrine,
  Church,
  Mosque,
  PrayerHall,
  ReligiousSchool,
  Chapel,
};

inline const char* facility_kind_name195(FacilityKind195 facility_kind) {
  switch (facility_kind) {
    case FacilityKind195::Temple: return "temple";
    case FacilityKind195::Monastery: return "monastery";
    case FacilityKind195::Shrine: return "shrine";
    case FacilityKind195::Church: return "church";
    case FacilityKind195::Mosque: return "mosque";
    case FacilityKind195::PrayerHall: return "prayer_hall";
    case FacilityKind195::ReligiousSchool: return "religious_school";
    case FacilityKind195::Chapel: return "chapel";
  }
  return "temple";
}

// Window that defines a facility_kind. A facility
// authored outside its window is a
// FacilityKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct FacilityKindRange195 {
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

inline FacilityKindRange195 facility_kind_range195(
    FacilityKind195 facility_kind) {
  switch (facility_kind) {
    case FacilityKind195::Temple:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case FacilityKind195::Monastery:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case FacilityKind195::Shrine:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case FacilityKind195::Church:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case FacilityKind195::Mosque:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case FacilityKind195::PrayerHall:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case FacilityKind195::ReligiousSchool:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case FacilityKind195::Chapel:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind195 {
  WorshipGate,
  ReceptionDesk,
  AssemblyHall,
  AisleCorridor,
  QueueLine,
  SupplyDock,
  ServiceBank,
  SeatBank,
};

inline const char* node_kind_name195(NodeKind195 kind) {
  switch (kind) {
    case NodeKind195::WorshipGate: return "worship_gate";
    case NodeKind195::ReceptionDesk: return "reception_desk";
    case NodeKind195::AssemblyHall:
      return "assembly_hall";
    case NodeKind195::AisleCorridor: return "aisle_corridor";
    case NodeKind195::QueueLine: return "queue_line";
    case NodeKind195::SupplyDock: return "supply_dock";
    case NodeKind195::ServiceBank: return "service_bank";
    case NodeKind195::SeatBank: return "seat_bank";
  }
  return "worship_gate";
}

enum class LinkKind195 {
  EntryRoute,
  StaffRoute,
  Connector,
  AttendeeRoute,
  ServiceRoute,
  AccessRoute,
};

inline const char* link_kind_name195(LinkKind195 kind) {
  switch (kind) {
    case LinkKind195::EntryRoute: return "entry_route";
    case LinkKind195::StaffRoute: return "staff_route";
    case LinkKind195::Connector: return "connector";
    case LinkKind195::AttendeeRoute:
      return "attendee_route";
    case LinkKind195::ServiceRoute:
      return "service_route";
    case LinkKind195::AccessRoute: return "access_route";
  }
  return "entry_route";
}

enum class ChannelClass195 {
  ServiceVehicle,
  StaffShuttle,
  ShuttleVan,
  AttendeeAccess,
  ControlConsole,
  RemoteMonitoring,
};

inline const char* channel_class_name195(ChannelClass195 channel_class) {
  switch (channel_class) {
    case ChannelClass195::ServiceVehicle: return "service_vehicle";
    case ChannelClass195::StaffShuttle: return "staff_shuttle";
    case ChannelClass195::ShuttleVan: return "shuttle_van";
    case ChannelClass195::AttendeeAccess: return "attendee_access";
    case ChannelClass195::ControlConsole: return "control_console";
    case ChannelClass195::RemoteMonitoring: return "remote_monitoring";
  }
  return "service_vehicle";
}

enum class SeatClass195 {
  Empty,
  StandardSeat,
  AlcoveSeat,
  FamilySeat,
  MemberSeat,
  HonorSeat,
  AccessibleSeat,
  ReserveSeat,
};

inline const char* seat_class_name195(SeatClass195 seat_class) {
  switch (seat_class) {
    case SeatClass195::Empty: return "empty";
    case SeatClass195::StandardSeat: return "standard_seat";
    case SeatClass195::AlcoveSeat: return "alcove_seat";
    case SeatClass195::FamilySeat: return "family_seat";
    case SeatClass195::MemberSeat: return "member_seat";
    case SeatClass195::HonorSeat: return "honor_seat";
    case SeatClass195::AccessibleSeat: return "accessible_seat";
    case SeatClass195::ReserveSeat: return "reserve_seat";
  }
  return "empty";
}

enum class DiagnosticKind195 {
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
  SeatSaturationRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name195(
    DiagnosticKind195 kind) {
  switch (kind) {
    case DiagnosticKind195::DuplicateFacilityId:
      return "DuplicateFacilityId";
    case DiagnosticKind195::EmptyFacilityName:
      return "EmptyFacilityName";
    case DiagnosticKind195::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind195::FacilityKindConflict:
      return "FacilityKindConflict";
    case DiagnosticKind195::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind195::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind195::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind195::SchedulingLossConflict:
      return "SchedulingLossConflict";
    case DiagnosticKind195::ResourceImbalance:
      return "ResourceImbalance";
    case DiagnosticKind195::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind195::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind195::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind195::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind195::CongestionRisk:
      return "CongestionRisk";
    case DiagnosticKind195::SeatSaturationRisk:
      return "SeatSaturationRisk";
    case DiagnosticKind195::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err195(const char* name,
                          const std::string& detail) {
  return std::string("Worship195") + name + ":" + detail;
}
inline bool valid_id195(const std::string& id,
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
inline bool blank195(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free195(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp195(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node195 {
  std::string id;
  std::string name;
  NodeKind195 kind = NodeKind195::WorshipGate;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t service_readiness_share_milli_permille = 10000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  // Signed net resource flow: positive supply_dock
  // response or seat_bank release, negative seat_class
  // uptake or seat_bank filling, zero for
  // passive node kinds.
  std::int64_t net_resource_flow_milli_units_day = 0;
  // SeatBank only: occupied seats never above
  // seat_bank capacity (CapacityExceeded).
  std::int64_t occupied_seats_milli_units = 0;
  std::int64_t seat_capacity_milli_units = 0;
  // Authored seat-class definition. Only a seat_bank
  // authors a non-empty seat class; every other node
  // authors empty with zero stage and needs.
  SeatClass195 seat_class = SeatClass195::Empty;
  std::int64_t seat_stage_milli = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t staff_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node195& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           service_readiness_share_milli_permille == o.service_readiness_share_milli_permille &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           net_resource_flow_milli_units_day == o.net_resource_flow_milli_units_day &&
           occupied_seats_milli_units ==
               o.occupied_seats_milli_units &&
           seat_capacity_milli_units ==
               o.seat_capacity_milli_units &&
           seat_class == o.seat_class &&
           seat_stage_milli == o.seat_stage_milli &&
           scheduling_need_milli_units_day ==
               o.scheduling_need_milli_units_day &&
           staff_need_milli_units_day ==
               o.staff_need_milli_units_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link195 {
  std::string id;
  std::string name;
  LinkKind195 kind = LinkKind195::EntryRoute;
  ChannelClass195 channel_class = ChannelClass195::ServiceVehicle;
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
  bool operator==(const Link195& o) const {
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

struct Facility195 {
  std::string id;
  std::string name;
  FacilityKind195 kind = FacilityKind195::Monastery;
  std::int64_t catchment_span_milli_km = 10000;
  std::int64_t site_area_milli_m2 = 5000000;
  std::int64_t operational_power_milli_kw = 50000;
  std::int64_t daily_visit_demand_milli_units = 60000000;
  // Authored daily capacity, milli units per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_service_capacity_milli_units = 120000000;
  std::int64_t resource_inbound_milli_units_day = 70000000;
  std::int64_t resource_outbound_milli_units_day = 60000000;
  std::int64_t resource_losses_milli_units_day = 10000000;
  std::int64_t availability_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node195> nodes;
  std::vector<Link195> links;
  const Node195* find_node(const std::string& node_id) const {
    for (const Node195& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link195* find_link(
      const std::string& link_id) const {
    for (const Link195& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Facility195& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           catchment_span_milli_km == o.catchment_span_milli_km &&
           site_area_milli_m2 == o.site_area_milli_m2 &&
           operational_power_milli_kw == o.operational_power_milli_kw &&
           daily_visit_demand_milli_units ==
               o.daily_visit_demand_milli_units &&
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

struct State195 {
  std::size_t capacity = 64;  // authored facility rows
  // Authored node / link bounds per facility.
  std::size_t max_nodes_per_facility = 128;
  std::size_t max_links_per_facility = 256;
  // Authored total-length bound per facility, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_facility = 100000000;
  std::vector<Facility195> facilities;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateFacilityId diagnostic, never used.
  const Facility195* find_facility(const std::string& id) const {
    for (const Facility195& facility : facilities)
      if (facility.id == id) return &facility;
    return nullptr;
  }
  bool operator==(const State195& o) const {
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

inline State195 make_default_state195() { return State195(); }

inline Node195 make_node195(
    const std::string& id, const std::string& name,
    NodeKind195 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t service_readiness_share_milli_permille,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t net_resource_flow_milli_units_day,
    std::int64_t occupied_seats_milli_units = 0,
    std::int64_t seat_capacity_milli_units = 0) {
  Node195 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.service_readiness_share_milli_permille = service_readiness_share_milli_permille;
  node.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  node.net_resource_flow_milli_units_day = net_resource_flow_milli_units_day;
  node.occupied_seats_milli_units = occupied_seats_milli_units;
  node.seat_capacity_milli_units = seat_capacity_milli_units;
  if (kind == NodeKind195::SeatBank) {
    // Church seat-class definition for a seat class
    // node; set_node195 authors it atomically
    // when a different seat class is wanted.
    node.seat_class = SeatClass195::StandardSeat;
    node.seat_stage_milli = 3000;
    node.scheduling_need_milli_units_day = 5000;
    node.staff_need_milli_units_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link195 make_link195(
    const std::string& id, const std::string& name,
    LinkKind195 kind, ChannelClass195 channel_class,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t leg_count_milli, std::int64_t shift_capacity_milli_persons,
    std::int64_t service_radius_milli_km,
    std::int64_t scheduling_loss_share_milli_permille,
    std::int64_t scheduling_flow_milli_units_day,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t scheduling_loss_milli_units_day) {
  Link195 link;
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

inline Facility195 make_facility195(
    const std::string& id, const std::string& name,
    FacilityKind195 kind, std::int64_t catchment_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t operational_power_milli_kw,
    std::int64_t daily_visit_demand_milli_units,
    std::int64_t daily_service_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Facility195 facility;
  facility.id = id;
  facility.name = name;
  facility.kind = kind;
  facility.catchment_span_milli_km = catchment_span_milli_km;
  facility.site_area_milli_m2 = site_area_milli_m2;
  facility.operational_power_milli_kw = operational_power_milli_kw;
  facility.daily_visit_demand_milli_units =
      daily_visit_demand_milli_units;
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
inline std::vector<const Node195*> distinct_nodes195(
    const Facility195& facility) {
  std::vector<const Node195*> out;
  std::set<std::string> seen;
  for (const Node195& node : facility.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link195*> distinct_links195(
    const Facility195& facility) {
  std::vector<const Link195*> out;
  std::set<std::string> seen;
  for (const Link195& link : facility.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree195(const Facility195& facility,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node195* node : distinct_nodes195(facility))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link195* link :
       distinct_links195(facility)) {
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
inline std::size_t component_count195(
    const Facility195& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node195* node : distinct_nodes195(facility))
    node_ids.insert(node->id);
  for (const Link195* link :
       distinct_links195(facility)) {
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

inline std::size_t node_kind_count195(const Facility195& facility,
                                      NodeKind195 kind) {
  std::size_t count = 0;
  for (const Node195* node : distinct_nodes195(facility))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count195(
    const Facility195& facility, LinkKind195 kind) {
  std::size_t count = 0;
  for (const Link195* link :
       distinct_links195(facility))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count195(
    const Facility195& facility) {
  std::set<int> seen;
  for (const Node195* node : distinct_nodes195(facility))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count195(
    const Facility195& facility) {
  std::set<int> seen;
  for (const Link195* link :
       distinct_links195(facility))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_channel_class_count195(
    const Facility195& facility) {
  std::set<int> seen;
  for (const Link195* link :
       distinct_links195(facility))
    seen.insert(static_cast<int>(link->channel_class));
  return seen.size();
}

inline std::int64_t total_length195(
    const Facility195& facility) {
  std::int64_t total = 0;
  for (const Link195* link :
       distinct_links195(facility))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_scheduling_flow195(
    const Facility195& facility) {
  std::int64_t total = 0;
  for (const Link195* link :
       distinct_links195(facility))
    total += link->scheduling_flow_milli_units_day;
  return total;
}

inline std::int64_t total_link_scheduling_capacity195(
    const Facility195& facility) {
  std::int64_t total = 0;
  for (const Link195* link :
       distinct_links195(facility))
    total += link->scheduling_capacity_milli_units_day;
  return total;
}

// Mean link service radius, milli km; zero with
// no links.
inline std::int64_t mean_service_radius195(
    const Facility195& facility) {
  const std::size_t count = distinct_links195(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link195* link :
       distinct_links195(facility))
    total += link->service_radius_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_leg_count195(
    const Facility195& facility) {
  const std::size_t count = distinct_links195(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link195* link :
       distinct_links195(facility))
    total += link->leg_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// SeatClass inbound minus resource outbound minus resource losses
// losses,
// milli units per day; zero is exact authored
// resource conservation.
inline std::int64_t resource_residual195(
    const Facility195& facility) {
  return facility.resource_inbound_milli_units_day -
         facility.resource_outbound_milli_units_day -
         facility.resource_losses_milli_units_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille195(
    const Facility195& facility) {
  if (facility.daily_service_capacity_milli_units <= 0) return 0;
  return facility.daily_visit_demand_milli_units * 1000 /
         facility.daily_service_capacity_milli_units;
}

// Authored scheduling_loss at the authored worship_gate and scheduling_loss
// share, milli units/day: scheduling_flow_milli_units_day *
// scheduling_loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored scheduling_loss is returned so no
// scheduling_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_scheduling_loss195(const Link195& link) {
  if (link.scheduling_flow_milli_units_day < 0 ||
      link.scheduling_flow_milli_units_day > kMaxLinkFlowMilliUnitsDay195 ||
      link.scheduling_loss_share_milli_permille < 0 ||
      link.scheduling_loss_share_milli_permille >
          kMaxSchedulingLossShareMilliPermille195)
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
inline std::int64_t connectivity_permille195(
    const Facility195& facility) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links195(facility).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count195(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count195(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_channel_class_count195(facility)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count195(facility);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille195(
    const Facility195& facility) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille195(facility) / 2);
  const std::int64_t score =
      connectivity_permille195(facility) - penalty;
  return score < 0 ? 0 : score;
}

// Mean seat stage over distinct seat-bank nodes,
// milli stages; zero with no seat-bank node.
inline std::int64_t mean_seat_stage195(
    const Facility195& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node195* node : distinct_nodes195(facility))
    if (node->kind == NodeKind195::SeatBank) {
      total += node->seat_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock scheduling need over distinct
// seat-bank nodes, milli units/day.
inline std::int64_t total_scheduling_need195(
    const Facility195& facility) {
  std::int64_t total = 0;
  for (const Node195* node : distinct_nodes195(facility))
    if (node->kind == NodeKind195::SeatBank)
      total += node->scheduling_need_milli_units_day;
  return total;
}

// Mean staff need over distinct seat-bank nodes,
// milli units/day; zero with no seat-bank node.
inline std::int64_t mean_staff_need195(
    const Facility195& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node195* node : distinct_nodes195(facility))
    if (node->kind == NodeKind195::SeatBank) {
      total += node->staff_need_milli_units_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state195(const State195& state) {
  if (!state.authored_only)
    return detail::err195("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxFacilitys195)
    return detail::err195(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_facility < 1 ||
      state.max_nodes_per_facility > kMaxNodesPerFacility195)
    return detail::err195(
        "MaxNodesInvalid",
        "max_nodes_per_facility=" +
            std::to_string(state.max_nodes_per_facility));
  if (state.max_links_per_facility < 1 ||
      state.max_links_per_facility >
          kMaxLinksPerFacility195)
    return detail::err195(
        "MaxLinksInvalid",
        "max_links_per_facility=" +
            std::to_string(state.max_links_per_facility));
  if (state.max_total_length_per_facility < 1 ||
      state.max_total_length_per_facility > 4000000000000LL)
    return detail::err195(
        "MaxTotalLengthInvalid",
        "max_total_length_per_facility=" +
            std::to_string(state.max_total_length_per_facility));
  if (state.facilities.size() > kMaxFacilitys195)
    return detail::err195(
        "FacilityCountOverCap",
        "count=" + std::to_string(state.facilities.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Facility195& facility : state.facilities) {
    if (!detail::valid_id195(facility.id, kMaxIdLength195))
      return detail::err195("FacilityIdInvalid",
                            "id=" + facility.id);
    if (facility.name.size() > kMaxNameLength195 ||
        !detail::control_free195(facility.name))
      return detail::err195("FacilityNameInvalid",
                            "id=" + facility.id);
    if (!wide(facility.catchment_span_milli_km) ||
        !wide(facility.site_area_milli_m2) ||
        !wide(facility.operational_power_milli_kw) ||
        !wide(facility.daily_visit_demand_milli_units) ||
        !wide(facility.daily_service_capacity_milli_units) ||
        !wide(facility.resource_inbound_milli_units_day) ||
        !wide(facility.resource_outbound_milli_units_day) ||
        !wide(facility.resource_losses_milli_units_day) ||
        !wide(facility.availability_share_milli_permille) ||
        !wide(facility.temperature_milli_c))
      return detail::err195("FacilityParameterInvalid",
                            "id=" + facility.id);
    if (facility.nodes.size() > kMaxNodesPerFacility195)
      return detail::err195(
          "NodeCountOverCap",
          "id=" + facility.id +
              ":count=" + std::to_string(facility.nodes.size()));
    for (const Node195& node : facility.nodes) {
      if (!detail::valid_id195(node.id, kMaxNodeIdLength195))
        return detail::err195(
            "NodeIdInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength195 ||
          !detail::control_free195(node.name))
        return detail::err195(
            "NodeNameInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.service_readiness_share_milli_permille) ||
          !wide(node.scheduling_capacity_milli_units_day) ||
          !wide(node.net_resource_flow_milli_units_day) ||
          !wide(node.occupied_seats_milli_units) ||
          !wide(node.seat_capacity_milli_units) ||
          !wide(node.seat_stage_milli) ||
          !wide(node.scheduling_need_milli_units_day) ||
          !wide(node.staff_need_milli_units_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err195(
            "NodeParameterInvalid",
            "facility=" + facility.id + ":node=" + node.id);
    }
    if (facility.links.size() > kMaxLinksPerFacility195)
      return detail::err195(
          "LinkCountOverCap",
          "id=" + facility.id + ":count=" +
              std::to_string(facility.links.size()));
    for (const Link195& link : facility.links) {
      if (!detail::valid_id195(link.id, kMaxNodeIdLength195))
        return detail::err195(
            "LinkIdInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength195 ||
          !detail::control_free195(link.name))
        return detail::err195(
            "LinkNameInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (!detail::valid_id195(link.from_node,
                               kMaxNodeIdLength195) ||
          !detail::valid_id195(link.to_node,
                               kMaxNodeIdLength195))
        return detail::err195(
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
        return detail::err195(
            "LinkParameterInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic195 {
  DiagnosticKind195 kind =
      DiagnosticKind195::ParameterOutOfRange;
  std::string entity;     // facility / node / link / facilities
  std::string subject;    // facility id (or facilities)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // facility row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic195 make_diagnostic195(
    DiagnosticKind195 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic195 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err195(diagnostic_kind_name195(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain195 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain195> facility_domains195(
    const Facility195& facility) {
  std::vector<ParamDomain195> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain195 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("catchment_span_milli_km", facility.catchment_span_milli_km,
      kMinServiceSpanMilliKm195, kMaxServiceSpanMilliKm195);
  add("site_area_milli_m2", facility.site_area_milli_m2,
      1, kMaxSiteAreaMilliM2195);
  add("operational_power_milli_kw", facility.operational_power_milli_kw,
      0, kMaxOperatingPowerMilliKw195);
  add("daily_visit_demand_milli_units",
      facility.daily_visit_demand_milli_units, 0,
      kMaxDailyVisitMilliUnits195);
  add("daily_service_capacity_milli_units",
      facility.daily_service_capacity_milli_units, 0,
      kMaxDailyVisitMilliUnits195);
  add("resource_inbound_milli_units_day",
      facility.resource_inbound_milli_units_day, 0,
      kMaxSeatClassMilliUnitsDay195);
  add("resource_outbound_milli_units_day",
      facility.resource_outbound_milli_units_day, 0, kMaxSeatClassMilliUnitsDay195);
  add("resource_losses_milli_units_day",
      facility.resource_losses_milli_units_day, 0,
      kMaxSeatClassMilliUnitsDay195);
  add("availability_share_milli_permille",
      facility.availability_share_milli_permille, 0,
      kMaxAvailabilityShareMilliPermille195);
  add("temperature_milli_c", facility.temperature_milli_c,
      kMinTemperatureMilliC195, kMaxTemperatureMilliC195);
  return domains;
}
inline std::vector<ParamDomain195> node_domains195(
    const Node195& node) {
  std::vector<ParamDomain195> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain195 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM195,
      kMaxCoordinateMilliM195);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM195,
      kMaxCoordinateMilliM195);
  add("service_readiness_share_milli_permille",
      node.service_readiness_share_milli_permille,
      kMinServiceReadinessShareMilliPermille195,
      kMaxServiceReadinessShareMilliPermille195);
  add("scheduling_capacity_milli_units_day", node.scheduling_capacity_milli_units_day,
      0, kMaxNodeLineCapacityMilliUnitsDay195);
  add("net_resource_flow_milli_units_day", node.net_resource_flow_milli_units_day,
      -kMaxNetResourceFlowMilliUnitsDay195, kMaxNetResourceFlowMilliUnitsDay195);
  add("occupied_seats_milli_units", node.occupied_seats_milli_units,
      0, kMaxOccupiedSeatsMilliUnits195);
  add("seat_capacity_milli_units",
      node.seat_capacity_milli_units, 0,
      kMaxOccupiedSeatsMilliUnits195);
  add("seat_stage_milli", node.seat_stage_milli, 0,
      kMaxSeatStageMilli195);
  add("scheduling_need_milli_units_day",
      node.scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay195);
  add("staff_need_milli_units_day",
      node.staff_need_milli_units_day, 0,
      kMaxStaffNeedMilliUnitsDay195);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC195, kMaxTemperatureMilliC195);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC195, kMaxTemperatureMilliC195);
  return domains;
}
inline std::vector<ParamDomain195> link_domains195(
    const Link195& link) {
  std::vector<ParamDomain195> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain195 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm195);
  add("leg_count_milli", link.leg_count_milli,
      kMinLegCountMilli195, kMaxLegCountMilli195);
  add("shift_capacity_milli_persons", link.shift_capacity_milli_persons, kMinShiftCapacityMilliPersons195,
      kMaxShiftCapacityMilliPersons195);
  add("service_radius_milli_km", link.service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm195);
  add("scheduling_loss_share_milli_permille",
      link.scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille195);
  add("scheduling_flow_milli_units_day", link.scheduling_flow_milli_units_day, 0,
      kMaxLinkFlowMilliUnitsDay195);
  add("scheduling_capacity_milli_units_day",
      link.scheduling_capacity_milli_units_day, 0,
      kMaxLinkFlowMilliUnitsDay195);
  add("scheduling_loss_milli_units_day", link.scheduling_loss_milli_units_day, 0,
      kMaxSchedulingLossMilliUnitsDay195);
  return domains;
}
// First facility_kind rule the facility breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string facility_kind_conflict195(
    const Facility195& facility, std::string* field) {
  const FacilityKindRange195 range =
      facility_kind_range195(facility.kind);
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
inline std::string link_conflict195(
    const Facility195& facility, const Link195& link,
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
  if (link.kind == LinkKind195::StaffRoute &&
      facility.kind != FacilityKind195::Monastery &&
      facility.kind != FacilityKind195::Shrine &&
      facility.kind != FacilityKind195::Church &&
      facility.kind != FacilityKind195::ReligiousSchool)
    return conflict(
        "kind",
        std::string("kind=staff_route:facility_kind=") +
            facility_kind_name195(facility.kind) +
            ":expected=monastery_or_shrine_or_"
            "church_or_religious_school");
  if (link.channel_class == ChannelClass195::ControlConsole &&
      facility.kind != FacilityKind195::PrayerHall &&
      facility.kind != FacilityKind195::Shrine &&
      facility.kind != FacilityKind195::Church)
    return conflict(
        "channel_class",
        std::string("channel_class=control_console:facility_kind=") +
            facility_kind_name195(facility.kind) +
            ":expected=prayer_hall_or_shrine_or_"
            "church");
  if (facility.kind == FacilityKind195::PrayerHall &&
      link.channel_class != ChannelClass195::ControlConsole)
    return conflict(
        "channel_class",
        std::string("channel_class=") +
            channel_class_name195(link.channel_class) +
            ":facility_kind=prayer_hall:expected=control_console");
  if (facility.kind == FacilityKind195::Mosque &&
      link.service_radius_milli_km >
          kMaxMosqueServiceRadiusMilliDm195)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=mosque:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxMosqueServiceRadiusMilliDm195));
  if (facility.kind == FacilityKind195::Chapel &&
      link.service_radius_milli_km >
          kMaxChapelServiceRadiusMilliDm195)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=chapel:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxChapelServiceRadiusMilliDm195));
  if (facility.kind == FacilityKind195::PrayerHall &&
      link.scheduling_loss_share_milli_permille >
          kMaxPrayerHallSchedulingLossShareMilliPermille195)
    return conflict(
        "scheduling_loss_share_milli_permille",
        "facility_kind=prayer_hall:scheduling_loss_share_milli_permille=" +
            std::to_string(link.scheduling_loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxPrayerHallSchedulingLossShareMilliPermille195));
  if (link.service_radius_milli_km >= 0 &&
      link.service_radius_milli_km <
          facility.catchment_span_milli_km &&
      facility.catchment_span_milli_km >=
          kMinServiceSpanMilliKm195 &&
      facility.catchment_span_milli_km <=
          kMaxServiceSpanMilliKm195)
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
  const Node195* from = facility.find_node(link.from_node);
  const Node195* to = facility.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind195::AttendeeRoute &&
        from->kind != NodeKind195::AssemblyHall &&
        to->kind != NodeKind195::AssemblyHall)
      return conflict(
          "kind",
          "kind=attendee_route:from_kind=" +
              std::string(node_kind_name195(from->kind)) +
              ":to_kind=" + node_kind_name195(to->kind) +
              ":expected=assembly_hall_node_at_an_end");
    if (link.kind == LinkKind195::ServiceRoute &&
        from->kind != NodeKind195::AisleCorridor &&
        from->kind != NodeKind195::QueueLine &&
        to->kind != NodeKind195::AisleCorridor &&
        to->kind != NodeKind195::QueueLine)
      return conflict(
          "kind",
          "kind=service_route:from_kind=" +
              std::string(node_kind_name195(from->kind)) +
              ":to_kind=" + node_kind_name195(to->kind) +
              ":expected=aisle_corridor_or_queue_line_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored scheduling_loss disagrees with worship_gate times
// scheduling-loss share; empty when it agrees within ten
// percent plus 1000 milli units/day.
inline std::string scheduling_loss_conflict195(
    const Link195& link, std::string* field) {
  const std::int64_t expected =
      expected_scheduling_loss195(link);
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
inline std::string link_signature195(
    const Link195& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name195(link.kind) + "|" +
         channel_class_name195(link.channel_class) + "|" +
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

inline std::vector<Diagnostic195> diagnostics195(
    const State195& state) {
  std::vector<Diagnostic195> out;
  if (state.facilities.size() > state.capacity) {
    out.push_back(detail::make_diagnostic195(
        DiagnosticKind195::CapacityExceeded, "facilities",
        "facilities", "capacity", state.facilities.size(), 0,
        "facilities=" + std::to_string(state.facilities.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility195& facility = state.facilities[i];
    if (!seen_facilities.insert(facility.id).second) {
      out.push_back(detail::make_diagnostic195(
          DiagnosticKind195::DuplicateFacilityId, "facility",
          facility.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank195(facility.name)) {
      out.push_back(detail::make_diagnostic195(
          DiagnosticKind195::EmptyFacilityName, "facility",
          facility.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain195& domain :
         detail::facility_domains195(facility)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic195(
          DiagnosticKind195::ParameterOutOfRange, "facility",
          facility.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::facility_kind_conflict195(facility, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic195(
          DiagnosticKind195::FacilityKindConflict, "facility",
          facility.id, conflict_field, i, 0,
          std::string("facility_kind=") +
              facility_kind_name195(facility.kind) + ":" +
              conflict));
    }
    if (resource_residual195(facility) != 0) {
      out.push_back(detail::make_diagnostic195(
          DiagnosticKind195::ResourceImbalance, "facility",
          facility.id, "resource_inbound_milli_units_day", i, 0,
          "resource_inbound_milli_units_day=" +
              std::to_string(facility.resource_inbound_milli_units_day) +
              ":resource_outbound_milli_units_day=" +
              std::to_string(facility.resource_outbound_milli_units_day) +
              ":resource_losses_milli_units_day=" +
              std::to_string(
                  facility.resource_losses_milli_units_day) +
              ":residual=" +
              std::to_string(resource_residual195(facility)) +
              ":expected=resource_inbound_equals_outbound_plus_losses"));
    }
    if (facility.daily_visit_demand_milli_units >
        facility.daily_service_capacity_milli_units) {
      out.push_back(detail::make_diagnostic195(
          DiagnosticKind195::CapacityExceeded, "facility",
          facility.id, "daily_service_capacity_milli_units", i, 0,
          "daily_visit_demand_milli_units=" +
              std::to_string(
                  facility.daily_visit_demand_milli_units) +
              ":daily_service_capacity_milli_units=" +
              std::to_string(
                  facility.daily_service_capacity_milli_units)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node195& node : facility.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node195& node = facility.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::DuplicateNodeId, "node",
            facility.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain195& domain :
           detail::node_domains195(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::ParameterOutOfRange, "node",
            facility.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree195(facility, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::IsolatedNode, "node", facility.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name195(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind195::ReceptionDesk &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=reception_desk:degree=" +
                std::to_string(degree) +
                ":expected=reception_desk_degree_one"));
      } else if (node.kind == NodeKind195::WorshipGate &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=worship_gate:degree=" +
                std::to_string(degree) +
                ":expected=scheduling_degree_at_least_two"));
      }
      // Net resource flow sign must agree with the node kind:
      // supply_dock >= 0, service_bank <= 0, passive
      // exactly 0, seat_bank either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind195::SupplyDock &&
          node.kind != NodeKind195::ServiceBank &&
          node.kind != NodeKind195::SeatBank;
      if ((node.kind == NodeKind195::SupplyDock &&
           node.net_resource_flow_milli_units_day < 0) ||
          (node.kind == NodeKind195::ServiceBank &&
           node.net_resource_flow_milli_units_day > 0) ||
          (passive && node.net_resource_flow_milli_units_day != 0)) {
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::TopologyConflict, "node",
            facility.id, node.id + ":net_resource_flow_milli_units_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name195(node.kind) +
                ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":expected=net_flow_sign_matches_kind"));
      }
      if (node.net_resource_flow_milli_units_day >
              node.scheduling_capacity_milli_units_day ||
          node.net_resource_flow_milli_units_day <
              -node.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::CapacityExceeded, "node",
            facility.id, node.id + ":scheduling_capacity_milli_units_day",
            i, s,
            "node=" + node.id + ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":scheduling_capacity_milli_units_day=" +
                std::to_string(node.scheduling_capacity_milli_units_day)));
      }
      if (node.kind != NodeKind195::SeatBank &&
          (node.occupied_seats_milli_units != 0 ||
           node.seat_capacity_milli_units != 0)) {
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::TopologyConflict, "node",
            facility.id, node.id + ":occupied_seats_milli_units",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name195(node.kind) +
                ":occupied_seats_milli_units=" +
                std::to_string(node.occupied_seats_milli_units) +
                ":seat_capacity_milli_units=" +
                std::to_string(
                    node.seat_capacity_milli_units) +
                ":expected=seat_bank_node_only"));
      }
      if (node.kind == NodeKind195::SeatBank &&
          node.net_resource_flow_milli_units_day != 0 &&
          node.seat_capacity_milli_units == 0) {
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::TopologyConflict, "node",
            facility.id, node.id + ":seat_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":kind=seat_bank:net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":seat_capacity_milli_units=0"
                ":expected=seat_capacity_for_net_flow"));
      }
      if (node.occupied_seats_milli_units >
          node.seat_capacity_milli_units) {
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::CapacityExceeded, "node",
            facility.id, node.id + ":seat_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":occupied_seats_milli_units=" +
                std::to_string(node.occupied_seats_milli_units) +
                ":seat_capacity_milli_units=" +
                std::to_string(
                    node.seat_capacity_milli_units)));
      }
      // SeatClass definition agreement, congestion,
      // seat_saturation and temperature window.
      const bool seat_bank =
          node.kind == NodeKind195::SeatBank;
      if ((seat_bank && node.seat_class == SeatClass195::Empty) ||
          (!seat_bank && node.seat_class != SeatClass195::Empty) ||
          (seat_bank &&
           (node.seat_stage_milli < 1000 ||
            node.scheduling_need_milli_units_day <= 0 ||
            node.staff_need_milli_units_day <= 0)) ||
          (!seat_bank &&
           (node.seat_stage_milli != 0 ||
            node.scheduling_need_milli_units_day != 0 ||
            node.staff_need_milli_units_day != 0))) {
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::TopologyConflict, "node",
            facility.id, node.id + ":seat_class", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name195(node.kind) +
                ":seat_class=" + seat_class_name195(node.seat_class) +
                ":seat_stage_milli=" +
                std::to_string(node.seat_stage_milli) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":staff_need_milli_units_day=" +
                std::to_string(
                    node.staff_need_milli_units_day) +
                ":expected=seat_class_definition_matches_kind"));
      }
      if (seat_bank && node.seat_class != SeatClass195::Empty &&
          node.scheduling_need_milli_units_day > 0 &&
          node.service_readiness_share_milli_permille <
              node.scheduling_need_milli_units_day *
                  kCongestionPerSchedulingNeed195) {
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::CongestionRisk, "node", facility.id,
            node.id + ":service_readiness_share_milli_permille", i, s,
            "node=" + node.id +
                ":seat_class=" + seat_class_name195(node.seat_class) +
                ":service_readiness_share_milli_permille=" +
                std::to_string(
                    node.service_readiness_share_milli_permille) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":expected=service_readiness_share_at_least_twenty_per_"
                "scheduling_need"));
      }
      // SeatSaturation: occupied seats above 900 permille
      // of seat capacity; alcove_seat seat_class and
      // prayer_hall facilities are exempt.
      if (seat_bank && node.seat_class != SeatClass195::Empty &&
          node.seat_class != SeatClass195::AlcoveSeat &&
          facility.kind != FacilityKind195::PrayerHall &&
          node.seat_capacity_milli_units > 0 &&
          node.occupied_seats_milli_units * 1000 >
              kSeatSaturationOccupancyPermille195 *
                  node.seat_capacity_milli_units) {
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::SeatSaturationRisk, "node", facility.id,
            node.id + ":occupied_seats_milli_units", i, s,
            "node=" + node.id +
                ":seat_class=" + seat_class_name195(node.seat_class) +
                ":occupied_seats_milli_units=" +
                std::to_string(node.occupied_seats_milli_units) +
                ":seat_capacity_milli_units=" +
                std::to_string(
                    node.seat_capacity_milli_units) +
                ":expected=stored_at_most_900_permille_of_"
                "seat_capacity_or_alcove_seat_or_"
                "prayer_hall_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (seat_bank && node.seat_class != SeatClass195::Empty &&
           (facility.temperature_milli_c <
                node.temp_min_milli_c ||
            facility.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::TemperatureConflict, "node",
            facility.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":seat_class=" + seat_class_name195(node.seat_class) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":facility_temperature_milli_c=" +
                std::to_string(facility.temperature_milli_c) +
                ":expected=ambient_inside_seat_class_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link195& link = facility.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::DuplicateLink, "link",
            facility.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature195(link))
               .second) {
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::DuplicateLink, "link",
            facility.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain195& domain :
           detail::link_domains195(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::ParameterOutOfRange, "link",
            facility.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict195(facility, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::TopologyConflict, "link",
            facility.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::scheduling_loss_conflict195(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::SchedulingLossConflict, "link",
            facility.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.scheduling_flow_milli_units_day >
          link.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::CapacityExceeded, "link",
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
        out.push_back(detail::make_diagnostic195(
            DiagnosticKind195::DanglingNode, "link",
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
    const std::size_t components = component_count195(facility);
    if (components > 1) {
      out.push_back(detail::make_diagnostic195(
          DiagnosticKind195::DisconnectedComponent, "facility",
          facility.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (facility.nodes.size() > state.max_nodes_per_facility) {
      out.push_back(detail::make_diagnostic195(
          DiagnosticKind195::CapacityExceeded, "facility",
          facility.id, "nodes", i, facility.nodes.size(),
          "nodes=" + std::to_string(facility.nodes.size()) +
              ":max_nodes_per_facility=" +
              std::to_string(state.max_nodes_per_facility)));
    }
    if (facility.links.size() >
        state.max_links_per_facility) {
      out.push_back(detail::make_diagnostic195(
          DiagnosticKind195::CapacityExceeded, "facility",
          facility.id, "links", i, facility.links.size(),
          "links=" +
              std::to_string(facility.links.size()) +
              ":max_links_per_facility=" +
              std::to_string(state.max_links_per_facility)));
    }
    const std::int64_t total = total_length195(facility);
    if (total > state.max_total_length_per_facility) {
      out.push_back(detail::make_diagnostic195(
          DiagnosticKind195::CapacityExceeded, "facility",
          facility.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_facility=" +
              std::to_string(state.max_total_length_per_facility)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count195(const State195& state) {
  return diagnostics195(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, facility_kind conflict, worship_gate imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason195(
    const State195& state, const std::string& facility_id) {
  std::size_t rows = 0;
  for (const Facility195& row : state.facilities)
    if (row.id == facility_id) ++rows;
  if (rows > 1) return "DuplicateFacilityId";
  for (const Diagnostic195& diagnostic :
       diagnostics195(state)) {
    if (diagnostic.subject != facility_id) continue;
    if (diagnostic.kind == DiagnosticKind195::EmptyFacilityName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind195::DuplicateFacilityId)
      continue;
    return diagnostic_kind_name195(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct FacilityEvaluation195 {
  std::string facility_id;
  bool known = false;
  bool withheld = true;
  FacilityKind195 kind = FacilityKind195::Monastery;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t scheduling_count = 0;
  std::size_t supply_dock_count = 0;
  std::size_t service_bank_count = 0;
  std::size_t seat_bank_count = 0;
  std::int64_t total_net_resource_flow_milli_units_day = 0;
  std::int64_t total_occupied_seats_milli_units = 0;
  std::int64_t total_seat_capacity_milli_units = 0;
  std::int64_t case_fill_permille = 0;
  std::int64_t mean_seat_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::int64_t mean_staff_need_milli_units_day = 0;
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

inline FacilityEvaluation195 evaluate_facility195(
    const State195& state, const std::string& facility_id) {
  FacilityEvaluation195 evaluation;
  evaluation.facility_id = facility_id;
  const Facility195* facility = state.find_facility(facility_id);
  if (facility == nullptr) {
    evaluation.status = detail::err195(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=UnknownFacility");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = facility->kind;
  evaluation.node_count = distinct_nodes195(*facility).size();
  evaluation.link_count =
      distinct_links195(*facility).size();
  evaluation.component_count = component_count195(*facility);
  evaluation.scheduling_count =
      node_kind_count195(*facility, NodeKind195::WorshipGate);
  evaluation.supply_dock_count =
      node_kind_count195(*facility, NodeKind195::SupplyDock);
  evaluation.service_bank_count =
      node_kind_count195(*facility, NodeKind195::ServiceBank);
  evaluation.seat_bank_count =
      node_kind_count195(*facility, NodeKind195::SeatBank);
  for (const Node195* node : distinct_nodes195(*facility)) {
    evaluation.total_net_resource_flow_milli_units_day +=
        node->net_resource_flow_milli_units_day;
    evaluation.total_occupied_seats_milli_units +=
        node->occupied_seats_milli_units;
    evaluation.total_seat_capacity_milli_units +=
        node->seat_capacity_milli_units;
  }
  if (evaluation.total_seat_capacity_milli_units > 0)
    evaluation.case_fill_permille =
        evaluation.total_occupied_seats_milli_units * 1000 /
        evaluation.total_seat_capacity_milli_units;
  evaluation.mean_seat_stage_milli =
      mean_seat_stage195(*facility);
  evaluation.total_scheduling_need_milli_units_day =
      total_scheduling_need195(*facility);
  evaluation.mean_staff_need_milli_units_day =
      mean_staff_need195(*facility);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count195(*facility);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count195(*facility);
  evaluation.distinct_channel_class_count =
      distinct_channel_class_count195(*facility);
  evaluation.total_length_milli_km = total_length195(*facility);
  evaluation.total_link_scheduling_flow_milli_units_day =
      total_link_scheduling_flow195(*facility);
  evaluation.total_link_scheduling_capacity_milli_units_day =
      total_link_scheduling_capacity195(*facility);
  evaluation.mean_service_radius_milli_km =
      mean_service_radius195(*facility);
  evaluation.mean_leg_count_milli =
      mean_leg_count195(*facility);
  evaluation.resource_residual_milli_units_day =
      resource_residual195(*facility);
  evaluation.demand_ratio_permille =
      demand_ratio_permille195(*facility);
  evaluation.connectivity_permille =
      connectivity_permille195(*facility);
  evaluation.health_permille = health_permille195(*facility);
  const std::string reason =
      detail::withheld_reason195(state, facility_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err195(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct FacilityRow195 {
  std::string facility_id;
  std::string name;
  std::string kind;
  std::int64_t site_area_milli_m2 = 0;
  std::int64_t operational_power_milli_kw = 0;
  std::int64_t daily_visit_demand_milli_units = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t service_bank_count = 0;
  std::int64_t mean_seat_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<FacilityRow195> facility_rows195(
    const State195& state) {
  const std::vector<Diagnostic195> diagnostics =
      diagnostics195(state);
  std::vector<FacilityRow195> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility195& facility = state.facilities[i];
    FacilityRow195 row;
    row.facility_id = facility.id;
    row.name = facility.name;
    row.kind = facility_kind_name195(facility.kind);
    row.site_area_milli_m2 = facility.site_area_milli_m2;
    row.operational_power_milli_kw = facility.operational_power_milli_kw;
    row.daily_visit_demand_milli_units =
        facility.daily_visit_demand_milli_units;
    row.node_count = distinct_nodes195(facility).size();
    row.link_count = distinct_links195(facility).size();
    row.service_bank_count =
        node_kind_count195(facility, NodeKind195::ServiceBank);
    row.mean_seat_stage_milli =
        mean_seat_stage195(facility);
    row.connectivity_permille =
        connectivity_permille195(facility);
    row.demand_ratio_permille =
        demand_ratio_permille195(facility);
    row.status = "ok";
    for (const Diagnostic195& diagnostic : diagnostics) {
      if (diagnostic.subject == facility.id &&
          diagnostic.index == i &&
          diagnostic.entity != "facilities") {
        row.status = diagnostic_kind_name195(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(facility.id).second && row.status == "ok")
      row.status = "DuplicateFacilityId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow195 {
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

inline std::vector<LinkRow195> link_rows195(
    const State195& state) {
  const std::vector<Diagnostic195> diagnostics =
      diagnostics195(state);
  std::vector<LinkRow195> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility195& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link195& link = facility.links[s];
      LinkRow195 row;
      row.facility_id = facility.id;
      row.link_id = link.id;
      row.kind = link_kind_name195(link.kind);
      row.channel_class = channel_class_name195(link.channel_class);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.service_radius_milli_km = link.service_radius_milli_km;
      row.scheduling_flow_milli_units_day = link.scheduling_flow_milli_units_day;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic195& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name195(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow195 {
  std::string facility_id;
  std::string node_id;
  std::string kind;
  std::string seat_class;
  std::int64_t seat_stage_milli = 0;
  std::int64_t service_readiness_share_milli_permille = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t staff_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow195> node_rows195(
    const State195& state) {
  const std::vector<Diagnostic195> diagnostics =
      diagnostics195(state);
  std::vector<NodeRow195> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility195& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node195& node = facility.nodes[s];
      NodeRow195 row;
      row.facility_id = facility.id;
      row.node_id = node.id;
      row.kind = node_kind_name195(node.kind);
      row.seat_class = seat_class_name195(node.seat_class);
      row.seat_stage_milli = node.seat_stage_milli;
      row.service_readiness_share_milli_permille =
          node.service_readiness_share_milli_permille;
      row.scheduling_need_milli_units_day =
          node.scheduling_need_milli_units_day;
      row.staff_need_milli_units_day =
          node.staff_need_milli_units_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic195& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name195(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary195 {
  std::size_t facility_count = 0;
  std::size_t distinct_facility_count = 0;
  std::size_t node_count = 0;     // distinct facilities/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct facilities (a
  // withheld facility still contributes its authored
  // numbers here, as in road167; the per-facility
  // evaluation is what withholds).
  std::int64_t total_daily_visit_demand_milli_units = 0;
  std::int64_t mean_daily_visit_demand_milli_units = 0;
  std::int64_t total_site_area_milli_m2 = 0;
  std::int64_t mean_site_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_resource_outbound_milli_units_day = 0;
  std::int64_t total_resource_inbound_milli_units_day = 0;
  std::int64_t total_resource_losses_milli_units_day = 0;
  std::int64_t total_occupied_seats_milli_units = 0;
  std::int64_t total_seat_capacity_milli_units = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t service_bank_count = 0;
  std::size_t seat_bank_count = 0;
  std::int64_t mean_seat_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::size_t withheld_facility_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t facility_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary195 summary195(const State195& state) {
  Summary195 summary;
  summary.facility_count = state.facilities.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t seat_stage_sum = 0;
  std::set<std::string> seen;
  for (const Facility195& facility : state.facilities) {
    if (!seen.insert(facility.id).second) continue;
    ++summary.distinct_facility_count;
    summary.node_count += distinct_nodes195(facility).size();
    summary.link_count +=
        distinct_links195(facility).size();
    summary.total_daily_visit_demand_milli_units +=
        facility.daily_visit_demand_milli_units;
    summary.total_site_area_milli_m2 +=
        facility.site_area_milli_m2;
    summary.total_length_milli_km += total_length195(facility);
    summary.total_resource_outbound_milli_units_day +=
        facility.resource_outbound_milli_units_day;
    summary.total_resource_inbound_milli_units_day +=
        facility.resource_inbound_milli_units_day;
    summary.total_resource_losses_milli_units_day +=
        facility.resource_losses_milli_units_day;
    for (const Node195* node : distinct_nodes195(facility)) {
      summary.total_occupied_seats_milli_units +=
          node->occupied_seats_milli_units;
      summary.total_seat_capacity_milli_units +=
          node->seat_capacity_milli_units;
    }
    temperature_sum += facility.temperature_milli_c;
    connectivity_sum += connectivity_permille195(facility);
    summary.service_bank_count +=
        node_kind_count195(facility, NodeKind195::ServiceBank);
    summary.seat_bank_count +=
        node_kind_count195(facility, NodeKind195::SeatBank);
    summary.total_scheduling_need_milli_units_day +=
        total_scheduling_need195(facility);
    for (const Node195* node : distinct_nodes195(facility))
      if (node->kind == NodeKind195::SeatBank)
        seat_stage_sum += node->seat_stage_milli;
    if (evaluate_facility195(state, facility.id).withheld)
      ++summary.withheld_facility_count;
  }
  if (summary.distinct_facility_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_facility_count);
    summary.mean_daily_visit_demand_milli_units =
        summary.total_daily_visit_demand_milli_units / distinct;
    summary.mean_site_area_milli_m2 =
        summary.total_site_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.seat_bank_count > 0)
    summary.mean_seat_stage_milli =
        seat_stage_sum /
        static_cast<std::int64_t>(summary.seat_bank_count);
  const std::vector<Diagnostic195> diagnostics =
      diagnostics195(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic195& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind195::CapacityExceeded)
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
// windowless_shrine authors an availability
// share under the shrine window
// (FacilityKindConflict); imbalanced_monastery
// authors resource inbound above resource outbound
// plus resource losses (ResourceImbalance);
// dangling_monastery authors a access_route link
// into a node that does not
// exist (DanglingNode); disconnected_monastery
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_temple row stands last
// (DuplicateFacilityId). north_temple,
// coastal_monastery, harbor_shrine,
// river_church and prayer_hall_site are clean.
// Known total daily visit demand 380000000
// milli units, mean daily visit demand 38000000,
// total site area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct facilities; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the availability share
// into the shrine window, rebalances
// resource outbound to resource inbound minus resource losses
// losses, repoints the dangling access_route at
// the supply_dock node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten facilities, 60 nodes, 51 links,
// total length 219001 milli km, total
// resource outbound 390000000 milli units per day,
// mean connectivity 856 permille.
inline State195 make_demo_state195() {
  State195 state;
  state.capacity = 64;
  state.max_nodes_per_facility = 128;
  state.max_links_per_facility = 256;
  state.max_total_length_per_facility = 100000000;

  // Standard six-node / five-link facility:
  // supply_dock, queue_line, assembly_hall,
  // service_bank, seat_bank (standard_seat seat_class,
  // established seat stage),
  // seat_bank and reception_desk nodes; entry_route,
  // attendee_route, staff_route (entry_route outside
  // staff_route facility kinds), connector and
  // access_route links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, FacilityKind195 kind,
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
    Facility195 facility = make_facility195(
        id, id, kind, catchment_span, area, operational_power, demand,
        capacity, inbound, resource_outbound, resource_losses, availability_window,
        temperature);
    const bool staff_route_ok =
        kind == FacilityKind195::Monastery ||
        kind == FacilityKind195::Shrine ||
        kind == FacilityKind195::Church ||
        kind == FacilityKind195::ReligiousSchool;
    const bool prayer_hall = kind == FacilityKind195::PrayerHall;
    const std::int64_t share = prayer_hall ? 10000 : 20000;
    const std::int64_t scheduling_loss = 1000000 * share / 1000000;
    const ChannelClass195 main_channel_class =
        prayer_hall ? ChannelClass195::ControlConsole
             : (kind == FacilityKind195::Temple
                    ? ChannelClass195::ShuttleVan
                    : ChannelClass195::ServiceVehicle);
    const ChannelClass195 connector_channel_class =
        prayer_hall ? ChannelClass195::ControlConsole : ChannelClass195::ShuttleVan;
    facility.nodes.push_back(make_node195(
        "supply_dock_node", "SupplyDock", NodeKind195::SupplyDock,
        -12000000, 0, catchment_span, 5000000, 4000000));
    facility.nodes.push_back(make_node195(
        "queue_line_node", "QueueLine", NodeKind195::QueueLine,
        -4000000, 0, catchment_span, 6000000, 0));
    facility.nodes.push_back(make_node195(
        "assembly_hall_node", "AssemblyHall",
        NodeKind195::AssemblyHall, 0, 0, catchment_span, 4000000, 0));
    facility.nodes.push_back(make_node195(
        "service_bank", "ServiceBank", NodeKind195::ServiceBank, 6000000, 0,
        catchment_span, 3000000, -2500000));
    facility.nodes.push_back(make_node195(
        "seat_bank_node", "SeatBank", NodeKind195::SeatBank,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    facility.nodes.push_back(make_node195(
        "reception_desk_node", "ReceptionDesk", NodeKind195::ReceptionDesk, 10000000,
        0, catchment_span, 1000000, 0));
    facility.links.push_back(make_link195(
        "inbound_resource", "Inbound resource route", LinkKind195::EntryRoute,
        main_channel_class, "supply_dock_node", "queue_line_node", 12000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link195(
        "attendee_route", "Access link",
        LinkKind195::AttendeeRoute,
        prayer_hall ? ChannelClass195::ControlConsole : ChannelClass195::StaffShuttle,
        "queue_line_node", "assembly_hall_node", 2000, 2000, 70000, catchment_span,
        share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link195(
        "service_bank_feed", "ServiceBank feed",
        staff_route_ok ? LinkKind195::StaffRoute : LinkKind195::EntryRoute,
        main_channel_class, "assembly_hall_node", "service_bank", 5000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link195(
        "seat_bank_tie", "SeatBank connector", LinkKind195::Connector,
        connector_channel_class, "queue_line_node", "seat_bank_node", 3000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link195(
        "reception_desk_access_route", "ReceptionDesk access_route link", LinkKind195::AccessRoute,
        prayer_hall ? ChannelClass195::ControlConsole
             : (kind == FacilityKind195::Temple
                    ? ChannelClass195::AttendeeAccess
                    : ChannelClass195::ServiceVehicle),
        "service_bank", "reception_desk_node", 1000, 2000, 70000, catchment_span,
        share, 1000000, 2000000, scheduling_loss));
    return facility;
  };

  Facility195 north = standard(
      "north_temple", FacilityKind195::Temple, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Facility195 city = standard(
      "coastal_monastery", FacilityKind195::Monastery, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Facility195 harbor = standard(
      "harbor_shrine", FacilityKind195::Shrine, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Facility195 river = standard(
      "river_church", FacilityKind195::Church, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Facility195 prayer_hall_site = standard(
      "prayer_hall_site", FacilityKind195::PrayerHall, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Facility195 broken = standard(
      "broken_main", FacilityKind195::Monastery, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Facility195 windowless = standard(
      "windowless_shrine", FacilityKind195::Shrine, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Facility195 imbalanced = standard(
      "imbalanced_monastery", FacilityKind195::Monastery,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Facility195 dangling = standard(
      "dangling_monastery", FacilityKind195::Monastery,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link195(
      "ghost_access_route", "Ghost access_route link", LinkKind195::AccessRoute,
      ChannelClass195::ServiceVehicle, "queue_line_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Facility195 split = standard(
      "disconnected_monastery", FacilityKind195::Monastery,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: supply_dock/queue_line/assembly_hall and
  // service_bank/seat_bank/reception_desk (the
  // dangling facility carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "service_bank";
  split.links[2].to_node = "seat_bank_node";
  split.links[3].from_node = "seat_bank_node";
  split.links[3].to_node = "reception_desk_node";

  state.facilities.push_back(north);
  state.facilities.push_back(city);
  state.facilities.push_back(harbor);
  state.facilities.push_back(river);
  state.facilities.push_back(prayer_hall_site);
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
inline bool safe_byte195(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text195(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte195(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text195(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte195(static_cast<unsigned char>(c)))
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
    if (safe_byte195(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines195(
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
inline std::vector<std::string> split_fields195(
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
inline bool field_value195(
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
inline bool parse_u64_195(const std::string& text,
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
inline bool parse_i64_195(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_195(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag195(const std::string& text, bool* out) {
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
inline std::string malformed195(const std::string& where) {
  return err195("Malformed", where);
}
inline bool facility_kind_from195(const std::string& name,
                             FacilityKind195* out) {
  const FacilityKind195 all[] = {
      FacilityKind195::Temple,   FacilityKind195::Monastery,
      FacilityKind195::Shrine, FacilityKind195::Church,
      FacilityKind195::Mosque,     FacilityKind195::PrayerHall,
      FacilityKind195::ReligiousSchool,    FacilityKind195::Chapel};
  for (FacilityKind195 value : all)
    if (name == facility_kind_name195(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from195(const std::string& name,
                              NodeKind195* out) {
  const NodeKind195 all[] = {
      NodeKind195::WorshipGate,    NodeKind195::ReceptionDesk,
      NodeKind195::AssemblyHall,      NodeKind195::AisleCorridor,
      NodeKind195::QueueLine, NodeKind195::SupplyDock,
      NodeKind195::ServiceBank,      NodeKind195::SeatBank};
  for (NodeKind195 value : all)
    if (name == node_kind_name195(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from195(const std::string& name,
                                 LinkKind195* out) {
  const LinkKind195 all[] = {
      LinkKind195::EntryRoute, LinkKind195::StaffRoute,
      LinkKind195::Connector, LinkKind195::AttendeeRoute,
      LinkKind195::ServiceRoute,   LinkKind195::AccessRoute};
  for (LinkKind195 value : all)
    if (name == link_kind_name195(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool channel_class_from195(const std::string& name,
                            ChannelClass195* out) {
  const ChannelClass195 all[] = {
      ChannelClass195::ServiceVehicle, ChannelClass195::StaffShuttle,
      ChannelClass195::ShuttleVan,  ChannelClass195::AttendeeAccess,
      ChannelClass195::ControlConsole,    ChannelClass195::RemoteMonitoring};
  for (ChannelClass195 value : all)
    if (name == channel_class_name195(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool seat_class_from195(const std::string& name,
                         SeatClass195* out) {
  const SeatClass195 all[] = {
      SeatClass195::Empty,   SeatClass195::StandardSeat,
      SeatClass195::AlcoveSeat,     SeatClass195::FamilySeat,
      SeatClass195::MemberSeat,  SeatClass195::HonorSeat,
      SeatClass195::AccessibleSeat, SeatClass195::ReserveSeat};
  for (SeatClass195 value : all)
    if (name == seat_class_name195(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link195(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed195(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_195(link.substr(prefix.size()), &parsed)) {
    *error = malformed195(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed195(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize195(const State195& state) {
  std::string out = "weftforge-worship195 1\n";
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
  for (const Facility195& facility : state.facilities) {
    out += "facility id=" + facility.id;
    out += " name=" + detail::encode_text195(facility.name);
    out += " facility_kind=";
    out += facility_kind_name195(facility.kind);
    out += " catchment_span_milli_km=" +
           std::to_string(facility.catchment_span_milli_km);
    out += " site_area_milli_m2=" +
           std::to_string(facility.site_area_milli_m2);
    out += " operational_power_milli_kw=" +
           std::to_string(facility.operational_power_milli_kw);
    out += " daily_visit_demand_milli_units=" +
           std::to_string(facility.daily_visit_demand_milli_units);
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
    for (const Node195& node : facility.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text195(node.name);
      out += " kind=";
      out += node_kind_name195(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " service_readiness_share_milli_permille=" +
             std::to_string(node.service_readiness_share_milli_permille);
      out += " scheduling_capacity_milli_units_day=" +
             std::to_string(node.scheduling_capacity_milli_units_day);
      out += " net_resource_flow_milli_units_day=" +
             std::to_string(node.net_resource_flow_milli_units_day);
      out += " occupied_seats_milli_units=" +
             std::to_string(node.occupied_seats_milli_units);
      out += " seat_capacity_milli_units=" +
             std::to_string(node.seat_capacity_milli_units);
      out += " seat_class=";
      out += seat_class_name195(node.seat_class);
      out += " seat_stage_milli=" +
             std::to_string(node.seat_stage_milli);
      out += " scheduling_need_milli_units_day=" +
             std::to_string(node.scheduling_need_milli_units_day);
      out += " staff_need_milli_units_day=" +
             std::to_string(
                 node.staff_need_milli_units_day);
      out += " temp_min_milli_c=" +
             std::to_string(node.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(node.temp_max_milli_c);
      out += "\n";
    }
    for (const Link195& link : facility.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text195(link.name);
      out += " kind=";
      out += link_kind_name195(link.kind);
      out += " channel_class=";
      out += channel_class_name195(link.channel_class);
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
inline std::string deserialize195(const std::string& text,
                                  State195* target) {
  if (target == nullptr)
    return detail::err195("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines195(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-worship195 1")
    return detail::malformed195("header");
  State195 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields195(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value195(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value195(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value195(fields, 3,
                                "max_nodes_per_facility",
                                &max_nodes) ||
        !detail::field_value195(fields, 4,
                                "max_links_per_facility",
                                &max_links) ||
        !detail::field_value195(
            fields, 5, "max_total_length_per_facility",
            &max_length))
      return detail::malformed195("settings");
    bool authored_only = false;
    if (!detail::parse_flag195(authored, &authored_only))
      return detail::malformed195("settings_authored_only");
    if (!authored_only)
      return detail::err195("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_195(capacity, &parsed) ||
        parsed > kMaxFacilitys195)
      return detail::malformed195("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_195(max_nodes, &parsed) ||
        parsed > kMaxNodesPerFacility195)
      return detail::malformed195("settings_max_nodes");
    candidate.max_nodes_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_195(max_links, &parsed) ||
        parsed > kMaxLinksPerFacility195)
      return detail::malformed195("settings_max_links");
    candidate.max_links_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_195(
            max_length, &candidate.max_total_length_per_facility))
      return detail::malformed195("settings_max_length");
  }
  std::size_t facility_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link195(next(), "facilities",
                                     kMaxFacilitys195,
                                     &facility_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < facility_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields195(next());
    if (fields.size() != 16 || fields[0] != "facility")
      return detail::malformed195("facility_shape");
    Facility195 facility;
    std::string value;
    if (!detail::field_value195(fields, 1, "id", &facility.id))
      return detail::malformed195("facility_id_field");
    if (!detail::field_value195(fields, 2, "name", &value) ||
        !detail::decode_text195(value, &facility.name))
      return detail::malformed195("facility_name_escape");
    if (!detail::field_value195(fields, 3, "facility_kind",
                                &value) ||
        !detail::facility_kind_from195(value, &facility.kind))
      return detail::malformed195("facility_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value195(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_195(value, out);
    };
    if (!number(4, "catchment_span_milli_km",
                &facility.catchment_span_milli_km))
      return detail::malformed195("facility_catchment_span");
    if (!number(5, "site_area_milli_m2",
                &facility.site_area_milli_m2))
      return detail::malformed195("facility_site_area");
    if (!number(6, "operational_power_milli_kw",
                &facility.operational_power_milli_kw))
      return detail::malformed195("facility_annual_operational_power");
    if (!number(7, "daily_visit_demand_milli_units",
                &facility.daily_visit_demand_milli_units))
      return detail::malformed195("facility_daily_visit_demand");
    if (!number(8, "daily_service_capacity_milli_units",
                &facility.daily_service_capacity_milli_units))
      return detail::malformed195("facility_daily_service_capacity");
    if (!number(9, "resource_inbound_milli_units_day",
                &facility.resource_inbound_milli_units_day))
      return detail::malformed195("facility_resource_inbound");
    if (!number(10, "resource_outbound_milli_units_day",
                &facility.resource_outbound_milli_units_day))
      return detail::malformed195("facility_resource_outbound");
    if (!number(11, "resource_losses_milli_units_day",
                &facility.resource_losses_milli_units_day))
      return detail::malformed195("facility_resource_losses");
    if (!number(12, "availability_share_milli_permille",
                &facility.availability_share_milli_permille))
      return detail::malformed195("facility_availability_share");
    if (!number(13, "temperature_milli_c",
                &facility.temperature_milli_c))
      return detail::malformed195("facility_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value195(fields, 14, "nodes", &value) ||
        !detail::parse_u64_195(value, &node_count) ||
        node_count > kMaxNodesPerFacility195)
      return detail::malformed195("facility_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value195(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_195(value, &link_count) ||
        link_count > kMaxLinksPerFacility195)
      return detail::malformed195("facility_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields195(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed195("node_shape");
      Node195 node;
      if (!detail::field_value195(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed195("node_id_field");
      if (!detail::field_value195(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text195(value, &node.name))
        return detail::malformed195("node_name_escape");
      if (!detail::field_value195(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from195(value, &node.kind))
        return detail::malformed195("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value195(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_195(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed195("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed195("node_y");
      if (!node_number(6, "service_readiness_share_milli_permille",
                       &node.service_readiness_share_milli_permille))
        return detail::malformed195("node_service_readiness_share");
      if (!node_number(7, "scheduling_capacity_milli_units_day",
                       &node.scheduling_capacity_milli_units_day))
        return detail::malformed195("node_scheduling_capacity");
      if (!node_number(8, "net_resource_flow_milli_units_day",
                       &node.net_resource_flow_milli_units_day))
        return detail::malformed195("node_net_flow");
      if (!node_number(9, "occupied_seats_milli_units",
                       &node.occupied_seats_milli_units))
        return detail::malformed195("node_occupied_seats");
      if (!node_number(10, "seat_capacity_milli_units",
                       &node.seat_capacity_milli_units))
        return detail::malformed195("node_seat_capacity");
      if (!detail::field_value195(node_fields, 11, "seat_class",
                                  &value) ||
          !detail::seat_class_from195(value, &node.seat_class))
        return detail::malformed195("node_seat_class");
      if (!node_number(12, "seat_stage_milli",
                       &node.seat_stage_milli))
        return detail::malformed195("node_seat_stage");
      if (!node_number(13, "scheduling_need_milli_units_day",
                       &node.scheduling_need_milli_units_day))
        return detail::malformed195("node_scheduling_need");
      if (!node_number(14, "staff_need_milli_units_day",
                       &node.staff_need_milli_units_day))
        return detail::malformed195("node_staff_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed195("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed195("node_temp_max");
      facility.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields195(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed195("link_shape");
      Link195 link;
      if (!detail::field_value195(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed195("link_id_field");
      if (!detail::field_value195(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text195(value, &link.name))
        return detail::malformed195("link_name_escape");
      if (!detail::field_value195(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from195(value, &link.kind))
        return detail::malformed195("link_kind");
      if (!detail::field_value195(link_fields, 4, "channel_class",
                                  &value) ||
          !detail::channel_class_from195(value, &link.channel_class))
        return detail::malformed195("link_channel_class");
      if (!detail::field_value195(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed195("link_from_node_field");
      if (!detail::field_value195(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed195("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value195(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_195(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed195("link_length");
      if (!link_number(8, "leg_count_milli",
                          &link.leg_count_milli))
        return detail::malformed195("link_leg_count");
      if (!link_number(9, "shift_capacity_milli_persons",
                          &link.shift_capacity_milli_persons))
        return detail::malformed195("link_section");
      if (!link_number(10, "service_radius_milli_km",
                          &link.service_radius_milli_km))
        return detail::malformed195("link_pressure_rating");
      if (!link_number(11, "scheduling_loss_share_milli_permille",
                          &link.scheduling_loss_share_milli_permille))
        return detail::malformed195("link_scheduling_loss_share");
      if (!link_number(12, "scheduling_flow_milli_units_day",
                          &link.scheduling_flow_milli_units_day))
        return detail::malformed195("link_flow");
      if (!link_number(13, "scheduling_capacity_milli_units_day",
                          &link.scheduling_capacity_milli_units_day))
        return detail::malformed195("link_scheduling_capacity");
      if (!link_number(14, "scheduling_loss_milli_units_day",
                          &link.scheduling_loss_milli_units_day))
        return detail::malformed195("link_scheduling_loss");
      facility.links.push_back(link);
    }
    candidate.facilities.push_back(facility);
  }
  if (next() != "end") return detail::malformed195("missing_end");
  if (at != links.size()) return detail::malformed195("trailing");
  const std::string error = validate_state195(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity195(
    const Diagnostic195& diagnostic) {
  return std::string(diagnostic_kind_name195(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit195(State195* state,
                             State195 candidate) {
  const std::string error = validate_state195(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic195& diagnostic : diagnostics195(*state))
    ++before[diagnostic_identity195(diagnostic)];
  for (const Diagnostic195& diagnostic :
       diagnostics195(candidate)) {
    const std::string identity =
        diagnostic_identity195(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err195("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Facility195* mutable_facility195(State195* state,
                                      const std::string& id) {
  for (Facility195& facility : state->facilities)
    if (facility.id == id) return &facility;
  return nullptr;
}
inline Node195* mutable_node195(Facility195* facility,
                                const std::string& node_id) {
  for (Node195& node : facility->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link195* mutable_link195(
    Facility195* facility, const std::string& link_id) {
  for (Link195& link : facility->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string facility_unknown195(const std::string& id) {
  return err195("FacilityUnknown", "facility=" + id);
}
inline std::string node_unknown195(const std::string& id,
                                   const std::string& node_id) {
  return err195("NodeUnknown",
                "facility=" + id + ":node=" + node_id);
}
inline std::string link_unknown195(
    const std::string& id, const std::string& link_id) {
  return err195("LinkUnknown",
                "facility=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_facility195(State195* state,
                                  const Facility195& facility) {
  if (state == nullptr)
    return detail::err195("NullTarget", "add_facility");
  State195 candidate = *state;
  candidate.facilities.push_back(facility);
  return detail::commit195(state, std::move(candidate));
}

inline std::string remove_facility195(State195* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err195("NullTarget", "remove_facility");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown195(id);
  State195 candidate = *state;
  candidate.facilities.erase(
      std::remove_if(candidate.facilities.begin(),
                     candidate.facilities.end(),
                     [&id](const Facility195& facility) {
                       return facility.id == id;
                     }),
      candidate.facilities.end());
  return detail::commit195(state, std::move(candidate));
}

inline std::string rename_facility_id195(
    State195* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err195("NullTarget", "rename_facility_id");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown195(id);
  State195 candidate = *state;
  detail::mutable_facility195(&candidate, id)->id = new_id;
  return detail::commit195(state, std::move(candidate));
}

inline std::string set_facility_name195(State195* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err195("NullTarget", "set_facility_name");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown195(id);
  State195 candidate = *state;
  detail::mutable_facility195(&candidate, id)->name = name;
  return detail::commit195(state, std::move(candidate));
}

// Facility kind and every facility parameter atomically,
// so no intermediate FacilityKindConflict or
// ResourceImbalance is created.
inline std::string set_facility_params195(
    State195* state, const std::string& id, FacilityKind195 kind,
    std::int64_t catchment_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t operational_power_milli_kw,
    std::int64_t daily_visit_demand_milli_units,
    std::int64_t daily_service_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err195("NullTarget", "set_facility_params");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown195(id);
  State195 candidate = *state;
  Facility195* facility = detail::mutable_facility195(&candidate, id);
  facility->kind = kind;
  facility->catchment_span_milli_km = catchment_span_milli_km;
  facility->site_area_milli_m2 = site_area_milli_m2;
  facility->operational_power_milli_kw = operational_power_milli_kw;
  facility->daily_visit_demand_milli_units =
      daily_visit_demand_milli_units;
  facility->daily_service_capacity_milli_units =
      daily_service_capacity_milli_units;
  facility->resource_inbound_milli_units_day = resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day = resource_outbound_milli_units_day;
  facility->resource_losses_milli_units_day =
      resource_losses_milli_units_day;
  facility->availability_share_milli_permille =
      availability_share_milli_permille;
  facility->temperature_milli_c = temperature_milli_c;
  return detail::commit195(state, std::move(candidate));
}

inline std::string add_node195(State195* state,
                               const std::string& facility_id,
                               const Node195& node) {
  if (state == nullptr)
    return detail::err195("NullTarget", "add_node");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown195(facility_id);
  State195 candidate = *state;
  detail::mutable_facility195(&candidate, facility_id)
      ->nodes.push_back(node);
  return detail::commit195(state, std::move(candidate));
}

inline std::string remove_node195(State195* state,
                                  const std::string& facility_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err195("NullTarget", "remove_node");
  const Facility195* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown195(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown195(facility_id, node_id);
  State195 candidate = *state;
  Facility195* target =
      detail::mutable_facility195(&candidate, facility_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node195& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit195(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same facility, in the
// same candidate.
inline std::string rename_node_id195(
    State195* state, const std::string& facility_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err195("NullTarget", "rename_node_id");
  const Facility195* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown195(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown195(facility_id, node_id);
  State195 candidate = *state;
  Facility195* target =
      detail::mutable_facility195(&candidate, facility_id);
  detail::mutable_node195(target, node_id)->id = new_id;
  for (Link195& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit195(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node195(State195* state,
                               const std::string& facility_id,
                               const Node195& node) {
  if (state == nullptr)
    return detail::err195("NullTarget", "set_node");
  const Facility195* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown195(facility_id);
  if (facility->find_node(node.id) == nullptr)
    return detail::node_unknown195(facility_id, node.id);
  State195 candidate = *state;
  *detail::mutable_node195(
      detail::mutable_facility195(&candidate, facility_id),
      node.id) = node;
  return detail::commit195(state, std::move(candidate));
}

inline std::string add_link195(State195* state,
                                  const std::string& facility_id,
                                  const Link195& link) {
  if (state == nullptr)
    return detail::err195("NullTarget", "add_link");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown195(facility_id);
  State195 candidate = *state;
  detail::mutable_facility195(&candidate, facility_id)
      ->links.push_back(link);
  return detail::commit195(state, std::move(candidate));
}

inline std::string remove_link195(
    State195* state, const std::string& facility_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err195("NullTarget", "remove_link");
  const Facility195* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown195(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown195(facility_id, link_id);
  State195 candidate = *state;
  Facility195* target =
      detail::mutable_facility195(&candidate, facility_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link195& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit195(state, std::move(candidate));
}

inline std::string rename_link_id195(
    State195* state, const std::string& facility_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err195("NullTarget", "rename_link_id");
  const Facility195* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown195(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown195(facility_id, link_id);
  State195 candidate = *state;
  detail::mutable_link195(
      detail::mutable_facility195(&candidate, facility_id),
      link_id)
      ->id = new_id;
  return detail::commit195(state, std::move(candidate));
}

// Kind, channel_class, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or SchedulingLossConflict is
// created.
inline std::string set_link195(State195* state,
                                  const std::string& facility_id,
                                  const Link195& link) {
  if (state == nullptr)
    return detail::err195("NullTarget", "set_link");
  const Facility195* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown195(facility_id);
  if (facility->find_link(link.id) == nullptr)
    return detail::link_unknown195(facility_id, link.id);
  State195 candidate = *state;
  *detail::mutable_link195(
      detail::mutable_facility195(&candidate, facility_id),
      link.id) = link;
  return detail::commit195(state, std::move(candidate));
}

inline std::string swap_link195(State195* state,
                                   const std::string& facility_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err195("NullTarget", "swap_link");
  const Facility195* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown195(facility_id);
  if (facility->find_link(first_id) == nullptr)
    return detail::link_unknown195(facility_id, first_id);
  if (facility->find_link(second_id) == nullptr)
    return detail::link_unknown195(facility_id, second_id);
  State195 candidate = *state;
  Facility195* target =
      detail::mutable_facility195(&candidate, facility_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit195(state, std::move(candidate));
}

inline std::string set_capacity195(State195* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err195("NullTarget", "set_capacity");
  State195 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit195(state, std::move(candidate));
}

inline std::string set_limits195(
    State195* state, std::size_t max_nodes_per_facility,
    std::size_t max_links_per_facility,
    std::int64_t max_total_length_per_facility) {
  if (state == nullptr)
    return detail::err195("NullTarget", "set_limits");
  State195 candidate = *state;
  candidate.max_nodes_per_facility = max_nodes_per_facility;
  candidate.max_links_per_facility = max_links_per_facility;
  candidate.max_total_length_per_facility =
      max_total_length_per_facility;
  return detail::commit195(state, std::move(candidate));
}

inline std::string load_demo195(State195* state) {
  if (state == nullptr)
    return detail::err195("NullTarget", "load_demo");
  State195 candidate = make_demo_state195();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear195(State195* state) {
  if (state == nullptr)
    return detail::err195("NullTarget", "clear");
  State195 candidate = *state;
  candidate.facilities.clear();
  return detail::commit195(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a facility_kind clamp unbalancing worship_gate, a
// link clamp breaking loss time, a connector
// landing on a reception_desk) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* facility_field195(
    Facility195* facility, const std::string& field) {
  if (field == "catchment_span_milli_km")
    return &facility->catchment_span_milli_km;
  if (field == "site_area_milli_m2")
    return &facility->site_area_milli_m2;
  if (field == "operational_power_milli_kw")
    return &facility->operational_power_milli_kw;
  if (field == "daily_visit_demand_milli_units")
    return &facility->daily_visit_demand_milli_units;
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
inline std::int64_t* node_field195(Node195* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "service_readiness_share_milli_permille")
    return &node->service_readiness_share_milli_permille;
  if (field == "scheduling_capacity_milli_units_day")
    return &node->scheduling_capacity_milli_units_day;
  if (field == "net_resource_flow_milli_units_day")
    return &node->net_resource_flow_milli_units_day;
  if (field == "occupied_seats_milli_units")
    return &node->occupied_seats_milli_units;
  if (field == "seat_capacity_milli_units")
    return &node->seat_capacity_milli_units;
  if (field == "seat_stage_milli")
    return &node->seat_stage_milli;
  if (field == "scheduling_need_milli_units_day")
    return &node->scheduling_need_milli_units_day;
  if (field == "staff_need_milli_units_day")
    return &node->staff_need_milli_units_day;
  if (field == "temp_min_milli_c")
    return &node->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &node->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* link_field195(
    Link195* link, const std::string& field) {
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
// Rebalance authored seat_class exactly: resource outbound
// use takes resource inbound minus resource losses;
// resource losses above resource inbound are trimmed to
// resource inbound with zero resource outbound.
inline void rebalance_seat_class195(Facility195* facility) {
  facility->resource_inbound_milli_units_day = clamp195(
      facility->resource_inbound_milli_units_day, 0,
      kMaxSeatClassMilliUnitsDay195);
  facility->resource_losses_milli_units_day = clamp195(
      facility->resource_losses_milli_units_day, 0,
      kMaxSeatClassMilliUnitsDay195);
  if (facility->resource_losses_milli_units_day >
      facility->resource_inbound_milli_units_day)
    facility->resource_losses_milli_units_day =
        facility->resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day =
      facility->resource_inbound_milli_units_day -
      facility->resource_losses_milli_units_day;
}
// Clamp the facility_kind-window fields into the
// window, rebalance seat_class, raise daily capacity
// to the authored daily demand and raise link
// service radiuss to a raised facility
// length,
// so a facility heal creates no FacilityKindConflict,
// ResourceImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_facility195(Facility195* facility) {
  const FacilityKindRange195 range =
      facility_kind_range195(facility->kind);
  facility->site_area_milli_m2 = clamp195(
      facility->site_area_milli_m2, range.area_lo,
      range.area_hi);
  facility->operational_power_milli_kw = clamp195(
      facility->operational_power_milli_kw, range.operational_power_lo,
      range.operational_power_hi);
  facility->availability_share_milli_permille = clamp195(
      facility->availability_share_milli_permille, range.availability_window_lo,
      range.availability_window_hi);
  facility->catchment_span_milli_km = clamp195(
      facility->catchment_span_milli_km, range.length_lo,
      range.length_hi);
  facility->temperature_milli_c = clamp195(
      facility->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_seat_class195(facility);
  if (facility->daily_visit_demand_milli_units >
      facility->daily_service_capacity_milli_units) {
    facility->daily_service_capacity_milli_units =
        std::min<std::int64_t>(
            kMaxDailyVisitMilliUnits195,
            facility->daily_visit_demand_milli_units);
    if (facility->daily_visit_demand_milli_units >
        facility->daily_service_capacity_milli_units)
      facility->daily_visit_demand_milli_units =
          facility->daily_service_capacity_milli_units;
  }
  for (Link195& link : facility->links)
    if (link.service_radius_milli_km >= 0 &&
        link.service_radius_milli_km <
            facility->catchment_span_milli_km)
      link.service_radius_milli_km =
          facility->catchment_span_milli_km;
  // Widen seat_class temperature windows to the
  // settled ambient temperature so a facility heal
  // creates no TemperatureConflict.
  for (Node195& node : facility->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if (node.kind == NodeKind195::SeatBank &&
        node.seat_class != SeatClass195::Empty) {
      if (facility->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = facility->temperature_milli_c;
      if (facility->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = facility->temperature_milli_c;
    }
  }
}
// Settle a node net resource flow / seat_bank / seat_class
// state: clamp domains, net resource flow sign matches
// the kind, net resource flow within scheduling capacity,
// occupied seats only on a seat_bank node and
// never above seat_bank capacity, seat-class definition
// matches the kind, service_readiness_share settled out
// of congestion and seat_saturation, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// CongestionRisk, SeatSaturationRisk or
// TemperatureConflict.
inline void settle_node195(
    Node195* node,
    FacilityKind195 facility_kind =
        FacilityKind195::Monastery) {
  node->x_milli_m = clamp195(node->x_milli_m,
                            -kMaxCoordinateMilliM195,
                            kMaxCoordinateMilliM195);
  node->y_milli_m = clamp195(node->y_milli_m,
                            -kMaxCoordinateMilliM195,
                            kMaxCoordinateMilliM195);
  node->service_readiness_share_milli_permille = clamp195(
      node->service_readiness_share_milli_permille,
      kMinServiceReadinessShareMilliPermille195,
      kMaxServiceReadinessShareMilliPermille195);
  node->scheduling_capacity_milli_units_day = clamp195(
      node->scheduling_capacity_milli_units_day, 0,
      kMaxNodeLineCapacityMilliUnitsDay195);
  node->net_resource_flow_milli_units_day = clamp195(
      node->net_resource_flow_milli_units_day, -kMaxNetResourceFlowMilliUnitsDay195,
      kMaxNetResourceFlowMilliUnitsDay195);
  node->occupied_seats_milli_units = clamp195(
      node->occupied_seats_milli_units, 0,
      kMaxOccupiedSeatsMilliUnits195);
  node->seat_capacity_milli_units = clamp195(
      node->seat_capacity_milli_units, 0,
      kMaxOccupiedSeatsMilliUnits195);
  if (node->kind == NodeKind195::SupplyDock &&
      node->net_resource_flow_milli_units_day < 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind == NodeKind195::ServiceBank &&
      node->net_resource_flow_milli_units_day > 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind != NodeKind195::SupplyDock &&
      node->kind != NodeKind195::ServiceBank &&
      node->kind != NodeKind195::SeatBank)
    node->net_resource_flow_milli_units_day = 0;
  node->net_resource_flow_milli_units_day = clamp195(
      node->net_resource_flow_milli_units_day, -node->scheduling_capacity_milli_units_day,
      node->scheduling_capacity_milli_units_day);
  if (node->kind != NodeKind195::SeatBank) {
    node->occupied_seats_milli_units = 0;
    node->seat_capacity_milli_units = 0;
  } else {
    if (node->seat_capacity_milli_units <
        node->occupied_seats_milli_units)
      node->seat_capacity_milli_units =
          node->occupied_seats_milli_units;
    if (node->net_resource_flow_milli_units_day != 0 &&
        node->seat_capacity_milli_units == 0)
      node->seat_capacity_milli_units =
          node->net_resource_flow_milli_units_day > 0
              ? node->net_resource_flow_milli_units_day
              : -node->net_resource_flow_milli_units_day;
  }
  node->seat_stage_milli = clamp195(
      node->seat_stage_milli, 0, kMaxSeatStageMilli195);
  node->scheduling_need_milli_units_day = clamp195(
      node->scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay195);
  node->staff_need_milli_units_day = clamp195(
      node->staff_need_milli_units_day, 0,
      kMaxStaffNeedMilliUnitsDay195);
  node->temp_min_milli_c = clamp195(
      node->temp_min_milli_c, kMinTemperatureMilliC195,
      kMaxTemperatureMilliC195);
  node->temp_max_milli_c = clamp195(
      node->temp_max_milli_c, kMinTemperatureMilliC195,
      kMaxTemperatureMilliC195);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind195::SeatBank) {
    if (node->seat_class == SeatClass195::Empty)
      node->seat_class = SeatClass195::StandardSeat;
    if (node->seat_stage_milli < 1000)
      node->seat_stage_milli = 3000;
    if (node->scheduling_need_milli_units_day <= 0)
      node->scheduling_need_milli_units_day = 5000;
    if (node->staff_need_milli_units_day <= 0)
      node->staff_need_milli_units_day = 8000;
    const std::int64_t congestion_floor =
        node->scheduling_need_milli_units_day *
        kCongestionPerSchedulingNeed195;
    if (node->service_readiness_share_milli_permille < congestion_floor)
      node->service_readiness_share_milli_permille = congestion_floor;
    if (node->seat_class != SeatClass195::AlcoveSeat &&
        facility_kind != FacilityKind195::PrayerHall &&
        node->seat_capacity_milli_units > 0 &&
        node->occupied_seats_milli_units * 1000 >
            kSeatSaturationOccupancyPermille195 *
                node->seat_capacity_milli_units)
      node->occupied_seats_milli_units =
          kSeatSaturationOccupancyPermille195 *
              node->seat_capacity_milli_units / 1000;
  } else {
    node->seat_class = SeatClass195::Empty;
    node->seat_stage_milli = 0;
    node->scheduling_need_milli_units_day = 0;
    node->staff_need_milli_units_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// reception_desk), excluding the given id; "" when none.
inline std::string anchor_node195(const Facility195& facility,
                                  const std::string& exclude) {
  for (const Node195* node : distinct_nodes195(facility))
    if (node->id != exclude &&
        node->kind != NodeKind195::ReceptionDesk)
      return node->id;
  return "";
}
inline std::string unique_link_id195(
    const Facility195& facility, const std::string& base) {
  if (facility.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id195(
    const Facility195& facility, const std::string& base) {
  if (facility.find_node(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_node(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / channel_class / facility_kind contradictions
// and settle scheduling_loss on worship_gate times scheduling_loss
// share, so a
// link heal creates no TopologyConflict,
// SchedulingLossConflict or CapacityExceeded.
inline void settle_link195(Facility195* facility, Link195* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node195(*facility, link->from_node);
    if (target.empty()) {
      for (const Node195* node : distinct_nodes195(*facility))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id195(*facility, "heal_meter");
      facility->nodes.push_back(make_node195(
          target, "Heal reception_desk", NodeKind195::ReceptionDesk, 0, 0,
          facility->catchment_span_milli_km, 1000000, 0));
    } else {
      Node195* node = mutable_node195(facility, target);
      if (node != nullptr && node->kind == NodeKind195::ReceptionDesk &&
          node_degree195(*facility, target) >= 1) {
        node->kind = NodeKind195::WorshipGate;
        settle_node195(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind195::StaffRoute &&
      facility->kind != FacilityKind195::Monastery &&
      facility->kind != FacilityKind195::Shrine &&
      facility->kind != FacilityKind195::Church &&
      facility->kind != FacilityKind195::ReligiousSchool)
    link->kind = LinkKind195::Connector;
  if (link->channel_class == ChannelClass195::ControlConsole &&
      facility->kind != FacilityKind195::PrayerHall &&
      facility->kind != FacilityKind195::Shrine &&
      facility->kind != FacilityKind195::Church)
    link->channel_class = ChannelClass195::ServiceVehicle;
  if (facility->kind == FacilityKind195::PrayerHall &&
      link->channel_class != ChannelClass195::ControlConsole)
    link->channel_class = ChannelClass195::ControlConsole;
  link->length_milli_km =
      clamp195(link->length_milli_km, 1, kMaxLengthMilliKm195);
  link->leg_count_milli = clamp195(
      (link->leg_count_milli + 500) / 1000 * 1000,
      kMinLegCountMilli195, kMaxLegCountMilli195);
  link->shift_capacity_milli_persons = clamp195(
      link->shift_capacity_milli_persons,
      kMinShiftCapacityMilliPersons195,
      kMaxShiftCapacityMilliPersons195);
  link->service_radius_milli_km = clamp195(
      link->service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm195);
  std::int64_t rating_cap = kMaxServiceRadiusMilliDm195;
  if (facility->kind == FacilityKind195::Mosque)
    rating_cap = kMaxMosqueServiceRadiusMilliDm195;
  if (facility->kind == FacilityKind195::Chapel)
    rating_cap = kMaxChapelServiceRadiusMilliDm195;
  if (link->service_radius_milli_km > rating_cap)
    link->service_radius_milli_km = rating_cap;
  if (link->service_radius_milli_km <
          facility->catchment_span_milli_km &&
      facility->catchment_span_milli_km <= rating_cap &&
      facility->catchment_span_milli_km >=
          kMinServiceSpanMilliKm195)
    link->service_radius_milli_km =
        facility->catchment_span_milli_km;
  link->scheduling_loss_share_milli_permille = clamp195(
      link->scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille195);
  if (facility->kind == FacilityKind195::PrayerHall &&
      link->scheduling_loss_share_milli_permille >
          kMaxPrayerHallSchedulingLossShareMilliPermille195)
    link->scheduling_loss_share_milli_permille =
        kMaxPrayerHallSchedulingLossShareMilliPermille195;
  link->scheduling_flow_milli_units_day =
      clamp195(link->scheduling_flow_milli_units_day, 0, kMaxLinkFlowMilliUnitsDay195);
  link->scheduling_capacity_milli_units_day =
      clamp195(link->scheduling_capacity_milli_units_day, 0, kMaxLinkFlowMilliUnitsDay195);
  if (link->scheduling_flow_milli_units_day > link->scheduling_capacity_milli_units_day)
    link->scheduling_capacity_milli_units_day = link->scheduling_flow_milli_units_day;
  const Node195* from = facility->find_node(link->from_node);
  const Node195* to = facility->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind195::AttendeeRoute &&
        from->kind != NodeKind195::AssemblyHall &&
        to->kind != NodeKind195::AssemblyHall)
      link->kind = LinkKind195::Connector;
    if (link->kind == LinkKind195::ServiceRoute &&
        from->kind != NodeKind195::AisleCorridor &&
        from->kind != NodeKind195::QueueLine &&
        to->kind != NodeKind195::AisleCorridor &&
        to->kind != NodeKind195::QueueLine)
      link->kind = LinkKind195::Connector;
  }
  link->scheduling_loss_milli_units_day = clamp195(expected_scheduling_loss195(*link), 0,
                                 kMaxSchedulingLossMilliUnitsDay195);
}
// Placeholder connector link between two nodes, authored
// clean for the facility kind (kind, channel_class,
// service radius at catchment span,
// scheduling_loss settled, worship_gate
// under capacity, signature new in the facility).
inline Link195 placeholder_connector_link195(
    const Facility195& facility, const std::string& from,
    const std::string& to) {
  ChannelClass195 channel_class = ChannelClass195::ServiceVehicle;
  std::int64_t circuits = 2000;
  if (facility.kind == FacilityKind195::PrayerHall)
    channel_class = ChannelClass195::ControlConsole;
  if (facility.kind == FacilityKind195::Mosque) {
    channel_class = ChannelClass195::AttendeeAccess;
    circuits = 1000;
  }
  if (facility.kind == FacilityKind195::Chapel) {
    channel_class = ChannelClass195::RemoteMonitoring;
    circuits = 1000;
  }
  const std::int64_t rating = clamp195(
      facility.catchment_span_milli_km,
      kMinServiceSpanMilliKm195,
      kMaxServiceRadiusMilliDm195);
  const std::int64_t share =
      facility.kind == FacilityKind195::PrayerHall ? 10000 : 20000;
  Link195 link = make_link195(
      unique_link_id195(facility, "heal_tie"), "Heal connector",
      LinkKind195::Connector, channel_class, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link195* existing : distinct_links195(facility))
    signatures.insert(link_signature195(*existing));
  while (signatures.find(link_signature195(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-reception_desk node per component where one
// exists), in node-table order.
inline std::vector<std::string> component_anchors195(
    const Facility195& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node195* node : distinct_nodes195(facility))
    node_ids.insert(node->id);
  for (const Link195* link :
       distinct_links195(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> valid;
  for (const Node195* node : distinct_nodes195(facility)) {
    if (adjacency.find(node->id) == adjacency.end()) continue;
    if (!valid.insert(node->id).second) continue;
    std::vector<std::string> members;
    std::vector<std::string> stack;
    stack.push_back(node->id);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      members.push_back(at);
      for (const std::string& next : adjacency[at])
        if (valid.insert(next).second) stack.push_back(next);
    }
    std::string anchor = members.front();
    for (const std::string& member : members) {
      const Node195* member_node = facility.find_node(member);
      if (member_node != nullptr &&
          member_node->kind != NodeKind195::ReceptionDesk) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first195(State195* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err195("NullTarget", "heal_first");
  const std::vector<Diagnostic195> diagnostics =
      diagnostics195(*state);
  if (diagnostics.empty())
    return detail::err195("NoDiagnostic", "heal_first");
  const Diagnostic195 first = diagnostics.front();
  State195 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind195::CapacityExceeded: {
      if (first.entity == "facilities") {
        candidate.capacity = std::min<std::size_t>(
            kMaxFacilitys195, candidate.facilities.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Facility195& facility = candidate.facilities[first.index];
        Link195& link =
            facility.links[first.sub_index];
        const std::int64_t was =
            link.scheduling_capacity_milli_units_day;
        detail::settle_link195(&facility, &link);
        action = "raised placeholder "
                 "scheduling_capacity_milli_units_day to " +
                 std::to_string(
                     link.scheduling_capacity_milli_units_day) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Facility195& facility = candidate.facilities[first.index];
        Node195& node = facility.nodes[first.sub_index];
        const std::int64_t was_net_flow =
            node.net_resource_flow_milli_units_day;
        const std::int64_t was_stored =
            node.occupied_seats_milli_units;
        detail::settle_node195(&node);
        action = "settled placeholder net_resource_flow_milli_units_day " +
                 std::to_string(node.net_resource_flow_milli_units_day) +
                 " and occupied_seats_milli_units " +
                 std::to_string(node.occupied_seats_milli_units) +
                 " within authored capacity for node " +
                 node.id + " in " + facility.id + " (was net resource flow " +
                 std::to_string(was_net_flow) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_facility =
            std::min<std::size_t>(
                kMaxNodesPerFacility195,
                candidate.facilities[first.index].nodes.size());
        action = "raised authored max_nodes_per_facility to " +
                 std::to_string(
                     candidate.max_nodes_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_facility =
            std::min<std::size_t>(
                kMaxLinksPerFacility195,
                candidate.facilities[first.index]
                    .links.size());
        action = "raised authored max_links_per_facility "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length195(candidate.facilities[first.index]);
        candidate.max_total_length_per_facility =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_facility to " +
            std::to_string(
                candidate.max_total_length_per_facility) +
            " (disclosed placeholder)";
      } else {
        Facility195& facility = candidate.facilities[first.index];
        const std::int64_t was =
            facility.daily_service_capacity_milli_units;
        detail::settle_facility195(&facility);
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
    case DiagnosticKind195::DuplicateFacilityId: {
      action = "dropped duplicate facility row " + first.subject +
               " (disclosed placeholder)";
      candidate.facilities.erase(
          candidate.facilities.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind195::EmptyFacilityName: {
      Facility195& facility = candidate.facilities[first.index];
      facility.name = "Unnamed facility";
      action = "authored placeholder facility name for " +
               facility.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind195::ParameterOutOfRange: {
      Facility195& facility = candidate.facilities[first.index];
      if (first.entity == "facility") {
        for (const detail::ParamDomain195& domain :
             detail::facility_domains195(facility)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::facility_field195(&facility, domain.field);
          const std::int64_t placeholder = detail::clamp195(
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
        detail::settle_facility195(&facility);
      } else if (first.entity == "node") {
        Node195& node = facility.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain195& domain :
             detail::node_domains195(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field195(&node, domain.field);
          const std::int64_t placeholder = detail::clamp195(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node195(&node);
      } else {
        Link195& link =
            facility.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain195& domain :
             detail::link_domains195(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field195(&link, domain.field);
          const std::int64_t placeholder = detail::clamp195(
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
        detail::settle_link195(&facility, &link);
      }
      break;
    }
    case DiagnosticKind195::FacilityKindConflict: {
      Facility195& facility = candidate.facilities[first.index];
      const FacilityKindRange195 range =
          facility_kind_range195(facility.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp195(*target, lo, hi);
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
      detail::settle_facility195(&facility);
      action = "authored placeholder " + fixes + " for " +
               facility.id + " facility_kind " +
               facility_kind_name195(facility.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind195::DuplicateNodeId: {
      Facility195& facility = candidate.facilities[first.index];
      action = "dropped duplicate node row " +
               facility.nodes[first.sub_index].id + " in " +
               facility.id + " (disclosed placeholder)";
      facility.nodes.erase(facility.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind195::DuplicateLink: {
      Facility195& facility = candidate.facilities[first.index];
      Link195& link = facility.links[first.sub_index];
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
            signatures.insert(detail::link_signature195(
                facility.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm195; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link195 probe = link;
          if (up <= kMaxLengthMilliKm195) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature195(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature195(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link195(&facility, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", scheduling_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind195::TopologyConflict:
    case DiagnosticKind195::SchedulingLossConflict: {
      Facility195& facility = candidate.facilities[first.index];
      if (first.entity == "node") {
        Node195& node = facility.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind195 was = node.kind;
          node.kind = was == NodeKind195::ReceptionDesk
                          ? NodeKind195::WorshipGate
                          : NodeKind195::ReceptionDesk;
          detail::settle_node195(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name195(node.kind)) +
                   " for node " + node.id + " in " + facility.id +
                   " (was " + node_kind_name195(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_flow =
              node.net_resource_flow_milli_units_day;
          detail::settle_node195(&node);
          action = "settled placeholder net-worship_gate/seat_bank/seat_class "
                   "for node " +
                   node.id + " in " + facility.id +
                   " (net_resource_flow_milli_units_day " +
                   std::to_string(node.net_resource_flow_milli_units_day) +
                   " was " + std::to_string(was_net_flow) +
                   ", occupied_seats_milli_units " +
                   std::to_string(
                       node.occupied_seats_milli_units) +
                   ", seat_capacity_milli_units " +
                   std::to_string(
                       node.seat_capacity_milli_units) +
                   ", disclosed placeholder)";
        }
      } else {
        Link195& link =
            facility.links[first.sub_index];
        detail::settle_link195(&facility, &link);
        action = "authored placeholder kind/channel_class/"
                 "rating/loss-share/circuit/loss settlement "
                 "for link " +
                 link.id + " in " + facility.id + " (kind " +
                 link_kind_name195(link.kind) +
                 ", channel_class " +
                 channel_class_name195(link.channel_class) +
                 ", scheduling_loss_milli_units_day " +
                 std::to_string(link.scheduling_loss_milli_units_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind195::ResourceImbalance: {
      Facility195& facility = candidate.facilities[first.index];
      const std::int64_t was_consumption =
          facility.resource_outbound_milli_units_day;
      detail::rebalance_seat_class195(&facility);
      action = "rebalanced placeholder "
               "resource_outbound_milli_units_day to " +
               std::to_string(facility.resource_outbound_milli_units_day) +
               " for " + facility.id + " (was " +
               std::to_string(was_consumption) +
               ", resource inbound equals resource outbound plus resource losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind195::DanglingNode: {
      Facility195& facility = candidate.facilities[first.index];
      Link195& link = facility.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&facility](std::string* meter,
                                      const std::string& other) {
        if (facility.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node195(facility, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // reception_desk (degree one once attached).
          facility.nodes.push_back(make_node195(
              *meter, *meter, NodeKind195::ReceptionDesk, 0, 0,
              facility.catchment_span_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link195(&facility, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + facility.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind195::IsolatedNode: {
      Facility195& facility = candidate.facilities[first.index];
      Node195& node = facility.nodes[first.sub_index];
      std::string target =
          detail::anchor_node195(facility, node.id);
      if (target.empty()) {
        for (const Node195* other : distinct_nodes195(facility))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id195(facility,
                                           "heal_meter");
        facility.nodes.push_back(make_node195(
            target, "Heal reception_desk", NodeKind195::ReceptionDesk, 0,
            0, facility.catchment_span_milli_km, 1000000, 0));
      }
      const Link195 tie =
          detail::placeholder_connector_link195(facility, node.id,
                                           target);
      facility.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind195::WorshipGate) {
        node.kind = NodeKind195::ReceptionDesk;
        detail::settle_node195(&node);
        rekind = ", node rekinded worship_gate to reception_desk";
      }
      Node195* target_node =
          detail::mutable_node195(&facility, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind195::ReceptionDesk &&
          node_degree195(facility, target) > 1) {
        target_node->kind = NodeKind195::WorshipGate;
        detail::settle_node195(target_node);
        rekind += ", target rekinded reception_desk to worship_gate";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind195::DisconnectedComponent: {
      Facility195& facility = candidate.facilities[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors195(facility);
      const Link195 tie =
          detail::placeholder_connector_link195(facility, anchors[0],
                                           anchors[1]);
      facility.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node195* anchor =
            detail::mutable_node195(&facility, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind195::ReceptionDesk &&
            node_degree195(facility, anchors[a]) > 1) {
          anchor->kind = NodeKind195::WorshipGate;
          detail::settle_node195(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded reception_desk to worship_gate";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind195::CongestionRisk:
    case DiagnosticKind195::SeatSaturationRisk:
    case DiagnosticKind195::TemperatureConflict: {
      Facility195& facility = candidate.facilities[first.index];
      Node195& node = facility.nodes[first.sub_index];
      const std::int64_t was_service_readiness_share =
          node.service_readiness_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node195(&node, facility.kind);
      if (node.kind == NodeKind195::SeatBank &&
          node.seat_class != SeatClass195::Empty) {
        if (facility.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = facility.temperature_milli_c;
        if (facility.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = facility.temperature_milli_c;
      }
      action =
          std::string("settled placeholder seat_class "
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
  const std::string error = validate_state195(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count195(candidate) >= diagnostics.size())
    return detail::err195(
        "HealNotReducing",
        std::string(diagnostic_kind_name195(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name195(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_worship_scheduling195() {
  return detail::err195(
      "RuntimeWorshipSchedulingRefused",
      "authored_only=true:runtime_worship_scheduling=NOT_DONE");
}
inline std::string claim_worship_simulation195() {
  return detail::err195(
      "WorshipSimulationRefused",
      "authored_only=true:worship_simulation=NOT_DONE");
}
inline std::string claim_persistence195() {
  return detail::err195("PersistenceRefused",
                        "serialize195=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window195() {
  return detail::err195("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe195(const State195& state) {
  const Summary195 summary = summary195(state);
  return "Worship195 facilities=" +
         std::to_string(summary.facility_count) + " distinct=" +
         std::to_string(summary.distinct_facility_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_visit_demand_milli_units=" +
         std::to_string(
             summary.total_daily_visit_demand_milli_units) +
         " mean_daily_visit_demand_milli_units=" +
         std::to_string(
             summary.mean_daily_visit_demand_milli_units) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " seat_banks=" +
         std::to_string(summary.seat_bank_count) +
         " mean_seat_stage_milli=" +
         std::to_string(summary.mean_seat_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_worship_scheduling=NOT_DONE "
         "worship_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe195 {
  bool drawn = false;
  std::string title;
  std::vector<FacilityRow195> facility_rows;
  std::vector<LinkRow195> link_rows;
  std::vector<NodeRow195> node_rows;
  std::vector<Diagnostic195> diagnostics;
  Summary195 summary;
  std::size_t facility_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_visit_demand_milli_units = 0;
  std::int64_t mean_daily_visit_demand_milli_units = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t service_bank_count = 0;
  std::int64_t mean_seat_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult195 {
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
inline void apply_edit195(State195* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text195(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_facility_id195(
    const State195& state, const std::string& base) {
  if (state.find_facility(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_facility(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note195(
    const FacilityEvaluation195& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateFacilityId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult195 render_section195(
    State195* state, Probe195* probe = nullptr) {
  SectionResult195 result;
  Probe195 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe195();
  if (state == nullptr) {
    result.error = detail::err195("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Worship facilities (195)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Worship facilities (195)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "encounter157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174/rail175/airport176/basestation177/waterworks178/firerescue179/hospital180/school181/police182/tourism183/retail185/food186/hotel187/office188/residential189/factory190/powerplant191/recycling192/park193/cemetery194; authored_only, "
      "runtime worship/seat scheduling NOT_DONE, "
      "worship simulation NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##195"))
    detail::apply_edit195(
        state, load_demo195(state),
        "loaded authored demo (11 facility rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or energized)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##195"))
    detail::apply_edit195(state, clear195(state),
                          "cleared to no facility "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##195")) {
    std::string healed;
    const std::string error = heal_first195(state, &healed);
    detail::apply_edit195(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Monastery Facility##195")) {
    const std::string id =
        detail::unique_facility_id195(*state, "monastery");
    Facility195 facility = make_facility195(
        id, id, FacilityKind195::Monastery, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    facility.nodes.push_back(make_node195(
        "supply_dock_node", "SupplyDock", NodeKind195::SupplyDock,
        -12000000, 0, 10000, 5000000, 4000000));
    facility.nodes.push_back(make_node195(
        "queue_line_node", "QueueLine", NodeKind195::QueueLine,
        0, 0, 10000, 6000000, 0));
    facility.nodes.push_back(make_node195(
        "service_bank", "ServiceBank", NodeKind195::ServiceBank, 10000000, 0,
        10000, 3000000, -2500000));
    facility.nodes.push_back(make_node195(
        "seat_bank_node", "SeatBank", NodeKind195::SeatBank, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    facility.links.push_back(make_link195(
        "inbound_resource", "Inbound resource route", LinkKind195::EntryRoute,
        ChannelClass195::ServiceVehicle, "supply_dock_node", "queue_line_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link195(
        "service_bank_feed", "ServiceBank feed", LinkKind195::StaffRoute,
        ChannelClass195::ServiceVehicle, "queue_line_node", "service_bank", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link195(
        "seat_bank_tie", "SeatBank connector", LinkKind195::Connector,
        ChannelClass195::ShuttleVan, "queue_line_node", "seat_bank_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit195(
        state, add_facility195(state, facility),
        "added monastery facility " + id +
            " (supply_dock/queue_line/service_bank/seat_bank nodes, "
            "entry_route/staff_route/connector links)");
  }

  const std::vector<FacilityRow195> facility_rows =
      facility_rows195(*state);
  const std::vector<LinkRow195> link_rows =
      link_rows195(*state);
  const std::vector<NodeRow195> node_rows =
      node_rows195(*state);
  const std::vector<Diagnostic195> diagnostics =
      diagnostics195(*state);
  const Summary195 summary = summary195(*state);
  probe->facility_rows = facility_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->facility_count = summary.facility_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_visit_demand_milli_units =
      summary.total_daily_visit_demand_milli_units;
  probe->mean_daily_visit_demand_milli_units =
      summary.mean_daily_visit_demand_milli_units;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->service_bank_count = summary.service_bank_count;
  probe->mean_seat_stage_milli =
      summary.mean_seat_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu facility definitions (%zu distinct, known "
      "total daily visit demand %lld milli units, mean "
      "daily visit demand %lld, total site area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu seat-bank nodes, mean readiness stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu facility, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.facility_count, summary.distinct_facility_count,
      static_cast<long long>(
          summary.total_daily_visit_demand_milli_units),
      static_cast<long long>(
          summary.mean_daily_visit_demand_milli_units),
      static_cast<long long>(summary.total_site_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_facility_count, summary.node_count,
      summary.seat_bank_count,
      static_cast<long long>(
          summary.mean_seat_stage_milli),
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
            "##worship195_connectivity", ImVec2(0.0f, canvas_h),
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
        const Facility195& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation195 evaluation =
            evaluate_facility195(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, operational_power %lld)",
            facility.id.c_str(),
            facility_kind_name195(facility.kind),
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
              detail::withheld_note195(evaluation, duplicate);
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
              std::to_string(evaluation.seat_bank_count) +
              " seat-bank nodes, mean readiness stage " +
              std::to_string(
                  evaluation.mean_seat_stage_milli);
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
            "##worship195_links", ImVec2(0.0f, canvas_h), true,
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
        const Facility195& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation195 evaluation =
            evaluate_facility195(*state, facility.id);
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
          for (const Link195* link :
               distinct_links195(facility)) {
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
              detail::withheld_note195(evaluation, duplicate);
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
        "connector blue, attendee_route grey, "
        "service_route purple, access_route red); "
        "withheld facilities are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic195& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!facility_rows.empty() &&
      ImGui::BeginTable("##worship195_facilities_table", 7,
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
    for (const FacilityRow195& row : facility_rows) {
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
              row.daily_visit_demand_milli_units));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text195(row.status);
      ++result.facility_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##worship195_links_table", 7,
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
    for (const LinkRow195& row : link_rows) {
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
      detail::status_text195(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Seat-bank table: authored seat-class definitions
  // (seat_class, seat stage, service readiness share, congestion /
  // staff need, temperature window) per seat_class
  // node; empty nodes are in the node rows.
  {
    std::size_t seat_class_rows = 0;
    for (const NodeRow195& row : node_rows)
      if (row.kind == "seat_bank") ++seat_class_rows;
    if (seat_class_rows > 0 &&
        ImGui::BeginTable("##worship195_seat_banks_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Facility",
                              ImGuiTableColumnFlags_WidthFixed,
                              192.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("SeatClass",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / service readiness share",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Service / staff need",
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
      for (const NodeRow195& row : node_rows) {
        if (row.kind != "seat_bank") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.facility_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.seat_class.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.seat_stage_milli),
            static_cast<long long>(
                row.service_readiness_share_milli_permille));
        ImGui::TableSetColumnIndex(4);
        ImGui::Text(
            "%lld milli units/day, %lld milli h/day",
            static_cast<long long>(
                row.scheduling_need_milli_units_day),
            static_cast<long long>(
                row.staff_need_milli_units_day));
        ImGui::TableSetColumnIndex(5);
        ImGui::Text(
            "%lld..%lld milli C",
            static_cast<long long>(row.temp_min_milli_c),
            static_cast<long long>(row.temp_max_milli_c));
        ImGui::TableSetColumnIndex(6);
        ImGui::TextUnformatted(row.kind.c_str());
        ImGui::TableSetColumnIndex(7);
        detail::status_text195(row.status);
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
  probe->footer = describe195(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::worship195
