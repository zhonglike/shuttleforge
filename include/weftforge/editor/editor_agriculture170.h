#pragma once

// Shuttleforge editor, 170th cut B group
// (2026-12-27): editor agriculture / crop
// upgrade (farm definitions, plot table with
// authored crop definitions, irrigation
// channel table and connectivity diagnostics
// data layer), mounted as a section of the
// existing Ecology panel (panels79 draw_ecology
// over ecology65, below the ecology65 species
// rows / distribution zones / zone map, the
// encounter157 section and the ecology165 biome
// definition section), not a new panel: farms
// are the cultivated side of the ecology the
// panel already authors, so the farm
// definitions live beside the species and
// zones. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a farm; no plot table, no crop
// definition, no irrigation channel and no
// water balance exists in the editor):
//   - farm definitions: id / name / kind
//     (irrigated, rainfed, hydroponic,
//     allotment, pasture, greenhouse, orchard
//     or paddy) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- irrigation pressure in
//     milli kPa [100, 1000000], cultivated area
//     in milli ha [1, 400000000000], annual
//     rainfall in milli cm [0, 300000], daily
//     water demand and authored daily water
//     capacity in milli m3 [0, 2000000000000],
//     water supply / crop water use / water
//     losses in milli m3 per day
//     [0, 2000000000000], recycled-water share
//     in milli permille [0, 1000000] and ambient
//     temperature in milli deg C [-10000,
//     60000]. A parameter outside its legal
//     domain is a ParameterOutOfRange
//     diagnostic, never clamped silently; an
//     edit that would author one is refused by
//     name. The farm kind must also agree with
//     the numbers that define it (each kind
//     states a legal cultivated-area / rainfall
//     / recycled-share / irrigation-pressure /
//     temperature window, see
//     farm_kind_range170: a greenhouse authors
//     annual rainfall exactly 0, a hydroponic
//     farm at least ten percent recycled share,
//     an irrigated farm at least 110 kPa), else
//     FarmKindConflict. Authored water must
//     conserve exactly: water supply equals crop
//     water use plus water losses, else
//     WaterImbalance; authored daily water
//     demand over the authored daily water
//     capacity is CapacityExceeded;
//   - a plot table per farm: plot id, name,
//     kind (junction / flow_meter / sluice /
//     pump / distribution_hub / water_source /
//     crop_plot / reservoir), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], soil moisture
//     in milli permille [100, 1000000], flow
//     capacity in milli m3/day [0, 1000000000],
//     signed net flow in milli m3/day
//     [-1000000000, 1000000000] (positive =
//     water source supply or reservoir release,
//     negative = crop uptake or reservoir
//     filling), stored water and water capacity
//     in milli m3 [0, 1000000000000], and an
//     authored crop definition: crop (fallow /
//     wheat / rice / maize / soybean / vegetable
//     / fruit_tree / forage), growth stage in
//     milli stages [0, 5000] (1000 sowing, 2000
//     seedling, 3000 vegetative, 4000 flowering,
//     5000 maturity), water need in milli
//     mm/day [0, 20000], light need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a crop_plot authors a
//     non-fallow crop (with stage at least 1000
//     and positive water / light need); every
//     other plot authors fallow with zero stage
//     and needs, else TopologyConflict. A crop
//     plot whose soil moisture is below twenty
//     milli permille per milli mm/day of water
//     need is DroughtRisk; above 900000 milli
//     permille (rice and paddy farms exempt) is
//     Waterlogging; an inverted temperature
//     window, or farm ambient temperature
//     outside the crop window, is
//     TemperatureConflict. Duplicate plot ids
//     are named; a plot no channel touches is
//     IsolatedPlot; a flow_meter with degree
//     above one or a junction with degree below
//     two is TopologyConflict. Net flow must
//     agree with the plot kind (a water_source
//     never authors negative net flow, a
//     crop_plot never positive, junction /
//     flow_meter / sluice / pump /
//     distribution_hub author exactly zero, a
//     reservoir may fill or release), else
//     TopologyConflict; net flow beyond the
//     authored flow capacity is
//     CapacityExceeded. Only a reservoir may
//     author stored water or water capacity,
//     stored water over water capacity is
//     CapacityExceeded, and a reservoir flowing
//     with no water capacity is
//     TopologyConflict;
//   - an irrigation channel table per farm:
//     channel id, name, kind (main_canal /
//     lateral / connector / sluice_link /
//     buried_pipe / spur_ditch), lining
//     (concrete / geomembrane / earthen /
//     steel_pipe / drip_line / pvc_pipe), from /
//     to plot references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], gate count in
//     milli gates [1000, 20000], channel section
//     in milli m2 [1000, 200000], pressure rating
//     in milli kPa [0, 1000000], seepage share
//     in milli permille [0, 200000], flow and
//     flow capacity in milli m3/day
//     [0, 1000000000] and authored seepage in
//     milli m3/day [0, 1000000000]. A from / to
//     naming no plot in the farm is
//     DanglingPlot; duplicate channel ids and
//     duplicate channel signatures (same
//     unordered plots, kind, lining and
//     parameters) are named; kind / lining /
//     farm-kind contradictions (a lateral
//     outside a rainfed / hydroponic / allotment
//     / orchard farm, a drip_line lining outside
//     a greenhouse / hydroponic / allotment farm
//     or a non-drip lining inside a greenhouse,
//     a pasture channel rated over 30000 or a
//     paddy channel over 10000 milli kPa, a
//     greenhouse seepage share over 40000 milli
//     permille, a fractional gate count, a
//     self-loop, a pressure rating under the
//     farm irrigation pressure, a sluice_link
//     touching no sluice plot, a buried_pipe
//     touching no pump or distribution_hub plot)
//     are TopologyConflict; authored seepage
//     that disagrees with flow times seepage
//     share beyond ten percent plus 1000 milli
//     m3/day is SeepageConflict; a channel flow
//     over its authored flow capacity is
//     CapacityExceeded; a farm whose touched
//     plots split into more than one connected
//     component is DisconnectedComponent (one
//     diagnostic per farm);
//   - pure-function farm summary: plot and
//     channel totals, component count,
//     water_source / crop_plot / reservoir plot
//     counts, total signed net flow, total
//     stored water and water capacity, reservoir
//     fill in permille, mean growth stage and
//     mean light need over crop plots, total
//     crop water need, total channel length,
//     mean pressure rating, total channel flow
//     and flow capacity, water balance residual,
//     demand ratio in permille (daily water
//     demand over authored daily water
//     capacity), distinct plot-kind /
//     channel-kind / lining counts and a
//     connectivity index in permille (channel
//     richness plus plot-kind, channel-kind and
//     lining breadth, capped, divided by the
//     component count), plus a health figure
//     (connectivity minus half the demand ratio,
//     capped), withheld by name under a
//     diagnostic that makes the figure
//     untrustworthy, never guessed. An empty
//     name does not withhold a figure. This is
//     authored-data arithmetic, not a growth or
//     irrigation simulation;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / shop158 /
//     craft159 / loot160 / buff161 / weather162
//     / vehicle163 / building164 / ecology165 /
//     water166 / road167 / power168 paradigm),
//     16 kinds: duplicate farm id, empty farm
//     name, parameter out of range, farm-kind
//     conflict, duplicate plot id, duplicate
//     channel, topology conflict, seepage
//     conflict, water imbalance, dangling plot,
//     isolated plot, disconnected component,
//     authored capacity exceeded (farm rows,
//     plots per farm, channels per farm, total
//     length per farm, channel flow, daily water
//     demand, plot net flow, stored water),
//     drought risk, waterlogging and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed line;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize170).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; farm kind and
//     every farm parameter are authored
//     atomically, a plot kind, crop definition
//     and parameters are authored atomically and
//     a channel kind, lining, plots and
//     parameters are authored atomically, so no
//     intermediate diagnostic is created.
//     Renaming a plot rewrites channel plot
//     references to it in the same candidate;
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings
//     / count / shape / enum / number / range /
//     escape / missing-end / trailing text is
//     refused by name.
//
// Honest limits: runtime growth simulation
// NOT_DONE (nothing here grows a crop, advances
// a growth stage or touches a solver),
// irrigation simulation NOT_DONE (no water
// flows over time, no reservoir fills or
// releases, no soil moisture changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize170 is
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

namespace wf::editor::agriculture170 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeGrowthSimulationDone = false;
inline constexpr bool kIrrigationSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredAgricultureOnly = true;
inline constexpr std::size_t kAppPanelCount170 = 68;
inline constexpr std::size_t kI18nEntryCount170 = 114;
inline constexpr std::size_t kCjkMergeCount170 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxFarms170 = 256;
inline constexpr std::size_t kMaxPlotsPerFarm170 = 1024;
inline constexpr std::size_t kMaxChannelsPerFarm170 = 2048;
inline constexpr std::size_t kMaxIdLength170 = 64;
inline constexpr std::size_t kMaxPlotIdLength170 = 48;
inline constexpr std::size_t kMaxNameLength170 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinIrrigationPressureMilliKpa170 = 100;
inline constexpr std::int64_t kMaxIrrigationPressureMilliKpa170 =
    1000000;
inline constexpr std::int64_t kMaxCultivatedAreaMilliHa170 =
    400000000000LL;
inline constexpr std::int64_t kMaxAnnualRainfallMilliCm170 = 300000;
inline constexpr std::int64_t kMaxDailyWaterMilliM3170 =
    2000000000000LL;
inline constexpr std::int64_t kMaxWaterMilliM3Day170 =
    2000000000000LL;
inline constexpr std::int64_t kMaxRecycledShareMilliPermille170 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC170 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC170 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM170 =
    20000000000LL;
inline constexpr std::int64_t kMaxPlotFlowCapacityMilliM3Day170 =
    1000000000;
inline constexpr std::int64_t kMaxNetFlowMilliM3Day170 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm170 = 10000000;
inline constexpr std::int64_t kMinGateCountMilli170 = 1000;
inline constexpr std::int64_t kMaxGateCountMilli170 = 20000;
inline constexpr std::int64_t kMinChannelSectionMilliM2170 = 1000;
inline constexpr std::int64_t kMaxChannelSectionMilliM2170 = 200000;
inline constexpr std::int64_t kMaxPressureRatingMilliKpa170 =
    1000000;
inline constexpr std::int64_t kMaxSeepageShareMilliPermille170 = 200000;
inline constexpr std::int64_t kMaxChannelFlowMilliM3Day170 =
    1000000000;
inline constexpr std::int64_t kMaxSeepageMilliM3Day170 = 1000000000;
inline constexpr std::int64_t
    kMaxStoredWaterMilliM3170 = 1000000000000LL;
inline constexpr std::int64_t kMaxPasturePressureRatingMilliKpa170 = 30000;
inline constexpr std::int64_t kMaxPaddyPressureRatingMilliKpa170 =
    10000;
inline constexpr std::int64_t kMaxGreenhouseSeepageShareMilliPermille170 =
    40000;
inline constexpr std::int64_t kMinSoilMoistureMilliPermille170 = 100;
inline constexpr std::int64_t kMaxSoilMoistureMilliPermille170 =
    1000000;
inline constexpr std::int64_t kMaxGrowthStageMilli170 = 5000;
inline constexpr std::int64_t kMaxWaterNeedMilliMmDay170 = 20000;
inline constexpr std::int64_t kMaxLightNeedMilliHoursDay170 = 24000;
// Drought threshold: soil moisture (milli
// permille) below this factor times the crop
// water need (milli mm/day) is DroughtRisk.
inline constexpr std::int64_t kDroughtMoisturePerWaterNeed170 = 20;
inline constexpr std::int64_t
    kWaterloggingMoistureMilliPermille170 = 900000;

enum class FarmKind170 {
  Irrigated,
  Rainfed,
  Hydroponic,
  Allotment,
  Pasture,
  Greenhouse,
  Orchard,
  Paddy,
};

inline const char* farm_kind_name170(FarmKind170 farm_kind) {
  switch (farm_kind) {
    case FarmKind170::Irrigated: return "irrigated";
    case FarmKind170::Rainfed: return "rainfed";
    case FarmKind170::Hydroponic: return "hydroponic";
    case FarmKind170::Allotment: return "allotment";
    case FarmKind170::Pasture: return "pasture";
    case FarmKind170::Greenhouse: return "greenhouse";
    case FarmKind170::Orchard: return "orchard";
    case FarmKind170::Paddy: return "paddy";
  }
  return "irrigated";
}

// Window that defines a farm_kind. A farm
// authored outside its window is a
// FarmKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct FarmKindRange170 {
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

inline FarmKindRange170 farm_kind_range170(
    FarmKind170 farm_kind) {
  switch (farm_kind) {
    case FarmKind170::Irrigated:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case FarmKind170::Rainfed:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case FarmKind170::Hydroponic:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case FarmKind170::Allotment:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case FarmKind170::Pasture:
      return {1, 100000000, 30000, 150000, 0, 1000000, 100,
              30000, -10000, 50000};
    case FarmKind170::Greenhouse:
      return {10000, 500000000, 0, 0, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case FarmKind170::Orchard:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case FarmKind170::Paddy:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, 10000, 45000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class PlotKind170 {
  Junction,
  FlowMeter,
  Sluice,
  Pump,
  DistributionHub,
  WaterSource,
  CropPlot,
  Reservoir,
};

inline const char* plot_kind_name170(PlotKind170 kind) {
  switch (kind) {
    case PlotKind170::Junction: return "junction";
    case PlotKind170::FlowMeter: return "flow_meter";
    case PlotKind170::Sluice:
      return "sluice";
    case PlotKind170::Pump: return "pump";
    case PlotKind170::DistributionHub: return "distribution_hub";
    case PlotKind170::WaterSource: return "water_source";
    case PlotKind170::CropPlot: return "crop_plot";
    case PlotKind170::Reservoir: return "reservoir";
  }
  return "junction";
}

enum class ChannelKind170 {
  MainCanal,
  Lateral,
  Connector,
  SluiceLink,
  BuriedPipe,
  SpurDitch,
};

inline const char* channel_kind_name170(ChannelKind170 kind) {
  switch (kind) {
    case ChannelKind170::MainCanal: return "main_canal";
    case ChannelKind170::Lateral: return "lateral";
    case ChannelKind170::Connector: return "connector";
    case ChannelKind170::SluiceLink:
      return "sluice_link";
    case ChannelKind170::BuriedPipe:
      return "buried_pipe";
    case ChannelKind170::SpurDitch: return "spur_ditch";
  }
  return "main_canal";
}

enum class Lining170 {
  Concrete,
  Geomembrane,
  Earthen,
  SteelPipe,
  DripLine,
  PvcPipe,
};

inline const char* lining_name170(Lining170 lining) {
  switch (lining) {
    case Lining170::Concrete: return "concrete";
    case Lining170::Geomembrane: return "geomembrane";
    case Lining170::Earthen: return "earthen";
    case Lining170::SteelPipe: return "steel_pipe";
    case Lining170::DripLine: return "drip_line";
    case Lining170::PvcPipe: return "pvc_pipe";
  }
  return "concrete";
}

enum class Crop170 {
  Fallow,
  Wheat,
  Rice,
  Maize,
  Soybean,
  Vegetable,
  FruitTree,
  Forage,
};

inline const char* crop_name170(Crop170 crop) {
  switch (crop) {
    case Crop170::Fallow: return "fallow";
    case Crop170::Wheat: return "wheat";
    case Crop170::Rice: return "rice";
    case Crop170::Maize: return "maize";
    case Crop170::Soybean: return "soybean";
    case Crop170::Vegetable: return "vegetable";
    case Crop170::FruitTree: return "fruit_tree";
    case Crop170::Forage: return "forage";
  }
  return "fallow";
}

enum class DiagnosticKind170 {
  DuplicateFarmId,
  EmptyFarmName,
  ParameterOutOfRange,
  FarmKindConflict,
  DuplicatePlotId,
  DuplicateChannel,
  TopologyConflict,
  SeepageConflict,
  WaterImbalance,
  DanglingPlot,
  IsolatedPlot,
  DisconnectedComponent,
  CapacityExceeded,
  DroughtRisk,
  Waterlogging,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name170(
    DiagnosticKind170 kind) {
  switch (kind) {
    case DiagnosticKind170::DuplicateFarmId:
      return "DuplicateFarmId";
    case DiagnosticKind170::EmptyFarmName:
      return "EmptyFarmName";
    case DiagnosticKind170::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind170::FarmKindConflict:
      return "FarmKindConflict";
    case DiagnosticKind170::DuplicatePlotId:
      return "DuplicatePlotId";
    case DiagnosticKind170::DuplicateChannel:
      return "DuplicateChannel";
    case DiagnosticKind170::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind170::SeepageConflict:
      return "SeepageConflict";
    case DiagnosticKind170::WaterImbalance:
      return "WaterImbalance";
    case DiagnosticKind170::DanglingPlot:
      return "DanglingPlot";
    case DiagnosticKind170::IsolatedPlot:
      return "IsolatedPlot";
    case DiagnosticKind170::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind170::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind170::DroughtRisk:
      return "DroughtRisk";
    case DiagnosticKind170::Waterlogging:
      return "Waterlogging";
    case DiagnosticKind170::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err170(const char* name,
                          const std::string& detail) {
  return std::string("Agriculture170") + name + ":" + detail;
}
inline bool valid_id170(const std::string& id,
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
inline bool blank170(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free170(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp170(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Plot170 {
  std::string id;
  std::string name;
  PlotKind170 kind = PlotKind170::Junction;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t soil_moisture_milli_permille = 10000;
  std::int64_t flow_capacity_milli_m3_day = 2000000;
  // Signed net flow: positive water-source
  // supply or reservoir release, negative crop
  // uptake or reservoir filling, zero for
  // passive plot kinds.
  std::int64_t net_flow_milli_m3_day = 0;
  // Reservoir only: stored water never above
  // water capacity (CapacityExceeded).
  std::int64_t stored_water_milli_m3 = 0;
  std::int64_t water_capacity_milli_m3 = 0;
  // Authored crop definition. Only a crop_plot
  // authors a non-fallow crop; every other plot
  // authors fallow with zero stage and needs.
  Crop170 crop = Crop170::Fallow;
  std::int64_t growth_stage_milli = 0;
  std::int64_t water_need_milli_mm_day = 0;
  std::int64_t light_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Plot170& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           soil_moisture_milli_permille == o.soil_moisture_milli_permille &&
           flow_capacity_milli_m3_day ==
               o.flow_capacity_milli_m3_day &&
           net_flow_milli_m3_day == o.net_flow_milli_m3_day &&
           stored_water_milli_m3 ==
               o.stored_water_milli_m3 &&
           water_capacity_milli_m3 ==
               o.water_capacity_milli_m3 &&
           crop == o.crop &&
           growth_stage_milli == o.growth_stage_milli &&
           water_need_milli_mm_day ==
               o.water_need_milli_mm_day &&
           light_need_milli_hours_day ==
               o.light_need_milli_hours_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Channel170 {
  std::string id;
  std::string name;
  ChannelKind170 kind = ChannelKind170::MainCanal;
  Lining170 lining = Lining170::Concrete;
  std::string from_plot;
  std::string to_plot;
  std::int64_t length_milli_km = 10000;
  std::int64_t gate_count_milli = 2000;
  std::int64_t channel_section_milli_m2 = 70000;
  std::int64_t pressure_rating_milli_kpa = 35000;
  std::int64_t seepage_share_milli_permille = 20000;
  std::int64_t flow_milli_m3_day = 1000000;
  std::int64_t flow_capacity_milli_m3_day = 2000000;
  std::int64_t seepage_milli_m3_day = 20000;
  bool operator==(const Channel170& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           lining == o.lining && from_plot == o.from_plot &&
           to_plot == o.to_plot &&
           length_milli_km == o.length_milli_km &&
           gate_count_milli == o.gate_count_milli &&
           channel_section_milli_m2 == o.channel_section_milli_m2 &&
           pressure_rating_milli_kpa == o.pressure_rating_milli_kpa &&
           seepage_share_milli_permille == o.seepage_share_milli_permille &&
           flow_milli_m3_day == o.flow_milli_m3_day &&
           flow_capacity_milli_m3_day ==
               o.flow_capacity_milli_m3_day &&
           seepage_milli_m3_day == o.seepage_milli_m3_day;
  }
};

struct Farm170 {
  std::string id;
  std::string name;
  FarmKind170 kind = FarmKind170::Rainfed;
  std::int64_t irrigation_pressure_milli_kpa = 10000;
  std::int64_t cultivated_area_milli_ha = 5000000;
  std::int64_t annual_rainfall_milli_cm = 50000;
  std::int64_t daily_water_demand_milli_m3 = 60000000;
  // Authored daily capacity, milli m3 per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_water_capacity_milli_m3 = 120000000;
  std::int64_t water_supply_milli_m3_day = 70000000;
  std::int64_t crop_water_use_milli_m3_day = 60000000;
  std::int64_t water_losses_milli_m3_day = 10000000;
  std::int64_t recycled_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Plot170> plots;
  std::vector<Channel170> channels;
  const Plot170* find_plot(const std::string& plot_id) const {
    for (const Plot170& entry : plots)
      if (entry.id == plot_id) return &entry;
    return nullptr;
  }
  const Channel170* find_channel(
      const std::string& channel_id) const {
    for (const Channel170& entry : channels)
      if (entry.id == channel_id) return &entry;
    return nullptr;
  }
  bool operator==(const Farm170& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           irrigation_pressure_milli_kpa == o.irrigation_pressure_milli_kpa &&
           cultivated_area_milli_ha == o.cultivated_area_milli_ha &&
           annual_rainfall_milli_cm == o.annual_rainfall_milli_cm &&
           daily_water_demand_milli_m3 ==
               o.daily_water_demand_milli_m3 &&
           daily_water_capacity_milli_m3 ==
               o.daily_water_capacity_milli_m3 &&
           water_supply_milli_m3_day ==
               o.water_supply_milli_m3_day &&
           crop_water_use_milli_m3_day ==
               o.crop_water_use_milli_m3_day &&
           water_losses_milli_m3_day ==
               o.water_losses_milli_m3_day &&
           recycled_share_milli_permille ==
               o.recycled_share_milli_permille &&
           temperature_milli_c == o.temperature_milli_c &&
           plots == o.plots && channels == o.channels;
  }
};

struct State170 {
  std::size_t capacity = 64;  // authored farm rows
  // Authored plot / channel bounds per farm.
  std::size_t max_plots_per_farm = 128;
  std::size_t max_channels_per_farm = 256;
  // Authored total-length bound per farm, milli
  // km summed over distinct channels.
  std::int64_t max_total_length_per_farm = 100000000;
  std::vector<Farm170> farms;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateFarmId diagnostic, never used.
  const Farm170* find_farm(const std::string& id) const {
    for (const Farm170& farm : farms)
      if (farm.id == id) return &farm;
    return nullptr;
  }
  bool operator==(const State170& o) const {
    return capacity == o.capacity &&
           max_plots_per_farm == o.max_plots_per_farm &&
           max_channels_per_farm ==
               o.max_channels_per_farm &&
           max_total_length_per_farm ==
               o.max_total_length_per_farm &&
           farms == o.farms &&
           authored_only == o.authored_only;
  }
};

inline State170 make_default_state170() { return State170(); }

inline Plot170 make_plot170(
    const std::string& id, const std::string& name,
    PlotKind170 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t soil_moisture_milli_permille,
    std::int64_t flow_capacity_milli_m3_day,
    std::int64_t net_flow_milli_m3_day,
    std::int64_t stored_water_milli_m3 = 0,
    std::int64_t water_capacity_milli_m3 = 0) {
  Plot170 plot;
  plot.id = id;
  plot.name = name;
  plot.kind = kind;
  plot.x_milli_m = x_milli_m;
  plot.y_milli_m = y_milli_m;
  plot.soil_moisture_milli_permille = soil_moisture_milli_permille;
  plot.flow_capacity_milli_m3_day = flow_capacity_milli_m3_day;
  plot.net_flow_milli_m3_day = net_flow_milli_m3_day;
  plot.stored_water_milli_m3 = stored_water_milli_m3;
  plot.water_capacity_milli_m3 = water_capacity_milli_m3;
  if (kind == PlotKind170::CropPlot) {
    // Convenience crop definition for a crop
    // plot; set_plot170 authors it atomically
    // when a different crop is wanted.
    plot.crop = Crop170::Wheat;
    plot.growth_stage_milli = 3000;
    plot.water_need_milli_mm_day = 5000;
    plot.light_need_milli_hours_day = 8000;
    plot.temp_min_milli_c = 5000;
    plot.temp_max_milli_c = 30000;
  }
  return plot;
}

inline Channel170 make_channel170(
    const std::string& id, const std::string& name,
    ChannelKind170 kind, Lining170 lining,
    const std::string& from_plot, const std::string& to_plot,
    std::int64_t length_milli_km,
    std::int64_t gate_count_milli, std::int64_t channel_section_milli_m2,
    std::int64_t pressure_rating_milli_kpa,
    std::int64_t seepage_share_milli_permille,
    std::int64_t flow_milli_m3_day,
    std::int64_t flow_capacity_milli_m3_day,
    std::int64_t seepage_milli_m3_day) {
  Channel170 channel;
  channel.id = id;
  channel.name = name;
  channel.kind = kind;
  channel.lining = lining;
  channel.from_plot = from_plot;
  channel.to_plot = to_plot;
  channel.length_milli_km = length_milli_km;
  channel.gate_count_milli = gate_count_milli;
  channel.channel_section_milli_m2 = channel_section_milli_m2;
  channel.pressure_rating_milli_kpa = pressure_rating_milli_kpa;
  channel.seepage_share_milli_permille = seepage_share_milli_permille;
  channel.flow_milli_m3_day = flow_milli_m3_day;
  channel.flow_capacity_milli_m3_day = flow_capacity_milli_m3_day;
  channel.seepage_milli_m3_day = seepage_milli_m3_day;
  return channel;
}

inline Farm170 make_farm170(
    const std::string& id, const std::string& name,
    FarmKind170 kind, std::int64_t irrigation_pressure_milli_kpa,
    std::int64_t cultivated_area_milli_ha,
    std::int64_t annual_rainfall_milli_cm,
    std::int64_t daily_water_demand_milli_m3,
    std::int64_t daily_water_capacity_milli_m3,
    std::int64_t water_supply_milli_m3_day,
    std::int64_t crop_water_use_milli_m3_day,
    std::int64_t water_losses_milli_m3_day,
    std::int64_t recycled_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Farm170 farm;
  farm.id = id;
  farm.name = name;
  farm.kind = kind;
  farm.irrigation_pressure_milli_kpa = irrigation_pressure_milli_kpa;
  farm.cultivated_area_milli_ha = cultivated_area_milli_ha;
  farm.annual_rainfall_milli_cm = annual_rainfall_milli_cm;
  farm.daily_water_demand_milli_m3 =
      daily_water_demand_milli_m3;
  farm.daily_water_capacity_milli_m3 =
      daily_water_capacity_milli_m3;
  farm.water_supply_milli_m3_day = water_supply_milli_m3_day;
  farm.crop_water_use_milli_m3_day = crop_water_use_milli_m3_day;
  farm.water_losses_milli_m3_day =
      water_losses_milli_m3_day;
  farm.recycled_share_milli_permille =
      recycled_share_milli_permille;
  farm.temperature_milli_c = temperature_milli_c;
  return farm;
}

// ---- Pure-function data layer ----------------------
// Pure functions of the authored rows. Distinct
// plots / channels are first rows per id;
// duplicate rows never contribute.
inline std::vector<const Plot170*> distinct_plots170(
    const Farm170& farm) {
  std::vector<const Plot170*> out;
  std::set<std::string> seen;
  for (const Plot170& plot : farm.plots)
    if (seen.insert(plot.id).second) out.push_back(&plot);
  return out;
}

inline std::vector<const Channel170*> distinct_channels170(
    const Farm170& farm) {
  std::vector<const Channel170*> out;
  std::set<std::string> seen;
  for (const Channel170& channel : farm.channels)
    if (seen.insert(channel.id).second) out.push_back(&channel);
  return out;
}

// Degree of a plot over distinct channels whose
// plots both exist (a dangling channel touches
// nothing). A self-loop counts twice.
inline std::size_t plot_degree170(const Farm170& farm,
                                  const std::string& plot_id) {
  std::set<std::string> plot_ids;
  for (const Plot170* plot : distinct_plots170(farm))
    plot_ids.insert(plot->id);
  std::size_t degree = 0;
  for (const Channel170* channel :
       distinct_channels170(farm)) {
    if (plot_ids.find(channel->from_plot) == plot_ids.end() ||
        plot_ids.find(channel->to_plot) == plot_ids.end())
      continue;
    if (channel->from_plot == plot_id) ++degree;
    if (channel->to_plot == plot_id) ++degree;
  }
  return degree;
}

// Connected components over touched plots (degree
// above zero); isolated plots are their own
// diagnostic and never inflate this count. Zero
// when no channel touches a plot.
inline std::size_t component_count170(
    const Farm170& farm) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> plot_ids;
  for (const Plot170* plot : distinct_plots170(farm))
    plot_ids.insert(plot->id);
  for (const Channel170* channel :
       distinct_channels170(farm)) {
    if (plot_ids.find(channel->from_plot) == plot_ids.end() ||
        plot_ids.find(channel->to_plot) == plot_ids.end())
      continue;
    adjacency[channel->from_plot].push_back(channel->to_plot);
    adjacency[channel->to_plot].push_back(channel->from_plot);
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

inline std::size_t plot_kind_count170(const Farm170& farm,
                                      PlotKind170 kind) {
  std::size_t count = 0;
  for (const Plot170* plot : distinct_plots170(farm))
    if (plot->kind == kind) ++count;
  return count;
}

inline std::size_t channel_kind_count170(
    const Farm170& farm, ChannelKind170 kind) {
  std::size_t count = 0;
  for (const Channel170* channel :
       distinct_channels170(farm))
    if (channel->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_plot_kind_count170(
    const Farm170& farm) {
  std::set<int> seen;
  for (const Plot170* plot : distinct_plots170(farm))
    seen.insert(static_cast<int>(plot->kind));
  return seen.size();
}

inline std::size_t distinct_channel_kind_count170(
    const Farm170& farm) {
  std::set<int> seen;
  for (const Channel170* channel :
       distinct_channels170(farm))
    seen.insert(static_cast<int>(channel->kind));
  return seen.size();
}

inline std::size_t distinct_lining_count170(
    const Farm170& farm) {
  std::set<int> seen;
  for (const Channel170* channel :
       distinct_channels170(farm))
    seen.insert(static_cast<int>(channel->lining));
  return seen.size();
}

inline std::int64_t total_length170(
    const Farm170& farm) {
  std::int64_t total = 0;
  for (const Channel170* channel :
       distinct_channels170(farm))
    total += channel->length_milli_km;
  return total;
}

inline std::int64_t total_channel_flow170(
    const Farm170& farm) {
  std::int64_t total = 0;
  for (const Channel170* channel :
       distinct_channels170(farm))
    total += channel->flow_milli_m3_day;
  return total;
}

inline std::int64_t total_channel_capacity170(
    const Farm170& farm) {
  std::int64_t total = 0;
  for (const Channel170* channel :
       distinct_channels170(farm))
    total += channel->flow_capacity_milli_m3_day;
  return total;
}

// Mean channel pressure rating, milli kPa; zero with
// no channels.
inline std::int64_t mean_pressure_rating170(
    const Farm170& farm) {
  const std::size_t count = distinct_channels170(farm).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Channel170* channel :
       distinct_channels170(farm))
    total += channel->pressure_rating_milli_kpa;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_gate_count170(
    const Farm170& farm) {
  const std::size_t count = distinct_channels170(farm).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Channel170* channel :
       distinct_channels170(farm))
    total += channel->gate_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// Water supply minus crop water use minus water
// losses,
// milli m3 per day; zero is exact authored
// water conservation.
inline std::int64_t water_residual170(
    const Farm170& farm) {
  return farm.water_supply_milli_m3_day -
         farm.crop_water_use_milli_m3_day -
         farm.water_losses_milli_m3_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille170(
    const Farm170& farm) {
  if (farm.daily_water_capacity_milli_m3 <= 0) return 0;
  return farm.daily_water_demand_milli_m3 * 1000 /
         farm.daily_water_capacity_milli_m3;
}

// Authored seepage at the authored flow and seepage
// share, milli m3/day: flow_milli_m3_day *
// seepage_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored seepage is returned so no
// seepage
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_seepage170(const Channel170& channel) {
  if (channel.flow_milli_m3_day < 0 ||
      channel.flow_milli_m3_day > kMaxChannelFlowMilliM3Day170 ||
      channel.seepage_share_milli_permille < 0 ||
      channel.seepage_share_milli_permille >
          kMaxSeepageShareMilliPermille170)
    return channel.seepage_milli_m3_day;
  return channel.flow_milli_m3_day *
         channel.seepage_share_milli_permille / 1000000;
}

// Connectivity index in permille: channel
// richness (20 per distinct channel) plus
// plot-kind breadth (60 per distinct plot kind)
// plus channel-kind breadth (60 per distinct
// channel kind) plus lining breadth (40 per
// distinct lining), capped at 1000, divided by
// the connected-component count (a split farm
// is less connected). Authored arithmetic only,
// not a measured farm index.
inline std::int64_t connectivity_permille170(
    const Farm170& farm) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_channels170(farm).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_plot_kind_count170(farm)) *
          60 +
      static_cast<std::int64_t>(
          distinct_channel_kind_count170(farm)) *
          60 +
      static_cast<std::int64_t>(
          distinct_lining_count170(farm)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count170(farm);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille170(
    const Farm170& farm) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille170(farm) / 2);
  const std::int64_t score =
      connectivity_permille170(farm) - penalty;
  return score < 0 ? 0 : score;
}

// Mean growth stage over distinct crop plots,
// milli stages; zero with no crop plot.
inline std::int64_t mean_growth_stage170(
    const Farm170& farm) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Plot170* plot : distinct_plots170(farm))
    if (plot->kind == PlotKind170::CropPlot) {
      total += plot->growth_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored crop water need over distinct
// crop plots, milli mm/day.
inline std::int64_t total_water_need170(
    const Farm170& farm) {
  std::int64_t total = 0;
  for (const Plot170* plot : distinct_plots170(farm))
    if (plot->kind == PlotKind170::CropPlot)
      total += plot->water_need_milli_mm_day;
  return total;
}

// Mean light need over distinct crop plots,
// milli hours/day; zero with no crop plot.
inline std::int64_t mean_light_need170(
    const Farm170& farm) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Plot170* plot : distinct_plots170(farm))
    if (plot->kind == PlotKind170::CropPlot) {
      total += plot->light_need_milli_hours_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state170(const State170& state) {
  if (!state.authored_only)
    return detail::err170("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxFarms170)
    return detail::err170(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_plots_per_farm < 1 ||
      state.max_plots_per_farm > kMaxPlotsPerFarm170)
    return detail::err170(
        "MaxPlotsInvalid",
        "max_plots_per_farm=" +
            std::to_string(state.max_plots_per_farm));
  if (state.max_channels_per_farm < 1 ||
      state.max_channels_per_farm >
          kMaxChannelsPerFarm170)
    return detail::err170(
        "MaxChannelsInvalid",
        "max_channels_per_farm=" +
            std::to_string(state.max_channels_per_farm));
  if (state.max_total_length_per_farm < 1 ||
      state.max_total_length_per_farm > 4000000000000LL)
    return detail::err170(
        "MaxTotalLengthInvalid",
        "max_total_length_per_farm=" +
            std::to_string(state.max_total_length_per_farm));
  if (state.farms.size() > kMaxFarms170)
    return detail::err170(
        "FarmCountOverCap",
        "count=" + std::to_string(state.farms.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Farm170& farm : state.farms) {
    if (!detail::valid_id170(farm.id, kMaxIdLength170))
      return detail::err170("FarmIdInvalid",
                            "id=" + farm.id);
    if (farm.name.size() > kMaxNameLength170 ||
        !detail::control_free170(farm.name))
      return detail::err170("FarmNameInvalid",
                            "id=" + farm.id);
    if (!wide(farm.irrigation_pressure_milli_kpa) ||
        !wide(farm.cultivated_area_milli_ha) ||
        !wide(farm.annual_rainfall_milli_cm) ||
        !wide(farm.daily_water_demand_milli_m3) ||
        !wide(farm.daily_water_capacity_milli_m3) ||
        !wide(farm.water_supply_milli_m3_day) ||
        !wide(farm.crop_water_use_milli_m3_day) ||
        !wide(farm.water_losses_milli_m3_day) ||
        !wide(farm.recycled_share_milli_permille) ||
        !wide(farm.temperature_milli_c))
      return detail::err170("FarmParameterInvalid",
                            "id=" + farm.id);
    if (farm.plots.size() > kMaxPlotsPerFarm170)
      return detail::err170(
          "PlotCountOverCap",
          "id=" + farm.id +
              ":count=" + std::to_string(farm.plots.size()));
    for (const Plot170& plot : farm.plots) {
      if (!detail::valid_id170(plot.id, kMaxPlotIdLength170))
        return detail::err170(
            "PlotIdInvalid",
            "farm=" + farm.id + ":plot=" + plot.id);
      if (plot.name.size() > kMaxNameLength170 ||
          !detail::control_free170(plot.name))
        return detail::err170(
            "PlotNameInvalid",
            "farm=" + farm.id + ":plot=" + plot.id);
      if (!wide(plot.x_milli_m) || !wide(plot.y_milli_m) ||
          !wide(plot.soil_moisture_milli_permille) ||
          !wide(plot.flow_capacity_milli_m3_day) ||
          !wide(plot.net_flow_milli_m3_day) ||
          !wide(plot.stored_water_milli_m3) ||
          !wide(plot.water_capacity_milli_m3) ||
          !wide(plot.growth_stage_milli) ||
          !wide(plot.water_need_milli_mm_day) ||
          !wide(plot.light_need_milli_hours_day) ||
          !wide(plot.temp_min_milli_c) ||
          !wide(plot.temp_max_milli_c))
        return detail::err170(
            "PlotParameterInvalid",
            "farm=" + farm.id + ":plot=" + plot.id);
    }
    if (farm.channels.size() > kMaxChannelsPerFarm170)
      return detail::err170(
          "ChannelCountOverCap",
          "id=" + farm.id + ":count=" +
              std::to_string(farm.channels.size()));
    for (const Channel170& channel : farm.channels) {
      if (!detail::valid_id170(channel.id, kMaxPlotIdLength170))
        return detail::err170(
            "ChannelIdInvalid",
            "farm=" + farm.id +
                ":channel=" + channel.id);
      if (channel.name.size() > kMaxNameLength170 ||
          !detail::control_free170(channel.name))
        return detail::err170(
            "ChannelNameInvalid",
            "farm=" + farm.id +
                ":channel=" + channel.id);
      if (!detail::valid_id170(channel.from_plot,
                               kMaxPlotIdLength170) ||
          !detail::valid_id170(channel.to_plot,
                               kMaxPlotIdLength170))
        return detail::err170(
            "ChannelPlotInvalid",
            "farm=" + farm.id +
                ":channel=" + channel.id +
                ":from_plot=" + channel.from_plot +
                ":to_plot=" + channel.to_plot);
      if (!wide(channel.length_milli_km) ||
          !wide(channel.gate_count_milli) ||
          !wide(channel.channel_section_milli_m2) ||
          !wide(channel.pressure_rating_milli_kpa) ||
          !wide(channel.seepage_share_milli_permille) ||
          !wide(channel.flow_milli_m3_day) ||
          !wide(channel.flow_capacity_milli_m3_day) ||
          !wide(channel.seepage_milli_m3_day))
        return detail::err170(
            "ChannelParameterInvalid",
            "farm=" + farm.id +
                ":channel=" + channel.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic170 {
  DiagnosticKind170 kind =
      DiagnosticKind170::ParameterOutOfRange;
  std::string entity;     // farm / plot / channel / farms
  std::string subject;    // farm id (or farms)
  std::string reference;  // defect field / plot:field
  std::size_t index = 0;      // farm row
  std::size_t sub_index = 0;  // plot / channel row
  std::string detail;         // full named channel
};

namespace detail {
inline Diagnostic170 make_diagnostic170(
    DiagnosticKind170 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic170 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err170(diagnostic_kind_name170(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain170 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain170> farm_domains170(
    const Farm170& farm) {
  std::vector<ParamDomain170> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain170 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("irrigation_pressure_milli_kpa", farm.irrigation_pressure_milli_kpa,
      kMinIrrigationPressureMilliKpa170, kMaxIrrigationPressureMilliKpa170);
  add("cultivated_area_milli_ha", farm.cultivated_area_milli_ha,
      1, kMaxCultivatedAreaMilliHa170);
  add("annual_rainfall_milli_cm", farm.annual_rainfall_milli_cm,
      0, kMaxAnnualRainfallMilliCm170);
  add("daily_water_demand_milli_m3",
      farm.daily_water_demand_milli_m3, 0,
      kMaxDailyWaterMilliM3170);
  add("daily_water_capacity_milli_m3",
      farm.daily_water_capacity_milli_m3, 0,
      kMaxDailyWaterMilliM3170);
  add("water_supply_milli_m3_day",
      farm.water_supply_milli_m3_day, 0,
      kMaxWaterMilliM3Day170);
  add("crop_water_use_milli_m3_day",
      farm.crop_water_use_milli_m3_day, 0, kMaxWaterMilliM3Day170);
  add("water_losses_milli_m3_day",
      farm.water_losses_milli_m3_day, 0,
      kMaxWaterMilliM3Day170);
  add("recycled_share_milli_permille",
      farm.recycled_share_milli_permille, 0,
      kMaxRecycledShareMilliPermille170);
  add("temperature_milli_c", farm.temperature_milli_c,
      kMinTemperatureMilliC170, kMaxTemperatureMilliC170);
  return domains;
}
inline std::vector<ParamDomain170> plot_domains170(
    const Plot170& plot) {
  std::vector<ParamDomain170> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain170 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", plot.x_milli_m, -kMaxCoordinateMilliM170,
      kMaxCoordinateMilliM170);
  add("y_milli_m", plot.y_milli_m, -kMaxCoordinateMilliM170,
      kMaxCoordinateMilliM170);
  add("soil_moisture_milli_permille",
      plot.soil_moisture_milli_permille,
      kMinSoilMoistureMilliPermille170,
      kMaxSoilMoistureMilliPermille170);
  add("flow_capacity_milli_m3_day", plot.flow_capacity_milli_m3_day,
      0, kMaxPlotFlowCapacityMilliM3Day170);
  add("net_flow_milli_m3_day", plot.net_flow_milli_m3_day,
      -kMaxNetFlowMilliM3Day170, kMaxNetFlowMilliM3Day170);
  add("stored_water_milli_m3", plot.stored_water_milli_m3,
      0, kMaxStoredWaterMilliM3170);
  add("water_capacity_milli_m3",
      plot.water_capacity_milli_m3, 0,
      kMaxStoredWaterMilliM3170);
  add("growth_stage_milli", plot.growth_stage_milli, 0,
      kMaxGrowthStageMilli170);
  add("water_need_milli_mm_day",
      plot.water_need_milli_mm_day, 0,
      kMaxWaterNeedMilliMmDay170);
  add("light_need_milli_hours_day",
      plot.light_need_milli_hours_day, 0,
      kMaxLightNeedMilliHoursDay170);
  add("temp_min_milli_c", plot.temp_min_milli_c,
      kMinTemperatureMilliC170, kMaxTemperatureMilliC170);
  add("temp_max_milli_c", plot.temp_max_milli_c,
      kMinTemperatureMilliC170, kMaxTemperatureMilliC170);
  return domains;
}
inline std::vector<ParamDomain170> channel_domains170(
    const Channel170& channel) {
  std::vector<ParamDomain170> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain170 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", channel.length_milli_km, 1,
      kMaxLengthMilliKm170);
  add("gate_count_milli", channel.gate_count_milli,
      kMinGateCountMilli170, kMaxGateCountMilli170);
  add("channel_section_milli_m2", channel.channel_section_milli_m2, kMinChannelSectionMilliM2170,
      kMaxChannelSectionMilliM2170);
  add("pressure_rating_milli_kpa", channel.pressure_rating_milli_kpa, 0,
      kMaxPressureRatingMilliKpa170);
  add("seepage_share_milli_permille",
      channel.seepage_share_milli_permille, 0,
      kMaxSeepageShareMilliPermille170);
  add("flow_milli_m3_day", channel.flow_milli_m3_day, 0,
      kMaxChannelFlowMilliM3Day170);
  add("flow_capacity_milli_m3_day",
      channel.flow_capacity_milli_m3_day, 0,
      kMaxChannelFlowMilliM3Day170);
  add("seepage_milli_m3_day", channel.seepage_milli_m3_day, 0,
      kMaxSeepageMilliM3Day170);
  return domains;
}
// First farm_kind rule the farm breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string farm_kind_conflict170(
    const Farm170& farm, std::string* field) {
  const FarmKindRange170 range =
      farm_kind_range170(farm.kind);
  const auto check = [field](const char* name,
                             std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) -> std::string {
    if (value >= lo && value <= hi) return "";
    *field = name;
    return std::string(name) + "=" + std::to_string(value) +
           ":farm_kind_range=" + std::to_string(lo) + ".." +
           std::to_string(hi);
  };
  std::string conflict = check("cultivated_area_milli_ha",
                               farm.cultivated_area_milli_ha,
                               range.area_lo, range.area_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("annual_rainfall_milli_cm",
                   farm.annual_rainfall_milli_cm, range.rainfall_lo,
                   range.rainfall_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("recycled_share_milli_permille",
                   farm.recycled_share_milli_permille,
                   range.recycled_lo, range.recycled_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("irrigation_pressure_milli_kpa",
                   farm.irrigation_pressure_milli_kpa,
                   range.pressure_lo, range.pressure_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("temperature_milli_c",
                   farm.temperature_milli_c,
                   range.temperature_lo, range.temperature_hi);
  if (!conflict.empty()) return conflict;
  field->clear();
  return "";
}
// First topology contradiction of a channel in its
// farm; empty when it agrees. Heal fixes every
// broken rule of the channel at once. End plot kinds
// are only judged when both plots exist (a
// dangling plot is its own diagnostic).
inline std::string channel_conflict170(
    const Farm170& farm, const Channel170& channel,
    std::string* field) {
  const auto conflict = [field](const char* name,
                                const std::string& extra) {
    *field = name;
    return extra;
  };
  if (channel.from_plot == channel.to_plot)
    return conflict("to_plot",
                    "from_plot=" + channel.from_plot +
                        ":to_plot=" + channel.to_plot +
                        ":expected=distinct_plots");
  if (channel.kind == ChannelKind170::Lateral &&
      farm.kind != FarmKind170::Rainfed &&
      farm.kind != FarmKind170::Hydroponic &&
      farm.kind != FarmKind170::Allotment &&
      farm.kind != FarmKind170::Orchard)
    return conflict(
        "kind",
        std::string("kind=lateral:farm_kind=") +
            farm_kind_name170(farm.kind) +
            ":expected=rainfed_or_hydroponic_or_"
            "allotment_or_orchard");
  if (channel.lining == Lining170::DripLine &&
      farm.kind != FarmKind170::Greenhouse &&
      farm.kind != FarmKind170::Hydroponic &&
      farm.kind != FarmKind170::Allotment)
    return conflict(
        "lining",
        std::string("lining=drip_line:farm_kind=") +
            farm_kind_name170(farm.kind) +
            ":expected=greenhouse_or_hydroponic_or_"
            "allotment");
  if (farm.kind == FarmKind170::Greenhouse &&
      channel.lining != Lining170::DripLine)
    return conflict(
        "lining",
        std::string("lining=") +
            lining_name170(channel.lining) +
            ":farm_kind=greenhouse:expected=drip_line");
  if (farm.kind == FarmKind170::Pasture &&
      channel.pressure_rating_milli_kpa >
          kMaxPasturePressureRatingMilliKpa170)
    return conflict(
        "pressure_rating_milli_kpa",
        "farm_kind=pasture:pressure_rating_milli_kpa=" +
            std::to_string(channel.pressure_rating_milli_kpa) +
            ":expected<=" +
            std::to_string(kMaxPasturePressureRatingMilliKpa170));
  if (farm.kind == FarmKind170::Paddy &&
      channel.pressure_rating_milli_kpa >
          kMaxPaddyPressureRatingMilliKpa170)
    return conflict(
        "pressure_rating_milli_kpa",
        "farm_kind=paddy:pressure_rating_milli_kpa=" +
            std::to_string(channel.pressure_rating_milli_kpa) +
            ":expected<=" +
            std::to_string(kMaxPaddyPressureRatingMilliKpa170));
  if (farm.kind == FarmKind170::Greenhouse &&
      channel.seepage_share_milli_permille >
          kMaxGreenhouseSeepageShareMilliPermille170)
    return conflict(
        "seepage_share_milli_permille",
        "farm_kind=greenhouse:seepage_share_milli_permille=" +
            std::to_string(channel.seepage_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxGreenhouseSeepageShareMilliPermille170));
  if (channel.pressure_rating_milli_kpa >= 0 &&
      channel.pressure_rating_milli_kpa <
          farm.irrigation_pressure_milli_kpa &&
      farm.irrigation_pressure_milli_kpa >=
          kMinIrrigationPressureMilliKpa170 &&
      farm.irrigation_pressure_milli_kpa <=
          kMaxIrrigationPressureMilliKpa170)
    return conflict(
        "pressure_rating_milli_kpa",
        "pressure_rating_milli_kpa=" +
            std::to_string(channel.pressure_rating_milli_kpa) +
            ":irrigation_pressure_milli_kpa=" +
            std::to_string(farm.irrigation_pressure_milli_kpa) +
            ":expected=rating_at_least_nominal");
  if (channel.gate_count_milli % 1000 != 0)
    return conflict(
        "gate_count_milli",
        "gate_count_milli=" +
            std::to_string(channel.gate_count_milli) +
            ":expected=whole_gates");
  const Plot170* from = farm.find_plot(channel.from_plot);
  const Plot170* to = farm.find_plot(channel.to_plot);
  if (from != nullptr && to != nullptr) {
    if (channel.kind == ChannelKind170::SluiceLink &&
        from->kind != PlotKind170::Sluice &&
        to->kind != PlotKind170::Sluice)
      return conflict(
          "kind",
          "kind=sluice_link:from_kind=" +
              std::string(plot_kind_name170(from->kind)) +
              ":to_kind=" + plot_kind_name170(to->kind) +
              ":expected=sluice_plot_at_an_end");
    if (channel.kind == ChannelKind170::BuriedPipe &&
        from->kind != PlotKind170::Pump &&
        from->kind != PlotKind170::DistributionHub &&
        to->kind != PlotKind170::Pump &&
        to->kind != PlotKind170::DistributionHub)
      return conflict(
          "kind",
          "kind=buried_pipe:from_kind=" +
              std::string(plot_kind_name170(from->kind)) +
              ":to_kind=" + plot_kind_name170(to->kind) +
              ":expected=pump_or_distribution_hub_plot_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored seepage disagrees with flow times
// seepage share; empty when it agrees within ten
// percent plus 1000 milli m3/day.
inline std::string seepage_conflict170(
    const Channel170& channel, std::string* field) {
  const std::int64_t expected =
      expected_seepage170(channel);
  const std::int64_t tolerance =
      1000 + (expected > 0 ? expected / 10 : 0);
  const std::int64_t delta =
      channel.seepage_milli_m3_day > expected
          ? channel.seepage_milli_m3_day - expected
          : expected - channel.seepage_milli_m3_day;
  if (delta <= tolerance) {
    field->clear();
    return "";
  }
  *field = "seepage_milli_m3_day";
  return "seepage_milli_m3_day=" +
         std::to_string(channel.seepage_milli_m3_day) +
         ":load_times_loss_share=" +
         std::to_string(expected) +
         ":tolerance=" + std::to_string(tolerance);
}
inline std::string channel_signature170(
    const Channel170& channel) {
  const std::string low = channel.from_plot < channel.to_plot
                              ? channel.from_plot
                              : channel.to_plot;
  const std::string high = channel.from_plot < channel.to_plot
                               ? channel.to_plot
                               : channel.from_plot;
  return low + "|" + high + "|" +
         channel_kind_name170(channel.kind) + "|" +
         lining_name170(channel.lining) + "|" +
         std::to_string(channel.length_milli_km) + "|" +
         std::to_string(channel.gate_count_milli) + "|" +
         std::to_string(channel.channel_section_milli_m2) + "|" +
         std::to_string(channel.pressure_rating_milli_kpa) + "|" +
         std::to_string(channel.seepage_share_milli_permille) + "|" +
         std::to_string(channel.flow_milli_m3_day) + "|" +
         std::to_string(channel.flow_capacity_milli_m3_day) + "|" +
         std::to_string(channel.seepage_milli_m3_day);
}
}  // namespace detail

inline std::vector<Diagnostic170> diagnostics170(
    const State170& state) {
  std::vector<Diagnostic170> out;
  if (state.farms.size() > state.capacity) {
    out.push_back(detail::make_diagnostic170(
        DiagnosticKind170::CapacityExceeded, "farms",
        "farms", "capacity", state.farms.size(), 0,
        "farms=" + std::to_string(state.farms.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_farms;
  for (std::size_t i = 0; i < state.farms.size(); ++i) {
    const Farm170& farm = state.farms[i];
    if (!seen_farms.insert(farm.id).second) {
      out.push_back(detail::make_diagnostic170(
          DiagnosticKind170::DuplicateFarmId, "farm",
          farm.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank170(farm.name)) {
      out.push_back(detail::make_diagnostic170(
          DiagnosticKind170::EmptyFarmName, "farm",
          farm.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain170& domain :
         detail::farm_domains170(farm)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic170(
          DiagnosticKind170::ParameterOutOfRange, "farm",
          farm.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::farm_kind_conflict170(farm, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic170(
          DiagnosticKind170::FarmKindConflict, "farm",
          farm.id, conflict_field, i, 0,
          std::string("farm_kind=") +
              farm_kind_name170(farm.kind) + ":" +
              conflict));
    }
    if (water_residual170(farm) != 0) {
      out.push_back(detail::make_diagnostic170(
          DiagnosticKind170::WaterImbalance, "farm",
          farm.id, "water_supply_milli_m3_day", i, 0,
          "water_supply_milli_m3_day=" +
              std::to_string(farm.water_supply_milli_m3_day) +
              ":crop_water_use_milli_m3_day=" +
              std::to_string(farm.crop_water_use_milli_m3_day) +
              ":water_losses_milli_m3_day=" +
              std::to_string(
                  farm.water_losses_milli_m3_day) +
              ":residual=" +
              std::to_string(water_residual170(farm)) +
              ":expected=supply_equals_crop_use_plus_losses"));
    }
    if (farm.daily_water_demand_milli_m3 >
        farm.daily_water_capacity_milli_m3) {
      out.push_back(detail::make_diagnostic170(
          DiagnosticKind170::CapacityExceeded, "farm",
          farm.id, "daily_water_capacity_milli_m3", i, 0,
          "daily_water_demand_milli_m3=" +
              std::to_string(
                  farm.daily_water_demand_milli_m3) +
              ":daily_water_capacity_milli_m3=" +
              std::to_string(
                  farm.daily_water_capacity_milli_m3)));
    }
    // Plot table.
    std::set<std::string> plot_ids;
    for (const Plot170& plot : farm.plots)
      plot_ids.insert(plot.id);
    std::set<std::string> seen_plots;
    for (std::size_t s = 0; s < farm.plots.size(); ++s) {
      const Plot170& plot = farm.plots[s];
      if (!seen_plots.insert(plot.id).second) {
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::DuplicatePlotId, "plot",
            farm.id, plot.id + ":id", i, s,
            "plot=" + plot.id + ":row=" + std::to_string(s)));
        continue;  // duplicate plots not re-diagnosed
      }
      for (const detail::ParamDomain170& domain :
           detail::plot_domains170(plot)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::ParameterOutOfRange, "plot",
            farm.id, plot.id + ":" + domain.field, i, s,
            "plot=" + plot.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = plot_degree170(farm, plot.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::IsolatedPlot, "plot", farm.id,
            plot.id + ":degree", i, s,
            "plot=" + plot.id + ":kind=" +
                plot_kind_name170(plot.kind) +
                ":degree=0:expected=channel_touches_plot"));
      } else if (plot.kind == PlotKind170::FlowMeter &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::TopologyConflict, "plot",
            farm.id, plot.id + ":kind", i, s,
            "plot=" + plot.id + ":kind=flow_meter:degree=" +
                std::to_string(degree) +
                ":expected=flow_meter_degree_one"));
      } else if (plot.kind == PlotKind170::Junction &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::TopologyConflict, "plot",
            farm.id, plot.id + ":kind", i, s,
            "plot=" + plot.id + ":kind=junction:degree=" +
                std::to_string(degree) +
                ":expected=junction_degree_at_least_two"));
      }
      // Net flow sign must agree with the plot kind:
      // water_source >= 0, crop_plot <= 0, passive
      // exactly 0, reservoir either (filling
      // negative, release positive).
      const bool passive =
          plot.kind != PlotKind170::WaterSource &&
          plot.kind != PlotKind170::CropPlot &&
          plot.kind != PlotKind170::Reservoir;
      if ((plot.kind == PlotKind170::WaterSource &&
           plot.net_flow_milli_m3_day < 0) ||
          (plot.kind == PlotKind170::CropPlot &&
           plot.net_flow_milli_m3_day > 0) ||
          (passive && plot.net_flow_milli_m3_day != 0)) {
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::TopologyConflict, "plot",
            farm.id, plot.id + ":net_flow_milli_m3_day", i, s,
            "plot=" + plot.id + ":kind=" +
                plot_kind_name170(plot.kind) +
                ":net_flow_milli_m3_day=" +
                std::to_string(plot.net_flow_milli_m3_day) +
                ":expected=net_flow_sign_matches_kind"));
      }
      if (plot.net_flow_milli_m3_day >
              plot.flow_capacity_milli_m3_day ||
          plot.net_flow_milli_m3_day <
              -plot.flow_capacity_milli_m3_day) {
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::CapacityExceeded, "plot",
            farm.id, plot.id + ":flow_capacity_milli_m3_day",
            i, s,
            "plot=" + plot.id + ":net_flow_milli_m3_day=" +
                std::to_string(plot.net_flow_milli_m3_day) +
                ":flow_capacity_milli_m3_day=" +
                std::to_string(plot.flow_capacity_milli_m3_day)));
      }
      if (plot.kind != PlotKind170::Reservoir &&
          (plot.stored_water_milli_m3 != 0 ||
           plot.water_capacity_milli_m3 != 0)) {
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::TopologyConflict, "plot",
            farm.id, plot.id + ":stored_water_milli_m3",
            i, s,
            "plot=" + plot.id + ":kind=" +
                plot_kind_name170(plot.kind) +
                ":stored_water_milli_m3=" +
                std::to_string(plot.stored_water_milli_m3) +
                ":water_capacity_milli_m3=" +
                std::to_string(
                    plot.water_capacity_milli_m3) +
                ":expected=reservoir_plot_only"));
      }
      if (plot.kind == PlotKind170::Reservoir &&
          plot.net_flow_milli_m3_day != 0 &&
          plot.water_capacity_milli_m3 == 0) {
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::TopologyConflict, "plot",
            farm.id, plot.id + ":water_capacity_milli_m3",
            i, s,
            "plot=" + plot.id +
                ":kind=reservoir:net_flow_milli_m3_day=" +
                std::to_string(plot.net_flow_milli_m3_day) +
                ":water_capacity_milli_m3=0"
                ":expected=water_capacity_for_net_flow"));
      }
      if (plot.stored_water_milli_m3 >
          plot.water_capacity_milli_m3) {
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::CapacityExceeded, "plot",
            farm.id, plot.id + ":water_capacity_milli_m3",
            i, s,
            "plot=" + plot.id +
                ":stored_water_milli_m3=" +
                std::to_string(plot.stored_water_milli_m3) +
                ":water_capacity_milli_m3=" +
                std::to_string(
                    plot.water_capacity_milli_m3)));
      }
      // Crop definition agreement, drought,
      // waterlogging and temperature window.
      const bool crop_plot =
          plot.kind == PlotKind170::CropPlot;
      if ((crop_plot && plot.crop == Crop170::Fallow) ||
          (!crop_plot && plot.crop != Crop170::Fallow) ||
          (crop_plot &&
           (plot.growth_stage_milli < 1000 ||
            plot.water_need_milli_mm_day <= 0 ||
            plot.light_need_milli_hours_day <= 0)) ||
          (!crop_plot &&
           (plot.growth_stage_milli != 0 ||
            plot.water_need_milli_mm_day != 0 ||
            plot.light_need_milli_hours_day != 0))) {
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::TopologyConflict, "plot",
            farm.id, plot.id + ":crop", i, s,
            "plot=" + plot.id + ":kind=" +
                plot_kind_name170(plot.kind) +
                ":crop=" + crop_name170(plot.crop) +
                ":growth_stage_milli=" +
                std::to_string(plot.growth_stage_milli) +
                ":water_need_milli_mm_day=" +
                std::to_string(
                    plot.water_need_milli_mm_day) +
                ":light_need_milli_hours_day=" +
                std::to_string(
                    plot.light_need_milli_hours_day) +
                ":expected=crop_definition_matches_kind"));
      }
      if (crop_plot && plot.crop != Crop170::Fallow &&
          plot.water_need_milli_mm_day > 0 &&
          plot.soil_moisture_milli_permille <
              plot.water_need_milli_mm_day *
                  kDroughtMoisturePerWaterNeed170) {
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::DroughtRisk, "plot", farm.id,
            plot.id + ":soil_moisture_milli_permille", i, s,
            "plot=" + plot.id +
                ":crop=" + crop_name170(plot.crop) +
                ":soil_moisture_milli_permille=" +
                std::to_string(
                    plot.soil_moisture_milli_permille) +
                ":water_need_milli_mm_day=" +
                std::to_string(
                    plot.water_need_milli_mm_day) +
                ":expected=moisture_at_least_twenty_per_"
                "water_need"));
      }
      if (crop_plot && plot.crop != Crop170::Fallow &&
          plot.crop != Crop170::Rice &&
          farm.kind != FarmKind170::Paddy &&
          plot.soil_moisture_milli_permille >
              kWaterloggingMoistureMilliPermille170) {
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::Waterlogging, "plot", farm.id,
            plot.id + ":soil_moisture_milli_permille", i, s,
            "plot=" + plot.id +
                ":crop=" + crop_name170(plot.crop) +
                ":soil_moisture_milli_permille=" +
                std::to_string(
                    plot.soil_moisture_milli_permille) +
                ":expected=moisture_at_most_900000"));
      }
      if (plot.temp_min_milli_c > plot.temp_max_milli_c ||
          (crop_plot && plot.crop != Crop170::Fallow &&
           (farm.temperature_milli_c <
                plot.temp_min_milli_c ||
            farm.temperature_milli_c >
                plot.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::TemperatureConflict, "plot",
            farm.id, plot.id + ":temp_min_milli_c", i, s,
            "plot=" + plot.id +
                ":crop=" + crop_name170(plot.crop) +
                ":temp_min_milli_c=" +
                std::to_string(plot.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(plot.temp_max_milli_c) +
                ":farm_temperature_milli_c=" +
                std::to_string(farm.temperature_milli_c) +
                ":expected=ambient_inside_crop_window"));
      }
    }
    // Channel table.
    std::set<std::string> seen_channels;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < farm.channels.size(); ++s) {
      const Channel170& channel = farm.channels[s];
      if (!seen_channels.insert(channel.id).second) {
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::DuplicateChannel, "channel",
            farm.id, channel.id + ":id", i, s,
            "channel=" + channel.id +
                ":row=" + std::to_string(s) +
                ":duplicate_channel_id"));
        continue;  // duplicate channels not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::channel_signature170(channel))
               .second) {
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::DuplicateChannel, "channel",
            farm.id, channel.id + ":signature", i, s,
            "channel=" + channel.id + ":from_plot=" +
                channel.from_plot + ":to_plot=" +
                channel.to_plot + ":duplicate_signature"));
      }
      for (const detail::ParamDomain170& domain :
           detail::channel_domains170(channel)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::ParameterOutOfRange, "channel",
            farm.id, channel.id + ":" + domain.field, i, s,
            "channel=" + channel.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string channel_field;
      const std::string channel_conflict =
          detail::channel_conflict170(farm, channel,
                                      &channel_field);
      if (!channel_conflict.empty()) {
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::TopologyConflict, "channel",
            farm.id, channel.id + ":" + channel_field, i, s,
            "channel=" + channel.id + ":" + channel_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::seepage_conflict170(channel,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::SeepageConflict, "channel",
            farm.id, channel.id + ":" + loss_field, i, s,
            "channel=" + channel.id + ":" + loss));
      }
      if (channel.flow_milli_m3_day >
          channel.flow_capacity_milli_m3_day) {
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::CapacityExceeded, "channel",
            farm.id,
            channel.id + ":flow_capacity_milli_m3_day", i, s,
            "channel=" + channel.id +
                ":flow_milli_m3_day=" +
                std::to_string(channel.flow_milli_m3_day) +
                ":flow_capacity_milli_m3_day=" +
                std::to_string(
                    channel.flow_capacity_milli_m3_day)));
      }
      const bool from_missing =
          plot_ids.find(channel.from_plot) == plot_ids.end();
      const bool to_missing =
          plot_ids.find(channel.to_plot) == plot_ids.end();
      if (from_missing || to_missing) {
        out.push_back(detail::make_diagnostic170(
            DiagnosticKind170::DanglingPlot, "channel",
            farm.id,
            channel.id + ":" +
                (from_missing ? "from_plot" : "to_plot"),
            i, s,
            "channel=" + channel.id +
                ":from_plot=" + channel.from_plot +
                ":to_plot=" + channel.to_plot +
                ":expected=plot_id_in_farm"));
      }
    }
    const std::size_t components = component_count170(farm);
    if (components > 1) {
      out.push_back(detail::make_diagnostic170(
          DiagnosticKind170::DisconnectedComponent, "farm",
          farm.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (farm.plots.size() > state.max_plots_per_farm) {
      out.push_back(detail::make_diagnostic170(
          DiagnosticKind170::CapacityExceeded, "farm",
          farm.id, "plots", i, farm.plots.size(),
          "plots=" + std::to_string(farm.plots.size()) +
              ":max_plots_per_farm=" +
              std::to_string(state.max_plots_per_farm)));
    }
    if (farm.channels.size() >
        state.max_channels_per_farm) {
      out.push_back(detail::make_diagnostic170(
          DiagnosticKind170::CapacityExceeded, "farm",
          farm.id, "channels", i, farm.channels.size(),
          "channels=" +
              std::to_string(farm.channels.size()) +
              ":max_channels_per_farm=" +
              std::to_string(state.max_channels_per_farm)));
    }
    const std::int64_t total = total_length170(farm);
    if (total > state.max_total_length_per_farm) {
      out.push_back(detail::make_diagnostic170(
          DiagnosticKind170::CapacityExceeded, "farm",
          farm.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_farm=" +
              std::to_string(state.max_total_length_per_farm)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count170(const State170& state) {
  return diagnostics170(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, farm_kind conflict, flow imbalance, any
// plot or channel defect, dangling plot,
// isolated plot, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason170(
    const State170& state, const std::string& farm_id) {
  std::size_t rows = 0;
  for (const Farm170& row : state.farms)
    if (row.id == farm_id) ++rows;
  if (rows > 1) return "DuplicateFarmId";
  for (const Diagnostic170& diagnostic :
       diagnostics170(state)) {
    if (diagnostic.subject != farm_id) continue;
    if (diagnostic.kind == DiagnosticKind170::EmptyFarmName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind170::DuplicateFarmId)
      continue;
    return diagnostic_kind_name170(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct FarmEvaluation170 {
  std::string farm_id;
  bool known = false;
  bool withheld = true;
  FarmKind170 kind = FarmKind170::Rainfed;
  std::size_t plot_count = 0;     // distinct plots
  std::size_t channel_count = 0;  // distinct channels
  std::size_t component_count = 0;
  std::size_t junction_count = 0;
  std::size_t water_source_count = 0;
  std::size_t crop_plot_count = 0;
  std::size_t reservoir_count = 0;
  std::int64_t total_net_flow_milli_m3_day = 0;
  std::int64_t total_stored_water_milli_m3 = 0;
  std::int64_t total_water_capacity_milli_m3 = 0;
  std::int64_t reservoir_fill_permille = 0;
  std::int64_t mean_growth_stage_milli = 0;
  std::int64_t total_water_need_milli_mm_day = 0;
  std::int64_t mean_light_need_milli_hours_day = 0;
  std::size_t distinct_plot_kind_count = 0;
  std::size_t distinct_channel_kind_count = 0;
  std::size_t distinct_lining_count = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_channel_flow_milli_m3_day = 0;
  std::int64_t total_channel_flow_capacity_milli_m3_day = 0;
  std::int64_t mean_pressure_rating_milli_kpa = 0;
  std::int64_t mean_gate_count_milli = 0;
  std::int64_t water_residual_milli_m3_day = 0;
  std::int64_t demand_ratio_permille = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t health_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline FarmEvaluation170 evaluate_farm170(
    const State170& state, const std::string& farm_id) {
  FarmEvaluation170 evaluation;
  evaluation.farm_id = farm_id;
  const Farm170* farm = state.find_farm(farm_id);
  if (farm == nullptr) {
    evaluation.status = detail::err170(
        "EvaluationWithheld",
        "farm=" + farm_id + ":reason=UnknownFarm");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = farm->kind;
  evaluation.plot_count = distinct_plots170(*farm).size();
  evaluation.channel_count =
      distinct_channels170(*farm).size();
  evaluation.component_count = component_count170(*farm);
  evaluation.junction_count =
      plot_kind_count170(*farm, PlotKind170::Junction);
  evaluation.water_source_count =
      plot_kind_count170(*farm, PlotKind170::WaterSource);
  evaluation.crop_plot_count =
      plot_kind_count170(*farm, PlotKind170::CropPlot);
  evaluation.reservoir_count =
      plot_kind_count170(*farm, PlotKind170::Reservoir);
  for (const Plot170* plot : distinct_plots170(*farm)) {
    evaluation.total_net_flow_milli_m3_day +=
        plot->net_flow_milli_m3_day;
    evaluation.total_stored_water_milli_m3 +=
        plot->stored_water_milli_m3;
    evaluation.total_water_capacity_milli_m3 +=
        plot->water_capacity_milli_m3;
  }
  if (evaluation.total_water_capacity_milli_m3 > 0)
    evaluation.reservoir_fill_permille =
        evaluation.total_stored_water_milli_m3 * 1000 /
        evaluation.total_water_capacity_milli_m3;
  evaluation.mean_growth_stage_milli =
      mean_growth_stage170(*farm);
  evaluation.total_water_need_milli_mm_day =
      total_water_need170(*farm);
  evaluation.mean_light_need_milli_hours_day =
      mean_light_need170(*farm);
  evaluation.distinct_plot_kind_count =
      distinct_plot_kind_count170(*farm);
  evaluation.distinct_channel_kind_count =
      distinct_channel_kind_count170(*farm);
  evaluation.distinct_lining_count =
      distinct_lining_count170(*farm);
  evaluation.total_length_milli_km = total_length170(*farm);
  evaluation.total_channel_flow_milli_m3_day =
      total_channel_flow170(*farm);
  evaluation.total_channel_flow_capacity_milli_m3_day =
      total_channel_capacity170(*farm);
  evaluation.mean_pressure_rating_milli_kpa =
      mean_pressure_rating170(*farm);
  evaluation.mean_gate_count_milli =
      mean_gate_count170(*farm);
  evaluation.water_residual_milli_m3_day =
      water_residual170(*farm);
  evaluation.demand_ratio_permille =
      demand_ratio_permille170(*farm);
  evaluation.connectivity_permille =
      connectivity_permille170(*farm);
  evaluation.health_permille = health_permille170(*farm);
  const std::string reason =
      detail::withheld_reason170(state, farm_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err170(
        "EvaluationWithheld",
        "farm=" + farm_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct FarmRow170 {
  std::string farm_id;
  std::string name;
  std::string kind;
  std::int64_t cultivated_area_milli_ha = 0;
  std::int64_t annual_rainfall_milli_cm = 0;
  std::int64_t daily_water_demand_milli_m3 = 0;
  std::size_t plot_count = 0;
  std::size_t channel_count = 0;
  std::size_t crop_plot_count = 0;
  std::int64_t mean_growth_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<FarmRow170> farm_rows170(
    const State170& state) {
  const std::vector<Diagnostic170> diagnostics =
      diagnostics170(state);
  std::vector<FarmRow170> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.farms.size(); ++i) {
    const Farm170& farm = state.farms[i];
    FarmRow170 row;
    row.farm_id = farm.id;
    row.name = farm.name;
    row.kind = farm_kind_name170(farm.kind);
    row.cultivated_area_milli_ha = farm.cultivated_area_milli_ha;
    row.annual_rainfall_milli_cm = farm.annual_rainfall_milli_cm;
    row.daily_water_demand_milli_m3 =
        farm.daily_water_demand_milli_m3;
    row.plot_count = distinct_plots170(farm).size();
    row.channel_count = distinct_channels170(farm).size();
    row.crop_plot_count =
        plot_kind_count170(farm, PlotKind170::CropPlot);
    row.mean_growth_stage_milli =
        mean_growth_stage170(farm);
    row.connectivity_permille =
        connectivity_permille170(farm);
    row.demand_ratio_permille =
        demand_ratio_permille170(farm);
    row.status = "ok";
    for (const Diagnostic170& diagnostic : diagnostics) {
      if (diagnostic.subject == farm.id &&
          diagnostic.index == i &&
          diagnostic.entity != "farms") {
        row.status = diagnostic_kind_name170(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(farm.id).second && row.status == "ok")
      row.status = "DuplicateFarmId";
    rows.push_back(row);
  }
  return rows;
}

struct ChannelRow170 {
  std::string farm_id;
  std::string channel_id;
  std::string kind;
  std::string lining;
  std::string from_plot;
  std::string to_plot;
  std::int64_t length_milli_km = 0;
  std::int64_t pressure_rating_milli_kpa = 0;
  std::int64_t flow_milli_m3_day = 0;
  std::string status;
};

inline std::vector<ChannelRow170> channel_rows170(
    const State170& state) {
  const std::vector<Diagnostic170> diagnostics =
      diagnostics170(state);
  std::vector<ChannelRow170> rows;
  std::set<std::string> seen_farms;
  for (std::size_t i = 0; i < state.farms.size(); ++i) {
    const Farm170& farm = state.farms[i];
    const bool duplicate_farm =
        !seen_farms.insert(farm.id).second;
    for (std::size_t s = 0; s < farm.channels.size(); ++s) {
      const Channel170& channel = farm.channels[s];
      ChannelRow170 row;
      row.farm_id = farm.id;
      row.channel_id = channel.id;
      row.kind = channel_kind_name170(channel.kind);
      row.lining = lining_name170(channel.lining);
      row.from_plot = channel.from_plot;
      row.to_plot = channel.to_plot;
      row.length_milli_km = channel.length_milli_km;
      row.pressure_rating_milli_kpa = channel.pressure_rating_milli_kpa;
      row.flow_milli_m3_day = channel.flow_milli_m3_day;
      row.status = duplicate_farm ? "DuplicateFarmId"
                                     : "ok";
      if (!duplicate_farm) {
        for (const Diagnostic170& diagnostic : diagnostics) {
          if (diagnostic.entity == "channel" &&
              diagnostic.subject == farm.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name170(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct PlotRow170 {
  std::string farm_id;
  std::string plot_id;
  std::string kind;
  std::string crop;
  std::int64_t growth_stage_milli = 0;
  std::int64_t soil_moisture_milli_permille = 0;
  std::int64_t water_need_milli_mm_day = 0;
  std::int64_t light_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<PlotRow170> plot_rows170(
    const State170& state) {
  const std::vector<Diagnostic170> diagnostics =
      diagnostics170(state);
  std::vector<PlotRow170> rows;
  std::set<std::string> seen_farms;
  for (std::size_t i = 0; i < state.farms.size(); ++i) {
    const Farm170& farm = state.farms[i];
    const bool duplicate_farm =
        !seen_farms.insert(farm.id).second;
    for (std::size_t s = 0; s < farm.plots.size(); ++s) {
      const Plot170& plot = farm.plots[s];
      PlotRow170 row;
      row.farm_id = farm.id;
      row.plot_id = plot.id;
      row.kind = plot_kind_name170(plot.kind);
      row.crop = crop_name170(plot.crop);
      row.growth_stage_milli = plot.growth_stage_milli;
      row.soil_moisture_milli_permille =
          plot.soil_moisture_milli_permille;
      row.water_need_milli_mm_day =
          plot.water_need_milli_mm_day;
      row.light_need_milli_hours_day =
          plot.light_need_milli_hours_day;
      row.temp_min_milli_c = plot.temp_min_milli_c;
      row.temp_max_milli_c = plot.temp_max_milli_c;
      row.status = duplicate_farm ? "DuplicateFarmId"
                                     : "ok";
      if (!duplicate_farm) {
        for (const Diagnostic170& diagnostic : diagnostics) {
          if (diagnostic.entity == "plot" &&
              diagnostic.subject == farm.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name170(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary170 {
  std::size_t farm_count = 0;
  std::size_t distinct_farm_count = 0;
  std::size_t plot_count = 0;     // distinct farms/plots
  std::size_t channel_count = 0;  // distinct channels
  // Known contributions of distinct farms (a
  // withheld farm still contributes its authored
  // numbers here, as in road167; the per-farm
  // evaluation is what withholds).
  std::int64_t total_daily_water_demand_milli_m3 = 0;
  std::int64_t mean_daily_water_demand_milli_m3 = 0;
  std::int64_t total_cultivated_area_milli_ha = 0;
  std::int64_t mean_cultivated_area_milli_ha = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_crop_water_use_milli_m3_day = 0;
  std::int64_t total_water_supply_milli_m3_day = 0;
  std::int64_t total_water_losses_milli_m3_day = 0;
  std::int64_t total_stored_water_milli_m3 = 0;
  std::int64_t total_water_capacity_milli_m3 = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t crop_plot_count = 0;
  std::int64_t mean_growth_stage_milli = 0;
  std::int64_t total_water_need_milli_mm_day = 0;
  std::size_t withheld_farm_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t farm_diag_count = 0;
  std::size_t plot_diag_count = 0;
  std::size_t channel_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary170 summary170(const State170& state) {
  Summary170 summary;
  summary.farm_count = state.farms.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t growth_stage_sum = 0;
  std::set<std::string> seen;
  for (const Farm170& farm : state.farms) {
    if (!seen.insert(farm.id).second) continue;
    ++summary.distinct_farm_count;
    summary.plot_count += distinct_plots170(farm).size();
    summary.channel_count +=
        distinct_channels170(farm).size();
    summary.total_daily_water_demand_milli_m3 +=
        farm.daily_water_demand_milli_m3;
    summary.total_cultivated_area_milli_ha +=
        farm.cultivated_area_milli_ha;
    summary.total_length_milli_km += total_length170(farm);
    summary.total_crop_water_use_milli_m3_day +=
        farm.crop_water_use_milli_m3_day;
    summary.total_water_supply_milli_m3_day +=
        farm.water_supply_milli_m3_day;
    summary.total_water_losses_milli_m3_day +=
        farm.water_losses_milli_m3_day;
    for (const Plot170* plot : distinct_plots170(farm)) {
      summary.total_stored_water_milli_m3 +=
          plot->stored_water_milli_m3;
      summary.total_water_capacity_milli_m3 +=
          plot->water_capacity_milli_m3;
    }
    temperature_sum += farm.temperature_milli_c;
    connectivity_sum += connectivity_permille170(farm);
    summary.crop_plot_count +=
        plot_kind_count170(farm, PlotKind170::CropPlot);
    summary.total_water_need_milli_mm_day +=
        total_water_need170(farm);
    for (const Plot170* plot : distinct_plots170(farm))
      if (plot->kind == PlotKind170::CropPlot)
        growth_stage_sum += plot->growth_stage_milli;
    if (evaluate_farm170(state, farm.id).withheld)
      ++summary.withheld_farm_count;
  }
  if (summary.distinct_farm_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_farm_count);
    summary.mean_daily_water_demand_milli_m3 =
        summary.total_daily_water_demand_milli_m3 / distinct;
    summary.mean_cultivated_area_milli_ha =
        summary.total_cultivated_area_milli_ha / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.crop_plot_count > 0)
    summary.mean_growth_stage_milli =
        growth_stage_sum /
        static_cast<std::int64_t>(summary.crop_plot_count);
  const std::vector<Diagnostic170> diagnostics =
      diagnostics170(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic170& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind170::CapacityExceeded)
      ++summary.capacity_count;
    else if (diagnostic.entity == "channel")
      ++summary.channel_diag_count;
    else if (diagnostic.entity == "plot")
      ++summary.plot_diag_count;
    else
      ++summary.farm_diag_count;
  }
  summary.status = diagnostics.empty() ? "ok" : "diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Eleven farm rows / ten distinct, 60 distinct
// plots, 50 distinct channels, exactly six
// diagnostics: broken_channel authors a zero length
// on its main_canal channel (ParameterOutOfRange);
// recycledless_hydroponic authors a recycled
// share under the hydroponic window
// (FarmKindConflict); imbalanced_rainfed
// authors water supply above crop water use
// plus water losses (WaterImbalance);
// dangling_rainfed authors a spur_ditch channel
// into a plot that does not
// exist (DanglingPlot); disconnected_rainfed
// authors two touched components with no channel
// between them (DisconnectedComponent); a
// duplicate north_irrigated row stands last
// (DuplicateFarmId). north_irrigated,
// city_rainfed, campus_hydroponic,
// village_allotment and glasshouse_greenhouse are clean.
// Known total daily water demand 380000000
// milli m3, mean daily water demand 38000000,
// total cultivated area 41450000 milli ha,
// total channel length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct farms; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the recycled share
// into the hydroponic window, rebalances
// crop water use to water supply minus water
// losses, repoints the dangling spur_ditch at
// the water_source plot, authors a placeholder
// connector channel between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten farms, 60 plots, 51 channels,
// total length 219001 milli km, total crop
// water use 390000000 milli m3 per day,
// mean connectivity 856 permille.
inline State170 make_demo_state170() {
  State170 state;
  state.capacity = 64;
  state.max_plots_per_farm = 128;
  state.max_channels_per_farm = 256;
  state.max_total_length_per_farm = 100000000;

  // Standard six-plot / five-channel farm:
  // water_source, distribution_hub, sluice,
  // crop_plot (wheat, vegetative stage),
  // reservoir and flow_meter plots; main_canal,
  // sluice_link, lateral (main_canal outside
  // lateral farm kinds), connector and
  // spur_ditch channels. Total length 23000
  // milli km.
  const auto standard = [](const char* id, FarmKind170 kind,
                           std::int64_t pressure,
                           std::int64_t area,
                           std::int64_t rainfall,
                           std::int64_t demand,
                           std::int64_t capacity,
                           std::int64_t supply,
                           std::int64_t crop_use,
                           std::int64_t water_losses,
                           std::int64_t recycled,
                           std::int64_t temperature) {
    Farm170 farm = make_farm170(
        id, id, kind, pressure, area, rainfall, demand,
        capacity, supply, crop_use, water_losses, recycled,
        temperature);
    const bool lateral_ok =
        kind == FarmKind170::Rainfed ||
        kind == FarmKind170::Hydroponic ||
        kind == FarmKind170::Allotment ||
        kind == FarmKind170::Orchard;
    const bool greenhouse = kind == FarmKind170::Greenhouse;
    const std::int64_t share = greenhouse ? 10000 : 20000;
    const std::int64_t seepage = 1000000 * share / 1000000;
    const Lining170 main_lining =
        greenhouse ? Lining170::DripLine
             : (kind == FarmKind170::Irrigated
                    ? Lining170::Earthen
                    : Lining170::Concrete);
    const Lining170 connector_lining =
        greenhouse ? Lining170::DripLine : Lining170::Earthen;
    farm.plots.push_back(make_plot170(
        "source_node", "Water source", PlotKind170::WaterSource,
        -12000000, 0, pressure, 5000000, 4000000));
    farm.plots.push_back(make_plot170(
        "hub_node", "Distribution hub", PlotKind170::DistributionHub,
        -4000000, 0, pressure, 6000000, 0));
    farm.plots.push_back(make_plot170(
        "sluice_node", "Sluice",
        PlotKind170::Sluice, 0, 0, pressure, 4000000, 0));
    farm.plots.push_back(make_plot170(
        "crop_plot", "Crop plot", PlotKind170::CropPlot, 6000000, 0,
        350000, 3000000, -2500000));
    farm.plots.push_back(make_plot170(
        "reservoir_node", "Reservoir", PlotKind170::Reservoir,
        -4000000, 6000000, pressure, 1000000, -500000, 2000000,
        4000000));
    farm.plots.push_back(make_plot170(
        "meter_node", "Flow meter", PlotKind170::FlowMeter, 10000000,
        0, pressure, 1000000, 0));
    farm.channels.push_back(make_channel170(
        "source_main", "Source main canal", ChannelKind170::MainCanal,
        main_lining, "source_node", "hub_node", 12000, 2000,
        70000, pressure, share, 1000000, 2000000, seepage));
    farm.channels.push_back(make_channel170(
        "sluice_link", "Sluice link",
        ChannelKind170::SluiceLink,
        greenhouse ? Lining170::DripLine : Lining170::Geomembrane,
        "hub_node", "sluice_node", 2000, 2000, 70000, pressure,
        share, 1000000, 2000000, seepage));
    farm.channels.push_back(make_channel170(
        "crop_feed", "Crop feed",
        lateral_ok ? ChannelKind170::Lateral : ChannelKind170::MainCanal,
        main_lining, "sluice_node", "crop_plot", 5000, 2000,
        70000, pressure, share, 1000000, 2000000, seepage));
    farm.channels.push_back(make_channel170(
        "reservoir_tie", "Reservoir connector", ChannelKind170::Connector,
        connector_lining, "hub_node", "reservoir_node", 3000, 2000,
        70000, pressure, share, 1000000, 2000000, seepage));
    farm.channels.push_back(make_channel170(
        "meter_spur", "Meter spur", ChannelKind170::SpurDitch,
        greenhouse ? Lining170::DripLine
             : (kind == FarmKind170::Irrigated
                    ? Lining170::SteelPipe
                    : Lining170::Concrete),
        "crop_plot", "meter_node", 1000, 2000, 70000, pressure,
        share, 1000000, 2000000, seepage));
    return farm;
  };

  Farm170 north = standard(
      "north_irrigated", FarmKind170::Irrigated, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Farm170 city = standard(
      "city_rainfed", FarmKind170::Rainfed, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Farm170 campus = standard(
      "campus_hydroponic", FarmKind170::Hydroponic, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Farm170 village = standard(
      "village_allotment", FarmKind170::Allotment, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Farm170 glasshouse = standard(
      "glasshouse_greenhouse", FarmKind170::Greenhouse, 500000, 400000, 0,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Farm170 broken = standard(
      "broken_channel", FarmKind170::Rainfed, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.channels[0].length_milli_km = 0;
  Farm170 recycledless = standard(
      "recycledless_hydroponic", FarmKind170::Hydroponic, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Farm170 imbalanced = standard(
      "imbalanced_rainfed", FarmKind170::Rainfed,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Farm170 dangling = standard(
      "dangling_rainfed", FarmKind170::Rainfed,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.channels.push_back(make_channel170(
      "ghost_spur", "Ghost spur", ChannelKind170::SpurDitch,
      Lining170::Concrete, "hub_node", "ghost_plot", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Farm170 split = standard(
      "disconnected_rainfed", FarmKind170::Rainfed,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // channels: source/hub/sluice and
  // crop/reservoir/meter (the
  // dangling farm carries the sixth channel, so the
  // demo still totals fifty channels).
  split.channels.erase(split.channels.begin() + 2);
  split.channels[2].from_plot = "crop_plot";
  split.channels[2].to_plot = "reservoir_node";
  split.channels[3].from_plot = "reservoir_node";
  split.channels[3].to_plot = "meter_node";

  state.farms.push_back(north);
  state.farms.push_back(city);
  state.farms.push_back(campus);
  state.farms.push_back(village);
  state.farms.push_back(glasshouse);
  state.farms.push_back(broken);
  state.farms.push_back(recycledless);
  state.farms.push_back(imbalanced);
  state.farms.push_back(dangling);
  state.farms.push_back(split);
  state.farms.push_back(north);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte170(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text170(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte170(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text170(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte170(static_cast<unsigned char>(c)))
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
    if (safe_byte170(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines170(
    const std::string& text) {
  std::vector<std::string> channels;
  std::size_t begin = 0;
  while (begin < text.size()) {
    const std::size_t nl = text.find('\n', begin);
    if (nl == std::string::npos) {
      channels.push_back(text.substr(begin));
      break;
    }
    channels.push_back(text.substr(begin, nl - begin));
    begin = nl + 1;
  }
  return channels;
}
inline std::vector<std::string> split_fields170(
    const std::string& channel) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin <= channel.size()) {
    const std::size_t space = channel.find(' ', begin);
    if (space == std::string::npos) {
      fields.push_back(channel.substr(begin));
      break;
    }
    fields.push_back(channel.substr(begin, space - begin));
    begin = space + 1;
  }
  return fields;
}
inline bool field_value170(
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
inline bool parse_u64_170(const std::string& text,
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
inline bool parse_i64_170(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_170(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag170(const std::string& text, bool* out) {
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
inline std::string malformed170(const std::string& where) {
  return err170("Malformed", where);
}
inline bool farm_kind_from170(const std::string& name,
                             FarmKind170* out) {
  const FarmKind170 all[] = {
      FarmKind170::Irrigated,   FarmKind170::Rainfed,
      FarmKind170::Hydroponic, FarmKind170::Allotment,
      FarmKind170::Pasture,     FarmKind170::Greenhouse,
      FarmKind170::Orchard,    FarmKind170::Paddy};
  for (FarmKind170 value : all)
    if (name == farm_kind_name170(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool plot_kind_from170(const std::string& name,
                              PlotKind170* out) {
  const PlotKind170 all[] = {
      PlotKind170::Junction,    PlotKind170::FlowMeter,
      PlotKind170::Sluice,      PlotKind170::Pump,
      PlotKind170::DistributionHub, PlotKind170::WaterSource,
      PlotKind170::CropPlot,      PlotKind170::Reservoir};
  for (PlotKind170 value : all)
    if (name == plot_kind_name170(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool channel_kind_from170(const std::string& name,
                                 ChannelKind170* out) {
  const ChannelKind170 all[] = {
      ChannelKind170::MainCanal, ChannelKind170::Lateral,
      ChannelKind170::Connector, ChannelKind170::SluiceLink,
      ChannelKind170::BuriedPipe,   ChannelKind170::SpurDitch};
  for (ChannelKind170 value : all)
    if (name == channel_kind_name170(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool lining_from170(const std::string& name,
                            Lining170* out) {
  const Lining170 all[] = {
      Lining170::Concrete, Lining170::Geomembrane,
      Lining170::Earthen,  Lining170::SteelPipe,
      Lining170::DripLine,    Lining170::PvcPipe};
  for (Lining170 value : all)
    if (name == lining_name170(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool crop_from170(const std::string& name,
                         Crop170* out) {
  const Crop170 all[] = {
      Crop170::Fallow,   Crop170::Wheat,
      Crop170::Rice,     Crop170::Maize,
      Crop170::Soybean,  Crop170::Vegetable,
      Crop170::FruitTree, Crop170::Forage};
  for (Crop170 value : all)
    if (name == crop_name170(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_channel170(const std::string& channel,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (channel.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed170(std::string(head) + "_count_channel");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_170(channel.substr(prefix.size()), &parsed)) {
    *error = malformed170(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed170(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize170(const State170& state) {
  std::string out = "weftforge-agriculture170 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_plots_per_farm=" +
         std::to_string(state.max_plots_per_farm);
  out += " max_channels_per_farm=" +
         std::to_string(state.max_channels_per_farm);
  out += " max_total_length_per_farm=" +
         std::to_string(state.max_total_length_per_farm);
  out += "\n";
  out += "farms count=" +
         std::to_string(state.farms.size()) + "\n";
  for (const Farm170& farm : state.farms) {
    out += "farm id=" + farm.id;
    out += " name=" + detail::encode_text170(farm.name);
    out += " farm_kind=";
    out += farm_kind_name170(farm.kind);
    out += " irrigation_pressure_milli_kpa=" +
           std::to_string(farm.irrigation_pressure_milli_kpa);
    out += " cultivated_area_milli_ha=" +
           std::to_string(farm.cultivated_area_milli_ha);
    out += " annual_rainfall_milli_cm=" +
           std::to_string(farm.annual_rainfall_milli_cm);
    out += " daily_water_demand_milli_m3=" +
           std::to_string(farm.daily_water_demand_milli_m3);
    out += " daily_water_capacity_milli_m3=" +
           std::to_string(
               farm.daily_water_capacity_milli_m3);
    out += " water_supply_milli_m3_day=" +
           std::to_string(farm.water_supply_milli_m3_day);
    out += " crop_water_use_milli_m3_day=" +
           std::to_string(farm.crop_water_use_milli_m3_day);
    out += " water_losses_milli_m3_day=" +
           std::to_string(farm.water_losses_milli_m3_day);
    out += " recycled_share_milli_permille=" +
           std::to_string(farm.recycled_share_milli_permille);
    out += " temperature_milli_c=" +
           std::to_string(farm.temperature_milli_c);
    out += " plots=" + std::to_string(farm.plots.size());
    out += " channels=" +
           std::to_string(farm.channels.size());
    out += "\n";
    for (const Plot170& plot : farm.plots) {
      out += "plot id=" + plot.id;
      out += " name=" + detail::encode_text170(plot.name);
      out += " kind=";
      out += plot_kind_name170(plot.kind);
      out += " x_milli_m=" + std::to_string(plot.x_milli_m);
      out += " y_milli_m=" + std::to_string(plot.y_milli_m);
      out += " soil_moisture_milli_permille=" +
             std::to_string(plot.soil_moisture_milli_permille);
      out += " flow_capacity_milli_m3_day=" +
             std::to_string(plot.flow_capacity_milli_m3_day);
      out += " net_flow_milli_m3_day=" +
             std::to_string(plot.net_flow_milli_m3_day);
      out += " stored_water_milli_m3=" +
             std::to_string(plot.stored_water_milli_m3);
      out += " water_capacity_milli_m3=" +
             std::to_string(plot.water_capacity_milli_m3);
      out += " crop=";
      out += crop_name170(plot.crop);
      out += " growth_stage_milli=" +
             std::to_string(plot.growth_stage_milli);
      out += " water_need_milli_mm_day=" +
             std::to_string(plot.water_need_milli_mm_day);
      out += " light_need_milli_hours_day=" +
             std::to_string(
                 plot.light_need_milli_hours_day);
      out += " temp_min_milli_c=" +
             std::to_string(plot.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(plot.temp_max_milli_c);
      out += "\n";
    }
    for (const Channel170& channel : farm.channels) {
      out += "channel id=" + channel.id;
      out += " name=" + detail::encode_text170(channel.name);
      out += " kind=";
      out += channel_kind_name170(channel.kind);
      out += " lining=";
      out += lining_name170(channel.lining);
      out += " from_plot=" + channel.from_plot;
      out += " to_plot=" + channel.to_plot;
      out += " length_milli_km=" +
             std::to_string(channel.length_milli_km);
      out += " gate_count_milli=" +
             std::to_string(channel.gate_count_milli);
      out += " channel_section_milli_m2=" +
             std::to_string(channel.channel_section_milli_m2);
      out += " pressure_rating_milli_kpa=" +
             std::to_string(channel.pressure_rating_milli_kpa);
      out += " seepage_share_milli_permille=" +
             std::to_string(channel.seepage_share_milli_permille);
      out += " flow_milli_m3_day=" +
             std::to_string(channel.flow_milli_m3_day);
      out += " flow_capacity_milli_m3_day=" +
             std::to_string(channel.flow_capacity_milli_m3_day);
      out += " seepage_milli_m3_day=" +
             std::to_string(channel.seepage_milli_m3_day);
      out += "\n";
    }
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, out-of-range parameters,
// plot / channel defects) round-trip as
// diagnostics.
inline std::string deserialize170(const std::string& text,
                                  State170* target) {
  if (target == nullptr)
    return detail::err170("NullTarget", "deserialize");
  const std::vector<std::string> channels =
      detail::split_lines170(text);
  std::size_t at = 0;
  const auto next = [&channels, &at]() -> std::string {
    return at < channels.size() ? channels[at++] : std::string();
  };
  if (next() != "weftforge-agriculture170 1")
    return detail::malformed170("header");
  State170 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields170(next());
    std::string authored;
    std::string capacity;
    std::string max_plots;
    std::string max_channels;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value170(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value170(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value170(fields, 3,
                                "max_plots_per_farm",
                                &max_plots) ||
        !detail::field_value170(fields, 4,
                                "max_channels_per_farm",
                                &max_channels) ||
        !detail::field_value170(
            fields, 5, "max_total_length_per_farm",
            &max_length))
      return detail::malformed170("settings");
    bool authored_only = false;
    if (!detail::parse_flag170(authored, &authored_only))
      return detail::malformed170("settings_authored_only");
    if (!authored_only)
      return detail::err170("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_170(capacity, &parsed) ||
        parsed > kMaxFarms170)
      return detail::malformed170("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_170(max_plots, &parsed) ||
        parsed > kMaxPlotsPerFarm170)
      return detail::malformed170("settings_max_plots");
    candidate.max_plots_per_farm =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_170(max_channels, &parsed) ||
        parsed > kMaxChannelsPerFarm170)
      return detail::malformed170("settings_max_channels");
    candidate.max_channels_per_farm =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_170(
            max_length, &candidate.max_total_length_per_farm))
      return detail::malformed170("settings_max_length");
  }
  std::size_t farm_count = 0;
  {
    std::string error;
    if (!detail::parse_count_channel170(next(), "farms",
                                     kMaxFarms170,
                                     &farm_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < farm_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields170(next());
    if (fields.size() != 16 || fields[0] != "farm")
      return detail::malformed170("farm_shape");
    Farm170 farm;
    std::string value;
    if (!detail::field_value170(fields, 1, "id", &farm.id))
      return detail::malformed170("farm_id_field");
    if (!detail::field_value170(fields, 2, "name", &value) ||
        !detail::decode_text170(value, &farm.name))
      return detail::malformed170("farm_name_escape");
    if (!detail::field_value170(fields, 3, "farm_kind",
                                &value) ||
        !detail::farm_kind_from170(value, &farm.kind))
      return detail::malformed170("farm_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value170(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_170(value, out);
    };
    if (!number(4, "irrigation_pressure_milli_kpa",
                &farm.irrigation_pressure_milli_kpa))
      return detail::malformed170("farm_irrigation_pressure");
    if (!number(5, "cultivated_area_milli_ha",
                &farm.cultivated_area_milli_ha))
      return detail::malformed170("farm_cultivated_area");
    if (!number(6, "annual_rainfall_milli_cm",
                &farm.annual_rainfall_milli_cm))
      return detail::malformed170("farm_annual_rainfall");
    if (!number(7, "daily_water_demand_milli_m3",
                &farm.daily_water_demand_milli_m3))
      return detail::malformed170("farm_daily_water_demand");
    if (!number(8, "daily_water_capacity_milli_m3",
                &farm.daily_water_capacity_milli_m3))
      return detail::malformed170("farm_daily_water_capacity");
    if (!number(9, "water_supply_milli_m3_day",
                &farm.water_supply_milli_m3_day))
      return detail::malformed170("farm_water_supply");
    if (!number(10, "crop_water_use_milli_m3_day",
                &farm.crop_water_use_milli_m3_day))
      return detail::malformed170("farm_crop_water_use");
    if (!number(11, "water_losses_milli_m3_day",
                &farm.water_losses_milli_m3_day))
      return detail::malformed170("farm_water_losses");
    if (!number(12, "recycled_share_milli_permille",
                &farm.recycled_share_milli_permille))
      return detail::malformed170("farm_recycled_share");
    if (!number(13, "temperature_milli_c",
                &farm.temperature_milli_c))
      return detail::malformed170("farm_temperature");
    std::uint64_t plot_count = 0;
    if (!detail::field_value170(fields, 14, "plots", &value) ||
        !detail::parse_u64_170(value, &plot_count) ||
        plot_count > kMaxPlotsPerFarm170)
      return detail::malformed170("farm_plot_count");
    std::uint64_t channel_count = 0;
    if (!detail::field_value170(fields, 15, "channels",
                                &value) ||
        !detail::parse_u64_170(value, &channel_count) ||
        channel_count > kMaxChannelsPerFarm170)
      return detail::malformed170("farm_channel_count");
    for (std::uint64_t s = 0; s < plot_count; ++s) {
      const std::vector<std::string> plot_fields =
          detail::split_fields170(next());
      if (plot_fields.size() != 17 || plot_fields[0] != "plot")
        return detail::malformed170("plot_shape");
      Plot170 plot;
      if (!detail::field_value170(plot_fields, 1, "id",
                                  &plot.id))
        return detail::malformed170("plot_id_field");
      if (!detail::field_value170(plot_fields, 2, "name",
                                  &value) ||
          !detail::decode_text170(value, &plot.name))
        return detail::malformed170("plot_name_escape");
      if (!detail::field_value170(plot_fields, 3, "kind",
                                  &value) ||
          !detail::plot_kind_from170(value, &plot.kind))
        return detail::malformed170("plot_kind");
      const auto plot_number =
          [&plot_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value170(plot_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_170(value, out);
          };
      if (!plot_number(4, "x_milli_m", &plot.x_milli_m))
        return detail::malformed170("plot_x");
      if (!plot_number(5, "y_milli_m", &plot.y_milli_m))
        return detail::malformed170("plot_y");
      if (!plot_number(6, "soil_moisture_milli_permille",
                       &plot.soil_moisture_milli_permille))
        return detail::malformed170("plot_soil_moisture");
      if (!plot_number(7, "flow_capacity_milli_m3_day",
                       &plot.flow_capacity_milli_m3_day))
        return detail::malformed170("plot_flow_capacity");
      if (!plot_number(8, "net_flow_milli_m3_day",
                       &plot.net_flow_milli_m3_day))
        return detail::malformed170("plot_net_flow");
      if (!plot_number(9, "stored_water_milli_m3",
                       &plot.stored_water_milli_m3))
        return detail::malformed170("plot_stored_water");
      if (!plot_number(10, "water_capacity_milli_m3",
                       &plot.water_capacity_milli_m3))
        return detail::malformed170("plot_water_capacity");
      if (!detail::field_value170(plot_fields, 11, "crop",
                                  &value) ||
          !detail::crop_from170(value, &plot.crop))
        return detail::malformed170("plot_crop");
      if (!plot_number(12, "growth_stage_milli",
                       &plot.growth_stage_milli))
        return detail::malformed170("plot_growth_stage");
      if (!plot_number(13, "water_need_milli_mm_day",
                       &plot.water_need_milli_mm_day))
        return detail::malformed170("plot_water_need");
      if (!plot_number(14, "light_need_milli_hours_day",
                       &plot.light_need_milli_hours_day))
        return detail::malformed170("plot_light_need");
      if (!plot_number(15, "temp_min_milli_c",
                       &plot.temp_min_milli_c))
        return detail::malformed170("plot_temp_min");
      if (!plot_number(16, "temp_max_milli_c",
                       &plot.temp_max_milli_c))
        return detail::malformed170("plot_temp_max");
      farm.plots.push_back(plot);
    }
    for (std::uint64_t s = 0; s < channel_count; ++s) {
      const std::vector<std::string> channel_fields =
          detail::split_fields170(next());
      if (channel_fields.size() != 15 ||
          channel_fields[0] != "channel")
        return detail::malformed170("channel_shape");
      Channel170 channel;
      if (!detail::field_value170(channel_fields, 1, "id",
                                  &channel.id))
        return detail::malformed170("channel_id_field");
      if (!detail::field_value170(channel_fields, 2, "name",
                                  &value) ||
          !detail::decode_text170(value, &channel.name))
        return detail::malformed170("channel_name_escape");
      if (!detail::field_value170(channel_fields, 3, "kind",
                                  &value) ||
          !detail::channel_kind_from170(value, &channel.kind))
        return detail::malformed170("channel_kind");
      if (!detail::field_value170(channel_fields, 4, "lining",
                                  &value) ||
          !detail::lining_from170(value, &channel.lining))
        return detail::malformed170("channel_lining");
      if (!detail::field_value170(channel_fields, 5,
                                  "from_plot",
                                  &channel.from_plot))
        return detail::malformed170("channel_from_plot_field");
      if (!detail::field_value170(channel_fields, 6, "to_plot",
                                  &channel.to_plot))
        return detail::malformed170("channel_to_plot_field");
      const auto channel_number =
          [&channel_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value170(channel_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_170(value, out);
          };
      if (!channel_number(7, "length_milli_km",
                          &channel.length_milli_km))
        return detail::malformed170("channel_length");
      if (!channel_number(8, "gate_count_milli",
                          &channel.gate_count_milli))
        return detail::malformed170("channel_gate_count");
      if (!channel_number(9, "channel_section_milli_m2",
                          &channel.channel_section_milli_m2))
        return detail::malformed170("channel_section");
      if (!channel_number(10, "pressure_rating_milli_kpa",
                          &channel.pressure_rating_milli_kpa))
        return detail::malformed170("channel_pressure_rating");
      if (!channel_number(11, "seepage_share_milli_permille",
                          &channel.seepage_share_milli_permille))
        return detail::malformed170("channel_seepage_share");
      if (!channel_number(12, "flow_milli_m3_day",
                          &channel.flow_milli_m3_day))
        return detail::malformed170("channel_flow");
      if (!channel_number(13, "flow_capacity_milli_m3_day",
                          &channel.flow_capacity_milli_m3_day))
        return detail::malformed170("channel_flow_capacity");
      if (!channel_number(14, "seepage_milli_m3_day",
                          &channel.seepage_milli_m3_day))
        return detail::malformed170("channel_seepage");
      farm.channels.push_back(channel);
    }
    candidate.farms.push_back(farm);
  }
  if (next() != "end") return detail::malformed170("missing_end");
  if (at != channels.size()) return detail::malformed170("trailing");
  const std::string error = validate_state170(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity170(
    const Diagnostic170& diagnostic) {
  return std::string(diagnostic_kind_name170(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit170(State170* state,
                             State170 candidate) {
  const std::string error = validate_state170(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic170& diagnostic : diagnostics170(*state))
    ++before[diagnostic_identity170(diagnostic)];
  for (const Diagnostic170& diagnostic :
       diagnostics170(candidate)) {
    const std::string identity =
        diagnostic_identity170(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err170("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Farm170* mutable_farm170(State170* state,
                                      const std::string& id) {
  for (Farm170& farm : state->farms)
    if (farm.id == id) return &farm;
  return nullptr;
}
inline Plot170* mutable_plot170(Farm170* farm,
                                const std::string& plot_id) {
  for (Plot170& plot : farm->plots)
    if (plot.id == plot_id) return &plot;
  return nullptr;
}
inline Channel170* mutable_channel170(
    Farm170* farm, const std::string& channel_id) {
  for (Channel170& channel : farm->channels)
    if (channel.id == channel_id) return &channel;
  return nullptr;
}
inline std::string farm_unknown170(const std::string& id) {
  return err170("FarmUnknown", "farm=" + id);
}
inline std::string plot_unknown170(const std::string& id,
                                   const std::string& plot_id) {
  return err170("PlotUnknown",
                "farm=" + id + ":plot=" + plot_id);
}
inline std::string channel_unknown170(
    const std::string& id, const std::string& channel_id) {
  return err170("ChannelUnknown",
                "farm=" + id + ":channel=" + channel_id);
}
}  // namespace detail

inline std::string add_farm170(State170* state,
                                  const Farm170& farm) {
  if (state == nullptr)
    return detail::err170("NullTarget", "add_farm");
  State170 candidate = *state;
  candidate.farms.push_back(farm);
  return detail::commit170(state, std::move(candidate));
}

inline std::string remove_farm170(State170* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err170("NullTarget", "remove_farm");
  if (state->find_farm(id) == nullptr)
    return detail::farm_unknown170(id);
  State170 candidate = *state;
  candidate.farms.erase(
      std::remove_if(candidate.farms.begin(),
                     candidate.farms.end(),
                     [&id](const Farm170& farm) {
                       return farm.id == id;
                     }),
      candidate.farms.end());
  return detail::commit170(state, std::move(candidate));
}

inline std::string rename_farm_id170(
    State170* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err170("NullTarget", "rename_farm_id");
  if (state->find_farm(id) == nullptr)
    return detail::farm_unknown170(id);
  State170 candidate = *state;
  detail::mutable_farm170(&candidate, id)->id = new_id;
  return detail::commit170(state, std::move(candidate));
}

inline std::string set_farm_name170(State170* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err170("NullTarget", "set_farm_name");
  if (state->find_farm(id) == nullptr)
    return detail::farm_unknown170(id);
  State170 candidate = *state;
  detail::mutable_farm170(&candidate, id)->name = name;
  return detail::commit170(state, std::move(candidate));
}

// Farm kind and every farm parameter atomically,
// so no intermediate FarmKindConflict or
// WaterImbalance is created.
inline std::string set_farm_params170(
    State170* state, const std::string& id, FarmKind170 kind,
    std::int64_t irrigation_pressure_milli_kpa,
    std::int64_t cultivated_area_milli_ha,
    std::int64_t annual_rainfall_milli_cm,
    std::int64_t daily_water_demand_milli_m3,
    std::int64_t daily_water_capacity_milli_m3,
    std::int64_t water_supply_milli_m3_day,
    std::int64_t crop_water_use_milli_m3_day,
    std::int64_t water_losses_milli_m3_day,
    std::int64_t recycled_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err170("NullTarget", "set_farm_params");
  if (state->find_farm(id) == nullptr)
    return detail::farm_unknown170(id);
  State170 candidate = *state;
  Farm170* farm = detail::mutable_farm170(&candidate, id);
  farm->kind = kind;
  farm->irrigation_pressure_milli_kpa = irrigation_pressure_milli_kpa;
  farm->cultivated_area_milli_ha = cultivated_area_milli_ha;
  farm->annual_rainfall_milli_cm = annual_rainfall_milli_cm;
  farm->daily_water_demand_milli_m3 =
      daily_water_demand_milli_m3;
  farm->daily_water_capacity_milli_m3 =
      daily_water_capacity_milli_m3;
  farm->water_supply_milli_m3_day = water_supply_milli_m3_day;
  farm->crop_water_use_milli_m3_day = crop_water_use_milli_m3_day;
  farm->water_losses_milli_m3_day =
      water_losses_milli_m3_day;
  farm->recycled_share_milli_permille =
      recycled_share_milli_permille;
  farm->temperature_milli_c = temperature_milli_c;
  return detail::commit170(state, std::move(candidate));
}

inline std::string add_plot170(State170* state,
                               const std::string& farm_id,
                               const Plot170& plot) {
  if (state == nullptr)
    return detail::err170("NullTarget", "add_plot");
  if (state->find_farm(farm_id) == nullptr)
    return detail::farm_unknown170(farm_id);
  State170 candidate = *state;
  detail::mutable_farm170(&candidate, farm_id)
      ->plots.push_back(plot);
  return detail::commit170(state, std::move(candidate));
}

inline std::string remove_plot170(State170* state,
                                  const std::string& farm_id,
                                  const std::string& plot_id) {
  if (state == nullptr)
    return detail::err170("NullTarget", "remove_plot");
  const Farm170* farm = state->find_farm(farm_id);
  if (farm == nullptr)
    return detail::farm_unknown170(farm_id);
  if (farm->find_plot(plot_id) == nullptr)
    return detail::plot_unknown170(farm_id, plot_id);
  State170 candidate = *state;
  Farm170* target =
      detail::mutable_farm170(&candidate, farm_id);
  target->plots.erase(
      std::remove_if(target->plots.begin(), target->plots.end(),
                     [&plot_id](const Plot170& plot) {
                       return plot.id == plot_id;
                     }),
      target->plots.end());
  return detail::commit170(state, std::move(candidate));
}

// Renaming a plot rewrites channel plot
// references to it in the same farm, in the
// same candidate.
inline std::string rename_plot_id170(
    State170* state, const std::string& farm_id,
    const std::string& plot_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err170("NullTarget", "rename_plot_id");
  const Farm170* farm = state->find_farm(farm_id);
  if (farm == nullptr)
    return detail::farm_unknown170(farm_id);
  if (farm->find_plot(plot_id) == nullptr)
    return detail::plot_unknown170(farm_id, plot_id);
  State170 candidate = *state;
  Farm170* target =
      detail::mutable_farm170(&candidate, farm_id);
  detail::mutable_plot170(target, plot_id)->id = new_id;
  for (Channel170& channel : target->channels) {
    if (channel.from_plot == plot_id)
      channel.from_plot = new_id;
    if (channel.to_plot == plot_id) channel.to_plot = new_id;
  }
  return detail::commit170(state, std::move(candidate));
}

// Kind and every plot parameter atomically.
inline std::string set_plot170(State170* state,
                               const std::string& farm_id,
                               const Plot170& plot) {
  if (state == nullptr)
    return detail::err170("NullTarget", "set_plot");
  const Farm170* farm = state->find_farm(farm_id);
  if (farm == nullptr)
    return detail::farm_unknown170(farm_id);
  if (farm->find_plot(plot.id) == nullptr)
    return detail::plot_unknown170(farm_id, plot.id);
  State170 candidate = *state;
  *detail::mutable_plot170(
      detail::mutable_farm170(&candidate, farm_id),
      plot.id) = plot;
  return detail::commit170(state, std::move(candidate));
}

inline std::string add_channel170(State170* state,
                                  const std::string& farm_id,
                                  const Channel170& channel) {
  if (state == nullptr)
    return detail::err170("NullTarget", "add_channel");
  if (state->find_farm(farm_id) == nullptr)
    return detail::farm_unknown170(farm_id);
  State170 candidate = *state;
  detail::mutable_farm170(&candidate, farm_id)
      ->channels.push_back(channel);
  return detail::commit170(state, std::move(candidate));
}

inline std::string remove_channel170(
    State170* state, const std::string& farm_id,
    const std::string& channel_id) {
  if (state == nullptr)
    return detail::err170("NullTarget", "remove_channel");
  const Farm170* farm = state->find_farm(farm_id);
  if (farm == nullptr)
    return detail::farm_unknown170(farm_id);
  if (farm->find_channel(channel_id) == nullptr)
    return detail::channel_unknown170(farm_id, channel_id);
  State170 candidate = *state;
  Farm170* target =
      detail::mutable_farm170(&candidate, farm_id);
  target->channels.erase(
      std::remove_if(target->channels.begin(),
                     target->channels.end(),
                     [&channel_id](const Channel170& channel) {
                       return channel.id == channel_id;
                     }),
      target->channels.end());
  return detail::commit170(state, std::move(candidate));
}

inline std::string rename_channel_id170(
    State170* state, const std::string& farm_id,
    const std::string& channel_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err170("NullTarget", "rename_channel_id");
  const Farm170* farm = state->find_farm(farm_id);
  if (farm == nullptr)
    return detail::farm_unknown170(farm_id);
  if (farm->find_channel(channel_id) == nullptr)
    return detail::channel_unknown170(farm_id, channel_id);
  State170 candidate = *state;
  detail::mutable_channel170(
      detail::mutable_farm170(&candidate, farm_id),
      channel_id)
      ->id = new_id;
  return detail::commit170(state, std::move(candidate));
}

// Kind, lining, plots and every channel
// parameter atomically, so no intermediate
// TopologyConflict or SeepageConflict is
// created.
inline std::string set_channel170(State170* state,
                                  const std::string& farm_id,
                                  const Channel170& channel) {
  if (state == nullptr)
    return detail::err170("NullTarget", "set_channel");
  const Farm170* farm = state->find_farm(farm_id);
  if (farm == nullptr)
    return detail::farm_unknown170(farm_id);
  if (farm->find_channel(channel.id) == nullptr)
    return detail::channel_unknown170(farm_id, channel.id);
  State170 candidate = *state;
  *detail::mutable_channel170(
      detail::mutable_farm170(&candidate, farm_id),
      channel.id) = channel;
  return detail::commit170(state, std::move(candidate));
}

inline std::string swap_channel170(State170* state,
                                   const std::string& farm_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err170("NullTarget", "swap_channel");
  const Farm170* farm = state->find_farm(farm_id);
  if (farm == nullptr)
    return detail::farm_unknown170(farm_id);
  if (farm->find_channel(first_id) == nullptr)
    return detail::channel_unknown170(farm_id, first_id);
  if (farm->find_channel(second_id) == nullptr)
    return detail::channel_unknown170(farm_id, second_id);
  State170 candidate = *state;
  Farm170* target =
      detail::mutable_farm170(&candidate, farm_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->channels.size(); ++s) {
    if (target->channels[s].id == first_id) first = s;
    if (target->channels[s].id == second_id) second = s;
  }
  std::swap(target->channels[first], target->channels[second]);
  return detail::commit170(state, std::move(candidate));
}

inline std::string set_capacity170(State170* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err170("NullTarget", "set_capacity");
  State170 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit170(state, std::move(candidate));
}

inline std::string set_limits170(
    State170* state, std::size_t max_plots_per_farm,
    std::size_t max_channels_per_farm,
    std::int64_t max_total_length_per_farm) {
  if (state == nullptr)
    return detail::err170("NullTarget", "set_limits");
  State170 candidate = *state;
  candidate.max_plots_per_farm = max_plots_per_farm;
  candidate.max_channels_per_farm = max_channels_per_farm;
  candidate.max_total_length_per_farm =
      max_total_length_per_farm;
  return detail::commit170(state, std::move(candidate));
}

inline std::string load_demo170(State170* state) {
  if (state == nullptr)
    return detail::err170("NullTarget", "load_demo");
  State170 candidate = make_demo_state170();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear170(State170* state) {
  if (state == nullptr)
    return detail::err170("NullTarget", "clear");
  State170 candidate = *state;
  candidate.farms.clear();
  return detail::commit170(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// channel. Fixes that would create a knock-on
// diagnostic (a farm_kind clamp unbalancing flow, a
// channel clamp breaking loss time, a connector
// landing on a flow_meter) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* farm_field170(
    Farm170* farm, const std::string& field) {
  if (field == "irrigation_pressure_milli_kpa")
    return &farm->irrigation_pressure_milli_kpa;
  if (field == "cultivated_area_milli_ha")
    return &farm->cultivated_area_milli_ha;
  if (field == "annual_rainfall_milli_cm")
    return &farm->annual_rainfall_milli_cm;
  if (field == "daily_water_demand_milli_m3")
    return &farm->daily_water_demand_milli_m3;
  if (field == "daily_water_capacity_milli_m3")
    return &farm->daily_water_capacity_milli_m3;
  if (field == "water_supply_milli_m3_day")
    return &farm->water_supply_milli_m3_day;
  if (field == "crop_water_use_milli_m3_day")
    return &farm->crop_water_use_milli_m3_day;
  if (field == "water_losses_milli_m3_day")
    return &farm->water_losses_milli_m3_day;
  if (field == "recycled_share_milli_permille")
    return &farm->recycled_share_milli_permille;
  if (field == "temperature_milli_c")
    return &farm->temperature_milli_c;
  return nullptr;
}
inline std::int64_t* plot_field170(Plot170* plot,
                                   const std::string& field) {
  if (field == "x_milli_m") return &plot->x_milli_m;
  if (field == "y_milli_m") return &plot->y_milli_m;
  if (field == "soil_moisture_milli_permille")
    return &plot->soil_moisture_milli_permille;
  if (field == "flow_capacity_milli_m3_day")
    return &plot->flow_capacity_milli_m3_day;
  if (field == "net_flow_milli_m3_day")
    return &plot->net_flow_milli_m3_day;
  if (field == "stored_water_milli_m3")
    return &plot->stored_water_milli_m3;
  if (field == "water_capacity_milli_m3")
    return &plot->water_capacity_milli_m3;
  if (field == "growth_stage_milli")
    return &plot->growth_stage_milli;
  if (field == "water_need_milli_mm_day")
    return &plot->water_need_milli_mm_day;
  if (field == "light_need_milli_hours_day")
    return &plot->light_need_milli_hours_day;
  if (field == "temp_min_milli_c")
    return &plot->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &plot->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* channel_field170(
    Channel170* channel, const std::string& field) {
  if (field == "length_milli_km")
    return &channel->length_milli_km;
  if (field == "gate_count_milli")
    return &channel->gate_count_milli;
  if (field == "channel_section_milli_m2") return &channel->channel_section_milli_m2;
  if (field == "pressure_rating_milli_kpa")
    return &channel->pressure_rating_milli_kpa;
  if (field == "seepage_share_milli_permille")
    return &channel->seepage_share_milli_permille;
  if (field == "flow_milli_m3_day")
    return &channel->flow_milli_m3_day;
  if (field == "flow_capacity_milli_m3_day")
    return &channel->flow_capacity_milli_m3_day;
  if (field == "seepage_milli_m3_day")
    return &channel->seepage_milli_m3_day;
  return nullptr;
}
// Rebalance authored water exactly: crop water
// use takes water supply minus water losses;
// water losses above water supply are trimmed to
// water supply with zero crop water use.
inline void rebalance_water170(Farm170* farm) {
  farm->water_supply_milli_m3_day = clamp170(
      farm->water_supply_milli_m3_day, 0,
      kMaxWaterMilliM3Day170);
  farm->water_losses_milli_m3_day = clamp170(
      farm->water_losses_milli_m3_day, 0,
      kMaxWaterMilliM3Day170);
  if (farm->water_losses_milli_m3_day >
      farm->water_supply_milli_m3_day)
    farm->water_losses_milli_m3_day =
        farm->water_supply_milli_m3_day;
  farm->crop_water_use_milli_m3_day =
      farm->water_supply_milli_m3_day -
      farm->water_losses_milli_m3_day;
}
// Clamp the farm_kind-window fields into the
// window, rebalance energy, raise daily capacity
// to the authored daily demand and raise channel
// pressure ratings to a raised irrigation
// pressure,
// so a farm heal creates no FarmKindConflict,
// WaterImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_farm170(Farm170* farm) {
  const FarmKindRange170 range =
      farm_kind_range170(farm->kind);
  farm->cultivated_area_milli_ha = clamp170(
      farm->cultivated_area_milli_ha, range.area_lo,
      range.area_hi);
  farm->annual_rainfall_milli_cm = clamp170(
      farm->annual_rainfall_milli_cm, range.rainfall_lo,
      range.rainfall_hi);
  farm->recycled_share_milli_permille = clamp170(
      farm->recycled_share_milli_permille, range.recycled_lo,
      range.recycled_hi);
  farm->irrigation_pressure_milli_kpa = clamp170(
      farm->irrigation_pressure_milli_kpa, range.pressure_lo,
      range.pressure_hi);
  farm->temperature_milli_c = clamp170(
      farm->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_water170(farm);
  if (farm->daily_water_demand_milli_m3 >
      farm->daily_water_capacity_milli_m3) {
    farm->daily_water_capacity_milli_m3 =
        std::min<std::int64_t>(
            kMaxDailyWaterMilliM3170,
            farm->daily_water_demand_milli_m3);
    if (farm->daily_water_demand_milli_m3 >
        farm->daily_water_capacity_milli_m3)
      farm->daily_water_demand_milli_m3 =
          farm->daily_water_capacity_milli_m3;
  }
  for (Channel170& channel : farm->channels)
    if (channel.pressure_rating_milli_kpa >= 0 &&
        channel.pressure_rating_milli_kpa <
            farm->irrigation_pressure_milli_kpa)
      channel.pressure_rating_milli_kpa =
          farm->irrigation_pressure_milli_kpa;
  // Widen crop temperature windows to the
  // settled ambient temperature so a farm heal
  // creates no TemperatureConflict.
  for (Plot170& plot : farm->plots) {
    if (plot.temp_min_milli_c > plot.temp_max_milli_c)
      std::swap(plot.temp_min_milli_c,
                plot.temp_max_milli_c);
    if (plot.kind == PlotKind170::CropPlot &&
        plot.crop != Crop170::Fallow) {
      if (farm->temperature_milli_c <
          plot.temp_min_milli_c)
        plot.temp_min_milli_c = farm->temperature_milli_c;
      if (farm->temperature_milli_c >
          plot.temp_max_milli_c)
        plot.temp_max_milli_c = farm->temperature_milli_c;
    }
  }
}
// Settle a plot net flow / reservoir / crop
// state: clamp domains, net flow sign matches
// the kind, net flow within flow capacity,
// reservoir water only on a reservoir plot and
// never above water capacity, crop definition
// matches the kind, soil moisture settled out
// of drought and waterlogging, temperature
// window ordered, so a plot heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// DroughtRisk, Waterlogging or
// TemperatureConflict.
inline void settle_plot170(Plot170* plot) {
  plot->x_milli_m = clamp170(plot->x_milli_m,
                            -kMaxCoordinateMilliM170,
                            kMaxCoordinateMilliM170);
  plot->y_milli_m = clamp170(plot->y_milli_m,
                            -kMaxCoordinateMilliM170,
                            kMaxCoordinateMilliM170);
  plot->soil_moisture_milli_permille = clamp170(
      plot->soil_moisture_milli_permille,
      kMinSoilMoistureMilliPermille170,
      kMaxSoilMoistureMilliPermille170);
  plot->flow_capacity_milli_m3_day = clamp170(
      plot->flow_capacity_milli_m3_day, 0,
      kMaxPlotFlowCapacityMilliM3Day170);
  plot->net_flow_milli_m3_day = clamp170(
      plot->net_flow_milli_m3_day, -kMaxNetFlowMilliM3Day170,
      kMaxNetFlowMilliM3Day170);
  plot->stored_water_milli_m3 = clamp170(
      plot->stored_water_milli_m3, 0,
      kMaxStoredWaterMilliM3170);
  plot->water_capacity_milli_m3 = clamp170(
      plot->water_capacity_milli_m3, 0,
      kMaxStoredWaterMilliM3170);
  if (plot->kind == PlotKind170::WaterSource &&
      plot->net_flow_milli_m3_day < 0)
    plot->net_flow_milli_m3_day = 0;
  if (plot->kind == PlotKind170::CropPlot &&
      plot->net_flow_milli_m3_day > 0)
    plot->net_flow_milli_m3_day = 0;
  if (plot->kind != PlotKind170::WaterSource &&
      plot->kind != PlotKind170::CropPlot &&
      plot->kind != PlotKind170::Reservoir)
    plot->net_flow_milli_m3_day = 0;
  plot->net_flow_milli_m3_day = clamp170(
      plot->net_flow_milli_m3_day, -plot->flow_capacity_milli_m3_day,
      plot->flow_capacity_milli_m3_day);
  if (plot->kind != PlotKind170::Reservoir) {
    plot->stored_water_milli_m3 = 0;
    plot->water_capacity_milli_m3 = 0;
  } else {
    if (plot->water_capacity_milli_m3 <
        plot->stored_water_milli_m3)
      plot->water_capacity_milli_m3 =
          plot->stored_water_milli_m3;
    if (plot->net_flow_milli_m3_day != 0 &&
        plot->water_capacity_milli_m3 == 0)
      plot->water_capacity_milli_m3 =
          plot->net_flow_milli_m3_day > 0
              ? plot->net_flow_milli_m3_day
              : -plot->net_flow_milli_m3_day;
  }
  plot->growth_stage_milli = clamp170(
      plot->growth_stage_milli, 0, kMaxGrowthStageMilli170);
  plot->water_need_milli_mm_day = clamp170(
      plot->water_need_milli_mm_day, 0,
      kMaxWaterNeedMilliMmDay170);
  plot->light_need_milli_hours_day = clamp170(
      plot->light_need_milli_hours_day, 0,
      kMaxLightNeedMilliHoursDay170);
  plot->temp_min_milli_c = clamp170(
      plot->temp_min_milli_c, kMinTemperatureMilliC170,
      kMaxTemperatureMilliC170);
  plot->temp_max_milli_c = clamp170(
      plot->temp_max_milli_c, kMinTemperatureMilliC170,
      kMaxTemperatureMilliC170);
  if (plot->temp_min_milli_c > plot->temp_max_milli_c)
    std::swap(plot->temp_min_milli_c,
              plot->temp_max_milli_c);
  if (plot->kind == PlotKind170::CropPlot) {
    if (plot->crop == Crop170::Fallow)
      plot->crop = Crop170::Wheat;
    if (plot->growth_stage_milli < 1000)
      plot->growth_stage_milli = 3000;
    if (plot->water_need_milli_mm_day <= 0)
      plot->water_need_milli_mm_day = 5000;
    if (plot->light_need_milli_hours_day <= 0)
      plot->light_need_milli_hours_day = 8000;
    const std::int64_t drought_floor =
        plot->water_need_milli_mm_day *
        kDroughtMoisturePerWaterNeed170;
    if (plot->soil_moisture_milli_permille < drought_floor)
      plot->soil_moisture_milli_permille = drought_floor;
    if (plot->crop != Crop170::Rice &&
        plot->soil_moisture_milli_permille >
            kWaterloggingMoistureMilliPermille170)
      plot->soil_moisture_milli_permille =
          kWaterloggingMoistureMilliPermille170;
  } else {
    plot->crop = Crop170::Fallow;
    plot->growth_stage_milli = 0;
    plot->water_need_milli_mm_day = 0;
    plot->light_need_milli_hours_day = 0;
  }
}
// First distinct plot that can take another
// channel without a degree diagnostic (not an
// flow_meter), excluding the given id; "" when none.
inline std::string anchor_plot170(const Farm170& farm,
                                  const std::string& exclude) {
  for (const Plot170* plot : distinct_plots170(farm))
    if (plot->id != exclude &&
        plot->kind != PlotKind170::FlowMeter)
      return plot->id;
  return "";
}
inline std::string unique_channel_id170(
    const Farm170& farm, const std::string& base) {
  if (farm.find_channel(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (farm.find_channel(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_plot_id170(
    const Farm170& farm, const std::string& base) {
  if (farm.find_plot(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (farm.find_plot(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / lining / farm_kind contradictions
// and settle seepage on flow times seepage
// share, so a
// channel heal creates no TopologyConflict,
// SeepageConflict or CapacityExceeded.
inline void settle_channel170(Farm170* farm, Channel170* channel) {
  if (channel->from_plot == channel->to_plot) {
    std::string target = anchor_plot170(*farm, channel->from_plot);
    if (target.empty()) {
      for (const Plot170* plot : distinct_plots170(*farm))
        if (plot->id != channel->from_plot) {
          target = plot->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_plot_id170(*farm, "heal_meter");
      farm->plots.push_back(make_plot170(
          target, "Heal flow meter", PlotKind170::FlowMeter, 0, 0,
          farm->irrigation_pressure_milli_kpa, 1000000, 0));
    } else {
      Plot170* plot = mutable_plot170(farm, target);
      if (plot != nullptr && plot->kind == PlotKind170::FlowMeter &&
          plot_degree170(*farm, target) >= 1) {
        plot->kind = PlotKind170::Junction;
        settle_plot170(plot);
      }
    }
    channel->to_plot = target;
  }
  if (channel->kind == ChannelKind170::Lateral &&
      farm->kind != FarmKind170::Rainfed &&
      farm->kind != FarmKind170::Hydroponic &&
      farm->kind != FarmKind170::Allotment &&
      farm->kind != FarmKind170::Orchard)
    channel->kind = ChannelKind170::Connector;
  if (channel->lining == Lining170::DripLine &&
      farm->kind != FarmKind170::Greenhouse &&
      farm->kind != FarmKind170::Hydroponic &&
      farm->kind != FarmKind170::Allotment)
    channel->lining = Lining170::Concrete;
  if (farm->kind == FarmKind170::Greenhouse &&
      channel->lining != Lining170::DripLine)
    channel->lining = Lining170::DripLine;
  channel->length_milli_km =
      clamp170(channel->length_milli_km, 1, kMaxLengthMilliKm170);
  channel->gate_count_milli = clamp170(
      (channel->gate_count_milli + 500) / 1000 * 1000,
      kMinGateCountMilli170, kMaxGateCountMilli170);
  channel->channel_section_milli_m2 = clamp170(
      channel->channel_section_milli_m2,
      kMinChannelSectionMilliM2170,
      kMaxChannelSectionMilliM2170);
  channel->pressure_rating_milli_kpa = clamp170(
      channel->pressure_rating_milli_kpa, 0,
      kMaxPressureRatingMilliKpa170);
  std::int64_t rating_cap = kMaxPressureRatingMilliKpa170;
  if (farm->kind == FarmKind170::Pasture)
    rating_cap = kMaxPasturePressureRatingMilliKpa170;
  if (farm->kind == FarmKind170::Paddy)
    rating_cap = kMaxPaddyPressureRatingMilliKpa170;
  if (channel->pressure_rating_milli_kpa > rating_cap)
    channel->pressure_rating_milli_kpa = rating_cap;
  if (channel->pressure_rating_milli_kpa <
          farm->irrigation_pressure_milli_kpa &&
      farm->irrigation_pressure_milli_kpa <= rating_cap &&
      farm->irrigation_pressure_milli_kpa >=
          kMinIrrigationPressureMilliKpa170)
    channel->pressure_rating_milli_kpa =
        farm->irrigation_pressure_milli_kpa;
  channel->seepage_share_milli_permille = clamp170(
      channel->seepage_share_milli_permille, 0,
      kMaxSeepageShareMilliPermille170);
  if (farm->kind == FarmKind170::Greenhouse &&
      channel->seepage_share_milli_permille >
          kMaxGreenhouseSeepageShareMilliPermille170)
    channel->seepage_share_milli_permille =
        kMaxGreenhouseSeepageShareMilliPermille170;
  channel->flow_milli_m3_day =
      clamp170(channel->flow_milli_m3_day, 0, kMaxChannelFlowMilliM3Day170);
  channel->flow_capacity_milli_m3_day =
      clamp170(channel->flow_capacity_milli_m3_day, 0, kMaxChannelFlowMilliM3Day170);
  if (channel->flow_milli_m3_day > channel->flow_capacity_milli_m3_day)
    channel->flow_capacity_milli_m3_day = channel->flow_milli_m3_day;
  const Plot170* from = farm->find_plot(channel->from_plot);
  const Plot170* to = farm->find_plot(channel->to_plot);
  if (from != nullptr && to != nullptr) {
    if (channel->kind == ChannelKind170::SluiceLink &&
        from->kind != PlotKind170::Sluice &&
        to->kind != PlotKind170::Sluice)
      channel->kind = ChannelKind170::Connector;
    if (channel->kind == ChannelKind170::BuriedPipe &&
        from->kind != PlotKind170::Pump &&
        from->kind != PlotKind170::DistributionHub &&
        to->kind != PlotKind170::Pump &&
        to->kind != PlotKind170::DistributionHub)
      channel->kind = ChannelKind170::Connector;
  }
  channel->seepage_milli_m3_day = clamp170(expected_seepage170(*channel), 0,
                                 kMaxSeepageMilliM3Day170);
}
// Placeholder connector channel between two plots, authored
// clean for the farm farm_kind (kind, lining,
// pressure rating at irrigation pressure,
// seepage settled, flow
// under capacity, signature new in the farm).
inline Channel170 placeholder_connector_channel170(
    const Farm170& farm, const std::string& from,
    const std::string& to) {
  Lining170 lining = Lining170::Concrete;
  std::int64_t circuits = 2000;
  if (farm.kind == FarmKind170::Greenhouse)
    lining = Lining170::DripLine;
  if (farm.kind == FarmKind170::Pasture) {
    lining = Lining170::SteelPipe;
    circuits = 1000;
  }
  if (farm.kind == FarmKind170::Paddy) {
    lining = Lining170::PvcPipe;
    circuits = 1000;
  }
  const std::int64_t rating = clamp170(
      farm.irrigation_pressure_milli_kpa,
      kMinIrrigationPressureMilliKpa170,
      kMaxPressureRatingMilliKpa170);
  const std::int64_t share =
      farm.kind == FarmKind170::Greenhouse ? 10000 : 20000;
  Channel170 channel = make_channel170(
      unique_channel_id170(farm, "heal_tie"), "Heal connector",
      ChannelKind170::Connector, lining, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Channel170* existing : distinct_channels170(farm))
    signatures.insert(channel_signature170(*existing));
  while (signatures.find(channel_signature170(channel)) !=
         signatures.end()) {
    channel.length_milli_km += 1000;
  }
  return channel;
}
// Component representative plot ids (first
// non-flow_meter plot per component where one
// exists), in plot-table order.
inline std::vector<std::string> component_anchors170(
    const Farm170& farm) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> plot_ids;
  for (const Plot170* plot : distinct_plots170(farm))
    plot_ids.insert(plot->id);
  for (const Channel170* channel :
       distinct_channels170(farm)) {
    if (plot_ids.find(channel->from_plot) == plot_ids.end() ||
        plot_ids.find(channel->to_plot) == plot_ids.end())
      continue;
    adjacency[channel->from_plot].push_back(channel->to_plot);
    adjacency[channel->to_plot].push_back(channel->from_plot);
  }
  std::vector<std::string> anchors;
  std::set<std::string> visited;
  for (const Plot170* plot : distinct_plots170(farm)) {
    if (adjacency.find(plot->id) == adjacency.end()) continue;
    if (!visited.insert(plot->id).second) continue;
    std::vector<std::string> members;
    std::vector<std::string> stack;
    stack.push_back(plot->id);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      members.push_back(at);
      for (const std::string& next : adjacency[at])
        if (visited.insert(next).second) stack.push_back(next);
    }
    std::string anchor = members.front();
    for (const std::string& member : members) {
      const Plot170* member_plot = farm.find_plot(member);
      if (member_plot != nullptr &&
          member_plot->kind != PlotKind170::FlowMeter) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first170(State170* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err170("NullTarget", "heal_first");
  const std::vector<Diagnostic170> diagnostics =
      diagnostics170(*state);
  if (diagnostics.empty())
    return detail::err170("NoDiagnostic", "heal_first");
  const Diagnostic170 first = diagnostics.front();
  State170 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind170::CapacityExceeded: {
      if (first.entity == "farms") {
        candidate.capacity = std::min<std::size_t>(
            kMaxFarms170, candidate.farms.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "channel") {
        Farm170& farm = candidate.farms[first.index];
        Channel170& channel =
            farm.channels[first.sub_index];
        const std::int64_t was =
            channel.flow_capacity_milli_m3_day;
        detail::settle_channel170(&farm, &channel);
        action = "raised placeholder "
                 "flow_capacity_milli_m3_day to " +
                 std::to_string(
                     channel.flow_capacity_milli_m3_day) +
                 " for channel " + channel.id + " in " +
                 farm.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "plot") {
        Farm170& farm = candidate.farms[first.index];
        Plot170& plot = farm.plots[first.sub_index];
        const std::int64_t was_net_flow =
            plot.net_flow_milli_m3_day;
        const std::int64_t was_stored =
            plot.stored_water_milli_m3;
        detail::settle_plot170(&plot);
        action = "settled placeholder net_flow_milli_m3_day " +
                 std::to_string(plot.net_flow_milli_m3_day) +
                 " and stored_water_milli_m3 " +
                 std::to_string(plot.stored_water_milli_m3) +
                 " within authored capacity for plot " +
                 plot.id + " in " + farm.id + " (was net flow " +
                 std::to_string(was_net_flow) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "plots") {
        candidate.max_plots_per_farm =
            std::min<std::size_t>(
                kMaxPlotsPerFarm170,
                candidate.farms[first.index].plots.size());
        action = "raised authored max_plots_per_farm to " +
                 std::to_string(
                     candidate.max_plots_per_farm) +
                 " (disclosed placeholder)";
      } else if (first.reference == "channels") {
        candidate.max_channels_per_farm =
            std::min<std::size_t>(
                kMaxChannelsPerFarm170,
                candidate.farms[first.index]
                    .channels.size());
        action = "raised authored max_channels_per_farm "
                 "to " +
                 std::to_string(
                     candidate.max_channels_per_farm) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length170(candidate.farms[first.index]);
        candidate.max_total_length_per_farm =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_farm to " +
            std::to_string(
                candidate.max_total_length_per_farm) +
            " (disclosed placeholder)";
      } else {
        Farm170& farm = candidate.farms[first.index];
        const std::int64_t was =
            farm.daily_water_capacity_milli_m3;
        detail::settle_farm170(&farm);
        action = "raised placeholder "
                 "daily_water_capacity_milli_m3 to " +
                 std::to_string(
                     farm.daily_water_capacity_milli_m3) +
                 " for " + farm.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind170::DuplicateFarmId: {
      action = "dropped duplicate farm row " + first.subject +
               " (disclosed placeholder)";
      candidate.farms.erase(
          candidate.farms.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind170::EmptyFarmName: {
      Farm170& farm = candidate.farms[first.index];
      farm.name = "Unnamed farm";
      action = "authored placeholder farm name for " +
               farm.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind170::ParameterOutOfRange: {
      Farm170& farm = candidate.farms[first.index];
      if (first.entity == "farm") {
        for (const detail::ParamDomain170& domain :
             detail::farm_domains170(farm)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::farm_field170(&farm, domain.field);
          const std::int64_t placeholder = detail::clamp170(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for " +
                   farm.id + " (was " +
                   std::to_string(domain.value) +
                   ", farm_kind window, water balance and "
                   "capacity settled, disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_farm170(&farm);
      } else if (first.entity == "plot") {
        Plot170& plot = farm.plots[first.sub_index];
        const std::string field =
            first.reference.substr(plot.id.size() + 1);
        for (const detail::ParamDomain170& domain :
             detail::plot_domains170(plot)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::plot_field170(&plot, domain.field);
          const std::int64_t placeholder = detail::clamp170(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for plot " +
                   plot.id + " in " + farm.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_plot170(&plot);
      } else {
        Channel170& channel =
            farm.channels[first.sub_index];
        const std::string field =
            first.reference.substr(channel.id.size() + 1);
        for (const detail::ParamDomain170& domain :
             detail::channel_domains170(channel)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::channel_field170(&channel, domain.field);
          const std::int64_t placeholder = detail::clamp170(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) +
                   " for channel " + channel.id + " in " +
                   farm.id + " (was " +
                   std::to_string(domain.value) +
                   ", seepage settled, disclosed "
                   "placeholder)";
          *target = placeholder;
        }
        detail::settle_channel170(&farm, &channel);
      }
      break;
    }
    case DiagnosticKind170::FarmKindConflict: {
      Farm170& farm = candidate.farms[first.index];
      const FarmKindRange170 range =
          farm_kind_range170(farm.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp170(*target, lo, hi);
        if (placeholder == *target) return;
        if (!fixes.empty()) fixes += ", ";
        fixes += std::string(name) + " " +
                 std::to_string(placeholder) + " (was " +
                 std::to_string(*target) + ")";
        *target = placeholder;
      };
      fix("cultivated_area_milli_ha",
          &farm.cultivated_area_milli_ha, range.area_lo,
          range.area_hi);
      fix("annual_rainfall_milli_cm",
          &farm.annual_rainfall_milli_cm, range.rainfall_lo,
          range.rainfall_hi);
      fix("recycled_share_milli_permille",
          &farm.recycled_share_milli_permille, range.recycled_lo,
          range.recycled_hi);
      fix("irrigation_pressure_milli_kpa",
          &farm.irrigation_pressure_milli_kpa, range.pressure_lo,
          range.pressure_hi);
      fix("temperature_milli_c", &farm.temperature_milli_c,
          range.temperature_lo, range.temperature_hi);
      detail::settle_farm170(&farm);
      action = "authored placeholder " + fixes + " for " +
               farm.id + " farm_kind " +
               farm_kind_name170(farm.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind170::DuplicatePlotId: {
      Farm170& farm = candidate.farms[first.index];
      action = "dropped duplicate plot row " +
               farm.plots[first.sub_index].id + " in " +
               farm.id + " (disclosed placeholder)";
      farm.plots.erase(farm.plots.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind170::DuplicateChannel: {
      Farm170& farm = candidate.farms[first.index];
      Channel170& channel = farm.channels[first.sub_index];
      if (first.reference == channel.id + ":id") {
        action = "dropped duplicate channel row " + channel.id +
                 " in " + farm.id +
                 " (disclosed placeholder)";
        farm.channels.erase(farm.channels.begin() +
                               static_cast<std::ptrdiff_t>(
                                   first.sub_index));
      } else {
        // Length is part of the signature; pick the
        // first length whose signature is new in this
        // farm, seepage settled.
        std::set<std::string> signatures;
        for (std::size_t s = 0; s < farm.channels.size();
             ++s)
          if (s != first.sub_index)
            signatures.insert(detail::channel_signature170(
                farm.channels[s]));
        const std::int64_t was = channel.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm170; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Channel170 probe = channel;
          if (up <= kMaxLengthMilliKm170) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::channel_signature170(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::channel_signature170(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        channel.length_milli_km = placeholder;
        detail::settle_channel170(&farm, &channel);
        action = "authored placeholder length_milli_km " +
                 std::to_string(channel.length_milli_km) +
                 " for channel " + channel.id + " in " +
                 farm.id + " (was " + std::to_string(was) +
                 ", seepage settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind170::TopologyConflict:
    case DiagnosticKind170::SeepageConflict: {
      Farm170& farm = candidate.farms[first.index];
      if (first.entity == "plot") {
        Plot170& plot = farm.plots[first.sub_index];
        if (first.reference == plot.id + ":kind") {
          const PlotKind170 was = plot.kind;
          plot.kind = was == PlotKind170::FlowMeter
                          ? PlotKind170::Junction
                          : PlotKind170::FlowMeter;
          detail::settle_plot170(&plot);
          action = "authored placeholder kind " +
                   std::string(plot_kind_name170(plot.kind)) +
                   " for plot " + plot.id + " in " + farm.id +
                   " (was " + plot_kind_name170(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_flow =
              plot.net_flow_milli_m3_day;
          detail::settle_plot170(&plot);
          action = "settled placeholder net-flow/reservoir/crop "
                   "for plot " +
                   plot.id + " in " + farm.id +
                   " (net_flow_milli_m3_day " +
                   std::to_string(plot.net_flow_milli_m3_day) +
                   " was " + std::to_string(was_net_flow) +
                   ", stored_water_milli_m3 " +
                   std::to_string(
                       plot.stored_water_milli_m3) +
                   ", water_capacity_milli_m3 " +
                   std::to_string(
                       plot.water_capacity_milli_m3) +
                   ", disclosed placeholder)";
        }
      } else {
        Channel170& channel =
            farm.channels[first.sub_index];
        detail::settle_channel170(&farm, &channel);
        action = "authored placeholder kind/lining/"
                 "rating/loss-share/circuit/loss settlement "
                 "for channel " +
                 channel.id + " in " + farm.id + " (kind " +
                 channel_kind_name170(channel.kind) +
                 ", lining " +
                 lining_name170(channel.lining) +
                 ", seepage_milli_m3_day " +
                 std::to_string(channel.seepage_milli_m3_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind170::WaterImbalance: {
      Farm170& farm = candidate.farms[first.index];
      const std::int64_t was_consumption =
          farm.crop_water_use_milli_m3_day;
      detail::rebalance_water170(&farm);
      action = "rebalanced placeholder "
               "crop_water_use_milli_m3_day to " +
               std::to_string(farm.crop_water_use_milli_m3_day) +
               " for " + farm.id + " (was " +
               std::to_string(was_consumption) +
               ", water supply equals crop water use plus water losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind170::DanglingPlot: {
      Farm170& farm = candidate.farms[first.index];
      Channel170& channel = farm.channels[first.sub_index];
      const std::string was_from = channel.from_plot;
      const std::string was_to = channel.to_plot;
      const auto repoint = [&farm](std::string* meter,
                                      const std::string& other) {
        if (farm.find_plot(*meter) != nullptr) return;
        std::string target =
            detail::anchor_plot170(farm, other);
        if (target.empty() || target == *meter) {
          // Author the missing plot as a placeholder
          // flow_meter (degree one once attached).
          farm.plots.push_back(make_plot170(
              *meter, *meter, PlotKind170::FlowMeter, 0, 0,
              farm.irrigation_pressure_milli_kpa, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&channel.from_plot, channel.to_plot);
      repoint(&channel.to_plot, channel.from_plot);
      detail::settle_channel170(&farm, &channel);
      action = "repointed placeholder plots of channel " +
               channel.id + " in " + farm.id + " from " +
               was_from + "->" + was_to + " to " +
               channel.from_plot + "->" + channel.to_plot +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind170::IsolatedPlot: {
      Farm170& farm = candidate.farms[first.index];
      Plot170& plot = farm.plots[first.sub_index];
      std::string target =
          detail::anchor_plot170(farm, plot.id);
      if (target.empty()) {
        for (const Plot170* other : distinct_plots170(farm))
          if (other->id != plot.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_plot_id170(farm,
                                           "heal_meter");
        farm.plots.push_back(make_plot170(
            target, "Heal flow meter", PlotKind170::FlowMeter, 0,
            0, farm.irrigation_pressure_milli_kpa, 1000000, 0));
      }
      const Channel170 tie =
          detail::placeholder_connector_channel170(farm, plot.id,
                                           target);
      farm.channels.push_back(tie);
      std::string rekind;
      if (plot.kind == PlotKind170::Junction) {
        plot.kind = PlotKind170::FlowMeter;
        detail::settle_plot170(&plot);
        rekind = ", plot rekinded junction to flow_meter";
      }
      Plot170* target_plot =
          detail::mutable_plot170(&farm, target);
      if (target_plot != nullptr &&
          target_plot->kind == PlotKind170::FlowMeter &&
          plot_degree170(farm, target) > 1) {
        target_plot->kind = PlotKind170::Junction;
        detail::settle_plot170(target_plot);
        rekind += ", target rekinded flow_meter to junction";
      }
      action = "authored placeholder connector channel " +
               tie.id + " from isolated plot " + plot.id +
               " to " + target + " in " + farm.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind170::DisconnectedComponent: {
      Farm170& farm = candidate.farms[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors170(farm);
      const Channel170 tie =
          detail::placeholder_connector_channel170(farm, anchors[0],
                                           anchors[1]);
      farm.channels.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Plot170* anchor =
            detail::mutable_plot170(&farm, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == PlotKind170::FlowMeter &&
            plot_degree170(farm, anchors[a]) > 1) {
          anchor->kind = PlotKind170::Junction;
          detail::settle_plot170(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded flow_meter to junction";
        }
      }
      action = "authored placeholder connector channel " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               farm.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind170::DroughtRisk:
    case DiagnosticKind170::Waterlogging:
    case DiagnosticKind170::TemperatureConflict: {
      Farm170& farm = candidate.farms[first.index];
      Plot170& plot = farm.plots[first.sub_index];
      const std::int64_t was_moisture =
          plot.soil_moisture_milli_permille;
      const std::int64_t was_temp_min =
          plot.temp_min_milli_c;
      const std::int64_t was_temp_max =
          plot.temp_max_milli_c;
      detail::settle_plot170(&plot);
      if (plot.kind == PlotKind170::CropPlot &&
          plot.crop != Crop170::Fallow) {
        if (farm.temperature_milli_c <
            plot.temp_min_milli_c)
          plot.temp_min_milli_c = farm.temperature_milli_c;
        if (farm.temperature_milli_c >
            plot.temp_max_milli_c)
          plot.temp_max_milli_c = farm.temperature_milli_c;
      }
      action =
          std::string("settled placeholder crop "
                      "definition for plot ") +
          plot.id + " in " + farm.id +
          " (soil_moisture_milli_permille " +
          std::to_string(
              plot.soil_moisture_milli_permille) +
          " was " + std::to_string(was_moisture) +
          ", temp window " +
          std::to_string(plot.temp_min_milli_c) + ".." +
          std::to_string(plot.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state170(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count170(candidate) >= diagnostics.size())
    return detail::err170(
        "HealNotReducing",
        std::string(diagnostic_kind_name170(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name170(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_growth_simulation170() {
  return detail::err170(
      "RuntimeGrowthSimulationRefused",
      "authored_only=true:runtime_growth_simulation=NOT_DONE");
}
inline std::string claim_irrigation_simulation170() {
  return detail::err170(
      "IrrigationSimulationRefused",
      "authored_only=true:irrigation_simulation=NOT_DONE");
}
inline std::string claim_persistence170() {
  return detail::err170("PersistenceRefused",
                        "serialize170=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window170() {
  return detail::err170("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe170(const State170& state) {
  const Summary170 summary = summary170(state);
  return "Agriculture170 farms=" +
         std::to_string(summary.farm_count) + " distinct=" +
         std::to_string(summary.distinct_farm_count) +
         " plots=" + std::to_string(summary.plot_count) +
         " channels=" + std::to_string(summary.channel_count) +
         " total_daily_water_demand_milli_m3=" +
         std::to_string(
             summary.total_daily_water_demand_milli_m3) +
         " mean_daily_water_demand_milli_m3=" +
         std::to_string(
             summary.mean_daily_water_demand_milli_m3) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " crop_plots=" +
         std::to_string(summary.crop_plot_count) +
         " mean_growth_stage_milli=" +
         std::to_string(summary.mean_growth_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_growth_simulation=NOT_DONE "
         "irrigation_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe170 {
  bool drawn = false;
  std::string title;
  std::vector<FarmRow170> farm_rows;
  std::vector<ChannelRow170> channel_rows;
  std::vector<PlotRow170> plot_rows;
  std::vector<Diagnostic170> diagnostics;
  Summary170 summary;
  std::size_t farm_count = 0;
  std::size_t plot_count = 0;
  std::size_t channel_count = 0;
  std::int64_t total_daily_water_demand_milli_m3 = 0;
  std::int64_t mean_daily_water_demand_milli_m3 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t crop_plot_count = 0;
  std::int64_t mean_growth_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult170 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t connectivity_bars_shown = 0;
  std::size_t channel_strips_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t farm_rows_shown = 0;
  std::size_t channel_rows_shown = 0;
  std::size_t plot_rows_shown = 0;
};

namespace detail {
inline void apply_edit170(State170* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text170(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_farm_id170(
    const State170& state, const std::string& base) {
  if (state.find_farm(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_farm(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note170(
    const FarmEvaluation170& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateFarmId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult170 render_section170(
    State170* state, Probe170* probe = nullptr) {
  SectionResult170 result;
  Probe170 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe170();
  if (state == nullptr) {
    result.error = detail::err170("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Farms / plots & channels (170)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Farms / plots & channels (170)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "encounter157/ecology165; authored_only, "
      "runtime growth simulation NOT_DONE, "
      "irrigation simulation NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##170"))
    detail::apply_edit170(
        state, load_demo170(state),
        "loaded authored demo (11 farm rows, 10 "
        "distinct, 60 plots, 50 channels, 6 named "
        "diagnostics; authored data only, nothing is "
        "grown or irrigated)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##170"))
    detail::apply_edit170(state, clear170(state),
                          "cleared to no farm "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##170")) {
    std::string healed;
    const std::string error = heal_first170(state, &healed);
    detail::apply_edit170(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Rainfed##170")) {
    const std::string id =
        detail::unique_farm_id170(*state, "rainfed");
    Farm170 farm = make_farm170(
        id, id, FarmKind170::Rainfed, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    farm.plots.push_back(make_plot170(
        "source_node", "Water source", PlotKind170::WaterSource,
        -12000000, 0, 10000, 5000000, 4000000));
    farm.plots.push_back(make_plot170(
        "hub_node", "Distribution hub", PlotKind170::DistributionHub,
        0, 0, 10000, 6000000, 0));
    farm.plots.push_back(make_plot170(
        "crop_plot", "Crop plot", PlotKind170::CropPlot, 10000000, 0,
        350000, 3000000, -2500000));
    farm.plots.push_back(make_plot170(
        "reservoir_node", "Reservoir", PlotKind170::Reservoir, 0,
        6000000, 10000, 1000000, -500000, 2000000, 4000000));
    farm.channels.push_back(make_channel170(
        "source_main", "Source main canal", ChannelKind170::MainCanal,
        Lining170::Concrete, "source_node", "hub_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    farm.channels.push_back(make_channel170(
        "crop_feed", "Crop feed", ChannelKind170::Lateral,
        Lining170::Concrete, "hub_node", "crop_plot", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    farm.channels.push_back(make_channel170(
        "reservoir_tie", "Reservoir connector", ChannelKind170::Connector,
        Lining170::Earthen, "hub_node", "reservoir_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit170(
        state, add_farm170(state, farm),
        "added rainfed farm " + id +
            " (water_source/distribution_hub/crop_plot/reservoir plots, "
            "main_canal/lateral/connector channels)");
  }

  const std::vector<FarmRow170> farm_rows =
      farm_rows170(*state);
  const std::vector<ChannelRow170> channel_rows =
      channel_rows170(*state);
  const std::vector<PlotRow170> plot_rows =
      plot_rows170(*state);
  const std::vector<Diagnostic170> diagnostics =
      diagnostics170(*state);
  const Summary170 summary = summary170(*state);
  probe->farm_rows = farm_rows;
  probe->channel_rows = channel_rows;
  probe->plot_rows = plot_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->farm_count = summary.farm_count;
  probe->plot_count = summary.plot_count;
  probe->channel_count = summary.channel_count;
  probe->total_daily_water_demand_milli_m3 =
      summary.total_daily_water_demand_milli_m3;
  probe->mean_daily_water_demand_milli_m3 =
      summary.mean_daily_water_demand_milli_m3;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->crop_plot_count = summary.crop_plot_count;
  probe->mean_growth_stage_milli =
      summary.mean_growth_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu farm definitions (%zu distinct, known "
      "total daily water demand %lld milli m3, mean "
      "daily water demand %lld, total cultivated area "
      "%lld milli ha, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu plots (%zu crop plots, mean growth stage "
      "%lld milli), %zu channels, capacity %zu, "
      "%zu diagnostics (%zu farm, %zu plot, %zu "
      "channel, %zu capacity), summary %s",
      summary.farm_count, summary.distinct_farm_count,
      static_cast<long long>(
          summary.total_daily_water_demand_milli_m3),
      static_cast<long long>(
          summary.mean_daily_water_demand_milli_m3),
      static_cast<long long>(summary.total_cultivated_area_milli_ha),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_farm_count, summary.plot_count,
      summary.crop_plot_count,
      static_cast<long long>(
          summary.mean_growth_stage_milli),
      summary.channel_count, state->capacity,
      summary.diagnostic_count, summary.farm_diag_count,
      summary.plot_diag_count, summary.channel_diag_count,
      summary.capacity_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Connectivity bars: connectivity permille per
  // authored farm row, demand ratio as a marker.
  // Withheld rows are grey and named, never shown
  // as a value.
  if (!state->farms.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->farms.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##agriculture170_connectivity", ImVec2(0.0f, canvas_h),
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
                    "farm (kind, cultivated area, "
                    "annual rainfall)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "connectivity permille (marker: demand "
                    "ratio)");
      const ImU32 farm_kind_colors[8] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 190, 80, 255),
          IM_COL32(120, 200, 120, 255), IM_COL32(90, 180, 170, 255),
          IM_COL32(70, 170, 90, 255),   IM_COL32(170, 120, 220, 255),
          IM_COL32(80, 150, 230, 255),  IM_COL32(220, 220, 150, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->farms.size(); ++i) {
        const Farm170& farm = state->farms[i];
        const bool duplicate = !seen.insert(farm.id).second;
        const FarmEvaluation170 evaluation =
            evaluate_farm170(*state, farm.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, rainfall %lld)",
            farm.id.c_str(),
            farm_kind_name170(farm.kind),
            static_cast<long long>(
                farm.cultivated_area_milli_ha),
            static_cast<long long>(
                farm.annual_rainfall_milli_cm));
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
              static_cast<int>(farm.kind);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * std::min(fraction, 1.0f),
                     bar_max.y),
              farm_kind_colors[color_index]);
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
              detail::withheld_note170(evaluation, duplicate);
        } else {
          note_text =
              std::to_string(evaluation.connectivity_permille) +
              " permille, demand ratio " +
              std::to_string(evaluation.demand_ratio_permille) +
              ", health " +
              std::to_string(evaluation.health_permille) + ", " +
              std::to_string(evaluation.channel_count) +
              " channels, " +
              std::to_string(evaluation.component_count) +
              " component, " +
              std::to_string(evaluation.crop_plot_count) +
              " crop plots, mean growth stage " +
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
        "farms are grey and named, nothing is grown.");
  }

  // Channel strips: one block per distinct channel,
  // width by length, coloured by kind. Withheld
  // farms are grey and named.
  if (!state->farms.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->farms.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##agriculture170_channels", ImVec2(0.0f, canvas_h), true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float plot_x = origin.x + label_w;
      const float plot_w = std::max(
          80.0f,
          ImGui::GetContentRegionAvail().x - label_w - 500.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "farm (plots, channels, components)");
      draw->AddText(ImVec2(plot_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "channel blocks by kind, width = length");
      const ImU32 kind_colors[6] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 210, 90, 255),
          IM_COL32(90, 180, 230, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->farms.size(); ++i) {
        const Farm170& farm = state->farms[i];
        const bool duplicate = !seen.insert(farm.id).second;
        const FarmEvaluation170 evaluation =
            evaluate_farm170(*state, farm.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu plots, %zu channels, %zu components)",
            farm.id.c_str(), evaluation.plot_count,
            evaluation.channel_count, evaluation.component_count);
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 plot_min(plot_x, y + 4.0f);
        const ImVec2 plot_max(plot_x + plot_w, y + strip_h - 6.0f);
        draw->AddRectFilled(plot_min, plot_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld &&
            evaluation.total_length_milli_km > 0) {
          float cursor = plot_x;
          for (const Channel170* channel :
               distinct_channels170(farm)) {
            const float block_w =
                plot_w *
                static_cast<float>(channel->length_milli_km) /
                static_cast<float>(
                    evaluation.total_length_milli_km);
            const int color_index =
                static_cast<int>(channel->kind);
            draw->AddRectFilled(
                ImVec2(cursor, plot_min.y),
                ImVec2(cursor + block_w, plot_max.y),
                kind_colors[color_index]);
            draw->AddRect(ImVec2(cursor, plot_min.y),
                          ImVec2(cursor + block_w, plot_max.y),
                          IM_COL32(20, 22, 28, 255), 0.0f, 0, 1.0f);
            if (block_w > 44.0f)
              draw->AddText(ImVec2(cursor + 3.0f, y + 7.0f),
                            IM_COL32(20, 22, 28, 255),
                            channel->id.c_str());
            cursor += block_w;
          }
        }
        draw->AddRect(plot_min, plot_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0, 1.0f);
        std::string note_text;
        if (duplicate || evaluation.withheld) {
          note_text =
              detail::withheld_note170(evaluation, duplicate);
        } else {
          note_text = std::to_string(evaluation.channel_count) +
                      " channels, total length " +
                      std::to_string(
                          evaluation.total_length_milli_km) +
                      " milli km";
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s", note_text.c_str());
        draw->AddText(ImVec2(plot_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.channel_strips_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Channel strips: authored channels only "
        "(main_canal orange, lateral yellow, "
        "connector blue, sluice_link grey, "
        "buried_pipe purple, spur_ditch red); "
        "withheld farms are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic170& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!farm_rows.empty() &&
      ImGui::BeginTable("##agriculture170_farms_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Farm",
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
    ImGui::TableSetupColumn("Plots / channels",
                            ImGuiTableColumnFlags_WidthFixed,
                            150.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const FarmRow170& row : farm_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.farm_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.kind.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld milli ha, %lld milli cm",
                  static_cast<long long>(
                      row.cultivated_area_milli_ha),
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
      ImGui::Text("%zu / %zu", row.plot_count, row.channel_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text170(row.status);
      ++result.farm_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!channel_rows.empty() &&
      ImGui::BeginTable("##agriculture170_channels_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Farm",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Channel",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Kind / lining",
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
    for (const ChannelRow170& row : channel_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.farm_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.channel_id.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%s / %s", row.kind.c_str(),
                  row.lining.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%s -> %s", row.from_plot.c_str(),
                  row.to_plot.c_str());
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld milli km",
                  static_cast<long long>(row.length_milli_km));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text(
          "%lld milli kPa / %lld milli m3/day",
          static_cast<long long>(row.pressure_rating_milli_kpa),
          static_cast<long long>(row.flow_milli_m3_day));
      ImGui::TableSetColumnIndex(6);
      detail::status_text170(row.status);
      ++result.channel_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Crop plot table: authored crop definitions
  // (crop, growth stage, soil moisture, water /
  // light need, temperature window) per crop
  // plot; fallow plots are in the plot rows.
  {
    std::size_t crop_rows = 0;
    for (const PlotRow170& row : plot_rows)
      if (row.kind == "crop_plot") ++crop_rows;
    if (crop_rows > 0 &&
        ImGui::BeginTable("##agriculture170_crop_plots_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Farm",
                              ImGuiTableColumnFlags_WidthFixed,
                              190.0f);
      ImGui::TableSetupColumn("Plot",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("Crop",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / moisture",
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
      for (const PlotRow170& row : plot_rows) {
        if (row.kind != "crop_plot") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.farm_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.plot_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.crop.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.growth_stage_milli),
            static_cast<long long>(
                row.soil_moisture_milli_permille));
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
        detail::status_text170(row.status);
        ++result.plot_rows_shown;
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
  probe->footer = describe170(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::agriculture170
