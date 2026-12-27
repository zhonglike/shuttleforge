#pragma once

// Shuttleforge editor, 183rd cut B group
// (2026-12-28): editor tourism / scenic attractions
// upgrade (tourism facility network definitions, node table with
// authored ticket-class definitions, route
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
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section and the firerescue179 fire/rescue section and the hospital180 hospital section and the school181 school section and the police182 police section), not a new panel: tourism facilities
// carry what the ecology / agriculture
// / fisheries / mining / logistics / port
// sections author, so the tourism facility definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a tourism facility; no node table, no ticket-class
// definition, no route link and no
// resource balance exists in the editor):
//   - facility definitions: id / name / kind
//     (scenic_area, museum, theme_park,
//     heritage_site, nature_reserve, cultural_district, resort
//     or visitor_center) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- catchment span in
//     milli km [100, 1000000], site area
//     in milli m2 [1, 400000000000],
//     operational power in milli kW [0, 300000],
//     daily visitor demand and authored daily reception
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
//     facility_kind_range183: a nature_reserve
//     authors catchment span at least 10000 milli km
//     (10 km) and operational power at least
//     30000 milli kW, a theme_park catchment span at
//     most 35000 milli km (35 km theme-park
//     window) and at least ten percent availability
//     share, a visitor_center ambient at most
//     5 deg C (climate-controlled ticket archive window), a scenic_area catchment span at
//     least 110000 milli km (110 km)), else
//     FacilityKindConflict. Authored resource must
//     conserve exactly: resource inbound equals
//     resource outbound plus resource losses, else
//     ResourceImbalance; authored daily visitor
//     demand over the authored daily reception
//     capacity is CapacityExceeded;
//   - a node table per facility: node id, name,
//     kind (ticket_gate / viewpoint / exhibition_hall /
//     trailhead / parking_lot / shuttle_stop /
//     guide_station / ticket_bank), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], readiness_share
//     in milli permille [100, 1000000], scheduling
//     capacity in milli units/day [0, 1000000000],
//     signed net resource flow in milli units/day
//     [-1000000000, 1000000000] (positive =
//     shuttle_stop supply or ticket_bank release,
//     negative = guide_station draw or ticket_bank
//     filling), stored tickets and ticket capacity
//     in milli units [0, 1000000000000], and an
//     authored ticket-class definition: ticket_class (empty /
//     standard / priority / group_ticket / member_pass / season_pass
//     / student_ticket / reserve_quota), ticket stage in
//     milli stages [0, 5000] (1000 arrived, 2000
//     unloading, 3000 stored, 4000 loading, 5000
//     departed), scheduling need in milli
//     t/day [0, 20000], staff need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a ticket_bank authors a
//     non-empty ticket class (with stage at least 1000
//     and positive service / staff need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. A ticket_class
//     node whose readiness_share is below twenty
//     milli permille per milli units/day of service
//     need is CongestionRisk; stored tickets above
//     900 permille of ticket capacity
//     (priority ticket_class and cultural_district facilities
//     exempt) is TicketSaturationRisk; an inverted temperature
//     window, or facility ambient temperature
//     outside the ticket-class window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a viewpoint with degree
//     above one or a ticket_gate with degree below
//     two is TopologyConflict. Net resource flow must
//     agree with the node kind (a shuttle_stop
//     never authors negative net resource flow, a
//     guide_station never positive, ticket_gate /
//     viewpoint / exhibition_hall / trailhead /
//     parking_lot author exactly zero, a
//     ticket_bank may fill or release), else
//     TopologyConflict; net resource flow beyond the
//     authored scheduling capacity is
//     CapacityExceeded. Only a ticket_bank may
//     author stored tickets or ticket capacity,
//     stored tickets over ticket capacity is
//     CapacityExceeded, and a ticket_bank flowing
//     with no ticket capacity is
//     TopologyConflict;
//   - a route link table per facility:
//     link id, name, kind (tour_route /
//     shuttle_route / connector / guided_route /
//     supply_route / exchange_route), channel_class
//     (tour_bus / shuttle_van / supply_van /
//     mobile_guide / outreach_unit / online_channel), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], leg count in
//     milli legs [1000, 20000], passenger capacity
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
//     facility-kind contradictions (a shuttle_route
//     outside a museum / theme_park / heritage_site
//     / resort facility, an outreach_unit outside
//     a cultural_district / theme_park / heritage_site facility
//     or a non-outreach_unit channel_class inside a cultural_district,
//     a nature_reserve link service over 30000 or a
//     visitor_center link over 10000 milli km, a
//     cultural_district scheduling-loss share over 40000 milli
//     permille, a fractional leg count, a
//     self-loop, a service radius under the
//     catchment span, a guided_route
//     touching no exhibition_hall node, a supply_route
//     touching no trailhead or parking_lot node)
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
//     shuttle_stop / guide_station / ticket_bank node
//     counts, total signed net resource flow, total
//     stored tickets and ticket capacity, storage
//     fill in permille, mean readiness stage and
//     mean staff need over ticket-bank nodes, total
//     ticket scheduling need, total link length,
//     mean service radius, total link resource flow
//     and scheduling capacity, resource balance residual,
//     demand ratio in permille (daily visitor
//     demand over authored daily reception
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
//     authored-data arithmetic, not a tour / ticketing or
//     resource simulation;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / ssegment158 /
//     craft159 / loot160 / buff161 / weather162
//     / vehicle163 / building164 / ecology165 /
//     water166 / road167 / power168 paradigm),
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
//     stored tickets),
//     congestion risk, ticket_saturation and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed link;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize183).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; facility kind and
//     every facility parameter are authored
//     atomically, a node kind, ticket-class definition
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
// Honest limits: runtime tour simulation
// NOT_DONE (nothing here moves a ticket class, advances
// a ticket stage or touches a solver),
// ticketing simulation NOT_DONE (no ticket resource
// moves over time, no stored ticket fills or
// releases, no readiness_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize183 is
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

namespace wf::editor::tourism183 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeTourSimulationDone = false;
inline constexpr bool kTicketingSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredFacilityOnly = true;
inline constexpr std::size_t kAppPanelCount183 = 68;
inline constexpr std::size_t kI18nEntryCount183 = 114;
inline constexpr std::size_t kCjkMergeCount183 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxFacilitys183 = 256;
inline constexpr std::size_t kMaxNodesPerFacility183 = 1024;
inline constexpr std::size_t kMaxLinksPerFacility183 = 2048;
inline constexpr std::size_t kMaxIdLength183 = 64;
inline constexpr std::size_t kMaxNodeIdLength183 = 48;
inline constexpr std::size_t kMaxNameLength183 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinServiceSpanMilliKm183 = 100;
inline constexpr std::int64_t kMaxServiceSpanMilliKm183 =
    1000000;
inline constexpr std::int64_t kMaxSiteAreaMilliM2183 =
    400000000000LL;
inline constexpr std::int64_t kMaxOperatingPowerMilliKw183 = 300000;
inline constexpr std::int64_t kMaxDailyVisitorMilliUnits183 =
    2000000000000LL;
inline constexpr std::int64_t kMaxTicketClassMilliUnitsDay183 =
    2000000000000LL;
inline constexpr std::int64_t kMaxAvailabilityShareMilliPermille183 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC183 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC183 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM183 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliUnitsDay183 =
    1000000000;
inline constexpr std::int64_t kMaxNetResourceFlowMilliUnitsDay183 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm183 = 10000000;
inline constexpr std::int64_t kMinLegCountMilli183 = 1000;
inline constexpr std::int64_t kMaxLegCountMilli183 = 20000;
inline constexpr std::int64_t kMinPassengerCapacityMilliPersons183 = 1000;
inline constexpr std::int64_t kMaxPassengerCapacityMilliPersons183 = 200000;
inline constexpr std::int64_t kMaxServiceRadiusMilliDm183 =
    1000000;
inline constexpr std::int64_t kMaxSchedulingLossShareMilliPermille183 = 200000;
inline constexpr std::int64_t kMaxLinkHaulMilliUnitsDay183 =
    1000000000;
inline constexpr std::int64_t kMaxSchedulingLossMilliUnitsDay183 = 1000000000;
inline constexpr std::int64_t
    kMaxStoredTicketsMilliUnits183 = 1000000000000LL;
inline constexpr std::int64_t kMaxNatureReserveServiceRadiusMilliDm183 = 30000;
inline constexpr std::int64_t kMaxVisitorCenterServiceRadiusMilliDm183 =
    10000;
inline constexpr std::int64_t kMaxCulturalDistrictSchedulingLossShareMilliPermille183 =
    40000;
inline constexpr std::int64_t kMinReadinessShareMilliPermille183 = 100;
inline constexpr std::int64_t kMaxReadinessShareMilliPermille183 =
    1000000;
inline constexpr std::int64_t kMaxTicketStageMilli183 = 5000;
inline constexpr std::int64_t kMaxSchedulingNeedMilliUnitsDay183 = 20000;
inline constexpr std::int64_t kMaxStaffNeedMilliHoursDay183 = 24000;
// Low-grade threshold: readiness_share share (milli
// permille) below this factor times the ticket_class
// scheduling need (milli units/day) is CongestionRisk.
inline constexpr std::int64_t kCongestionPerSchedulingNeed183 = 20;
inline constexpr std::int64_t
    kTicketSaturationStoragePermille183 = 900;

enum class FacilityKind183 {
  ScenicArea,
  Museum,
  ThemePark,
  HeritageSite,
  NatureReserve,
  CulturalDistrict,
  Resort,
  VisitorCenter,
};

inline const char* facility_kind_name183(FacilityKind183 facility_kind) {
  switch (facility_kind) {
    case FacilityKind183::ScenicArea: return "scenic_area";
    case FacilityKind183::Museum: return "museum";
    case FacilityKind183::ThemePark: return "theme_park";
    case FacilityKind183::HeritageSite: return "heritage_site";
    case FacilityKind183::NatureReserve: return "nature_reserve";
    case FacilityKind183::CulturalDistrict: return "cultural_district";
    case FacilityKind183::Resort: return "resort";
    case FacilityKind183::VisitorCenter: return "visitor_center";
  }
  return "scenic_area";
}

// Window that defines a facility_kind. A facility
// authored outside its window is a
// FacilityKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct FacilityKindRange183 {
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

inline FacilityKindRange183 facility_kind_range183(
    FacilityKind183 facility_kind) {
  switch (facility_kind) {
    case FacilityKind183::ScenicArea:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case FacilityKind183::Museum:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case FacilityKind183::ThemePark:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case FacilityKind183::HeritageSite:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case FacilityKind183::NatureReserve:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case FacilityKind183::CulturalDistrict:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case FacilityKind183::Resort:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case FacilityKind183::VisitorCenter:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind183 {
  TicketGate,
  Viewpoint,
  ExhibitionHall,
  Trailhead,
  ParkingLot,
  ShuttleStop,
  GuideStation,
  TicketBank,
};

inline const char* node_kind_name183(NodeKind183 kind) {
  switch (kind) {
    case NodeKind183::TicketGate: return "ticket_gate";
    case NodeKind183::Viewpoint: return "viewpoint";
    case NodeKind183::ExhibitionHall:
      return "exhibition_hall";
    case NodeKind183::Trailhead: return "trailhead";
    case NodeKind183::ParkingLot: return "parking_lot";
    case NodeKind183::ShuttleStop: return "shuttle_stop";
    case NodeKind183::GuideStation: return "guide_station";
    case NodeKind183::TicketBank: return "ticket_bank";
  }
  return "ticket_gate";
}

enum class LinkKind183 {
  TourRoute,
  ShuttleRoute,
  Connector,
  GuidedRoute,
  SupplyRoute,
  ExchangeRoute,
};

inline const char* link_kind_name183(LinkKind183 kind) {
  switch (kind) {
    case LinkKind183::TourRoute: return "tour_route";
    case LinkKind183::ShuttleRoute: return "shuttle_route";
    case LinkKind183::Connector: return "connector";
    case LinkKind183::GuidedRoute:
      return "guided_route";
    case LinkKind183::SupplyRoute:
      return "supply_route";
    case LinkKind183::ExchangeRoute: return "exchange_route";
  }
  return "tour_route";
}

enum class ChannelClass183 {
  TourBus,
  ShuttleVan,
  SupplyVan,
  MobileGuide,
  OutreachUnit,
  OnlineChannel,
};

inline const char* channel_class_name183(ChannelClass183 channel_class) {
  switch (channel_class) {
    case ChannelClass183::TourBus: return "tour_bus";
    case ChannelClass183::ShuttleVan: return "shuttle_van";
    case ChannelClass183::SupplyVan: return "supply_van";
    case ChannelClass183::MobileGuide: return "mobile_guide";
    case ChannelClass183::OutreachUnit: return "outreach_unit";
    case ChannelClass183::OnlineChannel: return "online_channel";
  }
  return "tour_bus";
}

enum class TicketClass183 {
  Empty,
  Standard,
  Priority,
  GroupTicket,
  MemberPass,
  SeasonPass,
  StudentTicket,
  ReserveQuota,
};

inline const char* ticket_class_name183(TicketClass183 ticket_class) {
  switch (ticket_class) {
    case TicketClass183::Empty: return "empty";
    case TicketClass183::Standard: return "standard";
    case TicketClass183::Priority: return "priority";
    case TicketClass183::GroupTicket: return "group_ticket";
    case TicketClass183::MemberPass: return "member_pass";
    case TicketClass183::SeasonPass: return "season_pass";
    case TicketClass183::StudentTicket: return "student_ticket";
    case TicketClass183::ReserveQuota: return "reserve_quota";
  }
  return "empty";
}

enum class DiagnosticKind183 {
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
  TicketSaturationRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name183(
    DiagnosticKind183 kind) {
  switch (kind) {
    case DiagnosticKind183::DuplicateFacilityId:
      return "DuplicateFacilityId";
    case DiagnosticKind183::EmptyFacilityName:
      return "EmptyFacilityName";
    case DiagnosticKind183::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind183::FacilityKindConflict:
      return "FacilityKindConflict";
    case DiagnosticKind183::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind183::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind183::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind183::SchedulingLossConflict:
      return "SchedulingLossConflict";
    case DiagnosticKind183::ResourceImbalance:
      return "ResourceImbalance";
    case DiagnosticKind183::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind183::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind183::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind183::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind183::CongestionRisk:
      return "CongestionRisk";
    case DiagnosticKind183::TicketSaturationRisk:
      return "TicketSaturationRisk";
    case DiagnosticKind183::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err183(const char* name,
                          const std::string& detail) {
  return std::string("Tourism183") + name + ":" + detail;
}
inline bool valid_id183(const std::string& id,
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
inline bool blank183(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free183(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp183(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node183 {
  std::string id;
  std::string name;
  NodeKind183 kind = NodeKind183::TicketGate;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t readiness_share_milli_permille = 10000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  // Signed net resource flow: positive shuttle_stop
  // response or ticket_bank release, negative ticket_class
  // uptake or ticket_bank filling, zero for
  // passive node kinds.
  std::int64_t net_resource_flow_milli_units_day = 0;
  // TicketBank only: stored tickets never above
  // ticket_bank capacity (CapacityExceeded).
  std::int64_t stored_tickets_milli_units = 0;
  std::int64_t ticket_capacity_milli_units = 0;
  // Authored ticket-class definition. Only a ticket_bank
  // authors a non-empty ticket class; every other node
  // authors empty with zero stage and needs.
  TicketClass183 ticket_class = TicketClass183::Empty;
  std::int64_t ticket_stage_milli = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t staff_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node183& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           readiness_share_milli_permille == o.readiness_share_milli_permille &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           net_resource_flow_milli_units_day == o.net_resource_flow_milli_units_day &&
           stored_tickets_milli_units ==
               o.stored_tickets_milli_units &&
           ticket_capacity_milli_units ==
               o.ticket_capacity_milli_units &&
           ticket_class == o.ticket_class &&
           ticket_stage_milli == o.ticket_stage_milli &&
           scheduling_need_milli_units_day ==
               o.scheduling_need_milli_units_day &&
           staff_need_milli_hours_day ==
               o.staff_need_milli_hours_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link183 {
  std::string id;
  std::string name;
  LinkKind183 kind = LinkKind183::TourRoute;
  ChannelClass183 channel_class = ChannelClass183::TourBus;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t leg_count_milli = 2000;
  std::int64_t passenger_capacity_milli_persons = 70000;
  std::int64_t service_radius_milli_km = 35000;
  std::int64_t scheduling_loss_share_milli_permille = 20000;
  std::int64_t scheduling_flow_milli_units_day = 1000000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  std::int64_t scheduling_loss_milli_units_day = 20000;
  bool operator==(const Link183& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           channel_class == o.channel_class && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           leg_count_milli == o.leg_count_milli &&
           passenger_capacity_milli_persons == o.passenger_capacity_milli_persons &&
           service_radius_milli_km == o.service_radius_milli_km &&
           scheduling_loss_share_milli_permille == o.scheduling_loss_share_milli_permille &&
           scheduling_flow_milli_units_day == o.scheduling_flow_milli_units_day &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           scheduling_loss_milli_units_day == o.scheduling_loss_milli_units_day;
  }
};

struct Facility183 {
  std::string id;
  std::string name;
  FacilityKind183 kind = FacilityKind183::Museum;
  std::int64_t catchment_span_milli_km = 10000;
  std::int64_t site_area_milli_m2 = 5000000;
  std::int64_t operational_power_milli_kw = 50000;
  std::int64_t daily_visitor_demand_milli_units = 60000000;
  // Authored daily capacity, milli units per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_reception_capacity_milli_units = 120000000;
  std::int64_t resource_inbound_milli_units_day = 70000000;
  std::int64_t resource_outbound_milli_units_day = 60000000;
  std::int64_t resource_losses_milli_units_day = 10000000;
  std::int64_t availability_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node183> nodes;
  std::vector<Link183> links;
  const Node183* find_node(const std::string& node_id) const {
    for (const Node183& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link183* find_link(
      const std::string& link_id) const {
    for (const Link183& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Facility183& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           catchment_span_milli_km == o.catchment_span_milli_km &&
           site_area_milli_m2 == o.site_area_milli_m2 &&
           operational_power_milli_kw == o.operational_power_milli_kw &&
           daily_visitor_demand_milli_units ==
               o.daily_visitor_demand_milli_units &&
           daily_reception_capacity_milli_units ==
               o.daily_reception_capacity_milli_units &&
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

struct State183 {
  std::size_t capacity = 64;  // authored facility rows
  // Authored node / link bounds per facility.
  std::size_t max_nodes_per_facility = 128;
  std::size_t max_links_per_facility = 256;
  // Authored total-length bound per facility, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_facility = 100000000;
  std::vector<Facility183> facilities;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateFacilityId diagnostic, never used.
  const Facility183* find_facility(const std::string& id) const {
    for (const Facility183& facility : facilities)
      if (facility.id == id) return &facility;
    return nullptr;
  }
  bool operator==(const State183& o) const {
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

inline State183 make_default_state183() { return State183(); }

inline Node183 make_node183(
    const std::string& id, const std::string& name,
    NodeKind183 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t readiness_share_milli_permille,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t net_resource_flow_milli_units_day,
    std::int64_t stored_tickets_milli_units = 0,
    std::int64_t ticket_capacity_milli_units = 0) {
  Node183 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.readiness_share_milli_permille = readiness_share_milli_permille;
  node.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  node.net_resource_flow_milli_units_day = net_resource_flow_milli_units_day;
  node.stored_tickets_milli_units = stored_tickets_milli_units;
  node.ticket_capacity_milli_units = ticket_capacity_milli_units;
  if (kind == NodeKind183::TicketBank) {
    // Convenience ticket-class definition for a ticket class
    // node; set_node183 authors it atomically
    // when a different ticket class is wanted.
    node.ticket_class = TicketClass183::Standard;
    node.ticket_stage_milli = 3000;
    node.scheduling_need_milli_units_day = 5000;
    node.staff_need_milli_hours_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link183 make_link183(
    const std::string& id, const std::string& name,
    LinkKind183 kind, ChannelClass183 channel_class,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t leg_count_milli, std::int64_t passenger_capacity_milli_persons,
    std::int64_t service_radius_milli_km,
    std::int64_t scheduling_loss_share_milli_permille,
    std::int64_t scheduling_flow_milli_units_day,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t scheduling_loss_milli_units_day) {
  Link183 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.channel_class = channel_class;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.leg_count_milli = leg_count_milli;
  link.passenger_capacity_milli_persons = passenger_capacity_milli_persons;
  link.service_radius_milli_km = service_radius_milli_km;
  link.scheduling_loss_share_milli_permille = scheduling_loss_share_milli_permille;
  link.scheduling_flow_milli_units_day = scheduling_flow_milli_units_day;
  link.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  link.scheduling_loss_milli_units_day = scheduling_loss_milli_units_day;
  return link;
}

inline Facility183 make_facility183(
    const std::string& id, const std::string& name,
    FacilityKind183 kind, std::int64_t catchment_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t operational_power_milli_kw,
    std::int64_t daily_visitor_demand_milli_units,
    std::int64_t daily_reception_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Facility183 facility;
  facility.id = id;
  facility.name = name;
  facility.kind = kind;
  facility.catchment_span_milli_km = catchment_span_milli_km;
  facility.site_area_milli_m2 = site_area_milli_m2;
  facility.operational_power_milli_kw = operational_power_milli_kw;
  facility.daily_visitor_demand_milli_units =
      daily_visitor_demand_milli_units;
  facility.daily_reception_capacity_milli_units =
      daily_reception_capacity_milli_units;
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
inline std::vector<const Node183*> distinct_nodes183(
    const Facility183& facility) {
  std::vector<const Node183*> out;
  std::set<std::string> seen;
  for (const Node183& node : facility.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link183*> distinct_links183(
    const Facility183& facility) {
  std::vector<const Link183*> out;
  std::set<std::string> seen;
  for (const Link183& link : facility.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree183(const Facility183& facility,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node183* node : distinct_nodes183(facility))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link183* link :
       distinct_links183(facility)) {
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
inline std::size_t component_count183(
    const Facility183& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node183* node : distinct_nodes183(facility))
    node_ids.insert(node->id);
  for (const Link183* link :
       distinct_links183(facility)) {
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

inline std::size_t node_kind_count183(const Facility183& facility,
                                      NodeKind183 kind) {
  std::size_t count = 0;
  for (const Node183* node : distinct_nodes183(facility))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count183(
    const Facility183& facility, LinkKind183 kind) {
  std::size_t count = 0;
  for (const Link183* link :
       distinct_links183(facility))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count183(
    const Facility183& facility) {
  std::set<int> seen;
  for (const Node183* node : distinct_nodes183(facility))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count183(
    const Facility183& facility) {
  std::set<int> seen;
  for (const Link183* link :
       distinct_links183(facility))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_channel_class_count183(
    const Facility183& facility) {
  std::set<int> seen;
  for (const Link183* link :
       distinct_links183(facility))
    seen.insert(static_cast<int>(link->channel_class));
  return seen.size();
}

inline std::int64_t total_length183(
    const Facility183& facility) {
  std::int64_t total = 0;
  for (const Link183* link :
       distinct_links183(facility))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_scheduling_flow183(
    const Facility183& facility) {
  std::int64_t total = 0;
  for (const Link183* link :
       distinct_links183(facility))
    total += link->scheduling_flow_milli_units_day;
  return total;
}

inline std::int64_t total_link_scheduling_capacity183(
    const Facility183& facility) {
  std::int64_t total = 0;
  for (const Link183* link :
       distinct_links183(facility))
    total += link->scheduling_capacity_milli_units_day;
  return total;
}

// Mean link service radius, milli km; zero with
// no links.
inline std::int64_t mean_service_radius183(
    const Facility183& facility) {
  const std::size_t count = distinct_links183(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link183* link :
       distinct_links183(facility))
    total += link->service_radius_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_leg_count183(
    const Facility183& facility) {
  const std::size_t count = distinct_links183(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link183* link :
       distinct_links183(facility))
    total += link->leg_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// TicketClass inbound minus resource outbound minus resource losses
// losses,
// milli units per day; zero is exact authored
// resource conservation.
inline std::int64_t resource_residual183(
    const Facility183& facility) {
  return facility.resource_inbound_milli_units_day -
         facility.resource_outbound_milli_units_day -
         facility.resource_losses_milli_units_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille183(
    const Facility183& facility) {
  if (facility.daily_reception_capacity_milli_units <= 0) return 0;
  return facility.daily_visitor_demand_milli_units * 1000 /
         facility.daily_reception_capacity_milli_units;
}

// Authored scheduling_loss at the authored ticket_gate and scheduling_loss
// share, milli units/day: scheduling_flow_milli_units_day *
// scheduling_loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored scheduling_loss is returned so no
// scheduling_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_scheduling_loss183(const Link183& link) {
  if (link.scheduling_flow_milli_units_day < 0 ||
      link.scheduling_flow_milli_units_day > kMaxLinkHaulMilliUnitsDay183 ||
      link.scheduling_loss_share_milli_permille < 0 ||
      link.scheduling_loss_share_milli_permille >
          kMaxSchedulingLossShareMilliPermille183)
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
inline std::int64_t connectivity_permille183(
    const Facility183& facility) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links183(facility).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count183(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count183(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_channel_class_count183(facility)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count183(facility);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille183(
    const Facility183& facility) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille183(facility) / 2);
  const std::int64_t score =
      connectivity_permille183(facility) - penalty;
  return score < 0 ? 0 : score;
}

// Mean ticket stage over distinct ticket-bank nodes,
// milli stages; zero with no ticket-bank node.
inline std::int64_t mean_ticket_stage183(
    const Facility183& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node183* node : distinct_nodes183(facility))
    if (node->kind == NodeKind183::TicketBank) {
      total += node->ticket_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock scheduling need over distinct
// ticket-bank nodes, milli units/day.
inline std::int64_t total_scheduling_need183(
    const Facility183& facility) {
  std::int64_t total = 0;
  for (const Node183* node : distinct_nodes183(facility))
    if (node->kind == NodeKind183::TicketBank)
      total += node->scheduling_need_milli_units_day;
  return total;
}

// Mean staff need over distinct ticket-bank nodes,
// milli hours/day; zero with no ticket-bank node.
inline std::int64_t mean_staff_need183(
    const Facility183& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node183* node : distinct_nodes183(facility))
    if (node->kind == NodeKind183::TicketBank) {
      total += node->staff_need_milli_hours_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state183(const State183& state) {
  if (!state.authored_only)
    return detail::err183("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxFacilitys183)
    return detail::err183(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_facility < 1 ||
      state.max_nodes_per_facility > kMaxNodesPerFacility183)
    return detail::err183(
        "MaxNodesInvalid",
        "max_nodes_per_facility=" +
            std::to_string(state.max_nodes_per_facility));
  if (state.max_links_per_facility < 1 ||
      state.max_links_per_facility >
          kMaxLinksPerFacility183)
    return detail::err183(
        "MaxLinksInvalid",
        "max_links_per_facility=" +
            std::to_string(state.max_links_per_facility));
  if (state.max_total_length_per_facility < 1 ||
      state.max_total_length_per_facility > 4000000000000LL)
    return detail::err183(
        "MaxTotalLengthInvalid",
        "max_total_length_per_facility=" +
            std::to_string(state.max_total_length_per_facility));
  if (state.facilities.size() > kMaxFacilitys183)
    return detail::err183(
        "FacilityCountOverCap",
        "count=" + std::to_string(state.facilities.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Facility183& facility : state.facilities) {
    if (!detail::valid_id183(facility.id, kMaxIdLength183))
      return detail::err183("FacilityIdInvalid",
                            "id=" + facility.id);
    if (facility.name.size() > kMaxNameLength183 ||
        !detail::control_free183(facility.name))
      return detail::err183("FacilityNameInvalid",
                            "id=" + facility.id);
    if (!wide(facility.catchment_span_milli_km) ||
        !wide(facility.site_area_milli_m2) ||
        !wide(facility.operational_power_milli_kw) ||
        !wide(facility.daily_visitor_demand_milli_units) ||
        !wide(facility.daily_reception_capacity_milli_units) ||
        !wide(facility.resource_inbound_milli_units_day) ||
        !wide(facility.resource_outbound_milli_units_day) ||
        !wide(facility.resource_losses_milli_units_day) ||
        !wide(facility.availability_share_milli_permille) ||
        !wide(facility.temperature_milli_c))
      return detail::err183("FacilityParameterInvalid",
                            "id=" + facility.id);
    if (facility.nodes.size() > kMaxNodesPerFacility183)
      return detail::err183(
          "NodeCountOverCap",
          "id=" + facility.id +
              ":count=" + std::to_string(facility.nodes.size()));
    for (const Node183& node : facility.nodes) {
      if (!detail::valid_id183(node.id, kMaxNodeIdLength183))
        return detail::err183(
            "NodeIdInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength183 ||
          !detail::control_free183(node.name))
        return detail::err183(
            "NodeNameInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.readiness_share_milli_permille) ||
          !wide(node.scheduling_capacity_milli_units_day) ||
          !wide(node.net_resource_flow_milli_units_day) ||
          !wide(node.stored_tickets_milli_units) ||
          !wide(node.ticket_capacity_milli_units) ||
          !wide(node.ticket_stage_milli) ||
          !wide(node.scheduling_need_milli_units_day) ||
          !wide(node.staff_need_milli_hours_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err183(
            "NodeParameterInvalid",
            "facility=" + facility.id + ":node=" + node.id);
    }
    if (facility.links.size() > kMaxLinksPerFacility183)
      return detail::err183(
          "LinkCountOverCap",
          "id=" + facility.id + ":count=" +
              std::to_string(facility.links.size()));
    for (const Link183& link : facility.links) {
      if (!detail::valid_id183(link.id, kMaxNodeIdLength183))
        return detail::err183(
            "LinkIdInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength183 ||
          !detail::control_free183(link.name))
        return detail::err183(
            "LinkNameInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (!detail::valid_id183(link.from_node,
                               kMaxNodeIdLength183) ||
          !detail::valid_id183(link.to_node,
                               kMaxNodeIdLength183))
        return detail::err183(
            "LinkNodeInvalid",
            "facility=" + facility.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.leg_count_milli) ||
          !wide(link.passenger_capacity_milli_persons) ||
          !wide(link.service_radius_milli_km) ||
          !wide(link.scheduling_loss_share_milli_permille) ||
          !wide(link.scheduling_flow_milli_units_day) ||
          !wide(link.scheduling_capacity_milli_units_day) ||
          !wide(link.scheduling_loss_milli_units_day))
        return detail::err183(
            "LinkParameterInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic183 {
  DiagnosticKind183 kind =
      DiagnosticKind183::ParameterOutOfRange;
  std::string entity;     // facility / node / link / facilities
  std::string subject;    // facility id (or facilities)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // facility row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic183 make_diagnostic183(
    DiagnosticKind183 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic183 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err183(diagnostic_kind_name183(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain183 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain183> facility_domains183(
    const Facility183& facility) {
  std::vector<ParamDomain183> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain183 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("catchment_span_milli_km", facility.catchment_span_milli_km,
      kMinServiceSpanMilliKm183, kMaxServiceSpanMilliKm183);
  add("site_area_milli_m2", facility.site_area_milli_m2,
      1, kMaxSiteAreaMilliM2183);
  add("operational_power_milli_kw", facility.operational_power_milli_kw,
      0, kMaxOperatingPowerMilliKw183);
  add("daily_visitor_demand_milli_units",
      facility.daily_visitor_demand_milli_units, 0,
      kMaxDailyVisitorMilliUnits183);
  add("daily_reception_capacity_milli_units",
      facility.daily_reception_capacity_milli_units, 0,
      kMaxDailyVisitorMilliUnits183);
  add("resource_inbound_milli_units_day",
      facility.resource_inbound_milli_units_day, 0,
      kMaxTicketClassMilliUnitsDay183);
  add("resource_outbound_milli_units_day",
      facility.resource_outbound_milli_units_day, 0, kMaxTicketClassMilliUnitsDay183);
  add("resource_losses_milli_units_day",
      facility.resource_losses_milli_units_day, 0,
      kMaxTicketClassMilliUnitsDay183);
  add("availability_share_milli_permille",
      facility.availability_share_milli_permille, 0,
      kMaxAvailabilityShareMilliPermille183);
  add("temperature_milli_c", facility.temperature_milli_c,
      kMinTemperatureMilliC183, kMaxTemperatureMilliC183);
  return domains;
}
inline std::vector<ParamDomain183> node_domains183(
    const Node183& node) {
  std::vector<ParamDomain183> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain183 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM183,
      kMaxCoordinateMilliM183);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM183,
      kMaxCoordinateMilliM183);
  add("readiness_share_milli_permille",
      node.readiness_share_milli_permille,
      kMinReadinessShareMilliPermille183,
      kMaxReadinessShareMilliPermille183);
  add("scheduling_capacity_milli_units_day", node.scheduling_capacity_milli_units_day,
      0, kMaxNodeLineCapacityMilliUnitsDay183);
  add("net_resource_flow_milli_units_day", node.net_resource_flow_milli_units_day,
      -kMaxNetResourceFlowMilliUnitsDay183, kMaxNetResourceFlowMilliUnitsDay183);
  add("stored_tickets_milli_units", node.stored_tickets_milli_units,
      0, kMaxStoredTicketsMilliUnits183);
  add("ticket_capacity_milli_units",
      node.ticket_capacity_milli_units, 0,
      kMaxStoredTicketsMilliUnits183);
  add("ticket_stage_milli", node.ticket_stage_milli, 0,
      kMaxTicketStageMilli183);
  add("scheduling_need_milli_units_day",
      node.scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay183);
  add("staff_need_milli_hours_day",
      node.staff_need_milli_hours_day, 0,
      kMaxStaffNeedMilliHoursDay183);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC183, kMaxTemperatureMilliC183);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC183, kMaxTemperatureMilliC183);
  return domains;
}
inline std::vector<ParamDomain183> link_domains183(
    const Link183& link) {
  std::vector<ParamDomain183> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain183 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm183);
  add("leg_count_milli", link.leg_count_milli,
      kMinLegCountMilli183, kMaxLegCountMilli183);
  add("passenger_capacity_milli_persons", link.passenger_capacity_milli_persons, kMinPassengerCapacityMilliPersons183,
      kMaxPassengerCapacityMilliPersons183);
  add("service_radius_milli_km", link.service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm183);
  add("scheduling_loss_share_milli_permille",
      link.scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille183);
  add("scheduling_flow_milli_units_day", link.scheduling_flow_milli_units_day, 0,
      kMaxLinkHaulMilliUnitsDay183);
  add("scheduling_capacity_milli_units_day",
      link.scheduling_capacity_milli_units_day, 0,
      kMaxLinkHaulMilliUnitsDay183);
  add("scheduling_loss_milli_units_day", link.scheduling_loss_milli_units_day, 0,
      kMaxSchedulingLossMilliUnitsDay183);
  return domains;
}
// First facility_kind rule the facility breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string facility_kind_conflict183(
    const Facility183& facility, std::string* field) {
  const FacilityKindRange183 range =
      facility_kind_range183(facility.kind);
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
inline std::string link_conflict183(
    const Facility183& facility, const Link183& link,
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
  if (link.kind == LinkKind183::ShuttleRoute &&
      facility.kind != FacilityKind183::Museum &&
      facility.kind != FacilityKind183::ThemePark &&
      facility.kind != FacilityKind183::HeritageSite &&
      facility.kind != FacilityKind183::Resort)
    return conflict(
        "kind",
        std::string("kind=shuttle_route:facility_kind=") +
            facility_kind_name183(facility.kind) +
            ":expected=museum_or_theme_park_or_"
            "heritage_site_or_resort");
  if (link.channel_class == ChannelClass183::OutreachUnit &&
      facility.kind != FacilityKind183::CulturalDistrict &&
      facility.kind != FacilityKind183::ThemePark &&
      facility.kind != FacilityKind183::HeritageSite)
    return conflict(
        "channel_class",
        std::string("channel_class=outreach_unit:facility_kind=") +
            facility_kind_name183(facility.kind) +
            ":expected=cultural_district_or_theme_park_or_"
            "heritage_site");
  if (facility.kind == FacilityKind183::CulturalDistrict &&
      link.channel_class != ChannelClass183::OutreachUnit)
    return conflict(
        "channel_class",
        std::string("channel_class=") +
            channel_class_name183(link.channel_class) +
            ":facility_kind=cultural_district:expected=outreach_unit");
  if (facility.kind == FacilityKind183::NatureReserve &&
      link.service_radius_milli_km >
          kMaxNatureReserveServiceRadiusMilliDm183)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=nature_reserve:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxNatureReserveServiceRadiusMilliDm183));
  if (facility.kind == FacilityKind183::VisitorCenter &&
      link.service_radius_milli_km >
          kMaxVisitorCenterServiceRadiusMilliDm183)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=visitor_center:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxVisitorCenterServiceRadiusMilliDm183));
  if (facility.kind == FacilityKind183::CulturalDistrict &&
      link.scheduling_loss_share_milli_permille >
          kMaxCulturalDistrictSchedulingLossShareMilliPermille183)
    return conflict(
        "scheduling_loss_share_milli_permille",
        "facility_kind=cultural_district:scheduling_loss_share_milli_permille=" +
            std::to_string(link.scheduling_loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxCulturalDistrictSchedulingLossShareMilliPermille183));
  if (link.service_radius_milli_km >= 0 &&
      link.service_radius_milli_km <
          facility.catchment_span_milli_km &&
      facility.catchment_span_milli_km >=
          kMinServiceSpanMilliKm183 &&
      facility.catchment_span_milli_km <=
          kMaxServiceSpanMilliKm183)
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
  const Node183* from = facility.find_node(link.from_node);
  const Node183* to = facility.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind183::GuidedRoute &&
        from->kind != NodeKind183::ExhibitionHall &&
        to->kind != NodeKind183::ExhibitionHall)
      return conflict(
          "kind",
          "kind=guided_route:from_kind=" +
              std::string(node_kind_name183(from->kind)) +
              ":to_kind=" + node_kind_name183(to->kind) +
              ":expected=exhibition_hall_node_at_an_end");
    if (link.kind == LinkKind183::SupplyRoute &&
        from->kind != NodeKind183::Trailhead &&
        from->kind != NodeKind183::ParkingLot &&
        to->kind != NodeKind183::Trailhead &&
        to->kind != NodeKind183::ParkingLot)
      return conflict(
          "kind",
          "kind=supply_route:from_kind=" +
              std::string(node_kind_name183(from->kind)) +
              ":to_kind=" + node_kind_name183(to->kind) +
              ":expected=trailhead_or_parking_lot_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored scheduling_loss disagrees with ticket_gate times
// scheduling-loss share; empty when it agrees within ten
// percent plus 1000 milli units/day.
inline std::string scheduling_loss_conflict183(
    const Link183& link, std::string* field) {
  const std::int64_t expected =
      expected_scheduling_loss183(link);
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
inline std::string link_signature183(
    const Link183& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name183(link.kind) + "|" +
         channel_class_name183(link.channel_class) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.leg_count_milli) + "|" +
         std::to_string(link.passenger_capacity_milli_persons) + "|" +
         std::to_string(link.service_radius_milli_km) + "|" +
         std::to_string(link.scheduling_loss_share_milli_permille) + "|" +
         std::to_string(link.scheduling_flow_milli_units_day) + "|" +
         std::to_string(link.scheduling_capacity_milli_units_day) + "|" +
         std::to_string(link.scheduling_loss_milli_units_day);
}
}  // namespace detail

inline std::vector<Diagnostic183> diagnostics183(
    const State183& state) {
  std::vector<Diagnostic183> out;
  if (state.facilities.size() > state.capacity) {
    out.push_back(detail::make_diagnostic183(
        DiagnosticKind183::CapacityExceeded, "facilities",
        "facilities", "capacity", state.facilities.size(), 0,
        "facilities=" + std::to_string(state.facilities.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility183& facility = state.facilities[i];
    if (!seen_facilities.insert(facility.id).second) {
      out.push_back(detail::make_diagnostic183(
          DiagnosticKind183::DuplicateFacilityId, "facility",
          facility.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank183(facility.name)) {
      out.push_back(detail::make_diagnostic183(
          DiagnosticKind183::EmptyFacilityName, "facility",
          facility.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain183& domain :
         detail::facility_domains183(facility)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic183(
          DiagnosticKind183::ParameterOutOfRange, "facility",
          facility.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::facility_kind_conflict183(facility, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic183(
          DiagnosticKind183::FacilityKindConflict, "facility",
          facility.id, conflict_field, i, 0,
          std::string("facility_kind=") +
              facility_kind_name183(facility.kind) + ":" +
              conflict));
    }
    if (resource_residual183(facility) != 0) {
      out.push_back(detail::make_diagnostic183(
          DiagnosticKind183::ResourceImbalance, "facility",
          facility.id, "resource_inbound_milli_units_day", i, 0,
          "resource_inbound_milli_units_day=" +
              std::to_string(facility.resource_inbound_milli_units_day) +
              ":resource_outbound_milli_units_day=" +
              std::to_string(facility.resource_outbound_milli_units_day) +
              ":resource_losses_milli_units_day=" +
              std::to_string(
                  facility.resource_losses_milli_units_day) +
              ":residual=" +
              std::to_string(resource_residual183(facility)) +
              ":expected=supply_equals_resource_outbound_plus_losses"));
    }
    if (facility.daily_visitor_demand_milli_units >
        facility.daily_reception_capacity_milli_units) {
      out.push_back(detail::make_diagnostic183(
          DiagnosticKind183::CapacityExceeded, "facility",
          facility.id, "daily_reception_capacity_milli_units", i, 0,
          "daily_visitor_demand_milli_units=" +
              std::to_string(
                  facility.daily_visitor_demand_milli_units) +
              ":daily_reception_capacity_milli_units=" +
              std::to_string(
                  facility.daily_reception_capacity_milli_units)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node183& node : facility.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node183& node = facility.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::DuplicateNodeId, "node",
            facility.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain183& domain :
           detail::node_domains183(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::ParameterOutOfRange, "node",
            facility.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree183(facility, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::IsolatedNode, "node", facility.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name183(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind183::Viewpoint &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=viewpoint:degree=" +
                std::to_string(degree) +
                ":expected=viewpoint_degree_one"));
      } else if (node.kind == NodeKind183::TicketGate &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=ticket_gate:degree=" +
                std::to_string(degree) +
                ":expected=scheduling_degree_at_least_two"));
      }
      // Net resource flow sign must agree with the node kind:
      // shuttle_stop >= 0, guide_station <= 0, passive
      // exactly 0, ticket_bank either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind183::ShuttleStop &&
          node.kind != NodeKind183::GuideStation &&
          node.kind != NodeKind183::TicketBank;
      if ((node.kind == NodeKind183::ShuttleStop &&
           node.net_resource_flow_milli_units_day < 0) ||
          (node.kind == NodeKind183::GuideStation &&
           node.net_resource_flow_milli_units_day > 0) ||
          (passive && node.net_resource_flow_milli_units_day != 0)) {
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::TopologyConflict, "node",
            facility.id, node.id + ":net_resource_flow_milli_units_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name183(node.kind) +
                ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":expected=net_flow_sign_matches_kind"));
      }
      if (node.net_resource_flow_milli_units_day >
              node.scheduling_capacity_milli_units_day ||
          node.net_resource_flow_milli_units_day <
              -node.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::CapacityExceeded, "node",
            facility.id, node.id + ":scheduling_capacity_milli_units_day",
            i, s,
            "node=" + node.id + ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":scheduling_capacity_milli_units_day=" +
                std::to_string(node.scheduling_capacity_milli_units_day)));
      }
      if (node.kind != NodeKind183::TicketBank &&
          (node.stored_tickets_milli_units != 0 ||
           node.ticket_capacity_milli_units != 0)) {
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::TopologyConflict, "node",
            facility.id, node.id + ":stored_tickets_milli_units",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name183(node.kind) +
                ":stored_tickets_milli_units=" +
                std::to_string(node.stored_tickets_milli_units) +
                ":ticket_capacity_milli_units=" +
                std::to_string(
                    node.ticket_capacity_milli_units) +
                ":expected=ticket_bank_node_only"));
      }
      if (node.kind == NodeKind183::TicketBank &&
          node.net_resource_flow_milli_units_day != 0 &&
          node.ticket_capacity_milli_units == 0) {
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::TopologyConflict, "node",
            facility.id, node.id + ":ticket_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":kind=ticket_bank:net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":ticket_capacity_milli_units=0"
                ":expected=ticket_capacity_for_net_flow"));
      }
      if (node.stored_tickets_milli_units >
          node.ticket_capacity_milli_units) {
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::CapacityExceeded, "node",
            facility.id, node.id + ":ticket_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":stored_tickets_milli_units=" +
                std::to_string(node.stored_tickets_milli_units) +
                ":ticket_capacity_milli_units=" +
                std::to_string(
                    node.ticket_capacity_milli_units)));
      }
      // TicketClass definition agreement, congestion,
      // ticket_saturation and temperature window.
      const bool ticket_bank =
          node.kind == NodeKind183::TicketBank;
      if ((ticket_bank && node.ticket_class == TicketClass183::Empty) ||
          (!ticket_bank && node.ticket_class != TicketClass183::Empty) ||
          (ticket_bank &&
           (node.ticket_stage_milli < 1000 ||
            node.scheduling_need_milli_units_day <= 0 ||
            node.staff_need_milli_hours_day <= 0)) ||
          (!ticket_bank &&
           (node.ticket_stage_milli != 0 ||
            node.scheduling_need_milli_units_day != 0 ||
            node.staff_need_milli_hours_day != 0))) {
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::TopologyConflict, "node",
            facility.id, node.id + ":ticket_class", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name183(node.kind) +
                ":ticket_class=" + ticket_class_name183(node.ticket_class) +
                ":ticket_stage_milli=" +
                std::to_string(node.ticket_stage_milli) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":staff_need_milli_hours_day=" +
                std::to_string(
                    node.staff_need_milli_hours_day) +
                ":expected=ticket_class_definition_matches_kind"));
      }
      if (ticket_bank && node.ticket_class != TicketClass183::Empty &&
          node.scheduling_need_milli_units_day > 0 &&
          node.readiness_share_milli_permille <
              node.scheduling_need_milli_units_day *
                  kCongestionPerSchedulingNeed183) {
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::CongestionRisk, "node", facility.id,
            node.id + ":readiness_share_milli_permille", i, s,
            "node=" + node.id +
                ":ticket_class=" + ticket_class_name183(node.ticket_class) +
                ":readiness_share_milli_permille=" +
                std::to_string(
                    node.readiness_share_milli_permille) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":expected=readiness_share_at_least_twenty_per_"
                "scheduling_need"));
      }
      // TicketSaturation: stored tickets above 900 permille
      // of ticket capacity; priority ticket_class and
      // cultural_district facilities are exempt.
      if (ticket_bank && node.ticket_class != TicketClass183::Empty &&
          node.ticket_class != TicketClass183::Priority &&
          facility.kind != FacilityKind183::CulturalDistrict &&
          node.ticket_capacity_milli_units > 0 &&
          node.stored_tickets_milli_units * 1000 >
              kTicketSaturationStoragePermille183 *
                  node.ticket_capacity_milli_units) {
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::TicketSaturationRisk, "node", facility.id,
            node.id + ":stored_tickets_milli_units", i, s,
            "node=" + node.id +
                ":ticket_class=" + ticket_class_name183(node.ticket_class) +
                ":stored_tickets_milli_units=" +
                std::to_string(node.stored_tickets_milli_units) +
                ":ticket_capacity_milli_units=" +
                std::to_string(
                    node.ticket_capacity_milli_units) +
                ":expected=stored_at_most_900_permille_of_"
                "ticket_capacity_or_priority_or_"
                "cultural_district_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (ticket_bank && node.ticket_class != TicketClass183::Empty &&
           (facility.temperature_milli_c <
                node.temp_min_milli_c ||
            facility.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::TemperatureConflict, "node",
            facility.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":ticket_class=" + ticket_class_name183(node.ticket_class) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":facility_temperature_milli_c=" +
                std::to_string(facility.temperature_milli_c) +
                ":expected=ambient_inside_ticket_class_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link183& link = facility.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::DuplicateLink, "link",
            facility.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature183(link))
               .second) {
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::DuplicateLink, "link",
            facility.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain183& domain :
           detail::link_domains183(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::ParameterOutOfRange, "link",
            facility.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict183(facility, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::TopologyConflict, "link",
            facility.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::scheduling_loss_conflict183(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::SchedulingLossConflict, "link",
            facility.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.scheduling_flow_milli_units_day >
          link.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::CapacityExceeded, "link",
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
        out.push_back(detail::make_diagnostic183(
            DiagnosticKind183::DanglingNode, "link",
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
    const std::size_t components = component_count183(facility);
    if (components > 1) {
      out.push_back(detail::make_diagnostic183(
          DiagnosticKind183::DisconnectedComponent, "facility",
          facility.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (facility.nodes.size() > state.max_nodes_per_facility) {
      out.push_back(detail::make_diagnostic183(
          DiagnosticKind183::CapacityExceeded, "facility",
          facility.id, "nodes", i, facility.nodes.size(),
          "nodes=" + std::to_string(facility.nodes.size()) +
              ":max_nodes_per_facility=" +
              std::to_string(state.max_nodes_per_facility)));
    }
    if (facility.links.size() >
        state.max_links_per_facility) {
      out.push_back(detail::make_diagnostic183(
          DiagnosticKind183::CapacityExceeded, "facility",
          facility.id, "links", i, facility.links.size(),
          "links=" +
              std::to_string(facility.links.size()) +
              ":max_links_per_facility=" +
              std::to_string(state.max_links_per_facility)));
    }
    const std::int64_t total = total_length183(facility);
    if (total > state.max_total_length_per_facility) {
      out.push_back(detail::make_diagnostic183(
          DiagnosticKind183::CapacityExceeded, "facility",
          facility.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_facility=" +
              std::to_string(state.max_total_length_per_facility)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count183(const State183& state) {
  return diagnostics183(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, facility_kind conflict, ticket_gate imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason183(
    const State183& state, const std::string& facility_id) {
  std::size_t rows = 0;
  for (const Facility183& row : state.facilities)
    if (row.id == facility_id) ++rows;
  if (rows > 1) return "DuplicateFacilityId";
  for (const Diagnostic183& diagnostic :
       diagnostics183(state)) {
    if (diagnostic.subject != facility_id) continue;
    if (diagnostic.kind == DiagnosticKind183::EmptyFacilityName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind183::DuplicateFacilityId)
      continue;
    return diagnostic_kind_name183(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct FacilityEvaluation183 {
  std::string facility_id;
  bool known = false;
  bool withheld = true;
  FacilityKind183 kind = FacilityKind183::Museum;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t scheduling_count = 0;
  std::size_t shuttle_stop_count = 0;
  std::size_t guide_station_count = 0;
  std::size_t ticket_bank_count = 0;
  std::int64_t total_net_resource_flow_milli_units_day = 0;
  std::int64_t total_stored_tickets_milli_units = 0;
  std::int64_t total_ticket_capacity_milli_units = 0;
  std::int64_t case_fill_permille = 0;
  std::int64_t mean_ticket_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::int64_t mean_staff_need_milli_hours_day = 0;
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

inline FacilityEvaluation183 evaluate_facility183(
    const State183& state, const std::string& facility_id) {
  FacilityEvaluation183 evaluation;
  evaluation.facility_id = facility_id;
  const Facility183* facility = state.find_facility(facility_id);
  if (facility == nullptr) {
    evaluation.status = detail::err183(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=UnknownFacility");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = facility->kind;
  evaluation.node_count = distinct_nodes183(*facility).size();
  evaluation.link_count =
      distinct_links183(*facility).size();
  evaluation.component_count = component_count183(*facility);
  evaluation.scheduling_count =
      node_kind_count183(*facility, NodeKind183::TicketGate);
  evaluation.shuttle_stop_count =
      node_kind_count183(*facility, NodeKind183::ShuttleStop);
  evaluation.guide_station_count =
      node_kind_count183(*facility, NodeKind183::GuideStation);
  evaluation.ticket_bank_count =
      node_kind_count183(*facility, NodeKind183::TicketBank);
  for (const Node183* node : distinct_nodes183(*facility)) {
    evaluation.total_net_resource_flow_milli_units_day +=
        node->net_resource_flow_milli_units_day;
    evaluation.total_stored_tickets_milli_units +=
        node->stored_tickets_milli_units;
    evaluation.total_ticket_capacity_milli_units +=
        node->ticket_capacity_milli_units;
  }
  if (evaluation.total_ticket_capacity_milli_units > 0)
    evaluation.case_fill_permille =
        evaluation.total_stored_tickets_milli_units * 1000 /
        evaluation.total_ticket_capacity_milli_units;
  evaluation.mean_ticket_stage_milli =
      mean_ticket_stage183(*facility);
  evaluation.total_scheduling_need_milli_units_day =
      total_scheduling_need183(*facility);
  evaluation.mean_staff_need_milli_hours_day =
      mean_staff_need183(*facility);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count183(*facility);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count183(*facility);
  evaluation.distinct_channel_class_count =
      distinct_channel_class_count183(*facility);
  evaluation.total_length_milli_km = total_length183(*facility);
  evaluation.total_link_scheduling_flow_milli_units_day =
      total_link_scheduling_flow183(*facility);
  evaluation.total_link_scheduling_capacity_milli_units_day =
      total_link_scheduling_capacity183(*facility);
  evaluation.mean_service_radius_milli_km =
      mean_service_radius183(*facility);
  evaluation.mean_leg_count_milli =
      mean_leg_count183(*facility);
  evaluation.resource_residual_milli_units_day =
      resource_residual183(*facility);
  evaluation.demand_ratio_permille =
      demand_ratio_permille183(*facility);
  evaluation.connectivity_permille =
      connectivity_permille183(*facility);
  evaluation.health_permille = health_permille183(*facility);
  const std::string reason =
      detail::withheld_reason183(state, facility_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err183(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct FacilityRow183 {
  std::string facility_id;
  std::string name;
  std::string kind;
  std::int64_t site_area_milli_m2 = 0;
  std::int64_t operational_power_milli_kw = 0;
  std::int64_t daily_visitor_demand_milli_units = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t guide_station_count = 0;
  std::int64_t mean_ticket_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<FacilityRow183> facility_rows183(
    const State183& state) {
  const std::vector<Diagnostic183> diagnostics =
      diagnostics183(state);
  std::vector<FacilityRow183> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility183& facility = state.facilities[i];
    FacilityRow183 row;
    row.facility_id = facility.id;
    row.name = facility.name;
    row.kind = facility_kind_name183(facility.kind);
    row.site_area_milli_m2 = facility.site_area_milli_m2;
    row.operational_power_milli_kw = facility.operational_power_milli_kw;
    row.daily_visitor_demand_milli_units =
        facility.daily_visitor_demand_milli_units;
    row.node_count = distinct_nodes183(facility).size();
    row.link_count = distinct_links183(facility).size();
    row.guide_station_count =
        node_kind_count183(facility, NodeKind183::GuideStation);
    row.mean_ticket_stage_milli =
        mean_ticket_stage183(facility);
    row.connectivity_permille =
        connectivity_permille183(facility);
    row.demand_ratio_permille =
        demand_ratio_permille183(facility);
    row.status = "ok";
    for (const Diagnostic183& diagnostic : diagnostics) {
      if (diagnostic.subject == facility.id &&
          diagnostic.index == i &&
          diagnostic.entity != "facilities") {
        row.status = diagnostic_kind_name183(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(facility.id).second && row.status == "ok")
      row.status = "DuplicateFacilityId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow183 {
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

inline std::vector<LinkRow183> link_rows183(
    const State183& state) {
  const std::vector<Diagnostic183> diagnostics =
      diagnostics183(state);
  std::vector<LinkRow183> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility183& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link183& link = facility.links[s];
      LinkRow183 row;
      row.facility_id = facility.id;
      row.link_id = link.id;
      row.kind = link_kind_name183(link.kind);
      row.channel_class = channel_class_name183(link.channel_class);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.service_radius_milli_km = link.service_radius_milli_km;
      row.scheduling_flow_milli_units_day = link.scheduling_flow_milli_units_day;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic183& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name183(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow183 {
  std::string facility_id;
  std::string node_id;
  std::string kind;
  std::string ticket_class;
  std::int64_t ticket_stage_milli = 0;
  std::int64_t readiness_share_milli_permille = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t staff_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow183> node_rows183(
    const State183& state) {
  const std::vector<Diagnostic183> diagnostics =
      diagnostics183(state);
  std::vector<NodeRow183> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility183& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node183& node = facility.nodes[s];
      NodeRow183 row;
      row.facility_id = facility.id;
      row.node_id = node.id;
      row.kind = node_kind_name183(node.kind);
      row.ticket_class = ticket_class_name183(node.ticket_class);
      row.ticket_stage_milli = node.ticket_stage_milli;
      row.readiness_share_milli_permille =
          node.readiness_share_milli_permille;
      row.scheduling_need_milli_units_day =
          node.scheduling_need_milli_units_day;
      row.staff_need_milli_hours_day =
          node.staff_need_milli_hours_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic183& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name183(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary183 {
  std::size_t facility_count = 0;
  std::size_t distinct_facility_count = 0;
  std::size_t node_count = 0;     // distinct facilities/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct facilities (a
  // withheld facility still contributes its authored
  // numbers here, as in road167; the per-facility
  // evaluation is what withholds).
  std::int64_t total_daily_visitor_demand_milli_units = 0;
  std::int64_t mean_daily_visitor_demand_milli_units = 0;
  std::int64_t total_site_area_milli_m2 = 0;
  std::int64_t mean_site_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_resource_outbound_milli_units_day = 0;
  std::int64_t total_resource_inbound_milli_units_day = 0;
  std::int64_t total_resource_losses_milli_units_day = 0;
  std::int64_t total_stored_tickets_milli_units = 0;
  std::int64_t total_ticket_capacity_milli_units = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t guide_station_count = 0;
  std::size_t ticket_bank_count = 0;
  std::int64_t mean_ticket_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::size_t withheld_facility_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t facility_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary183 summary183(const State183& state) {
  Summary183 summary;
  summary.facility_count = state.facilities.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t ticket_stage_sum = 0;
  std::set<std::string> seen;
  for (const Facility183& facility : state.facilities) {
    if (!seen.insert(facility.id).second) continue;
    ++summary.distinct_facility_count;
    summary.node_count += distinct_nodes183(facility).size();
    summary.link_count +=
        distinct_links183(facility).size();
    summary.total_daily_visitor_demand_milli_units +=
        facility.daily_visitor_demand_milli_units;
    summary.total_site_area_milli_m2 +=
        facility.site_area_milli_m2;
    summary.total_length_milli_km += total_length183(facility);
    summary.total_resource_outbound_milli_units_day +=
        facility.resource_outbound_milli_units_day;
    summary.total_resource_inbound_milli_units_day +=
        facility.resource_inbound_milli_units_day;
    summary.total_resource_losses_milli_units_day +=
        facility.resource_losses_milli_units_day;
    for (const Node183* node : distinct_nodes183(facility)) {
      summary.total_stored_tickets_milli_units +=
          node->stored_tickets_milli_units;
      summary.total_ticket_capacity_milli_units +=
          node->ticket_capacity_milli_units;
    }
    temperature_sum += facility.temperature_milli_c;
    connectivity_sum += connectivity_permille183(facility);
    summary.guide_station_count +=
        node_kind_count183(facility, NodeKind183::GuideStation);
    summary.ticket_bank_count +=
        node_kind_count183(facility, NodeKind183::TicketBank);
    summary.total_scheduling_need_milli_units_day +=
        total_scheduling_need183(facility);
    for (const Node183* node : distinct_nodes183(facility))
      if (node->kind == NodeKind183::TicketBank)
        ticket_stage_sum += node->ticket_stage_milli;
    if (evaluate_facility183(state, facility.id).withheld)
      ++summary.withheld_facility_count;
  }
  if (summary.distinct_facility_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_facility_count);
    summary.mean_daily_visitor_demand_milli_units =
        summary.total_daily_visitor_demand_milli_units / distinct;
    summary.mean_site_area_milli_m2 =
        summary.total_site_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.ticket_bank_count > 0)
    summary.mean_ticket_stage_milli =
        ticket_stage_sum /
        static_cast<std::int64_t>(summary.ticket_bank_count);
  const std::vector<Diagnostic183> diagnostics =
      diagnostics183(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic183& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind183::CapacityExceeded)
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
// on its tour_route link (ParameterOutOfRange);
// windowless_theme_park authors a availability
// share under the theme_park window
// (FacilityKindConflict); imbalanced_museum
// authors resource inbound above resource outbound
// plus resource losses (ResourceImbalance);
// dangling_museum authors a exchange_route link
// into a node that does not
// exist (DanglingNode); disconnected_museum
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_scenic_area row stands last
// (DuplicateFacilityId). north_scenic_area,
// coastal_museum, harbor_theme_park,
// river_heritage_site and cultural_district_site are clean.
// Known total daily visitor demand 380000000
// milli units, mean daily visitor demand 38000000,
// total site area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct facilities; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the availability share
// into the theme_park window, rebalances
// resource outbound to resource inbound minus resource losses
// losses, repoints the dangling exchange_route at
// the shuttle_stop node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten facilities, 60 nodes, 51 links,
// total length 219001 milli km, total
// resource outbound 390000000 milli units per day,
// mean connectivity 856 permille.
inline State183 make_demo_state183() {
  State183 state;
  state.capacity = 64;
  state.max_nodes_per_facility = 128;
  state.max_links_per_facility = 256;
  state.max_total_length_per_facility = 100000000;

  // Standard six-node / five-link facility:
  // shuttle_stop, parking_lot, exhibition_hall,
  // guide_station, ticket_bank (standard ticket_class,
  // stored ticket stage),
  // ticket_bank and viewpoint nodes; tour_route,
  // guided_route, shuttle_route (tour_route outside
  // shuttle_route facility kinds), connector and
  // exchange_route links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, FacilityKind183 kind,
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
    Facility183 facility = make_facility183(
        id, id, kind, catchment_span, area, operational_power, demand,
        capacity, inbound, resource_outbound, resource_losses, availability_window,
        temperature);
    const bool shuttle_route_ok =
        kind == FacilityKind183::Museum ||
        kind == FacilityKind183::ThemePark ||
        kind == FacilityKind183::HeritageSite ||
        kind == FacilityKind183::Resort;
    const bool cultural_district = kind == FacilityKind183::CulturalDistrict;
    const std::int64_t share = cultural_district ? 10000 : 20000;
    const std::int64_t scheduling_loss = 1000000 * share / 1000000;
    const ChannelClass183 main_channel_class =
        cultural_district ? ChannelClass183::OutreachUnit
             : (kind == FacilityKind183::ScenicArea
                    ? ChannelClass183::SupplyVan
                    : ChannelClass183::TourBus);
    const ChannelClass183 connector_channel_class =
        cultural_district ? ChannelClass183::OutreachUnit : ChannelClass183::SupplyVan;
    facility.nodes.push_back(make_node183(
        "shuttle_stop_node", "ShuttleStop", NodeKind183::ShuttleStop,
        -12000000, 0, catchment_span, 5000000, 4000000));
    facility.nodes.push_back(make_node183(
        "parking_lot_node", "ParkingLot", NodeKind183::ParkingLot,
        -4000000, 0, catchment_span, 6000000, 0));
    facility.nodes.push_back(make_node183(
        "exhibition_hall_node", "ExhibitionHall",
        NodeKind183::ExhibitionHall, 0, 0, catchment_span, 4000000, 0));
    facility.nodes.push_back(make_node183(
        "guide_station", "GuideStation", NodeKind183::GuideStation, 6000000, 0,
        catchment_span, 3000000, -2500000));
    facility.nodes.push_back(make_node183(
        "ticket_bank_node", "TicketBank", NodeKind183::TicketBank,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    facility.nodes.push_back(make_node183(
        "viewpoint_node", "Viewpoint", NodeKind183::Viewpoint, 10000000,
        0, catchment_span, 1000000, 0));
    facility.links.push_back(make_link183(
        "inbound_raw", "Inbound tour route", LinkKind183::TourRoute,
        main_channel_class, "shuttle_stop_node", "parking_lot_node", 12000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link183(
        "guided_route", "Access link",
        LinkKind183::GuidedRoute,
        cultural_district ? ChannelClass183::OutreachUnit : ChannelClass183::ShuttleVan,
        "parking_lot_node", "exhibition_hall_node", 2000, 2000, 70000, catchment_span,
        share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link183(
        "guide_station_feed", "GuideStation feed",
        shuttle_route_ok ? LinkKind183::ShuttleRoute : LinkKind183::TourRoute,
        main_channel_class, "exhibition_hall_node", "guide_station", 5000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link183(
        "ticket_bank_tie", "TicketBank connector", LinkKind183::Connector,
        connector_channel_class, "parking_lot_node", "ticket_bank_node", 3000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link183(
        "viewpoint_exchange_route", "Viewpoint exchange_route link", LinkKind183::ExchangeRoute,
        cultural_district ? ChannelClass183::OutreachUnit
             : (kind == FacilityKind183::ScenicArea
                    ? ChannelClass183::MobileGuide
                    : ChannelClass183::TourBus),
        "guide_station", "viewpoint_node", 1000, 2000, 70000, catchment_span,
        share, 1000000, 2000000, scheduling_loss));
    return facility;
  };

  Facility183 north = standard(
      "north_scenic_area", FacilityKind183::ScenicArea, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Facility183 city = standard(
      "coastal_museum", FacilityKind183::Museum, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Facility183 harbor = standard(
      "harbor_theme_park", FacilityKind183::ThemePark, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Facility183 river = standard(
      "river_heritage_site", FacilityKind183::HeritageSite, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Facility183 cultural_district_site = standard(
      "cultural_district_site", FacilityKind183::CulturalDistrict, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Facility183 broken = standard(
      "broken_main", FacilityKind183::Museum, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Facility183 windowless = standard(
      "windowless_theme_park", FacilityKind183::ThemePark, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Facility183 imbalanced = standard(
      "imbalanced_museum", FacilityKind183::Museum,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Facility183 dangling = standard(
      "dangling_museum", FacilityKind183::Museum,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link183(
      "ghost_exchange_route", "Ghost exchange_route link", LinkKind183::ExchangeRoute,
      ChannelClass183::TourBus, "parking_lot_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Facility183 split = standard(
      "disconnected_museum", FacilityKind183::Museum,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: shuttle_stop/parking_lot/exhibition_hall and
  // guide_station/ticket_bank/viewpoint (the
  // dangling facility carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "guide_station";
  split.links[2].to_node = "ticket_bank_node";
  split.links[3].from_node = "ticket_bank_node";
  split.links[3].to_node = "viewpoint_node";

  state.facilities.push_back(north);
  state.facilities.push_back(city);
  state.facilities.push_back(harbor);
  state.facilities.push_back(river);
  state.facilities.push_back(cultural_district_site);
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
inline bool safe_byte183(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text183(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte183(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text183(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte183(static_cast<unsigned char>(c)))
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
    if (safe_byte183(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines183(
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
inline std::vector<std::string> split_fields183(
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
inline bool field_value183(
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
inline bool parse_u64_183(const std::string& text,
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
inline bool parse_i64_183(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_183(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag183(const std::string& text, bool* out) {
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
inline std::string malformed183(const std::string& where) {
  return err183("Malformed", where);
}
inline bool facility_kind_from183(const std::string& name,
                             FacilityKind183* out) {
  const FacilityKind183 all[] = {
      FacilityKind183::ScenicArea,   FacilityKind183::Museum,
      FacilityKind183::ThemePark, FacilityKind183::HeritageSite,
      FacilityKind183::NatureReserve,     FacilityKind183::CulturalDistrict,
      FacilityKind183::Resort,    FacilityKind183::VisitorCenter};
  for (FacilityKind183 value : all)
    if (name == facility_kind_name183(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from183(const std::string& name,
                              NodeKind183* out) {
  const NodeKind183 all[] = {
      NodeKind183::TicketGate,    NodeKind183::Viewpoint,
      NodeKind183::ExhibitionHall,      NodeKind183::Trailhead,
      NodeKind183::ParkingLot, NodeKind183::ShuttleStop,
      NodeKind183::GuideStation,      NodeKind183::TicketBank};
  for (NodeKind183 value : all)
    if (name == node_kind_name183(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from183(const std::string& name,
                                 LinkKind183* out) {
  const LinkKind183 all[] = {
      LinkKind183::TourRoute, LinkKind183::ShuttleRoute,
      LinkKind183::Connector, LinkKind183::GuidedRoute,
      LinkKind183::SupplyRoute,   LinkKind183::ExchangeRoute};
  for (LinkKind183 value : all)
    if (name == link_kind_name183(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool channel_class_from183(const std::string& name,
                            ChannelClass183* out) {
  const ChannelClass183 all[] = {
      ChannelClass183::TourBus, ChannelClass183::ShuttleVan,
      ChannelClass183::SupplyVan,  ChannelClass183::MobileGuide,
      ChannelClass183::OutreachUnit,    ChannelClass183::OnlineChannel};
  for (ChannelClass183 value : all)
    if (name == channel_class_name183(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool ticket_class_from183(const std::string& name,
                         TicketClass183* out) {
  const TicketClass183 all[] = {
      TicketClass183::Empty,   TicketClass183::Standard,
      TicketClass183::Priority,     TicketClass183::GroupTicket,
      TicketClass183::MemberPass,  TicketClass183::SeasonPass,
      TicketClass183::StudentTicket, TicketClass183::ReserveQuota};
  for (TicketClass183 value : all)
    if (name == ticket_class_name183(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link183(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed183(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_183(link.substr(prefix.size()), &parsed)) {
    *error = malformed183(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed183(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize183(const State183& state) {
  std::string out = "weftforge-tourism183 1\n";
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
  for (const Facility183& facility : state.facilities) {
    out += "facility id=" + facility.id;
    out += " name=" + detail::encode_text183(facility.name);
    out += " facility_kind=";
    out += facility_kind_name183(facility.kind);
    out += " catchment_span_milli_km=" +
           std::to_string(facility.catchment_span_milli_km);
    out += " site_area_milli_m2=" +
           std::to_string(facility.site_area_milli_m2);
    out += " operational_power_milli_kw=" +
           std::to_string(facility.operational_power_milli_kw);
    out += " daily_visitor_demand_milli_units=" +
           std::to_string(facility.daily_visitor_demand_milli_units);
    out += " daily_reception_capacity_milli_units=" +
           std::to_string(
               facility.daily_reception_capacity_milli_units);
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
    for (const Node183& node : facility.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text183(node.name);
      out += " kind=";
      out += node_kind_name183(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " readiness_share_milli_permille=" +
             std::to_string(node.readiness_share_milli_permille);
      out += " scheduling_capacity_milli_units_day=" +
             std::to_string(node.scheduling_capacity_milli_units_day);
      out += " net_resource_flow_milli_units_day=" +
             std::to_string(node.net_resource_flow_milli_units_day);
      out += " stored_tickets_milli_units=" +
             std::to_string(node.stored_tickets_milli_units);
      out += " ticket_capacity_milli_units=" +
             std::to_string(node.ticket_capacity_milli_units);
      out += " ticket_class=";
      out += ticket_class_name183(node.ticket_class);
      out += " ticket_stage_milli=" +
             std::to_string(node.ticket_stage_milli);
      out += " scheduling_need_milli_units_day=" +
             std::to_string(node.scheduling_need_milli_units_day);
      out += " staff_need_milli_hours_day=" +
             std::to_string(
                 node.staff_need_milli_hours_day);
      out += " temp_min_milli_c=" +
             std::to_string(node.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(node.temp_max_milli_c);
      out += "\n";
    }
    for (const Link183& link : facility.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text183(link.name);
      out += " kind=";
      out += link_kind_name183(link.kind);
      out += " channel_class=";
      out += channel_class_name183(link.channel_class);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " leg_count_milli=" +
             std::to_string(link.leg_count_milli);
      out += " passenger_capacity_milli_persons=" +
             std::to_string(link.passenger_capacity_milli_persons);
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
inline std::string deserialize183(const std::string& text,
                                  State183* target) {
  if (target == nullptr)
    return detail::err183("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines183(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-tourism183 1")
    return detail::malformed183("header");
  State183 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields183(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value183(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value183(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value183(fields, 3,
                                "max_nodes_per_facility",
                                &max_nodes) ||
        !detail::field_value183(fields, 4,
                                "max_links_per_facility",
                                &max_links) ||
        !detail::field_value183(
            fields, 5, "max_total_length_per_facility",
            &max_length))
      return detail::malformed183("settings");
    bool authored_only = false;
    if (!detail::parse_flag183(authored, &authored_only))
      return detail::malformed183("settings_authored_only");
    if (!authored_only)
      return detail::err183("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_183(capacity, &parsed) ||
        parsed > kMaxFacilitys183)
      return detail::malformed183("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_183(max_nodes, &parsed) ||
        parsed > kMaxNodesPerFacility183)
      return detail::malformed183("settings_max_nodes");
    candidate.max_nodes_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_183(max_links, &parsed) ||
        parsed > kMaxLinksPerFacility183)
      return detail::malformed183("settings_max_links");
    candidate.max_links_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_183(
            max_length, &candidate.max_total_length_per_facility))
      return detail::malformed183("settings_max_length");
  }
  std::size_t facility_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link183(next(), "facilities",
                                     kMaxFacilitys183,
                                     &facility_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < facility_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields183(next());
    if (fields.size() != 16 || fields[0] != "facility")
      return detail::malformed183("facility_shape");
    Facility183 facility;
    std::string value;
    if (!detail::field_value183(fields, 1, "id", &facility.id))
      return detail::malformed183("facility_id_field");
    if (!detail::field_value183(fields, 2, "name", &value) ||
        !detail::decode_text183(value, &facility.name))
      return detail::malformed183("facility_name_escape");
    if (!detail::field_value183(fields, 3, "facility_kind",
                                &value) ||
        !detail::facility_kind_from183(value, &facility.kind))
      return detail::malformed183("facility_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value183(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_183(value, out);
    };
    if (!number(4, "catchment_span_milli_km",
                &facility.catchment_span_milli_km))
      return detail::malformed183("facility_catchment_span");
    if (!number(5, "site_area_milli_m2",
                &facility.site_area_milli_m2))
      return detail::malformed183("facility_site_area");
    if (!number(6, "operational_power_milli_kw",
                &facility.operational_power_milli_kw))
      return detail::malformed183("facility_annual_operational_power");
    if (!number(7, "daily_visitor_demand_milli_units",
                &facility.daily_visitor_demand_milli_units))
      return detail::malformed183("facility_daily_visitor_demand");
    if (!number(8, "daily_reception_capacity_milli_units",
                &facility.daily_reception_capacity_milli_units))
      return detail::malformed183("facility_daily_reception_capacity");
    if (!number(9, "resource_inbound_milli_units_day",
                &facility.resource_inbound_milli_units_day))
      return detail::malformed183("facility_resource_inbound");
    if (!number(10, "resource_outbound_milli_units_day",
                &facility.resource_outbound_milli_units_day))
      return detail::malformed183("facility_resource_outbound");
    if (!number(11, "resource_losses_milli_units_day",
                &facility.resource_losses_milli_units_day))
      return detail::malformed183("facility_resource_losses");
    if (!number(12, "availability_share_milli_permille",
                &facility.availability_share_milli_permille))
      return detail::malformed183("facility_availability_share");
    if (!number(13, "temperature_milli_c",
                &facility.temperature_milli_c))
      return detail::malformed183("facility_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value183(fields, 14, "nodes", &value) ||
        !detail::parse_u64_183(value, &node_count) ||
        node_count > kMaxNodesPerFacility183)
      return detail::malformed183("facility_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value183(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_183(value, &link_count) ||
        link_count > kMaxLinksPerFacility183)
      return detail::malformed183("facility_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields183(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed183("node_shape");
      Node183 node;
      if (!detail::field_value183(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed183("node_id_field");
      if (!detail::field_value183(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text183(value, &node.name))
        return detail::malformed183("node_name_escape");
      if (!detail::field_value183(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from183(value, &node.kind))
        return detail::malformed183("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value183(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_183(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed183("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed183("node_y");
      if (!node_number(6, "readiness_share_milli_permille",
                       &node.readiness_share_milli_permille))
        return detail::malformed183("node_readiness_share");
      if (!node_number(7, "scheduling_capacity_milli_units_day",
                       &node.scheduling_capacity_milli_units_day))
        return detail::malformed183("node_scheduling_capacity");
      if (!node_number(8, "net_resource_flow_milli_units_day",
                       &node.net_resource_flow_milli_units_day))
        return detail::malformed183("node_net_flow");
      if (!node_number(9, "stored_tickets_milli_units",
                       &node.stored_tickets_milli_units))
        return detail::malformed183("node_stored_tickets");
      if (!node_number(10, "ticket_capacity_milli_units",
                       &node.ticket_capacity_milli_units))
        return detail::malformed183("node_ticket_capacity");
      if (!detail::field_value183(node_fields, 11, "ticket_class",
                                  &value) ||
          !detail::ticket_class_from183(value, &node.ticket_class))
        return detail::malformed183("node_ticket_class");
      if (!node_number(12, "ticket_stage_milli",
                       &node.ticket_stage_milli))
        return detail::malformed183("node_ticket_stage");
      if (!node_number(13, "scheduling_need_milli_units_day",
                       &node.scheduling_need_milli_units_day))
        return detail::malformed183("node_scheduling_need");
      if (!node_number(14, "staff_need_milli_hours_day",
                       &node.staff_need_milli_hours_day))
        return detail::malformed183("node_staff_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed183("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed183("node_temp_max");
      facility.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields183(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed183("link_shape");
      Link183 link;
      if (!detail::field_value183(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed183("link_id_field");
      if (!detail::field_value183(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text183(value, &link.name))
        return detail::malformed183("link_name_escape");
      if (!detail::field_value183(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from183(value, &link.kind))
        return detail::malformed183("link_kind");
      if (!detail::field_value183(link_fields, 4, "channel_class",
                                  &value) ||
          !detail::channel_class_from183(value, &link.channel_class))
        return detail::malformed183("link_channel_class");
      if (!detail::field_value183(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed183("link_from_node_field");
      if (!detail::field_value183(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed183("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value183(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_183(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed183("link_length");
      if (!link_number(8, "leg_count_milli",
                          &link.leg_count_milli))
        return detail::malformed183("link_leg_count");
      if (!link_number(9, "passenger_capacity_milli_persons",
                          &link.passenger_capacity_milli_persons))
        return detail::malformed183("link_section");
      if (!link_number(10, "service_radius_milli_km",
                          &link.service_radius_milli_km))
        return detail::malformed183("link_pressure_rating");
      if (!link_number(11, "scheduling_loss_share_milli_permille",
                          &link.scheduling_loss_share_milli_permille))
        return detail::malformed183("link_scheduling_loss_share");
      if (!link_number(12, "scheduling_flow_milli_units_day",
                          &link.scheduling_flow_milli_units_day))
        return detail::malformed183("link_flow");
      if (!link_number(13, "scheduling_capacity_milli_units_day",
                          &link.scheduling_capacity_milli_units_day))
        return detail::malformed183("link_scheduling_capacity");
      if (!link_number(14, "scheduling_loss_milli_units_day",
                          &link.scheduling_loss_milli_units_day))
        return detail::malformed183("link_scheduling_loss");
      facility.links.push_back(link);
    }
    candidate.facilities.push_back(facility);
  }
  if (next() != "end") return detail::malformed183("missing_end");
  if (at != links.size()) return detail::malformed183("trailing");
  const std::string error = validate_state183(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity183(
    const Diagnostic183& diagnostic) {
  return std::string(diagnostic_kind_name183(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit183(State183* state,
                             State183 candidate) {
  const std::string error = validate_state183(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic183& diagnostic : diagnostics183(*state))
    ++before[diagnostic_identity183(diagnostic)];
  for (const Diagnostic183& diagnostic :
       diagnostics183(candidate)) {
    const std::string identity =
        diagnostic_identity183(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err183("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Facility183* mutable_facility183(State183* state,
                                      const std::string& id) {
  for (Facility183& facility : state->facilities)
    if (facility.id == id) return &facility;
  return nullptr;
}
inline Node183* mutable_node183(Facility183* facility,
                                const std::string& node_id) {
  for (Node183& node : facility->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link183* mutable_link183(
    Facility183* facility, const std::string& link_id) {
  for (Link183& link : facility->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string facility_unknown183(const std::string& id) {
  return err183("FacilityUnknown", "facility=" + id);
}
inline std::string node_unknown183(const std::string& id,
                                   const std::string& node_id) {
  return err183("NodeUnknown",
                "facility=" + id + ":node=" + node_id);
}
inline std::string link_unknown183(
    const std::string& id, const std::string& link_id) {
  return err183("LinkUnknown",
                "facility=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_facility183(State183* state,
                                  const Facility183& facility) {
  if (state == nullptr)
    return detail::err183("NullTarget", "add_facility");
  State183 candidate = *state;
  candidate.facilities.push_back(facility);
  return detail::commit183(state, std::move(candidate));
}

inline std::string remove_facility183(State183* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err183("NullTarget", "remove_facility");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown183(id);
  State183 candidate = *state;
  candidate.facilities.erase(
      std::remove_if(candidate.facilities.begin(),
                     candidate.facilities.end(),
                     [&id](const Facility183& facility) {
                       return facility.id == id;
                     }),
      candidate.facilities.end());
  return detail::commit183(state, std::move(candidate));
}

inline std::string rename_facility_id183(
    State183* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err183("NullTarget", "rename_facility_id");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown183(id);
  State183 candidate = *state;
  detail::mutable_facility183(&candidate, id)->id = new_id;
  return detail::commit183(state, std::move(candidate));
}

inline std::string set_facility_name183(State183* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err183("NullTarget", "set_facility_name");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown183(id);
  State183 candidate = *state;
  detail::mutable_facility183(&candidate, id)->name = name;
  return detail::commit183(state, std::move(candidate));
}

// Facility kind and every facility parameter atomically,
// so no intermediate FacilityKindConflict or
// ResourceImbalance is created.
inline std::string set_facility_params183(
    State183* state, const std::string& id, FacilityKind183 kind,
    std::int64_t catchment_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t operational_power_milli_kw,
    std::int64_t daily_visitor_demand_milli_units,
    std::int64_t daily_reception_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err183("NullTarget", "set_facility_params");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown183(id);
  State183 candidate = *state;
  Facility183* facility = detail::mutable_facility183(&candidate, id);
  facility->kind = kind;
  facility->catchment_span_milli_km = catchment_span_milli_km;
  facility->site_area_milli_m2 = site_area_milli_m2;
  facility->operational_power_milli_kw = operational_power_milli_kw;
  facility->daily_visitor_demand_milli_units =
      daily_visitor_demand_milli_units;
  facility->daily_reception_capacity_milli_units =
      daily_reception_capacity_milli_units;
  facility->resource_inbound_milli_units_day = resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day = resource_outbound_milli_units_day;
  facility->resource_losses_milli_units_day =
      resource_losses_milli_units_day;
  facility->availability_share_milli_permille =
      availability_share_milli_permille;
  facility->temperature_milli_c = temperature_milli_c;
  return detail::commit183(state, std::move(candidate));
}

inline std::string add_node183(State183* state,
                               const std::string& facility_id,
                               const Node183& node) {
  if (state == nullptr)
    return detail::err183("NullTarget", "add_node");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown183(facility_id);
  State183 candidate = *state;
  detail::mutable_facility183(&candidate, facility_id)
      ->nodes.push_back(node);
  return detail::commit183(state, std::move(candidate));
}

inline std::string remove_node183(State183* state,
                                  const std::string& facility_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err183("NullTarget", "remove_node");
  const Facility183* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown183(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown183(facility_id, node_id);
  State183 candidate = *state;
  Facility183* target =
      detail::mutable_facility183(&candidate, facility_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node183& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit183(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same facility, in the
// same candidate.
inline std::string rename_node_id183(
    State183* state, const std::string& facility_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err183("NullTarget", "rename_node_id");
  const Facility183* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown183(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown183(facility_id, node_id);
  State183 candidate = *state;
  Facility183* target =
      detail::mutable_facility183(&candidate, facility_id);
  detail::mutable_node183(target, node_id)->id = new_id;
  for (Link183& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit183(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node183(State183* state,
                               const std::string& facility_id,
                               const Node183& node) {
  if (state == nullptr)
    return detail::err183("NullTarget", "set_node");
  const Facility183* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown183(facility_id);
  if (facility->find_node(node.id) == nullptr)
    return detail::node_unknown183(facility_id, node.id);
  State183 candidate = *state;
  *detail::mutable_node183(
      detail::mutable_facility183(&candidate, facility_id),
      node.id) = node;
  return detail::commit183(state, std::move(candidate));
}

inline std::string add_link183(State183* state,
                                  const std::string& facility_id,
                                  const Link183& link) {
  if (state == nullptr)
    return detail::err183("NullTarget", "add_link");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown183(facility_id);
  State183 candidate = *state;
  detail::mutable_facility183(&candidate, facility_id)
      ->links.push_back(link);
  return detail::commit183(state, std::move(candidate));
}

inline std::string remove_link183(
    State183* state, const std::string& facility_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err183("NullTarget", "remove_link");
  const Facility183* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown183(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown183(facility_id, link_id);
  State183 candidate = *state;
  Facility183* target =
      detail::mutable_facility183(&candidate, facility_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link183& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit183(state, std::move(candidate));
}

inline std::string rename_link_id183(
    State183* state, const std::string& facility_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err183("NullTarget", "rename_link_id");
  const Facility183* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown183(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown183(facility_id, link_id);
  State183 candidate = *state;
  detail::mutable_link183(
      detail::mutable_facility183(&candidate, facility_id),
      link_id)
      ->id = new_id;
  return detail::commit183(state, std::move(candidate));
}

// Kind, channel_class, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or SchedulingLossConflict is
// created.
inline std::string set_link183(State183* state,
                                  const std::string& facility_id,
                                  const Link183& link) {
  if (state == nullptr)
    return detail::err183("NullTarget", "set_link");
  const Facility183* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown183(facility_id);
  if (facility->find_link(link.id) == nullptr)
    return detail::link_unknown183(facility_id, link.id);
  State183 candidate = *state;
  *detail::mutable_link183(
      detail::mutable_facility183(&candidate, facility_id),
      link.id) = link;
  return detail::commit183(state, std::move(candidate));
}

inline std::string swap_link183(State183* state,
                                   const std::string& facility_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err183("NullTarget", "swap_link");
  const Facility183* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown183(facility_id);
  if (facility->find_link(first_id) == nullptr)
    return detail::link_unknown183(facility_id, first_id);
  if (facility->find_link(second_id) == nullptr)
    return detail::link_unknown183(facility_id, second_id);
  State183 candidate = *state;
  Facility183* target =
      detail::mutable_facility183(&candidate, facility_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit183(state, std::move(candidate));
}

inline std::string set_capacity183(State183* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err183("NullTarget", "set_capacity");
  State183 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit183(state, std::move(candidate));
}

inline std::string set_limits183(
    State183* state, std::size_t max_nodes_per_facility,
    std::size_t max_links_per_facility,
    std::int64_t max_total_length_per_facility) {
  if (state == nullptr)
    return detail::err183("NullTarget", "set_limits");
  State183 candidate = *state;
  candidate.max_nodes_per_facility = max_nodes_per_facility;
  candidate.max_links_per_facility = max_links_per_facility;
  candidate.max_total_length_per_facility =
      max_total_length_per_facility;
  return detail::commit183(state, std::move(candidate));
}

inline std::string load_demo183(State183* state) {
  if (state == nullptr)
    return detail::err183("NullTarget", "load_demo");
  State183 candidate = make_demo_state183();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear183(State183* state) {
  if (state == nullptr)
    return detail::err183("NullTarget", "clear");
  State183 candidate = *state;
  candidate.facilities.clear();
  return detail::commit183(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a facility_kind clamp unbalancing ticket_gate, a
// link clamp breaking loss time, a connector
// landing on a viewpoint) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* facility_field183(
    Facility183* facility, const std::string& field) {
  if (field == "catchment_span_milli_km")
    return &facility->catchment_span_milli_km;
  if (field == "site_area_milli_m2")
    return &facility->site_area_milli_m2;
  if (field == "operational_power_milli_kw")
    return &facility->operational_power_milli_kw;
  if (field == "daily_visitor_demand_milli_units")
    return &facility->daily_visitor_demand_milli_units;
  if (field == "daily_reception_capacity_milli_units")
    return &facility->daily_reception_capacity_milli_units;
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
inline std::int64_t* node_field183(Node183* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "readiness_share_milli_permille")
    return &node->readiness_share_milli_permille;
  if (field == "scheduling_capacity_milli_units_day")
    return &node->scheduling_capacity_milli_units_day;
  if (field == "net_resource_flow_milli_units_day")
    return &node->net_resource_flow_milli_units_day;
  if (field == "stored_tickets_milli_units")
    return &node->stored_tickets_milli_units;
  if (field == "ticket_capacity_milli_units")
    return &node->ticket_capacity_milli_units;
  if (field == "ticket_stage_milli")
    return &node->ticket_stage_milli;
  if (field == "scheduling_need_milli_units_day")
    return &node->scheduling_need_milli_units_day;
  if (field == "staff_need_milli_hours_day")
    return &node->staff_need_milli_hours_day;
  if (field == "temp_min_milli_c")
    return &node->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &node->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* link_field183(
    Link183* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "leg_count_milli")
    return &link->leg_count_milli;
  if (field == "passenger_capacity_milli_persons") return &link->passenger_capacity_milli_persons;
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
// Rebalance authored ticket_class exactly: resource outbound
// use takes resource inbound minus resource losses;
// resource losses above resource inbound are trimmed to
// resource inbound with zero resource outbound.
inline void rebalance_ticket_class183(Facility183* facility) {
  facility->resource_inbound_milli_units_day = clamp183(
      facility->resource_inbound_milli_units_day, 0,
      kMaxTicketClassMilliUnitsDay183);
  facility->resource_losses_milli_units_day = clamp183(
      facility->resource_losses_milli_units_day, 0,
      kMaxTicketClassMilliUnitsDay183);
  if (facility->resource_losses_milli_units_day >
      facility->resource_inbound_milli_units_day)
    facility->resource_losses_milli_units_day =
        facility->resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day =
      facility->resource_inbound_milli_units_day -
      facility->resource_losses_milli_units_day;
}
// Clamp the facility_kind-window fields into the
// window, rebalance ticket_class, raise daily capacity
// to the authored daily demand and raise link
// service radiuss to a raised facility
// length,
// so a facility heal creates no FacilityKindConflict,
// ResourceImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_facility183(Facility183* facility) {
  const FacilityKindRange183 range =
      facility_kind_range183(facility->kind);
  facility->site_area_milli_m2 = clamp183(
      facility->site_area_milli_m2, range.area_lo,
      range.area_hi);
  facility->operational_power_milli_kw = clamp183(
      facility->operational_power_milli_kw, range.operational_power_lo,
      range.operational_power_hi);
  facility->availability_share_milli_permille = clamp183(
      facility->availability_share_milli_permille, range.availability_window_lo,
      range.availability_window_hi);
  facility->catchment_span_milli_km = clamp183(
      facility->catchment_span_milli_km, range.length_lo,
      range.length_hi);
  facility->temperature_milli_c = clamp183(
      facility->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_ticket_class183(facility);
  if (facility->daily_visitor_demand_milli_units >
      facility->daily_reception_capacity_milli_units) {
    facility->daily_reception_capacity_milli_units =
        std::min<std::int64_t>(
            kMaxDailyVisitorMilliUnits183,
            facility->daily_visitor_demand_milli_units);
    if (facility->daily_visitor_demand_milli_units >
        facility->daily_reception_capacity_milli_units)
      facility->daily_visitor_demand_milli_units =
          facility->daily_reception_capacity_milli_units;
  }
  for (Link183& link : facility->links)
    if (link.service_radius_milli_km >= 0 &&
        link.service_radius_milli_km <
            facility->catchment_span_milli_km)
      link.service_radius_milli_km =
          facility->catchment_span_milli_km;
  // Widen ticket_class temperature windows to the
  // settled ambient temperature so a facility heal
  // creates no TemperatureConflict.
  for (Node183& node : facility->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if (node.kind == NodeKind183::TicketBank &&
        node.ticket_class != TicketClass183::Empty) {
      if (facility->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = facility->temperature_milli_c;
      if (facility->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = facility->temperature_milli_c;
    }
  }
}
// Settle a node net resource flow / ticket_bank / ticket_class
// state: clamp domains, net resource flow sign matches
// the kind, net resource flow within scheduling capacity,
// stored tickets only on a ticket_bank node and
// never above ticket_bank capacity, ticket-class definition
// matches the kind, readiness_share settled out
// of congestion and ticket_saturation, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// CongestionRisk, TicketSaturationRisk or
// TemperatureConflict.
inline void settle_node183(
    Node183* node,
    FacilityKind183 facility_kind =
        FacilityKind183::Museum) {
  node->x_milli_m = clamp183(node->x_milli_m,
                            -kMaxCoordinateMilliM183,
                            kMaxCoordinateMilliM183);
  node->y_milli_m = clamp183(node->y_milli_m,
                            -kMaxCoordinateMilliM183,
                            kMaxCoordinateMilliM183);
  node->readiness_share_milli_permille = clamp183(
      node->readiness_share_milli_permille,
      kMinReadinessShareMilliPermille183,
      kMaxReadinessShareMilliPermille183);
  node->scheduling_capacity_milli_units_day = clamp183(
      node->scheduling_capacity_milli_units_day, 0,
      kMaxNodeLineCapacityMilliUnitsDay183);
  node->net_resource_flow_milli_units_day = clamp183(
      node->net_resource_flow_milli_units_day, -kMaxNetResourceFlowMilliUnitsDay183,
      kMaxNetResourceFlowMilliUnitsDay183);
  node->stored_tickets_milli_units = clamp183(
      node->stored_tickets_milli_units, 0,
      kMaxStoredTicketsMilliUnits183);
  node->ticket_capacity_milli_units = clamp183(
      node->ticket_capacity_milli_units, 0,
      kMaxStoredTicketsMilliUnits183);
  if (node->kind == NodeKind183::ShuttleStop &&
      node->net_resource_flow_milli_units_day < 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind == NodeKind183::GuideStation &&
      node->net_resource_flow_milli_units_day > 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind != NodeKind183::ShuttleStop &&
      node->kind != NodeKind183::GuideStation &&
      node->kind != NodeKind183::TicketBank)
    node->net_resource_flow_milli_units_day = 0;
  node->net_resource_flow_milli_units_day = clamp183(
      node->net_resource_flow_milli_units_day, -node->scheduling_capacity_milli_units_day,
      node->scheduling_capacity_milli_units_day);
  if (node->kind != NodeKind183::TicketBank) {
    node->stored_tickets_milli_units = 0;
    node->ticket_capacity_milli_units = 0;
  } else {
    if (node->ticket_capacity_milli_units <
        node->stored_tickets_milli_units)
      node->ticket_capacity_milli_units =
          node->stored_tickets_milli_units;
    if (node->net_resource_flow_milli_units_day != 0 &&
        node->ticket_capacity_milli_units == 0)
      node->ticket_capacity_milli_units =
          node->net_resource_flow_milli_units_day > 0
              ? node->net_resource_flow_milli_units_day
              : -node->net_resource_flow_milli_units_day;
  }
  node->ticket_stage_milli = clamp183(
      node->ticket_stage_milli, 0, kMaxTicketStageMilli183);
  node->scheduling_need_milli_units_day = clamp183(
      node->scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay183);
  node->staff_need_milli_hours_day = clamp183(
      node->staff_need_milli_hours_day, 0,
      kMaxStaffNeedMilliHoursDay183);
  node->temp_min_milli_c = clamp183(
      node->temp_min_milli_c, kMinTemperatureMilliC183,
      kMaxTemperatureMilliC183);
  node->temp_max_milli_c = clamp183(
      node->temp_max_milli_c, kMinTemperatureMilliC183,
      kMaxTemperatureMilliC183);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind183::TicketBank) {
    if (node->ticket_class == TicketClass183::Empty)
      node->ticket_class = TicketClass183::Standard;
    if (node->ticket_stage_milli < 1000)
      node->ticket_stage_milli = 3000;
    if (node->scheduling_need_milli_units_day <= 0)
      node->scheduling_need_milli_units_day = 5000;
    if (node->staff_need_milli_hours_day <= 0)
      node->staff_need_milli_hours_day = 8000;
    const std::int64_t congestion_floor =
        node->scheduling_need_milli_units_day *
        kCongestionPerSchedulingNeed183;
    if (node->readiness_share_milli_permille < congestion_floor)
      node->readiness_share_milli_permille = congestion_floor;
    if (node->ticket_class != TicketClass183::Priority &&
        facility_kind != FacilityKind183::CulturalDistrict &&
        node->ticket_capacity_milli_units > 0 &&
        node->stored_tickets_milli_units * 1000 >
            kTicketSaturationStoragePermille183 *
                node->ticket_capacity_milli_units)
      node->stored_tickets_milli_units =
          kTicketSaturationStoragePermille183 *
              node->ticket_capacity_milli_units / 1000;
  } else {
    node->ticket_class = TicketClass183::Empty;
    node->ticket_stage_milli = 0;
    node->scheduling_need_milli_units_day = 0;
    node->staff_need_milli_hours_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// viewpoint), excluding the given id; "" when none.
inline std::string anchor_node183(const Facility183& facility,
                                  const std::string& exclude) {
  for (const Node183* node : distinct_nodes183(facility))
    if (node->id != exclude &&
        node->kind != NodeKind183::Viewpoint)
      return node->id;
  return "";
}
inline std::string unique_link_id183(
    const Facility183& facility, const std::string& base) {
  if (facility.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id183(
    const Facility183& facility, const std::string& base) {
  if (facility.find_node(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_node(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / channel_class / facility_kind contradictions
// and settle scheduling_loss on ticket_gate times scheduling_loss
// share, so a
// link heal creates no TopologyConflict,
// SchedulingLossConflict or CapacityExceeded.
inline void settle_link183(Facility183* facility, Link183* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node183(*facility, link->from_node);
    if (target.empty()) {
      for (const Node183* node : distinct_nodes183(*facility))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id183(*facility, "heal_meter");
      facility->nodes.push_back(make_node183(
          target, "Heal viewpoint", NodeKind183::Viewpoint, 0, 0,
          facility->catchment_span_milli_km, 1000000, 0));
    } else {
      Node183* node = mutable_node183(facility, target);
      if (node != nullptr && node->kind == NodeKind183::Viewpoint &&
          node_degree183(*facility, target) >= 1) {
        node->kind = NodeKind183::TicketGate;
        settle_node183(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind183::ShuttleRoute &&
      facility->kind != FacilityKind183::Museum &&
      facility->kind != FacilityKind183::ThemePark &&
      facility->kind != FacilityKind183::HeritageSite &&
      facility->kind != FacilityKind183::Resort)
    link->kind = LinkKind183::Connector;
  if (link->channel_class == ChannelClass183::OutreachUnit &&
      facility->kind != FacilityKind183::CulturalDistrict &&
      facility->kind != FacilityKind183::ThemePark &&
      facility->kind != FacilityKind183::HeritageSite)
    link->channel_class = ChannelClass183::TourBus;
  if (facility->kind == FacilityKind183::CulturalDistrict &&
      link->channel_class != ChannelClass183::OutreachUnit)
    link->channel_class = ChannelClass183::OutreachUnit;
  link->length_milli_km =
      clamp183(link->length_milli_km, 1, kMaxLengthMilliKm183);
  link->leg_count_milli = clamp183(
      (link->leg_count_milli + 500) / 1000 * 1000,
      kMinLegCountMilli183, kMaxLegCountMilli183);
  link->passenger_capacity_milli_persons = clamp183(
      link->passenger_capacity_milli_persons,
      kMinPassengerCapacityMilliPersons183,
      kMaxPassengerCapacityMilliPersons183);
  link->service_radius_milli_km = clamp183(
      link->service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm183);
  std::int64_t rating_cap = kMaxServiceRadiusMilliDm183;
  if (facility->kind == FacilityKind183::NatureReserve)
    rating_cap = kMaxNatureReserveServiceRadiusMilliDm183;
  if (facility->kind == FacilityKind183::VisitorCenter)
    rating_cap = kMaxVisitorCenterServiceRadiusMilliDm183;
  if (link->service_radius_milli_km > rating_cap)
    link->service_radius_milli_km = rating_cap;
  if (link->service_radius_milli_km <
          facility->catchment_span_milli_km &&
      facility->catchment_span_milli_km <= rating_cap &&
      facility->catchment_span_milli_km >=
          kMinServiceSpanMilliKm183)
    link->service_radius_milli_km =
        facility->catchment_span_milli_km;
  link->scheduling_loss_share_milli_permille = clamp183(
      link->scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille183);
  if (facility->kind == FacilityKind183::CulturalDistrict &&
      link->scheduling_loss_share_milli_permille >
          kMaxCulturalDistrictSchedulingLossShareMilliPermille183)
    link->scheduling_loss_share_milli_permille =
        kMaxCulturalDistrictSchedulingLossShareMilliPermille183;
  link->scheduling_flow_milli_units_day =
      clamp183(link->scheduling_flow_milli_units_day, 0, kMaxLinkHaulMilliUnitsDay183);
  link->scheduling_capacity_milli_units_day =
      clamp183(link->scheduling_capacity_milli_units_day, 0, kMaxLinkHaulMilliUnitsDay183);
  if (link->scheduling_flow_milli_units_day > link->scheduling_capacity_milli_units_day)
    link->scheduling_capacity_milli_units_day = link->scheduling_flow_milli_units_day;
  const Node183* from = facility->find_node(link->from_node);
  const Node183* to = facility->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind183::GuidedRoute &&
        from->kind != NodeKind183::ExhibitionHall &&
        to->kind != NodeKind183::ExhibitionHall)
      link->kind = LinkKind183::Connector;
    if (link->kind == LinkKind183::SupplyRoute &&
        from->kind != NodeKind183::Trailhead &&
        from->kind != NodeKind183::ParkingLot &&
        to->kind != NodeKind183::Trailhead &&
        to->kind != NodeKind183::ParkingLot)
      link->kind = LinkKind183::Connector;
  }
  link->scheduling_loss_milli_units_day = clamp183(expected_scheduling_loss183(*link), 0,
                                 kMaxSchedulingLossMilliUnitsDay183);
}
// Placeholder connector link between two nodes, authored
// clean for the facility kind (kind, channel_class,
// service radius at catchment span,
// scheduling_loss settled, ticket_gate
// under capacity, signature new in the facility).
inline Link183 placeholder_connector_link183(
    const Facility183& facility, const std::string& from,
    const std::string& to) {
  ChannelClass183 channel_class = ChannelClass183::TourBus;
  std::int64_t circuits = 2000;
  if (facility.kind == FacilityKind183::CulturalDistrict)
    channel_class = ChannelClass183::OutreachUnit;
  if (facility.kind == FacilityKind183::NatureReserve) {
    channel_class = ChannelClass183::MobileGuide;
    circuits = 1000;
  }
  if (facility.kind == FacilityKind183::VisitorCenter) {
    channel_class = ChannelClass183::OnlineChannel;
    circuits = 1000;
  }
  const std::int64_t rating = clamp183(
      facility.catchment_span_milli_km,
      kMinServiceSpanMilliKm183,
      kMaxServiceRadiusMilliDm183);
  const std::int64_t share =
      facility.kind == FacilityKind183::CulturalDistrict ? 10000 : 20000;
  Link183 link = make_link183(
      unique_link_id183(facility, "heal_tie"), "Heal connector",
      LinkKind183::Connector, channel_class, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link183* existing : distinct_links183(facility))
    signatures.insert(link_signature183(*existing));
  while (signatures.find(link_signature183(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-viewpoint node per component where one
// exists), in node-table order.
inline std::vector<std::string> component_anchors183(
    const Facility183& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node183* node : distinct_nodes183(facility))
    node_ids.insert(node->id);
  for (const Link183* link :
       distinct_links183(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> valid;
  for (const Node183* node : distinct_nodes183(facility)) {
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
      const Node183* member_node = facility.find_node(member);
      if (member_node != nullptr &&
          member_node->kind != NodeKind183::Viewpoint) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first183(State183* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err183("NullTarget", "heal_first");
  const std::vector<Diagnostic183> diagnostics =
      diagnostics183(*state);
  if (diagnostics.empty())
    return detail::err183("NoDiagnostic", "heal_first");
  const Diagnostic183 first = diagnostics.front();
  State183 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind183::CapacityExceeded: {
      if (first.entity == "facilities") {
        candidate.capacity = std::min<std::size_t>(
            kMaxFacilitys183, candidate.facilities.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Facility183& facility = candidate.facilities[first.index];
        Link183& link =
            facility.links[first.sub_index];
        const std::int64_t was =
            link.scheduling_capacity_milli_units_day;
        detail::settle_link183(&facility, &link);
        action = "raised placeholder "
                 "scheduling_capacity_milli_units_day to " +
                 std::to_string(
                     link.scheduling_capacity_milli_units_day) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Facility183& facility = candidate.facilities[first.index];
        Node183& node = facility.nodes[first.sub_index];
        const std::int64_t was_net_flow =
            node.net_resource_flow_milli_units_day;
        const std::int64_t was_stored =
            node.stored_tickets_milli_units;
        detail::settle_node183(&node);
        action = "settled placeholder net_resource_flow_milli_units_day " +
                 std::to_string(node.net_resource_flow_milli_units_day) +
                 " and stored_tickets_milli_units " +
                 std::to_string(node.stored_tickets_milli_units) +
                 " within authored capacity for node " +
                 node.id + " in " + facility.id + " (was net resource flow " +
                 std::to_string(was_net_flow) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_facility =
            std::min<std::size_t>(
                kMaxNodesPerFacility183,
                candidate.facilities[first.index].nodes.size());
        action = "raised authored max_nodes_per_facility to " +
                 std::to_string(
                     candidate.max_nodes_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_facility =
            std::min<std::size_t>(
                kMaxLinksPerFacility183,
                candidate.facilities[first.index]
                    .links.size());
        action = "raised authored max_links_per_facility "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length183(candidate.facilities[first.index]);
        candidate.max_total_length_per_facility =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_facility to " +
            std::to_string(
                candidate.max_total_length_per_facility) +
            " (disclosed placeholder)";
      } else {
        Facility183& facility = candidate.facilities[first.index];
        const std::int64_t was =
            facility.daily_reception_capacity_milli_units;
        detail::settle_facility183(&facility);
        action = "raised placeholder "
                 "daily_reception_capacity_milli_units to " +
                 std::to_string(
                     facility.daily_reception_capacity_milli_units) +
                 " for " + facility.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind183::DuplicateFacilityId: {
      action = "dropped duplicate facility row " + first.subject +
               " (disclosed placeholder)";
      candidate.facilities.erase(
          candidate.facilities.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind183::EmptyFacilityName: {
      Facility183& facility = candidate.facilities[first.index];
      facility.name = "Unnamed facility";
      action = "authored placeholder facility name for " +
               facility.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind183::ParameterOutOfRange: {
      Facility183& facility = candidate.facilities[first.index];
      if (first.entity == "facility") {
        for (const detail::ParamDomain183& domain :
             detail::facility_domains183(facility)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::facility_field183(&facility, domain.field);
          const std::int64_t placeholder = detail::clamp183(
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
        detail::settle_facility183(&facility);
      } else if (first.entity == "node") {
        Node183& node = facility.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain183& domain :
             detail::node_domains183(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field183(&node, domain.field);
          const std::int64_t placeholder = detail::clamp183(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node183(&node);
      } else {
        Link183& link =
            facility.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain183& domain :
             detail::link_domains183(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field183(&link, domain.field);
          const std::int64_t placeholder = detail::clamp183(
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
        detail::settle_link183(&facility, &link);
      }
      break;
    }
    case DiagnosticKind183::FacilityKindConflict: {
      Facility183& facility = candidate.facilities[first.index];
      const FacilityKindRange183 range =
          facility_kind_range183(facility.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp183(*target, lo, hi);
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
      detail::settle_facility183(&facility);
      action = "authored placeholder " + fixes + " for " +
               facility.id + " facility_kind " +
               facility_kind_name183(facility.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind183::DuplicateNodeId: {
      Facility183& facility = candidate.facilities[first.index];
      action = "dropped duplicate node row " +
               facility.nodes[first.sub_index].id + " in " +
               facility.id + " (disclosed placeholder)";
      facility.nodes.erase(facility.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind183::DuplicateLink: {
      Facility183& facility = candidate.facilities[first.index];
      Link183& link = facility.links[first.sub_index];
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
            signatures.insert(detail::link_signature183(
                facility.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm183; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link183 probe = link;
          if (up <= kMaxLengthMilliKm183) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature183(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature183(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link183(&facility, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", scheduling_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind183::TopologyConflict:
    case DiagnosticKind183::SchedulingLossConflict: {
      Facility183& facility = candidate.facilities[first.index];
      if (first.entity == "node") {
        Node183& node = facility.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind183 was = node.kind;
          node.kind = was == NodeKind183::Viewpoint
                          ? NodeKind183::TicketGate
                          : NodeKind183::Viewpoint;
          detail::settle_node183(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name183(node.kind)) +
                   " for node " + node.id + " in " + facility.id +
                   " (was " + node_kind_name183(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_flow =
              node.net_resource_flow_milli_units_day;
          detail::settle_node183(&node);
          action = "settled placeholder net-ticket_gate/ticket_bank/ticket_class "
                   "for node " +
                   node.id + " in " + facility.id +
                   " (net_resource_flow_milli_units_day " +
                   std::to_string(node.net_resource_flow_milli_units_day) +
                   " was " + std::to_string(was_net_flow) +
                   ", stored_tickets_milli_units " +
                   std::to_string(
                       node.stored_tickets_milli_units) +
                   ", ticket_capacity_milli_units " +
                   std::to_string(
                       node.ticket_capacity_milli_units) +
                   ", disclosed placeholder)";
        }
      } else {
        Link183& link =
            facility.links[first.sub_index];
        detail::settle_link183(&facility, &link);
        action = "authored placeholder kind/channel_class/"
                 "rating/loss-share/circuit/loss settlement "
                 "for link " +
                 link.id + " in " + facility.id + " (kind " +
                 link_kind_name183(link.kind) +
                 ", channel_class " +
                 channel_class_name183(link.channel_class) +
                 ", scheduling_loss_milli_units_day " +
                 std::to_string(link.scheduling_loss_milli_units_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind183::ResourceImbalance: {
      Facility183& facility = candidate.facilities[first.index];
      const std::int64_t was_consumption =
          facility.resource_outbound_milli_units_day;
      detail::rebalance_ticket_class183(&facility);
      action = "rebalanced placeholder "
               "resource_outbound_milli_units_day to " +
               std::to_string(facility.resource_outbound_milli_units_day) +
               " for " + facility.id + " (was " +
               std::to_string(was_consumption) +
               ", resource inbound equals resource outbound plus resource losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind183::DanglingNode: {
      Facility183& facility = candidate.facilities[first.index];
      Link183& link = facility.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&facility](std::string* meter,
                                      const std::string& other) {
        if (facility.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node183(facility, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // viewpoint (degree one once attached).
          facility.nodes.push_back(make_node183(
              *meter, *meter, NodeKind183::Viewpoint, 0, 0,
              facility.catchment_span_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link183(&facility, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + facility.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind183::IsolatedNode: {
      Facility183& facility = candidate.facilities[first.index];
      Node183& node = facility.nodes[first.sub_index];
      std::string target =
          detail::anchor_node183(facility, node.id);
      if (target.empty()) {
        for (const Node183* other : distinct_nodes183(facility))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id183(facility,
                                           "heal_meter");
        facility.nodes.push_back(make_node183(
            target, "Heal viewpoint", NodeKind183::Viewpoint, 0,
            0, facility.catchment_span_milli_km, 1000000, 0));
      }
      const Link183 tie =
          detail::placeholder_connector_link183(facility, node.id,
                                           target);
      facility.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind183::TicketGate) {
        node.kind = NodeKind183::Viewpoint;
        detail::settle_node183(&node);
        rekind = ", node rekinded ticket_gate to viewpoint";
      }
      Node183* target_node =
          detail::mutable_node183(&facility, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind183::Viewpoint &&
          node_degree183(facility, target) > 1) {
        target_node->kind = NodeKind183::TicketGate;
        detail::settle_node183(target_node);
        rekind += ", target rekinded viewpoint to ticket_gate";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind183::DisconnectedComponent: {
      Facility183& facility = candidate.facilities[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors183(facility);
      const Link183 tie =
          detail::placeholder_connector_link183(facility, anchors[0],
                                           anchors[1]);
      facility.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node183* anchor =
            detail::mutable_node183(&facility, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind183::Viewpoint &&
            node_degree183(facility, anchors[a]) > 1) {
          anchor->kind = NodeKind183::TicketGate;
          detail::settle_node183(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded viewpoint to ticket_gate";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind183::CongestionRisk:
    case DiagnosticKind183::TicketSaturationRisk:
    case DiagnosticKind183::TemperatureConflict: {
      Facility183& facility = candidate.facilities[first.index];
      Node183& node = facility.nodes[first.sub_index];
      const std::int64_t was_readiness_share =
          node.readiness_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node183(&node, facility.kind);
      if (node.kind == NodeKind183::TicketBank &&
          node.ticket_class != TicketClass183::Empty) {
        if (facility.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = facility.temperature_milli_c;
        if (facility.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = facility.temperature_milli_c;
      }
      action =
          std::string("settled placeholder ticket_class "
                      "definition for node ") +
          node.id + " in " + facility.id +
          " (readiness_share_milli_permille " +
          std::to_string(
              node.readiness_share_milli_permille) +
          " was " + std::to_string(was_readiness_share) +
          ", temp window " +
          std::to_string(node.temp_min_milli_c) + ".." +
          std::to_string(node.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state183(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count183(candidate) >= diagnostics.size())
    return detail::err183(
        "HealNotReducing",
        std::string(diagnostic_kind_name183(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name183(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_tour_simulation183() {
  return detail::err183(
      "RuntimeTourSimulationRefused",
      "authored_only=true:runtime_tour_simulation=NOT_DONE");
}
inline std::string claim_ticketing_simulation183() {
  return detail::err183(
      "TicketingSimulationRefused",
      "authored_only=true:ticketing_simulation=NOT_DONE");
}
inline std::string claim_persistence183() {
  return detail::err183("PersistenceRefused",
                        "serialize183=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window183() {
  return detail::err183("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe183(const State183& state) {
  const Summary183 summary = summary183(state);
  return "Tourism183 facilities=" +
         std::to_string(summary.facility_count) + " distinct=" +
         std::to_string(summary.distinct_facility_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_visitor_demand_milli_units=" +
         std::to_string(
             summary.total_daily_visitor_demand_milli_units) +
         " mean_daily_visitor_demand_milli_units=" +
         std::to_string(
             summary.mean_daily_visitor_demand_milli_units) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " ticket_banks=" +
         std::to_string(summary.ticket_bank_count) +
         " mean_ticket_stage_milli=" +
         std::to_string(summary.mean_ticket_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_tour_simulation=NOT_DONE "
         "ticketing_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe183 {
  bool drawn = false;
  std::string title;
  std::vector<FacilityRow183> facility_rows;
  std::vector<LinkRow183> link_rows;
  std::vector<NodeRow183> node_rows;
  std::vector<Diagnostic183> diagnostics;
  Summary183 summary;
  std::size_t facility_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_visitor_demand_milli_units = 0;
  std::int64_t mean_daily_visitor_demand_milli_units = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t guide_station_count = 0;
  std::int64_t mean_ticket_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult183 {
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
inline void apply_edit183(State183* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text183(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_facility_id183(
    const State183& state, const std::string& base) {
  if (state.find_facility(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_facility(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note183(
    const FacilityEvaluation183& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateFacilityId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult183 render_section183(
    State183* state, Probe183* probe = nullptr) {
  SectionResult183 result;
  Probe183 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe183();
  if (state == nullptr) {
    result.error = detail::err183("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Tourism / scenic attractions facilities (183)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Tourism / scenic attractions facilities (183)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "encounter157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174/rail175/airport176/basestation177/waterworks178/firerescue179/hospital180/school181/police182; authored_only, "
      "runtime tour simulation NOT_DONE, "
      "ticketing simulation NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##183"))
    detail::apply_edit183(
        state, load_demo183(state),
        "loaded authored demo (11 facility rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or stored)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##183"))
    detail::apply_edit183(state, clear183(state),
                          "cleared to no facility "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##183")) {
    std::string healed;
    const std::string error = heal_first183(state, &healed);
    detail::apply_edit183(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Museum Facility##183")) {
    const std::string id =
        detail::unique_facility_id183(*state, "museum");
    Facility183 facility = make_facility183(
        id, id, FacilityKind183::Museum, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    facility.nodes.push_back(make_node183(
        "shuttle_stop_node", "ShuttleStop", NodeKind183::ShuttleStop,
        -12000000, 0, 10000, 5000000, 4000000));
    facility.nodes.push_back(make_node183(
        "parking_lot_node", "ParkingLot", NodeKind183::ParkingLot,
        0, 0, 10000, 6000000, 0));
    facility.nodes.push_back(make_node183(
        "guide_station", "GuideStation", NodeKind183::GuideStation, 10000000, 0,
        10000, 3000000, -2500000));
    facility.nodes.push_back(make_node183(
        "ticket_bank_node", "TicketBank", NodeKind183::TicketBank, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    facility.links.push_back(make_link183(
        "inbound_raw", "Inbound tour route", LinkKind183::TourRoute,
        ChannelClass183::TourBus, "shuttle_stop_node", "parking_lot_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link183(
        "guide_station_feed", "GuideStation feed", LinkKind183::ShuttleRoute,
        ChannelClass183::TourBus, "parking_lot_node", "guide_station", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link183(
        "ticket_bank_tie", "TicketBank connector", LinkKind183::Connector,
        ChannelClass183::SupplyVan, "parking_lot_node", "ticket_bank_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit183(
        state, add_facility183(state, facility),
        "added museum facility " + id +
            " (shuttle_stop/parking_lot/guide_station/storage_ticket-bank nodes, "
            "tour_route/shuttle_route/connector links)");
  }

  const std::vector<FacilityRow183> facility_rows =
      facility_rows183(*state);
  const std::vector<LinkRow183> link_rows =
      link_rows183(*state);
  const std::vector<NodeRow183> node_rows =
      node_rows183(*state);
  const std::vector<Diagnostic183> diagnostics =
      diagnostics183(*state);
  const Summary183 summary = summary183(*state);
  probe->facility_rows = facility_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->facility_count = summary.facility_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_visitor_demand_milli_units =
      summary.total_daily_visitor_demand_milli_units;
  probe->mean_daily_visitor_demand_milli_units =
      summary.mean_daily_visitor_demand_milli_units;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->guide_station_count = summary.guide_station_count;
  probe->mean_ticket_stage_milli =
      summary.mean_ticket_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu facility definitions (%zu distinct, known "
      "total daily visitor demand %lld milli units, mean "
      "daily visitor demand %lld, total site area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu ticket-bank nodes, mean readiness stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu facility, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.facility_count, summary.distinct_facility_count,
      static_cast<long long>(
          summary.total_daily_visitor_demand_milli_units),
      static_cast<long long>(
          summary.mean_daily_visitor_demand_milli_units),
      static_cast<long long>(summary.total_site_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_facility_count, summary.node_count,
      summary.ticket_bank_count,
      static_cast<long long>(
          summary.mean_ticket_stage_milli),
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
            "##tourism183_connectivity", ImVec2(0.0f, canvas_h),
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
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 190, 80, 255),
          IM_COL32(120, 200, 120, 255), IM_COL32(90, 183, 170, 255),
          IM_COL32(70, 170, 90, 255),   IM_COL32(170, 120, 220, 255),
          IM_COL32(80, 150, 230, 255),  IM_COL32(220, 220, 150, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility183& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation183 evaluation =
            evaluate_facility183(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, operational_power %lld)",
            facility.id.c_str(),
            facility_kind_name183(facility.kind),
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
              detail::withheld_note183(evaluation, duplicate);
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
              std::to_string(evaluation.ticket_bank_count) +
              " ticket-bank nodes, mean readiness stage " +
              std::to_string(
                  evaluation.mean_ticket_stage_milli);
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
            "##tourism183_links", ImVec2(0.0f, canvas_h), true,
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
          IM_COL32(90, 183, 230, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility183& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation183 evaluation =
            evaluate_facility183(*state, facility.id);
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
          for (const Link183* link :
               distinct_links183(facility)) {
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
              detail::withheld_note183(evaluation, duplicate);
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
        "(tour_route orange, shuttle_route yellow, "
        "connector blue, guided_route grey, "
        "supply_route purple, exchange_route red); "
        "withheld facilities are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic183& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!facility_rows.empty() &&
      ImGui::BeginTable("##tourism183_facilities_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Facility",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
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
                            190.0f);
    ImGui::TableSetupColumn("Nodes / links",
                            ImGuiTableColumnFlags_WidthFixed,
                            150.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const FacilityRow183& row : facility_rows) {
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
              row.daily_visitor_demand_milli_units));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text183(row.status);
      ++result.facility_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##tourism183_links_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Facility",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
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
    for (const LinkRow183& row : link_rows) {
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
      detail::status_text183(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Storage-rack table: authored ticket-class definitions
  // (ticket_class, ticket stage, readiness_share share, congestion /
  // staff need, temperature window) per ticket_class
  // node; empty nodes are in the node rows.
  {
    std::size_t ticket_class_rows = 0;
    for (const NodeRow183& row : node_rows)
      if (row.kind == "ticket_bank") ++ticket_class_rows;
    if (ticket_class_rows > 0 &&
        ImGui::BeginTable("##tourism183_ticket_banks_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Facility",
                              ImGuiTableColumnFlags_WidthFixed,
                              190.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("TicketClass",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / readiness_share share",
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
      for (const NodeRow183& row : node_rows) {
        if (row.kind != "ticket_bank") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.facility_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.ticket_class.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.ticket_stage_milli),
            static_cast<long long>(
                row.readiness_share_milli_permille));
        ImGui::TableSetColumnIndex(4);
        ImGui::Text(
            "%lld milli units/day, %lld milli h/day",
            static_cast<long long>(
                row.scheduling_need_milli_units_day),
            static_cast<long long>(
                row.staff_need_milli_hours_day));
        ImGui::TableSetColumnIndex(5);
        ImGui::Text(
            "%lld..%lld milli C",
            static_cast<long long>(row.temp_min_milli_c),
            static_cast<long long>(row.temp_max_milli_c));
        ImGui::TableSetColumnIndex(6);
        ImGui::TextUnformatted(row.kind.c_str());
        ImGui::TableSetColumnIndex(7);
        detail::status_text183(row.status);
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
  probe->footer = describe183(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::tourism183
