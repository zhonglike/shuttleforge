#pragma once

// Shuttleforge editor, 186th cut B group
// (2026-12-28): editor food / dining venues
// upgrade (food facility network definitions, node table with
// authored menu-class definitions, route
// link table and connectivity diagnostics
// data layer), mounted as a section of the
// existing Ecology panel (panels79 draw_ecology
// over ecology65, below the ecology65 species
// rows / distribution zones / zone map, the
// encounter157 section, the ecology165 biome
// definition section, the agriculture170 farm
// section, the fisheries171 site section, the
// mining172 section, the logistics173
// catering section, the port174 shipping
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section and the firerescue179 fire/rescue section and the hospital180 hospital section and the school181 school section and the police182 police section and the tourism183 tourism section and the retail185 retail section), not a new panel: food facilities
// carry what the ecology / agriculture
// / fisheries / mining / logistics / port
// sections author, so the food facility definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a food facility; no node table, no menu-class
// definition, no route link and no
// resource balance exists in the editor):
//   - facility definitions: id / name / kind
//     (banquet_hall, casual_restaurant, fast_food,
//     cafe, bakery, catering, fine_dining
//     or food_truck) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- catchment span in
//     milli km [100, 1000000], floor area
//     in milli m2 [1, 400000000000],
//     operational power in milli kW [0, 300000],
//     daily diner demand and authored daily service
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
//     states a legal floor-area / operational_power
//     / availability-share / catchment-span /
//     temperature window, see
//     facility_kind_range186: an bakery
//     authors catchment span at least 10000 milli km
//     (10 km) and operational power at least
//     30000 milli kW, a fast_food catchment span at
//     most 35000 milli km (35 km fast_food
//     window) and at least ten percent availability
//     share, a food_truck ambient at most
//     5 deg C (chilled food-truck window), a banquet_hall catchment span at
//     least 110000 milli km (110 km)), else
//     FacilityKindConflict. Authored resource must
//     conserve exactly: resource inbound equals
//     resource outbound plus resource losses, else
//     ResourceImbalance; authored daily diner
//     demand over the authored daily service
//     capacity is CapacityExceeded;
//   - a node table per facility: node id, name,
//     kind (host_stand / pass_counter / dining_hall /
//     service_aisle / kitchen_line / receiving_dock /
//     serving_bank / menu_bank), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], service_readiness_share
//     in milli permille [100, 1000000], scheduling
//     capacity in milli units/day [0, 1000000000],
//     signed net resource flow in milli units/day
//     [-1000000000, 1000000000] (positive =
//     receiving_dock supply or menu_bank release,
//     negative = serving_bank draw or menu_bank
//     filling), stored dishes and menu capacity
//     in milli units [0, 1000000000000], and an
//     authored menu-class definition: menu_class (empty /
//     signature_dish / chef_special / family_platter / member_menu / seasonal_dish
//     / value_dish / reserve_dish), dish stage in
//     milli stages [0, 5000] (1000 arrived, 2000
//     unloading, 3000 stored, 4000 loading, 5000
//     departed), scheduling need in milli
//     t/day [0, 20000], staff need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a menu_bank authors a
//     non-empty menu class (with stage at least 1000
//     and positive service / staff need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. A menu_class
//     node whose service_readiness_share is below twenty
//     milli permille per milli units/day of service
//     need is CongestionRisk; stored dishes above
//     900 permille of menu capacity
//     (chef_special menu_class and catering facilities
//     exempt) is MenuSaturationRisk; an inverted temperature
//     window, or facility ambient temperature
//     outside the menu-class window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a pass_counter with degree
//     above one or a host_stand with degree below
//     two is TopologyConflict. Net resource flow must
//     agree with the node kind (a receiving_dock
//     never authors negative net resource flow, a
//     serving_bank never positive, host_stand /
//     pass_counter / dining_hall / service_aisle /
//     kitchen_line author exactly zero, a
//     menu_bank may fill or release), else
//     TopologyConflict; net resource flow beyond the
//     authored scheduling capacity is
//     CapacityExceeded. Only a menu_bank may
//     author stored dishes or menu capacity,
//     stored dishes over menu capacity is
//     CapacityExceeded, and a menu_bank flowing
//     with no menu capacity is
//     TopologyConflict;
//   - a route link table per facility:
//     link id, name, kind (ingredient_route /
//     guest_route / connector / tasting_route /
//     prep_route / handover_route), channel_class
//     (supply_truck / guest_shuttle / prep_van /
//     mobile_kitchen / catering_station / online_ordering), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], leg count in
//     milli legs [1000, 20000], diner capacity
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
//     facility-kind contradictions (a guest_route
//     outside a casual_restaurant / fast_food / cafe
//     / fine_dining facility, an catering_station outside
//     a catering / fast_food / cafe facility
//     or a non-catering_station channel_class inside a catering,
//     an bakery link service over 30000 or a
//     food_truck link over 10000 milli km, a
//     catering scheduling-loss share over 40000 milli
//     permille, a fractional leg count, a
//     self-loop, a service radius under the
//     catchment span, a tasting_route
//     touching no dining_hall node, a prep_route
//     touching no service_aisle or kitchen_line node)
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
//     receiving_dock / serving_bank / menu_bank node
//     counts, total signed net resource flow, total
//     stored dishes and menu capacity, storage
//     fill in permille, mean readiness stage and
//     mean staff need over menu-bank nodes, total
//     dishes scheduling need, total link length,
//     mean service radius, total link resource flow
//     and scheduling capacity, resource balance residual,
//     demand ratio in permille (daily diner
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
//     authored-data arithmetic, not a food / kitchen or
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
//     stored dishes),
//     congestion risk, menu_saturation and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed link;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize186).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; facility kind and
//     every facility parameter are authored
//     atomically, a node kind, menu-class definition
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
// Honest limits: runtime food simulation
// NOT_DONE (nothing here moves a menu class, advances
// a dish stage or touches a solver),
// kitchen simulation NOT_DONE (no dish resource
// moves over time, no stored dishes fill or
// releases, no service_readiness_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize186 is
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

namespace wf::editor::food186 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeFoodSimulationDone = false;
inline constexpr bool kKitchenSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredFacilityOnly = true;
inline constexpr std::size_t kAppPanelCount186 = 68;
inline constexpr std::size_t kI18nEntryCount186 = 114;
inline constexpr std::size_t kCjkMergeCount186 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxFacilitys186 = 256;
inline constexpr std::size_t kMaxNodesPerFacility186 = 1024;
inline constexpr std::size_t kMaxLinksPerFacility186 = 2048;
inline constexpr std::size_t kMaxIdLength186 = 64;
inline constexpr std::size_t kMaxNodeIdLength186 = 48;
inline constexpr std::size_t kMaxNameLength186 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinServiceSpanMilliKm186 = 100;
inline constexpr std::int64_t kMaxServiceSpanMilliKm186 =
    1000000;
inline constexpr std::int64_t kMaxFloorAreaMilliM2186 =
    400000000000LL;
inline constexpr std::int64_t kMaxOperatingPowerMilliKw186 = 300000;
inline constexpr std::int64_t kMaxDailyDinerMilliUnits186 =
    2000000000000LL;
inline constexpr std::int64_t kMaxMenuClassMilliUnitsDay186 =
    2000000000000LL;
inline constexpr std::int64_t kMaxAvailabilityShareMilliPermille186 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC186 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC186 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM186 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliUnitsDay186 =
    1000000000;
inline constexpr std::int64_t kMaxNetResourceFlowMilliUnitsDay186 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm186 = 10000000;
inline constexpr std::int64_t kMinLegCountMilli186 = 1000;
inline constexpr std::int64_t kMaxLegCountMilli186 = 20000;
inline constexpr std::int64_t kMinDinerCapacityMilliPersons186 = 1000;
inline constexpr std::int64_t kMaxDinerCapacityMilliPersons186 = 200000;
inline constexpr std::int64_t kMaxServiceRadiusMilliDm186 =
    1000000;
inline constexpr std::int64_t kMaxSchedulingLossShareMilliPermille186 = 200000;
inline constexpr std::int64_t kMaxLinkHaulMilliUnitsDay186 =
    1000000000;
inline constexpr std::int64_t kMaxSchedulingLossMilliUnitsDay186 = 1000000000;
inline constexpr std::int64_t
    kMaxStoredDishesMilliUnits186 = 1000000000000LL;
inline constexpr std::int64_t kMaxBakeryServiceRadiusMilliDm186 = 30000;
inline constexpr std::int64_t kMaxFoodTruckServiceRadiusMilliDm186 =
    10000;
inline constexpr std::int64_t kMaxCateringSchedulingLossShareMilliPermille186 =
    40000;
inline constexpr std::int64_t kMinServiceReadinessShareMilliPermille186 = 100;
inline constexpr std::int64_t kMaxServiceReadinessShareMilliPermille186 =
    1000000;
inline constexpr std::int64_t kMaxDishStageMilli186 = 5000;
inline constexpr std::int64_t kMaxSchedulingNeedMilliUnitsDay186 = 20000;
inline constexpr std::int64_t kMaxStaffNeedMilliHoursDay186 = 24000;
// Low-grade threshold: service readiness share (milli
// permille) below this factor times the menu_class
// scheduling need (milli units/day) is CongestionRisk.
inline constexpr std::int64_t kCongestionPerSchedulingNeed186 = 20;
inline constexpr std::int64_t
    kMenuSaturationStoragePermille186 = 900;

enum class FacilityKind186 {
  BanquetHall,
  CasualRestaurant,
  FastFood,
  Cafe,
  Bakery,
  Catering,
  FineDining,
  FoodTruck,
};

inline const char* facility_kind_name186(FacilityKind186 facility_kind) {
  switch (facility_kind) {
    case FacilityKind186::BanquetHall: return "banquet_hall";
    case FacilityKind186::CasualRestaurant: return "casual_restaurant";
    case FacilityKind186::FastFood: return "fast_food";
    case FacilityKind186::Cafe: return "cafe";
    case FacilityKind186::Bakery: return "bakery";
    case FacilityKind186::Catering: return "catering";
    case FacilityKind186::FineDining: return "fine_dining";
    case FacilityKind186::FoodTruck: return "food_truck";
  }
  return "banquet_hall";
}

// Window that defines a facility_kind. A facility
// authored outside its window is a
// FacilityKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct FacilityKindRange186 {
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

inline FacilityKindRange186 facility_kind_range186(
    FacilityKind186 facility_kind) {
  switch (facility_kind) {
    case FacilityKind186::BanquetHall:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case FacilityKind186::CasualRestaurant:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case FacilityKind186::FastFood:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case FacilityKind186::Cafe:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case FacilityKind186::Bakery:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case FacilityKind186::Catering:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case FacilityKind186::FineDining:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case FacilityKind186::FoodTruck:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind186 {
  HostStand,
  PassCounter,
  DiningHall,
  ServiceAisle,
  KitchenLine,
  ReceivingDock,
  ServingBank,
  MenuBank,
};

inline const char* node_kind_name186(NodeKind186 kind) {
  switch (kind) {
    case NodeKind186::HostStand: return "host_stand";
    case NodeKind186::PassCounter: return "pass_counter";
    case NodeKind186::DiningHall:
      return "dining_hall";
    case NodeKind186::ServiceAisle: return "service_aisle";
    case NodeKind186::KitchenLine: return "kitchen_line";
    case NodeKind186::ReceivingDock: return "receiving_dock";
    case NodeKind186::ServingBank: return "serving_bank";
    case NodeKind186::MenuBank: return "menu_bank";
  }
  return "host_stand";
}

enum class LinkKind186 {
  IngredientRoute,
  GuestRoute,
  Connector,
  TastingRoute,
  PrepRoute,
  HandoverRoute,
};

inline const char* link_kind_name186(LinkKind186 kind) {
  switch (kind) {
    case LinkKind186::IngredientRoute: return "ingredient_route";
    case LinkKind186::GuestRoute: return "guest_route";
    case LinkKind186::Connector: return "connector";
    case LinkKind186::TastingRoute:
      return "tasting_route";
    case LinkKind186::PrepRoute:
      return "prep_route";
    case LinkKind186::HandoverRoute: return "handover_route";
  }
  return "ingredient_route";
}

enum class ChannelClass186 {
  SupplyTruck,
  GuestShuttle,
  PrepVan,
  MobileKitchen,
  CateringStation,
  OnlineOrdering,
};

inline const char* channel_class_name186(ChannelClass186 channel_class) {
  switch (channel_class) {
    case ChannelClass186::SupplyTruck: return "supply_truck";
    case ChannelClass186::GuestShuttle: return "guest_shuttle";
    case ChannelClass186::PrepVan: return "prep_van";
    case ChannelClass186::MobileKitchen: return "mobile_kitchen";
    case ChannelClass186::CateringStation: return "catering_station";
    case ChannelClass186::OnlineOrdering: return "online_ordering";
  }
  return "supply_truck";
}

enum class MenuClass186 {
  Empty,
  SignatureDish,
  ChefSpecial,
  FamilyPlatter,
  MemberMenu,
  SeasonalDish,
  ValueDish,
  ReserveDish,
};

inline const char* menu_class_name186(MenuClass186 menu_class) {
  switch (menu_class) {
    case MenuClass186::Empty: return "empty";
    case MenuClass186::SignatureDish: return "signature_dish";
    case MenuClass186::ChefSpecial: return "chef_special";
    case MenuClass186::FamilyPlatter: return "family_platter";
    case MenuClass186::MemberMenu: return "member_menu";
    case MenuClass186::SeasonalDish: return "seasonal_dish";
    case MenuClass186::ValueDish: return "value_dish";
    case MenuClass186::ReserveDish: return "reserve_dish";
  }
  return "empty";
}

enum class DiagnosticKind186 {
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
  MenuSaturationRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name186(
    DiagnosticKind186 kind) {
  switch (kind) {
    case DiagnosticKind186::DuplicateFacilityId:
      return "DuplicateFacilityId";
    case DiagnosticKind186::EmptyFacilityName:
      return "EmptyFacilityName";
    case DiagnosticKind186::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind186::FacilityKindConflict:
      return "FacilityKindConflict";
    case DiagnosticKind186::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind186::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind186::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind186::SchedulingLossConflict:
      return "SchedulingLossConflict";
    case DiagnosticKind186::ResourceImbalance:
      return "ResourceImbalance";
    case DiagnosticKind186::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind186::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind186::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind186::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind186::CongestionRisk:
      return "CongestionRisk";
    case DiagnosticKind186::MenuSaturationRisk:
      return "MenuSaturationRisk";
    case DiagnosticKind186::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err186(const char* name,
                          const std::string& detail) {
  return std::string("Food186") + name + ":" + detail;
}
inline bool valid_id186(const std::string& id,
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
inline bool blank186(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free186(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp186(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node186 {
  std::string id;
  std::string name;
  NodeKind186 kind = NodeKind186::HostStand;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t service_readiness_share_milli_permille = 10000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  // Signed net resource flow: positive receiving_dock
  // response or menu_bank release, negative menu_class
  // uptake or menu_bank filling, zero for
  // passive node kinds.
  std::int64_t net_resource_flow_milli_units_day = 0;
  // MenuBank only: stored dishes never above
  // menu_bank capacity (CapacityExceeded).
  std::int64_t stored_dishes_milli_units = 0;
  std::int64_t menu_capacity_milli_units = 0;
  // Authored menu-class definition. Only a menu_bank
  // authors a non-empty menu class; every other node
  // authors empty with zero stage and needs.
  MenuClass186 menu_class = MenuClass186::Empty;
  std::int64_t dish_stage_milli = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t staff_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node186& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           service_readiness_share_milli_permille == o.service_readiness_share_milli_permille &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           net_resource_flow_milli_units_day == o.net_resource_flow_milli_units_day &&
           stored_dishes_milli_units ==
               o.stored_dishes_milli_units &&
           menu_capacity_milli_units ==
               o.menu_capacity_milli_units &&
           menu_class == o.menu_class &&
           dish_stage_milli == o.dish_stage_milli &&
           scheduling_need_milli_units_day ==
               o.scheduling_need_milli_units_day &&
           staff_need_milli_hours_day ==
               o.staff_need_milli_hours_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link186 {
  std::string id;
  std::string name;
  LinkKind186 kind = LinkKind186::IngredientRoute;
  ChannelClass186 channel_class = ChannelClass186::SupplyTruck;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t leg_count_milli = 2000;
  std::int64_t diner_capacity_milli_persons = 70000;
  std::int64_t service_radius_milli_km = 35000;
  std::int64_t scheduling_loss_share_milli_permille = 20000;
  std::int64_t scheduling_flow_milli_units_day = 1000000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  std::int64_t scheduling_loss_milli_units_day = 20000;
  bool operator==(const Link186& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           channel_class == o.channel_class && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           leg_count_milli == o.leg_count_milli &&
           diner_capacity_milli_persons == o.diner_capacity_milli_persons &&
           service_radius_milli_km == o.service_radius_milli_km &&
           scheduling_loss_share_milli_permille == o.scheduling_loss_share_milli_permille &&
           scheduling_flow_milli_units_day == o.scheduling_flow_milli_units_day &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           scheduling_loss_milli_units_day == o.scheduling_loss_milli_units_day;
  }
};

struct Facility186 {
  std::string id;
  std::string name;
  FacilityKind186 kind = FacilityKind186::CasualRestaurant;
  std::int64_t catchment_span_milli_km = 10000;
  std::int64_t floor_area_milli_m2 = 5000000;
  std::int64_t operational_power_milli_kw = 50000;
  std::int64_t daily_diner_demand_milli_units = 60000000;
  // Authored daily capacity, milli units per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_service_capacity_milli_units = 120000000;
  std::int64_t resource_inbound_milli_units_day = 70000000;
  std::int64_t resource_outbound_milli_units_day = 60000000;
  std::int64_t resource_losses_milli_units_day = 10000000;
  std::int64_t availability_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node186> nodes;
  std::vector<Link186> links;
  const Node186* find_node(const std::string& node_id) const {
    for (const Node186& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link186* find_link(
      const std::string& link_id) const {
    for (const Link186& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Facility186& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           catchment_span_milli_km == o.catchment_span_milli_km &&
           floor_area_milli_m2 == o.floor_area_milli_m2 &&
           operational_power_milli_kw == o.operational_power_milli_kw &&
           daily_diner_demand_milli_units ==
               o.daily_diner_demand_milli_units &&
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

struct State186 {
  std::size_t capacity = 64;  // authored facility rows
  // Authored node / link bounds per facility.
  std::size_t max_nodes_per_facility = 128;
  std::size_t max_links_per_facility = 256;
  // Authored total-length bound per facility, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_facility = 100000000;
  std::vector<Facility186> facilities;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateFacilityId diagnostic, never used.
  const Facility186* find_facility(const std::string& id) const {
    for (const Facility186& facility : facilities)
      if (facility.id == id) return &facility;
    return nullptr;
  }
  bool operator==(const State186& o) const {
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

inline State186 make_default_state186() { return State186(); }

inline Node186 make_node186(
    const std::string& id, const std::string& name,
    NodeKind186 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t service_readiness_share_milli_permille,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t net_resource_flow_milli_units_day,
    std::int64_t stored_dishes_milli_units = 0,
    std::int64_t menu_capacity_milli_units = 0) {
  Node186 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.service_readiness_share_milli_permille = service_readiness_share_milli_permille;
  node.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  node.net_resource_flow_milli_units_day = net_resource_flow_milli_units_day;
  node.stored_dishes_milli_units = stored_dishes_milli_units;
  node.menu_capacity_milli_units = menu_capacity_milli_units;
  if (kind == NodeKind186::MenuBank) {
    // Cafe menu-class definition for a menu class
    // node; set_node186 authors it atomically
    // when a different menu class is wanted.
    node.menu_class = MenuClass186::SignatureDish;
    node.dish_stage_milli = 3000;
    node.scheduling_need_milli_units_day = 5000;
    node.staff_need_milli_hours_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link186 make_link186(
    const std::string& id, const std::string& name,
    LinkKind186 kind, ChannelClass186 channel_class,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t leg_count_milli, std::int64_t diner_capacity_milli_persons,
    std::int64_t service_radius_milli_km,
    std::int64_t scheduling_loss_share_milli_permille,
    std::int64_t scheduling_flow_milli_units_day,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t scheduling_loss_milli_units_day) {
  Link186 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.channel_class = channel_class;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.leg_count_milli = leg_count_milli;
  link.diner_capacity_milli_persons = diner_capacity_milli_persons;
  link.service_radius_milli_km = service_radius_milli_km;
  link.scheduling_loss_share_milli_permille = scheduling_loss_share_milli_permille;
  link.scheduling_flow_milli_units_day = scheduling_flow_milli_units_day;
  link.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  link.scheduling_loss_milli_units_day = scheduling_loss_milli_units_day;
  return link;
}

inline Facility186 make_facility186(
    const std::string& id, const std::string& name,
    FacilityKind186 kind, std::int64_t catchment_span_milli_km,
    std::int64_t floor_area_milli_m2,
    std::int64_t operational_power_milli_kw,
    std::int64_t daily_diner_demand_milli_units,
    std::int64_t daily_service_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Facility186 facility;
  facility.id = id;
  facility.name = name;
  facility.kind = kind;
  facility.catchment_span_milli_km = catchment_span_milli_km;
  facility.floor_area_milli_m2 = floor_area_milli_m2;
  facility.operational_power_milli_kw = operational_power_milli_kw;
  facility.daily_diner_demand_milli_units =
      daily_diner_demand_milli_units;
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
inline std::vector<const Node186*> distinct_nodes186(
    const Facility186& facility) {
  std::vector<const Node186*> out;
  std::set<std::string> seen;
  for (const Node186& node : facility.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link186*> distinct_links186(
    const Facility186& facility) {
  std::vector<const Link186*> out;
  std::set<std::string> seen;
  for (const Link186& link : facility.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree186(const Facility186& facility,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node186* node : distinct_nodes186(facility))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link186* link :
       distinct_links186(facility)) {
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
inline std::size_t component_count186(
    const Facility186& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node186* node : distinct_nodes186(facility))
    node_ids.insert(node->id);
  for (const Link186* link :
       distinct_links186(facility)) {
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

inline std::size_t node_kind_count186(const Facility186& facility,
                                      NodeKind186 kind) {
  std::size_t count = 0;
  for (const Node186* node : distinct_nodes186(facility))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count186(
    const Facility186& facility, LinkKind186 kind) {
  std::size_t count = 0;
  for (const Link186* link :
       distinct_links186(facility))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count186(
    const Facility186& facility) {
  std::set<int> seen;
  for (const Node186* node : distinct_nodes186(facility))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count186(
    const Facility186& facility) {
  std::set<int> seen;
  for (const Link186* link :
       distinct_links186(facility))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_channel_class_count186(
    const Facility186& facility) {
  std::set<int> seen;
  for (const Link186* link :
       distinct_links186(facility))
    seen.insert(static_cast<int>(link->channel_class));
  return seen.size();
}

inline std::int64_t total_length186(
    const Facility186& facility) {
  std::int64_t total = 0;
  for (const Link186* link :
       distinct_links186(facility))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_scheduling_flow186(
    const Facility186& facility) {
  std::int64_t total = 0;
  for (const Link186* link :
       distinct_links186(facility))
    total += link->scheduling_flow_milli_units_day;
  return total;
}

inline std::int64_t total_link_scheduling_capacity186(
    const Facility186& facility) {
  std::int64_t total = 0;
  for (const Link186* link :
       distinct_links186(facility))
    total += link->scheduling_capacity_milli_units_day;
  return total;
}

// Mean link service radius, milli km; zero with
// no links.
inline std::int64_t mean_service_radius186(
    const Facility186& facility) {
  const std::size_t count = distinct_links186(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link186* link :
       distinct_links186(facility))
    total += link->service_radius_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_leg_count186(
    const Facility186& facility) {
  const std::size_t count = distinct_links186(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link186* link :
       distinct_links186(facility))
    total += link->leg_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// MenuClass inbound minus resource outbound minus resource losses
// losses,
// milli units per day; zero is exact authored
// resource conservation.
inline std::int64_t resource_residual186(
    const Facility186& facility) {
  return facility.resource_inbound_milli_units_day -
         facility.resource_outbound_milli_units_day -
         facility.resource_losses_milli_units_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille186(
    const Facility186& facility) {
  if (facility.daily_service_capacity_milli_units <= 0) return 0;
  return facility.daily_diner_demand_milli_units * 1000 /
         facility.daily_service_capacity_milli_units;
}

// Authored scheduling_loss at the authored host_stand and scheduling_loss
// share, milli units/day: scheduling_flow_milli_units_day *
// scheduling_loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored scheduling_loss is returned so no
// scheduling_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_scheduling_loss186(const Link186& link) {
  if (link.scheduling_flow_milli_units_day < 0 ||
      link.scheduling_flow_milli_units_day > kMaxLinkHaulMilliUnitsDay186 ||
      link.scheduling_loss_share_milli_permille < 0 ||
      link.scheduling_loss_share_milli_permille >
          kMaxSchedulingLossShareMilliPermille186)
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
inline std::int64_t connectivity_permille186(
    const Facility186& facility) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links186(facility).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count186(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count186(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_channel_class_count186(facility)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count186(facility);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille186(
    const Facility186& facility) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille186(facility) / 2);
  const std::int64_t score =
      connectivity_permille186(facility) - penalty;
  return score < 0 ? 0 : score;
}

// Mean dish stage over distinct menu-bank nodes,
// milli stages; zero with no menu-bank node.
inline std::int64_t mean_dish_stage186(
    const Facility186& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node186* node : distinct_nodes186(facility))
    if (node->kind == NodeKind186::MenuBank) {
      total += node->dish_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock scheduling need over distinct
// menu-bank nodes, milli units/day.
inline std::int64_t total_scheduling_need186(
    const Facility186& facility) {
  std::int64_t total = 0;
  for (const Node186* node : distinct_nodes186(facility))
    if (node->kind == NodeKind186::MenuBank)
      total += node->scheduling_need_milli_units_day;
  return total;
}

// Mean staff need over distinct menu-bank nodes,
// milli hours/day; zero with no menu-bank node.
inline std::int64_t mean_staff_need186(
    const Facility186& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node186* node : distinct_nodes186(facility))
    if (node->kind == NodeKind186::MenuBank) {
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
inline std::string validate_state186(const State186& state) {
  if (!state.authored_only)
    return detail::err186("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxFacilitys186)
    return detail::err186(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_facility < 1 ||
      state.max_nodes_per_facility > kMaxNodesPerFacility186)
    return detail::err186(
        "MaxNodesInvalid",
        "max_nodes_per_facility=" +
            std::to_string(state.max_nodes_per_facility));
  if (state.max_links_per_facility < 1 ||
      state.max_links_per_facility >
          kMaxLinksPerFacility186)
    return detail::err186(
        "MaxLinksInvalid",
        "max_links_per_facility=" +
            std::to_string(state.max_links_per_facility));
  if (state.max_total_length_per_facility < 1 ||
      state.max_total_length_per_facility > 4000000000000LL)
    return detail::err186(
        "MaxTotalLengthInvalid",
        "max_total_length_per_facility=" +
            std::to_string(state.max_total_length_per_facility));
  if (state.facilities.size() > kMaxFacilitys186)
    return detail::err186(
        "FacilityCountOverCap",
        "count=" + std::to_string(state.facilities.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Facility186& facility : state.facilities) {
    if (!detail::valid_id186(facility.id, kMaxIdLength186))
      return detail::err186("FacilityIdInvalid",
                            "id=" + facility.id);
    if (facility.name.size() > kMaxNameLength186 ||
        !detail::control_free186(facility.name))
      return detail::err186("FacilityNameInvalid",
                            "id=" + facility.id);
    if (!wide(facility.catchment_span_milli_km) ||
        !wide(facility.floor_area_milli_m2) ||
        !wide(facility.operational_power_milli_kw) ||
        !wide(facility.daily_diner_demand_milli_units) ||
        !wide(facility.daily_service_capacity_milli_units) ||
        !wide(facility.resource_inbound_milli_units_day) ||
        !wide(facility.resource_outbound_milli_units_day) ||
        !wide(facility.resource_losses_milli_units_day) ||
        !wide(facility.availability_share_milli_permille) ||
        !wide(facility.temperature_milli_c))
      return detail::err186("FacilityParameterInvalid",
                            "id=" + facility.id);
    if (facility.nodes.size() > kMaxNodesPerFacility186)
      return detail::err186(
          "NodeCountOverCap",
          "id=" + facility.id +
              ":count=" + std::to_string(facility.nodes.size()));
    for (const Node186& node : facility.nodes) {
      if (!detail::valid_id186(node.id, kMaxNodeIdLength186))
        return detail::err186(
            "NodeIdInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength186 ||
          !detail::control_free186(node.name))
        return detail::err186(
            "NodeNameInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.service_readiness_share_milli_permille) ||
          !wide(node.scheduling_capacity_milli_units_day) ||
          !wide(node.net_resource_flow_milli_units_day) ||
          !wide(node.stored_dishes_milli_units) ||
          !wide(node.menu_capacity_milli_units) ||
          !wide(node.dish_stage_milli) ||
          !wide(node.scheduling_need_milli_units_day) ||
          !wide(node.staff_need_milli_hours_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err186(
            "NodeParameterInvalid",
            "facility=" + facility.id + ":node=" + node.id);
    }
    if (facility.links.size() > kMaxLinksPerFacility186)
      return detail::err186(
          "LinkCountOverCap",
          "id=" + facility.id + ":count=" +
              std::to_string(facility.links.size()));
    for (const Link186& link : facility.links) {
      if (!detail::valid_id186(link.id, kMaxNodeIdLength186))
        return detail::err186(
            "LinkIdInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength186 ||
          !detail::control_free186(link.name))
        return detail::err186(
            "LinkNameInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (!detail::valid_id186(link.from_node,
                               kMaxNodeIdLength186) ||
          !detail::valid_id186(link.to_node,
                               kMaxNodeIdLength186))
        return detail::err186(
            "LinkNodeInvalid",
            "facility=" + facility.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.leg_count_milli) ||
          !wide(link.diner_capacity_milli_persons) ||
          !wide(link.service_radius_milli_km) ||
          !wide(link.scheduling_loss_share_milli_permille) ||
          !wide(link.scheduling_flow_milli_units_day) ||
          !wide(link.scheduling_capacity_milli_units_day) ||
          !wide(link.scheduling_loss_milli_units_day))
        return detail::err186(
            "LinkParameterInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic186 {
  DiagnosticKind186 kind =
      DiagnosticKind186::ParameterOutOfRange;
  std::string entity;     // facility / node / link / facilities
  std::string subject;    // facility id (or facilities)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // facility row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic186 make_diagnostic186(
    DiagnosticKind186 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic186 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err186(diagnostic_kind_name186(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain186 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain186> facility_domains186(
    const Facility186& facility) {
  std::vector<ParamDomain186> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain186 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("catchment_span_milli_km", facility.catchment_span_milli_km,
      kMinServiceSpanMilliKm186, kMaxServiceSpanMilliKm186);
  add("floor_area_milli_m2", facility.floor_area_milli_m2,
      1, kMaxFloorAreaMilliM2186);
  add("operational_power_milli_kw", facility.operational_power_milli_kw,
      0, kMaxOperatingPowerMilliKw186);
  add("daily_diner_demand_milli_units",
      facility.daily_diner_demand_milli_units, 0,
      kMaxDailyDinerMilliUnits186);
  add("daily_service_capacity_milli_units",
      facility.daily_service_capacity_milli_units, 0,
      kMaxDailyDinerMilliUnits186);
  add("resource_inbound_milli_units_day",
      facility.resource_inbound_milli_units_day, 0,
      kMaxMenuClassMilliUnitsDay186);
  add("resource_outbound_milli_units_day",
      facility.resource_outbound_milli_units_day, 0, kMaxMenuClassMilliUnitsDay186);
  add("resource_losses_milli_units_day",
      facility.resource_losses_milli_units_day, 0,
      kMaxMenuClassMilliUnitsDay186);
  add("availability_share_milli_permille",
      facility.availability_share_milli_permille, 0,
      kMaxAvailabilityShareMilliPermille186);
  add("temperature_milli_c", facility.temperature_milli_c,
      kMinTemperatureMilliC186, kMaxTemperatureMilliC186);
  return domains;
}
inline std::vector<ParamDomain186> node_domains186(
    const Node186& node) {
  std::vector<ParamDomain186> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain186 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM186,
      kMaxCoordinateMilliM186);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM186,
      kMaxCoordinateMilliM186);
  add("service_readiness_share_milli_permille",
      node.service_readiness_share_milli_permille,
      kMinServiceReadinessShareMilliPermille186,
      kMaxServiceReadinessShareMilliPermille186);
  add("scheduling_capacity_milli_units_day", node.scheduling_capacity_milli_units_day,
      0, kMaxNodeLineCapacityMilliUnitsDay186);
  add("net_resource_flow_milli_units_day", node.net_resource_flow_milli_units_day,
      -kMaxNetResourceFlowMilliUnitsDay186, kMaxNetResourceFlowMilliUnitsDay186);
  add("stored_dishes_milli_units", node.stored_dishes_milli_units,
      0, kMaxStoredDishesMilliUnits186);
  add("menu_capacity_milli_units",
      node.menu_capacity_milli_units, 0,
      kMaxStoredDishesMilliUnits186);
  add("dish_stage_milli", node.dish_stage_milli, 0,
      kMaxDishStageMilli186);
  add("scheduling_need_milli_units_day",
      node.scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay186);
  add("staff_need_milli_hours_day",
      node.staff_need_milli_hours_day, 0,
      kMaxStaffNeedMilliHoursDay186);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC186, kMaxTemperatureMilliC186);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC186, kMaxTemperatureMilliC186);
  return domains;
}
inline std::vector<ParamDomain186> link_domains186(
    const Link186& link) {
  std::vector<ParamDomain186> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain186 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm186);
  add("leg_count_milli", link.leg_count_milli,
      kMinLegCountMilli186, kMaxLegCountMilli186);
  add("diner_capacity_milli_persons", link.diner_capacity_milli_persons, kMinDinerCapacityMilliPersons186,
      kMaxDinerCapacityMilliPersons186);
  add("service_radius_milli_km", link.service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm186);
  add("scheduling_loss_share_milli_permille",
      link.scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille186);
  add("scheduling_flow_milli_units_day", link.scheduling_flow_milli_units_day, 0,
      kMaxLinkHaulMilliUnitsDay186);
  add("scheduling_capacity_milli_units_day",
      link.scheduling_capacity_milli_units_day, 0,
      kMaxLinkHaulMilliUnitsDay186);
  add("scheduling_loss_milli_units_day", link.scheduling_loss_milli_units_day, 0,
      kMaxSchedulingLossMilliUnitsDay186);
  return domains;
}
// First facility_kind rule the facility breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string facility_kind_conflict186(
    const Facility186& facility, std::string* field) {
  const FacilityKindRange186 range =
      facility_kind_range186(facility.kind);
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
  std::string conflict = check("floor_area_milli_m2",
                               facility.floor_area_milli_m2,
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
inline std::string link_conflict186(
    const Facility186& facility, const Link186& link,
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
  if (link.kind == LinkKind186::GuestRoute &&
      facility.kind != FacilityKind186::CasualRestaurant &&
      facility.kind != FacilityKind186::FastFood &&
      facility.kind != FacilityKind186::Cafe &&
      facility.kind != FacilityKind186::FineDining)
    return conflict(
        "kind",
        std::string("kind=guest_route:facility_kind=") +
            facility_kind_name186(facility.kind) +
            ":expected=casual_restaurant_or_fast_food_or_"
            "cafe_or_fine_dining");
  if (link.channel_class == ChannelClass186::CateringStation &&
      facility.kind != FacilityKind186::Catering &&
      facility.kind != FacilityKind186::FastFood &&
      facility.kind != FacilityKind186::Cafe)
    return conflict(
        "channel_class",
        std::string("channel_class=catering_station:facility_kind=") +
            facility_kind_name186(facility.kind) +
            ":expected=catering_or_fast_food_or_"
            "cafe");
  if (facility.kind == FacilityKind186::Catering &&
      link.channel_class != ChannelClass186::CateringStation)
    return conflict(
        "channel_class",
        std::string("channel_class=") +
            channel_class_name186(link.channel_class) +
            ":facility_kind=catering:expected=catering_station");
  if (facility.kind == FacilityKind186::Bakery &&
      link.service_radius_milli_km >
          kMaxBakeryServiceRadiusMilliDm186)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=bakery:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxBakeryServiceRadiusMilliDm186));
  if (facility.kind == FacilityKind186::FoodTruck &&
      link.service_radius_milli_km >
          kMaxFoodTruckServiceRadiusMilliDm186)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=food_truck:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxFoodTruckServiceRadiusMilliDm186));
  if (facility.kind == FacilityKind186::Catering &&
      link.scheduling_loss_share_milli_permille >
          kMaxCateringSchedulingLossShareMilliPermille186)
    return conflict(
        "scheduling_loss_share_milli_permille",
        "facility_kind=catering:scheduling_loss_share_milli_permille=" +
            std::to_string(link.scheduling_loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxCateringSchedulingLossShareMilliPermille186));
  if (link.service_radius_milli_km >= 0 &&
      link.service_radius_milli_km <
          facility.catchment_span_milli_km &&
      facility.catchment_span_milli_km >=
          kMinServiceSpanMilliKm186 &&
      facility.catchment_span_milli_km <=
          kMaxServiceSpanMilliKm186)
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
  const Node186* from = facility.find_node(link.from_node);
  const Node186* to = facility.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind186::TastingRoute &&
        from->kind != NodeKind186::DiningHall &&
        to->kind != NodeKind186::DiningHall)
      return conflict(
          "kind",
          "kind=tasting_route:from_kind=" +
              std::string(node_kind_name186(from->kind)) +
              ":to_kind=" + node_kind_name186(to->kind) +
              ":expected=dining_hall_node_at_an_end");
    if (link.kind == LinkKind186::PrepRoute &&
        from->kind != NodeKind186::ServiceAisle &&
        from->kind != NodeKind186::KitchenLine &&
        to->kind != NodeKind186::ServiceAisle &&
        to->kind != NodeKind186::KitchenLine)
      return conflict(
          "kind",
          "kind=prep_route:from_kind=" +
              std::string(node_kind_name186(from->kind)) +
              ":to_kind=" + node_kind_name186(to->kind) +
              ":expected=service_aisle_or_kitchen_line_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored scheduling_loss disagrees with host_stand times
// scheduling-loss share; empty when it agrees within ten
// percent plus 1000 milli units/day.
inline std::string scheduling_loss_conflict186(
    const Link186& link, std::string* field) {
  const std::int64_t expected =
      expected_scheduling_loss186(link);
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
inline std::string link_signature186(
    const Link186& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name186(link.kind) + "|" +
         channel_class_name186(link.channel_class) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.leg_count_milli) + "|" +
         std::to_string(link.diner_capacity_milli_persons) + "|" +
         std::to_string(link.service_radius_milli_km) + "|" +
         std::to_string(link.scheduling_loss_share_milli_permille) + "|" +
         std::to_string(link.scheduling_flow_milli_units_day) + "|" +
         std::to_string(link.scheduling_capacity_milli_units_day) + "|" +
         std::to_string(link.scheduling_loss_milli_units_day);
}
}  // namespace detail

inline std::vector<Diagnostic186> diagnostics186(
    const State186& state) {
  std::vector<Diagnostic186> out;
  if (state.facilities.size() > state.capacity) {
    out.push_back(detail::make_diagnostic186(
        DiagnosticKind186::CapacityExceeded, "facilities",
        "facilities", "capacity", state.facilities.size(), 0,
        "facilities=" + std::to_string(state.facilities.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility186& facility = state.facilities[i];
    if (!seen_facilities.insert(facility.id).second) {
      out.push_back(detail::make_diagnostic186(
          DiagnosticKind186::DuplicateFacilityId, "facility",
          facility.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank186(facility.name)) {
      out.push_back(detail::make_diagnostic186(
          DiagnosticKind186::EmptyFacilityName, "facility",
          facility.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain186& domain :
         detail::facility_domains186(facility)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic186(
          DiagnosticKind186::ParameterOutOfRange, "facility",
          facility.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::facility_kind_conflict186(facility, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic186(
          DiagnosticKind186::FacilityKindConflict, "facility",
          facility.id, conflict_field, i, 0,
          std::string("facility_kind=") +
              facility_kind_name186(facility.kind) + ":" +
              conflict));
    }
    if (resource_residual186(facility) != 0) {
      out.push_back(detail::make_diagnostic186(
          DiagnosticKind186::ResourceImbalance, "facility",
          facility.id, "resource_inbound_milli_units_day", i, 0,
          "resource_inbound_milli_units_day=" +
              std::to_string(facility.resource_inbound_milli_units_day) +
              ":resource_outbound_milli_units_day=" +
              std::to_string(facility.resource_outbound_milli_units_day) +
              ":resource_losses_milli_units_day=" +
              std::to_string(
                  facility.resource_losses_milli_units_day) +
              ":residual=" +
              std::to_string(resource_residual186(facility)) +
              ":expected=supply_equals_resource_outbound_plus_losses"));
    }
    if (facility.daily_diner_demand_milli_units >
        facility.daily_service_capacity_milli_units) {
      out.push_back(detail::make_diagnostic186(
          DiagnosticKind186::CapacityExceeded, "facility",
          facility.id, "daily_service_capacity_milli_units", i, 0,
          "daily_diner_demand_milli_units=" +
              std::to_string(
                  facility.daily_diner_demand_milli_units) +
              ":daily_service_capacity_milli_units=" +
              std::to_string(
                  facility.daily_service_capacity_milli_units)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node186& node : facility.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node186& node = facility.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::DuplicateNodeId, "node",
            facility.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain186& domain :
           detail::node_domains186(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::ParameterOutOfRange, "node",
            facility.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree186(facility, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::IsolatedNode, "node", facility.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name186(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind186::PassCounter &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=pass_counter:degree=" +
                std::to_string(degree) +
                ":expected=pass_counter_degree_one"));
      } else if (node.kind == NodeKind186::HostStand &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=host_stand:degree=" +
                std::to_string(degree) +
                ":expected=scheduling_degree_at_least_two"));
      }
      // Net resource flow sign must agree with the node kind:
      // receiving_dock >= 0, serving_bank <= 0, passive
      // exactly 0, menu_bank either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind186::ReceivingDock &&
          node.kind != NodeKind186::ServingBank &&
          node.kind != NodeKind186::MenuBank;
      if ((node.kind == NodeKind186::ReceivingDock &&
           node.net_resource_flow_milli_units_day < 0) ||
          (node.kind == NodeKind186::ServingBank &&
           node.net_resource_flow_milli_units_day > 0) ||
          (passive && node.net_resource_flow_milli_units_day != 0)) {
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::TopologyConflict, "node",
            facility.id, node.id + ":net_resource_flow_milli_units_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name186(node.kind) +
                ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":expected=net_flow_sign_matches_kind"));
      }
      if (node.net_resource_flow_milli_units_day >
              node.scheduling_capacity_milli_units_day ||
          node.net_resource_flow_milli_units_day <
              -node.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::CapacityExceeded, "node",
            facility.id, node.id + ":scheduling_capacity_milli_units_day",
            i, s,
            "node=" + node.id + ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":scheduling_capacity_milli_units_day=" +
                std::to_string(node.scheduling_capacity_milli_units_day)));
      }
      if (node.kind != NodeKind186::MenuBank &&
          (node.stored_dishes_milli_units != 0 ||
           node.menu_capacity_milli_units != 0)) {
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::TopologyConflict, "node",
            facility.id, node.id + ":stored_dishes_milli_units",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name186(node.kind) +
                ":stored_dishes_milli_units=" +
                std::to_string(node.stored_dishes_milli_units) +
                ":menu_capacity_milli_units=" +
                std::to_string(
                    node.menu_capacity_milli_units) +
                ":expected=menu_bank_node_only"));
      }
      if (node.kind == NodeKind186::MenuBank &&
          node.net_resource_flow_milli_units_day != 0 &&
          node.menu_capacity_milli_units == 0) {
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::TopologyConflict, "node",
            facility.id, node.id + ":menu_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":kind=menu_bank:net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":menu_capacity_milli_units=0"
                ":expected=menu_capacity_for_net_flow"));
      }
      if (node.stored_dishes_milli_units >
          node.menu_capacity_milli_units) {
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::CapacityExceeded, "node",
            facility.id, node.id + ":menu_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":stored_dishes_milli_units=" +
                std::to_string(node.stored_dishes_milli_units) +
                ":menu_capacity_milli_units=" +
                std::to_string(
                    node.menu_capacity_milli_units)));
      }
      // MenuClass definition agreement, congestion,
      // menu_saturation and temperature window.
      const bool menu_bank =
          node.kind == NodeKind186::MenuBank;
      if ((menu_bank && node.menu_class == MenuClass186::Empty) ||
          (!menu_bank && node.menu_class != MenuClass186::Empty) ||
          (menu_bank &&
           (node.dish_stage_milli < 1000 ||
            node.scheduling_need_milli_units_day <= 0 ||
            node.staff_need_milli_hours_day <= 0)) ||
          (!menu_bank &&
           (node.dish_stage_milli != 0 ||
            node.scheduling_need_milli_units_day != 0 ||
            node.staff_need_milli_hours_day != 0))) {
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::TopologyConflict, "node",
            facility.id, node.id + ":menu_class", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name186(node.kind) +
                ":menu_class=" + menu_class_name186(node.menu_class) +
                ":dish_stage_milli=" +
                std::to_string(node.dish_stage_milli) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":staff_need_milli_hours_day=" +
                std::to_string(
                    node.staff_need_milli_hours_day) +
                ":expected=menu_class_definition_matches_kind"));
      }
      if (menu_bank && node.menu_class != MenuClass186::Empty &&
          node.scheduling_need_milli_units_day > 0 &&
          node.service_readiness_share_milli_permille <
              node.scheduling_need_milli_units_day *
                  kCongestionPerSchedulingNeed186) {
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::CongestionRisk, "node", facility.id,
            node.id + ":service_readiness_share_milli_permille", i, s,
            "node=" + node.id +
                ":menu_class=" + menu_class_name186(node.menu_class) +
                ":service_readiness_share_milli_permille=" +
                std::to_string(
                    node.service_readiness_share_milli_permille) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":expected=service_readiness_share_at_least_twenty_per_"
                "scheduling_need"));
      }
      // MenuSaturation: stored dishes above 900 permille
      // of menu capacity; chef_special menu_class and
      // catering facilities are exempt.
      if (menu_bank && node.menu_class != MenuClass186::Empty &&
          node.menu_class != MenuClass186::ChefSpecial &&
          facility.kind != FacilityKind186::Catering &&
          node.menu_capacity_milli_units > 0 &&
          node.stored_dishes_milli_units * 1000 >
              kMenuSaturationStoragePermille186 *
                  node.menu_capacity_milli_units) {
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::MenuSaturationRisk, "node", facility.id,
            node.id + ":stored_dishes_milli_units", i, s,
            "node=" + node.id +
                ":menu_class=" + menu_class_name186(node.menu_class) +
                ":stored_dishes_milli_units=" +
                std::to_string(node.stored_dishes_milli_units) +
                ":menu_capacity_milli_units=" +
                std::to_string(
                    node.menu_capacity_milli_units) +
                ":expected=stored_at_most_900_permille_of_"
                "menu_capacity_or_chef_special_or_"
                "catering_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (menu_bank && node.menu_class != MenuClass186::Empty &&
           (facility.temperature_milli_c <
                node.temp_min_milli_c ||
            facility.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::TemperatureConflict, "node",
            facility.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":menu_class=" + menu_class_name186(node.menu_class) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":facility_temperature_milli_c=" +
                std::to_string(facility.temperature_milli_c) +
                ":expected=ambient_inside_menu_class_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link186& link = facility.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::DuplicateLink, "link",
            facility.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature186(link))
               .second) {
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::DuplicateLink, "link",
            facility.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain186& domain :
           detail::link_domains186(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::ParameterOutOfRange, "link",
            facility.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict186(facility, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::TopologyConflict, "link",
            facility.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::scheduling_loss_conflict186(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::SchedulingLossConflict, "link",
            facility.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.scheduling_flow_milli_units_day >
          link.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::CapacityExceeded, "link",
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
        out.push_back(detail::make_diagnostic186(
            DiagnosticKind186::DanglingNode, "link",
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
    const std::size_t components = component_count186(facility);
    if (components > 1) {
      out.push_back(detail::make_diagnostic186(
          DiagnosticKind186::DisconnectedComponent, "facility",
          facility.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (facility.nodes.size() > state.max_nodes_per_facility) {
      out.push_back(detail::make_diagnostic186(
          DiagnosticKind186::CapacityExceeded, "facility",
          facility.id, "nodes", i, facility.nodes.size(),
          "nodes=" + std::to_string(facility.nodes.size()) +
              ":max_nodes_per_facility=" +
              std::to_string(state.max_nodes_per_facility)));
    }
    if (facility.links.size() >
        state.max_links_per_facility) {
      out.push_back(detail::make_diagnostic186(
          DiagnosticKind186::CapacityExceeded, "facility",
          facility.id, "links", i, facility.links.size(),
          "links=" +
              std::to_string(facility.links.size()) +
              ":max_links_per_facility=" +
              std::to_string(state.max_links_per_facility)));
    }
    const std::int64_t total = total_length186(facility);
    if (total > state.max_total_length_per_facility) {
      out.push_back(detail::make_diagnostic186(
          DiagnosticKind186::CapacityExceeded, "facility",
          facility.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_facility=" +
              std::to_string(state.max_total_length_per_facility)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count186(const State186& state) {
  return diagnostics186(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, facility_kind conflict, host_stand imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason186(
    const State186& state, const std::string& facility_id) {
  std::size_t rows = 0;
  for (const Facility186& row : state.facilities)
    if (row.id == facility_id) ++rows;
  if (rows > 1) return "DuplicateFacilityId";
  for (const Diagnostic186& diagnostic :
       diagnostics186(state)) {
    if (diagnostic.subject != facility_id) continue;
    if (diagnostic.kind == DiagnosticKind186::EmptyFacilityName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind186::DuplicateFacilityId)
      continue;
    return diagnostic_kind_name186(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct FacilityEvaluation186 {
  std::string facility_id;
  bool known = false;
  bool withheld = true;
  FacilityKind186 kind = FacilityKind186::CasualRestaurant;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t scheduling_count = 0;
  std::size_t receiving_dock_count = 0;
  std::size_t serving_bank_count = 0;
  std::size_t menu_bank_count = 0;
  std::int64_t total_net_resource_flow_milli_units_day = 0;
  std::int64_t total_stored_dishes_milli_units = 0;
  std::int64_t total_menu_capacity_milli_units = 0;
  std::int64_t case_fill_permille = 0;
  std::int64_t mean_dish_stage_milli = 0;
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

inline FacilityEvaluation186 evaluate_facility186(
    const State186& state, const std::string& facility_id) {
  FacilityEvaluation186 evaluation;
  evaluation.facility_id = facility_id;
  const Facility186* facility = state.find_facility(facility_id);
  if (facility == nullptr) {
    evaluation.status = detail::err186(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=UnknownFacility");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = facility->kind;
  evaluation.node_count = distinct_nodes186(*facility).size();
  evaluation.link_count =
      distinct_links186(*facility).size();
  evaluation.component_count = component_count186(*facility);
  evaluation.scheduling_count =
      node_kind_count186(*facility, NodeKind186::HostStand);
  evaluation.receiving_dock_count =
      node_kind_count186(*facility, NodeKind186::ReceivingDock);
  evaluation.serving_bank_count =
      node_kind_count186(*facility, NodeKind186::ServingBank);
  evaluation.menu_bank_count =
      node_kind_count186(*facility, NodeKind186::MenuBank);
  for (const Node186* node : distinct_nodes186(*facility)) {
    evaluation.total_net_resource_flow_milli_units_day +=
        node->net_resource_flow_milli_units_day;
    evaluation.total_stored_dishes_milli_units +=
        node->stored_dishes_milli_units;
    evaluation.total_menu_capacity_milli_units +=
        node->menu_capacity_milli_units;
  }
  if (evaluation.total_menu_capacity_milli_units > 0)
    evaluation.case_fill_permille =
        evaluation.total_stored_dishes_milli_units * 1000 /
        evaluation.total_menu_capacity_milli_units;
  evaluation.mean_dish_stage_milli =
      mean_dish_stage186(*facility);
  evaluation.total_scheduling_need_milli_units_day =
      total_scheduling_need186(*facility);
  evaluation.mean_staff_need_milli_hours_day =
      mean_staff_need186(*facility);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count186(*facility);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count186(*facility);
  evaluation.distinct_channel_class_count =
      distinct_channel_class_count186(*facility);
  evaluation.total_length_milli_km = total_length186(*facility);
  evaluation.total_link_scheduling_flow_milli_units_day =
      total_link_scheduling_flow186(*facility);
  evaluation.total_link_scheduling_capacity_milli_units_day =
      total_link_scheduling_capacity186(*facility);
  evaluation.mean_service_radius_milli_km =
      mean_service_radius186(*facility);
  evaluation.mean_leg_count_milli =
      mean_leg_count186(*facility);
  evaluation.resource_residual_milli_units_day =
      resource_residual186(*facility);
  evaluation.demand_ratio_permille =
      demand_ratio_permille186(*facility);
  evaluation.connectivity_permille =
      connectivity_permille186(*facility);
  evaluation.health_permille = health_permille186(*facility);
  const std::string reason =
      detail::withheld_reason186(state, facility_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err186(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct FacilityRow186 {
  std::string facility_id;
  std::string name;
  std::string kind;
  std::int64_t floor_area_milli_m2 = 0;
  std::int64_t operational_power_milli_kw = 0;
  std::int64_t daily_diner_demand_milli_units = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t serving_bank_count = 0;
  std::int64_t mean_dish_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<FacilityRow186> facility_rows186(
    const State186& state) {
  const std::vector<Diagnostic186> diagnostics =
      diagnostics186(state);
  std::vector<FacilityRow186> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility186& facility = state.facilities[i];
    FacilityRow186 row;
    row.facility_id = facility.id;
    row.name = facility.name;
    row.kind = facility_kind_name186(facility.kind);
    row.floor_area_milli_m2 = facility.floor_area_milli_m2;
    row.operational_power_milli_kw = facility.operational_power_milli_kw;
    row.daily_diner_demand_milli_units =
        facility.daily_diner_demand_milli_units;
    row.node_count = distinct_nodes186(facility).size();
    row.link_count = distinct_links186(facility).size();
    row.serving_bank_count =
        node_kind_count186(facility, NodeKind186::ServingBank);
    row.mean_dish_stage_milli =
        mean_dish_stage186(facility);
    row.connectivity_permille =
        connectivity_permille186(facility);
    row.demand_ratio_permille =
        demand_ratio_permille186(facility);
    row.status = "ok";
    for (const Diagnostic186& diagnostic : diagnostics) {
      if (diagnostic.subject == facility.id &&
          diagnostic.index == i &&
          diagnostic.entity != "facilities") {
        row.status = diagnostic_kind_name186(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(facility.id).second && row.status == "ok")
      row.status = "DuplicateFacilityId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow186 {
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

inline std::vector<LinkRow186> link_rows186(
    const State186& state) {
  const std::vector<Diagnostic186> diagnostics =
      diagnostics186(state);
  std::vector<LinkRow186> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility186& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link186& link = facility.links[s];
      LinkRow186 row;
      row.facility_id = facility.id;
      row.link_id = link.id;
      row.kind = link_kind_name186(link.kind);
      row.channel_class = channel_class_name186(link.channel_class);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.service_radius_milli_km = link.service_radius_milli_km;
      row.scheduling_flow_milli_units_day = link.scheduling_flow_milli_units_day;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic186& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name186(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow186 {
  std::string facility_id;
  std::string node_id;
  std::string kind;
  std::string menu_class;
  std::int64_t dish_stage_milli = 0;
  std::int64_t service_readiness_share_milli_permille = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t staff_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow186> node_rows186(
    const State186& state) {
  const std::vector<Diagnostic186> diagnostics =
      diagnostics186(state);
  std::vector<NodeRow186> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility186& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node186& node = facility.nodes[s];
      NodeRow186 row;
      row.facility_id = facility.id;
      row.node_id = node.id;
      row.kind = node_kind_name186(node.kind);
      row.menu_class = menu_class_name186(node.menu_class);
      row.dish_stage_milli = node.dish_stage_milli;
      row.service_readiness_share_milli_permille =
          node.service_readiness_share_milli_permille;
      row.scheduling_need_milli_units_day =
          node.scheduling_need_milli_units_day;
      row.staff_need_milli_hours_day =
          node.staff_need_milli_hours_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic186& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name186(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary186 {
  std::size_t facility_count = 0;
  std::size_t distinct_facility_count = 0;
  std::size_t node_count = 0;     // distinct facilities/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct facilities (a
  // withheld facility still contributes its authored
  // numbers here, as in road167; the per-facility
  // evaluation is what withholds).
  std::int64_t total_daily_diner_demand_milli_units = 0;
  std::int64_t mean_daily_diner_demand_milli_units = 0;
  std::int64_t total_floor_area_milli_m2 = 0;
  std::int64_t mean_floor_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_resource_outbound_milli_units_day = 0;
  std::int64_t total_resource_inbound_milli_units_day = 0;
  std::int64_t total_resource_losses_milli_units_day = 0;
  std::int64_t total_stored_dishes_milli_units = 0;
  std::int64_t total_menu_capacity_milli_units = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t serving_bank_count = 0;
  std::size_t menu_bank_count = 0;
  std::int64_t mean_dish_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::size_t withheld_facility_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t facility_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary186 summary186(const State186& state) {
  Summary186 summary;
  summary.facility_count = state.facilities.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t dish_stage_sum = 0;
  std::set<std::string> seen;
  for (const Facility186& facility : state.facilities) {
    if (!seen.insert(facility.id).second) continue;
    ++summary.distinct_facility_count;
    summary.node_count += distinct_nodes186(facility).size();
    summary.link_count +=
        distinct_links186(facility).size();
    summary.total_daily_diner_demand_milli_units +=
        facility.daily_diner_demand_milli_units;
    summary.total_floor_area_milli_m2 +=
        facility.floor_area_milli_m2;
    summary.total_length_milli_km += total_length186(facility);
    summary.total_resource_outbound_milli_units_day +=
        facility.resource_outbound_milli_units_day;
    summary.total_resource_inbound_milli_units_day +=
        facility.resource_inbound_milli_units_day;
    summary.total_resource_losses_milli_units_day +=
        facility.resource_losses_milli_units_day;
    for (const Node186* node : distinct_nodes186(facility)) {
      summary.total_stored_dishes_milli_units +=
          node->stored_dishes_milli_units;
      summary.total_menu_capacity_milli_units +=
          node->menu_capacity_milli_units;
    }
    temperature_sum += facility.temperature_milli_c;
    connectivity_sum += connectivity_permille186(facility);
    summary.serving_bank_count +=
        node_kind_count186(facility, NodeKind186::ServingBank);
    summary.menu_bank_count +=
        node_kind_count186(facility, NodeKind186::MenuBank);
    summary.total_scheduling_need_milli_units_day +=
        total_scheduling_need186(facility);
    for (const Node186* node : distinct_nodes186(facility))
      if (node->kind == NodeKind186::MenuBank)
        dish_stage_sum += node->dish_stage_milli;
    if (evaluate_facility186(state, facility.id).withheld)
      ++summary.withheld_facility_count;
  }
  if (summary.distinct_facility_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_facility_count);
    summary.mean_daily_diner_demand_milli_units =
        summary.total_daily_diner_demand_milli_units / distinct;
    summary.mean_floor_area_milli_m2 =
        summary.total_floor_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.menu_bank_count > 0)
    summary.mean_dish_stage_milli =
        dish_stage_sum /
        static_cast<std::int64_t>(summary.menu_bank_count);
  const std::vector<Diagnostic186> diagnostics =
      diagnostics186(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic186& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind186::CapacityExceeded)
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
// on its ingredient_route link (ParameterOutOfRange);
// windowless_fast_food authors a availability
// share under the fast_food window
// (FacilityKindConflict); imbalanced_casual_restaurant
// authors resource inbound above resource outbound
// plus resource losses (ResourceImbalance);
// dangling_casual_restaurant authors a handover_route link
// into a node that does not
// exist (DanglingNode); disconnected_casual_restaurant
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_banquet_hall row stands last
// (DuplicateFacilityId). north_banquet_hall,
// coastal_casual_restaurant, harbor_fast_food,
// river_cafe and catering_site are clean.
// Known total daily diner demand 380000000
// milli units, mean daily diner demand 38000000,
// total floor area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct facilities; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the availability share
// into the fast_food window, rebalances
// resource outbound to resource inbound minus resource losses
// losses, repoints the dangling handover_route at
// the receiving_dock node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten facilities, 60 nodes, 51 links,
// total length 219001 milli km, total
// resource outbound 390000000 milli units per day,
// mean connectivity 856 permille.
inline State186 make_demo_state186() {
  State186 state;
  state.capacity = 64;
  state.max_nodes_per_facility = 128;
  state.max_links_per_facility = 256;
  state.max_total_length_per_facility = 100000000;

  // Standard six-node / five-link facility:
  // receiving_dock, kitchen_line, dining_hall,
  // serving_bank, menu_bank (signature_dish menu_class,
  // stored dish stage),
  // menu_bank and pass_counter nodes; ingredient_route,
  // tasting_route, guest_route (ingredient_route outside
  // guest_route facility kinds), connector and
  // handover_route links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, FacilityKind186 kind,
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
    Facility186 facility = make_facility186(
        id, id, kind, catchment_span, area, operational_power, demand,
        capacity, inbound, resource_outbound, resource_losses, availability_window,
        temperature);
    const bool guest_route_ok =
        kind == FacilityKind186::CasualRestaurant ||
        kind == FacilityKind186::FastFood ||
        kind == FacilityKind186::Cafe ||
        kind == FacilityKind186::FineDining;
    const bool catering = kind == FacilityKind186::Catering;
    const std::int64_t share = catering ? 10000 : 20000;
    const std::int64_t scheduling_loss = 1000000 * share / 1000000;
    const ChannelClass186 main_channel_class =
        catering ? ChannelClass186::CateringStation
             : (kind == FacilityKind186::BanquetHall
                    ? ChannelClass186::PrepVan
                    : ChannelClass186::SupplyTruck);
    const ChannelClass186 connector_channel_class =
        catering ? ChannelClass186::CateringStation : ChannelClass186::PrepVan;
    facility.nodes.push_back(make_node186(
        "receiving_dock_node", "ReceivingDock", NodeKind186::ReceivingDock,
        -12000000, 0, catchment_span, 5000000, 4000000));
    facility.nodes.push_back(make_node186(
        "kitchen_line_node", "KitchenLine", NodeKind186::KitchenLine,
        -4000000, 0, catchment_span, 6000000, 0));
    facility.nodes.push_back(make_node186(
        "dining_hall_node", "DiningHall",
        NodeKind186::DiningHall, 0, 0, catchment_span, 4000000, 0));
    facility.nodes.push_back(make_node186(
        "serving_bank", "ServingBank", NodeKind186::ServingBank, 6000000, 0,
        catchment_span, 3000000, -2500000));
    facility.nodes.push_back(make_node186(
        "menu_bank_node", "MenuBank", NodeKind186::MenuBank,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    facility.nodes.push_back(make_node186(
        "pass_counter_node", "PassCounter", NodeKind186::PassCounter, 10000000,
        0, catchment_span, 1000000, 0));
    facility.links.push_back(make_link186(
        "inbound_ingredients", "Inbound tasting route", LinkKind186::IngredientRoute,
        main_channel_class, "receiving_dock_node", "kitchen_line_node", 12000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link186(
        "tasting_route", "Access link",
        LinkKind186::TastingRoute,
        catering ? ChannelClass186::CateringStation : ChannelClass186::GuestShuttle,
        "kitchen_line_node", "dining_hall_node", 2000, 2000, 70000, catchment_span,
        share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link186(
        "serving_bank_feed", "ServingBank feed",
        guest_route_ok ? LinkKind186::GuestRoute : LinkKind186::IngredientRoute,
        main_channel_class, "dining_hall_node", "serving_bank", 5000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link186(
        "menu_bank_tie", "MenuBank connector", LinkKind186::Connector,
        connector_channel_class, "kitchen_line_node", "menu_bank_node", 3000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link186(
        "pass_counter_handover_route", "PassCounter handover_route link", LinkKind186::HandoverRoute,
        catering ? ChannelClass186::CateringStation
             : (kind == FacilityKind186::BanquetHall
                    ? ChannelClass186::MobileKitchen
                    : ChannelClass186::SupplyTruck),
        "serving_bank", "pass_counter_node", 1000, 2000, 70000, catchment_span,
        share, 1000000, 2000000, scheduling_loss));
    return facility;
  };

  Facility186 north = standard(
      "north_banquet_hall", FacilityKind186::BanquetHall, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Facility186 city = standard(
      "coastal_casual_restaurant", FacilityKind186::CasualRestaurant, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Facility186 harbor = standard(
      "harbor_fast_food", FacilityKind186::FastFood, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Facility186 river = standard(
      "river_cafe", FacilityKind186::Cafe, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Facility186 catering_site = standard(
      "catering_site", FacilityKind186::Catering, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Facility186 broken = standard(
      "broken_main", FacilityKind186::CasualRestaurant, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Facility186 windowless = standard(
      "windowless_fast_food", FacilityKind186::FastFood, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Facility186 imbalanced = standard(
      "imbalanced_casual_restaurant", FacilityKind186::CasualRestaurant,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Facility186 dangling = standard(
      "dangling_casual_restaurant", FacilityKind186::CasualRestaurant,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link186(
      "ghost_handover_route", "Ghost handover_route link", LinkKind186::HandoverRoute,
      ChannelClass186::SupplyTruck, "kitchen_line_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Facility186 split = standard(
      "disconnected_casual_restaurant", FacilityKind186::CasualRestaurant,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: receiving_dock/kitchen_line/dining_hall and
  // serving_bank/menu_bank/pass_counter (the
  // dangling facility carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "serving_bank";
  split.links[2].to_node = "menu_bank_node";
  split.links[3].from_node = "menu_bank_node";
  split.links[3].to_node = "pass_counter_node";

  state.facilities.push_back(north);
  state.facilities.push_back(city);
  state.facilities.push_back(harbor);
  state.facilities.push_back(river);
  state.facilities.push_back(catering_site);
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
inline bool safe_byte186(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text186(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte186(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text186(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte186(static_cast<unsigned char>(c)))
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
    if (safe_byte186(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines186(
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
inline std::vector<std::string> split_fields186(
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
inline bool field_value186(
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
inline bool parse_u64_186(const std::string& text,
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
inline bool parse_i64_186(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_186(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag186(const std::string& text, bool* out) {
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
inline std::string malformed186(const std::string& where) {
  return err186("Malformed", where);
}
inline bool facility_kind_from186(const std::string& name,
                             FacilityKind186* out) {
  const FacilityKind186 all[] = {
      FacilityKind186::BanquetHall,   FacilityKind186::CasualRestaurant,
      FacilityKind186::FastFood, FacilityKind186::Cafe,
      FacilityKind186::Bakery,     FacilityKind186::Catering,
      FacilityKind186::FineDining,    FacilityKind186::FoodTruck};
  for (FacilityKind186 value : all)
    if (name == facility_kind_name186(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from186(const std::string& name,
                              NodeKind186* out) {
  const NodeKind186 all[] = {
      NodeKind186::HostStand,    NodeKind186::PassCounter,
      NodeKind186::DiningHall,      NodeKind186::ServiceAisle,
      NodeKind186::KitchenLine, NodeKind186::ReceivingDock,
      NodeKind186::ServingBank,      NodeKind186::MenuBank};
  for (NodeKind186 value : all)
    if (name == node_kind_name186(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from186(const std::string& name,
                                 LinkKind186* out) {
  const LinkKind186 all[] = {
      LinkKind186::IngredientRoute, LinkKind186::GuestRoute,
      LinkKind186::Connector, LinkKind186::TastingRoute,
      LinkKind186::PrepRoute,   LinkKind186::HandoverRoute};
  for (LinkKind186 value : all)
    if (name == link_kind_name186(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool channel_class_from186(const std::string& name,
                            ChannelClass186* out) {
  const ChannelClass186 all[] = {
      ChannelClass186::SupplyTruck, ChannelClass186::GuestShuttle,
      ChannelClass186::PrepVan,  ChannelClass186::MobileKitchen,
      ChannelClass186::CateringStation,    ChannelClass186::OnlineOrdering};
  for (ChannelClass186 value : all)
    if (name == channel_class_name186(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool menu_class_from186(const std::string& name,
                         MenuClass186* out) {
  const MenuClass186 all[] = {
      MenuClass186::Empty,   MenuClass186::SignatureDish,
      MenuClass186::ChefSpecial,     MenuClass186::FamilyPlatter,
      MenuClass186::MemberMenu,  MenuClass186::SeasonalDish,
      MenuClass186::ValueDish, MenuClass186::ReserveDish};
  for (MenuClass186 value : all)
    if (name == menu_class_name186(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link186(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed186(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_186(link.substr(prefix.size()), &parsed)) {
    *error = malformed186(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed186(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize186(const State186& state) {
  std::string out = "weftforge-food186 1\n";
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
  for (const Facility186& facility : state.facilities) {
    out += "facility id=" + facility.id;
    out += " name=" + detail::encode_text186(facility.name);
    out += " facility_kind=";
    out += facility_kind_name186(facility.kind);
    out += " catchment_span_milli_km=" +
           std::to_string(facility.catchment_span_milli_km);
    out += " floor_area_milli_m2=" +
           std::to_string(facility.floor_area_milli_m2);
    out += " operational_power_milli_kw=" +
           std::to_string(facility.operational_power_milli_kw);
    out += " daily_diner_demand_milli_units=" +
           std::to_string(facility.daily_diner_demand_milli_units);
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
    for (const Node186& node : facility.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text186(node.name);
      out += " kind=";
      out += node_kind_name186(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " service_readiness_share_milli_permille=" +
             std::to_string(node.service_readiness_share_milli_permille);
      out += " scheduling_capacity_milli_units_day=" +
             std::to_string(node.scheduling_capacity_milli_units_day);
      out += " net_resource_flow_milli_units_day=" +
             std::to_string(node.net_resource_flow_milli_units_day);
      out += " stored_dishes_milli_units=" +
             std::to_string(node.stored_dishes_milli_units);
      out += " menu_capacity_milli_units=" +
             std::to_string(node.menu_capacity_milli_units);
      out += " menu_class=";
      out += menu_class_name186(node.menu_class);
      out += " dish_stage_milli=" +
             std::to_string(node.dish_stage_milli);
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
    for (const Link186& link : facility.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text186(link.name);
      out += " kind=";
      out += link_kind_name186(link.kind);
      out += " channel_class=";
      out += channel_class_name186(link.channel_class);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " leg_count_milli=" +
             std::to_string(link.leg_count_milli);
      out += " diner_capacity_milli_persons=" +
             std::to_string(link.diner_capacity_milli_persons);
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
inline std::string deserialize186(const std::string& text,
                                  State186* target) {
  if (target == nullptr)
    return detail::err186("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines186(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-food186 1")
    return detail::malformed186("header");
  State186 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields186(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value186(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value186(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value186(fields, 3,
                                "max_nodes_per_facility",
                                &max_nodes) ||
        !detail::field_value186(fields, 4,
                                "max_links_per_facility",
                                &max_links) ||
        !detail::field_value186(
            fields, 5, "max_total_length_per_facility",
            &max_length))
      return detail::malformed186("settings");
    bool authored_only = false;
    if (!detail::parse_flag186(authored, &authored_only))
      return detail::malformed186("settings_authored_only");
    if (!authored_only)
      return detail::err186("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_186(capacity, &parsed) ||
        parsed > kMaxFacilitys186)
      return detail::malformed186("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_186(max_nodes, &parsed) ||
        parsed > kMaxNodesPerFacility186)
      return detail::malformed186("settings_max_nodes");
    candidate.max_nodes_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_186(max_links, &parsed) ||
        parsed > kMaxLinksPerFacility186)
      return detail::malformed186("settings_max_links");
    candidate.max_links_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_186(
            max_length, &candidate.max_total_length_per_facility))
      return detail::malformed186("settings_max_length");
  }
  std::size_t facility_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link186(next(), "facilities",
                                     kMaxFacilitys186,
                                     &facility_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < facility_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields186(next());
    if (fields.size() != 16 || fields[0] != "facility")
      return detail::malformed186("facility_shape");
    Facility186 facility;
    std::string value;
    if (!detail::field_value186(fields, 1, "id", &facility.id))
      return detail::malformed186("facility_id_field");
    if (!detail::field_value186(fields, 2, "name", &value) ||
        !detail::decode_text186(value, &facility.name))
      return detail::malformed186("facility_name_escape");
    if (!detail::field_value186(fields, 3, "facility_kind",
                                &value) ||
        !detail::facility_kind_from186(value, &facility.kind))
      return detail::malformed186("facility_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value186(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_186(value, out);
    };
    if (!number(4, "catchment_span_milli_km",
                &facility.catchment_span_milli_km))
      return detail::malformed186("facility_catchment_span");
    if (!number(5, "floor_area_milli_m2",
                &facility.floor_area_milli_m2))
      return detail::malformed186("facility_floor_area");
    if (!number(6, "operational_power_milli_kw",
                &facility.operational_power_milli_kw))
      return detail::malformed186("facility_annual_operational_power");
    if (!number(7, "daily_diner_demand_milli_units",
                &facility.daily_diner_demand_milli_units))
      return detail::malformed186("facility_daily_diner_demand");
    if (!number(8, "daily_service_capacity_milli_units",
                &facility.daily_service_capacity_milli_units))
      return detail::malformed186("facility_daily_service_capacity");
    if (!number(9, "resource_inbound_milli_units_day",
                &facility.resource_inbound_milli_units_day))
      return detail::malformed186("facility_resource_inbound");
    if (!number(10, "resource_outbound_milli_units_day",
                &facility.resource_outbound_milli_units_day))
      return detail::malformed186("facility_resource_outbound");
    if (!number(11, "resource_losses_milli_units_day",
                &facility.resource_losses_milli_units_day))
      return detail::malformed186("facility_resource_losses");
    if (!number(12, "availability_share_milli_permille",
                &facility.availability_share_milli_permille))
      return detail::malformed186("facility_availability_share");
    if (!number(13, "temperature_milli_c",
                &facility.temperature_milli_c))
      return detail::malformed186("facility_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value186(fields, 14, "nodes", &value) ||
        !detail::parse_u64_186(value, &node_count) ||
        node_count > kMaxNodesPerFacility186)
      return detail::malformed186("facility_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value186(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_186(value, &link_count) ||
        link_count > kMaxLinksPerFacility186)
      return detail::malformed186("facility_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields186(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed186("node_shape");
      Node186 node;
      if (!detail::field_value186(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed186("node_id_field");
      if (!detail::field_value186(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text186(value, &node.name))
        return detail::malformed186("node_name_escape");
      if (!detail::field_value186(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from186(value, &node.kind))
        return detail::malformed186("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value186(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_186(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed186("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed186("node_y");
      if (!node_number(6, "service_readiness_share_milli_permille",
                       &node.service_readiness_share_milli_permille))
        return detail::malformed186("node_service_readiness_share");
      if (!node_number(7, "scheduling_capacity_milli_units_day",
                       &node.scheduling_capacity_milli_units_day))
        return detail::malformed186("node_scheduling_capacity");
      if (!node_number(8, "net_resource_flow_milli_units_day",
                       &node.net_resource_flow_milli_units_day))
        return detail::malformed186("node_net_flow");
      if (!node_number(9, "stored_dishes_milli_units",
                       &node.stored_dishes_milli_units))
        return detail::malformed186("node_stored_dishes");
      if (!node_number(10, "menu_capacity_milli_units",
                       &node.menu_capacity_milli_units))
        return detail::malformed186("node_menu_capacity");
      if (!detail::field_value186(node_fields, 11, "menu_class",
                                  &value) ||
          !detail::menu_class_from186(value, &node.menu_class))
        return detail::malformed186("node_menu_class");
      if (!node_number(12, "dish_stage_milli",
                       &node.dish_stage_milli))
        return detail::malformed186("node_dish_stage");
      if (!node_number(13, "scheduling_need_milli_units_day",
                       &node.scheduling_need_milli_units_day))
        return detail::malformed186("node_scheduling_need");
      if (!node_number(14, "staff_need_milli_hours_day",
                       &node.staff_need_milli_hours_day))
        return detail::malformed186("node_staff_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed186("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed186("node_temp_max");
      facility.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields186(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed186("link_shape");
      Link186 link;
      if (!detail::field_value186(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed186("link_id_field");
      if (!detail::field_value186(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text186(value, &link.name))
        return detail::malformed186("link_name_escape");
      if (!detail::field_value186(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from186(value, &link.kind))
        return detail::malformed186("link_kind");
      if (!detail::field_value186(link_fields, 4, "channel_class",
                                  &value) ||
          !detail::channel_class_from186(value, &link.channel_class))
        return detail::malformed186("link_channel_class");
      if (!detail::field_value186(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed186("link_from_node_field");
      if (!detail::field_value186(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed186("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value186(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_186(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed186("link_length");
      if (!link_number(8, "leg_count_milli",
                          &link.leg_count_milli))
        return detail::malformed186("link_leg_count");
      if (!link_number(9, "diner_capacity_milli_persons",
                          &link.diner_capacity_milli_persons))
        return detail::malformed186("link_section");
      if (!link_number(10, "service_radius_milli_km",
                          &link.service_radius_milli_km))
        return detail::malformed186("link_pressure_rating");
      if (!link_number(11, "scheduling_loss_share_milli_permille",
                          &link.scheduling_loss_share_milli_permille))
        return detail::malformed186("link_scheduling_loss_share");
      if (!link_number(12, "scheduling_flow_milli_units_day",
                          &link.scheduling_flow_milli_units_day))
        return detail::malformed186("link_flow");
      if (!link_number(13, "scheduling_capacity_milli_units_day",
                          &link.scheduling_capacity_milli_units_day))
        return detail::malformed186("link_scheduling_capacity");
      if (!link_number(14, "scheduling_loss_milli_units_day",
                          &link.scheduling_loss_milli_units_day))
        return detail::malformed186("link_scheduling_loss");
      facility.links.push_back(link);
    }
    candidate.facilities.push_back(facility);
  }
  if (next() != "end") return detail::malformed186("missing_end");
  if (at != links.size()) return detail::malformed186("trailing");
  const std::string error = validate_state186(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity186(
    const Diagnostic186& diagnostic) {
  return std::string(diagnostic_kind_name186(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit186(State186* state,
                             State186 candidate) {
  const std::string error = validate_state186(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic186& diagnostic : diagnostics186(*state))
    ++before[diagnostic_identity186(diagnostic)];
  for (const Diagnostic186& diagnostic :
       diagnostics186(candidate)) {
    const std::string identity =
        diagnostic_identity186(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err186("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Facility186* mutable_facility186(State186* state,
                                      const std::string& id) {
  for (Facility186& facility : state->facilities)
    if (facility.id == id) return &facility;
  return nullptr;
}
inline Node186* mutable_node186(Facility186* facility,
                                const std::string& node_id) {
  for (Node186& node : facility->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link186* mutable_link186(
    Facility186* facility, const std::string& link_id) {
  for (Link186& link : facility->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string facility_unknown186(const std::string& id) {
  return err186("FacilityUnknown", "facility=" + id);
}
inline std::string node_unknown186(const std::string& id,
                                   const std::string& node_id) {
  return err186("NodeUnknown",
                "facility=" + id + ":node=" + node_id);
}
inline std::string link_unknown186(
    const std::string& id, const std::string& link_id) {
  return err186("LinkUnknown",
                "facility=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_facility186(State186* state,
                                  const Facility186& facility) {
  if (state == nullptr)
    return detail::err186("NullTarget", "add_facility");
  State186 candidate = *state;
  candidate.facilities.push_back(facility);
  return detail::commit186(state, std::move(candidate));
}

inline std::string remove_facility186(State186* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err186("NullTarget", "remove_facility");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown186(id);
  State186 candidate = *state;
  candidate.facilities.erase(
      std::remove_if(candidate.facilities.begin(),
                     candidate.facilities.end(),
                     [&id](const Facility186& facility) {
                       return facility.id == id;
                     }),
      candidate.facilities.end());
  return detail::commit186(state, std::move(candidate));
}

inline std::string rename_facility_id186(
    State186* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err186("NullTarget", "rename_facility_id");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown186(id);
  State186 candidate = *state;
  detail::mutable_facility186(&candidate, id)->id = new_id;
  return detail::commit186(state, std::move(candidate));
}

inline std::string set_facility_name186(State186* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err186("NullTarget", "set_facility_name");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown186(id);
  State186 candidate = *state;
  detail::mutable_facility186(&candidate, id)->name = name;
  return detail::commit186(state, std::move(candidate));
}

// Facility kind and every facility parameter atomically,
// so no intermediate FacilityKindConflict or
// ResourceImbalance is created.
inline std::string set_facility_params186(
    State186* state, const std::string& id, FacilityKind186 kind,
    std::int64_t catchment_span_milli_km,
    std::int64_t floor_area_milli_m2,
    std::int64_t operational_power_milli_kw,
    std::int64_t daily_diner_demand_milli_units,
    std::int64_t daily_service_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err186("NullTarget", "set_facility_params");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown186(id);
  State186 candidate = *state;
  Facility186* facility = detail::mutable_facility186(&candidate, id);
  facility->kind = kind;
  facility->catchment_span_milli_km = catchment_span_milli_km;
  facility->floor_area_milli_m2 = floor_area_milli_m2;
  facility->operational_power_milli_kw = operational_power_milli_kw;
  facility->daily_diner_demand_milli_units =
      daily_diner_demand_milli_units;
  facility->daily_service_capacity_milli_units =
      daily_service_capacity_milli_units;
  facility->resource_inbound_milli_units_day = resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day = resource_outbound_milli_units_day;
  facility->resource_losses_milli_units_day =
      resource_losses_milli_units_day;
  facility->availability_share_milli_permille =
      availability_share_milli_permille;
  facility->temperature_milli_c = temperature_milli_c;
  return detail::commit186(state, std::move(candidate));
}

inline std::string add_node186(State186* state,
                               const std::string& facility_id,
                               const Node186& node) {
  if (state == nullptr)
    return detail::err186("NullTarget", "add_node");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown186(facility_id);
  State186 candidate = *state;
  detail::mutable_facility186(&candidate, facility_id)
      ->nodes.push_back(node);
  return detail::commit186(state, std::move(candidate));
}

inline std::string remove_node186(State186* state,
                                  const std::string& facility_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err186("NullTarget", "remove_node");
  const Facility186* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown186(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown186(facility_id, node_id);
  State186 candidate = *state;
  Facility186* target =
      detail::mutable_facility186(&candidate, facility_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node186& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit186(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same facility, in the
// same candidate.
inline std::string rename_node_id186(
    State186* state, const std::string& facility_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err186("NullTarget", "rename_node_id");
  const Facility186* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown186(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown186(facility_id, node_id);
  State186 candidate = *state;
  Facility186* target =
      detail::mutable_facility186(&candidate, facility_id);
  detail::mutable_node186(target, node_id)->id = new_id;
  for (Link186& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit186(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node186(State186* state,
                               const std::string& facility_id,
                               const Node186& node) {
  if (state == nullptr)
    return detail::err186("NullTarget", "set_node");
  const Facility186* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown186(facility_id);
  if (facility->find_node(node.id) == nullptr)
    return detail::node_unknown186(facility_id, node.id);
  State186 candidate = *state;
  *detail::mutable_node186(
      detail::mutable_facility186(&candidate, facility_id),
      node.id) = node;
  return detail::commit186(state, std::move(candidate));
}

inline std::string add_link186(State186* state,
                                  const std::string& facility_id,
                                  const Link186& link) {
  if (state == nullptr)
    return detail::err186("NullTarget", "add_link");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown186(facility_id);
  State186 candidate = *state;
  detail::mutable_facility186(&candidate, facility_id)
      ->links.push_back(link);
  return detail::commit186(state, std::move(candidate));
}

inline std::string remove_link186(
    State186* state, const std::string& facility_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err186("NullTarget", "remove_link");
  const Facility186* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown186(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown186(facility_id, link_id);
  State186 candidate = *state;
  Facility186* target =
      detail::mutable_facility186(&candidate, facility_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link186& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit186(state, std::move(candidate));
}

inline std::string rename_link_id186(
    State186* state, const std::string& facility_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err186("NullTarget", "rename_link_id");
  const Facility186* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown186(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown186(facility_id, link_id);
  State186 candidate = *state;
  detail::mutable_link186(
      detail::mutable_facility186(&candidate, facility_id),
      link_id)
      ->id = new_id;
  return detail::commit186(state, std::move(candidate));
}

// Kind, channel_class, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or SchedulingLossConflict is
// created.
inline std::string set_link186(State186* state,
                                  const std::string& facility_id,
                                  const Link186& link) {
  if (state == nullptr)
    return detail::err186("NullTarget", "set_link");
  const Facility186* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown186(facility_id);
  if (facility->find_link(link.id) == nullptr)
    return detail::link_unknown186(facility_id, link.id);
  State186 candidate = *state;
  *detail::mutable_link186(
      detail::mutable_facility186(&candidate, facility_id),
      link.id) = link;
  return detail::commit186(state, std::move(candidate));
}

inline std::string swap_link186(State186* state,
                                   const std::string& facility_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err186("NullTarget", "swap_link");
  const Facility186* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown186(facility_id);
  if (facility->find_link(first_id) == nullptr)
    return detail::link_unknown186(facility_id, first_id);
  if (facility->find_link(second_id) == nullptr)
    return detail::link_unknown186(facility_id, second_id);
  State186 candidate = *state;
  Facility186* target =
      detail::mutable_facility186(&candidate, facility_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit186(state, std::move(candidate));
}

inline std::string set_capacity186(State186* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err186("NullTarget", "set_capacity");
  State186 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit186(state, std::move(candidate));
}

inline std::string set_limits186(
    State186* state, std::size_t max_nodes_per_facility,
    std::size_t max_links_per_facility,
    std::int64_t max_total_length_per_facility) {
  if (state == nullptr)
    return detail::err186("NullTarget", "set_limits");
  State186 candidate = *state;
  candidate.max_nodes_per_facility = max_nodes_per_facility;
  candidate.max_links_per_facility = max_links_per_facility;
  candidate.max_total_length_per_facility =
      max_total_length_per_facility;
  return detail::commit186(state, std::move(candidate));
}

inline std::string load_demo186(State186* state) {
  if (state == nullptr)
    return detail::err186("NullTarget", "load_demo");
  State186 candidate = make_demo_state186();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear186(State186* state) {
  if (state == nullptr)
    return detail::err186("NullTarget", "clear");
  State186 candidate = *state;
  candidate.facilities.clear();
  return detail::commit186(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a facility_kind clamp unbalancing host_stand, a
// link clamp breaking loss time, a connector
// landing on a pass_counter) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* facility_field186(
    Facility186* facility, const std::string& field) {
  if (field == "catchment_span_milli_km")
    return &facility->catchment_span_milli_km;
  if (field == "floor_area_milli_m2")
    return &facility->floor_area_milli_m2;
  if (field == "operational_power_milli_kw")
    return &facility->operational_power_milli_kw;
  if (field == "daily_diner_demand_milli_units")
    return &facility->daily_diner_demand_milli_units;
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
inline std::int64_t* node_field186(Node186* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "service_readiness_share_milli_permille")
    return &node->service_readiness_share_milli_permille;
  if (field == "scheduling_capacity_milli_units_day")
    return &node->scheduling_capacity_milli_units_day;
  if (field == "net_resource_flow_milli_units_day")
    return &node->net_resource_flow_milli_units_day;
  if (field == "stored_dishes_milli_units")
    return &node->stored_dishes_milli_units;
  if (field == "menu_capacity_milli_units")
    return &node->menu_capacity_milli_units;
  if (field == "dish_stage_milli")
    return &node->dish_stage_milli;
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
inline std::int64_t* link_field186(
    Link186* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "leg_count_milli")
    return &link->leg_count_milli;
  if (field == "diner_capacity_milli_persons") return &link->diner_capacity_milli_persons;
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
// Rebalance authored menu_class exactly: resource outbound
// use takes resource inbound minus resource losses;
// resource losses above resource inbound are trimmed to
// resource inbound with zero resource outbound.
inline void rebalance_menu_class186(Facility186* facility) {
  facility->resource_inbound_milli_units_day = clamp186(
      facility->resource_inbound_milli_units_day, 0,
      kMaxMenuClassMilliUnitsDay186);
  facility->resource_losses_milli_units_day = clamp186(
      facility->resource_losses_milli_units_day, 0,
      kMaxMenuClassMilliUnitsDay186);
  if (facility->resource_losses_milli_units_day >
      facility->resource_inbound_milli_units_day)
    facility->resource_losses_milli_units_day =
        facility->resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day =
      facility->resource_inbound_milli_units_day -
      facility->resource_losses_milli_units_day;
}
// Clamp the facility_kind-window fields into the
// window, rebalance menu_class, raise daily capacity
// to the authored daily demand and raise link
// service radiuss to a raised facility
// length,
// so a facility heal creates no FacilityKindConflict,
// ResourceImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_facility186(Facility186* facility) {
  const FacilityKindRange186 range =
      facility_kind_range186(facility->kind);
  facility->floor_area_milli_m2 = clamp186(
      facility->floor_area_milli_m2, range.area_lo,
      range.area_hi);
  facility->operational_power_milli_kw = clamp186(
      facility->operational_power_milli_kw, range.operational_power_lo,
      range.operational_power_hi);
  facility->availability_share_milli_permille = clamp186(
      facility->availability_share_milli_permille, range.availability_window_lo,
      range.availability_window_hi);
  facility->catchment_span_milli_km = clamp186(
      facility->catchment_span_milli_km, range.length_lo,
      range.length_hi);
  facility->temperature_milli_c = clamp186(
      facility->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_menu_class186(facility);
  if (facility->daily_diner_demand_milli_units >
      facility->daily_service_capacity_milli_units) {
    facility->daily_service_capacity_milli_units =
        std::min<std::int64_t>(
            kMaxDailyDinerMilliUnits186,
            facility->daily_diner_demand_milli_units);
    if (facility->daily_diner_demand_milli_units >
        facility->daily_service_capacity_milli_units)
      facility->daily_diner_demand_milli_units =
          facility->daily_service_capacity_milli_units;
  }
  for (Link186& link : facility->links)
    if (link.service_radius_milli_km >= 0 &&
        link.service_radius_milli_km <
            facility->catchment_span_milli_km)
      link.service_radius_milli_km =
          facility->catchment_span_milli_km;
  // Widen menu_class temperature windows to the
  // settled ambient temperature so a facility heal
  // creates no TemperatureConflict.
  for (Node186& node : facility->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if (node.kind == NodeKind186::MenuBank &&
        node.menu_class != MenuClass186::Empty) {
      if (facility->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = facility->temperature_milli_c;
      if (facility->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = facility->temperature_milli_c;
    }
  }
}
// Settle a node net resource flow / menu_bank / menu_class
// state: clamp domains, net resource flow sign matches
// the kind, net resource flow within scheduling capacity,
// stored dishes only on a menu_bank node and
// never above menu_bank capacity, menu-class definition
// matches the kind, service_readiness_share settled out
// of congestion and menu_saturation, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// CongestionRisk, MenuSaturationRisk or
// TemperatureConflict.
inline void settle_node186(
    Node186* node,
    FacilityKind186 facility_kind =
        FacilityKind186::CasualRestaurant) {
  node->x_milli_m = clamp186(node->x_milli_m,
                            -kMaxCoordinateMilliM186,
                            kMaxCoordinateMilliM186);
  node->y_milli_m = clamp186(node->y_milli_m,
                            -kMaxCoordinateMilliM186,
                            kMaxCoordinateMilliM186);
  node->service_readiness_share_milli_permille = clamp186(
      node->service_readiness_share_milli_permille,
      kMinServiceReadinessShareMilliPermille186,
      kMaxServiceReadinessShareMilliPermille186);
  node->scheduling_capacity_milli_units_day = clamp186(
      node->scheduling_capacity_milli_units_day, 0,
      kMaxNodeLineCapacityMilliUnitsDay186);
  node->net_resource_flow_milli_units_day = clamp186(
      node->net_resource_flow_milli_units_day, -kMaxNetResourceFlowMilliUnitsDay186,
      kMaxNetResourceFlowMilliUnitsDay186);
  node->stored_dishes_milli_units = clamp186(
      node->stored_dishes_milli_units, 0,
      kMaxStoredDishesMilliUnits186);
  node->menu_capacity_milli_units = clamp186(
      node->menu_capacity_milli_units, 0,
      kMaxStoredDishesMilliUnits186);
  if (node->kind == NodeKind186::ReceivingDock &&
      node->net_resource_flow_milli_units_day < 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind == NodeKind186::ServingBank &&
      node->net_resource_flow_milli_units_day > 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind != NodeKind186::ReceivingDock &&
      node->kind != NodeKind186::ServingBank &&
      node->kind != NodeKind186::MenuBank)
    node->net_resource_flow_milli_units_day = 0;
  node->net_resource_flow_milli_units_day = clamp186(
      node->net_resource_flow_milli_units_day, -node->scheduling_capacity_milli_units_day,
      node->scheduling_capacity_milli_units_day);
  if (node->kind != NodeKind186::MenuBank) {
    node->stored_dishes_milli_units = 0;
    node->menu_capacity_milli_units = 0;
  } else {
    if (node->menu_capacity_milli_units <
        node->stored_dishes_milli_units)
      node->menu_capacity_milli_units =
          node->stored_dishes_milli_units;
    if (node->net_resource_flow_milli_units_day != 0 &&
        node->menu_capacity_milli_units == 0)
      node->menu_capacity_milli_units =
          node->net_resource_flow_milli_units_day > 0
              ? node->net_resource_flow_milli_units_day
              : -node->net_resource_flow_milli_units_day;
  }
  node->dish_stage_milli = clamp186(
      node->dish_stage_milli, 0, kMaxDishStageMilli186);
  node->scheduling_need_milli_units_day = clamp186(
      node->scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay186);
  node->staff_need_milli_hours_day = clamp186(
      node->staff_need_milli_hours_day, 0,
      kMaxStaffNeedMilliHoursDay186);
  node->temp_min_milli_c = clamp186(
      node->temp_min_milli_c, kMinTemperatureMilliC186,
      kMaxTemperatureMilliC186);
  node->temp_max_milli_c = clamp186(
      node->temp_max_milli_c, kMinTemperatureMilliC186,
      kMaxTemperatureMilliC186);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind186::MenuBank) {
    if (node->menu_class == MenuClass186::Empty)
      node->menu_class = MenuClass186::SignatureDish;
    if (node->dish_stage_milli < 1000)
      node->dish_stage_milli = 3000;
    if (node->scheduling_need_milli_units_day <= 0)
      node->scheduling_need_milli_units_day = 5000;
    if (node->staff_need_milli_hours_day <= 0)
      node->staff_need_milli_hours_day = 8000;
    const std::int64_t congestion_floor =
        node->scheduling_need_milli_units_day *
        kCongestionPerSchedulingNeed186;
    if (node->service_readiness_share_milli_permille < congestion_floor)
      node->service_readiness_share_milli_permille = congestion_floor;
    if (node->menu_class != MenuClass186::ChefSpecial &&
        facility_kind != FacilityKind186::Catering &&
        node->menu_capacity_milli_units > 0 &&
        node->stored_dishes_milli_units * 1000 >
            kMenuSaturationStoragePermille186 *
                node->menu_capacity_milli_units)
      node->stored_dishes_milli_units =
          kMenuSaturationStoragePermille186 *
              node->menu_capacity_milli_units / 1000;
  } else {
    node->menu_class = MenuClass186::Empty;
    node->dish_stage_milli = 0;
    node->scheduling_need_milli_units_day = 0;
    node->staff_need_milli_hours_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// pass_counter), excluding the given id; "" when none.
inline std::string anchor_node186(const Facility186& facility,
                                  const std::string& exclude) {
  for (const Node186* node : distinct_nodes186(facility))
    if (node->id != exclude &&
        node->kind != NodeKind186::PassCounter)
      return node->id;
  return "";
}
inline std::string unique_link_id186(
    const Facility186& facility, const std::string& base) {
  if (facility.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id186(
    const Facility186& facility, const std::string& base) {
  if (facility.find_node(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_node(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / channel_class / facility_kind contradictions
// and settle scheduling_loss on host_stand times scheduling_loss
// share, so a
// link heal creates no TopologyConflict,
// SchedulingLossConflict or CapacityExceeded.
inline void settle_link186(Facility186* facility, Link186* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node186(*facility, link->from_node);
    if (target.empty()) {
      for (const Node186* node : distinct_nodes186(*facility))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id186(*facility, "heal_meter");
      facility->nodes.push_back(make_node186(
          target, "Heal pass_counter", NodeKind186::PassCounter, 0, 0,
          facility->catchment_span_milli_km, 1000000, 0));
    } else {
      Node186* node = mutable_node186(facility, target);
      if (node != nullptr && node->kind == NodeKind186::PassCounter &&
          node_degree186(*facility, target) >= 1) {
        node->kind = NodeKind186::HostStand;
        settle_node186(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind186::GuestRoute &&
      facility->kind != FacilityKind186::CasualRestaurant &&
      facility->kind != FacilityKind186::FastFood &&
      facility->kind != FacilityKind186::Cafe &&
      facility->kind != FacilityKind186::FineDining)
    link->kind = LinkKind186::Connector;
  if (link->channel_class == ChannelClass186::CateringStation &&
      facility->kind != FacilityKind186::Catering &&
      facility->kind != FacilityKind186::FastFood &&
      facility->kind != FacilityKind186::Cafe)
    link->channel_class = ChannelClass186::SupplyTruck;
  if (facility->kind == FacilityKind186::Catering &&
      link->channel_class != ChannelClass186::CateringStation)
    link->channel_class = ChannelClass186::CateringStation;
  link->length_milli_km =
      clamp186(link->length_milli_km, 1, kMaxLengthMilliKm186);
  link->leg_count_milli = clamp186(
      (link->leg_count_milli + 500) / 1000 * 1000,
      kMinLegCountMilli186, kMaxLegCountMilli186);
  link->diner_capacity_milli_persons = clamp186(
      link->diner_capacity_milli_persons,
      kMinDinerCapacityMilliPersons186,
      kMaxDinerCapacityMilliPersons186);
  link->service_radius_milli_km = clamp186(
      link->service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm186);
  std::int64_t rating_cap = kMaxServiceRadiusMilliDm186;
  if (facility->kind == FacilityKind186::Bakery)
    rating_cap = kMaxBakeryServiceRadiusMilliDm186;
  if (facility->kind == FacilityKind186::FoodTruck)
    rating_cap = kMaxFoodTruckServiceRadiusMilliDm186;
  if (link->service_radius_milli_km > rating_cap)
    link->service_radius_milli_km = rating_cap;
  if (link->service_radius_milli_km <
          facility->catchment_span_milli_km &&
      facility->catchment_span_milli_km <= rating_cap &&
      facility->catchment_span_milli_km >=
          kMinServiceSpanMilliKm186)
    link->service_radius_milli_km =
        facility->catchment_span_milli_km;
  link->scheduling_loss_share_milli_permille = clamp186(
      link->scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille186);
  if (facility->kind == FacilityKind186::Catering &&
      link->scheduling_loss_share_milli_permille >
          kMaxCateringSchedulingLossShareMilliPermille186)
    link->scheduling_loss_share_milli_permille =
        kMaxCateringSchedulingLossShareMilliPermille186;
  link->scheduling_flow_milli_units_day =
      clamp186(link->scheduling_flow_milli_units_day, 0, kMaxLinkHaulMilliUnitsDay186);
  link->scheduling_capacity_milli_units_day =
      clamp186(link->scheduling_capacity_milli_units_day, 0, kMaxLinkHaulMilliUnitsDay186);
  if (link->scheduling_flow_milli_units_day > link->scheduling_capacity_milli_units_day)
    link->scheduling_capacity_milli_units_day = link->scheduling_flow_milli_units_day;
  const Node186* from = facility->find_node(link->from_node);
  const Node186* to = facility->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind186::TastingRoute &&
        from->kind != NodeKind186::DiningHall &&
        to->kind != NodeKind186::DiningHall)
      link->kind = LinkKind186::Connector;
    if (link->kind == LinkKind186::PrepRoute &&
        from->kind != NodeKind186::ServiceAisle &&
        from->kind != NodeKind186::KitchenLine &&
        to->kind != NodeKind186::ServiceAisle &&
        to->kind != NodeKind186::KitchenLine)
      link->kind = LinkKind186::Connector;
  }
  link->scheduling_loss_milli_units_day = clamp186(expected_scheduling_loss186(*link), 0,
                                 kMaxSchedulingLossMilliUnitsDay186);
}
// Placeholder connector link between two nodes, authored
// clean for the facility kind (kind, channel_class,
// service radius at catchment span,
// scheduling_loss settled, host_stand
// under capacity, signature new in the facility).
inline Link186 placeholder_connector_link186(
    const Facility186& facility, const std::string& from,
    const std::string& to) {
  ChannelClass186 channel_class = ChannelClass186::SupplyTruck;
  std::int64_t circuits = 2000;
  if (facility.kind == FacilityKind186::Catering)
    channel_class = ChannelClass186::CateringStation;
  if (facility.kind == FacilityKind186::Bakery) {
    channel_class = ChannelClass186::MobileKitchen;
    circuits = 1000;
  }
  if (facility.kind == FacilityKind186::FoodTruck) {
    channel_class = ChannelClass186::OnlineOrdering;
    circuits = 1000;
  }
  const std::int64_t rating = clamp186(
      facility.catchment_span_milli_km,
      kMinServiceSpanMilliKm186,
      kMaxServiceRadiusMilliDm186);
  const std::int64_t share =
      facility.kind == FacilityKind186::Catering ? 10000 : 20000;
  Link186 link = make_link186(
      unique_link_id186(facility, "heal_tie"), "Heal connector",
      LinkKind186::Connector, channel_class, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link186* existing : distinct_links186(facility))
    signatures.insert(link_signature186(*existing));
  while (signatures.find(link_signature186(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-pass_counter node per component where one
// exists), in node-table order.
inline std::vector<std::string> component_anchors186(
    const Facility186& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node186* node : distinct_nodes186(facility))
    node_ids.insert(node->id);
  for (const Link186* link :
       distinct_links186(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> valid;
  for (const Node186* node : distinct_nodes186(facility)) {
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
      const Node186* member_node = facility.find_node(member);
      if (member_node != nullptr &&
          member_node->kind != NodeKind186::PassCounter) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first186(State186* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err186("NullTarget", "heal_first");
  const std::vector<Diagnostic186> diagnostics =
      diagnostics186(*state);
  if (diagnostics.empty())
    return detail::err186("NoDiagnostic", "heal_first");
  const Diagnostic186 first = diagnostics.front();
  State186 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind186::CapacityExceeded: {
      if (first.entity == "facilities") {
        candidate.capacity = std::min<std::size_t>(
            kMaxFacilitys186, candidate.facilities.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Facility186& facility = candidate.facilities[first.index];
        Link186& link =
            facility.links[first.sub_index];
        const std::int64_t was =
            link.scheduling_capacity_milli_units_day;
        detail::settle_link186(&facility, &link);
        action = "raised placeholder "
                 "scheduling_capacity_milli_units_day to " +
                 std::to_string(
                     link.scheduling_capacity_milli_units_day) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Facility186& facility = candidate.facilities[first.index];
        Node186& node = facility.nodes[first.sub_index];
        const std::int64_t was_net_flow =
            node.net_resource_flow_milli_units_day;
        const std::int64_t was_stored =
            node.stored_dishes_milli_units;
        detail::settle_node186(&node);
        action = "settled placeholder net_resource_flow_milli_units_day " +
                 std::to_string(node.net_resource_flow_milli_units_day) +
                 " and stored_dishes_milli_units " +
                 std::to_string(node.stored_dishes_milli_units) +
                 " within authored capacity for node " +
                 node.id + " in " + facility.id + " (was net resource flow " +
                 std::to_string(was_net_flow) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_facility =
            std::min<std::size_t>(
                kMaxNodesPerFacility186,
                candidate.facilities[first.index].nodes.size());
        action = "raised authored max_nodes_per_facility to " +
                 std::to_string(
                     candidate.max_nodes_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_facility =
            std::min<std::size_t>(
                kMaxLinksPerFacility186,
                candidate.facilities[first.index]
                    .links.size());
        action = "raised authored max_links_per_facility "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length186(candidate.facilities[first.index]);
        candidate.max_total_length_per_facility =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_facility to " +
            std::to_string(
                candidate.max_total_length_per_facility) +
            " (disclosed placeholder)";
      } else {
        Facility186& facility = candidate.facilities[first.index];
        const std::int64_t was =
            facility.daily_service_capacity_milli_units;
        detail::settle_facility186(&facility);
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
    case DiagnosticKind186::DuplicateFacilityId: {
      action = "dropped duplicate facility row " + first.subject +
               " (disclosed placeholder)";
      candidate.facilities.erase(
          candidate.facilities.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind186::EmptyFacilityName: {
      Facility186& facility = candidate.facilities[first.index];
      facility.name = "Unnamed facility";
      action = "authored placeholder facility name for " +
               facility.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind186::ParameterOutOfRange: {
      Facility186& facility = candidate.facilities[first.index];
      if (first.entity == "facility") {
        for (const detail::ParamDomain186& domain :
             detail::facility_domains186(facility)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::facility_field186(&facility, domain.field);
          const std::int64_t placeholder = detail::clamp186(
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
        detail::settle_facility186(&facility);
      } else if (first.entity == "node") {
        Node186& node = facility.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain186& domain :
             detail::node_domains186(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field186(&node, domain.field);
          const std::int64_t placeholder = detail::clamp186(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node186(&node);
      } else {
        Link186& link =
            facility.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain186& domain :
             detail::link_domains186(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field186(&link, domain.field);
          const std::int64_t placeholder = detail::clamp186(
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
        detail::settle_link186(&facility, &link);
      }
      break;
    }
    case DiagnosticKind186::FacilityKindConflict: {
      Facility186& facility = candidate.facilities[first.index];
      const FacilityKindRange186 range =
          facility_kind_range186(facility.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp186(*target, lo, hi);
        if (placeholder == *target) return;
        if (!fixes.empty()) fixes += ", ";
        fixes += std::string(name) + " " +
                 std::to_string(placeholder) + " (was " +
                 std::to_string(*target) + ")";
        *target = placeholder;
      };
      fix("floor_area_milli_m2",
          &facility.floor_area_milli_m2, range.area_lo,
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
      detail::settle_facility186(&facility);
      action = "authored placeholder " + fixes + " for " +
               facility.id + " facility_kind " +
               facility_kind_name186(facility.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind186::DuplicateNodeId: {
      Facility186& facility = candidate.facilities[first.index];
      action = "dropped duplicate node row " +
               facility.nodes[first.sub_index].id + " in " +
               facility.id + " (disclosed placeholder)";
      facility.nodes.erase(facility.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind186::DuplicateLink: {
      Facility186& facility = candidate.facilities[first.index];
      Link186& link = facility.links[first.sub_index];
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
            signatures.insert(detail::link_signature186(
                facility.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm186; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link186 probe = link;
          if (up <= kMaxLengthMilliKm186) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature186(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature186(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link186(&facility, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", scheduling_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind186::TopologyConflict:
    case DiagnosticKind186::SchedulingLossConflict: {
      Facility186& facility = candidate.facilities[first.index];
      if (first.entity == "node") {
        Node186& node = facility.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind186 was = node.kind;
          node.kind = was == NodeKind186::PassCounter
                          ? NodeKind186::HostStand
                          : NodeKind186::PassCounter;
          detail::settle_node186(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name186(node.kind)) +
                   " for node " + node.id + " in " + facility.id +
                   " (was " + node_kind_name186(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_flow =
              node.net_resource_flow_milli_units_day;
          detail::settle_node186(&node);
          action = "settled placeholder net-host_stand/menu_bank/menu_class "
                   "for node " +
                   node.id + " in " + facility.id +
                   " (net_resource_flow_milli_units_day " +
                   std::to_string(node.net_resource_flow_milli_units_day) +
                   " was " + std::to_string(was_net_flow) +
                   ", stored_dishes_milli_units " +
                   std::to_string(
                       node.stored_dishes_milli_units) +
                   ", menu_capacity_milli_units " +
                   std::to_string(
                       node.menu_capacity_milli_units) +
                   ", disclosed placeholder)";
        }
      } else {
        Link186& link =
            facility.links[first.sub_index];
        detail::settle_link186(&facility, &link);
        action = "authored placeholder kind/channel_class/"
                 "rating/loss-share/circuit/loss settlement "
                 "for link " +
                 link.id + " in " + facility.id + " (kind " +
                 link_kind_name186(link.kind) +
                 ", channel_class " +
                 channel_class_name186(link.channel_class) +
                 ", scheduling_loss_milli_units_day " +
                 std::to_string(link.scheduling_loss_milli_units_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind186::ResourceImbalance: {
      Facility186& facility = candidate.facilities[first.index];
      const std::int64_t was_consumption =
          facility.resource_outbound_milli_units_day;
      detail::rebalance_menu_class186(&facility);
      action = "rebalanced placeholder "
               "resource_outbound_milli_units_day to " +
               std::to_string(facility.resource_outbound_milli_units_day) +
               " for " + facility.id + " (was " +
               std::to_string(was_consumption) +
               ", resource inbound equals resource outbound plus resource losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind186::DanglingNode: {
      Facility186& facility = candidate.facilities[first.index];
      Link186& link = facility.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&facility](std::string* meter,
                                      const std::string& other) {
        if (facility.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node186(facility, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // pass_counter (degree one once attached).
          facility.nodes.push_back(make_node186(
              *meter, *meter, NodeKind186::PassCounter, 0, 0,
              facility.catchment_span_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link186(&facility, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + facility.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind186::IsolatedNode: {
      Facility186& facility = candidate.facilities[first.index];
      Node186& node = facility.nodes[first.sub_index];
      std::string target =
          detail::anchor_node186(facility, node.id);
      if (target.empty()) {
        for (const Node186* other : distinct_nodes186(facility))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id186(facility,
                                           "heal_meter");
        facility.nodes.push_back(make_node186(
            target, "Heal pass_counter", NodeKind186::PassCounter, 0,
            0, facility.catchment_span_milli_km, 1000000, 0));
      }
      const Link186 tie =
          detail::placeholder_connector_link186(facility, node.id,
                                           target);
      facility.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind186::HostStand) {
        node.kind = NodeKind186::PassCounter;
        detail::settle_node186(&node);
        rekind = ", node rekinded host_stand to pass_counter";
      }
      Node186* target_node =
          detail::mutable_node186(&facility, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind186::PassCounter &&
          node_degree186(facility, target) > 1) {
        target_node->kind = NodeKind186::HostStand;
        detail::settle_node186(target_node);
        rekind += ", target rekinded pass_counter to host_stand";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind186::DisconnectedComponent: {
      Facility186& facility = candidate.facilities[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors186(facility);
      const Link186 tie =
          detail::placeholder_connector_link186(facility, anchors[0],
                                           anchors[1]);
      facility.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node186* anchor =
            detail::mutable_node186(&facility, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind186::PassCounter &&
            node_degree186(facility, anchors[a]) > 1) {
          anchor->kind = NodeKind186::HostStand;
          detail::settle_node186(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded pass_counter to host_stand";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind186::CongestionRisk:
    case DiagnosticKind186::MenuSaturationRisk:
    case DiagnosticKind186::TemperatureConflict: {
      Facility186& facility = candidate.facilities[first.index];
      Node186& node = facility.nodes[first.sub_index];
      const std::int64_t was_service_readiness_share =
          node.service_readiness_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node186(&node, facility.kind);
      if (node.kind == NodeKind186::MenuBank &&
          node.menu_class != MenuClass186::Empty) {
        if (facility.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = facility.temperature_milli_c;
        if (facility.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = facility.temperature_milli_c;
      }
      action =
          std::string("settled placeholder menu_class "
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
  const std::string error = validate_state186(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count186(candidate) >= diagnostics.size())
    return detail::err186(
        "HealNotReducing",
        std::string(diagnostic_kind_name186(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name186(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_food_simulation186() {
  return detail::err186(
      "RuntimeFoodSimulationRefused",
      "authored_only=true:runtime_food_simulation=NOT_DONE");
}
inline std::string claim_kitchen_simulation186() {
  return detail::err186(
      "KitchenSimulationRefused",
      "authored_only=true:kitchen_simulation=NOT_DONE");
}
inline std::string claim_persistence186() {
  return detail::err186("PersistenceRefused",
                        "serialize186=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window186() {
  return detail::err186("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe186(const State186& state) {
  const Summary186 summary = summary186(state);
  return "Food186 facilities=" +
         std::to_string(summary.facility_count) + " distinct=" +
         std::to_string(summary.distinct_facility_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_diner_demand_milli_units=" +
         std::to_string(
             summary.total_daily_diner_demand_milli_units) +
         " mean_daily_diner_demand_milli_units=" +
         std::to_string(
             summary.mean_daily_diner_demand_milli_units) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " menu_banks=" +
         std::to_string(summary.menu_bank_count) +
         " mean_dish_stage_milli=" +
         std::to_string(summary.mean_dish_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_food_simulation=NOT_DONE "
         "kitchen_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe186 {
  bool drawn = false;
  std::string title;
  std::vector<FacilityRow186> facility_rows;
  std::vector<LinkRow186> link_rows;
  std::vector<NodeRow186> node_rows;
  std::vector<Diagnostic186> diagnostics;
  Summary186 summary;
  std::size_t facility_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_diner_demand_milli_units = 0;
  std::int64_t mean_daily_diner_demand_milli_units = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t serving_bank_count = 0;
  std::int64_t mean_dish_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult186 {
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
inline void apply_edit186(State186* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text186(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_facility_id186(
    const State186& state, const std::string& base) {
  if (state.find_facility(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_facility(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note186(
    const FacilityEvaluation186& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateFacilityId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult186 render_section186(
    State186* state, Probe186* probe = nullptr) {
  SectionResult186 result;
  Probe186 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe186();
  if (state == nullptr) {
    result.error = detail::err186("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Food / dining venues facilities (186)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Food / dining venues facilities (186)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "encounter157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174/rail175/airport176/basestation177/waterworks178/firerescue179/hospital180/school181/police182/tourism183; authored_only, "
      "runtime food simulation NOT_DONE, "
      "kitchen simulation NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##186"))
    detail::apply_edit186(
        state, load_demo186(state),
        "loaded authored demo (11 facility rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or stored)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##186"))
    detail::apply_edit186(state, clear186(state),
                          "cleared to no facility "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##186")) {
    std::string healed;
    const std::string error = heal_first186(state, &healed);
    detail::apply_edit186(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Casual Restaurant Facility##186")) {
    const std::string id =
        detail::unique_facility_id186(*state, "casual_restaurant");
    Facility186 facility = make_facility186(
        id, id, FacilityKind186::CasualRestaurant, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    facility.nodes.push_back(make_node186(
        "receiving_dock_node", "ReceivingDock", NodeKind186::ReceivingDock,
        -12000000, 0, 10000, 5000000, 4000000));
    facility.nodes.push_back(make_node186(
        "kitchen_line_node", "KitchenLine", NodeKind186::KitchenLine,
        0, 0, 10000, 6000000, 0));
    facility.nodes.push_back(make_node186(
        "serving_bank", "ServingBank", NodeKind186::ServingBank, 10000000, 0,
        10000, 3000000, -2500000));
    facility.nodes.push_back(make_node186(
        "menu_bank_node", "MenuBank", NodeKind186::MenuBank, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    facility.links.push_back(make_link186(
        "inbound_ingredients", "Inbound tasting route", LinkKind186::IngredientRoute,
        ChannelClass186::SupplyTruck, "receiving_dock_node", "kitchen_line_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link186(
        "serving_bank_feed", "ServingBank feed", LinkKind186::GuestRoute,
        ChannelClass186::SupplyTruck, "kitchen_line_node", "serving_bank", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link186(
        "menu_bank_tie", "MenuBank connector", LinkKind186::Connector,
        ChannelClass186::PrepVan, "kitchen_line_node", "menu_bank_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit186(
        state, add_facility186(state, facility),
        "added casual-restaurant facility " + id +
            " (receiving_dock/kitchen_line/serving_bank/storage_menu-bank nodes, "
            "ingredient_route/guest_route/connector links)");
  }

  const std::vector<FacilityRow186> facility_rows =
      facility_rows186(*state);
  const std::vector<LinkRow186> link_rows =
      link_rows186(*state);
  const std::vector<NodeRow186> node_rows =
      node_rows186(*state);
  const std::vector<Diagnostic186> diagnostics =
      diagnostics186(*state);
  const Summary186 summary = summary186(*state);
  probe->facility_rows = facility_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->facility_count = summary.facility_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_diner_demand_milli_units =
      summary.total_daily_diner_demand_milli_units;
  probe->mean_daily_diner_demand_milli_units =
      summary.mean_daily_diner_demand_milli_units;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->serving_bank_count = summary.serving_bank_count;
  probe->mean_dish_stage_milli =
      summary.mean_dish_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu facility definitions (%zu distinct, known "
      "total daily diner demand %lld milli units, mean "
      "daily diner demand %lld, total floor area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu menu-bank nodes, mean readiness stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu facility, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.facility_count, summary.distinct_facility_count,
      static_cast<long long>(
          summary.total_daily_diner_demand_milli_units),
      static_cast<long long>(
          summary.mean_daily_diner_demand_milli_units),
      static_cast<long long>(summary.total_floor_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_facility_count, summary.node_count,
      summary.menu_bank_count,
      static_cast<long long>(
          summary.mean_dish_stage_milli),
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
            "##food186_connectivity", ImVec2(0.0f, canvas_h),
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
                    "facility (kind, floor area, "
                    "operational power)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "connectivity permille (marker: demand "
                    "ratio)");
      const ImU32 facility_kind_colors[8] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 190, 80, 255),
          IM_COL32(120, 200, 120, 255), IM_COL32(90, 186, 170, 255),
          IM_COL32(70, 170, 90, 255),   IM_COL32(170, 120, 220, 255),
          IM_COL32(80, 150, 230, 255),  IM_COL32(220, 220, 150, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility186& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation186 evaluation =
            evaluate_facility186(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, operational_power %lld)",
            facility.id.c_str(),
            facility_kind_name186(facility.kind),
            static_cast<long long>(
                facility.floor_area_milli_m2),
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
              detail::withheld_note186(evaluation, duplicate);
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
              std::to_string(evaluation.menu_bank_count) +
              " menu-bank nodes, mean readiness stage " +
              std::to_string(
                  evaluation.mean_dish_stage_milli);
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
            "##food186_links", ImVec2(0.0f, canvas_h), true,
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
          IM_COL32(90, 186, 230, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility186& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation186 evaluation =
            evaluate_facility186(*state, facility.id);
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
          for (const Link186* link :
               distinct_links186(facility)) {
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
              detail::withheld_note186(evaluation, duplicate);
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
        "(ingredient_route orange, guest_route yellow, "
        "connector blue, tasting_route grey, "
        "prep_route purple, handover_route red); "
        "withheld facilities are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic186& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!facility_rows.empty() &&
      ImGui::BeginTable("##food186_facilities_table", 7,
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
    for (const FacilityRow186& row : facility_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.facility_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.kind.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld milli m2, %lld milli kW",
                  static_cast<long long>(
                      row.floor_area_milli_m2),
                  static_cast<long long>(
                      row.operational_power_milli_kw));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli units",
          static_cast<long long>(
              row.daily_diner_demand_milli_units));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text186(row.status);
      ++result.facility_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##food186_links_table", 7,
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
    for (const LinkRow186& row : link_rows) {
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
      detail::status_text186(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Storage-rack table: authored menu-class definitions
  // (menu_class, dish stage, service readiness share, congestion /
  // staff need, temperature window) per menu_class
  // node; empty nodes are in the node rows.
  {
    std::size_t menu_class_rows = 0;
    for (const NodeRow186& row : node_rows)
      if (row.kind == "menu_bank") ++menu_class_rows;
    if (menu_class_rows > 0 &&
        ImGui::BeginTable("##food186_menu_banks_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Facility",
                              ImGuiTableColumnFlags_WidthFixed,
                              190.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("MenuClass",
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
      for (const NodeRow186& row : node_rows) {
        if (row.kind != "menu_bank") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.facility_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.menu_class.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.dish_stage_milli),
            static_cast<long long>(
                row.service_readiness_share_milli_permille));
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
        detail::status_text186(row.status);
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
  probe->footer = describe186(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::food186
