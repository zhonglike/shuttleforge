#pragma once

// Shuttleforge editor, 185th cut B group
// (2026-12-28): editor retail / shopping venues
// upgrade (retail facility network definitions, node table with
// authored goods-class definitions, route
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
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section and the firerescue179 fire/rescue section and the hospital180 hospital section and the school181 school section and the police182 police section and the tourism183 tourism section and the stadium184 stadium section), not a new panel: retail facilities
// carry what the ecology / agriculture
// / fisheries / mining / logistics / port
// sections author, so the retail facility definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a retail facility; no node table, no goods-class
// definition, no route link and no
// resource balance exists in the editor):
//   - facility definitions: id / name / kind
//     (shopping_mall, department_store, supermarket,
//     convenience_chain, outlet, wholesale_market, boutique_district
//     or warehouse_club) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- trade-area span in
//     milli km [100, 1000000], floor area
//     in milli m2 [1, 400000000000],
//     operational power in milli kW [0, 300000],
//     daily shopper demand and authored daily service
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
//     / availability-share / trade-area-span /
//     temperature window, see
//     facility_kind_range185: an outlet
//     authors trade-area span at least 10000 milli km
//     (10 km) and operational power at least
//     30000 milli kW, a supermarket trade-area span at
//     most 35000 milli km (35 km supermarket
//     window) and at least ten percent availability
//     share, a warehouse_club ambient at most
//     5 deg C (cold-storage window), a shopping_mall trade-area span at
//     least 110000 milli km (110 km)), else
//     FacilityKindConflict. Authored resource must
//     conserve exactly: resource inbound equals
//     resource outbound plus resource losses, else
//     ResourceImbalance; authored daily shopper
//     demand over the authored daily service
//     capacity is CapacityExceeded;
//   - a node table per facility: node id, name,
//     kind (entrance_gate / service_desk / atrium /
//     concourse / food_court / loading_dock /
//     checkout_bank / shelf_bank), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], footfall_readiness_share
//     in milli permille [100, 1000000], scheduling
//     capacity in milli units/day [0, 1000000000],
//     signed net resource flow in milli units/day
//     [-1000000000, 1000000000] (positive =
//     loading_dock supply or shelf_bank release,
//     negative = checkout_bank draw or shelf_bank
//     filling), stored goods and shelf capacity
//     in milli units [0, 1000000000000], and an
//     authored goods-class definition: goods_class (empty /
//     staple_goods / premium_goods / bulk_pack / member_goods / seasonal_goods
//     / discount_goods / reserve_stock), goods stage in
//     milli stages [0, 5000] (1000 arrived, 2000
//     unloading, 3000 stored, 4000 loading, 5000
//     departed), scheduling need in milli
//     t/day [0, 20000], staff need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a shelf_bank authors a
//     non-empty goods class (with stage at least 1000
//     and positive service / staff need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. A goods_class
//     node whose footfall_readiness_share is below twenty
//     milli permille per milli units/day of service
//     need is CongestionRisk; stored goods above
//     900 permille of shelf capacity
//     (premium_goods goods_class and wholesale_market facilities
//     exempt) is ShelfSaturationRisk; an inverted temperature
//     window, or facility ambient temperature
//     outside the goods-class window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a service_desk with degree
//     above one or a entrance_gate with degree below
//     two is TopologyConflict. Net resource flow must
//     agree with the node kind (a loading_dock
//     never authors negative net resource flow, a
//     checkout_bank never positive, entrance_gate /
//     service_desk / atrium / concourse /
//     food_court author exactly zero, a
//     shelf_bank may fill or release), else
//     TopologyConflict; net resource flow beyond the
//     authored scheduling capacity is
//     CapacityExceeded. Only a shelf_bank may
//     author stored goods or shelf capacity,
//     stored goods over shelf capacity is
//     CapacityExceeded, and a shelf_bank flowing
//     with no shelf capacity is
//     TopologyConflict;
//   - a route link table per facility:
//     link id, name, kind (delivery_route /
//     shuttle_route / connector / promo_route /
//     supply_route / exchange_route), channel_class
//     (delivery_truck / customer_shuttle / supply_van /
//     mobile_store / wholesale_stall / online_channel), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], leg count in
//     milli legs [1000, 20000], shopper capacity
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
//     outside a department_store / supermarket / convenience_chain
//     / boutique_district facility, an wholesale_stall outside
//     a wholesale_market / supermarket / convenience_chain facility
//     or a non-wholesale_stall channel_class inside a wholesale_market,
//     an outlet link service over 30000 or a
//     warehouse_club link over 10000 milli km, a
//     wholesale_market scheduling-loss share over 40000 milli
//     permille, a fractional leg count, a
//     self-loop, a service radius under the
//     trade-area span, a promo_route
//     touching no atrium node, a supply_route
//     touching no concourse or food_court node)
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
//     loading_dock / checkout_bank / shelf_bank node
//     counts, total signed net resource flow, total
//     stored goods and shelf capacity, storage
//     fill in permille, mean readiness stage and
//     mean staff need over shelf-bank nodes, total
//     goods scheduling need, total link length,
//     mean service radius, total link resource flow
//     and scheduling capacity, resource balance residual,
//     demand ratio in permille (daily shopper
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
//     authored-data arithmetic, not a retail / footfall or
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
//     stored goods),
//     congestion risk, shelf_saturation and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed link;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize185).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; facility kind and
//     every facility parameter are authored
//     atomically, a node kind, goods-class definition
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
// Honest limits: runtime retail simulation
// NOT_DONE (nothing here moves a goods class, advances
// a goods stage or touches a solver),
// footfall simulation NOT_DONE (no goods resource
// moves over time, no stored shelf fills or
// releases, no footfall_readiness_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize185 is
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

namespace wf::editor::retail185 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeRetailSimulationDone = false;
inline constexpr bool kFootfallSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredFacilityOnly = true;
inline constexpr std::size_t kAppPanelCount185 = 68;
inline constexpr std::size_t kI18nEntryCount185 = 114;
inline constexpr std::size_t kCjkMergeCount185 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxFacilitys185 = 256;
inline constexpr std::size_t kMaxNodesPerFacility185 = 1024;
inline constexpr std::size_t kMaxLinksPerFacility185 = 2048;
inline constexpr std::size_t kMaxIdLength185 = 64;
inline constexpr std::size_t kMaxNodeIdLength185 = 48;
inline constexpr std::size_t kMaxNameLength185 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinServiceSpanMilliKm185 = 100;
inline constexpr std::int64_t kMaxServiceSpanMilliKm185 =
    1000000;
inline constexpr std::int64_t kMaxFloorAreaMilliM2185 =
    400000000000LL;
inline constexpr std::int64_t kMaxOperatingPowerMilliKw185 = 300000;
inline constexpr std::int64_t kMaxDailyShopperMilliUnits185 =
    2000000000000LL;
inline constexpr std::int64_t kMaxGoodsClassMilliUnitsDay185 =
    2000000000000LL;
inline constexpr std::int64_t kMaxAvailabilityShareMilliPermille185 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC185 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC185 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM185 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliUnitsDay185 =
    1000000000;
inline constexpr std::int64_t kMaxNetResourceFlowMilliUnitsDay185 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm185 = 10000000;
inline constexpr std::int64_t kMinLegCountMilli185 = 1000;
inline constexpr std::int64_t kMaxLegCountMilli185 = 20000;
inline constexpr std::int64_t kMinShopperCapacityMilliPersons185 = 1000;
inline constexpr std::int64_t kMaxShopperCapacityMilliPersons185 = 200000;
inline constexpr std::int64_t kMaxServiceRadiusMilliDm185 =
    1000000;
inline constexpr std::int64_t kMaxSchedulingLossShareMilliPermille185 = 200000;
inline constexpr std::int64_t kMaxLinkHaulMilliUnitsDay185 =
    1000000000;
inline constexpr std::int64_t kMaxSchedulingLossMilliUnitsDay185 = 1000000000;
inline constexpr std::int64_t
    kMaxStoredGoodssMilliUnits185 = 1000000000000LL;
inline constexpr std::int64_t kMaxOutletServiceRadiusMilliDm185 = 30000;
inline constexpr std::int64_t kMaxWarehouseClubServiceRadiusMilliDm185 =
    10000;
inline constexpr std::int64_t kMaxWholesaleMarketSchedulingLossShareMilliPermille185 =
    40000;
inline constexpr std::int64_t kMinFootfallReadinessShareMilliPermille185 = 100;
inline constexpr std::int64_t kMaxFootfallReadinessShareMilliPermille185 =
    1000000;
inline constexpr std::int64_t kMaxGoodsStageMilli185 = 5000;
inline constexpr std::int64_t kMaxSchedulingNeedMilliUnitsDay185 = 20000;
inline constexpr std::int64_t kMaxStaffNeedMilliHoursDay185 = 24000;
// Low-grade threshold: footfall readiness share (milli
// permille) below this factor times the goods_class
// scheduling need (milli units/day) is CongestionRisk.
inline constexpr std::int64_t kCongestionPerSchedulingNeed185 = 20;
inline constexpr std::int64_t
    kShelfSaturationStoragePermille185 = 900;

enum class FacilityKind185 {
  ShoppingMall,
  DepartmentStore,
  Supermarket,
  ConvenienceChain,
  Outlet,
  WholesaleMarket,
  BoutiqueDistrict,
  WarehouseClub,
};

inline const char* facility_kind_name185(FacilityKind185 facility_kind) {
  switch (facility_kind) {
    case FacilityKind185::ShoppingMall: return "shopping_mall";
    case FacilityKind185::DepartmentStore: return "department_store";
    case FacilityKind185::Supermarket: return "supermarket";
    case FacilityKind185::ConvenienceChain: return "convenience_chain";
    case FacilityKind185::Outlet: return "outlet";
    case FacilityKind185::WholesaleMarket: return "wholesale_market";
    case FacilityKind185::BoutiqueDistrict: return "boutique_district";
    case FacilityKind185::WarehouseClub: return "warehouse_club";
  }
  return "shopping_mall";
}

// Window that defines a facility_kind. A facility
// authored outside its window is a
// FacilityKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct FacilityKindRange185 {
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

inline FacilityKindRange185 facility_kind_range185(
    FacilityKind185 facility_kind) {
  switch (facility_kind) {
    case FacilityKind185::ShoppingMall:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case FacilityKind185::DepartmentStore:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case FacilityKind185::Supermarket:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case FacilityKind185::ConvenienceChain:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case FacilityKind185::Outlet:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case FacilityKind185::WholesaleMarket:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case FacilityKind185::BoutiqueDistrict:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case FacilityKind185::WarehouseClub:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind185 {
  EntranceGate,
  ServiceDesk,
  Atrium,
  Concourse,
  FoodCourt,
  LoadingDock,
  CheckoutBank,
  ShelfBank,
};

inline const char* node_kind_name185(NodeKind185 kind) {
  switch (kind) {
    case NodeKind185::EntranceGate: return "entrance_gate";
    case NodeKind185::ServiceDesk: return "service_desk";
    case NodeKind185::Atrium:
      return "atrium";
    case NodeKind185::Concourse: return "concourse";
    case NodeKind185::FoodCourt: return "food_court";
    case NodeKind185::LoadingDock: return "loading_dock";
    case NodeKind185::CheckoutBank: return "checkout_bank";
    case NodeKind185::ShelfBank: return "shelf_bank";
  }
  return "entrance_gate";
}

enum class LinkKind185 {
  DeliveryRoute,
  ShuttleRoute,
  Connector,
  PromoRoute,
  SupplyRoute,
  ExchangeRoute,
};

inline const char* link_kind_name185(LinkKind185 kind) {
  switch (kind) {
    case LinkKind185::DeliveryRoute: return "delivery_route";
    case LinkKind185::ShuttleRoute: return "shuttle_route";
    case LinkKind185::Connector: return "connector";
    case LinkKind185::PromoRoute:
      return "promo_route";
    case LinkKind185::SupplyRoute:
      return "supply_route";
    case LinkKind185::ExchangeRoute: return "exchange_route";
  }
  return "delivery_route";
}

enum class ChannelClass185 {
  DeliveryTruck,
  CustomerShuttle,
  SupplyVan,
  MobileStore,
  WholesaleStall,
  OnlineChannel,
};

inline const char* channel_class_name185(ChannelClass185 channel_class) {
  switch (channel_class) {
    case ChannelClass185::DeliveryTruck: return "delivery_truck";
    case ChannelClass185::CustomerShuttle: return "customer_shuttle";
    case ChannelClass185::SupplyVan: return "supply_van";
    case ChannelClass185::MobileStore: return "mobile_store";
    case ChannelClass185::WholesaleStall: return "wholesale_stall";
    case ChannelClass185::OnlineChannel: return "online_channel";
  }
  return "delivery_truck";
}

enum class GoodsClass185 {
  Empty,
  StapleGoods,
  PremiumGoods,
  BulkPack,
  MemberGoods,
  SeasonalGoods,
  DiscountGoods,
  ReserveStock,
};

inline const char* goods_class_name185(GoodsClass185 goods_class) {
  switch (goods_class) {
    case GoodsClass185::Empty: return "empty";
    case GoodsClass185::StapleGoods: return "staple_goods";
    case GoodsClass185::PremiumGoods: return "premium_goods";
    case GoodsClass185::BulkPack: return "bulk_pack";
    case GoodsClass185::MemberGoods: return "member_goods";
    case GoodsClass185::SeasonalGoods: return "seasonal_goods";
    case GoodsClass185::DiscountGoods: return "discount_goods";
    case GoodsClass185::ReserveStock: return "reserve_stock";
  }
  return "empty";
}

enum class DiagnosticKind185 {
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
  ShelfSaturationRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name185(
    DiagnosticKind185 kind) {
  switch (kind) {
    case DiagnosticKind185::DuplicateFacilityId:
      return "DuplicateFacilityId";
    case DiagnosticKind185::EmptyFacilityName:
      return "EmptyFacilityName";
    case DiagnosticKind185::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind185::FacilityKindConflict:
      return "FacilityKindConflict";
    case DiagnosticKind185::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind185::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind185::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind185::SchedulingLossConflict:
      return "SchedulingLossConflict";
    case DiagnosticKind185::ResourceImbalance:
      return "ResourceImbalance";
    case DiagnosticKind185::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind185::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind185::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind185::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind185::CongestionRisk:
      return "CongestionRisk";
    case DiagnosticKind185::ShelfSaturationRisk:
      return "ShelfSaturationRisk";
    case DiagnosticKind185::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err185(const char* name,
                          const std::string& detail) {
  return std::string("Retail185") + name + ":" + detail;
}
inline bool valid_id185(const std::string& id,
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
inline bool blank185(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free185(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp185(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node185 {
  std::string id;
  std::string name;
  NodeKind185 kind = NodeKind185::EntranceGate;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t footfall_readiness_share_milli_permille = 10000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  // Signed net resource flow: positive loading_dock
  // response or shelf_bank release, negative goods_class
  // uptake or shelf_bank filling, zero for
  // passive node kinds.
  std::int64_t net_resource_flow_milli_units_day = 0;
  // ShelfBank only: stored goods never above
  // shelf_bank capacity (CapacityExceeded).
  std::int64_t stored_goods_milli_units = 0;
  std::int64_t shelf_capacity_milli_units = 0;
  // Authored goods-class definition. Only a shelf_bank
  // authors a non-empty goods class; every other node
  // authors empty with zero stage and needs.
  GoodsClass185 goods_class = GoodsClass185::Empty;
  std::int64_t goods_stage_milli = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t staff_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node185& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           footfall_readiness_share_milli_permille == o.footfall_readiness_share_milli_permille &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           net_resource_flow_milli_units_day == o.net_resource_flow_milli_units_day &&
           stored_goods_milli_units ==
               o.stored_goods_milli_units &&
           shelf_capacity_milli_units ==
               o.shelf_capacity_milli_units &&
           goods_class == o.goods_class &&
           goods_stage_milli == o.goods_stage_milli &&
           scheduling_need_milli_units_day ==
               o.scheduling_need_milli_units_day &&
           staff_need_milli_hours_day ==
               o.staff_need_milli_hours_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link185 {
  std::string id;
  std::string name;
  LinkKind185 kind = LinkKind185::DeliveryRoute;
  ChannelClass185 channel_class = ChannelClass185::DeliveryTruck;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t leg_count_milli = 2000;
  std::int64_t shopper_capacity_milli_persons = 70000;
  std::int64_t service_radius_milli_km = 35000;
  std::int64_t scheduling_loss_share_milli_permille = 20000;
  std::int64_t scheduling_flow_milli_units_day = 1000000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  std::int64_t scheduling_loss_milli_units_day = 20000;
  bool operator==(const Link185& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           channel_class == o.channel_class && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           leg_count_milli == o.leg_count_milli &&
           shopper_capacity_milli_persons == o.shopper_capacity_milli_persons &&
           service_radius_milli_km == o.service_radius_milli_km &&
           scheduling_loss_share_milli_permille == o.scheduling_loss_share_milli_permille &&
           scheduling_flow_milli_units_day == o.scheduling_flow_milli_units_day &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           scheduling_loss_milli_units_day == o.scheduling_loss_milli_units_day;
  }
};

struct Facility185 {
  std::string id;
  std::string name;
  FacilityKind185 kind = FacilityKind185::DepartmentStore;
  std::int64_t trade_area_span_milli_km = 10000;
  std::int64_t floor_area_milli_m2 = 5000000;
  std::int64_t operational_power_milli_kw = 50000;
  std::int64_t daily_shopper_demand_milli_units = 60000000;
  // Authored daily capacity, milli units per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_service_capacity_milli_units = 120000000;
  std::int64_t resource_inbound_milli_units_day = 70000000;
  std::int64_t resource_outbound_milli_units_day = 60000000;
  std::int64_t resource_losses_milli_units_day = 10000000;
  std::int64_t availability_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node185> nodes;
  std::vector<Link185> links;
  const Node185* find_node(const std::string& node_id) const {
    for (const Node185& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link185* find_link(
      const std::string& link_id) const {
    for (const Link185& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Facility185& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           trade_area_span_milli_km == o.trade_area_span_milli_km &&
           floor_area_milli_m2 == o.floor_area_milli_m2 &&
           operational_power_milli_kw == o.operational_power_milli_kw &&
           daily_shopper_demand_milli_units ==
               o.daily_shopper_demand_milli_units &&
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

struct State185 {
  std::size_t capacity = 64;  // authored facility rows
  // Authored node / link bounds per facility.
  std::size_t max_nodes_per_facility = 128;
  std::size_t max_links_per_facility = 256;
  // Authored total-length bound per facility, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_facility = 100000000;
  std::vector<Facility185> facilities;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateFacilityId diagnostic, never used.
  const Facility185* find_facility(const std::string& id) const {
    for (const Facility185& facility : facilities)
      if (facility.id == id) return &facility;
    return nullptr;
  }
  bool operator==(const State185& o) const {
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

inline State185 make_default_state185() { return State185(); }

inline Node185 make_node185(
    const std::string& id, const std::string& name,
    NodeKind185 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t footfall_readiness_share_milli_permille,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t net_resource_flow_milli_units_day,
    std::int64_t stored_goods_milli_units = 0,
    std::int64_t shelf_capacity_milli_units = 0) {
  Node185 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.footfall_readiness_share_milli_permille = footfall_readiness_share_milli_permille;
  node.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  node.net_resource_flow_milli_units_day = net_resource_flow_milli_units_day;
  node.stored_goods_milli_units = stored_goods_milli_units;
  node.shelf_capacity_milli_units = shelf_capacity_milli_units;
  if (kind == NodeKind185::ShelfBank) {
    // Convenience goods-class definition for a goods class
    // node; set_node185 authors it atomically
    // when a different goods class is wanted.
    node.goods_class = GoodsClass185::StapleGoods;
    node.goods_stage_milli = 3000;
    node.scheduling_need_milli_units_day = 5000;
    node.staff_need_milli_hours_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link185 make_link185(
    const std::string& id, const std::string& name,
    LinkKind185 kind, ChannelClass185 channel_class,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t leg_count_milli, std::int64_t shopper_capacity_milli_persons,
    std::int64_t service_radius_milli_km,
    std::int64_t scheduling_loss_share_milli_permille,
    std::int64_t scheduling_flow_milli_units_day,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t scheduling_loss_milli_units_day) {
  Link185 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.channel_class = channel_class;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.leg_count_milli = leg_count_milli;
  link.shopper_capacity_milli_persons = shopper_capacity_milli_persons;
  link.service_radius_milli_km = service_radius_milli_km;
  link.scheduling_loss_share_milli_permille = scheduling_loss_share_milli_permille;
  link.scheduling_flow_milli_units_day = scheduling_flow_milli_units_day;
  link.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  link.scheduling_loss_milli_units_day = scheduling_loss_milli_units_day;
  return link;
}

inline Facility185 make_facility185(
    const std::string& id, const std::string& name,
    FacilityKind185 kind, std::int64_t trade_area_span_milli_km,
    std::int64_t floor_area_milli_m2,
    std::int64_t operational_power_milli_kw,
    std::int64_t daily_shopper_demand_milli_units,
    std::int64_t daily_service_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Facility185 facility;
  facility.id = id;
  facility.name = name;
  facility.kind = kind;
  facility.trade_area_span_milli_km = trade_area_span_milli_km;
  facility.floor_area_milli_m2 = floor_area_milli_m2;
  facility.operational_power_milli_kw = operational_power_milli_kw;
  facility.daily_shopper_demand_milli_units =
      daily_shopper_demand_milli_units;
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
inline std::vector<const Node185*> distinct_nodes185(
    const Facility185& facility) {
  std::vector<const Node185*> out;
  std::set<std::string> seen;
  for (const Node185& node : facility.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link185*> distinct_links185(
    const Facility185& facility) {
  std::vector<const Link185*> out;
  std::set<std::string> seen;
  for (const Link185& link : facility.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree185(const Facility185& facility,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node185* node : distinct_nodes185(facility))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link185* link :
       distinct_links185(facility)) {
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
inline std::size_t component_count185(
    const Facility185& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node185* node : distinct_nodes185(facility))
    node_ids.insert(node->id);
  for (const Link185* link :
       distinct_links185(facility)) {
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

inline std::size_t node_kind_count185(const Facility185& facility,
                                      NodeKind185 kind) {
  std::size_t count = 0;
  for (const Node185* node : distinct_nodes185(facility))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count185(
    const Facility185& facility, LinkKind185 kind) {
  std::size_t count = 0;
  for (const Link185* link :
       distinct_links185(facility))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count185(
    const Facility185& facility) {
  std::set<int> seen;
  for (const Node185* node : distinct_nodes185(facility))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count185(
    const Facility185& facility) {
  std::set<int> seen;
  for (const Link185* link :
       distinct_links185(facility))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_channel_class_count185(
    const Facility185& facility) {
  std::set<int> seen;
  for (const Link185* link :
       distinct_links185(facility))
    seen.insert(static_cast<int>(link->channel_class));
  return seen.size();
}

inline std::int64_t total_length185(
    const Facility185& facility) {
  std::int64_t total = 0;
  for (const Link185* link :
       distinct_links185(facility))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_scheduling_flow185(
    const Facility185& facility) {
  std::int64_t total = 0;
  for (const Link185* link :
       distinct_links185(facility))
    total += link->scheduling_flow_milli_units_day;
  return total;
}

inline std::int64_t total_link_scheduling_capacity185(
    const Facility185& facility) {
  std::int64_t total = 0;
  for (const Link185* link :
       distinct_links185(facility))
    total += link->scheduling_capacity_milli_units_day;
  return total;
}

// Mean link service radius, milli km; zero with
// no links.
inline std::int64_t mean_service_radius185(
    const Facility185& facility) {
  const std::size_t count = distinct_links185(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link185* link :
       distinct_links185(facility))
    total += link->service_radius_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_leg_count185(
    const Facility185& facility) {
  const std::size_t count = distinct_links185(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link185* link :
       distinct_links185(facility))
    total += link->leg_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// GoodsClass inbound minus resource outbound minus resource losses
// losses,
// milli units per day; zero is exact authored
// resource conservation.
inline std::int64_t resource_residual185(
    const Facility185& facility) {
  return facility.resource_inbound_milli_units_day -
         facility.resource_outbound_milli_units_day -
         facility.resource_losses_milli_units_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille185(
    const Facility185& facility) {
  if (facility.daily_service_capacity_milli_units <= 0) return 0;
  return facility.daily_shopper_demand_milli_units * 1000 /
         facility.daily_service_capacity_milli_units;
}

// Authored scheduling_loss at the authored entrance_gate and scheduling_loss
// share, milli units/day: scheduling_flow_milli_units_day *
// scheduling_loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored scheduling_loss is returned so no
// scheduling_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_scheduling_loss185(const Link185& link) {
  if (link.scheduling_flow_milli_units_day < 0 ||
      link.scheduling_flow_milli_units_day > kMaxLinkHaulMilliUnitsDay185 ||
      link.scheduling_loss_share_milli_permille < 0 ||
      link.scheduling_loss_share_milli_permille >
          kMaxSchedulingLossShareMilliPermille185)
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
inline std::int64_t connectivity_permille185(
    const Facility185& facility) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links185(facility).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count185(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count185(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_channel_class_count185(facility)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count185(facility);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille185(
    const Facility185& facility) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille185(facility) / 2);
  const std::int64_t score =
      connectivity_permille185(facility) - penalty;
  return score < 0 ? 0 : score;
}

// Mean goods stage over distinct shelf-bank nodes,
// milli stages; zero with no shelf-bank node.
inline std::int64_t mean_goods_stage185(
    const Facility185& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node185* node : distinct_nodes185(facility))
    if (node->kind == NodeKind185::ShelfBank) {
      total += node->goods_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock scheduling need over distinct
// shelf-bank nodes, milli units/day.
inline std::int64_t total_scheduling_need185(
    const Facility185& facility) {
  std::int64_t total = 0;
  for (const Node185* node : distinct_nodes185(facility))
    if (node->kind == NodeKind185::ShelfBank)
      total += node->scheduling_need_milli_units_day;
  return total;
}

// Mean staff need over distinct shelf-bank nodes,
// milli hours/day; zero with no shelf-bank node.
inline std::int64_t mean_staff_need185(
    const Facility185& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node185* node : distinct_nodes185(facility))
    if (node->kind == NodeKind185::ShelfBank) {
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
inline std::string validate_state185(const State185& state) {
  if (!state.authored_only)
    return detail::err185("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxFacilitys185)
    return detail::err185(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_facility < 1 ||
      state.max_nodes_per_facility > kMaxNodesPerFacility185)
    return detail::err185(
        "MaxNodesInvalid",
        "max_nodes_per_facility=" +
            std::to_string(state.max_nodes_per_facility));
  if (state.max_links_per_facility < 1 ||
      state.max_links_per_facility >
          kMaxLinksPerFacility185)
    return detail::err185(
        "MaxLinksInvalid",
        "max_links_per_facility=" +
            std::to_string(state.max_links_per_facility));
  if (state.max_total_length_per_facility < 1 ||
      state.max_total_length_per_facility > 4000000000000LL)
    return detail::err185(
        "MaxTotalLengthInvalid",
        "max_total_length_per_facility=" +
            std::to_string(state.max_total_length_per_facility));
  if (state.facilities.size() > kMaxFacilitys185)
    return detail::err185(
        "FacilityCountOverCap",
        "count=" + std::to_string(state.facilities.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Facility185& facility : state.facilities) {
    if (!detail::valid_id185(facility.id, kMaxIdLength185))
      return detail::err185("FacilityIdInvalid",
                            "id=" + facility.id);
    if (facility.name.size() > kMaxNameLength185 ||
        !detail::control_free185(facility.name))
      return detail::err185("FacilityNameInvalid",
                            "id=" + facility.id);
    if (!wide(facility.trade_area_span_milli_km) ||
        !wide(facility.floor_area_milli_m2) ||
        !wide(facility.operational_power_milli_kw) ||
        !wide(facility.daily_shopper_demand_milli_units) ||
        !wide(facility.daily_service_capacity_milli_units) ||
        !wide(facility.resource_inbound_milli_units_day) ||
        !wide(facility.resource_outbound_milli_units_day) ||
        !wide(facility.resource_losses_milli_units_day) ||
        !wide(facility.availability_share_milli_permille) ||
        !wide(facility.temperature_milli_c))
      return detail::err185("FacilityParameterInvalid",
                            "id=" + facility.id);
    if (facility.nodes.size() > kMaxNodesPerFacility185)
      return detail::err185(
          "NodeCountOverCap",
          "id=" + facility.id +
              ":count=" + std::to_string(facility.nodes.size()));
    for (const Node185& node : facility.nodes) {
      if (!detail::valid_id185(node.id, kMaxNodeIdLength185))
        return detail::err185(
            "NodeIdInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength185 ||
          !detail::control_free185(node.name))
        return detail::err185(
            "NodeNameInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.footfall_readiness_share_milli_permille) ||
          !wide(node.scheduling_capacity_milli_units_day) ||
          !wide(node.net_resource_flow_milli_units_day) ||
          !wide(node.stored_goods_milli_units) ||
          !wide(node.shelf_capacity_milli_units) ||
          !wide(node.goods_stage_milli) ||
          !wide(node.scheduling_need_milli_units_day) ||
          !wide(node.staff_need_milli_hours_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err185(
            "NodeParameterInvalid",
            "facility=" + facility.id + ":node=" + node.id);
    }
    if (facility.links.size() > kMaxLinksPerFacility185)
      return detail::err185(
          "LinkCountOverCap",
          "id=" + facility.id + ":count=" +
              std::to_string(facility.links.size()));
    for (const Link185& link : facility.links) {
      if (!detail::valid_id185(link.id, kMaxNodeIdLength185))
        return detail::err185(
            "LinkIdInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength185 ||
          !detail::control_free185(link.name))
        return detail::err185(
            "LinkNameInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (!detail::valid_id185(link.from_node,
                               kMaxNodeIdLength185) ||
          !detail::valid_id185(link.to_node,
                               kMaxNodeIdLength185))
        return detail::err185(
            "LinkNodeInvalid",
            "facility=" + facility.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.leg_count_milli) ||
          !wide(link.shopper_capacity_milli_persons) ||
          !wide(link.service_radius_milli_km) ||
          !wide(link.scheduling_loss_share_milli_permille) ||
          !wide(link.scheduling_flow_milli_units_day) ||
          !wide(link.scheduling_capacity_milli_units_day) ||
          !wide(link.scheduling_loss_milli_units_day))
        return detail::err185(
            "LinkParameterInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic185 {
  DiagnosticKind185 kind =
      DiagnosticKind185::ParameterOutOfRange;
  std::string entity;     // facility / node / link / facilities
  std::string subject;    // facility id (or facilities)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // facility row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic185 make_diagnostic185(
    DiagnosticKind185 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic185 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err185(diagnostic_kind_name185(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain185 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain185> facility_domains185(
    const Facility185& facility) {
  std::vector<ParamDomain185> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain185 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("trade_area_span_milli_km", facility.trade_area_span_milli_km,
      kMinServiceSpanMilliKm185, kMaxServiceSpanMilliKm185);
  add("floor_area_milli_m2", facility.floor_area_milli_m2,
      1, kMaxFloorAreaMilliM2185);
  add("operational_power_milli_kw", facility.operational_power_milli_kw,
      0, kMaxOperatingPowerMilliKw185);
  add("daily_shopper_demand_milli_units",
      facility.daily_shopper_demand_milli_units, 0,
      kMaxDailyShopperMilliUnits185);
  add("daily_service_capacity_milli_units",
      facility.daily_service_capacity_milli_units, 0,
      kMaxDailyShopperMilliUnits185);
  add("resource_inbound_milli_units_day",
      facility.resource_inbound_milli_units_day, 0,
      kMaxGoodsClassMilliUnitsDay185);
  add("resource_outbound_milli_units_day",
      facility.resource_outbound_milli_units_day, 0, kMaxGoodsClassMilliUnitsDay185);
  add("resource_losses_milli_units_day",
      facility.resource_losses_milli_units_day, 0,
      kMaxGoodsClassMilliUnitsDay185);
  add("availability_share_milli_permille",
      facility.availability_share_milli_permille, 0,
      kMaxAvailabilityShareMilliPermille185);
  add("temperature_milli_c", facility.temperature_milli_c,
      kMinTemperatureMilliC185, kMaxTemperatureMilliC185);
  return domains;
}
inline std::vector<ParamDomain185> node_domains185(
    const Node185& node) {
  std::vector<ParamDomain185> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain185 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM185,
      kMaxCoordinateMilliM185);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM185,
      kMaxCoordinateMilliM185);
  add("footfall_readiness_share_milli_permille",
      node.footfall_readiness_share_milli_permille,
      kMinFootfallReadinessShareMilliPermille185,
      kMaxFootfallReadinessShareMilliPermille185);
  add("scheduling_capacity_milli_units_day", node.scheduling_capacity_milli_units_day,
      0, kMaxNodeLineCapacityMilliUnitsDay185);
  add("net_resource_flow_milli_units_day", node.net_resource_flow_milli_units_day,
      -kMaxNetResourceFlowMilliUnitsDay185, kMaxNetResourceFlowMilliUnitsDay185);
  add("stored_goods_milli_units", node.stored_goods_milli_units,
      0, kMaxStoredGoodssMilliUnits185);
  add("shelf_capacity_milli_units",
      node.shelf_capacity_milli_units, 0,
      kMaxStoredGoodssMilliUnits185);
  add("goods_stage_milli", node.goods_stage_milli, 0,
      kMaxGoodsStageMilli185);
  add("scheduling_need_milli_units_day",
      node.scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay185);
  add("staff_need_milli_hours_day",
      node.staff_need_milli_hours_day, 0,
      kMaxStaffNeedMilliHoursDay185);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC185, kMaxTemperatureMilliC185);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC185, kMaxTemperatureMilliC185);
  return domains;
}
inline std::vector<ParamDomain185> link_domains185(
    const Link185& link) {
  std::vector<ParamDomain185> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain185 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm185);
  add("leg_count_milli", link.leg_count_milli,
      kMinLegCountMilli185, kMaxLegCountMilli185);
  add("shopper_capacity_milli_persons", link.shopper_capacity_milli_persons, kMinShopperCapacityMilliPersons185,
      kMaxShopperCapacityMilliPersons185);
  add("service_radius_milli_km", link.service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm185);
  add("scheduling_loss_share_milli_permille",
      link.scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille185);
  add("scheduling_flow_milli_units_day", link.scheduling_flow_milli_units_day, 0,
      kMaxLinkHaulMilliUnitsDay185);
  add("scheduling_capacity_milli_units_day",
      link.scheduling_capacity_milli_units_day, 0,
      kMaxLinkHaulMilliUnitsDay185);
  add("scheduling_loss_milli_units_day", link.scheduling_loss_milli_units_day, 0,
      kMaxSchedulingLossMilliUnitsDay185);
  return domains;
}
// First facility_kind rule the facility breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string facility_kind_conflict185(
    const Facility185& facility, std::string* field) {
  const FacilityKindRange185 range =
      facility_kind_range185(facility.kind);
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
  conflict = check("trade_area_span_milli_km",
                   facility.trade_area_span_milli_km,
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
inline std::string link_conflict185(
    const Facility185& facility, const Link185& link,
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
  if (link.kind == LinkKind185::ShuttleRoute &&
      facility.kind != FacilityKind185::DepartmentStore &&
      facility.kind != FacilityKind185::Supermarket &&
      facility.kind != FacilityKind185::ConvenienceChain &&
      facility.kind != FacilityKind185::BoutiqueDistrict)
    return conflict(
        "kind",
        std::string("kind=shuttle_route:facility_kind=") +
            facility_kind_name185(facility.kind) +
            ":expected=department_store_or_supermarket_or_"
            "convenience_chain_or_boutique_district");
  if (link.channel_class == ChannelClass185::WholesaleStall &&
      facility.kind != FacilityKind185::WholesaleMarket &&
      facility.kind != FacilityKind185::Supermarket &&
      facility.kind != FacilityKind185::ConvenienceChain)
    return conflict(
        "channel_class",
        std::string("channel_class=wholesale_stall:facility_kind=") +
            facility_kind_name185(facility.kind) +
            ":expected=wholesale_market_or_supermarket_or_"
            "convenience_chain");
  if (facility.kind == FacilityKind185::WholesaleMarket &&
      link.channel_class != ChannelClass185::WholesaleStall)
    return conflict(
        "channel_class",
        std::string("channel_class=") +
            channel_class_name185(link.channel_class) +
            ":facility_kind=wholesale_market:expected=wholesale_stall");
  if (facility.kind == FacilityKind185::Outlet &&
      link.service_radius_milli_km >
          kMaxOutletServiceRadiusMilliDm185)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=outlet:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxOutletServiceRadiusMilliDm185));
  if (facility.kind == FacilityKind185::WarehouseClub &&
      link.service_radius_milli_km >
          kMaxWarehouseClubServiceRadiusMilliDm185)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=warehouse_club:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxWarehouseClubServiceRadiusMilliDm185));
  if (facility.kind == FacilityKind185::WholesaleMarket &&
      link.scheduling_loss_share_milli_permille >
          kMaxWholesaleMarketSchedulingLossShareMilliPermille185)
    return conflict(
        "scheduling_loss_share_milli_permille",
        "facility_kind=wholesale_market:scheduling_loss_share_milli_permille=" +
            std::to_string(link.scheduling_loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxWholesaleMarketSchedulingLossShareMilliPermille185));
  if (link.service_radius_milli_km >= 0 &&
      link.service_radius_milli_km <
          facility.trade_area_span_milli_km &&
      facility.trade_area_span_milli_km >=
          kMinServiceSpanMilliKm185 &&
      facility.trade_area_span_milli_km <=
          kMaxServiceSpanMilliKm185)
    return conflict(
        "service_radius_milli_km",
        "service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":trade_area_span_milli_km=" +
            std::to_string(facility.trade_area_span_milli_km) +
            ":expected=rating_at_least_nominal");
  if (link.leg_count_milli % 1000 != 0)
    return conflict(
        "leg_count_milli",
        "leg_count_milli=" +
            std::to_string(link.leg_count_milli) +
            ":expected=whole_segments");
  const Node185* from = facility.find_node(link.from_node);
  const Node185* to = facility.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind185::PromoRoute &&
        from->kind != NodeKind185::Atrium &&
        to->kind != NodeKind185::Atrium)
      return conflict(
          "kind",
          "kind=promo_route:from_kind=" +
              std::string(node_kind_name185(from->kind)) +
              ":to_kind=" + node_kind_name185(to->kind) +
              ":expected=atrium_node_at_an_end");
    if (link.kind == LinkKind185::SupplyRoute &&
        from->kind != NodeKind185::Concourse &&
        from->kind != NodeKind185::FoodCourt &&
        to->kind != NodeKind185::Concourse &&
        to->kind != NodeKind185::FoodCourt)
      return conflict(
          "kind",
          "kind=supply_route:from_kind=" +
              std::string(node_kind_name185(from->kind)) +
              ":to_kind=" + node_kind_name185(to->kind) +
              ":expected=concourse_or_food_court_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored scheduling_loss disagrees with entrance_gate times
// scheduling-loss share; empty when it agrees within ten
// percent plus 1000 milli units/day.
inline std::string scheduling_loss_conflict185(
    const Link185& link, std::string* field) {
  const std::int64_t expected =
      expected_scheduling_loss185(link);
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
inline std::string link_signature185(
    const Link185& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name185(link.kind) + "|" +
         channel_class_name185(link.channel_class) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.leg_count_milli) + "|" +
         std::to_string(link.shopper_capacity_milli_persons) + "|" +
         std::to_string(link.service_radius_milli_km) + "|" +
         std::to_string(link.scheduling_loss_share_milli_permille) + "|" +
         std::to_string(link.scheduling_flow_milli_units_day) + "|" +
         std::to_string(link.scheduling_capacity_milli_units_day) + "|" +
         std::to_string(link.scheduling_loss_milli_units_day);
}
}  // namespace detail

inline std::vector<Diagnostic185> diagnostics185(
    const State185& state) {
  std::vector<Diagnostic185> out;
  if (state.facilities.size() > state.capacity) {
    out.push_back(detail::make_diagnostic185(
        DiagnosticKind185::CapacityExceeded, "facilities",
        "facilities", "capacity", state.facilities.size(), 0,
        "facilities=" + std::to_string(state.facilities.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility185& facility = state.facilities[i];
    if (!seen_facilities.insert(facility.id).second) {
      out.push_back(detail::make_diagnostic185(
          DiagnosticKind185::DuplicateFacilityId, "facility",
          facility.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank185(facility.name)) {
      out.push_back(detail::make_diagnostic185(
          DiagnosticKind185::EmptyFacilityName, "facility",
          facility.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain185& domain :
         detail::facility_domains185(facility)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic185(
          DiagnosticKind185::ParameterOutOfRange, "facility",
          facility.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::facility_kind_conflict185(facility, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic185(
          DiagnosticKind185::FacilityKindConflict, "facility",
          facility.id, conflict_field, i, 0,
          std::string("facility_kind=") +
              facility_kind_name185(facility.kind) + ":" +
              conflict));
    }
    if (resource_residual185(facility) != 0) {
      out.push_back(detail::make_diagnostic185(
          DiagnosticKind185::ResourceImbalance, "facility",
          facility.id, "resource_inbound_milli_units_day", i, 0,
          "resource_inbound_milli_units_day=" +
              std::to_string(facility.resource_inbound_milli_units_day) +
              ":resource_outbound_milli_units_day=" +
              std::to_string(facility.resource_outbound_milli_units_day) +
              ":resource_losses_milli_units_day=" +
              std::to_string(
                  facility.resource_losses_milli_units_day) +
              ":residual=" +
              std::to_string(resource_residual185(facility)) +
              ":expected=supply_equals_resource_outbound_plus_losses"));
    }
    if (facility.daily_shopper_demand_milli_units >
        facility.daily_service_capacity_milli_units) {
      out.push_back(detail::make_diagnostic185(
          DiagnosticKind185::CapacityExceeded, "facility",
          facility.id, "daily_service_capacity_milli_units", i, 0,
          "daily_shopper_demand_milli_units=" +
              std::to_string(
                  facility.daily_shopper_demand_milli_units) +
              ":daily_service_capacity_milli_units=" +
              std::to_string(
                  facility.daily_service_capacity_milli_units)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node185& node : facility.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node185& node = facility.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::DuplicateNodeId, "node",
            facility.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain185& domain :
           detail::node_domains185(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::ParameterOutOfRange, "node",
            facility.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree185(facility, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::IsolatedNode, "node", facility.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name185(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind185::ServiceDesk &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=service_desk:degree=" +
                std::to_string(degree) +
                ":expected=service_desk_degree_one"));
      } else if (node.kind == NodeKind185::EntranceGate &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=entrance_gate:degree=" +
                std::to_string(degree) +
                ":expected=scheduling_degree_at_least_two"));
      }
      // Net resource flow sign must agree with the node kind:
      // loading_dock >= 0, checkout_bank <= 0, passive
      // exactly 0, shelf_bank either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind185::LoadingDock &&
          node.kind != NodeKind185::CheckoutBank &&
          node.kind != NodeKind185::ShelfBank;
      if ((node.kind == NodeKind185::LoadingDock &&
           node.net_resource_flow_milli_units_day < 0) ||
          (node.kind == NodeKind185::CheckoutBank &&
           node.net_resource_flow_milli_units_day > 0) ||
          (passive && node.net_resource_flow_milli_units_day != 0)) {
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::TopologyConflict, "node",
            facility.id, node.id + ":net_resource_flow_milli_units_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name185(node.kind) +
                ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":expected=net_flow_sign_matches_kind"));
      }
      if (node.net_resource_flow_milli_units_day >
              node.scheduling_capacity_milli_units_day ||
          node.net_resource_flow_milli_units_day <
              -node.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::CapacityExceeded, "node",
            facility.id, node.id + ":scheduling_capacity_milli_units_day",
            i, s,
            "node=" + node.id + ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":scheduling_capacity_milli_units_day=" +
                std::to_string(node.scheduling_capacity_milli_units_day)));
      }
      if (node.kind != NodeKind185::ShelfBank &&
          (node.stored_goods_milli_units != 0 ||
           node.shelf_capacity_milli_units != 0)) {
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::TopologyConflict, "node",
            facility.id, node.id + ":stored_goods_milli_units",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name185(node.kind) +
                ":stored_goods_milli_units=" +
                std::to_string(node.stored_goods_milli_units) +
                ":shelf_capacity_milli_units=" +
                std::to_string(
                    node.shelf_capacity_milli_units) +
                ":expected=shelf_bank_node_only"));
      }
      if (node.kind == NodeKind185::ShelfBank &&
          node.net_resource_flow_milli_units_day != 0 &&
          node.shelf_capacity_milli_units == 0) {
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::TopologyConflict, "node",
            facility.id, node.id + ":shelf_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":kind=shelf_bank:net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":shelf_capacity_milli_units=0"
                ":expected=shelf_capacity_for_net_flow"));
      }
      if (node.stored_goods_milli_units >
          node.shelf_capacity_milli_units) {
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::CapacityExceeded, "node",
            facility.id, node.id + ":shelf_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":stored_goods_milli_units=" +
                std::to_string(node.stored_goods_milli_units) +
                ":shelf_capacity_milli_units=" +
                std::to_string(
                    node.shelf_capacity_milli_units)));
      }
      // GoodsClass definition agreement, congestion,
      // shelf_saturation and temperature window.
      const bool shelf_bank =
          node.kind == NodeKind185::ShelfBank;
      if ((shelf_bank && node.goods_class == GoodsClass185::Empty) ||
          (!shelf_bank && node.goods_class != GoodsClass185::Empty) ||
          (shelf_bank &&
           (node.goods_stage_milli < 1000 ||
            node.scheduling_need_milli_units_day <= 0 ||
            node.staff_need_milli_hours_day <= 0)) ||
          (!shelf_bank &&
           (node.goods_stage_milli != 0 ||
            node.scheduling_need_milli_units_day != 0 ||
            node.staff_need_milli_hours_day != 0))) {
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::TopologyConflict, "node",
            facility.id, node.id + ":goods_class", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name185(node.kind) +
                ":goods_class=" + goods_class_name185(node.goods_class) +
                ":goods_stage_milli=" +
                std::to_string(node.goods_stage_milli) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":staff_need_milli_hours_day=" +
                std::to_string(
                    node.staff_need_milli_hours_day) +
                ":expected=goods_class_definition_matches_kind"));
      }
      if (shelf_bank && node.goods_class != GoodsClass185::Empty &&
          node.scheduling_need_milli_units_day > 0 &&
          node.footfall_readiness_share_milli_permille <
              node.scheduling_need_milli_units_day *
                  kCongestionPerSchedulingNeed185) {
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::CongestionRisk, "node", facility.id,
            node.id + ":footfall_readiness_share_milli_permille", i, s,
            "node=" + node.id +
                ":goods_class=" + goods_class_name185(node.goods_class) +
                ":footfall_readiness_share_milli_permille=" +
                std::to_string(
                    node.footfall_readiness_share_milli_permille) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":expected=footfall_readiness_share_at_least_twenty_per_"
                "scheduling_need"));
      }
      // ShelfSaturation: stored goods above 900 permille
      // of shelf capacity; premium_goods goods_class and
      // wholesale_market facilities are exempt.
      if (shelf_bank && node.goods_class != GoodsClass185::Empty &&
          node.goods_class != GoodsClass185::PremiumGoods &&
          facility.kind != FacilityKind185::WholesaleMarket &&
          node.shelf_capacity_milli_units > 0 &&
          node.stored_goods_milli_units * 1000 >
              kShelfSaturationStoragePermille185 *
                  node.shelf_capacity_milli_units) {
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::ShelfSaturationRisk, "node", facility.id,
            node.id + ":stored_goods_milli_units", i, s,
            "node=" + node.id +
                ":goods_class=" + goods_class_name185(node.goods_class) +
                ":stored_goods_milli_units=" +
                std::to_string(node.stored_goods_milli_units) +
                ":shelf_capacity_milli_units=" +
                std::to_string(
                    node.shelf_capacity_milli_units) +
                ":expected=stored_at_most_900_permille_of_"
                "shelf_capacity_or_premium_goods_or_"
                "wholesale_market_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (shelf_bank && node.goods_class != GoodsClass185::Empty &&
           (facility.temperature_milli_c <
                node.temp_min_milli_c ||
            facility.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::TemperatureConflict, "node",
            facility.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":goods_class=" + goods_class_name185(node.goods_class) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":facility_temperature_milli_c=" +
                std::to_string(facility.temperature_milli_c) +
                ":expected=ambient_inside_goods_class_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link185& link = facility.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::DuplicateLink, "link",
            facility.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature185(link))
               .second) {
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::DuplicateLink, "link",
            facility.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain185& domain :
           detail::link_domains185(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::ParameterOutOfRange, "link",
            facility.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict185(facility, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::TopologyConflict, "link",
            facility.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::scheduling_loss_conflict185(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::SchedulingLossConflict, "link",
            facility.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.scheduling_flow_milli_units_day >
          link.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::CapacityExceeded, "link",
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
        out.push_back(detail::make_diagnostic185(
            DiagnosticKind185::DanglingNode, "link",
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
    const std::size_t components = component_count185(facility);
    if (components > 1) {
      out.push_back(detail::make_diagnostic185(
          DiagnosticKind185::DisconnectedComponent, "facility",
          facility.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (facility.nodes.size() > state.max_nodes_per_facility) {
      out.push_back(detail::make_diagnostic185(
          DiagnosticKind185::CapacityExceeded, "facility",
          facility.id, "nodes", i, facility.nodes.size(),
          "nodes=" + std::to_string(facility.nodes.size()) +
              ":max_nodes_per_facility=" +
              std::to_string(state.max_nodes_per_facility)));
    }
    if (facility.links.size() >
        state.max_links_per_facility) {
      out.push_back(detail::make_diagnostic185(
          DiagnosticKind185::CapacityExceeded, "facility",
          facility.id, "links", i, facility.links.size(),
          "links=" +
              std::to_string(facility.links.size()) +
              ":max_links_per_facility=" +
              std::to_string(state.max_links_per_facility)));
    }
    const std::int64_t total = total_length185(facility);
    if (total > state.max_total_length_per_facility) {
      out.push_back(detail::make_diagnostic185(
          DiagnosticKind185::CapacityExceeded, "facility",
          facility.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_facility=" +
              std::to_string(state.max_total_length_per_facility)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count185(const State185& state) {
  return diagnostics185(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, facility_kind conflict, entrance_gate imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason185(
    const State185& state, const std::string& facility_id) {
  std::size_t rows = 0;
  for (const Facility185& row : state.facilities)
    if (row.id == facility_id) ++rows;
  if (rows > 1) return "DuplicateFacilityId";
  for (const Diagnostic185& diagnostic :
       diagnostics185(state)) {
    if (diagnostic.subject != facility_id) continue;
    if (diagnostic.kind == DiagnosticKind185::EmptyFacilityName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind185::DuplicateFacilityId)
      continue;
    return diagnostic_kind_name185(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct FacilityEvaluation185 {
  std::string facility_id;
  bool known = false;
  bool withheld = true;
  FacilityKind185 kind = FacilityKind185::DepartmentStore;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t scheduling_count = 0;
  std::size_t loading_dock_count = 0;
  std::size_t checkout_bank_count = 0;
  std::size_t shelf_bank_count = 0;
  std::int64_t total_net_resource_flow_milli_units_day = 0;
  std::int64_t total_stored_goods_milli_units = 0;
  std::int64_t total_shelf_capacity_milli_units = 0;
  std::int64_t case_fill_permille = 0;
  std::int64_t mean_goods_stage_milli = 0;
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

inline FacilityEvaluation185 evaluate_facility185(
    const State185& state, const std::string& facility_id) {
  FacilityEvaluation185 evaluation;
  evaluation.facility_id = facility_id;
  const Facility185* facility = state.find_facility(facility_id);
  if (facility == nullptr) {
    evaluation.status = detail::err185(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=UnknownFacility");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = facility->kind;
  evaluation.node_count = distinct_nodes185(*facility).size();
  evaluation.link_count =
      distinct_links185(*facility).size();
  evaluation.component_count = component_count185(*facility);
  evaluation.scheduling_count =
      node_kind_count185(*facility, NodeKind185::EntranceGate);
  evaluation.loading_dock_count =
      node_kind_count185(*facility, NodeKind185::LoadingDock);
  evaluation.checkout_bank_count =
      node_kind_count185(*facility, NodeKind185::CheckoutBank);
  evaluation.shelf_bank_count =
      node_kind_count185(*facility, NodeKind185::ShelfBank);
  for (const Node185* node : distinct_nodes185(*facility)) {
    evaluation.total_net_resource_flow_milli_units_day +=
        node->net_resource_flow_milli_units_day;
    evaluation.total_stored_goods_milli_units +=
        node->stored_goods_milli_units;
    evaluation.total_shelf_capacity_milli_units +=
        node->shelf_capacity_milli_units;
  }
  if (evaluation.total_shelf_capacity_milli_units > 0)
    evaluation.case_fill_permille =
        evaluation.total_stored_goods_milli_units * 1000 /
        evaluation.total_shelf_capacity_milli_units;
  evaluation.mean_goods_stage_milli =
      mean_goods_stage185(*facility);
  evaluation.total_scheduling_need_milli_units_day =
      total_scheduling_need185(*facility);
  evaluation.mean_staff_need_milli_hours_day =
      mean_staff_need185(*facility);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count185(*facility);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count185(*facility);
  evaluation.distinct_channel_class_count =
      distinct_channel_class_count185(*facility);
  evaluation.total_length_milli_km = total_length185(*facility);
  evaluation.total_link_scheduling_flow_milli_units_day =
      total_link_scheduling_flow185(*facility);
  evaluation.total_link_scheduling_capacity_milli_units_day =
      total_link_scheduling_capacity185(*facility);
  evaluation.mean_service_radius_milli_km =
      mean_service_radius185(*facility);
  evaluation.mean_leg_count_milli =
      mean_leg_count185(*facility);
  evaluation.resource_residual_milli_units_day =
      resource_residual185(*facility);
  evaluation.demand_ratio_permille =
      demand_ratio_permille185(*facility);
  evaluation.connectivity_permille =
      connectivity_permille185(*facility);
  evaluation.health_permille = health_permille185(*facility);
  const std::string reason =
      detail::withheld_reason185(state, facility_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err185(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct FacilityRow185 {
  std::string facility_id;
  std::string name;
  std::string kind;
  std::int64_t floor_area_milli_m2 = 0;
  std::int64_t operational_power_milli_kw = 0;
  std::int64_t daily_shopper_demand_milli_units = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t checkout_bank_count = 0;
  std::int64_t mean_goods_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<FacilityRow185> facility_rows185(
    const State185& state) {
  const std::vector<Diagnostic185> diagnostics =
      diagnostics185(state);
  std::vector<FacilityRow185> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility185& facility = state.facilities[i];
    FacilityRow185 row;
    row.facility_id = facility.id;
    row.name = facility.name;
    row.kind = facility_kind_name185(facility.kind);
    row.floor_area_milli_m2 = facility.floor_area_milli_m2;
    row.operational_power_milli_kw = facility.operational_power_milli_kw;
    row.daily_shopper_demand_milli_units =
        facility.daily_shopper_demand_milli_units;
    row.node_count = distinct_nodes185(facility).size();
    row.link_count = distinct_links185(facility).size();
    row.checkout_bank_count =
        node_kind_count185(facility, NodeKind185::CheckoutBank);
    row.mean_goods_stage_milli =
        mean_goods_stage185(facility);
    row.connectivity_permille =
        connectivity_permille185(facility);
    row.demand_ratio_permille =
        demand_ratio_permille185(facility);
    row.status = "ok";
    for (const Diagnostic185& diagnostic : diagnostics) {
      if (diagnostic.subject == facility.id &&
          diagnostic.index == i &&
          diagnostic.entity != "facilities") {
        row.status = diagnostic_kind_name185(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(facility.id).second && row.status == "ok")
      row.status = "DuplicateFacilityId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow185 {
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

inline std::vector<LinkRow185> link_rows185(
    const State185& state) {
  const std::vector<Diagnostic185> diagnostics =
      diagnostics185(state);
  std::vector<LinkRow185> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility185& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link185& link = facility.links[s];
      LinkRow185 row;
      row.facility_id = facility.id;
      row.link_id = link.id;
      row.kind = link_kind_name185(link.kind);
      row.channel_class = channel_class_name185(link.channel_class);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.service_radius_milli_km = link.service_radius_milli_km;
      row.scheduling_flow_milli_units_day = link.scheduling_flow_milli_units_day;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic185& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name185(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow185 {
  std::string facility_id;
  std::string node_id;
  std::string kind;
  std::string goods_class;
  std::int64_t goods_stage_milli = 0;
  std::int64_t footfall_readiness_share_milli_permille = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t staff_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow185> node_rows185(
    const State185& state) {
  const std::vector<Diagnostic185> diagnostics =
      diagnostics185(state);
  std::vector<NodeRow185> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility185& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node185& node = facility.nodes[s];
      NodeRow185 row;
      row.facility_id = facility.id;
      row.node_id = node.id;
      row.kind = node_kind_name185(node.kind);
      row.goods_class = goods_class_name185(node.goods_class);
      row.goods_stage_milli = node.goods_stage_milli;
      row.footfall_readiness_share_milli_permille =
          node.footfall_readiness_share_milli_permille;
      row.scheduling_need_milli_units_day =
          node.scheduling_need_milli_units_day;
      row.staff_need_milli_hours_day =
          node.staff_need_milli_hours_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic185& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name185(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary185 {
  std::size_t facility_count = 0;
  std::size_t distinct_facility_count = 0;
  std::size_t node_count = 0;     // distinct facilities/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct facilities (a
  // withheld facility still contributes its authored
  // numbers here, as in road167; the per-facility
  // evaluation is what withholds).
  std::int64_t total_daily_shopper_demand_milli_units = 0;
  std::int64_t mean_daily_shopper_demand_milli_units = 0;
  std::int64_t total_floor_area_milli_m2 = 0;
  std::int64_t mean_floor_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_resource_outbound_milli_units_day = 0;
  std::int64_t total_resource_inbound_milli_units_day = 0;
  std::int64_t total_resource_losses_milli_units_day = 0;
  std::int64_t total_stored_goods_milli_units = 0;
  std::int64_t total_shelf_capacity_milli_units = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t checkout_bank_count = 0;
  std::size_t shelf_bank_count = 0;
  std::int64_t mean_goods_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::size_t withheld_facility_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t facility_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary185 summary185(const State185& state) {
  Summary185 summary;
  summary.facility_count = state.facilities.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t goods_stage_sum = 0;
  std::set<std::string> seen;
  for (const Facility185& facility : state.facilities) {
    if (!seen.insert(facility.id).second) continue;
    ++summary.distinct_facility_count;
    summary.node_count += distinct_nodes185(facility).size();
    summary.link_count +=
        distinct_links185(facility).size();
    summary.total_daily_shopper_demand_milli_units +=
        facility.daily_shopper_demand_milli_units;
    summary.total_floor_area_milli_m2 +=
        facility.floor_area_milli_m2;
    summary.total_length_milli_km += total_length185(facility);
    summary.total_resource_outbound_milli_units_day +=
        facility.resource_outbound_milli_units_day;
    summary.total_resource_inbound_milli_units_day +=
        facility.resource_inbound_milli_units_day;
    summary.total_resource_losses_milli_units_day +=
        facility.resource_losses_milli_units_day;
    for (const Node185* node : distinct_nodes185(facility)) {
      summary.total_stored_goods_milli_units +=
          node->stored_goods_milli_units;
      summary.total_shelf_capacity_milli_units +=
          node->shelf_capacity_milli_units;
    }
    temperature_sum += facility.temperature_milli_c;
    connectivity_sum += connectivity_permille185(facility);
    summary.checkout_bank_count +=
        node_kind_count185(facility, NodeKind185::CheckoutBank);
    summary.shelf_bank_count +=
        node_kind_count185(facility, NodeKind185::ShelfBank);
    summary.total_scheduling_need_milli_units_day +=
        total_scheduling_need185(facility);
    for (const Node185* node : distinct_nodes185(facility))
      if (node->kind == NodeKind185::ShelfBank)
        goods_stage_sum += node->goods_stage_milli;
    if (evaluate_facility185(state, facility.id).withheld)
      ++summary.withheld_facility_count;
  }
  if (summary.distinct_facility_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_facility_count);
    summary.mean_daily_shopper_demand_milli_units =
        summary.total_daily_shopper_demand_milli_units / distinct;
    summary.mean_floor_area_milli_m2 =
        summary.total_floor_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.shelf_bank_count > 0)
    summary.mean_goods_stage_milli =
        goods_stage_sum /
        static_cast<std::int64_t>(summary.shelf_bank_count);
  const std::vector<Diagnostic185> diagnostics =
      diagnostics185(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic185& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind185::CapacityExceeded)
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
// on its delivery_route link (ParameterOutOfRange);
// windowless_supermarket authors a availability
// share under the supermarket window
// (FacilityKindConflict); imbalanced_department_store
// authors resource inbound above resource outbound
// plus resource losses (ResourceImbalance);
// dangling_department_store authors a exchange_route link
// into a node that does not
// exist (DanglingNode); disconnected_department_store
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_shopping_mall row stands last
// (DuplicateFacilityId). north_shopping_mall,
// coastal_department_store, harbor_supermarket,
// river_convenience_chain and wholesale_market_site are clean.
// Known total daily shopper demand 380000000
// milli units, mean daily shopper demand 38000000,
// total floor area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct facilities; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the availability share
// into the supermarket window, rebalances
// resource outbound to resource inbound minus resource losses
// losses, repoints the dangling exchange_route at
// the loading_dock node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten facilities, 60 nodes, 51 links,
// total length 219001 milli km, total
// resource outbound 390000000 milli units per day,
// mean connectivity 856 permille.
inline State185 make_demo_state185() {
  State185 state;
  state.capacity = 64;
  state.max_nodes_per_facility = 128;
  state.max_links_per_facility = 256;
  state.max_total_length_per_facility = 100000000;

  // Standard six-node / five-link facility:
  // loading_dock, food_court, atrium,
  // checkout_bank, shelf_bank (staple_goods goods_class,
  // stored goods stage),
  // shelf_bank and service_desk nodes; delivery_route,
  // promo_route, shuttle_route (delivery_route outside
  // shuttle_route facility kinds), connector and
  // exchange_route links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, FacilityKind185 kind,
                           std::int64_t trade_area_span,
                           std::int64_t area,
                           std::int64_t operational_power,
                           std::int64_t demand,
                           std::int64_t capacity,
                           std::int64_t inbound,
                           std::int64_t resource_outbound,
                           std::int64_t resource_losses,
                           std::int64_t availability_window,
                           std::int64_t temperature) {
    Facility185 facility = make_facility185(
        id, id, kind, trade_area_span, area, operational_power, demand,
        capacity, inbound, resource_outbound, resource_losses, availability_window,
        temperature);
    const bool shuttle_route_ok =
        kind == FacilityKind185::DepartmentStore ||
        kind == FacilityKind185::Supermarket ||
        kind == FacilityKind185::ConvenienceChain ||
        kind == FacilityKind185::BoutiqueDistrict;
    const bool wholesale_market = kind == FacilityKind185::WholesaleMarket;
    const std::int64_t share = wholesale_market ? 10000 : 20000;
    const std::int64_t scheduling_loss = 1000000 * share / 1000000;
    const ChannelClass185 main_channel_class =
        wholesale_market ? ChannelClass185::WholesaleStall
             : (kind == FacilityKind185::ShoppingMall
                    ? ChannelClass185::SupplyVan
                    : ChannelClass185::DeliveryTruck);
    const ChannelClass185 connector_channel_class =
        wholesale_market ? ChannelClass185::WholesaleStall : ChannelClass185::SupplyVan;
    facility.nodes.push_back(make_node185(
        "loading_dock_node", "LoadingDock", NodeKind185::LoadingDock,
        -12000000, 0, trade_area_span, 5000000, 4000000));
    facility.nodes.push_back(make_node185(
        "food_court_node", "FoodCourt", NodeKind185::FoodCourt,
        -4000000, 0, trade_area_span, 6000000, 0));
    facility.nodes.push_back(make_node185(
        "atrium_node", "Atrium",
        NodeKind185::Atrium, 0, 0, trade_area_span, 4000000, 0));
    facility.nodes.push_back(make_node185(
        "checkout_bank", "CheckoutBank", NodeKind185::CheckoutBank, 6000000, 0,
        trade_area_span, 3000000, -2500000));
    facility.nodes.push_back(make_node185(
        "shelf_bank_node", "ShelfBank", NodeKind185::ShelfBank,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    facility.nodes.push_back(make_node185(
        "service_desk_node", "ServiceDesk", NodeKind185::ServiceDesk, 10000000,
        0, trade_area_span, 1000000, 0));
    facility.links.push_back(make_link185(
        "inbound_raw", "Inbound promo route", LinkKind185::DeliveryRoute,
        main_channel_class, "loading_dock_node", "food_court_node", 12000, 2000,
        70000, trade_area_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link185(
        "promo_route", "Access link",
        LinkKind185::PromoRoute,
        wholesale_market ? ChannelClass185::WholesaleStall : ChannelClass185::CustomerShuttle,
        "food_court_node", "atrium_node", 2000, 2000, 70000, trade_area_span,
        share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link185(
        "checkout_bank_feed", "CheckoutBank feed",
        shuttle_route_ok ? LinkKind185::ShuttleRoute : LinkKind185::DeliveryRoute,
        main_channel_class, "atrium_node", "checkout_bank", 5000, 2000,
        70000, trade_area_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link185(
        "shelf_bank_tie", "ShelfBank connector", LinkKind185::Connector,
        connector_channel_class, "food_court_node", "shelf_bank_node", 3000, 2000,
        70000, trade_area_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link185(
        "service_desk_exchange_route", "ServiceDesk exchange_route link", LinkKind185::ExchangeRoute,
        wholesale_market ? ChannelClass185::WholesaleStall
             : (kind == FacilityKind185::ShoppingMall
                    ? ChannelClass185::MobileStore
                    : ChannelClass185::DeliveryTruck),
        "checkout_bank", "service_desk_node", 1000, 2000, 70000, trade_area_span,
        share, 1000000, 2000000, scheduling_loss));
    return facility;
  };

  Facility185 north = standard(
      "north_shopping_mall", FacilityKind185::ShoppingMall, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Facility185 city = standard(
      "coastal_department_store", FacilityKind185::DepartmentStore, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Facility185 harbor = standard(
      "harbor_supermarket", FacilityKind185::Supermarket, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Facility185 river = standard(
      "river_convenience_chain", FacilityKind185::ConvenienceChain, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Facility185 wholesale_market_site = standard(
      "wholesale_market_site", FacilityKind185::WholesaleMarket, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Facility185 broken = standard(
      "broken_main", FacilityKind185::DepartmentStore, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Facility185 windowless = standard(
      "windowless_supermarket", FacilityKind185::Supermarket, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Facility185 imbalanced = standard(
      "imbalanced_department_store", FacilityKind185::DepartmentStore,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Facility185 dangling = standard(
      "dangling_department_store", FacilityKind185::DepartmentStore,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link185(
      "ghost_exchange_route", "Ghost exchange_route link", LinkKind185::ExchangeRoute,
      ChannelClass185::DeliveryTruck, "food_court_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Facility185 split = standard(
      "disconnected_department_store", FacilityKind185::DepartmentStore,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: loading_dock/food_court/atrium and
  // checkout_bank/shelf_bank/service_desk (the
  // dangling facility carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "checkout_bank";
  split.links[2].to_node = "shelf_bank_node";
  split.links[3].from_node = "shelf_bank_node";
  split.links[3].to_node = "service_desk_node";

  state.facilities.push_back(north);
  state.facilities.push_back(city);
  state.facilities.push_back(harbor);
  state.facilities.push_back(river);
  state.facilities.push_back(wholesale_market_site);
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
inline bool safe_byte185(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text185(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte185(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text185(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte185(static_cast<unsigned char>(c)))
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
    if (safe_byte185(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines185(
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
inline std::vector<std::string> split_fields185(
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
inline bool field_value185(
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
inline bool parse_u64_185(const std::string& text,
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
inline bool parse_i64_185(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_185(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag185(const std::string& text, bool* out) {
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
inline std::string malformed185(const std::string& where) {
  return err185("Malformed", where);
}
inline bool facility_kind_from185(const std::string& name,
                             FacilityKind185* out) {
  const FacilityKind185 all[] = {
      FacilityKind185::ShoppingMall,   FacilityKind185::DepartmentStore,
      FacilityKind185::Supermarket, FacilityKind185::ConvenienceChain,
      FacilityKind185::Outlet,     FacilityKind185::WholesaleMarket,
      FacilityKind185::BoutiqueDistrict,    FacilityKind185::WarehouseClub};
  for (FacilityKind185 value : all)
    if (name == facility_kind_name185(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from185(const std::string& name,
                              NodeKind185* out) {
  const NodeKind185 all[] = {
      NodeKind185::EntranceGate,    NodeKind185::ServiceDesk,
      NodeKind185::Atrium,      NodeKind185::Concourse,
      NodeKind185::FoodCourt, NodeKind185::LoadingDock,
      NodeKind185::CheckoutBank,      NodeKind185::ShelfBank};
  for (NodeKind185 value : all)
    if (name == node_kind_name185(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from185(const std::string& name,
                                 LinkKind185* out) {
  const LinkKind185 all[] = {
      LinkKind185::DeliveryRoute, LinkKind185::ShuttleRoute,
      LinkKind185::Connector, LinkKind185::PromoRoute,
      LinkKind185::SupplyRoute,   LinkKind185::ExchangeRoute};
  for (LinkKind185 value : all)
    if (name == link_kind_name185(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool channel_class_from185(const std::string& name,
                            ChannelClass185* out) {
  const ChannelClass185 all[] = {
      ChannelClass185::DeliveryTruck, ChannelClass185::CustomerShuttle,
      ChannelClass185::SupplyVan,  ChannelClass185::MobileStore,
      ChannelClass185::WholesaleStall,    ChannelClass185::OnlineChannel};
  for (ChannelClass185 value : all)
    if (name == channel_class_name185(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool goods_class_from185(const std::string& name,
                         GoodsClass185* out) {
  const GoodsClass185 all[] = {
      GoodsClass185::Empty,   GoodsClass185::StapleGoods,
      GoodsClass185::PremiumGoods,     GoodsClass185::BulkPack,
      GoodsClass185::MemberGoods,  GoodsClass185::SeasonalGoods,
      GoodsClass185::DiscountGoods, GoodsClass185::ReserveStock};
  for (GoodsClass185 value : all)
    if (name == goods_class_name185(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link185(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed185(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_185(link.substr(prefix.size()), &parsed)) {
    *error = malformed185(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed185(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize185(const State185& state) {
  std::string out = "weftforge-retail185 1\n";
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
  for (const Facility185& facility : state.facilities) {
    out += "facility id=" + facility.id;
    out += " name=" + detail::encode_text185(facility.name);
    out += " facility_kind=";
    out += facility_kind_name185(facility.kind);
    out += " trade_area_span_milli_km=" +
           std::to_string(facility.trade_area_span_milli_km);
    out += " floor_area_milli_m2=" +
           std::to_string(facility.floor_area_milli_m2);
    out += " operational_power_milli_kw=" +
           std::to_string(facility.operational_power_milli_kw);
    out += " daily_shopper_demand_milli_units=" +
           std::to_string(facility.daily_shopper_demand_milli_units);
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
    for (const Node185& node : facility.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text185(node.name);
      out += " kind=";
      out += node_kind_name185(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " footfall_readiness_share_milli_permille=" +
             std::to_string(node.footfall_readiness_share_milli_permille);
      out += " scheduling_capacity_milli_units_day=" +
             std::to_string(node.scheduling_capacity_milli_units_day);
      out += " net_resource_flow_milli_units_day=" +
             std::to_string(node.net_resource_flow_milli_units_day);
      out += " stored_goods_milli_units=" +
             std::to_string(node.stored_goods_milli_units);
      out += " shelf_capacity_milli_units=" +
             std::to_string(node.shelf_capacity_milli_units);
      out += " goods_class=";
      out += goods_class_name185(node.goods_class);
      out += " goods_stage_milli=" +
             std::to_string(node.goods_stage_milli);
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
    for (const Link185& link : facility.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text185(link.name);
      out += " kind=";
      out += link_kind_name185(link.kind);
      out += " channel_class=";
      out += channel_class_name185(link.channel_class);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " leg_count_milli=" +
             std::to_string(link.leg_count_milli);
      out += " shopper_capacity_milli_persons=" +
             std::to_string(link.shopper_capacity_milli_persons);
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
inline std::string deserialize185(const std::string& text,
                                  State185* target) {
  if (target == nullptr)
    return detail::err185("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines185(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-retail185 1")
    return detail::malformed185("header");
  State185 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields185(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value185(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value185(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value185(fields, 3,
                                "max_nodes_per_facility",
                                &max_nodes) ||
        !detail::field_value185(fields, 4,
                                "max_links_per_facility",
                                &max_links) ||
        !detail::field_value185(
            fields, 5, "max_total_length_per_facility",
            &max_length))
      return detail::malformed185("settings");
    bool authored_only = false;
    if (!detail::parse_flag185(authored, &authored_only))
      return detail::malformed185("settings_authored_only");
    if (!authored_only)
      return detail::err185("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_185(capacity, &parsed) ||
        parsed > kMaxFacilitys185)
      return detail::malformed185("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_185(max_nodes, &parsed) ||
        parsed > kMaxNodesPerFacility185)
      return detail::malformed185("settings_max_nodes");
    candidate.max_nodes_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_185(max_links, &parsed) ||
        parsed > kMaxLinksPerFacility185)
      return detail::malformed185("settings_max_links");
    candidate.max_links_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_185(
            max_length, &candidate.max_total_length_per_facility))
      return detail::malformed185("settings_max_length");
  }
  std::size_t facility_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link185(next(), "facilities",
                                     kMaxFacilitys185,
                                     &facility_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < facility_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields185(next());
    if (fields.size() != 16 || fields[0] != "facility")
      return detail::malformed185("facility_shape");
    Facility185 facility;
    std::string value;
    if (!detail::field_value185(fields, 1, "id", &facility.id))
      return detail::malformed185("facility_id_field");
    if (!detail::field_value185(fields, 2, "name", &value) ||
        !detail::decode_text185(value, &facility.name))
      return detail::malformed185("facility_name_escape");
    if (!detail::field_value185(fields, 3, "facility_kind",
                                &value) ||
        !detail::facility_kind_from185(value, &facility.kind))
      return detail::malformed185("facility_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value185(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_185(value, out);
    };
    if (!number(4, "trade_area_span_milli_km",
                &facility.trade_area_span_milli_km))
      return detail::malformed185("facility_trade_area_span");
    if (!number(5, "floor_area_milli_m2",
                &facility.floor_area_milli_m2))
      return detail::malformed185("facility_floor_area");
    if (!number(6, "operational_power_milli_kw",
                &facility.operational_power_milli_kw))
      return detail::malformed185("facility_annual_operational_power");
    if (!number(7, "daily_shopper_demand_milli_units",
                &facility.daily_shopper_demand_milli_units))
      return detail::malformed185("facility_daily_shopper_demand");
    if (!number(8, "daily_service_capacity_milli_units",
                &facility.daily_service_capacity_milli_units))
      return detail::malformed185("facility_daily_service_capacity");
    if (!number(9, "resource_inbound_milli_units_day",
                &facility.resource_inbound_milli_units_day))
      return detail::malformed185("facility_resource_inbound");
    if (!number(10, "resource_outbound_milli_units_day",
                &facility.resource_outbound_milli_units_day))
      return detail::malformed185("facility_resource_outbound");
    if (!number(11, "resource_losses_milli_units_day",
                &facility.resource_losses_milli_units_day))
      return detail::malformed185("facility_resource_losses");
    if (!number(12, "availability_share_milli_permille",
                &facility.availability_share_milli_permille))
      return detail::malformed185("facility_availability_share");
    if (!number(13, "temperature_milli_c",
                &facility.temperature_milli_c))
      return detail::malformed185("facility_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value185(fields, 14, "nodes", &value) ||
        !detail::parse_u64_185(value, &node_count) ||
        node_count > kMaxNodesPerFacility185)
      return detail::malformed185("facility_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value185(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_185(value, &link_count) ||
        link_count > kMaxLinksPerFacility185)
      return detail::malformed185("facility_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields185(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed185("node_shape");
      Node185 node;
      if (!detail::field_value185(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed185("node_id_field");
      if (!detail::field_value185(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text185(value, &node.name))
        return detail::malformed185("node_name_escape");
      if (!detail::field_value185(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from185(value, &node.kind))
        return detail::malformed185("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value185(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_185(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed185("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed185("node_y");
      if (!node_number(6, "footfall_readiness_share_milli_permille",
                       &node.footfall_readiness_share_milli_permille))
        return detail::malformed185("node_footfall_readiness_share");
      if (!node_number(7, "scheduling_capacity_milli_units_day",
                       &node.scheduling_capacity_milli_units_day))
        return detail::malformed185("node_scheduling_capacity");
      if (!node_number(8, "net_resource_flow_milli_units_day",
                       &node.net_resource_flow_milli_units_day))
        return detail::malformed185("node_net_flow");
      if (!node_number(9, "stored_goods_milli_units",
                       &node.stored_goods_milli_units))
        return detail::malformed185("node_stored_goods");
      if (!node_number(10, "shelf_capacity_milli_units",
                       &node.shelf_capacity_milli_units))
        return detail::malformed185("node_shelf_capacity");
      if (!detail::field_value185(node_fields, 11, "goods_class",
                                  &value) ||
          !detail::goods_class_from185(value, &node.goods_class))
        return detail::malformed185("node_goods_class");
      if (!node_number(12, "goods_stage_milli",
                       &node.goods_stage_milli))
        return detail::malformed185("node_goods_stage");
      if (!node_number(13, "scheduling_need_milli_units_day",
                       &node.scheduling_need_milli_units_day))
        return detail::malformed185("node_scheduling_need");
      if (!node_number(14, "staff_need_milli_hours_day",
                       &node.staff_need_milli_hours_day))
        return detail::malformed185("node_staff_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed185("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed185("node_temp_max");
      facility.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields185(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed185("link_shape");
      Link185 link;
      if (!detail::field_value185(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed185("link_id_field");
      if (!detail::field_value185(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text185(value, &link.name))
        return detail::malformed185("link_name_escape");
      if (!detail::field_value185(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from185(value, &link.kind))
        return detail::malformed185("link_kind");
      if (!detail::field_value185(link_fields, 4, "channel_class",
                                  &value) ||
          !detail::channel_class_from185(value, &link.channel_class))
        return detail::malformed185("link_channel_class");
      if (!detail::field_value185(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed185("link_from_node_field");
      if (!detail::field_value185(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed185("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value185(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_185(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed185("link_length");
      if (!link_number(8, "leg_count_milli",
                          &link.leg_count_milli))
        return detail::malformed185("link_leg_count");
      if (!link_number(9, "shopper_capacity_milli_persons",
                          &link.shopper_capacity_milli_persons))
        return detail::malformed185("link_section");
      if (!link_number(10, "service_radius_milli_km",
                          &link.service_radius_milli_km))
        return detail::malformed185("link_pressure_rating");
      if (!link_number(11, "scheduling_loss_share_milli_permille",
                          &link.scheduling_loss_share_milli_permille))
        return detail::malformed185("link_scheduling_loss_share");
      if (!link_number(12, "scheduling_flow_milli_units_day",
                          &link.scheduling_flow_milli_units_day))
        return detail::malformed185("link_flow");
      if (!link_number(13, "scheduling_capacity_milli_units_day",
                          &link.scheduling_capacity_milli_units_day))
        return detail::malformed185("link_scheduling_capacity");
      if (!link_number(14, "scheduling_loss_milli_units_day",
                          &link.scheduling_loss_milli_units_day))
        return detail::malformed185("link_scheduling_loss");
      facility.links.push_back(link);
    }
    candidate.facilities.push_back(facility);
  }
  if (next() != "end") return detail::malformed185("missing_end");
  if (at != links.size()) return detail::malformed185("trailing");
  const std::string error = validate_state185(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity185(
    const Diagnostic185& diagnostic) {
  return std::string(diagnostic_kind_name185(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit185(State185* state,
                             State185 candidate) {
  const std::string error = validate_state185(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic185& diagnostic : diagnostics185(*state))
    ++before[diagnostic_identity185(diagnostic)];
  for (const Diagnostic185& diagnostic :
       diagnostics185(candidate)) {
    const std::string identity =
        diagnostic_identity185(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err185("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Facility185* mutable_facility185(State185* state,
                                      const std::string& id) {
  for (Facility185& facility : state->facilities)
    if (facility.id == id) return &facility;
  return nullptr;
}
inline Node185* mutable_node185(Facility185* facility,
                                const std::string& node_id) {
  for (Node185& node : facility->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link185* mutable_link185(
    Facility185* facility, const std::string& link_id) {
  for (Link185& link : facility->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string facility_unknown185(const std::string& id) {
  return err185("FacilityUnknown", "facility=" + id);
}
inline std::string node_unknown185(const std::string& id,
                                   const std::string& node_id) {
  return err185("NodeUnknown",
                "facility=" + id + ":node=" + node_id);
}
inline std::string link_unknown185(
    const std::string& id, const std::string& link_id) {
  return err185("LinkUnknown",
                "facility=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_facility185(State185* state,
                                  const Facility185& facility) {
  if (state == nullptr)
    return detail::err185("NullTarget", "add_facility");
  State185 candidate = *state;
  candidate.facilities.push_back(facility);
  return detail::commit185(state, std::move(candidate));
}

inline std::string remove_facility185(State185* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err185("NullTarget", "remove_facility");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown185(id);
  State185 candidate = *state;
  candidate.facilities.erase(
      std::remove_if(candidate.facilities.begin(),
                     candidate.facilities.end(),
                     [&id](const Facility185& facility) {
                       return facility.id == id;
                     }),
      candidate.facilities.end());
  return detail::commit185(state, std::move(candidate));
}

inline std::string rename_facility_id185(
    State185* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err185("NullTarget", "rename_facility_id");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown185(id);
  State185 candidate = *state;
  detail::mutable_facility185(&candidate, id)->id = new_id;
  return detail::commit185(state, std::move(candidate));
}

inline std::string set_facility_name185(State185* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err185("NullTarget", "set_facility_name");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown185(id);
  State185 candidate = *state;
  detail::mutable_facility185(&candidate, id)->name = name;
  return detail::commit185(state, std::move(candidate));
}

// Facility kind and every facility parameter atomically,
// so no intermediate FacilityKindConflict or
// ResourceImbalance is created.
inline std::string set_facility_params185(
    State185* state, const std::string& id, FacilityKind185 kind,
    std::int64_t trade_area_span_milli_km,
    std::int64_t floor_area_milli_m2,
    std::int64_t operational_power_milli_kw,
    std::int64_t daily_shopper_demand_milli_units,
    std::int64_t daily_service_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err185("NullTarget", "set_facility_params");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown185(id);
  State185 candidate = *state;
  Facility185* facility = detail::mutable_facility185(&candidate, id);
  facility->kind = kind;
  facility->trade_area_span_milli_km = trade_area_span_milli_km;
  facility->floor_area_milli_m2 = floor_area_milli_m2;
  facility->operational_power_milli_kw = operational_power_milli_kw;
  facility->daily_shopper_demand_milli_units =
      daily_shopper_demand_milli_units;
  facility->daily_service_capacity_milli_units =
      daily_service_capacity_milli_units;
  facility->resource_inbound_milli_units_day = resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day = resource_outbound_milli_units_day;
  facility->resource_losses_milli_units_day =
      resource_losses_milli_units_day;
  facility->availability_share_milli_permille =
      availability_share_milli_permille;
  facility->temperature_milli_c = temperature_milli_c;
  return detail::commit185(state, std::move(candidate));
}

inline std::string add_node185(State185* state,
                               const std::string& facility_id,
                               const Node185& node) {
  if (state == nullptr)
    return detail::err185("NullTarget", "add_node");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown185(facility_id);
  State185 candidate = *state;
  detail::mutable_facility185(&candidate, facility_id)
      ->nodes.push_back(node);
  return detail::commit185(state, std::move(candidate));
}

inline std::string remove_node185(State185* state,
                                  const std::string& facility_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err185("NullTarget", "remove_node");
  const Facility185* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown185(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown185(facility_id, node_id);
  State185 candidate = *state;
  Facility185* target =
      detail::mutable_facility185(&candidate, facility_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node185& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit185(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same facility, in the
// same candidate.
inline std::string rename_node_id185(
    State185* state, const std::string& facility_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err185("NullTarget", "rename_node_id");
  const Facility185* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown185(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown185(facility_id, node_id);
  State185 candidate = *state;
  Facility185* target =
      detail::mutable_facility185(&candidate, facility_id);
  detail::mutable_node185(target, node_id)->id = new_id;
  for (Link185& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit185(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node185(State185* state,
                               const std::string& facility_id,
                               const Node185& node) {
  if (state == nullptr)
    return detail::err185("NullTarget", "set_node");
  const Facility185* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown185(facility_id);
  if (facility->find_node(node.id) == nullptr)
    return detail::node_unknown185(facility_id, node.id);
  State185 candidate = *state;
  *detail::mutable_node185(
      detail::mutable_facility185(&candidate, facility_id),
      node.id) = node;
  return detail::commit185(state, std::move(candidate));
}

inline std::string add_link185(State185* state,
                                  const std::string& facility_id,
                                  const Link185& link) {
  if (state == nullptr)
    return detail::err185("NullTarget", "add_link");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown185(facility_id);
  State185 candidate = *state;
  detail::mutable_facility185(&candidate, facility_id)
      ->links.push_back(link);
  return detail::commit185(state, std::move(candidate));
}

inline std::string remove_link185(
    State185* state, const std::string& facility_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err185("NullTarget", "remove_link");
  const Facility185* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown185(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown185(facility_id, link_id);
  State185 candidate = *state;
  Facility185* target =
      detail::mutable_facility185(&candidate, facility_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link185& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit185(state, std::move(candidate));
}

inline std::string rename_link_id185(
    State185* state, const std::string& facility_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err185("NullTarget", "rename_link_id");
  const Facility185* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown185(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown185(facility_id, link_id);
  State185 candidate = *state;
  detail::mutable_link185(
      detail::mutable_facility185(&candidate, facility_id),
      link_id)
      ->id = new_id;
  return detail::commit185(state, std::move(candidate));
}

// Kind, channel_class, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or SchedulingLossConflict is
// created.
inline std::string set_link185(State185* state,
                                  const std::string& facility_id,
                                  const Link185& link) {
  if (state == nullptr)
    return detail::err185("NullTarget", "set_link");
  const Facility185* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown185(facility_id);
  if (facility->find_link(link.id) == nullptr)
    return detail::link_unknown185(facility_id, link.id);
  State185 candidate = *state;
  *detail::mutable_link185(
      detail::mutable_facility185(&candidate, facility_id),
      link.id) = link;
  return detail::commit185(state, std::move(candidate));
}

inline std::string swap_link185(State185* state,
                                   const std::string& facility_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err185("NullTarget", "swap_link");
  const Facility185* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown185(facility_id);
  if (facility->find_link(first_id) == nullptr)
    return detail::link_unknown185(facility_id, first_id);
  if (facility->find_link(second_id) == nullptr)
    return detail::link_unknown185(facility_id, second_id);
  State185 candidate = *state;
  Facility185* target =
      detail::mutable_facility185(&candidate, facility_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit185(state, std::move(candidate));
}

inline std::string set_capacity185(State185* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err185("NullTarget", "set_capacity");
  State185 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit185(state, std::move(candidate));
}

inline std::string set_limits185(
    State185* state, std::size_t max_nodes_per_facility,
    std::size_t max_links_per_facility,
    std::int64_t max_total_length_per_facility) {
  if (state == nullptr)
    return detail::err185("NullTarget", "set_limits");
  State185 candidate = *state;
  candidate.max_nodes_per_facility = max_nodes_per_facility;
  candidate.max_links_per_facility = max_links_per_facility;
  candidate.max_total_length_per_facility =
      max_total_length_per_facility;
  return detail::commit185(state, std::move(candidate));
}

inline std::string load_demo185(State185* state) {
  if (state == nullptr)
    return detail::err185("NullTarget", "load_demo");
  State185 candidate = make_demo_state185();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear185(State185* state) {
  if (state == nullptr)
    return detail::err185("NullTarget", "clear");
  State185 candidate = *state;
  candidate.facilities.clear();
  return detail::commit185(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a facility_kind clamp unbalancing entrance_gate, a
// link clamp breaking loss time, a connector
// landing on a service_desk) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* facility_field185(
    Facility185* facility, const std::string& field) {
  if (field == "trade_area_span_milli_km")
    return &facility->trade_area_span_milli_km;
  if (field == "floor_area_milli_m2")
    return &facility->floor_area_milli_m2;
  if (field == "operational_power_milli_kw")
    return &facility->operational_power_milli_kw;
  if (field == "daily_shopper_demand_milli_units")
    return &facility->daily_shopper_demand_milli_units;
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
inline std::int64_t* node_field185(Node185* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "footfall_readiness_share_milli_permille")
    return &node->footfall_readiness_share_milli_permille;
  if (field == "scheduling_capacity_milli_units_day")
    return &node->scheduling_capacity_milli_units_day;
  if (field == "net_resource_flow_milli_units_day")
    return &node->net_resource_flow_milli_units_day;
  if (field == "stored_goods_milli_units")
    return &node->stored_goods_milli_units;
  if (field == "shelf_capacity_milli_units")
    return &node->shelf_capacity_milli_units;
  if (field == "goods_stage_milli")
    return &node->goods_stage_milli;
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
inline std::int64_t* link_field185(
    Link185* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "leg_count_milli")
    return &link->leg_count_milli;
  if (field == "shopper_capacity_milli_persons") return &link->shopper_capacity_milli_persons;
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
// Rebalance authored goods_class exactly: resource outbound
// use takes resource inbound minus resource losses;
// resource losses above resource inbound are trimmed to
// resource inbound with zero resource outbound.
inline void rebalance_goods_class185(Facility185* facility) {
  facility->resource_inbound_milli_units_day = clamp185(
      facility->resource_inbound_milli_units_day, 0,
      kMaxGoodsClassMilliUnitsDay185);
  facility->resource_losses_milli_units_day = clamp185(
      facility->resource_losses_milli_units_day, 0,
      kMaxGoodsClassMilliUnitsDay185);
  if (facility->resource_losses_milli_units_day >
      facility->resource_inbound_milli_units_day)
    facility->resource_losses_milli_units_day =
        facility->resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day =
      facility->resource_inbound_milli_units_day -
      facility->resource_losses_milli_units_day;
}
// Clamp the facility_kind-window fields into the
// window, rebalance goods_class, raise daily capacity
// to the authored daily demand and raise link
// service radiuss to a raised facility
// length,
// so a facility heal creates no FacilityKindConflict,
// ResourceImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_facility185(Facility185* facility) {
  const FacilityKindRange185 range =
      facility_kind_range185(facility->kind);
  facility->floor_area_milli_m2 = clamp185(
      facility->floor_area_milli_m2, range.area_lo,
      range.area_hi);
  facility->operational_power_milli_kw = clamp185(
      facility->operational_power_milli_kw, range.operational_power_lo,
      range.operational_power_hi);
  facility->availability_share_milli_permille = clamp185(
      facility->availability_share_milli_permille, range.availability_window_lo,
      range.availability_window_hi);
  facility->trade_area_span_milli_km = clamp185(
      facility->trade_area_span_milli_km, range.length_lo,
      range.length_hi);
  facility->temperature_milli_c = clamp185(
      facility->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_goods_class185(facility);
  if (facility->daily_shopper_demand_milli_units >
      facility->daily_service_capacity_milli_units) {
    facility->daily_service_capacity_milli_units =
        std::min<std::int64_t>(
            kMaxDailyShopperMilliUnits185,
            facility->daily_shopper_demand_milli_units);
    if (facility->daily_shopper_demand_milli_units >
        facility->daily_service_capacity_milli_units)
      facility->daily_shopper_demand_milli_units =
          facility->daily_service_capacity_milli_units;
  }
  for (Link185& link : facility->links)
    if (link.service_radius_milli_km >= 0 &&
        link.service_radius_milli_km <
            facility->trade_area_span_milli_km)
      link.service_radius_milli_km =
          facility->trade_area_span_milli_km;
  // Widen goods_class temperature windows to the
  // settled ambient temperature so a facility heal
  // creates no TemperatureConflict.
  for (Node185& node : facility->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if (node.kind == NodeKind185::ShelfBank &&
        node.goods_class != GoodsClass185::Empty) {
      if (facility->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = facility->temperature_milli_c;
      if (facility->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = facility->temperature_milli_c;
    }
  }
}
// Settle a node net resource flow / shelf_bank / goods_class
// state: clamp domains, net resource flow sign matches
// the kind, net resource flow within scheduling capacity,
// stored goods only on a shelf_bank node and
// never above shelf_bank capacity, goods-class definition
// matches the kind, footfall_readiness_share settled out
// of congestion and shelf_saturation, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// CongestionRisk, ShelfSaturationRisk or
// TemperatureConflict.
inline void settle_node185(
    Node185* node,
    FacilityKind185 facility_kind =
        FacilityKind185::DepartmentStore) {
  node->x_milli_m = clamp185(node->x_milli_m,
                            -kMaxCoordinateMilliM185,
                            kMaxCoordinateMilliM185);
  node->y_milli_m = clamp185(node->y_milli_m,
                            -kMaxCoordinateMilliM185,
                            kMaxCoordinateMilliM185);
  node->footfall_readiness_share_milli_permille = clamp185(
      node->footfall_readiness_share_milli_permille,
      kMinFootfallReadinessShareMilliPermille185,
      kMaxFootfallReadinessShareMilliPermille185);
  node->scheduling_capacity_milli_units_day = clamp185(
      node->scheduling_capacity_milli_units_day, 0,
      kMaxNodeLineCapacityMilliUnitsDay185);
  node->net_resource_flow_milli_units_day = clamp185(
      node->net_resource_flow_milli_units_day, -kMaxNetResourceFlowMilliUnitsDay185,
      kMaxNetResourceFlowMilliUnitsDay185);
  node->stored_goods_milli_units = clamp185(
      node->stored_goods_milli_units, 0,
      kMaxStoredGoodssMilliUnits185);
  node->shelf_capacity_milli_units = clamp185(
      node->shelf_capacity_milli_units, 0,
      kMaxStoredGoodssMilliUnits185);
  if (node->kind == NodeKind185::LoadingDock &&
      node->net_resource_flow_milli_units_day < 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind == NodeKind185::CheckoutBank &&
      node->net_resource_flow_milli_units_day > 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind != NodeKind185::LoadingDock &&
      node->kind != NodeKind185::CheckoutBank &&
      node->kind != NodeKind185::ShelfBank)
    node->net_resource_flow_milli_units_day = 0;
  node->net_resource_flow_milli_units_day = clamp185(
      node->net_resource_flow_milli_units_day, -node->scheduling_capacity_milli_units_day,
      node->scheduling_capacity_milli_units_day);
  if (node->kind != NodeKind185::ShelfBank) {
    node->stored_goods_milli_units = 0;
    node->shelf_capacity_milli_units = 0;
  } else {
    if (node->shelf_capacity_milli_units <
        node->stored_goods_milli_units)
      node->shelf_capacity_milli_units =
          node->stored_goods_milli_units;
    if (node->net_resource_flow_milli_units_day != 0 &&
        node->shelf_capacity_milli_units == 0)
      node->shelf_capacity_milli_units =
          node->net_resource_flow_milli_units_day > 0
              ? node->net_resource_flow_milli_units_day
              : -node->net_resource_flow_milli_units_day;
  }
  node->goods_stage_milli = clamp185(
      node->goods_stage_milli, 0, kMaxGoodsStageMilli185);
  node->scheduling_need_milli_units_day = clamp185(
      node->scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay185);
  node->staff_need_milli_hours_day = clamp185(
      node->staff_need_milli_hours_day, 0,
      kMaxStaffNeedMilliHoursDay185);
  node->temp_min_milli_c = clamp185(
      node->temp_min_milli_c, kMinTemperatureMilliC185,
      kMaxTemperatureMilliC185);
  node->temp_max_milli_c = clamp185(
      node->temp_max_milli_c, kMinTemperatureMilliC185,
      kMaxTemperatureMilliC185);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind185::ShelfBank) {
    if (node->goods_class == GoodsClass185::Empty)
      node->goods_class = GoodsClass185::StapleGoods;
    if (node->goods_stage_milli < 1000)
      node->goods_stage_milli = 3000;
    if (node->scheduling_need_milli_units_day <= 0)
      node->scheduling_need_milli_units_day = 5000;
    if (node->staff_need_milli_hours_day <= 0)
      node->staff_need_milli_hours_day = 8000;
    const std::int64_t congestion_floor =
        node->scheduling_need_milli_units_day *
        kCongestionPerSchedulingNeed185;
    if (node->footfall_readiness_share_milli_permille < congestion_floor)
      node->footfall_readiness_share_milli_permille = congestion_floor;
    if (node->goods_class != GoodsClass185::PremiumGoods &&
        facility_kind != FacilityKind185::WholesaleMarket &&
        node->shelf_capacity_milli_units > 0 &&
        node->stored_goods_milli_units * 1000 >
            kShelfSaturationStoragePermille185 *
                node->shelf_capacity_milli_units)
      node->stored_goods_milli_units =
          kShelfSaturationStoragePermille185 *
              node->shelf_capacity_milli_units / 1000;
  } else {
    node->goods_class = GoodsClass185::Empty;
    node->goods_stage_milli = 0;
    node->scheduling_need_milli_units_day = 0;
    node->staff_need_milli_hours_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// service_desk), excluding the given id; "" when none.
inline std::string anchor_node185(const Facility185& facility,
                                  const std::string& exclude) {
  for (const Node185* node : distinct_nodes185(facility))
    if (node->id != exclude &&
        node->kind != NodeKind185::ServiceDesk)
      return node->id;
  return "";
}
inline std::string unique_link_id185(
    const Facility185& facility, const std::string& base) {
  if (facility.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id185(
    const Facility185& facility, const std::string& base) {
  if (facility.find_node(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_node(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / channel_class / facility_kind contradictions
// and settle scheduling_loss on entrance_gate times scheduling_loss
// share, so a
// link heal creates no TopologyConflict,
// SchedulingLossConflict or CapacityExceeded.
inline void settle_link185(Facility185* facility, Link185* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node185(*facility, link->from_node);
    if (target.empty()) {
      for (const Node185* node : distinct_nodes185(*facility))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id185(*facility, "heal_meter");
      facility->nodes.push_back(make_node185(
          target, "Heal service_desk", NodeKind185::ServiceDesk, 0, 0,
          facility->trade_area_span_milli_km, 1000000, 0));
    } else {
      Node185* node = mutable_node185(facility, target);
      if (node != nullptr && node->kind == NodeKind185::ServiceDesk &&
          node_degree185(*facility, target) >= 1) {
        node->kind = NodeKind185::EntranceGate;
        settle_node185(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind185::ShuttleRoute &&
      facility->kind != FacilityKind185::DepartmentStore &&
      facility->kind != FacilityKind185::Supermarket &&
      facility->kind != FacilityKind185::ConvenienceChain &&
      facility->kind != FacilityKind185::BoutiqueDistrict)
    link->kind = LinkKind185::Connector;
  if (link->channel_class == ChannelClass185::WholesaleStall &&
      facility->kind != FacilityKind185::WholesaleMarket &&
      facility->kind != FacilityKind185::Supermarket &&
      facility->kind != FacilityKind185::ConvenienceChain)
    link->channel_class = ChannelClass185::DeliveryTruck;
  if (facility->kind == FacilityKind185::WholesaleMarket &&
      link->channel_class != ChannelClass185::WholesaleStall)
    link->channel_class = ChannelClass185::WholesaleStall;
  link->length_milli_km =
      clamp185(link->length_milli_km, 1, kMaxLengthMilliKm185);
  link->leg_count_milli = clamp185(
      (link->leg_count_milli + 500) / 1000 * 1000,
      kMinLegCountMilli185, kMaxLegCountMilli185);
  link->shopper_capacity_milli_persons = clamp185(
      link->shopper_capacity_milli_persons,
      kMinShopperCapacityMilliPersons185,
      kMaxShopperCapacityMilliPersons185);
  link->service_radius_milli_km = clamp185(
      link->service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm185);
  std::int64_t rating_cap = kMaxServiceRadiusMilliDm185;
  if (facility->kind == FacilityKind185::Outlet)
    rating_cap = kMaxOutletServiceRadiusMilliDm185;
  if (facility->kind == FacilityKind185::WarehouseClub)
    rating_cap = kMaxWarehouseClubServiceRadiusMilliDm185;
  if (link->service_radius_milli_km > rating_cap)
    link->service_radius_milli_km = rating_cap;
  if (link->service_radius_milli_km <
          facility->trade_area_span_milli_km &&
      facility->trade_area_span_milli_km <= rating_cap &&
      facility->trade_area_span_milli_km >=
          kMinServiceSpanMilliKm185)
    link->service_radius_milli_km =
        facility->trade_area_span_milli_km;
  link->scheduling_loss_share_milli_permille = clamp185(
      link->scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille185);
  if (facility->kind == FacilityKind185::WholesaleMarket &&
      link->scheduling_loss_share_milli_permille >
          kMaxWholesaleMarketSchedulingLossShareMilliPermille185)
    link->scheduling_loss_share_milli_permille =
        kMaxWholesaleMarketSchedulingLossShareMilliPermille185;
  link->scheduling_flow_milli_units_day =
      clamp185(link->scheduling_flow_milli_units_day, 0, kMaxLinkHaulMilliUnitsDay185);
  link->scheduling_capacity_milli_units_day =
      clamp185(link->scheduling_capacity_milli_units_day, 0, kMaxLinkHaulMilliUnitsDay185);
  if (link->scheduling_flow_milli_units_day > link->scheduling_capacity_milli_units_day)
    link->scheduling_capacity_milli_units_day = link->scheduling_flow_milli_units_day;
  const Node185* from = facility->find_node(link->from_node);
  const Node185* to = facility->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind185::PromoRoute &&
        from->kind != NodeKind185::Atrium &&
        to->kind != NodeKind185::Atrium)
      link->kind = LinkKind185::Connector;
    if (link->kind == LinkKind185::SupplyRoute &&
        from->kind != NodeKind185::Concourse &&
        from->kind != NodeKind185::FoodCourt &&
        to->kind != NodeKind185::Concourse &&
        to->kind != NodeKind185::FoodCourt)
      link->kind = LinkKind185::Connector;
  }
  link->scheduling_loss_milli_units_day = clamp185(expected_scheduling_loss185(*link), 0,
                                 kMaxSchedulingLossMilliUnitsDay185);
}
// Placeholder connector link between two nodes, authored
// clean for the facility kind (kind, channel_class,
// service radius at trade-area span,
// scheduling_loss settled, entrance_gate
// under capacity, signature new in the facility).
inline Link185 placeholder_connector_link185(
    const Facility185& facility, const std::string& from,
    const std::string& to) {
  ChannelClass185 channel_class = ChannelClass185::DeliveryTruck;
  std::int64_t circuits = 2000;
  if (facility.kind == FacilityKind185::WholesaleMarket)
    channel_class = ChannelClass185::WholesaleStall;
  if (facility.kind == FacilityKind185::Outlet) {
    channel_class = ChannelClass185::MobileStore;
    circuits = 1000;
  }
  if (facility.kind == FacilityKind185::WarehouseClub) {
    channel_class = ChannelClass185::OnlineChannel;
    circuits = 1000;
  }
  const std::int64_t rating = clamp185(
      facility.trade_area_span_milli_km,
      kMinServiceSpanMilliKm185,
      kMaxServiceRadiusMilliDm185);
  const std::int64_t share =
      facility.kind == FacilityKind185::WholesaleMarket ? 10000 : 20000;
  Link185 link = make_link185(
      unique_link_id185(facility, "heal_tie"), "Heal connector",
      LinkKind185::Connector, channel_class, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link185* existing : distinct_links185(facility))
    signatures.insert(link_signature185(*existing));
  while (signatures.find(link_signature185(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-service_desk node per component where one
// exists), in node-table order.
inline std::vector<std::string> component_anchors185(
    const Facility185& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node185* node : distinct_nodes185(facility))
    node_ids.insert(node->id);
  for (const Link185* link :
       distinct_links185(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> valid;
  for (const Node185* node : distinct_nodes185(facility)) {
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
      const Node185* member_node = facility.find_node(member);
      if (member_node != nullptr &&
          member_node->kind != NodeKind185::ServiceDesk) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first185(State185* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err185("NullTarget", "heal_first");
  const std::vector<Diagnostic185> diagnostics =
      diagnostics185(*state);
  if (diagnostics.empty())
    return detail::err185("NoDiagnostic", "heal_first");
  const Diagnostic185 first = diagnostics.front();
  State185 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind185::CapacityExceeded: {
      if (first.entity == "facilities") {
        candidate.capacity = std::min<std::size_t>(
            kMaxFacilitys185, candidate.facilities.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Facility185& facility = candidate.facilities[first.index];
        Link185& link =
            facility.links[first.sub_index];
        const std::int64_t was =
            link.scheduling_capacity_milli_units_day;
        detail::settle_link185(&facility, &link);
        action = "raised placeholder "
                 "scheduling_capacity_milli_units_day to " +
                 std::to_string(
                     link.scheduling_capacity_milli_units_day) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Facility185& facility = candidate.facilities[first.index];
        Node185& node = facility.nodes[first.sub_index];
        const std::int64_t was_net_flow =
            node.net_resource_flow_milli_units_day;
        const std::int64_t was_stored =
            node.stored_goods_milli_units;
        detail::settle_node185(&node);
        action = "settled placeholder net_resource_flow_milli_units_day " +
                 std::to_string(node.net_resource_flow_milli_units_day) +
                 " and stored_goods_milli_units " +
                 std::to_string(node.stored_goods_milli_units) +
                 " within authored capacity for node " +
                 node.id + " in " + facility.id + " (was net resource flow " +
                 std::to_string(was_net_flow) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_facility =
            std::min<std::size_t>(
                kMaxNodesPerFacility185,
                candidate.facilities[first.index].nodes.size());
        action = "raised authored max_nodes_per_facility to " +
                 std::to_string(
                     candidate.max_nodes_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_facility =
            std::min<std::size_t>(
                kMaxLinksPerFacility185,
                candidate.facilities[first.index]
                    .links.size());
        action = "raised authored max_links_per_facility "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length185(candidate.facilities[first.index]);
        candidate.max_total_length_per_facility =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_facility to " +
            std::to_string(
                candidate.max_total_length_per_facility) +
            " (disclosed placeholder)";
      } else {
        Facility185& facility = candidate.facilities[first.index];
        const std::int64_t was =
            facility.daily_service_capacity_milli_units;
        detail::settle_facility185(&facility);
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
    case DiagnosticKind185::DuplicateFacilityId: {
      action = "dropped duplicate facility row " + first.subject +
               " (disclosed placeholder)";
      candidate.facilities.erase(
          candidate.facilities.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind185::EmptyFacilityName: {
      Facility185& facility = candidate.facilities[first.index];
      facility.name = "Unnamed facility";
      action = "authored placeholder facility name for " +
               facility.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind185::ParameterOutOfRange: {
      Facility185& facility = candidate.facilities[first.index];
      if (first.entity == "facility") {
        for (const detail::ParamDomain185& domain :
             detail::facility_domains185(facility)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::facility_field185(&facility, domain.field);
          const std::int64_t placeholder = detail::clamp185(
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
        detail::settle_facility185(&facility);
      } else if (first.entity == "node") {
        Node185& node = facility.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain185& domain :
             detail::node_domains185(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field185(&node, domain.field);
          const std::int64_t placeholder = detail::clamp185(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node185(&node);
      } else {
        Link185& link =
            facility.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain185& domain :
             detail::link_domains185(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field185(&link, domain.field);
          const std::int64_t placeholder = detail::clamp185(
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
        detail::settle_link185(&facility, &link);
      }
      break;
    }
    case DiagnosticKind185::FacilityKindConflict: {
      Facility185& facility = candidate.facilities[first.index];
      const FacilityKindRange185 range =
          facility_kind_range185(facility.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp185(*target, lo, hi);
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
      fix("trade_area_span_milli_km",
          &facility.trade_area_span_milli_km, range.length_lo,
          range.length_hi);
      fix("temperature_milli_c", &facility.temperature_milli_c,
          range.temperature_lo, range.temperature_hi);
      detail::settle_facility185(&facility);
      action = "authored placeholder " + fixes + " for " +
               facility.id + " facility_kind " +
               facility_kind_name185(facility.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind185::DuplicateNodeId: {
      Facility185& facility = candidate.facilities[first.index];
      action = "dropped duplicate node row " +
               facility.nodes[first.sub_index].id + " in " +
               facility.id + " (disclosed placeholder)";
      facility.nodes.erase(facility.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind185::DuplicateLink: {
      Facility185& facility = candidate.facilities[first.index];
      Link185& link = facility.links[first.sub_index];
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
            signatures.insert(detail::link_signature185(
                facility.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm185; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link185 probe = link;
          if (up <= kMaxLengthMilliKm185) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature185(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature185(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link185(&facility, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", scheduling_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind185::TopologyConflict:
    case DiagnosticKind185::SchedulingLossConflict: {
      Facility185& facility = candidate.facilities[first.index];
      if (first.entity == "node") {
        Node185& node = facility.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind185 was = node.kind;
          node.kind = was == NodeKind185::ServiceDesk
                          ? NodeKind185::EntranceGate
                          : NodeKind185::ServiceDesk;
          detail::settle_node185(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name185(node.kind)) +
                   " for node " + node.id + " in " + facility.id +
                   " (was " + node_kind_name185(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_flow =
              node.net_resource_flow_milli_units_day;
          detail::settle_node185(&node);
          action = "settled placeholder net-entrance_gate/shelf_bank/goods_class "
                   "for node " +
                   node.id + " in " + facility.id +
                   " (net_resource_flow_milli_units_day " +
                   std::to_string(node.net_resource_flow_milli_units_day) +
                   " was " + std::to_string(was_net_flow) +
                   ", stored_goods_milli_units " +
                   std::to_string(
                       node.stored_goods_milli_units) +
                   ", shelf_capacity_milli_units " +
                   std::to_string(
                       node.shelf_capacity_milli_units) +
                   ", disclosed placeholder)";
        }
      } else {
        Link185& link =
            facility.links[first.sub_index];
        detail::settle_link185(&facility, &link);
        action = "authored placeholder kind/channel_class/"
                 "rating/loss-share/circuit/loss settlement "
                 "for link " +
                 link.id + " in " + facility.id + " (kind " +
                 link_kind_name185(link.kind) +
                 ", channel_class " +
                 channel_class_name185(link.channel_class) +
                 ", scheduling_loss_milli_units_day " +
                 std::to_string(link.scheduling_loss_milli_units_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind185::ResourceImbalance: {
      Facility185& facility = candidate.facilities[first.index];
      const std::int64_t was_consumption =
          facility.resource_outbound_milli_units_day;
      detail::rebalance_goods_class185(&facility);
      action = "rebalanced placeholder "
               "resource_outbound_milli_units_day to " +
               std::to_string(facility.resource_outbound_milli_units_day) +
               " for " + facility.id + " (was " +
               std::to_string(was_consumption) +
               ", resource inbound equals resource outbound plus resource losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind185::DanglingNode: {
      Facility185& facility = candidate.facilities[first.index];
      Link185& link = facility.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&facility](std::string* meter,
                                      const std::string& other) {
        if (facility.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node185(facility, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // service_desk (degree one once attached).
          facility.nodes.push_back(make_node185(
              *meter, *meter, NodeKind185::ServiceDesk, 0, 0,
              facility.trade_area_span_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link185(&facility, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + facility.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind185::IsolatedNode: {
      Facility185& facility = candidate.facilities[first.index];
      Node185& node = facility.nodes[first.sub_index];
      std::string target =
          detail::anchor_node185(facility, node.id);
      if (target.empty()) {
        for (const Node185* other : distinct_nodes185(facility))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id185(facility,
                                           "heal_meter");
        facility.nodes.push_back(make_node185(
            target, "Heal service_desk", NodeKind185::ServiceDesk, 0,
            0, facility.trade_area_span_milli_km, 1000000, 0));
      }
      const Link185 tie =
          detail::placeholder_connector_link185(facility, node.id,
                                           target);
      facility.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind185::EntranceGate) {
        node.kind = NodeKind185::ServiceDesk;
        detail::settle_node185(&node);
        rekind = ", node rekinded entrance_gate to service_desk";
      }
      Node185* target_node =
          detail::mutable_node185(&facility, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind185::ServiceDesk &&
          node_degree185(facility, target) > 1) {
        target_node->kind = NodeKind185::EntranceGate;
        detail::settle_node185(target_node);
        rekind += ", target rekinded service_desk to entrance_gate";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind185::DisconnectedComponent: {
      Facility185& facility = candidate.facilities[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors185(facility);
      const Link185 tie =
          detail::placeholder_connector_link185(facility, anchors[0],
                                           anchors[1]);
      facility.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node185* anchor =
            detail::mutable_node185(&facility, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind185::ServiceDesk &&
            node_degree185(facility, anchors[a]) > 1) {
          anchor->kind = NodeKind185::EntranceGate;
          detail::settle_node185(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded service_desk to entrance_gate";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind185::CongestionRisk:
    case DiagnosticKind185::ShelfSaturationRisk:
    case DiagnosticKind185::TemperatureConflict: {
      Facility185& facility = candidate.facilities[first.index];
      Node185& node = facility.nodes[first.sub_index];
      const std::int64_t was_footfall_readiness_share =
          node.footfall_readiness_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node185(&node, facility.kind);
      if (node.kind == NodeKind185::ShelfBank &&
          node.goods_class != GoodsClass185::Empty) {
        if (facility.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = facility.temperature_milli_c;
        if (facility.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = facility.temperature_milli_c;
      }
      action =
          std::string("settled placeholder goods_class "
                      "definition for node ") +
          node.id + " in " + facility.id +
          " (footfall_readiness_share_milli_permille " +
          std::to_string(
              node.footfall_readiness_share_milli_permille) +
          " was " + std::to_string(was_footfall_readiness_share) +
          ", temp window " +
          std::to_string(node.temp_min_milli_c) + ".." +
          std::to_string(node.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state185(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count185(candidate) >= diagnostics.size())
    return detail::err185(
        "HealNotReducing",
        std::string(diagnostic_kind_name185(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name185(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_retail_simulation185() {
  return detail::err185(
      "RuntimeRetailSimulationRefused",
      "authored_only=true:runtime_retail_simulation=NOT_DONE");
}
inline std::string claim_footfall_simulation185() {
  return detail::err185(
      "FootfallSimulationRefused",
      "authored_only=true:footfall_simulation=NOT_DONE");
}
inline std::string claim_persistence185() {
  return detail::err185("PersistenceRefused",
                        "serialize185=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window185() {
  return detail::err185("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe185(const State185& state) {
  const Summary185 summary = summary185(state);
  return "Retail185 facilities=" +
         std::to_string(summary.facility_count) + " distinct=" +
         std::to_string(summary.distinct_facility_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_shopper_demand_milli_units=" +
         std::to_string(
             summary.total_daily_shopper_demand_milli_units) +
         " mean_daily_shopper_demand_milli_units=" +
         std::to_string(
             summary.mean_daily_shopper_demand_milli_units) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " shelf_banks=" +
         std::to_string(summary.shelf_bank_count) +
         " mean_goods_stage_milli=" +
         std::to_string(summary.mean_goods_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_retail_simulation=NOT_DONE "
         "footfall_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe185 {
  bool drawn = false;
  std::string title;
  std::vector<FacilityRow185> facility_rows;
  std::vector<LinkRow185> link_rows;
  std::vector<NodeRow185> node_rows;
  std::vector<Diagnostic185> diagnostics;
  Summary185 summary;
  std::size_t facility_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_shopper_demand_milli_units = 0;
  std::int64_t mean_daily_shopper_demand_milli_units = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t checkout_bank_count = 0;
  std::int64_t mean_goods_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult185 {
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
inline void apply_edit185(State185* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text185(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_facility_id185(
    const State185& state, const std::string& base) {
  if (state.find_facility(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_facility(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note185(
    const FacilityEvaluation185& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateFacilityId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult185 render_section185(
    State185* state, Probe185* probe = nullptr) {
  SectionResult185 result;
  Probe185 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe185();
  if (state == nullptr) {
    result.error = detail::err185("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Retail / shopping venues facilities (185)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Retail / shopping venues facilities (185)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "encounter157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174/rail175/airport176/basestation177/waterworks178/firerescue179/hospital180/school181/police182/tourism183; authored_only, "
      "runtime retail simulation NOT_DONE, "
      "footfall simulation NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##185"))
    detail::apply_edit185(
        state, load_demo185(state),
        "loaded authored demo (11 facility rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or stored)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##185"))
    detail::apply_edit185(state, clear185(state),
                          "cleared to no facility "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##185")) {
    std::string healed;
    const std::string error = heal_first185(state, &healed);
    detail::apply_edit185(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Department Store Facility##185")) {
    const std::string id =
        detail::unique_facility_id185(*state, "department_store");
    Facility185 facility = make_facility185(
        id, id, FacilityKind185::DepartmentStore, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    facility.nodes.push_back(make_node185(
        "loading_dock_node", "LoadingDock", NodeKind185::LoadingDock,
        -12000000, 0, 10000, 5000000, 4000000));
    facility.nodes.push_back(make_node185(
        "food_court_node", "FoodCourt", NodeKind185::FoodCourt,
        0, 0, 10000, 6000000, 0));
    facility.nodes.push_back(make_node185(
        "checkout_bank", "CheckoutBank", NodeKind185::CheckoutBank, 10000000, 0,
        10000, 3000000, -2500000));
    facility.nodes.push_back(make_node185(
        "shelf_bank_node", "ShelfBank", NodeKind185::ShelfBank, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    facility.links.push_back(make_link185(
        "inbound_raw", "Inbound promo route", LinkKind185::DeliveryRoute,
        ChannelClass185::DeliveryTruck, "loading_dock_node", "food_court_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link185(
        "checkout_bank_feed", "CheckoutBank feed", LinkKind185::ShuttleRoute,
        ChannelClass185::DeliveryTruck, "food_court_node", "checkout_bank", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link185(
        "shelf_bank_tie", "ShelfBank connector", LinkKind185::Connector,
        ChannelClass185::SupplyVan, "food_court_node", "shelf_bank_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit185(
        state, add_facility185(state, facility),
        "added department-store facility " + id +
            " (loading_dock/food_court/checkout_bank/storage_shelf-bank nodes, "
            "delivery_route/shuttle_route/connector links)");
  }

  const std::vector<FacilityRow185> facility_rows =
      facility_rows185(*state);
  const std::vector<LinkRow185> link_rows =
      link_rows185(*state);
  const std::vector<NodeRow185> node_rows =
      node_rows185(*state);
  const std::vector<Diagnostic185> diagnostics =
      diagnostics185(*state);
  const Summary185 summary = summary185(*state);
  probe->facility_rows = facility_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->facility_count = summary.facility_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_shopper_demand_milli_units =
      summary.total_daily_shopper_demand_milli_units;
  probe->mean_daily_shopper_demand_milli_units =
      summary.mean_daily_shopper_demand_milli_units;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->checkout_bank_count = summary.checkout_bank_count;
  probe->mean_goods_stage_milli =
      summary.mean_goods_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu facility definitions (%zu distinct, known "
      "total daily shopper demand %lld milli units, mean "
      "daily shopper demand %lld, total floor area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu shelf-bank nodes, mean readiness stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu facility, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.facility_count, summary.distinct_facility_count,
      static_cast<long long>(
          summary.total_daily_shopper_demand_milli_units),
      static_cast<long long>(
          summary.mean_daily_shopper_demand_milli_units),
      static_cast<long long>(summary.total_floor_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_facility_count, summary.node_count,
      summary.shelf_bank_count,
      static_cast<long long>(
          summary.mean_goods_stage_milli),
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
            "##retail185_connectivity", ImVec2(0.0f, canvas_h),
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
          IM_COL32(120, 200, 120, 255), IM_COL32(90, 185, 170, 255),
          IM_COL32(70, 170, 90, 255),   IM_COL32(170, 120, 220, 255),
          IM_COL32(80, 150, 230, 255),  IM_COL32(220, 220, 150, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility185& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation185 evaluation =
            evaluate_facility185(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, operational_power %lld)",
            facility.id.c_str(),
            facility_kind_name185(facility.kind),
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
              detail::withheld_note185(evaluation, duplicate);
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
              std::to_string(evaluation.shelf_bank_count) +
              " shelf-bank nodes, mean readiness stage " +
              std::to_string(
                  evaluation.mean_goods_stage_milli);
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
            "##retail185_links", ImVec2(0.0f, canvas_h), true,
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
          IM_COL32(90, 185, 230, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility185& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation185 evaluation =
            evaluate_facility185(*state, facility.id);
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
          for (const Link185* link :
               distinct_links185(facility)) {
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
              detail::withheld_note185(evaluation, duplicate);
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
        "(delivery_route orange, shuttle_route yellow, "
        "connector blue, promo_route grey, "
        "supply_route purple, exchange_route red); "
        "withheld facilities are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic185& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!facility_rows.empty() &&
      ImGui::BeginTable("##retail185_facilities_table", 7,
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
    for (const FacilityRow185& row : facility_rows) {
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
              row.daily_shopper_demand_milli_units));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text185(row.status);
      ++result.facility_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##retail185_links_table", 7,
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
    for (const LinkRow185& row : link_rows) {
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
      detail::status_text185(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Storage-rack table: authored goods-class definitions
  // (goods_class, goods stage, footfall readiness share, congestion /
  // staff need, temperature window) per goods_class
  // node; empty nodes are in the node rows.
  {
    std::size_t goods_class_rows = 0;
    for (const NodeRow185& row : node_rows)
      if (row.kind == "shelf_bank") ++goods_class_rows;
    if (goods_class_rows > 0 &&
        ImGui::BeginTable("##retail185_shelf_banks_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Facility",
                              ImGuiTableColumnFlags_WidthFixed,
                              190.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("GoodsClass",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / footfall readiness share",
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
      for (const NodeRow185& row : node_rows) {
        if (row.kind != "shelf_bank") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.facility_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.goods_class.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.goods_stage_milli),
            static_cast<long long>(
                row.footfall_readiness_share_milli_permille));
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
        detail::status_text185(row.status);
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
  probe->footer = describe185(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::retail185
