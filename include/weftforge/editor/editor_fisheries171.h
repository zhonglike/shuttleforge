#pragma once

// Shuttleforge editor, 171st cut B group
// (2026-12-27): editor fisheries / livestock
// upgrade (site definitions, node table with
// authored species definitions, waterway
// link table and connectivity diagnostics
// data layer), mounted as a section of the
// existing Ecology panel (panels79 draw_ecology
// over ecology65, below the ecology65 species
// rows / distribution zones / zone map, the
// encounter157 section, the ecology165 biome
// definition section and the agriculture170
// farm section), not a new panel: sites
// are the stocked side of the ecology the
// panel already authors, so the site
// definitions live beside the species and
// zones. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a site; no node table, no species
// definition, no waterway link and no
// water balance exists in the editor):
//   - site definitions: id / name / kind
//     (freshwater_aquaculture, marine_cage, hatchery,
//     rice_fish, grazing_pasture, indoor_recirculating, confined_livestock
//     or fattening) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- aeration pressure in
//     milli kPa [100, 1000000], site area
//     in milli ha [1, 400000000000], annual
//     rainfall in milli cm [0, 300000], daily
//     water demand and authored daily water
//     capacity in milli m3 [0, 2000000000000],
//     feed supply / stock feed use / feed
//     losses in milli m3 per day
//     [0, 2000000000000], recycled-water share
//     in milli permille [0, 1000000] and ambient
//     temperature in milli deg C [-10000,
//     60000]. A parameter outside its legal
//     domain is a ParameterOutOfRange
//     diagnostic, never clamped silently; an
//     edit that would author one is refused by
//     name. The site kind must also agree with
//     the numbers that define it (each kind
//     states a legal stocked-area / rainfall
//     / recycled-share / waterway-pressure /
//     temperature window, see
//     site_kind_range171: an indoor_recirculating authors
//     annual rainfall exactly 0, a hatchery
//     site at least ten percent recycled share,
//     a freshwater_aquaculture site at least 110 kPa), else
//     SiteKindConflict. Authored feed must
//     conserve exactly: feed supply equals stock
//     feed use plus feed losses, else
//     FeedImbalance; authored daily water
//     demand over the authored daily water
//     capacity is CapacityExceeded;
//   - a node table per site: node id, name,
//     kind (junction / flow_meter / gate /
//     pump / feed_hub / water_source /
//     stock_unit / storage_tank), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], hydration
//     in milli permille [100, 1000000], flow
//     capacity in milli m3/day [0, 1000000000],
//     signed net flow in milli m3/day
//     [-1000000000, 1000000000] (positive =
//     water source supply or storage_tank release,
//     negative = species uptake or storage_tank
//     filling), stored water and water capacity
//     in milli m3 [0, 1000000000000], and an
//     authored species definition: species (unstocked /
//     grass_carp / shrimp / crab / cattle / sheep
//     / pig / poultry), growth stage in
//     milli stages [0, 5000] (1000 fry/young, 2000
//     juvenile, 3000 growing, 4000 finishing,
//     5000 market-ready), water need in milli
//     mm/day [0, 20000], light need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a stock_unit authors a
//     non-unstocked species (with stage at least 1000
//     and positive water / light need); every
//     other node authors unstocked with zero stage
//     and needs, else TopologyConflict. A species
//     node whose hydration is below twenty
//     milli permille per milli mm/day of water
//     need is WaterStressRisk; above 900000 milli
//     permille (shrimp and fattening sites exempt) is
//     OverSaturationRisk; an inverted temperature
//     window, or site ambient temperature
//     outside the species window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a flow_meter with degree
//     above one or a junction with degree below
//     two is TopologyConflict. Net flow must
//     agree with the node kind (a water_source
//     never authors negative net flow, a
//     stock_unit never positive, junction /
//     flow_meter / gate / pump /
//     feed_hub author exactly zero, a
//     storage_tank may fill or release), else
//     TopologyConflict; net flow beyond the
//     authored flow capacity is
//     CapacityExceeded. Only a storage_tank may
//     author stored water or water capacity,
//     stored water over water capacity is
//     CapacityExceeded, and a storage_tank flowing
//     with no water capacity is
//     TopologyConflict;
//   - an waterway link table per site:
//     link id, name, kind (main_waterway /
//     lateral_link / connector / gate_link /
//     buried_pipe / spur_link), surface
//     (concrete / geomembrane / earthen /
//     steel_pipe / drinker_line / pvc_pipe), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], gate count in
//     milli gates [1000, 20000], link section
//     in milli m2 [1000, 200000], pressure rating
//     in milli kPa [0, 1000000], seepage share
//     in milli permille [0, 200000], flow and
//     flow capacity in milli m3/day
//     [0, 1000000000] and authored seepage in
//     milli m3/day [0, 1000000000]. A from / to
//     naming no node in the site is
//     DanglingNode; duplicate link ids and
//     duplicate link signatures (same
//     unordered nodes, kind, surface and
//     parameters) are named; kind / surface /
//     site-kind contradictions (a lateral_link
//     outside a marine_cage / hatchery / rice_fish
//     / confined_livestock site, a drinker_line surface outside
//     an indoor_recirculating / hatchery / rice_fish site
//     or a non-drinker surface inside an indoor_recirculating,
//     a grazing_pasture link rated over 30000 or a
//     fattening link over 10000 milli kPa, a
//     indoor_recirculating seepage share over 40000 milli
//     permille, a fractional gate count, a
//     self-loop, a pressure rating under the
//     site aeration pressure, a gate_link
//     touching no gate node, a buried_pipe
//     touching no pump or feed_hub node)
//     are TopologyConflict; authored seepage
//     that disagrees with flow times seepage
//     share beyond ten percent plus 1000 milli
//     m3/day is SeepageConflict; a link flow
//     over its authored flow capacity is
//     CapacityExceeded; a site whose touched
//     nodes split into more than one connected
//     component is DisconnectedComponent (one
//     diagnostic per site);
//   - pure-function site summary: node and
//     link totals, component count,
//     water_source / stock_unit / storage_tank node
//     counts, total signed net flow, total
//     stored water and water capacity, storage_tank
//     fill in permille, mean growth stage and
//     mean light need over species nodes, total
//     stock water need, total link length,
//     mean pressure rating, total link flow
//     and flow capacity, water balance residual,
//     demand ratio in permille (daily water
//     demand over authored daily water
//     capacity), distinct node-kind /
//     link-kind / surface counts and a
//     connectivity index in permille (link
//     richness plus node-kind, link-kind and
//     surface breadth, capped, divided by the
//     component count), plus a health figure
//     (connectivity minus half the demand ratio,
//     capped), withheld by name under a
//     diagnostic that makes the figure
//     untrustworthy, never guessed. An empty
//     name does not withhold a figure. This is
//     authored-data arithmetic, not a growth or
//     feeding / watering simulation;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / shop158 /
//     craft159 / loot160 / buff161 / weather162
//     / vehicle163 / building164 / ecology165 /
//     water166 / road167 / power168 paradigm),
//     16 kinds: duplicate site id, empty site
//     name, parameter out of range, site-kind
//     conflict, duplicate node id, duplicate
//     link, topology conflict, seepage
//     conflict, water imbalance, dangling node,
//     isolated node, disconnected component,
//     authored capacity exceeded (site rows,
//     nodes per site, links per site, total
//     length per site, link flow, daily water
//     demand, node net flow, stored water),
//     water-stress risk, over-saturation and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed line;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize171).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; site kind and
//     every site parameter are authored
//     atomically, a node kind, species definition
//     and parameters are authored atomically and
//     a link kind, surface, nodes and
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
// Honest limits: runtime growth simulation
// NOT_DONE (nothing here grows a species, advances
// a growth stage or touches a solver),
// feeding / watering simulation NOT_DONE (no water
// flows over time, no storage_tank fills or
// releases, no hydration changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize171 is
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

namespace wf::editor::fisheries171 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeGrowthSimulationDone = false;
inline constexpr bool kFeedingWateringSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredFisheriesOnly = true;
inline constexpr std::size_t kAppPanelCount171 = 68;
inline constexpr std::size_t kI18nEntryCount171 = 114;
inline constexpr std::size_t kCjkMergeCount171 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxSites171 = 256;
inline constexpr std::size_t kMaxNodesPerSite171 = 1024;
inline constexpr std::size_t kMaxLinksPerSite171 = 2048;
inline constexpr std::size_t kMaxIdLength171 = 64;
inline constexpr std::size_t kMaxNodeIdLength171 = 48;
inline constexpr std::size_t kMaxNameLength171 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinWaterwayPressureMilliKpa171 = 100;
inline constexpr std::int64_t kMaxWaterwayPressureMilliKpa171 =
    1000000;
inline constexpr std::int64_t kMaxSiteAreaMilliHa171 =
    400000000000LL;
inline constexpr std::int64_t kMaxAnnualRainfallMilliCm171 = 300000;
inline constexpr std::int64_t kMaxDailyWaterMilliM3171 =
    2000000000000LL;
inline constexpr std::int64_t kMaxWaterMilliM3Day171 =
    2000000000000LL;
inline constexpr std::int64_t kMaxRecycledShareMilliPermille171 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC171 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC171 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM171 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeFlowCapacityMilliM3Day171 =
    1000000000;
inline constexpr std::int64_t kMaxNetFlowMilliM3Day171 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm171 = 10000000;
inline constexpr std::int64_t kMinGateCountMilli171 = 1000;
inline constexpr std::int64_t kMaxGateCountMilli171 = 20000;
inline constexpr std::int64_t kMinLinkSectionMilliM2171 = 1000;
inline constexpr std::int64_t kMaxLinkSectionMilliM2171 = 200000;
inline constexpr std::int64_t kMaxPressureRatingMilliKpa171 =
    1000000;
inline constexpr std::int64_t kMaxSeepageShareMilliPermille171 = 200000;
inline constexpr std::int64_t kMaxLinkFlowMilliM3Day171 =
    1000000000;
inline constexpr std::int64_t kMaxSeepageMilliM3Day171 = 1000000000;
inline constexpr std::int64_t
    kMaxStoredWaterMilliM3171 = 1000000000000LL;
inline constexpr std::int64_t kMaxGrazingPasturePressureRatingMilliKpa171 = 30000;
inline constexpr std::int64_t kMaxFatteningPressureRatingMilliKpa171 =
    10000;
inline constexpr std::int64_t kMaxIndoorRecirculatingSeepageShareMilliPermille171 =
    40000;
inline constexpr std::int64_t kMinHydrationMilliPermille171 = 100;
inline constexpr std::int64_t kMaxHydrationMilliPermille171 =
    1000000;
inline constexpr std::int64_t kMaxGrowthStageMilli171 = 5000;
inline constexpr std::int64_t kMaxWaterNeedMilliMmDay171 = 20000;
inline constexpr std::int64_t kMaxLightNeedMilliHoursDay171 = 24000;
// Water-stress threshold: hydration (milli
// permille) below this factor times the species
// water need (milli mm/day) is WaterStressRisk.
inline constexpr std::int64_t kWaterStressHydrationPerWaterNeed171 = 20;
inline constexpr std::int64_t
    kOverSaturationRiskHydrationMilliPermille171 = 900000;

enum class SiteKind171 {
  FreshwaterAquaculture,
  MarineCage,
  Hatchery,
  RiceFish,
  GrazingPasture,
  IndoorRecirculating,
  ConfinedLivestock,
  Fattening,
};

inline const char* site_kind_name171(SiteKind171 site_kind) {
  switch (site_kind) {
    case SiteKind171::FreshwaterAquaculture: return "freshwater_aquaculture";
    case SiteKind171::MarineCage: return "marine_cage";
    case SiteKind171::Hatchery: return "hatchery";
    case SiteKind171::RiceFish: return "rice_fish";
    case SiteKind171::GrazingPasture: return "grazing_pasture";
    case SiteKind171::IndoorRecirculating: return "indoor_recirculating";
    case SiteKind171::ConfinedLivestock: return "confined_livestock";
    case SiteKind171::Fattening: return "fattening";
  }
  return "freshwater_aquaculture";
}

// Window that defines a site_kind. A site
// authored outside its window is a
// SiteKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct SiteKindRange171 {
  std::int64_t area_lo;
  std::int64_t area_hi;
  std::int64_t rainfall_lo;
  std::int64_t rainfall_hi;
  std::int64_t recycled_lo;
  std::int64_t recycled_hi;
  std::int64_t pressure_lo;
  std::int64_t pressure_hi;
  std::int64_t temperature_lo;
  std::int64_t temperature_hi;
};

inline SiteKindRange171 site_kind_range171(
    SiteKind171 site_kind) {
  switch (site_kind) {
    case SiteKind171::FreshwaterAquaculture:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case SiteKind171::MarineCage:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case SiteKind171::Hatchery:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case SiteKind171::RiceFish:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case SiteKind171::GrazingPasture:
      return {1, 100000000, 30000, 150000, 0, 1000000, 100,
              30000, -10000, 50000};
    case SiteKind171::IndoorRecirculating:
      return {10000, 500000000, 0, 0, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case SiteKind171::ConfinedLivestock:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case SiteKind171::Fattening:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, 10000, 45000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind171 {
  Junction,
  FlowMeter,
  Gate,
  Pump,
  FeedHub,
  WaterSource,
  StockUnit,
  StorageTank,
};

inline const char* node_kind_name171(NodeKind171 kind) {
  switch (kind) {
    case NodeKind171::Junction: return "junction";
    case NodeKind171::FlowMeter: return "flow_meter";
    case NodeKind171::Gate:
      return "gate";
    case NodeKind171::Pump: return "pump";
    case NodeKind171::FeedHub: return "feed_hub";
    case NodeKind171::WaterSource: return "water_source";
    case NodeKind171::StockUnit: return "stock_unit";
    case NodeKind171::StorageTank: return "storage_tank";
  }
  return "junction";
}

enum class LinkKind171 {
  MainWaterway,
  LateralLink,
  Connector,
  GateLink,
  BuriedPipe,
  SpurLink,
};

inline const char* link_kind_name171(LinkKind171 kind) {
  switch (kind) {
    case LinkKind171::MainWaterway: return "main_waterway";
    case LinkKind171::LateralLink: return "lateral_link";
    case LinkKind171::Connector: return "connector";
    case LinkKind171::GateLink:
      return "gate_link";
    case LinkKind171::BuriedPipe:
      return "buried_pipe";
    case LinkKind171::SpurLink: return "spur_link";
  }
  return "main_waterway";
}

enum class Surface171 {
  Concrete,
  Geomembrane,
  Earthen,
  SteelPipe,
  DrinkerLine,
  PvcPipe,
};

inline const char* surface_name171(Surface171 surface) {
  switch (surface) {
    case Surface171::Concrete: return "concrete";
    case Surface171::Geomembrane: return "geomembrane";
    case Surface171::Earthen: return "earthen";
    case Surface171::SteelPipe: return "steel_pipe";
    case Surface171::DrinkerLine: return "drinker_line";
    case Surface171::PvcPipe: return "pvc_pipe";
  }
  return "concrete";
}

enum class Species171 {
  Unstocked,
  GrassCarp,
  Shrimp,
  Crab,
  Cattle,
  Sheep,
  Pig,
  Poultry,
};

inline const char* species_name171(Species171 species) {
  switch (species) {
    case Species171::Unstocked: return "unstocked";
    case Species171::GrassCarp: return "grass_carp";
    case Species171::Shrimp: return "shrimp";
    case Species171::Crab: return "crab";
    case Species171::Cattle: return "cattle";
    case Species171::Sheep: return "sheep";
    case Species171::Pig: return "pig";
    case Species171::Poultry: return "poultry";
  }
  return "unstocked";
}

enum class DiagnosticKind171 {
  DuplicateSiteId,
  EmptySiteName,
  ParameterOutOfRange,
  SiteKindConflict,
  DuplicateNodeId,
  DuplicateLink,
  TopologyConflict,
  SeepageConflict,
  FeedImbalance,
  DanglingNode,
  IsolatedNode,
  DisconnectedComponent,
  CapacityExceeded,
  WaterStressRisk,
  OverSaturationRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name171(
    DiagnosticKind171 kind) {
  switch (kind) {
    case DiagnosticKind171::DuplicateSiteId:
      return "DuplicateSiteId";
    case DiagnosticKind171::EmptySiteName:
      return "EmptySiteName";
    case DiagnosticKind171::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind171::SiteKindConflict:
      return "SiteKindConflict";
    case DiagnosticKind171::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind171::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind171::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind171::SeepageConflict:
      return "SeepageConflict";
    case DiagnosticKind171::FeedImbalance:
      return "FeedImbalance";
    case DiagnosticKind171::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind171::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind171::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind171::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind171::WaterStressRisk:
      return "WaterStressRisk";
    case DiagnosticKind171::OverSaturationRisk:
      return "OverSaturationRisk";
    case DiagnosticKind171::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err171(const char* name,
                          const std::string& detail) {
  return std::string("Fisheries171") + name + ":" + detail;
}
inline bool valid_id171(const std::string& id,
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
inline bool blank171(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free171(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp171(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node171 {
  std::string id;
  std::string name;
  NodeKind171 kind = NodeKind171::Junction;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t hydration_milli_permille = 10000;
  std::int64_t flow_capacity_milli_m3_day = 2000000;
  // Signed net flow: positive water-source
  // supply or storage_tank release, negative species
  // uptake or storage_tank filling, zero for
  // passive node kinds.
  std::int64_t net_flow_milli_m3_day = 0;
  // StorageTank only: stored water never above
  // water capacity (CapacityExceeded).
  std::int64_t stored_water_milli_m3 = 0;
  std::int64_t water_capacity_milli_m3 = 0;
  // Authored species definition. Only a stock_unit
  // authors a non-unstocked species; every other node
  // authors unstocked with zero stage and needs.
  Species171 species = Species171::Unstocked;
  std::int64_t growth_stage_milli = 0;
  std::int64_t water_need_milli_mm_day = 0;
  std::int64_t light_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node171& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           hydration_milli_permille == o.hydration_milli_permille &&
           flow_capacity_milli_m3_day ==
               o.flow_capacity_milli_m3_day &&
           net_flow_milli_m3_day == o.net_flow_milli_m3_day &&
           stored_water_milli_m3 ==
               o.stored_water_milli_m3 &&
           water_capacity_milli_m3 ==
               o.water_capacity_milli_m3 &&
           species == o.species &&
           growth_stage_milli == o.growth_stage_milli &&
           water_need_milli_mm_day ==
               o.water_need_milli_mm_day &&
           light_need_milli_hours_day ==
               o.light_need_milli_hours_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link171 {
  std::string id;
  std::string name;
  LinkKind171 kind = LinkKind171::MainWaterway;
  Surface171 surface = Surface171::Concrete;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t gate_count_milli = 2000;
  std::int64_t link_section_milli_m2 = 70000;
  std::int64_t pressure_rating_milli_kpa = 35000;
  std::int64_t seepage_share_milli_permille = 20000;
  std::int64_t flow_milli_m3_day = 1000000;
  std::int64_t flow_capacity_milli_m3_day = 2000000;
  std::int64_t seepage_milli_m3_day = 20000;
  bool operator==(const Link171& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           surface == o.surface && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           gate_count_milli == o.gate_count_milli &&
           link_section_milli_m2 == o.link_section_milli_m2 &&
           pressure_rating_milli_kpa == o.pressure_rating_milli_kpa &&
           seepage_share_milli_permille == o.seepage_share_milli_permille &&
           flow_milli_m3_day == o.flow_milli_m3_day &&
           flow_capacity_milli_m3_day ==
               o.flow_capacity_milli_m3_day &&
           seepage_milli_m3_day == o.seepage_milli_m3_day;
  }
};

struct Site171 {
  std::string id;
  std::string name;
  SiteKind171 kind = SiteKind171::MarineCage;
  std::int64_t waterway_pressure_milli_kpa = 10000;
  std::int64_t site_area_milli_ha = 5000000;
  std::int64_t annual_rainfall_milli_cm = 50000;
  std::int64_t daily_water_demand_milli_m3 = 60000000;
  // Authored daily capacity, milli m3 per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_water_capacity_milli_m3 = 120000000;
  std::int64_t feed_supply_milli_m3_day = 70000000;
  std::int64_t stock_feed_use_milli_m3_day = 60000000;
  std::int64_t feed_losses_milli_m3_day = 10000000;
  std::int64_t recycled_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node171> nodes;
  std::vector<Link171> links;
  const Node171* find_node(const std::string& node_id) const {
    for (const Node171& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link171* find_link(
      const std::string& link_id) const {
    for (const Link171& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Site171& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           waterway_pressure_milli_kpa == o.waterway_pressure_milli_kpa &&
           site_area_milli_ha == o.site_area_milli_ha &&
           annual_rainfall_milli_cm == o.annual_rainfall_milli_cm &&
           daily_water_demand_milli_m3 ==
               o.daily_water_demand_milli_m3 &&
           daily_water_capacity_milli_m3 ==
               o.daily_water_capacity_milli_m3 &&
           feed_supply_milli_m3_day ==
               o.feed_supply_milli_m3_day &&
           stock_feed_use_milli_m3_day ==
               o.stock_feed_use_milli_m3_day &&
           feed_losses_milli_m3_day ==
               o.feed_losses_milli_m3_day &&
           recycled_share_milli_permille ==
               o.recycled_share_milli_permille &&
           temperature_milli_c == o.temperature_milli_c &&
           nodes == o.nodes && links == o.links;
  }
};

struct State171 {
  std::size_t capacity = 64;  // authored site rows
  // Authored node / link bounds per site.
  std::size_t max_nodes_per_site = 128;
  std::size_t max_links_per_site = 256;
  // Authored total-length bound per site, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_site = 100000000;
  std::vector<Site171> sites;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateSiteId diagnostic, never used.
  const Site171* find_site(const std::string& id) const {
    for (const Site171& site : sites)
      if (site.id == id) return &site;
    return nullptr;
  }
  bool operator==(const State171& o) const {
    return capacity == o.capacity &&
           max_nodes_per_site == o.max_nodes_per_site &&
           max_links_per_site ==
               o.max_links_per_site &&
           max_total_length_per_site ==
               o.max_total_length_per_site &&
           sites == o.sites &&
           authored_only == o.authored_only;
  }
};

inline State171 make_default_state171() { return State171(); }

inline Node171 make_node171(
    const std::string& id, const std::string& name,
    NodeKind171 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t hydration_milli_permille,
    std::int64_t flow_capacity_milli_m3_day,
    std::int64_t net_flow_milli_m3_day,
    std::int64_t stored_water_milli_m3 = 0,
    std::int64_t water_capacity_milli_m3 = 0) {
  Node171 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.hydration_milli_permille = hydration_milli_permille;
  node.flow_capacity_milli_m3_day = flow_capacity_milli_m3_day;
  node.net_flow_milli_m3_day = net_flow_milli_m3_day;
  node.stored_water_milli_m3 = stored_water_milli_m3;
  node.water_capacity_milli_m3 = water_capacity_milli_m3;
  if (kind == NodeKind171::StockUnit) {
    // Convenience species definition for a species
    // node; set_node171 authors it atomically
    // when a different species is wanted.
    node.species = Species171::GrassCarp;
    node.growth_stage_milli = 3000;
    node.water_need_milli_mm_day = 5000;
    node.light_need_milli_hours_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link171 make_link171(
    const std::string& id, const std::string& name,
    LinkKind171 kind, Surface171 surface,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t gate_count_milli, std::int64_t link_section_milli_m2,
    std::int64_t pressure_rating_milli_kpa,
    std::int64_t seepage_share_milli_permille,
    std::int64_t flow_milli_m3_day,
    std::int64_t flow_capacity_milli_m3_day,
    std::int64_t seepage_milli_m3_day) {
  Link171 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.surface = surface;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.gate_count_milli = gate_count_milli;
  link.link_section_milli_m2 = link_section_milli_m2;
  link.pressure_rating_milli_kpa = pressure_rating_milli_kpa;
  link.seepage_share_milli_permille = seepage_share_milli_permille;
  link.flow_milli_m3_day = flow_milli_m3_day;
  link.flow_capacity_milli_m3_day = flow_capacity_milli_m3_day;
  link.seepage_milli_m3_day = seepage_milli_m3_day;
  return link;
}

inline Site171 make_site171(
    const std::string& id, const std::string& name,
    SiteKind171 kind, std::int64_t waterway_pressure_milli_kpa,
    std::int64_t site_area_milli_ha,
    std::int64_t annual_rainfall_milli_cm,
    std::int64_t daily_water_demand_milli_m3,
    std::int64_t daily_water_capacity_milli_m3,
    std::int64_t feed_supply_milli_m3_day,
    std::int64_t stock_feed_use_milli_m3_day,
    std::int64_t feed_losses_milli_m3_day,
    std::int64_t recycled_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Site171 site;
  site.id = id;
  site.name = name;
  site.kind = kind;
  site.waterway_pressure_milli_kpa = waterway_pressure_milli_kpa;
  site.site_area_milli_ha = site_area_milli_ha;
  site.annual_rainfall_milli_cm = annual_rainfall_milli_cm;
  site.daily_water_demand_milli_m3 =
      daily_water_demand_milli_m3;
  site.daily_water_capacity_milli_m3 =
      daily_water_capacity_milli_m3;
  site.feed_supply_milli_m3_day = feed_supply_milli_m3_day;
  site.stock_feed_use_milli_m3_day = stock_feed_use_milli_m3_day;
  site.feed_losses_milli_m3_day =
      feed_losses_milli_m3_day;
  site.recycled_share_milli_permille =
      recycled_share_milli_permille;
  site.temperature_milli_c = temperature_milli_c;
  return site;
}

// ---- Pure-function data layer ----------------------
// Pure functions of the authored rows. Distinct
// nodes / links are first rows per id;
// duplicate rows never contribute.
inline std::vector<const Node171*> distinct_nodes171(
    const Site171& site) {
  std::vector<const Node171*> out;
  std::set<std::string> seen;
  for (const Node171& node : site.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link171*> distinct_links171(
    const Site171& site) {
  std::vector<const Link171*> out;
  std::set<std::string> seen;
  for (const Link171& link : site.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree171(const Site171& site,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node171* node : distinct_nodes171(site))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link171* link :
       distinct_links171(site)) {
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
inline std::size_t component_count171(
    const Site171& site) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node171* node : distinct_nodes171(site))
    node_ids.insert(node->id);
  for (const Link171* link :
       distinct_links171(site)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::set<std::string> visited;
  std::size_t components = 0;
  for (const auto& entry : adjacency) {
    if (!visited.insert(entry.first).second) continue;
    ++components;
    std::vector<std::string> stack;
    stack.push_back(entry.first);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      for (const std::string& next : adjacency[at])
        if (visited.insert(next).second) stack.push_back(next);
    }
  }
  return components;
}

inline std::size_t node_kind_count171(const Site171& site,
                                      NodeKind171 kind) {
  std::size_t count = 0;
  for (const Node171* node : distinct_nodes171(site))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count171(
    const Site171& site, LinkKind171 kind) {
  std::size_t count = 0;
  for (const Link171* link :
       distinct_links171(site))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count171(
    const Site171& site) {
  std::set<int> seen;
  for (const Node171* node : distinct_nodes171(site))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count171(
    const Site171& site) {
  std::set<int> seen;
  for (const Link171* link :
       distinct_links171(site))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_surface_count171(
    const Site171& site) {
  std::set<int> seen;
  for (const Link171* link :
       distinct_links171(site))
    seen.insert(static_cast<int>(link->surface));
  return seen.size();
}

inline std::int64_t total_length171(
    const Site171& site) {
  std::int64_t total = 0;
  for (const Link171* link :
       distinct_links171(site))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_flow171(
    const Site171& site) {
  std::int64_t total = 0;
  for (const Link171* link :
       distinct_links171(site))
    total += link->flow_milli_m3_day;
  return total;
}

inline std::int64_t total_link_capacity171(
    const Site171& site) {
  std::int64_t total = 0;
  for (const Link171* link :
       distinct_links171(site))
    total += link->flow_capacity_milli_m3_day;
  return total;
}

// Mean link pressure rating, milli kPa; zero with
// no links.
inline std::int64_t mean_pressure_rating171(
    const Site171& site) {
  const std::size_t count = distinct_links171(site).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link171* link :
       distinct_links171(site))
    total += link->pressure_rating_milli_kpa;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_gate_count171(
    const Site171& site) {
  const std::size_t count = distinct_links171(site).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link171* link :
       distinct_links171(site))
    total += link->gate_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// Feed supply minus stock feed use minus water
// losses,
// milli m3 per day; zero is exact authored
// water conservation.
inline std::int64_t water_residual171(
    const Site171& site) {
  return site.feed_supply_milli_m3_day -
         site.stock_feed_use_milli_m3_day -
         site.feed_losses_milli_m3_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille171(
    const Site171& site) {
  if (site.daily_water_capacity_milli_m3 <= 0) return 0;
  return site.daily_water_demand_milli_m3 * 1000 /
         site.daily_water_capacity_milli_m3;
}

// Authored seepage at the authored flow and seepage
// share, milli m3/day: flow_milli_m3_day *
// seepage_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored seepage is returned so no
// seepage
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_seepage171(const Link171& link) {
  if (link.flow_milli_m3_day < 0 ||
      link.flow_milli_m3_day > kMaxLinkFlowMilliM3Day171 ||
      link.seepage_share_milli_permille < 0 ||
      link.seepage_share_milli_permille >
          kMaxSeepageShareMilliPermille171)
    return link.seepage_milli_m3_day;
  return link.flow_milli_m3_day *
         link.seepage_share_milli_permille / 1000000;
}

// Connectivity index in permille: link
// richness (20 per distinct link) plus
// node-kind breadth (60 per distinct node kind)
// plus link-kind breadth (60 per distinct
// link kind) plus surface breadth (40 per
// distinct surface), capped at 1000, divided by
// the connected-component count (a split site
// is less connected). Authored arithmetic only,
// not a measured site index.
inline std::int64_t connectivity_permille171(
    const Site171& site) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links171(site).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count171(site)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count171(site)) *
          60 +
      static_cast<std::int64_t>(
          distinct_surface_count171(site)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count171(site);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille171(
    const Site171& site) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille171(site) / 2);
  const std::int64_t score =
      connectivity_permille171(site) - penalty;
  return score < 0 ? 0 : score;
}

// Mean growth stage over distinct species nodes,
// milli stages; zero with no species node.
inline std::int64_t mean_growth_stage171(
    const Site171& site) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node171* node : distinct_nodes171(site))
    if (node->kind == NodeKind171::StockUnit) {
      total += node->growth_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock water need over distinct
// species nodes, milli mm/day.
inline std::int64_t total_water_need171(
    const Site171& site) {
  std::int64_t total = 0;
  for (const Node171* node : distinct_nodes171(site))
    if (node->kind == NodeKind171::StockUnit)
      total += node->water_need_milli_mm_day;
  return total;
}

// Mean light need over distinct species nodes,
// milli hours/day; zero with no species node.
inline std::int64_t mean_light_need171(
    const Site171& site) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node171* node : distinct_nodes171(site))
    if (node->kind == NodeKind171::StockUnit) {
      total += node->light_need_milli_hours_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state171(const State171& state) {
  if (!state.authored_only)
    return detail::err171("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxSites171)
    return detail::err171(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_site < 1 ||
      state.max_nodes_per_site > kMaxNodesPerSite171)
    return detail::err171(
        "MaxNodesInvalid",
        "max_nodes_per_site=" +
            std::to_string(state.max_nodes_per_site));
  if (state.max_links_per_site < 1 ||
      state.max_links_per_site >
          kMaxLinksPerSite171)
    return detail::err171(
        "MaxLinksInvalid",
        "max_links_per_site=" +
            std::to_string(state.max_links_per_site));
  if (state.max_total_length_per_site < 1 ||
      state.max_total_length_per_site > 4000000000000LL)
    return detail::err171(
        "MaxTotalLengthInvalid",
        "max_total_length_per_site=" +
            std::to_string(state.max_total_length_per_site));
  if (state.sites.size() > kMaxSites171)
    return detail::err171(
        "SiteCountOverCap",
        "count=" + std::to_string(state.sites.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Site171& site : state.sites) {
    if (!detail::valid_id171(site.id, kMaxIdLength171))
      return detail::err171("SiteIdInvalid",
                            "id=" + site.id);
    if (site.name.size() > kMaxNameLength171 ||
        !detail::control_free171(site.name))
      return detail::err171("SiteNameInvalid",
                            "id=" + site.id);
    if (!wide(site.waterway_pressure_milli_kpa) ||
        !wide(site.site_area_milli_ha) ||
        !wide(site.annual_rainfall_milli_cm) ||
        !wide(site.daily_water_demand_milli_m3) ||
        !wide(site.daily_water_capacity_milli_m3) ||
        !wide(site.feed_supply_milli_m3_day) ||
        !wide(site.stock_feed_use_milli_m3_day) ||
        !wide(site.feed_losses_milli_m3_day) ||
        !wide(site.recycled_share_milli_permille) ||
        !wide(site.temperature_milli_c))
      return detail::err171("SiteParameterInvalid",
                            "id=" + site.id);
    if (site.nodes.size() > kMaxNodesPerSite171)
      return detail::err171(
          "NodeCountOverCap",
          "id=" + site.id +
              ":count=" + std::to_string(site.nodes.size()));
    for (const Node171& node : site.nodes) {
      if (!detail::valid_id171(node.id, kMaxNodeIdLength171))
        return detail::err171(
            "NodeIdInvalid",
            "site=" + site.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength171 ||
          !detail::control_free171(node.name))
        return detail::err171(
            "NodeNameInvalid",
            "site=" + site.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.hydration_milli_permille) ||
          !wide(node.flow_capacity_milli_m3_day) ||
          !wide(node.net_flow_milli_m3_day) ||
          !wide(node.stored_water_milli_m3) ||
          !wide(node.water_capacity_milli_m3) ||
          !wide(node.growth_stage_milli) ||
          !wide(node.water_need_milli_mm_day) ||
          !wide(node.light_need_milli_hours_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err171(
            "NodeParameterInvalid",
            "site=" + site.id + ":node=" + node.id);
    }
    if (site.links.size() > kMaxLinksPerSite171)
      return detail::err171(
          "LinkCountOverCap",
          "id=" + site.id + ":count=" +
              std::to_string(site.links.size()));
    for (const Link171& link : site.links) {
      if (!detail::valid_id171(link.id, kMaxNodeIdLength171))
        return detail::err171(
            "LinkIdInvalid",
            "site=" + site.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength171 ||
          !detail::control_free171(link.name))
        return detail::err171(
            "LinkNameInvalid",
            "site=" + site.id +
                ":link=" + link.id);
      if (!detail::valid_id171(link.from_node,
                               kMaxNodeIdLength171) ||
          !detail::valid_id171(link.to_node,
                               kMaxNodeIdLength171))
        return detail::err171(
            "LinkNodeInvalid",
            "site=" + site.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.gate_count_milli) ||
          !wide(link.link_section_milli_m2) ||
          !wide(link.pressure_rating_milli_kpa) ||
          !wide(link.seepage_share_milli_permille) ||
          !wide(link.flow_milli_m3_day) ||
          !wide(link.flow_capacity_milli_m3_day) ||
          !wide(link.seepage_milli_m3_day))
        return detail::err171(
            "LinkParameterInvalid",
            "site=" + site.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic171 {
  DiagnosticKind171 kind =
      DiagnosticKind171::ParameterOutOfRange;
  std::string entity;     // site / node / link / sites
  std::string subject;    // site id (or sites)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // site row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic171 make_diagnostic171(
    DiagnosticKind171 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic171 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err171(diagnostic_kind_name171(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain171 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain171> site_domains171(
    const Site171& site) {
  std::vector<ParamDomain171> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain171 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("waterway_pressure_milli_kpa", site.waterway_pressure_milli_kpa,
      kMinWaterwayPressureMilliKpa171, kMaxWaterwayPressureMilliKpa171);
  add("site_area_milli_ha", site.site_area_milli_ha,
      1, kMaxSiteAreaMilliHa171);
  add("annual_rainfall_milli_cm", site.annual_rainfall_milli_cm,
      0, kMaxAnnualRainfallMilliCm171);
  add("daily_water_demand_milli_m3",
      site.daily_water_demand_milli_m3, 0,
      kMaxDailyWaterMilliM3171);
  add("daily_water_capacity_milli_m3",
      site.daily_water_capacity_milli_m3, 0,
      kMaxDailyWaterMilliM3171);
  add("feed_supply_milli_m3_day",
      site.feed_supply_milli_m3_day, 0,
      kMaxWaterMilliM3Day171);
  add("stock_feed_use_milli_m3_day",
      site.stock_feed_use_milli_m3_day, 0, kMaxWaterMilliM3Day171);
  add("feed_losses_milli_m3_day",
      site.feed_losses_milli_m3_day, 0,
      kMaxWaterMilliM3Day171);
  add("recycled_share_milli_permille",
      site.recycled_share_milli_permille, 0,
      kMaxRecycledShareMilliPermille171);
  add("temperature_milli_c", site.temperature_milli_c,
      kMinTemperatureMilliC171, kMaxTemperatureMilliC171);
  return domains;
}
inline std::vector<ParamDomain171> node_domains171(
    const Node171& node) {
  std::vector<ParamDomain171> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain171 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM171,
      kMaxCoordinateMilliM171);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM171,
      kMaxCoordinateMilliM171);
  add("hydration_milli_permille",
      node.hydration_milli_permille,
      kMinHydrationMilliPermille171,
      kMaxHydrationMilliPermille171);
  add("flow_capacity_milli_m3_day", node.flow_capacity_milli_m3_day,
      0, kMaxNodeFlowCapacityMilliM3Day171);
  add("net_flow_milli_m3_day", node.net_flow_milli_m3_day,
      -kMaxNetFlowMilliM3Day171, kMaxNetFlowMilliM3Day171);
  add("stored_water_milli_m3", node.stored_water_milli_m3,
      0, kMaxStoredWaterMilliM3171);
  add("water_capacity_milli_m3",
      node.water_capacity_milli_m3, 0,
      kMaxStoredWaterMilliM3171);
  add("growth_stage_milli", node.growth_stage_milli, 0,
      kMaxGrowthStageMilli171);
  add("water_need_milli_mm_day",
      node.water_need_milli_mm_day, 0,
      kMaxWaterNeedMilliMmDay171);
  add("light_need_milli_hours_day",
      node.light_need_milli_hours_day, 0,
      kMaxLightNeedMilliHoursDay171);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC171, kMaxTemperatureMilliC171);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC171, kMaxTemperatureMilliC171);
  return domains;
}
inline std::vector<ParamDomain171> link_domains171(
    const Link171& link) {
  std::vector<ParamDomain171> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain171 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm171);
  add("gate_count_milli", link.gate_count_milli,
      kMinGateCountMilli171, kMaxGateCountMilli171);
  add("link_section_milli_m2", link.link_section_milli_m2, kMinLinkSectionMilliM2171,
      kMaxLinkSectionMilliM2171);
  add("pressure_rating_milli_kpa", link.pressure_rating_milli_kpa, 0,
      kMaxPressureRatingMilliKpa171);
  add("seepage_share_milli_permille",
      link.seepage_share_milli_permille, 0,
      kMaxSeepageShareMilliPermille171);
  add("flow_milli_m3_day", link.flow_milli_m3_day, 0,
      kMaxLinkFlowMilliM3Day171);
  add("flow_capacity_milli_m3_day",
      link.flow_capacity_milli_m3_day, 0,
      kMaxLinkFlowMilliM3Day171);
  add("seepage_milli_m3_day", link.seepage_milli_m3_day, 0,
      kMaxSeepageMilliM3Day171);
  return domains;
}
// First site_kind rule the site breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string site_kind_conflict171(
    const Site171& site, std::string* field) {
  const SiteKindRange171 range =
      site_kind_range171(site.kind);
  const auto check = [field](const char* name,
                             std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) -> std::string {
    if (value >= lo && value <= hi) return "";
    *field = name;
    return std::string(name) + "=" + std::to_string(value) +
           ":site_kind_range=" + std::to_string(lo) + ".." +
           std::to_string(hi);
  };
  std::string conflict = check("site_area_milli_ha",
                               site.site_area_milli_ha,
                               range.area_lo, range.area_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("annual_rainfall_milli_cm",
                   site.annual_rainfall_milli_cm, range.rainfall_lo,
                   range.rainfall_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("recycled_share_milli_permille",
                   site.recycled_share_milli_permille,
                   range.recycled_lo, range.recycled_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("waterway_pressure_milli_kpa",
                   site.waterway_pressure_milli_kpa,
                   range.pressure_lo, range.pressure_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("temperature_milli_c",
                   site.temperature_milli_c,
                   range.temperature_lo, range.temperature_hi);
  if (!conflict.empty()) return conflict;
  field->clear();
  return "";
}
// First topology contradiction of a link in its
// site; empty when it agrees. Heal fixes every
// broken rule of the link at once. End node kinds
// are only judged when both nodes exist (a
// dangling node is its own diagnostic).
inline std::string link_conflict171(
    const Site171& site, const Link171& link,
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
  if (link.kind == LinkKind171::LateralLink &&
      site.kind != SiteKind171::MarineCage &&
      site.kind != SiteKind171::Hatchery &&
      site.kind != SiteKind171::RiceFish &&
      site.kind != SiteKind171::ConfinedLivestock)
    return conflict(
        "kind",
        std::string("kind=lateral_link:site_kind=") +
            site_kind_name171(site.kind) +
            ":expected=marine_cage_or_hatchery_or_"
            "rice_fish_or_confined_livestock");
  if (link.surface == Surface171::DrinkerLine &&
      site.kind != SiteKind171::IndoorRecirculating &&
      site.kind != SiteKind171::Hatchery &&
      site.kind != SiteKind171::RiceFish)
    return conflict(
        "surface",
        std::string("surface=drinker_line:site_kind=") +
            site_kind_name171(site.kind) +
            ":expected=indoor_recirculating_or_hatchery_or_"
            "rice_fish");
  if (site.kind == SiteKind171::IndoorRecirculating &&
      link.surface != Surface171::DrinkerLine)
    return conflict(
        "surface",
        std::string("surface=") +
            surface_name171(link.surface) +
            ":site_kind=indoor_recirculating:expected=drinker_line");
  if (site.kind == SiteKind171::GrazingPasture &&
      link.pressure_rating_milli_kpa >
          kMaxGrazingPasturePressureRatingMilliKpa171)
    return conflict(
        "pressure_rating_milli_kpa",
        "site_kind=grazing_pasture:pressure_rating_milli_kpa=" +
            std::to_string(link.pressure_rating_milli_kpa) +
            ":expected<=" +
            std::to_string(kMaxGrazingPasturePressureRatingMilliKpa171));
  if (site.kind == SiteKind171::Fattening &&
      link.pressure_rating_milli_kpa >
          kMaxFatteningPressureRatingMilliKpa171)
    return conflict(
        "pressure_rating_milli_kpa",
        "site_kind=fattening:pressure_rating_milli_kpa=" +
            std::to_string(link.pressure_rating_milli_kpa) +
            ":expected<=" +
            std::to_string(kMaxFatteningPressureRatingMilliKpa171));
  if (site.kind == SiteKind171::IndoorRecirculating &&
      link.seepage_share_milli_permille >
          kMaxIndoorRecirculatingSeepageShareMilliPermille171)
    return conflict(
        "seepage_share_milli_permille",
        "site_kind=indoor_recirculating:seepage_share_milli_permille=" +
            std::to_string(link.seepage_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxIndoorRecirculatingSeepageShareMilliPermille171));
  if (link.pressure_rating_milli_kpa >= 0 &&
      link.pressure_rating_milli_kpa <
          site.waterway_pressure_milli_kpa &&
      site.waterway_pressure_milli_kpa >=
          kMinWaterwayPressureMilliKpa171 &&
      site.waterway_pressure_milli_kpa <=
          kMaxWaterwayPressureMilliKpa171)
    return conflict(
        "pressure_rating_milli_kpa",
        "pressure_rating_milli_kpa=" +
            std::to_string(link.pressure_rating_milli_kpa) +
            ":waterway_pressure_milli_kpa=" +
            std::to_string(site.waterway_pressure_milli_kpa) +
            ":expected=rating_at_least_nominal");
  if (link.gate_count_milli % 1000 != 0)
    return conflict(
        "gate_count_milli",
        "gate_count_milli=" +
            std::to_string(link.gate_count_milli) +
            ":expected=whole_gates");
  const Node171* from = site.find_node(link.from_node);
  const Node171* to = site.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind171::GateLink &&
        from->kind != NodeKind171::Gate &&
        to->kind != NodeKind171::Gate)
      return conflict(
          "kind",
          "kind=gate_link:from_kind=" +
              std::string(node_kind_name171(from->kind)) +
              ":to_kind=" + node_kind_name171(to->kind) +
              ":expected=gate_node_at_an_end");
    if (link.kind == LinkKind171::BuriedPipe &&
        from->kind != NodeKind171::Pump &&
        from->kind != NodeKind171::FeedHub &&
        to->kind != NodeKind171::Pump &&
        to->kind != NodeKind171::FeedHub)
      return conflict(
          "kind",
          "kind=buried_pipe:from_kind=" +
              std::string(node_kind_name171(from->kind)) +
              ":to_kind=" + node_kind_name171(to->kind) +
              ":expected=pump_or_feed_hub_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored seepage disagrees with flow times
// seepage share; empty when it agrees within ten
// percent plus 1000 milli m3/day.
inline std::string seepage_conflict171(
    const Link171& link, std::string* field) {
  const std::int64_t expected =
      expected_seepage171(link);
  const std::int64_t tolerance =
      1000 + (expected > 0 ? expected / 10 : 0);
  const std::int64_t delta =
      link.seepage_milli_m3_day > expected
          ? link.seepage_milli_m3_day - expected
          : expected - link.seepage_milli_m3_day;
  if (delta <= tolerance) {
    field->clear();
    return "";
  }
  *field = "seepage_milli_m3_day";
  return "seepage_milli_m3_day=" +
         std::to_string(link.seepage_milli_m3_day) +
         ":load_times_loss_share=" +
         std::to_string(expected) +
         ":tolerance=" + std::to_string(tolerance);
}
inline std::string link_signature171(
    const Link171& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name171(link.kind) + "|" +
         surface_name171(link.surface) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.gate_count_milli) + "|" +
         std::to_string(link.link_section_milli_m2) + "|" +
         std::to_string(link.pressure_rating_milli_kpa) + "|" +
         std::to_string(link.seepage_share_milli_permille) + "|" +
         std::to_string(link.flow_milli_m3_day) + "|" +
         std::to_string(link.flow_capacity_milli_m3_day) + "|" +
         std::to_string(link.seepage_milli_m3_day);
}
}  // namespace detail

inline std::vector<Diagnostic171> diagnostics171(
    const State171& state) {
  std::vector<Diagnostic171> out;
  if (state.sites.size() > state.capacity) {
    out.push_back(detail::make_diagnostic171(
        DiagnosticKind171::CapacityExceeded, "sites",
        "sites", "capacity", state.sites.size(), 0,
        "sites=" + std::to_string(state.sites.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_sites;
  for (std::size_t i = 0; i < state.sites.size(); ++i) {
    const Site171& site = state.sites[i];
    if (!seen_sites.insert(site.id).second) {
      out.push_back(detail::make_diagnostic171(
          DiagnosticKind171::DuplicateSiteId, "site",
          site.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank171(site.name)) {
      out.push_back(detail::make_diagnostic171(
          DiagnosticKind171::EmptySiteName, "site",
          site.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain171& domain :
         detail::site_domains171(site)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic171(
          DiagnosticKind171::ParameterOutOfRange, "site",
          site.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::site_kind_conflict171(site, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic171(
          DiagnosticKind171::SiteKindConflict, "site",
          site.id, conflict_field, i, 0,
          std::string("site_kind=") +
              site_kind_name171(site.kind) + ":" +
              conflict));
    }
    if (water_residual171(site) != 0) {
      out.push_back(detail::make_diagnostic171(
          DiagnosticKind171::FeedImbalance, "site",
          site.id, "feed_supply_milli_m3_day", i, 0,
          "feed_supply_milli_m3_day=" +
              std::to_string(site.feed_supply_milli_m3_day) +
              ":stock_feed_use_milli_m3_day=" +
              std::to_string(site.stock_feed_use_milli_m3_day) +
              ":feed_losses_milli_m3_day=" +
              std::to_string(
                  site.feed_losses_milli_m3_day) +
              ":residual=" +
              std::to_string(water_residual171(site)) +
              ":expected=supply_equals_species_use_plus_losses"));
    }
    if (site.daily_water_demand_milli_m3 >
        site.daily_water_capacity_milli_m3) {
      out.push_back(detail::make_diagnostic171(
          DiagnosticKind171::CapacityExceeded, "site",
          site.id, "daily_water_capacity_milli_m3", i, 0,
          "daily_water_demand_milli_m3=" +
              std::to_string(
                  site.daily_water_demand_milli_m3) +
              ":daily_water_capacity_milli_m3=" +
              std::to_string(
                  site.daily_water_capacity_milli_m3)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node171& node : site.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < site.nodes.size(); ++s) {
      const Node171& node = site.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::DuplicateNodeId, "node",
            site.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain171& domain :
           detail::node_domains171(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::ParameterOutOfRange, "node",
            site.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree171(site, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::IsolatedNode, "node", site.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name171(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind171::FlowMeter &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::TopologyConflict, "node",
            site.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=flow_meter:degree=" +
                std::to_string(degree) +
                ":expected=flow_meter_degree_one"));
      } else if (node.kind == NodeKind171::Junction &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::TopologyConflict, "node",
            site.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=junction:degree=" +
                std::to_string(degree) +
                ":expected=junction_degree_at_least_two"));
      }
      // Net flow sign must agree with the node kind:
      // water_source >= 0, stock_unit <= 0, passive
      // exactly 0, storage_tank either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind171::WaterSource &&
          node.kind != NodeKind171::StockUnit &&
          node.kind != NodeKind171::StorageTank;
      if ((node.kind == NodeKind171::WaterSource &&
           node.net_flow_milli_m3_day < 0) ||
          (node.kind == NodeKind171::StockUnit &&
           node.net_flow_milli_m3_day > 0) ||
          (passive && node.net_flow_milli_m3_day != 0)) {
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::TopologyConflict, "node",
            site.id, node.id + ":net_flow_milli_m3_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name171(node.kind) +
                ":net_flow_milli_m3_day=" +
                std::to_string(node.net_flow_milli_m3_day) +
                ":expected=net_flow_sign_matches_kind"));
      }
      if (node.net_flow_milli_m3_day >
              node.flow_capacity_milli_m3_day ||
          node.net_flow_milli_m3_day <
              -node.flow_capacity_milli_m3_day) {
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::CapacityExceeded, "node",
            site.id, node.id + ":flow_capacity_milli_m3_day",
            i, s,
            "node=" + node.id + ":net_flow_milli_m3_day=" +
                std::to_string(node.net_flow_milli_m3_day) +
                ":flow_capacity_milli_m3_day=" +
                std::to_string(node.flow_capacity_milli_m3_day)));
      }
      if (node.kind != NodeKind171::StorageTank &&
          (node.stored_water_milli_m3 != 0 ||
           node.water_capacity_milli_m3 != 0)) {
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::TopologyConflict, "node",
            site.id, node.id + ":stored_water_milli_m3",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name171(node.kind) +
                ":stored_water_milli_m3=" +
                std::to_string(node.stored_water_milli_m3) +
                ":water_capacity_milli_m3=" +
                std::to_string(
                    node.water_capacity_milli_m3) +
                ":expected=storage_tank_node_only"));
      }
      if (node.kind == NodeKind171::StorageTank &&
          node.net_flow_milli_m3_day != 0 &&
          node.water_capacity_milli_m3 == 0) {
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::TopologyConflict, "node",
            site.id, node.id + ":water_capacity_milli_m3",
            i, s,
            "node=" + node.id +
                ":kind=storage_tank:net_flow_milli_m3_day=" +
                std::to_string(node.net_flow_milli_m3_day) +
                ":water_capacity_milli_m3=0"
                ":expected=water_capacity_for_net_flow"));
      }
      if (node.stored_water_milli_m3 >
          node.water_capacity_milli_m3) {
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::CapacityExceeded, "node",
            site.id, node.id + ":water_capacity_milli_m3",
            i, s,
            "node=" + node.id +
                ":stored_water_milli_m3=" +
                std::to_string(node.stored_water_milli_m3) +
                ":water_capacity_milli_m3=" +
                std::to_string(
                    node.water_capacity_milli_m3)));
      }
      // Species definition agreement, water-stress,
      // over-saturation and temperature window.
      const bool stock_unit =
          node.kind == NodeKind171::StockUnit;
      if ((stock_unit && node.species == Species171::Unstocked) ||
          (!stock_unit && node.species != Species171::Unstocked) ||
          (stock_unit &&
           (node.growth_stage_milli < 1000 ||
            node.water_need_milli_mm_day <= 0 ||
            node.light_need_milli_hours_day <= 0)) ||
          (!stock_unit &&
           (node.growth_stage_milli != 0 ||
            node.water_need_milli_mm_day != 0 ||
            node.light_need_milli_hours_day != 0))) {
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::TopologyConflict, "node",
            site.id, node.id + ":species", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name171(node.kind) +
                ":species=" + species_name171(node.species) +
                ":growth_stage_milli=" +
                std::to_string(node.growth_stage_milli) +
                ":water_need_milli_mm_day=" +
                std::to_string(
                    node.water_need_milli_mm_day) +
                ":light_need_milli_hours_day=" +
                std::to_string(
                    node.light_need_milli_hours_day) +
                ":expected=species_definition_matches_kind"));
      }
      if (stock_unit && node.species != Species171::Unstocked &&
          node.water_need_milli_mm_day > 0 &&
          node.hydration_milli_permille <
              node.water_need_milli_mm_day *
                  kWaterStressHydrationPerWaterNeed171) {
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::WaterStressRisk, "node", site.id,
            node.id + ":hydration_milli_permille", i, s,
            "node=" + node.id +
                ":species=" + species_name171(node.species) +
                ":hydration_milli_permille=" +
                std::to_string(
                    node.hydration_milli_permille) +
                ":water_need_milli_mm_day=" +
                std::to_string(
                    node.water_need_milli_mm_day) +
                ":expected=hydration_at_least_twenty_per_"
                "water_need"));
      }
      if (stock_unit && node.species != Species171::Unstocked &&
          node.species != Species171::Shrimp &&
          site.kind != SiteKind171::Fattening &&
          node.hydration_milli_permille >
              kOverSaturationRiskHydrationMilliPermille171) {
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::OverSaturationRisk, "node", site.id,
            node.id + ":hydration_milli_permille", i, s,
            "node=" + node.id +
                ":species=" + species_name171(node.species) +
                ":hydration_milli_permille=" +
                std::to_string(
                    node.hydration_milli_permille) +
                ":expected=hydration_at_most_900000"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (stock_unit && node.species != Species171::Unstocked &&
           (site.temperature_milli_c <
                node.temp_min_milli_c ||
            site.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::TemperatureConflict, "node",
            site.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":species=" + species_name171(node.species) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":site_temperature_milli_c=" +
                std::to_string(site.temperature_milli_c) +
                ":expected=ambient_inside_species_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < site.links.size(); ++s) {
      const Link171& link = site.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::DuplicateLink, "link",
            site.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature171(link))
               .second) {
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::DuplicateLink, "link",
            site.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain171& domain :
           detail::link_domains171(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::ParameterOutOfRange, "link",
            site.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict171(site, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::TopologyConflict, "link",
            site.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::seepage_conflict171(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::SeepageConflict, "link",
            site.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.flow_milli_m3_day >
          link.flow_capacity_milli_m3_day) {
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::CapacityExceeded, "link",
            site.id,
            link.id + ":flow_capacity_milli_m3_day", i, s,
            "link=" + link.id +
                ":flow_milli_m3_day=" +
                std::to_string(link.flow_milli_m3_day) +
                ":flow_capacity_milli_m3_day=" +
                std::to_string(
                    link.flow_capacity_milli_m3_day)));
      }
      const bool from_missing =
          node_ids.find(link.from_node) == node_ids.end();
      const bool to_missing =
          node_ids.find(link.to_node) == node_ids.end();
      if (from_missing || to_missing) {
        out.push_back(detail::make_diagnostic171(
            DiagnosticKind171::DanglingNode, "link",
            site.id,
            link.id + ":" +
                (from_missing ? "from_node" : "to_node"),
            i, s,
            "link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node +
                ":expected=node_id_in_site"));
      }
    }
    const std::size_t components = component_count171(site);
    if (components > 1) {
      out.push_back(detail::make_diagnostic171(
          DiagnosticKind171::DisconnectedComponent, "site",
          site.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (site.nodes.size() > state.max_nodes_per_site) {
      out.push_back(detail::make_diagnostic171(
          DiagnosticKind171::CapacityExceeded, "site",
          site.id, "nodes", i, site.nodes.size(),
          "nodes=" + std::to_string(site.nodes.size()) +
              ":max_nodes_per_site=" +
              std::to_string(state.max_nodes_per_site)));
    }
    if (site.links.size() >
        state.max_links_per_site) {
      out.push_back(detail::make_diagnostic171(
          DiagnosticKind171::CapacityExceeded, "site",
          site.id, "links", i, site.links.size(),
          "links=" +
              std::to_string(site.links.size()) +
              ":max_links_per_site=" +
              std::to_string(state.max_links_per_site)));
    }
    const std::int64_t total = total_length171(site);
    if (total > state.max_total_length_per_site) {
      out.push_back(detail::make_diagnostic171(
          DiagnosticKind171::CapacityExceeded, "site",
          site.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_site=" +
              std::to_string(state.max_total_length_per_site)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count171(const State171& state) {
  return diagnostics171(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, site_kind conflict, flow imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason171(
    const State171& state, const std::string& site_id) {
  std::size_t rows = 0;
  for (const Site171& row : state.sites)
    if (row.id == site_id) ++rows;
  if (rows > 1) return "DuplicateSiteId";
  for (const Diagnostic171& diagnostic :
       diagnostics171(state)) {
    if (diagnostic.subject != site_id) continue;
    if (diagnostic.kind == DiagnosticKind171::EmptySiteName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind171::DuplicateSiteId)
      continue;
    return diagnostic_kind_name171(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct SiteEvaluation171 {
  std::string site_id;
  bool known = false;
  bool withheld = true;
  SiteKind171 kind = SiteKind171::MarineCage;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t junction_count = 0;
  std::size_t water_source_count = 0;
  std::size_t stock_unit_count = 0;
  std::size_t storage_tank_count = 0;
  std::int64_t total_net_flow_milli_m3_day = 0;
  std::int64_t total_stored_water_milli_m3 = 0;
  std::int64_t total_water_capacity_milli_m3 = 0;
  std::int64_t storage_tank_fill_permille = 0;
  std::int64_t mean_growth_stage_milli = 0;
  std::int64_t total_water_need_milli_mm_day = 0;
  std::int64_t mean_light_need_milli_hours_day = 0;
  std::size_t distinct_node_kind_count = 0;
  std::size_t distinct_link_kind_count = 0;
  std::size_t distinct_surface_count = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_link_flow_milli_m3_day = 0;
  std::int64_t total_link_flow_capacity_milli_m3_day = 0;
  std::int64_t mean_pressure_rating_milli_kpa = 0;
  std::int64_t mean_gate_count_milli = 0;
  std::int64_t water_residual_milli_m3_day = 0;
  std::int64_t demand_ratio_permille = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t health_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline SiteEvaluation171 evaluate_site171(
    const State171& state, const std::string& site_id) {
  SiteEvaluation171 evaluation;
  evaluation.site_id = site_id;
  const Site171* site = state.find_site(site_id);
  if (site == nullptr) {
    evaluation.status = detail::err171(
        "EvaluationWithheld",
        "site=" + site_id + ":reason=UnknownSite");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = site->kind;
  evaluation.node_count = distinct_nodes171(*site).size();
  evaluation.link_count =
      distinct_links171(*site).size();
  evaluation.component_count = component_count171(*site);
  evaluation.junction_count =
      node_kind_count171(*site, NodeKind171::Junction);
  evaluation.water_source_count =
      node_kind_count171(*site, NodeKind171::WaterSource);
  evaluation.stock_unit_count =
      node_kind_count171(*site, NodeKind171::StockUnit);
  evaluation.storage_tank_count =
      node_kind_count171(*site, NodeKind171::StorageTank);
  for (const Node171* node : distinct_nodes171(*site)) {
    evaluation.total_net_flow_milli_m3_day +=
        node->net_flow_milli_m3_day;
    evaluation.total_stored_water_milli_m3 +=
        node->stored_water_milli_m3;
    evaluation.total_water_capacity_milli_m3 +=
        node->water_capacity_milli_m3;
  }
  if (evaluation.total_water_capacity_milli_m3 > 0)
    evaluation.storage_tank_fill_permille =
        evaluation.total_stored_water_milli_m3 * 1000 /
        evaluation.total_water_capacity_milli_m3;
  evaluation.mean_growth_stage_milli =
      mean_growth_stage171(*site);
  evaluation.total_water_need_milli_mm_day =
      total_water_need171(*site);
  evaluation.mean_light_need_milli_hours_day =
      mean_light_need171(*site);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count171(*site);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count171(*site);
  evaluation.distinct_surface_count =
      distinct_surface_count171(*site);
  evaluation.total_length_milli_km = total_length171(*site);
  evaluation.total_link_flow_milli_m3_day =
      total_link_flow171(*site);
  evaluation.total_link_flow_capacity_milli_m3_day =
      total_link_capacity171(*site);
  evaluation.mean_pressure_rating_milli_kpa =
      mean_pressure_rating171(*site);
  evaluation.mean_gate_count_milli =
      mean_gate_count171(*site);
  evaluation.water_residual_milli_m3_day =
      water_residual171(*site);
  evaluation.demand_ratio_permille =
      demand_ratio_permille171(*site);
  evaluation.connectivity_permille =
      connectivity_permille171(*site);
  evaluation.health_permille = health_permille171(*site);
  const std::string reason =
      detail::withheld_reason171(state, site_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err171(
        "EvaluationWithheld",
        "site=" + site_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct SiteRow171 {
  std::string site_id;
  std::string name;
  std::string kind;
  std::int64_t site_area_milli_ha = 0;
  std::int64_t annual_rainfall_milli_cm = 0;
  std::int64_t daily_water_demand_milli_m3 = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t stock_unit_count = 0;
  std::int64_t mean_growth_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<SiteRow171> site_rows171(
    const State171& state) {
  const std::vector<Diagnostic171> diagnostics =
      diagnostics171(state);
  std::vector<SiteRow171> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.sites.size(); ++i) {
    const Site171& site = state.sites[i];
    SiteRow171 row;
    row.site_id = site.id;
    row.name = site.name;
    row.kind = site_kind_name171(site.kind);
    row.site_area_milli_ha = site.site_area_milli_ha;
    row.annual_rainfall_milli_cm = site.annual_rainfall_milli_cm;
    row.daily_water_demand_milli_m3 =
        site.daily_water_demand_milli_m3;
    row.node_count = distinct_nodes171(site).size();
    row.link_count = distinct_links171(site).size();
    row.stock_unit_count =
        node_kind_count171(site, NodeKind171::StockUnit);
    row.mean_growth_stage_milli =
        mean_growth_stage171(site);
    row.connectivity_permille =
        connectivity_permille171(site);
    row.demand_ratio_permille =
        demand_ratio_permille171(site);
    row.status = "ok";
    for (const Diagnostic171& diagnostic : diagnostics) {
      if (diagnostic.subject == site.id &&
          diagnostic.index == i &&
          diagnostic.entity != "sites") {
        row.status = diagnostic_kind_name171(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(site.id).second && row.status == "ok")
      row.status = "DuplicateSiteId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow171 {
  std::string site_id;
  std::string link_id;
  std::string kind;
  std::string surface;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 0;
  std::int64_t pressure_rating_milli_kpa = 0;
  std::int64_t flow_milli_m3_day = 0;
  std::string status;
};

inline std::vector<LinkRow171> link_rows171(
    const State171& state) {
  const std::vector<Diagnostic171> diagnostics =
      diagnostics171(state);
  std::vector<LinkRow171> rows;
  std::set<std::string> seen_sites;
  for (std::size_t i = 0; i < state.sites.size(); ++i) {
    const Site171& site = state.sites[i];
    const bool duplicate_site =
        !seen_sites.insert(site.id).second;
    for (std::size_t s = 0; s < site.links.size(); ++s) {
      const Link171& link = site.links[s];
      LinkRow171 row;
      row.site_id = site.id;
      row.link_id = link.id;
      row.kind = link_kind_name171(link.kind);
      row.surface = surface_name171(link.surface);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.pressure_rating_milli_kpa = link.pressure_rating_milli_kpa;
      row.flow_milli_m3_day = link.flow_milli_m3_day;
      row.status = duplicate_site ? "DuplicateSiteId"
                                     : "ok";
      if (!duplicate_site) {
        for (const Diagnostic171& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == site.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name171(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow171 {
  std::string site_id;
  std::string node_id;
  std::string kind;
  std::string species;
  std::int64_t growth_stage_milli = 0;
  std::int64_t hydration_milli_permille = 0;
  std::int64_t water_need_milli_mm_day = 0;
  std::int64_t light_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow171> node_rows171(
    const State171& state) {
  const std::vector<Diagnostic171> diagnostics =
      diagnostics171(state);
  std::vector<NodeRow171> rows;
  std::set<std::string> seen_sites;
  for (std::size_t i = 0; i < state.sites.size(); ++i) {
    const Site171& site = state.sites[i];
    const bool duplicate_site =
        !seen_sites.insert(site.id).second;
    for (std::size_t s = 0; s < site.nodes.size(); ++s) {
      const Node171& node = site.nodes[s];
      NodeRow171 row;
      row.site_id = site.id;
      row.node_id = node.id;
      row.kind = node_kind_name171(node.kind);
      row.species = species_name171(node.species);
      row.growth_stage_milli = node.growth_stage_milli;
      row.hydration_milli_permille =
          node.hydration_milli_permille;
      row.water_need_milli_mm_day =
          node.water_need_milli_mm_day;
      row.light_need_milli_hours_day =
          node.light_need_milli_hours_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_site ? "DuplicateSiteId"
                                     : "ok";
      if (!duplicate_site) {
        for (const Diagnostic171& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == site.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name171(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary171 {
  std::size_t site_count = 0;
  std::size_t distinct_site_count = 0;
  std::size_t node_count = 0;     // distinct sites/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct sites (a
  // withheld site still contributes its authored
  // numbers here, as in road167; the per-site
  // evaluation is what withholds).
  std::int64_t total_daily_water_demand_milli_m3 = 0;
  std::int64_t mean_daily_water_demand_milli_m3 = 0;
  std::int64_t total_site_area_milli_ha = 0;
  std::int64_t mean_site_area_milli_ha = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_stock_feed_use_milli_m3_day = 0;
  std::int64_t total_feed_supply_milli_m3_day = 0;
  std::int64_t total_feed_losses_milli_m3_day = 0;
  std::int64_t total_stored_water_milli_m3 = 0;
  std::int64_t total_water_capacity_milli_m3 = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t stock_unit_count = 0;
  std::int64_t mean_growth_stage_milli = 0;
  std::int64_t total_water_need_milli_mm_day = 0;
  std::size_t withheld_site_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t site_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary171 summary171(const State171& state) {
  Summary171 summary;
  summary.site_count = state.sites.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t growth_stage_sum = 0;
  std::set<std::string> seen;
  for (const Site171& site : state.sites) {
    if (!seen.insert(site.id).second) continue;
    ++summary.distinct_site_count;
    summary.node_count += distinct_nodes171(site).size();
    summary.link_count +=
        distinct_links171(site).size();
    summary.total_daily_water_demand_milli_m3 +=
        site.daily_water_demand_milli_m3;
    summary.total_site_area_milli_ha +=
        site.site_area_milli_ha;
    summary.total_length_milli_km += total_length171(site);
    summary.total_stock_feed_use_milli_m3_day +=
        site.stock_feed_use_milli_m3_day;
    summary.total_feed_supply_milli_m3_day +=
        site.feed_supply_milli_m3_day;
    summary.total_feed_losses_milli_m3_day +=
        site.feed_losses_milli_m3_day;
    for (const Node171* node : distinct_nodes171(site)) {
      summary.total_stored_water_milli_m3 +=
          node->stored_water_milli_m3;
      summary.total_water_capacity_milli_m3 +=
          node->water_capacity_milli_m3;
    }
    temperature_sum += site.temperature_milli_c;
    connectivity_sum += connectivity_permille171(site);
    summary.stock_unit_count +=
        node_kind_count171(site, NodeKind171::StockUnit);
    summary.total_water_need_milli_mm_day +=
        total_water_need171(site);
    for (const Node171* node : distinct_nodes171(site))
      if (node->kind == NodeKind171::StockUnit)
        growth_stage_sum += node->growth_stage_milli;
    if (evaluate_site171(state, site.id).withheld)
      ++summary.withheld_site_count;
  }
  if (summary.distinct_site_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_site_count);
    summary.mean_daily_water_demand_milli_m3 =
        summary.total_daily_water_demand_milli_m3 / distinct;
    summary.mean_site_area_milli_ha =
        summary.total_site_area_milli_ha / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.stock_unit_count > 0)
    summary.mean_growth_stage_milli =
        growth_stage_sum /
        static_cast<std::int64_t>(summary.stock_unit_count);
  const std::vector<Diagnostic171> diagnostics =
      diagnostics171(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic171& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind171::CapacityExceeded)
      ++summary.capacity_count;
    else if (diagnostic.entity == "link")
      ++summary.link_diag_count;
    else if (diagnostic.entity == "node")
      ++summary.node_diag_count;
    else
      ++summary.site_diag_count;
  }
  summary.status = diagnostics.empty() ? "ok" : "diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Eleven site rows / ten distinct, 60 distinct
// nodes, 50 distinct links, exactly six
// diagnostics: broken_link authors a zero length
// on its main_waterway link (ParameterOutOfRange);
// recycledless_hatchery authors a recycled
// share under the hatchery window
// (SiteKindConflict); imbalanced_marine_cage
// authors feed supply above stock feed use
// plus feed losses (FeedImbalance);
// dangling_marine_cage authors a spur_link link
// into a node that does not
// exist (DanglingNode); disconnected_marine_cage
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_freshwater row stands last
// (DuplicateSiteId). north_freshwater,
// coastal_marine_cage, station_hatchery,
// village_rice_fish and indoor_recirculating_hall are clean.
// Known total daily water demand 380000000
// milli m3, mean daily water demand 38000000,
// total site area 41450000 milli ha,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct sites; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the recycled share
// into the hatchery window, rebalances
// stock feed use to feed supply minus water
// losses, repoints the dangling spur_link at
// the water_source node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten sites, 60 nodes, 51 links,
// total length 219001 milli km, total species
// water use 390000000 milli m3 per day,
// mean connectivity 856 permille.
inline State171 make_demo_state171() {
  State171 state;
  state.capacity = 64;
  state.max_nodes_per_site = 128;
  state.max_links_per_site = 256;
  state.max_total_length_per_site = 100000000;

  // Standard six-node / five-link site:
  // water_source, feed_hub, gate,
  // stock_unit (grass_carp, growing stage),
  // storage_tank and flow_meter nodes; main_waterway,
  // gate_link, lateral_link (main_waterway outside
  // lateral_link site kinds), connector and
  // spur_link links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, SiteKind171 kind,
                           std::int64_t pressure,
                           std::int64_t area,
                           std::int64_t rainfall,
                           std::int64_t demand,
                           std::int64_t capacity,
                           std::int64_t supply,
                           std::int64_t species_use,
                           std::int64_t feed_losses,
                           std::int64_t recycled,
                           std::int64_t temperature) {
    Site171 site = make_site171(
        id, id, kind, pressure, area, rainfall, demand,
        capacity, supply, species_use, feed_losses, recycled,
        temperature);
    const bool lateral_link_ok =
        kind == SiteKind171::MarineCage ||
        kind == SiteKind171::Hatchery ||
        kind == SiteKind171::RiceFish ||
        kind == SiteKind171::ConfinedLivestock;
    const bool indoor_recirculating = kind == SiteKind171::IndoorRecirculating;
    const std::int64_t share = indoor_recirculating ? 10000 : 20000;
    const std::int64_t seepage = 1000000 * share / 1000000;
    const Surface171 main_surface =
        indoor_recirculating ? Surface171::DrinkerLine
             : (kind == SiteKind171::FreshwaterAquaculture
                    ? Surface171::Earthen
                    : Surface171::Concrete);
    const Surface171 connector_surface =
        indoor_recirculating ? Surface171::DrinkerLine : Surface171::Earthen;
    site.nodes.push_back(make_node171(
        "source_node", "Water source", NodeKind171::WaterSource,
        -12000000, 0, pressure, 5000000, 4000000));
    site.nodes.push_back(make_node171(
        "hub_node", "Feed hub", NodeKind171::FeedHub,
        -4000000, 0, pressure, 6000000, 0));
    site.nodes.push_back(make_node171(
        "gate_node", "Gate",
        NodeKind171::Gate, 0, 0, pressure, 4000000, 0));
    site.nodes.push_back(make_node171(
        "stock_unit", "Stock unit", NodeKind171::StockUnit, 6000000, 0,
        350000, 3000000, -2500000));
    site.nodes.push_back(make_node171(
        "storage_tank_node", "Storage tank", NodeKind171::StorageTank,
        -4000000, 6000000, pressure, 1000000, -500000, 2000000,
        4000000));
    site.nodes.push_back(make_node171(
        "meter_node", "Flow meter", NodeKind171::FlowMeter, 10000000,
        0, pressure, 1000000, 0));
    site.links.push_back(make_link171(
        "source_main", "Source main waterway", LinkKind171::MainWaterway,
        main_surface, "source_node", "hub_node", 12000, 2000,
        70000, pressure, share, 1000000, 2000000, seepage));
    site.links.push_back(make_link171(
        "gate_link", "Gate link",
        LinkKind171::GateLink,
        indoor_recirculating ? Surface171::DrinkerLine : Surface171::Geomembrane,
        "hub_node", "gate_node", 2000, 2000, 70000, pressure,
        share, 1000000, 2000000, seepage));
    site.links.push_back(make_link171(
        "species_feed", "Species feed",
        lateral_link_ok ? LinkKind171::LateralLink : LinkKind171::MainWaterway,
        main_surface, "gate_node", "stock_unit", 5000, 2000,
        70000, pressure, share, 1000000, 2000000, seepage));
    site.links.push_back(make_link171(
        "storage_tank_tie", "Storage tank connector", LinkKind171::Connector,
        connector_surface, "hub_node", "storage_tank_node", 3000, 2000,
        70000, pressure, share, 1000000, 2000000, seepage));
    site.links.push_back(make_link171(
        "meter_spur", "Meter spur", LinkKind171::SpurLink,
        indoor_recirculating ? Surface171::DrinkerLine
             : (kind == SiteKind171::FreshwaterAquaculture
                    ? Surface171::SteelPipe
                    : Surface171::Concrete),
        "stock_unit", "meter_node", 1000, 2000, 70000, pressure,
        share, 1000000, 2000000, seepage));
    return site;
  };

  Site171 north = standard(
      "north_freshwater", SiteKind171::FreshwaterAquaculture, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Site171 city = standard(
      "coastal_marine_cage", SiteKind171::MarineCage, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Site171 campus = standard(
      "station_hatchery", SiteKind171::Hatchery, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Site171 village = standard(
      "village_rice_fish", SiteKind171::RiceFish, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Site171 indoor_hall = standard(
      "indoor_recirculating_hall", SiteKind171::IndoorRecirculating, 500000, 400000, 0,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Site171 broken = standard(
      "broken_link", SiteKind171::MarineCage, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Site171 recycledless = standard(
      "recycledless_hatchery", SiteKind171::Hatchery, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Site171 imbalanced = standard(
      "imbalanced_marine_cage", SiteKind171::MarineCage,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Site171 dangling = standard(
      "dangling_marine_cage", SiteKind171::MarineCage,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link171(
      "ghost_spur", "Ghost spur", LinkKind171::SpurLink,
      Surface171::Concrete, "hub_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Site171 split = standard(
      "disconnected_marine_cage", SiteKind171::MarineCage,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: source/hub/gate and
  // species/storage_tank/meter (the
  // dangling site carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "stock_unit";
  split.links[2].to_node = "storage_tank_node";
  split.links[3].from_node = "storage_tank_node";
  split.links[3].to_node = "meter_node";

  state.sites.push_back(north);
  state.sites.push_back(city);
  state.sites.push_back(campus);
  state.sites.push_back(village);
  state.sites.push_back(indoor_hall);
  state.sites.push_back(broken);
  state.sites.push_back(recycledless);
  state.sites.push_back(imbalanced);
  state.sites.push_back(dangling);
  state.sites.push_back(split);
  state.sites.push_back(north);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte171(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text171(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte171(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text171(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte171(static_cast<unsigned char>(c)))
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
    if (safe_byte171(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines171(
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
inline std::vector<std::string> split_fields171(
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
inline bool field_value171(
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
inline bool parse_u64_171(const std::string& text,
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
inline bool parse_i64_171(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_171(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag171(const std::string& text, bool* out) {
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
inline std::string malformed171(const std::string& where) {
  return err171("Malformed", where);
}
inline bool site_kind_from171(const std::string& name,
                             SiteKind171* out) {
  const SiteKind171 all[] = {
      SiteKind171::FreshwaterAquaculture,   SiteKind171::MarineCage,
      SiteKind171::Hatchery, SiteKind171::RiceFish,
      SiteKind171::GrazingPasture,     SiteKind171::IndoorRecirculating,
      SiteKind171::ConfinedLivestock,    SiteKind171::Fattening};
  for (SiteKind171 value : all)
    if (name == site_kind_name171(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from171(const std::string& name,
                              NodeKind171* out) {
  const NodeKind171 all[] = {
      NodeKind171::Junction,    NodeKind171::FlowMeter,
      NodeKind171::Gate,      NodeKind171::Pump,
      NodeKind171::FeedHub, NodeKind171::WaterSource,
      NodeKind171::StockUnit,      NodeKind171::StorageTank};
  for (NodeKind171 value : all)
    if (name == node_kind_name171(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from171(const std::string& name,
                                 LinkKind171* out) {
  const LinkKind171 all[] = {
      LinkKind171::MainWaterway, LinkKind171::LateralLink,
      LinkKind171::Connector, LinkKind171::GateLink,
      LinkKind171::BuriedPipe,   LinkKind171::SpurLink};
  for (LinkKind171 value : all)
    if (name == link_kind_name171(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool surface_from171(const std::string& name,
                            Surface171* out) {
  const Surface171 all[] = {
      Surface171::Concrete, Surface171::Geomembrane,
      Surface171::Earthen,  Surface171::SteelPipe,
      Surface171::DrinkerLine,    Surface171::PvcPipe};
  for (Surface171 value : all)
    if (name == surface_name171(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool species_from171(const std::string& name,
                         Species171* out) {
  const Species171 all[] = {
      Species171::Unstocked,   Species171::GrassCarp,
      Species171::Shrimp,     Species171::Crab,
      Species171::Cattle,  Species171::Sheep,
      Species171::Pig, Species171::Poultry};
  for (Species171 value : all)
    if (name == species_name171(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link171(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed171(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_171(link.substr(prefix.size()), &parsed)) {
    *error = malformed171(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed171(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize171(const State171& state) {
  std::string out = "weftforge-fisheries171 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_nodes_per_site=" +
         std::to_string(state.max_nodes_per_site);
  out += " max_links_per_site=" +
         std::to_string(state.max_links_per_site);
  out += " max_total_length_per_site=" +
         std::to_string(state.max_total_length_per_site);
  out += "\n";
  out += "sites count=" +
         std::to_string(state.sites.size()) + "\n";
  for (const Site171& site : state.sites) {
    out += "site id=" + site.id;
    out += " name=" + detail::encode_text171(site.name);
    out += " site_kind=";
    out += site_kind_name171(site.kind);
    out += " waterway_pressure_milli_kpa=" +
           std::to_string(site.waterway_pressure_milli_kpa);
    out += " site_area_milli_ha=" +
           std::to_string(site.site_area_milli_ha);
    out += " annual_rainfall_milli_cm=" +
           std::to_string(site.annual_rainfall_milli_cm);
    out += " daily_water_demand_milli_m3=" +
           std::to_string(site.daily_water_demand_milli_m3);
    out += " daily_water_capacity_milli_m3=" +
           std::to_string(
               site.daily_water_capacity_milli_m3);
    out += " feed_supply_milli_m3_day=" +
           std::to_string(site.feed_supply_milli_m3_day);
    out += " stock_feed_use_milli_m3_day=" +
           std::to_string(site.stock_feed_use_milli_m3_day);
    out += " feed_losses_milli_m3_day=" +
           std::to_string(site.feed_losses_milli_m3_day);
    out += " recycled_share_milli_permille=" +
           std::to_string(site.recycled_share_milli_permille);
    out += " temperature_milli_c=" +
           std::to_string(site.temperature_milli_c);
    out += " nodes=" + std::to_string(site.nodes.size());
    out += " links=" +
           std::to_string(site.links.size());
    out += "\n";
    for (const Node171& node : site.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text171(node.name);
      out += " kind=";
      out += node_kind_name171(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " hydration_milli_permille=" +
             std::to_string(node.hydration_milli_permille);
      out += " flow_capacity_milli_m3_day=" +
             std::to_string(node.flow_capacity_milli_m3_day);
      out += " net_flow_milli_m3_day=" +
             std::to_string(node.net_flow_milli_m3_day);
      out += " stored_water_milli_m3=" +
             std::to_string(node.stored_water_milli_m3);
      out += " water_capacity_milli_m3=" +
             std::to_string(node.water_capacity_milli_m3);
      out += " species=";
      out += species_name171(node.species);
      out += " growth_stage_milli=" +
             std::to_string(node.growth_stage_milli);
      out += " water_need_milli_mm_day=" +
             std::to_string(node.water_need_milli_mm_day);
      out += " light_need_milli_hours_day=" +
             std::to_string(
                 node.light_need_milli_hours_day);
      out += " temp_min_milli_c=" +
             std::to_string(node.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(node.temp_max_milli_c);
      out += "\n";
    }
    for (const Link171& link : site.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text171(link.name);
      out += " kind=";
      out += link_kind_name171(link.kind);
      out += " surface=";
      out += surface_name171(link.surface);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " gate_count_milli=" +
             std::to_string(link.gate_count_milli);
      out += " link_section_milli_m2=" +
             std::to_string(link.link_section_milli_m2);
      out += " pressure_rating_milli_kpa=" +
             std::to_string(link.pressure_rating_milli_kpa);
      out += " seepage_share_milli_permille=" +
             std::to_string(link.seepage_share_milli_permille);
      out += " flow_milli_m3_day=" +
             std::to_string(link.flow_milli_m3_day);
      out += " flow_capacity_milli_m3_day=" +
             std::to_string(link.flow_capacity_milli_m3_day);
      out += " seepage_milli_m3_day=" +
             std::to_string(link.seepage_milli_m3_day);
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
inline std::string deserialize171(const std::string& text,
                                  State171* target) {
  if (target == nullptr)
    return detail::err171("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines171(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-fisheries171 1")
    return detail::malformed171("header");
  State171 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields171(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value171(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value171(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value171(fields, 3,
                                "max_nodes_per_site",
                                &max_nodes) ||
        !detail::field_value171(fields, 4,
                                "max_links_per_site",
                                &max_links) ||
        !detail::field_value171(
            fields, 5, "max_total_length_per_site",
            &max_length))
      return detail::malformed171("settings");
    bool authored_only = false;
    if (!detail::parse_flag171(authored, &authored_only))
      return detail::malformed171("settings_authored_only");
    if (!authored_only)
      return detail::err171("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_171(capacity, &parsed) ||
        parsed > kMaxSites171)
      return detail::malformed171("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_171(max_nodes, &parsed) ||
        parsed > kMaxNodesPerSite171)
      return detail::malformed171("settings_max_nodes");
    candidate.max_nodes_per_site =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_171(max_links, &parsed) ||
        parsed > kMaxLinksPerSite171)
      return detail::malformed171("settings_max_links");
    candidate.max_links_per_site =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_171(
            max_length, &candidate.max_total_length_per_site))
      return detail::malformed171("settings_max_length");
  }
  std::size_t site_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link171(next(), "sites",
                                     kMaxSites171,
                                     &site_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < site_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields171(next());
    if (fields.size() != 16 || fields[0] != "site")
      return detail::malformed171("site_shape");
    Site171 site;
    std::string value;
    if (!detail::field_value171(fields, 1, "id", &site.id))
      return detail::malformed171("site_id_field");
    if (!detail::field_value171(fields, 2, "name", &value) ||
        !detail::decode_text171(value, &site.name))
      return detail::malformed171("site_name_escape");
    if (!detail::field_value171(fields, 3, "site_kind",
                                &value) ||
        !detail::site_kind_from171(value, &site.kind))
      return detail::malformed171("site_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value171(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_171(value, out);
    };
    if (!number(4, "waterway_pressure_milli_kpa",
                &site.waterway_pressure_milli_kpa))
      return detail::malformed171("site_waterway_pressure");
    if (!number(5, "site_area_milli_ha",
                &site.site_area_milli_ha))
      return detail::malformed171("site_site_area");
    if (!number(6, "annual_rainfall_milli_cm",
                &site.annual_rainfall_milli_cm))
      return detail::malformed171("site_annual_rainfall");
    if (!number(7, "daily_water_demand_milli_m3",
                &site.daily_water_demand_milli_m3))
      return detail::malformed171("site_daily_water_demand");
    if (!number(8, "daily_water_capacity_milli_m3",
                &site.daily_water_capacity_milli_m3))
      return detail::malformed171("site_daily_water_capacity");
    if (!number(9, "feed_supply_milli_m3_day",
                &site.feed_supply_milli_m3_day))
      return detail::malformed171("site_feed_supply");
    if (!number(10, "stock_feed_use_milli_m3_day",
                &site.stock_feed_use_milli_m3_day))
      return detail::malformed171("site_stock_feed_use");
    if (!number(11, "feed_losses_milli_m3_day",
                &site.feed_losses_milli_m3_day))
      return detail::malformed171("site_feed_losses");
    if (!number(12, "recycled_share_milli_permille",
                &site.recycled_share_milli_permille))
      return detail::malformed171("site_recycled_share");
    if (!number(13, "temperature_milli_c",
                &site.temperature_milli_c))
      return detail::malformed171("site_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value171(fields, 14, "nodes", &value) ||
        !detail::parse_u64_171(value, &node_count) ||
        node_count > kMaxNodesPerSite171)
      return detail::malformed171("site_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value171(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_171(value, &link_count) ||
        link_count > kMaxLinksPerSite171)
      return detail::malformed171("site_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields171(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed171("node_shape");
      Node171 node;
      if (!detail::field_value171(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed171("node_id_field");
      if (!detail::field_value171(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text171(value, &node.name))
        return detail::malformed171("node_name_escape");
      if (!detail::field_value171(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from171(value, &node.kind))
        return detail::malformed171("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value171(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_171(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed171("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed171("node_y");
      if (!node_number(6, "hydration_milli_permille",
                       &node.hydration_milli_permille))
        return detail::malformed171("node_hydration");
      if (!node_number(7, "flow_capacity_milli_m3_day",
                       &node.flow_capacity_milli_m3_day))
        return detail::malformed171("node_flow_capacity");
      if (!node_number(8, "net_flow_milli_m3_day",
                       &node.net_flow_milli_m3_day))
        return detail::malformed171("node_net_flow");
      if (!node_number(9, "stored_water_milli_m3",
                       &node.stored_water_milli_m3))
        return detail::malformed171("node_stored_water");
      if (!node_number(10, "water_capacity_milli_m3",
                       &node.water_capacity_milli_m3))
        return detail::malformed171("node_water_capacity");
      if (!detail::field_value171(node_fields, 11, "species",
                                  &value) ||
          !detail::species_from171(value, &node.species))
        return detail::malformed171("node_species");
      if (!node_number(12, "growth_stage_milli",
                       &node.growth_stage_milli))
        return detail::malformed171("node_growth_stage");
      if (!node_number(13, "water_need_milli_mm_day",
                       &node.water_need_milli_mm_day))
        return detail::malformed171("node_water_need");
      if (!node_number(14, "light_need_milli_hours_day",
                       &node.light_need_milli_hours_day))
        return detail::malformed171("node_light_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed171("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed171("node_temp_max");
      site.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields171(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed171("link_shape");
      Link171 link;
      if (!detail::field_value171(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed171("link_id_field");
      if (!detail::field_value171(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text171(value, &link.name))
        return detail::malformed171("link_name_escape");
      if (!detail::field_value171(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from171(value, &link.kind))
        return detail::malformed171("link_kind");
      if (!detail::field_value171(link_fields, 4, "surface",
                                  &value) ||
          !detail::surface_from171(value, &link.surface))
        return detail::malformed171("link_surface");
      if (!detail::field_value171(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed171("link_from_node_field");
      if (!detail::field_value171(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed171("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value171(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_171(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed171("link_length");
      if (!link_number(8, "gate_count_milli",
                          &link.gate_count_milli))
        return detail::malformed171("link_gate_count");
      if (!link_number(9, "link_section_milli_m2",
                          &link.link_section_milli_m2))
        return detail::malformed171("link_section");
      if (!link_number(10, "pressure_rating_milli_kpa",
                          &link.pressure_rating_milli_kpa))
        return detail::malformed171("link_pressure_rating");
      if (!link_number(11, "seepage_share_milli_permille",
                          &link.seepage_share_milli_permille))
        return detail::malformed171("link_seepage_share");
      if (!link_number(12, "flow_milli_m3_day",
                          &link.flow_milli_m3_day))
        return detail::malformed171("link_flow");
      if (!link_number(13, "flow_capacity_milli_m3_day",
                          &link.flow_capacity_milli_m3_day))
        return detail::malformed171("link_flow_capacity");
      if (!link_number(14, "seepage_milli_m3_day",
                          &link.seepage_milli_m3_day))
        return detail::malformed171("link_seepage");
      site.links.push_back(link);
    }
    candidate.sites.push_back(site);
  }
  if (next() != "end") return detail::malformed171("missing_end");
  if (at != links.size()) return detail::malformed171("trailing");
  const std::string error = validate_state171(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity171(
    const Diagnostic171& diagnostic) {
  return std::string(diagnostic_kind_name171(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit171(State171* state,
                             State171 candidate) {
  const std::string error = validate_state171(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic171& diagnostic : diagnostics171(*state))
    ++before[diagnostic_identity171(diagnostic)];
  for (const Diagnostic171& diagnostic :
       diagnostics171(candidate)) {
    const std::string identity =
        diagnostic_identity171(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err171("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Site171* mutable_site171(State171* state,
                                      const std::string& id) {
  for (Site171& site : state->sites)
    if (site.id == id) return &site;
  return nullptr;
}
inline Node171* mutable_node171(Site171* site,
                                const std::string& node_id) {
  for (Node171& node : site->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link171* mutable_link171(
    Site171* site, const std::string& link_id) {
  for (Link171& link : site->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string site_unknown171(const std::string& id) {
  return err171("SiteUnknown", "site=" + id);
}
inline std::string node_unknown171(const std::string& id,
                                   const std::string& node_id) {
  return err171("NodeUnknown",
                "site=" + id + ":node=" + node_id);
}
inline std::string link_unknown171(
    const std::string& id, const std::string& link_id) {
  return err171("LinkUnknown",
                "site=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_site171(State171* state,
                                  const Site171& site) {
  if (state == nullptr)
    return detail::err171("NullTarget", "add_site");
  State171 candidate = *state;
  candidate.sites.push_back(site);
  return detail::commit171(state, std::move(candidate));
}

inline std::string remove_site171(State171* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err171("NullTarget", "remove_site");
  if (state->find_site(id) == nullptr)
    return detail::site_unknown171(id);
  State171 candidate = *state;
  candidate.sites.erase(
      std::remove_if(candidate.sites.begin(),
                     candidate.sites.end(),
                     [&id](const Site171& site) {
                       return site.id == id;
                     }),
      candidate.sites.end());
  return detail::commit171(state, std::move(candidate));
}

inline std::string rename_site_id171(
    State171* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err171("NullTarget", "rename_site_id");
  if (state->find_site(id) == nullptr)
    return detail::site_unknown171(id);
  State171 candidate = *state;
  detail::mutable_site171(&candidate, id)->id = new_id;
  return detail::commit171(state, std::move(candidate));
}

inline std::string set_site_name171(State171* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err171("NullTarget", "set_site_name");
  if (state->find_site(id) == nullptr)
    return detail::site_unknown171(id);
  State171 candidate = *state;
  detail::mutable_site171(&candidate, id)->name = name;
  return detail::commit171(state, std::move(candidate));
}

// Site kind and every site parameter atomically,
// so no intermediate SiteKindConflict or
// FeedImbalance is created.
inline std::string set_site_params171(
    State171* state, const std::string& id, SiteKind171 kind,
    std::int64_t waterway_pressure_milli_kpa,
    std::int64_t site_area_milli_ha,
    std::int64_t annual_rainfall_milli_cm,
    std::int64_t daily_water_demand_milli_m3,
    std::int64_t daily_water_capacity_milli_m3,
    std::int64_t feed_supply_milli_m3_day,
    std::int64_t stock_feed_use_milli_m3_day,
    std::int64_t feed_losses_milli_m3_day,
    std::int64_t recycled_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err171("NullTarget", "set_site_params");
  if (state->find_site(id) == nullptr)
    return detail::site_unknown171(id);
  State171 candidate = *state;
  Site171* site = detail::mutable_site171(&candidate, id);
  site->kind = kind;
  site->waterway_pressure_milli_kpa = waterway_pressure_milli_kpa;
  site->site_area_milli_ha = site_area_milli_ha;
  site->annual_rainfall_milli_cm = annual_rainfall_milli_cm;
  site->daily_water_demand_milli_m3 =
      daily_water_demand_milli_m3;
  site->daily_water_capacity_milli_m3 =
      daily_water_capacity_milli_m3;
  site->feed_supply_milli_m3_day = feed_supply_milli_m3_day;
  site->stock_feed_use_milli_m3_day = stock_feed_use_milli_m3_day;
  site->feed_losses_milli_m3_day =
      feed_losses_milli_m3_day;
  site->recycled_share_milli_permille =
      recycled_share_milli_permille;
  site->temperature_milli_c = temperature_milli_c;
  return detail::commit171(state, std::move(candidate));
}

inline std::string add_node171(State171* state,
                               const std::string& site_id,
                               const Node171& node) {
  if (state == nullptr)
    return detail::err171("NullTarget", "add_node");
  if (state->find_site(site_id) == nullptr)
    return detail::site_unknown171(site_id);
  State171 candidate = *state;
  detail::mutable_site171(&candidate, site_id)
      ->nodes.push_back(node);
  return detail::commit171(state, std::move(candidate));
}

inline std::string remove_node171(State171* state,
                                  const std::string& site_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err171("NullTarget", "remove_node");
  const Site171* site = state->find_site(site_id);
  if (site == nullptr)
    return detail::site_unknown171(site_id);
  if (site->find_node(node_id) == nullptr)
    return detail::node_unknown171(site_id, node_id);
  State171 candidate = *state;
  Site171* target =
      detail::mutable_site171(&candidate, site_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node171& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit171(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same site, in the
// same candidate.
inline std::string rename_node_id171(
    State171* state, const std::string& site_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err171("NullTarget", "rename_node_id");
  const Site171* site = state->find_site(site_id);
  if (site == nullptr)
    return detail::site_unknown171(site_id);
  if (site->find_node(node_id) == nullptr)
    return detail::node_unknown171(site_id, node_id);
  State171 candidate = *state;
  Site171* target =
      detail::mutable_site171(&candidate, site_id);
  detail::mutable_node171(target, node_id)->id = new_id;
  for (Link171& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit171(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node171(State171* state,
                               const std::string& site_id,
                               const Node171& node) {
  if (state == nullptr)
    return detail::err171("NullTarget", "set_node");
  const Site171* site = state->find_site(site_id);
  if (site == nullptr)
    return detail::site_unknown171(site_id);
  if (site->find_node(node.id) == nullptr)
    return detail::node_unknown171(site_id, node.id);
  State171 candidate = *state;
  *detail::mutable_node171(
      detail::mutable_site171(&candidate, site_id),
      node.id) = node;
  return detail::commit171(state, std::move(candidate));
}

inline std::string add_link171(State171* state,
                                  const std::string& site_id,
                                  const Link171& link) {
  if (state == nullptr)
    return detail::err171("NullTarget", "add_link");
  if (state->find_site(site_id) == nullptr)
    return detail::site_unknown171(site_id);
  State171 candidate = *state;
  detail::mutable_site171(&candidate, site_id)
      ->links.push_back(link);
  return detail::commit171(state, std::move(candidate));
}

inline std::string remove_link171(
    State171* state, const std::string& site_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err171("NullTarget", "remove_link");
  const Site171* site = state->find_site(site_id);
  if (site == nullptr)
    return detail::site_unknown171(site_id);
  if (site->find_link(link_id) == nullptr)
    return detail::link_unknown171(site_id, link_id);
  State171 candidate = *state;
  Site171* target =
      detail::mutable_site171(&candidate, site_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link171& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit171(state, std::move(candidate));
}

inline std::string rename_link_id171(
    State171* state, const std::string& site_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err171("NullTarget", "rename_link_id");
  const Site171* site = state->find_site(site_id);
  if (site == nullptr)
    return detail::site_unknown171(site_id);
  if (site->find_link(link_id) == nullptr)
    return detail::link_unknown171(site_id, link_id);
  State171 candidate = *state;
  detail::mutable_link171(
      detail::mutable_site171(&candidate, site_id),
      link_id)
      ->id = new_id;
  return detail::commit171(state, std::move(candidate));
}

// Kind, surface, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or SeepageConflict is
// created.
inline std::string set_link171(State171* state,
                                  const std::string& site_id,
                                  const Link171& link) {
  if (state == nullptr)
    return detail::err171("NullTarget", "set_link");
  const Site171* site = state->find_site(site_id);
  if (site == nullptr)
    return detail::site_unknown171(site_id);
  if (site->find_link(link.id) == nullptr)
    return detail::link_unknown171(site_id, link.id);
  State171 candidate = *state;
  *detail::mutable_link171(
      detail::mutable_site171(&candidate, site_id),
      link.id) = link;
  return detail::commit171(state, std::move(candidate));
}

inline std::string swap_link171(State171* state,
                                   const std::string& site_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err171("NullTarget", "swap_link");
  const Site171* site = state->find_site(site_id);
  if (site == nullptr)
    return detail::site_unknown171(site_id);
  if (site->find_link(first_id) == nullptr)
    return detail::link_unknown171(site_id, first_id);
  if (site->find_link(second_id) == nullptr)
    return detail::link_unknown171(site_id, second_id);
  State171 candidate = *state;
  Site171* target =
      detail::mutable_site171(&candidate, site_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit171(state, std::move(candidate));
}

inline std::string set_capacity171(State171* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err171("NullTarget", "set_capacity");
  State171 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit171(state, std::move(candidate));
}

inline std::string set_limits171(
    State171* state, std::size_t max_nodes_per_site,
    std::size_t max_links_per_site,
    std::int64_t max_total_length_per_site) {
  if (state == nullptr)
    return detail::err171("NullTarget", "set_limits");
  State171 candidate = *state;
  candidate.max_nodes_per_site = max_nodes_per_site;
  candidate.max_links_per_site = max_links_per_site;
  candidate.max_total_length_per_site =
      max_total_length_per_site;
  return detail::commit171(state, std::move(candidate));
}

inline std::string load_demo171(State171* state) {
  if (state == nullptr)
    return detail::err171("NullTarget", "load_demo");
  State171 candidate = make_demo_state171();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear171(State171* state) {
  if (state == nullptr)
    return detail::err171("NullTarget", "clear");
  State171 candidate = *state;
  candidate.sites.clear();
  return detail::commit171(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a site_kind clamp unbalancing flow, a
// link clamp breaking loss time, a connector
// landing on a flow_meter) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* site_field171(
    Site171* site, const std::string& field) {
  if (field == "waterway_pressure_milli_kpa")
    return &site->waterway_pressure_milli_kpa;
  if (field == "site_area_milli_ha")
    return &site->site_area_milli_ha;
  if (field == "annual_rainfall_milli_cm")
    return &site->annual_rainfall_milli_cm;
  if (field == "daily_water_demand_milli_m3")
    return &site->daily_water_demand_milli_m3;
  if (field == "daily_water_capacity_milli_m3")
    return &site->daily_water_capacity_milli_m3;
  if (field == "feed_supply_milli_m3_day")
    return &site->feed_supply_milli_m3_day;
  if (field == "stock_feed_use_milli_m3_day")
    return &site->stock_feed_use_milli_m3_day;
  if (field == "feed_losses_milli_m3_day")
    return &site->feed_losses_milli_m3_day;
  if (field == "recycled_share_milli_permille")
    return &site->recycled_share_milli_permille;
  if (field == "temperature_milli_c")
    return &site->temperature_milli_c;
  return nullptr;
}
inline std::int64_t* node_field171(Node171* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "hydration_milli_permille")
    return &node->hydration_milli_permille;
  if (field == "flow_capacity_milli_m3_day")
    return &node->flow_capacity_milli_m3_day;
  if (field == "net_flow_milli_m3_day")
    return &node->net_flow_milli_m3_day;
  if (field == "stored_water_milli_m3")
    return &node->stored_water_milli_m3;
  if (field == "water_capacity_milli_m3")
    return &node->water_capacity_milli_m3;
  if (field == "growth_stage_milli")
    return &node->growth_stage_milli;
  if (field == "water_need_milli_mm_day")
    return &node->water_need_milli_mm_day;
  if (field == "light_need_milli_hours_day")
    return &node->light_need_milli_hours_day;
  if (field == "temp_min_milli_c")
    return &node->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &node->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* link_field171(
    Link171* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "gate_count_milli")
    return &link->gate_count_milli;
  if (field == "link_section_milli_m2") return &link->link_section_milli_m2;
  if (field == "pressure_rating_milli_kpa")
    return &link->pressure_rating_milli_kpa;
  if (field == "seepage_share_milli_permille")
    return &link->seepage_share_milli_permille;
  if (field == "flow_milli_m3_day")
    return &link->flow_milli_m3_day;
  if (field == "flow_capacity_milli_m3_day")
    return &link->flow_capacity_milli_m3_day;
  if (field == "seepage_milli_m3_day")
    return &link->seepage_milli_m3_day;
  return nullptr;
}
// Rebalance authored water exactly: species water
// use takes feed supply minus feed losses;
// feed losses above feed supply are trimmed to
// feed supply with zero stock feed use.
inline void rebalance_water171(Site171* site) {
  site->feed_supply_milli_m3_day = clamp171(
      site->feed_supply_milli_m3_day, 0,
      kMaxWaterMilliM3Day171);
  site->feed_losses_milli_m3_day = clamp171(
      site->feed_losses_milli_m3_day, 0,
      kMaxWaterMilliM3Day171);
  if (site->feed_losses_milli_m3_day >
      site->feed_supply_milli_m3_day)
    site->feed_losses_milli_m3_day =
        site->feed_supply_milli_m3_day;
  site->stock_feed_use_milli_m3_day =
      site->feed_supply_milli_m3_day -
      site->feed_losses_milli_m3_day;
}
// Clamp the site_kind-window fields into the
// window, rebalance energy, raise daily capacity
// to the authored daily demand and raise link
// pressure ratings to a raised waterway
// pressure,
// so a site heal creates no SiteKindConflict,
// FeedImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_site171(Site171* site) {
  const SiteKindRange171 range =
      site_kind_range171(site->kind);
  site->site_area_milli_ha = clamp171(
      site->site_area_milli_ha, range.area_lo,
      range.area_hi);
  site->annual_rainfall_milli_cm = clamp171(
      site->annual_rainfall_milli_cm, range.rainfall_lo,
      range.rainfall_hi);
  site->recycled_share_milli_permille = clamp171(
      site->recycled_share_milli_permille, range.recycled_lo,
      range.recycled_hi);
  site->waterway_pressure_milli_kpa = clamp171(
      site->waterway_pressure_milli_kpa, range.pressure_lo,
      range.pressure_hi);
  site->temperature_milli_c = clamp171(
      site->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_water171(site);
  if (site->daily_water_demand_milli_m3 >
      site->daily_water_capacity_milli_m3) {
    site->daily_water_capacity_milli_m3 =
        std::min<std::int64_t>(
            kMaxDailyWaterMilliM3171,
            site->daily_water_demand_milli_m3);
    if (site->daily_water_demand_milli_m3 >
        site->daily_water_capacity_milli_m3)
      site->daily_water_demand_milli_m3 =
          site->daily_water_capacity_milli_m3;
  }
  for (Link171& link : site->links)
    if (link.pressure_rating_milli_kpa >= 0 &&
        link.pressure_rating_milli_kpa <
            site->waterway_pressure_milli_kpa)
      link.pressure_rating_milli_kpa =
          site->waterway_pressure_milli_kpa;
  // Widen species temperature windows to the
  // settled ambient temperature so a site heal
  // creates no TemperatureConflict.
  for (Node171& node : site->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if (node.kind == NodeKind171::StockUnit &&
        node.species != Species171::Unstocked) {
      if (site->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = site->temperature_milli_c;
      if (site->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = site->temperature_milli_c;
    }
  }
}
// Settle a node net flow / storage_tank / species
// state: clamp domains, net flow sign matches
// the kind, net flow within flow capacity,
// storage_tank water only on a storage_tank node and
// never above water capacity, species definition
// matches the kind, hydration settled out
// of water-stress and over-saturation, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// WaterStressRisk, OverSaturationRisk or
// TemperatureConflict.
inline void settle_node171(Node171* node) {
  node->x_milli_m = clamp171(node->x_milli_m,
                            -kMaxCoordinateMilliM171,
                            kMaxCoordinateMilliM171);
  node->y_milli_m = clamp171(node->y_milli_m,
                            -kMaxCoordinateMilliM171,
                            kMaxCoordinateMilliM171);
  node->hydration_milli_permille = clamp171(
      node->hydration_milli_permille,
      kMinHydrationMilliPermille171,
      kMaxHydrationMilliPermille171);
  node->flow_capacity_milli_m3_day = clamp171(
      node->flow_capacity_milli_m3_day, 0,
      kMaxNodeFlowCapacityMilliM3Day171);
  node->net_flow_milli_m3_day = clamp171(
      node->net_flow_milli_m3_day, -kMaxNetFlowMilliM3Day171,
      kMaxNetFlowMilliM3Day171);
  node->stored_water_milli_m3 = clamp171(
      node->stored_water_milli_m3, 0,
      kMaxStoredWaterMilliM3171);
  node->water_capacity_milli_m3 = clamp171(
      node->water_capacity_milli_m3, 0,
      kMaxStoredWaterMilliM3171);
  if (node->kind == NodeKind171::WaterSource &&
      node->net_flow_milli_m3_day < 0)
    node->net_flow_milli_m3_day = 0;
  if (node->kind == NodeKind171::StockUnit &&
      node->net_flow_milli_m3_day > 0)
    node->net_flow_milli_m3_day = 0;
  if (node->kind != NodeKind171::WaterSource &&
      node->kind != NodeKind171::StockUnit &&
      node->kind != NodeKind171::StorageTank)
    node->net_flow_milli_m3_day = 0;
  node->net_flow_milli_m3_day = clamp171(
      node->net_flow_milli_m3_day, -node->flow_capacity_milli_m3_day,
      node->flow_capacity_milli_m3_day);
  if (node->kind != NodeKind171::StorageTank) {
    node->stored_water_milli_m3 = 0;
    node->water_capacity_milli_m3 = 0;
  } else {
    if (node->water_capacity_milli_m3 <
        node->stored_water_milli_m3)
      node->water_capacity_milli_m3 =
          node->stored_water_milli_m3;
    if (node->net_flow_milli_m3_day != 0 &&
        node->water_capacity_milli_m3 == 0)
      node->water_capacity_milli_m3 =
          node->net_flow_milli_m3_day > 0
              ? node->net_flow_milli_m3_day
              : -node->net_flow_milli_m3_day;
  }
  node->growth_stage_milli = clamp171(
      node->growth_stage_milli, 0, kMaxGrowthStageMilli171);
  node->water_need_milli_mm_day = clamp171(
      node->water_need_milli_mm_day, 0,
      kMaxWaterNeedMilliMmDay171);
  node->light_need_milli_hours_day = clamp171(
      node->light_need_milli_hours_day, 0,
      kMaxLightNeedMilliHoursDay171);
  node->temp_min_milli_c = clamp171(
      node->temp_min_milli_c, kMinTemperatureMilliC171,
      kMaxTemperatureMilliC171);
  node->temp_max_milli_c = clamp171(
      node->temp_max_milli_c, kMinTemperatureMilliC171,
      kMaxTemperatureMilliC171);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind171::StockUnit) {
    if (node->species == Species171::Unstocked)
      node->species = Species171::GrassCarp;
    if (node->growth_stage_milli < 1000)
      node->growth_stage_milli = 3000;
    if (node->water_need_milli_mm_day <= 0)
      node->water_need_milli_mm_day = 5000;
    if (node->light_need_milli_hours_day <= 0)
      node->light_need_milli_hours_day = 8000;
    const std::int64_t water_stress_floor =
        node->water_need_milli_mm_day *
        kWaterStressHydrationPerWaterNeed171;
    if (node->hydration_milli_permille < water_stress_floor)
      node->hydration_milli_permille = water_stress_floor;
    if (node->species != Species171::Shrimp &&
        node->hydration_milli_permille >
            kOverSaturationRiskHydrationMilliPermille171)
      node->hydration_milli_permille =
          kOverSaturationRiskHydrationMilliPermille171;
  } else {
    node->species = Species171::Unstocked;
    node->growth_stage_milli = 0;
    node->water_need_milli_mm_day = 0;
    node->light_need_milli_hours_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// flow_meter), excluding the given id; "" when none.
inline std::string anchor_node171(const Site171& site,
                                  const std::string& exclude) {
  for (const Node171* node : distinct_nodes171(site))
    if (node->id != exclude &&
        node->kind != NodeKind171::FlowMeter)
      return node->id;
  return "";
}
inline std::string unique_link_id171(
    const Site171& site, const std::string& base) {
  if (site.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (site.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id171(
    const Site171& site, const std::string& base) {
  if (site.find_node(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (site.find_node(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / surface / site_kind contradictions
// and settle seepage on flow times seepage
// share, so a
// link heal creates no TopologyConflict,
// SeepageConflict or CapacityExceeded.
inline void settle_link171(Site171* site, Link171* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node171(*site, link->from_node);
    if (target.empty()) {
      for (const Node171* node : distinct_nodes171(*site))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id171(*site, "heal_meter");
      site->nodes.push_back(make_node171(
          target, "Heal flow meter", NodeKind171::FlowMeter, 0, 0,
          site->waterway_pressure_milli_kpa, 1000000, 0));
    } else {
      Node171* node = mutable_node171(site, target);
      if (node != nullptr && node->kind == NodeKind171::FlowMeter &&
          node_degree171(*site, target) >= 1) {
        node->kind = NodeKind171::Junction;
        settle_node171(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind171::LateralLink &&
      site->kind != SiteKind171::MarineCage &&
      site->kind != SiteKind171::Hatchery &&
      site->kind != SiteKind171::RiceFish &&
      site->kind != SiteKind171::ConfinedLivestock)
    link->kind = LinkKind171::Connector;
  if (link->surface == Surface171::DrinkerLine &&
      site->kind != SiteKind171::IndoorRecirculating &&
      site->kind != SiteKind171::Hatchery &&
      site->kind != SiteKind171::RiceFish)
    link->surface = Surface171::Concrete;
  if (site->kind == SiteKind171::IndoorRecirculating &&
      link->surface != Surface171::DrinkerLine)
    link->surface = Surface171::DrinkerLine;
  link->length_milli_km =
      clamp171(link->length_milli_km, 1, kMaxLengthMilliKm171);
  link->gate_count_milli = clamp171(
      (link->gate_count_milli + 500) / 1000 * 1000,
      kMinGateCountMilli171, kMaxGateCountMilli171);
  link->link_section_milli_m2 = clamp171(
      link->link_section_milli_m2,
      kMinLinkSectionMilliM2171,
      kMaxLinkSectionMilliM2171);
  link->pressure_rating_milli_kpa = clamp171(
      link->pressure_rating_milli_kpa, 0,
      kMaxPressureRatingMilliKpa171);
  std::int64_t rating_cap = kMaxPressureRatingMilliKpa171;
  if (site->kind == SiteKind171::GrazingPasture)
    rating_cap = kMaxGrazingPasturePressureRatingMilliKpa171;
  if (site->kind == SiteKind171::Fattening)
    rating_cap = kMaxFatteningPressureRatingMilliKpa171;
  if (link->pressure_rating_milli_kpa > rating_cap)
    link->pressure_rating_milli_kpa = rating_cap;
  if (link->pressure_rating_milli_kpa <
          site->waterway_pressure_milli_kpa &&
      site->waterway_pressure_milli_kpa <= rating_cap &&
      site->waterway_pressure_milli_kpa >=
          kMinWaterwayPressureMilliKpa171)
    link->pressure_rating_milli_kpa =
        site->waterway_pressure_milli_kpa;
  link->seepage_share_milli_permille = clamp171(
      link->seepage_share_milli_permille, 0,
      kMaxSeepageShareMilliPermille171);
  if (site->kind == SiteKind171::IndoorRecirculating &&
      link->seepage_share_milli_permille >
          kMaxIndoorRecirculatingSeepageShareMilliPermille171)
    link->seepage_share_milli_permille =
        kMaxIndoorRecirculatingSeepageShareMilliPermille171;
  link->flow_milli_m3_day =
      clamp171(link->flow_milli_m3_day, 0, kMaxLinkFlowMilliM3Day171);
  link->flow_capacity_milli_m3_day =
      clamp171(link->flow_capacity_milli_m3_day, 0, kMaxLinkFlowMilliM3Day171);
  if (link->flow_milli_m3_day > link->flow_capacity_milli_m3_day)
    link->flow_capacity_milli_m3_day = link->flow_milli_m3_day;
  const Node171* from = site->find_node(link->from_node);
  const Node171* to = site->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind171::GateLink &&
        from->kind != NodeKind171::Gate &&
        to->kind != NodeKind171::Gate)
      link->kind = LinkKind171::Connector;
    if (link->kind == LinkKind171::BuriedPipe &&
        from->kind != NodeKind171::Pump &&
        from->kind != NodeKind171::FeedHub &&
        to->kind != NodeKind171::Pump &&
        to->kind != NodeKind171::FeedHub)
      link->kind = LinkKind171::Connector;
  }
  link->seepage_milli_m3_day = clamp171(expected_seepage171(*link), 0,
                                 kMaxSeepageMilliM3Day171);
}
// Placeholder connector link between two nodes, authored
// clean for the site site_kind (kind, surface,
// pressure rating at aeration pressure,
// seepage settled, flow
// under capacity, signature new in the site).
inline Link171 placeholder_connector_link171(
    const Site171& site, const std::string& from,
    const std::string& to) {
  Surface171 surface = Surface171::Concrete;
  std::int64_t circuits = 2000;
  if (site.kind == SiteKind171::IndoorRecirculating)
    surface = Surface171::DrinkerLine;
  if (site.kind == SiteKind171::GrazingPasture) {
    surface = Surface171::SteelPipe;
    circuits = 1000;
  }
  if (site.kind == SiteKind171::Fattening) {
    surface = Surface171::PvcPipe;
    circuits = 1000;
  }
  const std::int64_t rating = clamp171(
      site.waterway_pressure_milli_kpa,
      kMinWaterwayPressureMilliKpa171,
      kMaxPressureRatingMilliKpa171);
  const std::int64_t share =
      site.kind == SiteKind171::IndoorRecirculating ? 10000 : 20000;
  Link171 link = make_link171(
      unique_link_id171(site, "heal_tie"), "Heal connector",
      LinkKind171::Connector, surface, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link171* existing : distinct_links171(site))
    signatures.insert(link_signature171(*existing));
  while (signatures.find(link_signature171(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-flow_meter node per component where one
// exists), in node-table order.
inline std::vector<std::string> component_anchors171(
    const Site171& site) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node171* node : distinct_nodes171(site))
    node_ids.insert(node->id);
  for (const Link171* link :
       distinct_links171(site)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> visited;
  for (const Node171* node : distinct_nodes171(site)) {
    if (adjacency.find(node->id) == adjacency.end()) continue;
    if (!visited.insert(node->id).second) continue;
    std::vector<std::string> members;
    std::vector<std::string> stack;
    stack.push_back(node->id);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      members.push_back(at);
      for (const std::string& next : adjacency[at])
        if (visited.insert(next).second) stack.push_back(next);
    }
    std::string anchor = members.front();
    for (const std::string& member : members) {
      const Node171* member_node = site.find_node(member);
      if (member_node != nullptr &&
          member_node->kind != NodeKind171::FlowMeter) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first171(State171* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err171("NullTarget", "heal_first");
  const std::vector<Diagnostic171> diagnostics =
      diagnostics171(*state);
  if (diagnostics.empty())
    return detail::err171("NoDiagnostic", "heal_first");
  const Diagnostic171 first = diagnostics.front();
  State171 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind171::CapacityExceeded: {
      if (first.entity == "sites") {
        candidate.capacity = std::min<std::size_t>(
            kMaxSites171, candidate.sites.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Site171& site = candidate.sites[first.index];
        Link171& link =
            site.links[first.sub_index];
        const std::int64_t was =
            link.flow_capacity_milli_m3_day;
        detail::settle_link171(&site, &link);
        action = "raised placeholder "
                 "flow_capacity_milli_m3_day to " +
                 std::to_string(
                     link.flow_capacity_milli_m3_day) +
                 " for link " + link.id + " in " +
                 site.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Site171& site = candidate.sites[first.index];
        Node171& node = site.nodes[first.sub_index];
        const std::int64_t was_net_flow =
            node.net_flow_milli_m3_day;
        const std::int64_t was_stored =
            node.stored_water_milli_m3;
        detail::settle_node171(&node);
        action = "settled placeholder net_flow_milli_m3_day " +
                 std::to_string(node.net_flow_milli_m3_day) +
                 " and stored_water_milli_m3 " +
                 std::to_string(node.stored_water_milli_m3) +
                 " within authored capacity for node " +
                 node.id + " in " + site.id + " (was net flow " +
                 std::to_string(was_net_flow) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_site =
            std::min<std::size_t>(
                kMaxNodesPerSite171,
                candidate.sites[first.index].nodes.size());
        action = "raised authored max_nodes_per_site to " +
                 std::to_string(
                     candidate.max_nodes_per_site) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_site =
            std::min<std::size_t>(
                kMaxLinksPerSite171,
                candidate.sites[first.index]
                    .links.size());
        action = "raised authored max_links_per_site "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_site) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length171(candidate.sites[first.index]);
        candidate.max_total_length_per_site =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_site to " +
            std::to_string(
                candidate.max_total_length_per_site) +
            " (disclosed placeholder)";
      } else {
        Site171& site = candidate.sites[first.index];
        const std::int64_t was =
            site.daily_water_capacity_milli_m3;
        detail::settle_site171(&site);
        action = "raised placeholder "
                 "daily_water_capacity_milli_m3 to " +
                 std::to_string(
                     site.daily_water_capacity_milli_m3) +
                 " for " + site.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind171::DuplicateSiteId: {
      action = "dropped duplicate site row " + first.subject +
               " (disclosed placeholder)";
      candidate.sites.erase(
          candidate.sites.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind171::EmptySiteName: {
      Site171& site = candidate.sites[first.index];
      site.name = "Unnamed site";
      action = "authored placeholder site name for " +
               site.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind171::ParameterOutOfRange: {
      Site171& site = candidate.sites[first.index];
      if (first.entity == "site") {
        for (const detail::ParamDomain171& domain :
             detail::site_domains171(site)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::site_field171(&site, domain.field);
          const std::int64_t placeholder = detail::clamp171(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for " +
                   site.id + " (was " +
                   std::to_string(domain.value) +
                   ", site_kind window, water balance and "
                   "capacity settled, disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_site171(&site);
      } else if (first.entity == "node") {
        Node171& node = site.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain171& domain :
             detail::node_domains171(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field171(&node, domain.field);
          const std::int64_t placeholder = detail::clamp171(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + site.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node171(&node);
      } else {
        Link171& link =
            site.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain171& domain :
             detail::link_domains171(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field171(&link, domain.field);
          const std::int64_t placeholder = detail::clamp171(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) +
                   " for link " + link.id + " in " +
                   site.id + " (was " +
                   std::to_string(domain.value) +
                   ", seepage settled, disclosed "
                   "placeholder)";
          *target = placeholder;
        }
        detail::settle_link171(&site, &link);
      }
      break;
    }
    case DiagnosticKind171::SiteKindConflict: {
      Site171& site = candidate.sites[first.index];
      const SiteKindRange171 range =
          site_kind_range171(site.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp171(*target, lo, hi);
        if (placeholder == *target) return;
        if (!fixes.empty()) fixes += ", ";
        fixes += std::string(name) + " " +
                 std::to_string(placeholder) + " (was " +
                 std::to_string(*target) + ")";
        *target = placeholder;
      };
      fix("site_area_milli_ha",
          &site.site_area_milli_ha, range.area_lo,
          range.area_hi);
      fix("annual_rainfall_milli_cm",
          &site.annual_rainfall_milli_cm, range.rainfall_lo,
          range.rainfall_hi);
      fix("recycled_share_milli_permille",
          &site.recycled_share_milli_permille, range.recycled_lo,
          range.recycled_hi);
      fix("waterway_pressure_milli_kpa",
          &site.waterway_pressure_milli_kpa, range.pressure_lo,
          range.pressure_hi);
      fix("temperature_milli_c", &site.temperature_milli_c,
          range.temperature_lo, range.temperature_hi);
      detail::settle_site171(&site);
      action = "authored placeholder " + fixes + " for " +
               site.id + " site_kind " +
               site_kind_name171(site.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind171::DuplicateNodeId: {
      Site171& site = candidate.sites[first.index];
      action = "dropped duplicate node row " +
               site.nodes[first.sub_index].id + " in " +
               site.id + " (disclosed placeholder)";
      site.nodes.erase(site.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind171::DuplicateLink: {
      Site171& site = candidate.sites[first.index];
      Link171& link = site.links[first.sub_index];
      if (first.reference == link.id + ":id") {
        action = "dropped duplicate link row " + link.id +
                 " in " + site.id +
                 " (disclosed placeholder)";
        site.links.erase(site.links.begin() +
                               static_cast<std::ptrdiff_t>(
                                   first.sub_index));
      } else {
        // Length is part of the signature; pick the
        // first length whose signature is new in this
        // site, seepage settled.
        std::set<std::string> signatures;
        for (std::size_t s = 0; s < site.links.size();
             ++s)
          if (s != first.sub_index)
            signatures.insert(detail::link_signature171(
                site.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm171; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link171 probe = link;
          if (up <= kMaxLengthMilliKm171) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature171(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature171(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link171(&site, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 site.id + " (was " + std::to_string(was) +
                 ", seepage settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind171::TopologyConflict:
    case DiagnosticKind171::SeepageConflict: {
      Site171& site = candidate.sites[first.index];
      if (first.entity == "node") {
        Node171& node = site.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind171 was = node.kind;
          node.kind = was == NodeKind171::FlowMeter
                          ? NodeKind171::Junction
                          : NodeKind171::FlowMeter;
          detail::settle_node171(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name171(node.kind)) +
                   " for node " + node.id + " in " + site.id +
                   " (was " + node_kind_name171(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_flow =
              node.net_flow_milli_m3_day;
          detail::settle_node171(&node);
          action = "settled placeholder net-flow/storage_tank/species "
                   "for node " +
                   node.id + " in " + site.id +
                   " (net_flow_milli_m3_day " +
                   std::to_string(node.net_flow_milli_m3_day) +
                   " was " + std::to_string(was_net_flow) +
                   ", stored_water_milli_m3 " +
                   std::to_string(
                       node.stored_water_milli_m3) +
                   ", water_capacity_milli_m3 " +
                   std::to_string(
                       node.water_capacity_milli_m3) +
                   ", disclosed placeholder)";
        }
      } else {
        Link171& link =
            site.links[first.sub_index];
        detail::settle_link171(&site, &link);
        action = "authored placeholder kind/surface/"
                 "rating/loss-share/circuit/loss settlement "
                 "for link " +
                 link.id + " in " + site.id + " (kind " +
                 link_kind_name171(link.kind) +
                 ", surface " +
                 surface_name171(link.surface) +
                 ", seepage_milli_m3_day " +
                 std::to_string(link.seepage_milli_m3_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind171::FeedImbalance: {
      Site171& site = candidate.sites[first.index];
      const std::int64_t was_consumption =
          site.stock_feed_use_milli_m3_day;
      detail::rebalance_water171(&site);
      action = "rebalanced placeholder "
               "stock_feed_use_milli_m3_day to " +
               std::to_string(site.stock_feed_use_milli_m3_day) +
               " for " + site.id + " (was " +
               std::to_string(was_consumption) +
               ", feed supply equals stock feed use plus feed losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind171::DanglingNode: {
      Site171& site = candidate.sites[first.index];
      Link171& link = site.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&site](std::string* meter,
                                      const std::string& other) {
        if (site.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node171(site, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // flow_meter (degree one once attached).
          site.nodes.push_back(make_node171(
              *meter, *meter, NodeKind171::FlowMeter, 0, 0,
              site.waterway_pressure_milli_kpa, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link171(&site, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + site.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind171::IsolatedNode: {
      Site171& site = candidate.sites[first.index];
      Node171& node = site.nodes[first.sub_index];
      std::string target =
          detail::anchor_node171(site, node.id);
      if (target.empty()) {
        for (const Node171* other : distinct_nodes171(site))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id171(site,
                                           "heal_meter");
        site.nodes.push_back(make_node171(
            target, "Heal flow meter", NodeKind171::FlowMeter, 0,
            0, site.waterway_pressure_milli_kpa, 1000000, 0));
      }
      const Link171 tie =
          detail::placeholder_connector_link171(site, node.id,
                                           target);
      site.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind171::Junction) {
        node.kind = NodeKind171::FlowMeter;
        detail::settle_node171(&node);
        rekind = ", node rekinded junction to flow_meter";
      }
      Node171* target_node =
          detail::mutable_node171(&site, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind171::FlowMeter &&
          node_degree171(site, target) > 1) {
        target_node->kind = NodeKind171::Junction;
        detail::settle_node171(target_node);
        rekind += ", target rekinded flow_meter to junction";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + site.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind171::DisconnectedComponent: {
      Site171& site = candidate.sites[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors171(site);
      const Link171 tie =
          detail::placeholder_connector_link171(site, anchors[0],
                                           anchors[1]);
      site.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node171* anchor =
            detail::mutable_node171(&site, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind171::FlowMeter &&
            node_degree171(site, anchors[a]) > 1) {
          anchor->kind = NodeKind171::Junction;
          detail::settle_node171(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded flow_meter to junction";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               site.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind171::WaterStressRisk:
    case DiagnosticKind171::OverSaturationRisk:
    case DiagnosticKind171::TemperatureConflict: {
      Site171& site = candidate.sites[first.index];
      Node171& node = site.nodes[first.sub_index];
      const std::int64_t was_hydration =
          node.hydration_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node171(&node);
      if (node.kind == NodeKind171::StockUnit &&
          node.species != Species171::Unstocked) {
        if (site.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = site.temperature_milli_c;
        if (site.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = site.temperature_milli_c;
      }
      action =
          std::string("settled placeholder species "
                      "definition for node ") +
          node.id + " in " + site.id +
          " (hydration_milli_permille " +
          std::to_string(
              node.hydration_milli_permille) +
          " was " + std::to_string(was_hydration) +
          ", temp window " +
          std::to_string(node.temp_min_milli_c) + ".." +
          std::to_string(node.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state171(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count171(candidate) >= diagnostics.size())
    return detail::err171(
        "HealNotReducing",
        std::string(diagnostic_kind_name171(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name171(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_growth_simulation171() {
  return detail::err171(
      "RuntimeGrowthSimulationRefused",
      "authored_only=true:runtime_growth_simulation=NOT_DONE");
}
inline std::string claim_feeding_watering_simulation171() {
  return detail::err171(
      "FeedingWateringSimulationRefused",
      "authored_only=true:feeding_watering_simulation=NOT_DONE");
}
inline std::string claim_persistence171() {
  return detail::err171("PersistenceRefused",
                        "serialize171=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window171() {
  return detail::err171("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe171(const State171& state) {
  const Summary171 summary = summary171(state);
  return "Fisheries171 sites=" +
         std::to_string(summary.site_count) + " distinct=" +
         std::to_string(summary.distinct_site_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_water_demand_milli_m3=" +
         std::to_string(
             summary.total_daily_water_demand_milli_m3) +
         " mean_daily_water_demand_milli_m3=" +
         std::to_string(
             summary.mean_daily_water_demand_milli_m3) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " stock_units=" +
         std::to_string(summary.stock_unit_count) +
         " mean_growth_stage_milli=" +
         std::to_string(summary.mean_growth_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_growth_simulation=NOT_DONE "
         "feeding_watering_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe171 {
  bool drawn = false;
  std::string title;
  std::vector<SiteRow171> site_rows;
  std::vector<LinkRow171> link_rows;
  std::vector<NodeRow171> node_rows;
  std::vector<Diagnostic171> diagnostics;
  Summary171 summary;
  std::size_t site_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_water_demand_milli_m3 = 0;
  std::int64_t mean_daily_water_demand_milli_m3 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t stock_unit_count = 0;
  std::int64_t mean_growth_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult171 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t connectivity_bars_shown = 0;
  std::size_t link_strips_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t site_rows_shown = 0;
  std::size_t link_rows_shown = 0;
  std::size_t node_rows_shown = 0;
};

namespace detail {
inline void apply_edit171(State171* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text171(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_site_id171(
    const State171& state, const std::string& base) {
  if (state.find_site(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_site(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note171(
    const SiteEvaluation171& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateSiteId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult171 render_section171(
    State171* state, Probe171* probe = nullptr) {
  SectionResult171 result;
  Probe171 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe171();
  if (state == nullptr) {
    result.error = detail::err171("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Sites / nodes & links (171)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Sites / nodes & links (171)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "encounter157/ecology165/agriculture170; authored_only, "
      "runtime growth simulation NOT_DONE, "
      "feeding / watering simulation NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##171"))
    detail::apply_edit171(
        state, load_demo171(state),
        "loaded authored demo (11 site rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "grown, fed or watered)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##171"))
    detail::apply_edit171(state, clear171(state),
                          "cleared to no site "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##171")) {
    std::string healed;
    const std::string error = heal_first171(state, &healed);
    detail::apply_edit171(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Marine Cage##171")) {
    const std::string id =
        detail::unique_site_id171(*state, "marine_cage");
    Site171 site = make_site171(
        id, id, SiteKind171::MarineCage, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    site.nodes.push_back(make_node171(
        "source_node", "Water source", NodeKind171::WaterSource,
        -12000000, 0, 10000, 5000000, 4000000));
    site.nodes.push_back(make_node171(
        "hub_node", "Feed hub", NodeKind171::FeedHub,
        0, 0, 10000, 6000000, 0));
    site.nodes.push_back(make_node171(
        "stock_unit", "Stock unit", NodeKind171::StockUnit, 10000000, 0,
        350000, 3000000, -2500000));
    site.nodes.push_back(make_node171(
        "storage_tank_node", "Storage tank", NodeKind171::StorageTank, 0,
        6000000, 10000, 1000000, -500000, 2000000, 4000000));
    site.links.push_back(make_link171(
        "source_main", "Source main waterway", LinkKind171::MainWaterway,
        Surface171::Concrete, "source_node", "hub_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    site.links.push_back(make_link171(
        "species_feed", "Species feed", LinkKind171::LateralLink,
        Surface171::Concrete, "hub_node", "stock_unit", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    site.links.push_back(make_link171(
        "storage_tank_tie", "Storage tank connector", LinkKind171::Connector,
        Surface171::Earthen, "hub_node", "storage_tank_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit171(
        state, add_site171(state, site),
        "added marine_cage site " + id +
            " (water_source/feed_hub/stock_unit/storage_tank nodes, "
            "main_waterway/lateral_link/connector links)");
  }

  const std::vector<SiteRow171> site_rows =
      site_rows171(*state);
  const std::vector<LinkRow171> link_rows =
      link_rows171(*state);
  const std::vector<NodeRow171> node_rows =
      node_rows171(*state);
  const std::vector<Diagnostic171> diagnostics =
      diagnostics171(*state);
  const Summary171 summary = summary171(*state);
  probe->site_rows = site_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->site_count = summary.site_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_water_demand_milli_m3 =
      summary.total_daily_water_demand_milli_m3;
  probe->mean_daily_water_demand_milli_m3 =
      summary.mean_daily_water_demand_milli_m3;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->stock_unit_count = summary.stock_unit_count;
  probe->mean_growth_stage_milli =
      summary.mean_growth_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu site definitions (%zu distinct, known "
      "total daily water demand %lld milli m3, mean "
      "daily water demand %lld, total site area "
      "%lld milli ha, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu species nodes, mean growth stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu site, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.site_count, summary.distinct_site_count,
      static_cast<long long>(
          summary.total_daily_water_demand_milli_m3),
      static_cast<long long>(
          summary.mean_daily_water_demand_milli_m3),
      static_cast<long long>(summary.total_site_area_milli_ha),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_site_count, summary.node_count,
      summary.stock_unit_count,
      static_cast<long long>(
          summary.mean_growth_stage_milli),
      summary.link_count, state->capacity,
      summary.diagnostic_count, summary.site_diag_count,
      summary.node_diag_count, summary.link_diag_count,
      summary.capacity_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Connectivity bars: connectivity permille per
  // authored site row, demand ratio as a marker.
  // Withheld rows are grey and named, never shown
  // as a value.
  if (!state->sites.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->sites.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##fisheries171_connectivity", ImVec2(0.0f, canvas_h),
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
                    "site (kind, site area, "
                    "annual rainfall)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "connectivity permille (marker: demand "
                    "ratio)");
      const ImU32 site_kind_colors[8] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 190, 80, 255),
          IM_COL32(120, 200, 120, 255), IM_COL32(90, 180, 170, 255),
          IM_COL32(70, 170, 90, 255),   IM_COL32(170, 120, 220, 255),
          IM_COL32(80, 150, 230, 255),  IM_COL32(220, 220, 150, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->sites.size(); ++i) {
        const Site171& site = state->sites[i];
        const bool duplicate = !seen.insert(site.id).second;
        const SiteEvaluation171 evaluation =
            evaluate_site171(*state, site.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, rainfall %lld)",
            site.id.c_str(),
            site_kind_name171(site.kind),
            static_cast<long long>(
                site.site_area_milli_ha),
            static_cast<long long>(
                site.annual_rainfall_milli_cm));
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
              static_cast<int>(site.kind);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * std::min(fraction, 1.0f),
                     bar_max.y),
              site_kind_colors[color_index]);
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
              detail::withheld_note171(evaluation, duplicate);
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
              std::to_string(evaluation.stock_unit_count) +
              " species nodes, mean growth stage " +
              std::to_string(
                  evaluation.mean_growth_stage_milli);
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
        "sites are grey and named, nothing is grown.");
  }

  // Link strips: one block per distinct link,
  // width by length, coloured by kind. Withheld
  // sites are grey and named.
  if (!state->sites.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->sites.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##fisheries171_links", ImVec2(0.0f, canvas_h), true,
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
                    "site (nodes, links, components)");
      draw->AddText(ImVec2(node_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "link blocks by kind, width = length");
      const ImU32 kind_colors[6] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 210, 90, 255),
          IM_COL32(90, 180, 230, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->sites.size(); ++i) {
        const Site171& site = state->sites[i];
        const bool duplicate = !seen.insert(site.id).second;
        const SiteEvaluation171 evaluation =
            evaluate_site171(*state, site.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu nodes, %zu links, %zu components)",
            site.id.c_str(), evaluation.node_count,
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
          for (const Link171* link :
               distinct_links171(site)) {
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
              detail::withheld_note171(evaluation, duplicate);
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
        "(main_waterway orange, lateral_link yellow, "
        "connector blue, gate_link grey, "
        "buried_pipe purple, spur_link red); "
        "withheld sites are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic171& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!site_rows.empty() &&
      ImGui::BeginTable("##fisheries171_sites_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Site",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Kind",
                            ImGuiTableColumnFlags_WidthFixed,
                            130.0f);
    ImGui::TableSetupColumn("Area / annual rainfall",
                            ImGuiTableColumnFlags_WidthFixed,
                            240.0f);
    ImGui::TableSetupColumn("Daily water demand",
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
    for (const SiteRow171& row : site_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.site_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.kind.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld milli ha, %lld milli cm",
                  static_cast<long long>(
                      row.site_area_milli_ha),
                  static_cast<long long>(
                      row.annual_rainfall_milli_cm));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli m3",
          static_cast<long long>(
              row.daily_water_demand_milli_m3));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text171(row.status);
      ++result.site_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##fisheries171_links_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Site",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Link",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Kind / surface",
                            ImGuiTableColumnFlags_WidthFixed,
                            200.0f);
    ImGui::TableSetupColumn("From -> to",
                            ImGuiTableColumnFlags_WidthFixed,
                            260.0f);
    ImGui::TableSetupColumn("Length",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Rating / flow",
                            ImGuiTableColumnFlags_WidthFixed,
                            230.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LinkRow171& row : link_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.site_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.link_id.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%s / %s", row.kind.c_str(),
                  row.surface.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%s -> %s", row.from_node.c_str(),
                  row.to_node.c_str());
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld milli km",
                  static_cast<long long>(row.length_milli_km));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text(
          "%lld milli kPa / %lld milli m3/day",
          static_cast<long long>(row.pressure_rating_milli_kpa),
          static_cast<long long>(row.flow_milli_m3_day));
      ImGui::TableSetColumnIndex(6);
      detail::status_text171(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Stock unit table: authored species definitions
  // (species, growth stage, hydration, water /
  // light need, temperature window) per species
  // node; unstocked nodes are in the node rows.
  {
    std::size_t species_rows = 0;
    for (const NodeRow171& row : node_rows)
      if (row.kind == "stock_unit") ++species_rows;
    if (species_rows > 0 &&
        ImGui::BeginTable("##fisheries171_stock_units_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Site",
                              ImGuiTableColumnFlags_WidthFixed,
                              190.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("Species",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / hydration",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Water / light need",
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
      for (const NodeRow171& row : node_rows) {
        if (row.kind != "stock_unit") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.site_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.species.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.growth_stage_milli),
            static_cast<long long>(
                row.hydration_milli_permille));
        ImGui::TableSetColumnIndex(4);
        ImGui::Text(
            "%lld milli mm/day, %lld milli h/day",
            static_cast<long long>(
                row.water_need_milli_mm_day),
            static_cast<long long>(
                row.light_need_milli_hours_day));
        ImGui::TableSetColumnIndex(5);
        ImGui::Text(
            "%lld..%lld milli C",
            static_cast<long long>(row.temp_min_milli_c),
            static_cast<long long>(row.temp_max_milli_c));
        ImGui::TableSetColumnIndex(6);
        ImGui::TextUnformatted(row.kind.c_str());
        ImGui::TableSetColumnIndex(7);
        detail::status_text171(row.status);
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
  probe->footer = describe171(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::fisheries171
