#pragma once

// Shuttleforge editor, 166th cut B group
// (2026-12-27): editor water-body / river
// definition upgrade (water-body definitions,
// reach / tributary table and flow-balance
// diagnostics data layer), mounted as a section
// of the existing Water Bodies panel (panels81
// draw_water_bodies over water68, below the
// water68 settings / body rows / selected-body
// editor / side-profile canvas / report), not a
// new panel: the Water Bodies panel already
// authors water68 bodies, so the upgraded
// definitions live beside them. Registry stays
// 68, the editor i18n table stays 114 entries
// and the CJK atlas merge stays 359 (English
// section copy, ripple zero asserted in tests).
// editor_app.cpp unchanged.
//
// What this adds over water68 (which authors flat
// float body rows with structural refusals only,
// no river network, no flow conservation and no
// connectivity figure):
//   - water-body definitions: id / name /
//     category (river, stream, lake, pond,
//     wetland, waterfall, reservoir or ocean)
//     with authored parameters in stated legal
//     domains, all integer milli-units -- surface
//     elevation in milli m [-500000, 9000000],
//     surface area in milli km^2
//     [1, 400000000000], mean depth in milli m
//     [0, 11000000], volume and authored capacity
//     volume in milli km^3 [0, 2000000000000],
//     inflow / outflow / evaporation in milli
//     m^3/s [0, 1000000000], salinity in milli
//     ppt [0, 400000] and temperature in milli
//     deg C [-10000, 60000]. A parameter outside
//     its legal domain is a ParameterOutOfRange
//     diagnostic, never clamped silently; an edit
//     that would author one is refused by name.
//     The category must also agree with the
//     numbers that define it (each category
//     states a legal area / mean-depth /
//     salinity / surface-elevation / temperature
//     window, see category_range166), else
//     CategoryConflict. Authored flow must
//     conserve exactly: inflow equals outflow
//     plus evaporation, else FlowImbalance;
//     authored volume over the authored capacity
//     volume is VolumeOverLimit;
//   - a reach / tributary table per body: reach
//     id, name, kind (main_stem / tributary /
//     distributary / canal / spillway), flow
//     regime (perennial / seasonal / ephemeral /
//     tidal / frozen), a flows_into confluence
//     reference (another reach id in the same
//     body, or empty for the outlet reach) and
//     milli parameters with stated legal domains
//     -- length in milli km [1, 10000000], width
//     in milli m [100, 100000000], depth in milli
//     m [0, 1000000], gradient in milli m per km
//     [0, 1000000], discharge in milli m^3/s
//     [0, 1000000000] and velocity in milli m/s
//     [0, 30000]. A flows_into naming no reach in
//     the body is DanglingConfluence; a confluence
//     chain that loops is ConfluenceCycle (one
//     diagnostic per body). Kind / regime
//     contradictions (a frozen reach authored
//     moving, a tidal reach outside an ocean or
//     wetland body, a spillway outside a
//     reservoir or lake body, a canal steeper
//     than 10000 milli m per km) are
//     ReachConflict; authored discharge that
//     disagrees with velocity * width * depth
//     continuity beyond ten percent plus 1000
//     milli m^3/s is ContinuityConflict; a reach
//     discharge over its kind cap is
//     VolumeOverLimit; duplicate reach ids and
//     duplicate reach signatures are named;
//   - pure-function water summary: reach total,
//     tributary count, total reach length, mean
//     velocity and gradient, outlet and tributary
//     discharge, flow-balance residual, volume
//     ratio in permille (volume over authored
//     capacity volume), distinct kind / regime
//     counts and a connectivity index in permille
//     (reach richness plus kind and regime
//     breadth, capped), plus a health figure
//     (connectivity minus half the volume ratio,
//     capped), withheld by name under a diagnostic
//     that makes the figure untrustworthy, never
//     guessed. An empty name does not withhold a
//     figure. This is authored-data arithmetic,
//     not a hydrology simulation;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / shop158 /
//     craft159 / loot160 / buff161 / weather162 /
//     vehicle163 / building164 / ecology165
//     paradigm), 13 kinds: duplicate body id,
//     empty body name, parameter out of range,
//     category conflict, duplicate reach id,
//     duplicate reach, reach conflict, continuity
//     conflict, flow imbalance, dangling
//     confluence, confluence cycle, volume over
//     limit and authored capacity exceeded (body
//     rows, reaches per body, total discharge per
//     body). Each is named and can be healed
//     one at a time, strictly reducing the count,
//     until summary ok; placeholder heals are
//     disclosed in the healed line;
//   - every edit transactional: the candidate is
//     validated whole and refused by name if it
//     would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize166). Pre-existing
//     diagnostics never block unrelated edits or
//     heals; category and every body parameter
//     are authored atomically, and a reach's kind,
//     regime, confluence and parameters are
//     authored atomically, so no intermediate
//     diagnostic is created. Renaming a reach
//     rewrites flows_into references to it in the
//     same candidate;
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings /
//     count / shape / enum / number / range /
//     escape / missing-end / trailing text is
//     refused by name.
//
// Honest limits: runtime hydrology simulation
// NOT_DONE (nothing here simulates flow, waves,
// flooding, erosion, seasons or evaporation,
// moves a surface or touches a game world;
// definitions are authored data and pure
// functions only, and water68 simulated stays
// false), persistence NOT_DONE (serialize166 is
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

namespace wf::editor::water166 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInWaterPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeHydrologySimulationDone =
    false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredWaterOnly = true;
inline constexpr std::size_t kAppPanelCount166 = 68;
inline constexpr std::size_t kI18nEntryCount166 = 114;
inline constexpr std::size_t kCjkMergeCount166 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxBodies166 = 256;
inline constexpr std::size_t kMaxReachesPerBody166 = 512;
inline constexpr std::size_t kMaxIdLength166 = 64;
inline constexpr std::size_t kMaxReachIdLength166 = 48;
inline constexpr std::size_t kMaxNameLength166 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinSurfaceElevationMilliM166 =
    -500000;
inline constexpr std::int64_t kMaxSurfaceElevationMilliM166 =
    9000000;
inline constexpr std::int64_t kMaxAreaMilliKm2_166 =
    400000000000LL;
inline constexpr std::int64_t kMaxMeanDepthMilliM166 =
    11000000;
inline constexpr std::int64_t kMaxVolumeMilliKm3_166 =
    2000000000000LL;
inline constexpr std::int64_t kMaxFlowMilliM3s166 =
    1000000000;
inline constexpr std::int64_t kMaxSalinityMilliPpt166 =
    400000;
inline constexpr std::int64_t kMinTemperatureMilliC166 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC166 =
    60000;
inline constexpr std::int64_t kMaxLengthMilliKm166 =
    10000000;
inline constexpr std::int64_t kMinWidthMilliM166 = 100;
inline constexpr std::int64_t kMaxWidthMilliM166 = 100000000;
inline constexpr std::int64_t kMaxReachDepthMilliM166 =
    1000000;
inline constexpr std::int64_t kMaxGradientMilliMPerKm166 =
    1000000;
inline constexpr std::int64_t kMaxVelocityMilliMps166 =
    30000;
inline constexpr std::int64_t kMaxCanalGradient166 = 10000;

enum class Category166 {
  River,
  Stream,
  Lake,
  Pond,
  Wetland,
  Waterfall,
  Reservoir,
  Ocean,
};

inline const char* category_name166(Category166 category) {
  switch (category) {
    case Category166::River: return "river";
    case Category166::Stream: return "stream";
    case Category166::Lake: return "lake";
    case Category166::Pond: return "pond";
    case Category166::Wetland: return "wetland";
    case Category166::Waterfall: return "waterfall";
    case Category166::Reservoir: return "reservoir";
    case Category166::Ocean: return "ocean";
  }
  return "river";
}

// Window that defines a category. A body authored
// outside its window is a CategoryConflict; heal
// clamps every broken field back into the window
// (disclosed).
struct CategoryRange166 {
  std::int64_t area_lo;
  std::int64_t area_hi;
  std::int64_t depth_lo;
  std::int64_t depth_hi;
  std::int64_t salinity_lo;
  std::int64_t salinity_hi;
  std::int64_t elevation_lo;
  std::int64_t elevation_hi;
  std::int64_t temperature_lo;
  std::int64_t temperature_hi;
};

inline CategoryRange166 category_range166(
    Category166 category) {
  switch (category) {
    case Category166::River:
      return {1000, 5000000, 500, 50000, 0, 5000, -500000,
              6000000, -5000, 40000};
    case Category166::Stream:
      return {1, 100000, 100, 10000, 0, 5000, -500000,
              6000000, -5000, 40000};
    case Category166::Lake:
      return {10000, 400000000, 1000, 1700000, 0, 350000,
              -500000, 6000000, -5000, 45000};
    case Category166::Pond:
      return {1, 10000, 100, 20000, 0, 5000, -500000,
              6000000, -5000, 45000};
    case Category166::Wetland:
      return {100, 50000000, 0, 10000, 0, 35000, -500000,
              4000000, -10000, 45000};
    case Category166::Waterfall:
      return {1, 100000, 0, 50000, 0, 5000, 0, 6000000,
              -5000, 40000};
    case Category166::Reservoir:
      return {1000, 100000000, 1000, 300000, 0, 10000,
              -500000, 6000000, -5000, 45000};
    case Category166::Ocean:
      return {10000000000LL, 400000000000LL, 100000,
              11000000, 20000, 45000, -10000, 10000, -5000,
              40000};
  }
  return {1000, 5000000, 500, 50000, 0, 5000, -500000,
          6000000, -5000, 40000};
}

enum class ReachKind166 {
  MainStem,
  Tributary,
  Distributary,
  Canal,
  Spillway,
};

inline const char* reach_kind_name166(ReachKind166 kind) {
  switch (kind) {
    case ReachKind166::MainStem: return "main_stem";
    case ReachKind166::Tributary: return "tributary";
    case ReachKind166::Distributary: return "distributary";
    case ReachKind166::Canal: return "canal";
    case ReachKind166::Spillway: return "spillway";
  }
  return "main_stem";
}

// Per-kind discharge cap, milli m^3/s. A main stem
// carries a river; a canal never does. Over the
// cap is VolumeOverLimit.
inline std::int64_t discharge_cap166(ReachKind166 kind) {
  switch (kind) {
    case ReachKind166::MainStem: return 500000000;
    case ReachKind166::Tributary: return 200000000;
    case ReachKind166::Distributary: return 200000000;
    case ReachKind166::Canal: return 10000000;
    case ReachKind166::Spillway: return 100000000;
  }
  return 500000000;
}

enum class FlowRegime166 {
  Perennial,
  Seasonal,
  Ephemeral,
  Tidal,
  Frozen,
};

inline const char* flow_regime_name166(FlowRegime166 regime) {
  switch (regime) {
    case FlowRegime166::Perennial: return "perennial";
    case FlowRegime166::Seasonal: return "seasonal";
    case FlowRegime166::Ephemeral: return "ephemeral";
    case FlowRegime166::Tidal: return "tidal";
    case FlowRegime166::Frozen: return "frozen";
  }
  return "perennial";
}

enum class DiagnosticKind166 {
  DuplicateBodyId,
  EmptyBodyName,
  ParameterOutOfRange,
  CategoryConflict,
  DuplicateReachId,
  DuplicateReach,
  ReachConflict,
  ContinuityConflict,
  FlowImbalance,
  DanglingConfluence,
  ConfluenceCycle,
  VolumeOverLimit,
  CapacityExceeded,
};

inline const char* diagnostic_kind_name166(
    DiagnosticKind166 kind) {
  switch (kind) {
    case DiagnosticKind166::DuplicateBodyId:
      return "DuplicateBodyId";
    case DiagnosticKind166::EmptyBodyName:
      return "EmptyBodyName";
    case DiagnosticKind166::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind166::CategoryConflict:
      return "CategoryConflict";
    case DiagnosticKind166::DuplicateReachId:
      return "DuplicateReachId";
    case DiagnosticKind166::DuplicateReach:
      return "DuplicateReach";
    case DiagnosticKind166::ReachConflict:
      return "ReachConflict";
    case DiagnosticKind166::ContinuityConflict:
      return "ContinuityConflict";
    case DiagnosticKind166::FlowImbalance:
      return "FlowImbalance";
    case DiagnosticKind166::DanglingConfluence:
      return "DanglingConfluence";
    case DiagnosticKind166::ConfluenceCycle:
      return "ConfluenceCycle";
    case DiagnosticKind166::VolumeOverLimit:
      return "VolumeOverLimit";
    case DiagnosticKind166::CapacityExceeded:
      return "CapacityExceeded";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err166(const char* name,
                          const std::string& detail) {
  return std::string("Water166") + name + ":" + detail;
}
inline bool valid_id166(const std::string& id,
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
inline bool blank166(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free166(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp166(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Reach166 {
  std::string id;
  std::string name;
  ReachKind166 kind = ReachKind166::Tributary;
  FlowRegime166 regime = FlowRegime166::Perennial;
  // Confluence: another reach id in the same body,
  // or empty for the outlet reach.
  std::string flows_into;
  std::int64_t length_milli_km = 10000;
  std::int64_t width_milli_m = 10000;
  std::int64_t depth_milli_m = 2000;
  std::int64_t gradient_milli_m_per_km = 2000;
  std::int64_t discharge_milli_m3s = 20000;
  std::int64_t velocity_milli_mps = 1000;
  bool operator==(const Reach166& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           regime == o.regime && flows_into == o.flows_into &&
           length_milli_km == o.length_milli_km &&
           width_milli_m == o.width_milli_m &&
           depth_milli_m == o.depth_milli_m &&
           gradient_milli_m_per_km ==
               o.gradient_milli_m_per_km &&
           discharge_milli_m3s == o.discharge_milli_m3s &&
           velocity_milli_mps == o.velocity_milli_mps;
  }
};

struct Body166 {
  std::string id;
  std::string name;
  Category166 category = Category166::River;
  std::int64_t surface_elevation_milli_m = 500000;
  std::int64_t area_milli_km2 = 2000000;
  std::int64_t mean_depth_milli_m = 3000;
  std::int64_t volume_milli_km3 = 6000;
  // Authored capacity volume, milli km^3; volume
  // over it is VolumeOverLimit.
  std::int64_t capacity_volume_milli_km3 = 12000;
  std::int64_t inflow_milli_m3s = 320000;
  std::int64_t outflow_milli_m3s = 300000;
  std::int64_t evaporation_milli_m3s = 20000;
  std::int64_t salinity_milli_ppt = 500;
  std::int64_t temperature_milli_c = 12000;
  std::vector<Reach166> reaches;
  const Reach166* find_reach(const std::string& reach_id) const {
    for (const Reach166& entry : reaches)
      if (entry.id == reach_id) return &entry;
    return nullptr;
  }
  bool operator==(const Body166& o) const {
    return id == o.id && name == o.name &&
           category == o.category &&
           surface_elevation_milli_m ==
               o.surface_elevation_milli_m &&
           area_milli_km2 == o.area_milli_km2 &&
           mean_depth_milli_m == o.mean_depth_milli_m &&
           volume_milli_km3 == o.volume_milli_km3 &&
           capacity_volume_milli_km3 ==
               o.capacity_volume_milli_km3 &&
           inflow_milli_m3s == o.inflow_milli_m3s &&
           outflow_milli_m3s == o.outflow_milli_m3s &&
           evaporation_milli_m3s == o.evaporation_milli_m3s &&
           salinity_milli_ppt == o.salinity_milli_ppt &&
           temperature_milli_c == o.temperature_milli_c &&
           reaches == o.reaches;
  }
};

struct State166 {
  std::size_t capacity = 64;  // authored body rows
  // Authored reach bound per body.
  std::size_t max_reaches_per_body = 64;
  // Authored total-discharge bound per body, milli
  // m^3/s summed over distinct reaches.
  std::int64_t max_total_discharge_per_body = 2000000000LL;
  std::vector<Body166> bodies;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateBodyId diagnostic, never used.
  const Body166* find_body(const std::string& id) const {
    for (const Body166& body : bodies)
      if (body.id == id) return &body;
    return nullptr;
  }
  bool operator==(const State166& o) const {
    return capacity == o.capacity &&
           max_reaches_per_body == o.max_reaches_per_body &&
           max_total_discharge_per_body ==
               o.max_total_discharge_per_body &&
           bodies == o.bodies && authored_only == o.authored_only;
  }
};

inline State166 make_default_state166() { return State166(); }

inline Reach166 make_reach166(
    const std::string& id, const std::string& name,
    ReachKind166 kind, FlowRegime166 regime,
    const std::string& flows_into,
    std::int64_t length_milli_km, std::int64_t width_milli_m,
    std::int64_t depth_milli_m,
    std::int64_t gradient_milli_m_per_km,
    std::int64_t discharge_milli_m3s,
    std::int64_t velocity_milli_mps) {
  Reach166 reach;
  reach.id = id;
  reach.name = name;
  reach.kind = kind;
  reach.regime = regime;
  reach.flows_into = flows_into;
  reach.length_milli_km = length_milli_km;
  reach.width_milli_m = width_milli_m;
  reach.depth_milli_m = depth_milli_m;
  reach.gradient_milli_m_per_km = gradient_milli_m_per_km;
  reach.discharge_milli_m3s = discharge_milli_m3s;
  reach.velocity_milli_mps = velocity_milli_mps;
  return reach;
}

inline Body166 make_body166(
    const std::string& id, const std::string& name,
    Category166 category,
    std::int64_t surface_elevation_milli_m,
    std::int64_t area_milli_km2,
    std::int64_t mean_depth_milli_m,
    std::int64_t volume_milli_km3,
    std::int64_t capacity_volume_milli_km3,
    std::int64_t inflow_milli_m3s,
    std::int64_t outflow_milli_m3s,
    std::int64_t evaporation_milli_m3s,
    std::int64_t salinity_milli_ppt,
    std::int64_t temperature_milli_c) {
  Body166 body;
  body.id = id;
  body.name = name;
  body.category = category;
  body.surface_elevation_milli_m = surface_elevation_milli_m;
  body.area_milli_km2 = area_milli_km2;
  body.mean_depth_milli_m = mean_depth_milli_m;
  body.volume_milli_km3 = volume_milli_km3;
  body.capacity_volume_milli_km3 = capacity_volume_milli_km3;
  body.inflow_milli_m3s = inflow_milli_m3s;
  body.outflow_milli_m3s = outflow_milli_m3s;
  body.evaporation_milli_m3s = evaporation_milli_m3s;
  body.salinity_milli_ppt = salinity_milli_ppt;
  body.temperature_milli_c = temperature_milli_c;
  return body;
}

// ---- Pure-function data layer ----------------------
// Pure functions of the authored rows. Distinct
// reaches are first rows per reach id; duplicate
// reach rows never contribute.
inline std::vector<const Reach166*> distinct_reaches166(
    const Body166& body) {
  std::vector<const Reach166*> out;
  std::set<std::string> seen;
  for (const Reach166& reach : body.reaches)
    if (seen.insert(reach.id).second) out.push_back(&reach);
  return out;
}

inline std::size_t reach_kind_count166(const Body166& body,
                                       ReachKind166 kind) {
  std::size_t count = 0;
  for (const Reach166* reach : distinct_reaches166(body))
    if (reach->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_kind_count166(const Body166& body) {
  std::set<int> seen;
  for (const Reach166* reach : distinct_reaches166(body))
    seen.insert(static_cast<int>(reach->kind));
  return seen.size();
}

inline std::size_t distinct_regime_count166(
    const Body166& body) {
  std::set<int> seen;
  for (const Reach166* reach : distinct_reaches166(body))
    seen.insert(static_cast<int>(reach->regime));
  return seen.size();
}

inline std::int64_t total_discharge166(const Body166& body) {
  std::int64_t total = 0;
  for (const Reach166* reach : distinct_reaches166(body))
    total += reach->discharge_milli_m3s;
  return total;
}

inline std::int64_t total_length166(const Body166& body) {
  std::int64_t total = 0;
  for (const Reach166* reach : distinct_reaches166(body))
    total += reach->length_milli_km;
  return total;
}

// Discharge leaving through outlet reaches (empty
// flows_into), milli m^3/s.
inline std::int64_t outlet_discharge166(const Body166& body) {
  std::int64_t total = 0;
  for (const Reach166* reach : distinct_reaches166(body))
    if (reach->flows_into.empty())
      total += reach->discharge_milli_m3s;
  return total;
}

inline std::int64_t tributary_discharge166(
    const Body166& body) {
  std::int64_t total = 0;
  for (const Reach166* reach : distinct_reaches166(body))
    if (reach->kind == ReachKind166::Tributary)
      total += reach->discharge_milli_m3s;
  return total;
}

// Mean reach velocity, milli m/s; zero with no
// reaches.
inline std::int64_t mean_velocity166(const Body166& body) {
  const std::size_t count = distinct_reaches166(body).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Reach166* reach : distinct_reaches166(body))
    total += reach->velocity_milli_mps;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_gradient166(const Body166& body) {
  const std::size_t count = distinct_reaches166(body).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Reach166* reach : distinct_reaches166(body))
    total += reach->gradient_milli_m_per_km;
  return total / static_cast<std::int64_t>(count);
}

// Inflow minus outflow minus evaporation, milli
// m^3/s; zero is exact authored conservation.
inline std::int64_t flow_residual166(const Body166& body) {
  return body.inflow_milli_m3s - body.outflow_milli_m3s -
         body.evaporation_milli_m3s;
}

// Volume over authored capacity volume, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t volume_ratio_permille166(
    const Body166& body) {
  if (body.capacity_volume_milli_km3 <= 0) return 0;
  return body.volume_milli_km3 * 1000 /
         body.capacity_volume_milli_km3;
}

// Continuity discharge velocity * width * depth in
// milli m^3/s: (milli m/s * milli m * milli m) /
// 1000000. Only meaningful inside the legal
// domains; outside them the authored discharge is
// returned so no continuity diagnostic is stacked
// on a ParameterOutOfRange.
inline std::int64_t expected_discharge166(
    const Reach166& reach) {
  if (reach.velocity_milli_mps < 0 ||
      reach.velocity_milli_mps > kMaxVelocityMilliMps166 ||
      reach.width_milli_m < kMinWidthMilliM166 ||
      reach.width_milli_m > kMaxWidthMilliM166 ||
      reach.depth_milli_m < 0 ||
      reach.depth_milli_m > kMaxReachDepthMilliM166)
    return reach.discharge_milli_m3s;
  return reach.velocity_milli_mps * reach.width_milli_m *
         reach.depth_milli_m / 1000000;
}

// Connectivity index in permille: reach richness
// (30 per distinct reach) plus kind breadth (90
// per distinct kind) plus regime breadth (50 per
// distinct regime), capped at 1000. Authored
// arithmetic only, not a measured network index.
inline std::int64_t connectivity_permille166(
    const Body166& body) {
  const std::int64_t score =
      static_cast<std::int64_t>(
          distinct_reaches166(body).size()) *
          30 +
      static_cast<std::int64_t>(distinct_kind_count166(body)) *
          90 +
      static_cast<std::int64_t>(
          distinct_regime_count166(body)) *
          50;
  return score > 1000 ? 1000 : score;
}

// Health figure in permille: connectivity minus
// half the volume ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille166(const Body166& body) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, volume_ratio_permille166(body) / 2);
  const std::int64_t score =
      connectivity_permille166(body) - penalty;
  return score < 0 ? 0 : score;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state166(const State166& state) {
  if (!state.authored_only)
    return detail::err166("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxBodies166)
    return detail::err166(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_reaches_per_body < 1 ||
      state.max_reaches_per_body > kMaxReachesPerBody166)
    return detail::err166(
        "MaxReachesInvalid",
        "max_reaches_per_body=" +
            std::to_string(state.max_reaches_per_body));
  if (state.max_total_discharge_per_body < 1 ||
      state.max_total_discharge_per_body > 4000000000000LL)
    return detail::err166(
        "MaxTotalDischargeInvalid",
        "max_total_discharge_per_body=" +
            std::to_string(state.max_total_discharge_per_body));
  if (state.bodies.size() > kMaxBodies166)
    return detail::err166(
        "BodyCountOverCap",
        "count=" + std::to_string(state.bodies.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Body166& body : state.bodies) {
    if (!detail::valid_id166(body.id, kMaxIdLength166))
      return detail::err166("BodyIdInvalid", "id=" + body.id);
    if (body.name.size() > kMaxNameLength166 ||
        !detail::control_free166(body.name))
      return detail::err166("BodyNameInvalid",
                            "id=" + body.id);
    if (!wide(body.surface_elevation_milli_m) ||
        !wide(body.area_milli_km2) ||
        !wide(body.mean_depth_milli_m) ||
        !wide(body.volume_milli_km3) ||
        !wide(body.capacity_volume_milli_km3) ||
        !wide(body.inflow_milli_m3s) ||
        !wide(body.outflow_milli_m3s) ||
        !wide(body.evaporation_milli_m3s) ||
        !wide(body.salinity_milli_ppt) ||
        !wide(body.temperature_milli_c))
      return detail::err166("BodyParameterInvalid",
                            "id=" + body.id);
    if (body.reaches.size() > kMaxReachesPerBody166)
      return detail::err166(
          "ReachCountOverCap",
          "id=" + body.id +
              ":count=" + std::to_string(body.reaches.size()));
    for (const Reach166& reach : body.reaches) {
      if (!detail::valid_id166(reach.id,
                               kMaxReachIdLength166))
        return detail::err166(
            "ReachIdInvalid",
            "body=" + body.id + ":reach=" + reach.id);
      if (reach.name.size() > kMaxNameLength166 ||
          !detail::control_free166(reach.name))
        return detail::err166(
            "ReachNameInvalid",
            "body=" + body.id + ":reach=" + reach.id);
      if (!reach.flows_into.empty() &&
          !detail::valid_id166(reach.flows_into,
                               kMaxReachIdLength166))
        return detail::err166(
            "ConfluenceInvalid",
            "body=" + body.id + ":reach=" + reach.id +
                ":flows_into=" + reach.flows_into);
      if (!wide(reach.length_milli_km) ||
          !wide(reach.width_milli_m) ||
          !wide(reach.depth_milli_m) ||
          !wide(reach.gradient_milli_m_per_km) ||
          !wide(reach.discharge_milli_m3s) ||
          !wide(reach.velocity_milli_mps))
        return detail::err166(
            "ReachParameterInvalid",
            "body=" + body.id + ":reach=" + reach.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic166 {
  DiagnosticKind166 kind =
      DiagnosticKind166::ParameterOutOfRange;
  std::string entity;     // body / reach / bodies
  std::string subject;    // body id (or bodies)
  std::string reference;  // defect field / reach:field
  std::size_t index = 0;      // body row
  std::size_t sub_index = 0;  // reach row, when relevant
  std::string detail;         // full named line
};

namespace detail {
inline Diagnostic166 make_diagnostic166(
    DiagnosticKind166 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic166 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err166(diagnostic_kind_name166(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain166 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain166> body_domains166(
    const Body166& body) {
  std::vector<ParamDomain166> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain166 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("surface_elevation_milli_m",
      body.surface_elevation_milli_m,
      kMinSurfaceElevationMilliM166,
      kMaxSurfaceElevationMilliM166);
  add("area_milli_km2", body.area_milli_km2, 1,
      kMaxAreaMilliKm2_166);
  add("mean_depth_milli_m", body.mean_depth_milli_m, 0,
      kMaxMeanDepthMilliM166);
  add("volume_milli_km3", body.volume_milli_km3, 0,
      kMaxVolumeMilliKm3_166);
  add("capacity_volume_milli_km3",
      body.capacity_volume_milli_km3, 0,
      kMaxVolumeMilliKm3_166);
  add("inflow_milli_m3s", body.inflow_milli_m3s, 0,
      kMaxFlowMilliM3s166);
  add("outflow_milli_m3s", body.outflow_milli_m3s, 0,
      kMaxFlowMilliM3s166);
  add("evaporation_milli_m3s", body.evaporation_milli_m3s, 0,
      kMaxFlowMilliM3s166);
  add("salinity_milli_ppt", body.salinity_milli_ppt, 0,
      kMaxSalinityMilliPpt166);
  add("temperature_milli_c", body.temperature_milli_c,
      kMinTemperatureMilliC166, kMaxTemperatureMilliC166);
  return domains;
}
inline std::vector<ParamDomain166> reach_domains166(
    const Reach166& reach) {
  std::vector<ParamDomain166> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain166 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", reach.length_milli_km, 1,
      kMaxLengthMilliKm166);
  add("width_milli_m", reach.width_milli_m, kMinWidthMilliM166,
      kMaxWidthMilliM166);
  add("depth_milli_m", reach.depth_milli_m, 0,
      kMaxReachDepthMilliM166);
  add("gradient_milli_m_per_km", reach.gradient_milli_m_per_km,
      0, kMaxGradientMilliMPerKm166);
  add("discharge_milli_m3s", reach.discharge_milli_m3s, 0,
      kMaxFlowMilliM3s166);
  add("velocity_milli_mps", reach.velocity_milli_mps, 0,
      kMaxVelocityMilliMps166);
  return domains;
}
// First category rule the body breaks, as field +
// expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string category_conflict166(const Body166& body,
                                        std::string* field) {
  const CategoryRange166 range =
      category_range166(body.category);
  const auto check = [field](const char* name,
                             std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) -> std::string {
    if (value >= lo && value <= hi) return "";
    *field = name;
    return std::string(name) + "=" + std::to_string(value) +
           ":category_range=" + std::to_string(lo) + ".." +
           std::to_string(hi);
  };
  std::string conflict =
      check("area_milli_km2", body.area_milli_km2, range.area_lo,
            range.area_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("mean_depth_milli_m", body.mean_depth_milli_m,
                   range.depth_lo, range.depth_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("salinity_milli_ppt", body.salinity_milli_ppt,
                   range.salinity_lo, range.salinity_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("surface_elevation_milli_m",
                   body.surface_elevation_milli_m,
                   range.elevation_lo, range.elevation_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("temperature_milli_c",
                   body.temperature_milli_c,
                   range.temperature_lo, range.temperature_hi);
  if (!conflict.empty()) return conflict;
  field->clear();
  return "";
}
// First kind / regime contradiction of a reach in
// its body; empty when it agrees. Heal fixes every
// broken rule of the reach at once.
inline std::string reach_conflict166(const Body166& body,
                                     const Reach166& reach,
                                     std::string* field) {
  const auto conflict = [field](const char* name,
                                const std::string& extra) {
    *field = name;
    return extra;
  };
  if (reach.regime == FlowRegime166::Frozen &&
      (reach.velocity_milli_mps != 0 ||
       reach.discharge_milli_m3s != 0))
    return conflict(
        "regime",
        "regime=frozen:velocity_milli_mps=" +
            std::to_string(reach.velocity_milli_mps) +
            ":discharge_milli_m3s=" +
            std::to_string(reach.discharge_milli_m3s) +
            ":expected=still_frozen_reach");
  if (reach.regime == FlowRegime166::Tidal &&
      body.category != Category166::Ocean &&
      body.category != Category166::Wetland)
    return conflict(
        "regime",
        std::string("regime=tidal:category=") +
            category_name166(body.category) +
            ":expected=ocean_or_wetland");
  if (reach.kind == ReachKind166::Spillway &&
      body.category != Category166::Reservoir &&
      body.category != Category166::Lake)
    return conflict(
        "kind",
        std::string("kind=spillway:category=") +
            category_name166(body.category) +
            ":expected=reservoir_or_lake");
  if (reach.kind == ReachKind166::Canal &&
      reach.gradient_milli_m_per_km > kMaxCanalGradient166)
    return conflict(
        "gradient_milli_m_per_km",
        "kind=canal:gradient_milli_m_per_km=" +
            std::to_string(reach.gradient_milli_m_per_km) +
            ":expected<=" +
            std::to_string(kMaxCanalGradient166));
  field->clear();
  return "";
}
// Why authored discharge disagrees with continuity;
// empty when it agrees within ten percent plus
// 1000 milli m^3/s.
inline std::string continuity_conflict166(
    const Reach166& reach, std::string* field) {
  const std::int64_t expected = expected_discharge166(reach);
  const std::int64_t tolerance =
      1000 + (expected > 0 ? expected / 10 : 0);
  const std::int64_t delta =
      reach.discharge_milli_m3s > expected
          ? reach.discharge_milli_m3s - expected
          : expected - reach.discharge_milli_m3s;
  if (delta <= tolerance) {
    field->clear();
    return "";
  }
  *field = "discharge_milli_m3s";
  return "discharge_milli_m3s=" +
         std::to_string(reach.discharge_milli_m3s) +
         ":continuity_velocity_width_depth=" +
         std::to_string(expected) +
         ":tolerance=" + std::to_string(tolerance);
}
inline std::string reach_signature166(const Reach166& reach) {
  return std::string(reach_kind_name166(reach.kind)) + "|" +
         flow_regime_name166(reach.regime) + "|" +
         reach.flows_into + "|" +
         std::to_string(reach.length_milli_km) + "|" +
         std::to_string(reach.width_milli_m) + "|" +
         std::to_string(reach.depth_milli_m) + "|" +
         std::to_string(reach.gradient_milli_m_per_km) + "|" +
         std::to_string(reach.discharge_milli_m3s) + "|" +
         std::to_string(reach.velocity_milli_mps);
}
// First reach row (distinct rows only) whose
// confluence chain loops, or npos. The chain is
// followed through first rows per reach id.
inline std::size_t cycle_reach166(const Body166& body) {
  std::map<std::string, std::size_t> first_row;
  for (std::size_t s = 0; s < body.reaches.size(); ++s)
    if (first_row.find(body.reaches[s].id) == first_row.end())
      first_row[body.reaches[s].id] = s;
  for (std::size_t s = 0; s < body.reaches.size(); ++s) {
    if (first_row[body.reaches[s].id] != s) continue;
    std::set<std::string> path;
    std::string at = body.reaches[s].id;
    while (!at.empty()) {
      if (!path.insert(at).second) return first_row[at];
      const auto found = first_row.find(at);
      if (found == first_row.end()) break;  // dangling
      at = body.reaches[found->second].flows_into;
    }
  }
  return std::string::npos;
}
}  // namespace detail

inline std::vector<Diagnostic166> diagnostics166(
    const State166& state) {
  std::vector<Diagnostic166> out;
  if (state.bodies.size() > state.capacity) {
    out.push_back(detail::make_diagnostic166(
        DiagnosticKind166::CapacityExceeded, "bodies",
        "bodies", "capacity", state.bodies.size(), 0,
        "bodies=" + std::to_string(state.bodies.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_bodies;
  for (std::size_t i = 0; i < state.bodies.size(); ++i) {
    const Body166& body = state.bodies[i];
    if (!seen_bodies.insert(body.id).second) {
      out.push_back(detail::make_diagnostic166(
          DiagnosticKind166::DuplicateBodyId, "body", body.id,
          "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank166(body.name)) {
      out.push_back(detail::make_diagnostic166(
          DiagnosticKind166::EmptyBodyName, "body", body.id,
          "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain166& domain :
         detail::body_domains166(body)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic166(
          DiagnosticKind166::ParameterOutOfRange, "body",
          body.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::category_conflict166(body, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic166(
          DiagnosticKind166::CategoryConflict, "body", body.id,
          conflict_field, i, 0,
          std::string("category=") +
              category_name166(body.category) + ":" + conflict));
    }
    if (flow_residual166(body) != 0) {
      out.push_back(detail::make_diagnostic166(
          DiagnosticKind166::FlowImbalance, "body", body.id,
          "inflow_milli_m3s", i, 0,
          "inflow_milli_m3s=" +
              std::to_string(body.inflow_milli_m3s) +
              ":outflow_milli_m3s=" +
              std::to_string(body.outflow_milli_m3s) +
              ":evaporation_milli_m3s=" +
              std::to_string(body.evaporation_milli_m3s) +
              ":residual=" +
              std::to_string(flow_residual166(body)) +
              ":expected=inflow_equals_outflow_plus_evaporation"));
    }
    if (body.volume_milli_km3 >
        body.capacity_volume_milli_km3) {
      out.push_back(detail::make_diagnostic166(
          DiagnosticKind166::VolumeOverLimit, "body", body.id,
          "capacity_volume_milli_km3", i, 0,
          "volume_milli_km3=" +
              std::to_string(body.volume_milli_km3) +
              ":capacity_volume_milli_km3=" +
              std::to_string(body.capacity_volume_milli_km3)));
    }
    std::set<std::string> reach_ids;
    for (const Reach166& reach : body.reaches)
      reach_ids.insert(reach.id);
    std::set<std::string> seen_reaches;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < body.reaches.size(); ++s) {
      const Reach166& reach = body.reaches[s];
      if (!seen_reaches.insert(reach.id).second) {
        out.push_back(detail::make_diagnostic166(
            DiagnosticKind166::DuplicateReachId, "reach",
            body.id, reach.id + ":id", i, s,
            "reach=" + reach.id + ":row=" + std::to_string(s)));
        continue;  // duplicate reaches not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::reach_signature166(reach))
               .second) {
        out.push_back(detail::make_diagnostic166(
            DiagnosticKind166::DuplicateReach, "reach", body.id,
            reach.id + ":signature", i, s,
            "reach=" + reach.id + ":kind=" +
                reach_kind_name166(reach.kind) + ":regime=" +
                flow_regime_name166(reach.regime) +
                ":duplicate_signature"));
      }
      for (const detail::ParamDomain166& domain :
           detail::reach_domains166(reach)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic166(
            DiagnosticKind166::ParameterOutOfRange, "reach",
            body.id,
            reach.id + ":" + std::string(domain.field), i, s,
            "reach=" + reach.id + ":" +
                std::string(domain.field) + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string reach_field;
      const std::string reach_conflict =
          detail::reach_conflict166(body, reach, &reach_field);
      if (!reach_conflict.empty()) {
        out.push_back(detail::make_diagnostic166(
            DiagnosticKind166::ReachConflict, "reach", body.id,
            reach.id + ":" + reach_field, i, s,
            "reach=" + reach.id + ":" + reach_conflict));
      }
      std::string continuity_field;
      const std::string continuity =
          detail::continuity_conflict166(reach,
                                         &continuity_field);
      if (!continuity.empty()) {
        out.push_back(detail::make_diagnostic166(
            DiagnosticKind166::ContinuityConflict, "reach",
            body.id, reach.id + ":" + continuity_field, i, s,
            "reach=" + reach.id + ":" + continuity));
      }
      const std::int64_t cap = discharge_cap166(reach.kind);
      if (reach.discharge_milli_m3s > cap) {
        out.push_back(detail::make_diagnostic166(
            DiagnosticKind166::VolumeOverLimit, "reach",
            body.id, reach.id + ":discharge_milli_m3s", i, s,
            "reach=" + reach.id + ":kind=" +
                reach_kind_name166(reach.kind) +
                ":discharge_milli_m3s=" +
                std::to_string(reach.discharge_milli_m3s) +
                ":kind_cap=" + std::to_string(cap)));
      }
      if (!reach.flows_into.empty() &&
          reach_ids.find(reach.flows_into) == reach_ids.end()) {
        out.push_back(detail::make_diagnostic166(
            DiagnosticKind166::DanglingConfluence, "reach",
            body.id, reach.id + ":flows_into", i, s,
            "reach=" + reach.id +
                ":flows_into=" + reach.flows_into +
                ":expected=reach_id_in_body_or_empty_outlet"));
      }
    }
    const std::size_t cycle = detail::cycle_reach166(body);
    if (cycle != std::string::npos) {
      const Reach166& reach = body.reaches[cycle];
      out.push_back(detail::make_diagnostic166(
          DiagnosticKind166::ConfluenceCycle, "reach", body.id,
          reach.id + ":flows_into", i, cycle,
          "reach=" + reach.id +
              ":flows_into=" + reach.flows_into +
              ":confluence_chain_loops"));
    }
    if (body.reaches.size() > state.max_reaches_per_body) {
      out.push_back(detail::make_diagnostic166(
          DiagnosticKind166::CapacityExceeded, "body", body.id,
          "reaches", i, body.reaches.size(),
          "reaches=" + std::to_string(body.reaches.size()) +
              ":max_reaches_per_body=" +
              std::to_string(state.max_reaches_per_body)));
    }
    const std::int64_t total = total_discharge166(body);
    if (total > state.max_total_discharge_per_body) {
      out.push_back(detail::make_diagnostic166(
          DiagnosticKind166::CapacityExceeded, "body", body.id,
          "total_discharge", i, 0,
          "total_discharge_milli_m3s=" +
              std::to_string(total) +
              ":max_total_discharge_per_body=" +
              std::to_string(state.max_total_discharge_per_body)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count166(const State166& state) {
  return diagnostics166(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, category conflict, flow imbalance, volume
// over limit, any reach defect, dangling or cyclic
// confluence, authored reach / discharge bound);
// it is never guessed. An empty name does not
// withhold.
namespace detail {
inline std::string withheld_reason166(
    const State166& state, const std::string& body_id) {
  std::size_t rows = 0;
  for (const Body166& row : state.bodies)
    if (row.id == body_id) ++rows;
  if (rows > 1) return "DuplicateBodyId";
  for (const Diagnostic166& diagnostic : diagnostics166(state)) {
    if (diagnostic.subject != body_id) continue;
    if (diagnostic.kind == DiagnosticKind166::EmptyBodyName)
      continue;
    if (diagnostic.kind == DiagnosticKind166::DuplicateBodyId)
      continue;
    return diagnostic_kind_name166(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct BodyEvaluation166 {
  std::string body_id;
  bool known = false;
  bool withheld = true;
  Category166 category = Category166::River;
  std::size_t reach_count = 0;  // distinct reaches
  std::size_t tributary_count = 0;
  std::size_t distinct_kind_count = 0;
  std::size_t distinct_regime_count = 0;
  std::int64_t total_discharge_milli_m3s = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t outlet_discharge_milli_m3s = 0;
  std::int64_t tributary_discharge_milli_m3s = 0;
  std::int64_t mean_velocity_milli_mps = 0;
  std::int64_t mean_gradient_milli_m_per_km = 0;
  std::int64_t flow_residual_milli_m3s = 0;
  std::int64_t volume_ratio_permille = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t health_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline BodyEvaluation166 evaluate_body166(
    const State166& state, const std::string& body_id) {
  BodyEvaluation166 evaluation;
  evaluation.body_id = body_id;
  const Body166* body = state.find_body(body_id);
  if (body == nullptr) {
    evaluation.status = detail::err166(
        "EvaluationWithheld",
        "body=" + body_id + ":reason=UnknownBody");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.category = body->category;
  evaluation.reach_count = distinct_reaches166(*body).size();
  evaluation.tributary_count =
      reach_kind_count166(*body, ReachKind166::Tributary);
  evaluation.distinct_kind_count =
      distinct_kind_count166(*body);
  evaluation.distinct_regime_count =
      distinct_regime_count166(*body);
  evaluation.total_discharge_milli_m3s =
      total_discharge166(*body);
  evaluation.total_length_milli_km = total_length166(*body);
  evaluation.outlet_discharge_milli_m3s =
      outlet_discharge166(*body);
  evaluation.tributary_discharge_milli_m3s =
      tributary_discharge166(*body);
  evaluation.mean_velocity_milli_mps = mean_velocity166(*body);
  evaluation.mean_gradient_milli_m_per_km =
      mean_gradient166(*body);
  evaluation.flow_residual_milli_m3s = flow_residual166(*body);
  evaluation.volume_ratio_permille =
      volume_ratio_permille166(*body);
  evaluation.connectivity_permille =
      connectivity_permille166(*body);
  evaluation.health_permille = health_permille166(*body);
  const std::string reason =
      detail::withheld_reason166(state, body_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err166(
        "EvaluationWithheld",
        "body=" + body_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct BodyRow166 {
  std::string body_id;
  std::string name;
  std::string category;
  std::int64_t area_milli_km2 = 0;
  std::int64_t mean_depth_milli_m = 0;
  std::int64_t volume_milli_km3 = 0;
  std::size_t reach_count = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t volume_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<BodyRow166> body_rows166(
    const State166& state) {
  const std::vector<Diagnostic166> diagnostics =
      diagnostics166(state);
  std::vector<BodyRow166> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.bodies.size(); ++i) {
    const Body166& body = state.bodies[i];
    BodyRow166 row;
    row.body_id = body.id;
    row.name = body.name;
    row.category = category_name166(body.category);
    row.area_milli_km2 = body.area_milli_km2;
    row.mean_depth_milli_m = body.mean_depth_milli_m;
    row.volume_milli_km3 = body.volume_milli_km3;
    row.reach_count = distinct_reaches166(body).size();
    row.connectivity_permille = connectivity_permille166(body);
    row.volume_ratio_permille = volume_ratio_permille166(body);
    row.status = "ok";
    for (const Diagnostic166& diagnostic : diagnostics) {
      if (diagnostic.subject == body.id &&
          diagnostic.index == i && diagnostic.entity != "bodies") {
        row.status = diagnostic_kind_name166(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(body.id).second && row.status == "ok")
      row.status = "DuplicateBodyId";
    rows.push_back(row);
  }
  return rows;
}

struct ReachRow166 {
  std::string body_id;
  std::string reach_id;
  std::string kind;
  std::string regime;
  std::string flows_into;
  std::int64_t discharge_milli_m3s = 0;
  std::int64_t velocity_milli_mps = 0;
  std::int64_t length_milli_km = 0;
  std::string status;
};

inline std::vector<ReachRow166> reach_rows166(
    const State166& state) {
  const std::vector<Diagnostic166> diagnostics =
      diagnostics166(state);
  std::vector<ReachRow166> rows;
  std::set<std::string> seen_bodies;
  for (std::size_t i = 0; i < state.bodies.size(); ++i) {
    const Body166& body = state.bodies[i];
    const bool duplicate_body =
        !seen_bodies.insert(body.id).second;
    for (std::size_t s = 0; s < body.reaches.size(); ++s) {
      const Reach166& reach = body.reaches[s];
      ReachRow166 row;
      row.body_id = body.id;
      row.reach_id = reach.id;
      row.kind = reach_kind_name166(reach.kind);
      row.regime = flow_regime_name166(reach.regime);
      row.flows_into = reach.flows_into;
      row.discharge_milli_m3s = reach.discharge_milli_m3s;
      row.velocity_milli_mps = reach.velocity_milli_mps;
      row.length_milli_km = reach.length_milli_km;
      row.status = duplicate_body ? "DuplicateBodyId" : "ok";
      if (!duplicate_body) {
        for (const Diagnostic166& diagnostic : diagnostics) {
          if (diagnostic.entity == "reach" &&
              diagnostic.subject == body.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status = diagnostic_kind_name166(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary166 {
  std::size_t body_count = 0;
  std::size_t distinct_body_count = 0;
  std::size_t reach_count = 0;  // distinct bodies/reaches
  // Known contributions of distinct bodies (a
  // withheld body still contributes its authored
  // numbers here, as in ecology165; the per-body
  // evaluation is what withholds).
  std::int64_t total_volume_milli_km3 = 0;
  std::int64_t mean_volume_milli_km3 = 0;
  std::int64_t total_area_milli_km2 = 0;
  std::int64_t mean_area_milli_km2 = 0;
  std::int64_t total_outflow_milli_m3s = 0;
  std::int64_t total_inflow_milli_m3s = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t withheld_body_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t body_diag_count = 0;
  std::size_t reach_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary166 summary166(const State166& state) {
  Summary166 summary;
  summary.body_count = state.bodies.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::set<std::string> seen;
  for (const Body166& body : state.bodies) {
    if (!seen.insert(body.id).second) continue;
    ++summary.distinct_body_count;
    summary.reach_count += distinct_reaches166(body).size();
    summary.total_volume_milli_km3 += body.volume_milli_km3;
    summary.total_area_milli_km2 += body.area_milli_km2;
    summary.total_outflow_milli_m3s += body.outflow_milli_m3s;
    summary.total_inflow_milli_m3s += body.inflow_milli_m3s;
    temperature_sum += body.temperature_milli_c;
    connectivity_sum += connectivity_permille166(body);
    if (evaluate_body166(state, body.id).withheld)
      ++summary.withheld_body_count;
  }
  if (summary.distinct_body_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_body_count);
    summary.mean_volume_milli_km3 =
        summary.total_volume_milli_km3 / distinct;
    summary.mean_area_milli_km2 =
        summary.total_area_milli_km2 / distinct;
    summary.mean_temperature_milli_c = temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  const std::vector<Diagnostic166> diagnostics =
      diagnostics166(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic166& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind166::CapacityExceeded)
      ++summary.capacity_count;
    else if (diagnostic.entity == "reach")
      ++summary.reach_diag_count;
    else
      ++summary.body_diag_count;
  }
  summary.status = diagnostics.empty() ? "ok" : "diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Eleven body rows / ten distinct, 50 distinct
// reaches, exactly six diagnostics:
// broken_reach authors a zero length on its main
// stem (ParameterOutOfRange); saltless_sea authors
// ocean salinity far under the category window
// (CategoryConflict); imbalanced_lake authors
// inflow above outflow plus evaporation
// (FlowImbalance); dangling_river authors a side
// tributary flowing into a reach that does not
// exist (DanglingConfluence); cyclic_streams
// authors two tributaries flowing into each other
// (ConfluenceCycle); a duplicate lowland_lake row
// stands last (DuplicateBodyId). alpine_river,
// lowland_lake, reed_pond, coastal_wetland and
// cliff_waterfall are clean. Known total volume
// 740001507380 milli km^3, mean volume
// 74000150738, total area 200105635000 milli km^2,
// mean temperature 12500 milli deg C and mean
// connectivity 570 permille over the ten distinct
// bodies; six evaluations are withheld by name.
// Healing clamps the length to the legal minimum,
// clamps salinity into the ocean window, rebalances
// outflow to inflow minus evaporation, repoints
// the dangling and cyclic tributaries at the outlet
// main stem and drops the duplicate row (all
// disclosed): summary ok, ten bodies, 50 reaches,
// total outflow 3080000 milli m^3/s, mean
// connectivity 570.
inline State166 make_demo_state166() {
  State166 state;
  state.capacity = 64;
  state.max_reaches_per_body = 64;
  state.max_total_discharge_per_body = 2000000000LL;

  // Standard five-reach network: a main-stem
  // outlet, two tributaries and a feed canal
  // flowing into it, and a headwater flowing into
  // the upper tributary. Discharges satisfy
  // velocity * width * depth continuity exactly
  // and sum to 372900 milli m^3/s over 275000
  // milli km (connectivity 570 permille against a
  // volume ratio of 500, health 320).
  const auto network = [](Body166* body) {
    body->reaches.push_back(make_reach166(
        "main_stem", "Main stem", ReachKind166::MainStem,
        FlowRegime166::Perennial, "", 120000, 50000, 4000,
        2000, 300000, 1500));
    body->reaches.push_back(make_reach166(
        "upper_tributary", "Upper tributary",
        ReachKind166::Tributary, FlowRegime166::Perennial,
        "main_stem", 60000, 20000, 2000, 5000, 40000, 1000));
    body->reaches.push_back(make_reach166(
        "side_tributary", "Side tributary",
        ReachKind166::Tributary, FlowRegime166::Seasonal,
        "main_stem", 45000, 15000, 1500, 8000, 18000, 800));
    body->reaches.push_back(make_reach166(
        "headwater", "Headwater", ReachKind166::Tributary,
        FlowRegime166::Ephemeral, "upper_tributary", 20000,
        5000, 800, 20000, 2400, 600));
    body->reaches.push_back(make_reach166(
        "feed_canal", "Feed canal", ReachKind166::Canal,
        FlowRegime166::Perennial, "main_stem", 30000, 10000,
        2500, 1000, 12500, 500));
  };

  Body166 alpine = make_body166(
      "alpine_river", "Alpine river", Category166::River,
      1500000, 2000000, 3000, 6000, 12000, 320000, 300000,
      20000, 500, 8000);
  network(&alpine);

  Body166 lowland = make_body166(
      "lowland_lake", "Lowland lake", Category166::Lake,
      200000, 50000000, 20000, 1000000, 2000000, 320000,
      300000, 20000, 800, 15000);
  network(&lowland);

  Body166 pond = make_body166(
      "reed_pond", "Reed pond", Category166::Pond, 300000,
      5000, 2000, 10, 20, 320000, 300000, 20000, 600, 14000);
  network(&pond);

  Body166 wetland = make_body166(
      "coastal_wetland", "Coastal wetland",
      Category166::Wetland, 10000, 20000000, 2000, 40000,
      80000, 320000, 300000, 20000, 15000, 16000);
  network(&wetland);

  Body166 waterfall = make_body166(
      "cliff_waterfall", "Cliff waterfall",
      Category166::Waterfall, 1200000, 50000, 5000, 250, 500,
      320000, 300000, 20000, 400, 10000);
  network(&waterfall);

  Body166 broken = make_body166(
      "broken_reach", "Broken reach", Category166::River,
      900000, 2000000, 3000, 6000, 12000, 320000, 300000,
      20000, 500, 9000);
  network(&broken);
  broken.reaches[0].length_milli_km = 0;  // main stem

  Body166 saltless = make_body166(
      "saltless_sea", "Saltless sea", Category166::Ocean, 0,
      200000000000LL, 3700000, 740000000000LL,
      1480000000000LL, 320000, 300000, 20000, 2000, 18000);
  network(&saltless);

  Body166 imbalanced = make_body166(
      "imbalanced_lake", "Imbalanced lake", Category166::Lake,
      250000, 30000000, 15000, 450000, 900000, 400000, 300000,
      20000, 700, 15000);
  network(&imbalanced);

  Body166 dangling = make_body166(
      "dangling_river", "Dangling river", Category166::River,
      600000, 1500000, 2500, 5000, 10000, 320000, 300000,
      20000, 450, 11000);
  network(&dangling);
  dangling.reaches[2].flows_into = "ghost_reach";

  Body166 cyclic = make_body166(
      "cyclic_streams", "Cyclic streams", Category166::Stream,
      800000, 80000, 1500, 120, 240, 320000, 300000, 20000,
      300, 9000);
  network(&cyclic);
  cyclic.reaches[1].flows_into = "side_tributary";
  cyclic.reaches[2].flows_into = "upper_tributary";

  state.bodies.push_back(alpine);
  state.bodies.push_back(lowland);
  state.bodies.push_back(pond);
  state.bodies.push_back(wetland);
  state.bodies.push_back(waterfall);
  state.bodies.push_back(broken);
  state.bodies.push_back(saltless);
  state.bodies.push_back(imbalanced);
  state.bodies.push_back(dangling);
  state.bodies.push_back(cyclic);
  state.bodies.push_back(lowland);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte166(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text166(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte166(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text166(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte166(static_cast<unsigned char>(c)))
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
    if (safe_byte166(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines166(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t begin = 0;
  while (begin < text.size()) {
    const std::size_t nl = text.find('\n', begin);
    if (nl == std::string::npos) {
      lines.push_back(text.substr(begin));
      break;
    }
    lines.push_back(text.substr(begin, nl - begin));
    begin = nl + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields166(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin <= line.size()) {
    const std::size_t space = line.find(' ', begin);
    if (space == std::string::npos) {
      fields.push_back(line.substr(begin));
      break;
    }
    fields.push_back(line.substr(begin, space - begin));
    begin = space + 1;
  }
  return fields;
}
inline bool field_value166(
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
inline bool parse_u64_166(const std::string& text,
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
inline bool parse_i64_166(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_166(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag166(const std::string& text, bool* out) {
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
inline std::string malformed166(const std::string& where) {
  return err166("Malformed", where);
}
inline bool category_from166(const std::string& name,
                             Category166* out) {
  const Category166 all[] = {
      Category166::River,    Category166::Stream,
      Category166::Lake,     Category166::Pond,
      Category166::Wetland,  Category166::Waterfall,
      Category166::Reservoir, Category166::Ocean};
  for (Category166 value : all)
    if (name == category_name166(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool reach_kind_from166(const std::string& name,
                               ReachKind166* out) {
  const ReachKind166 all[] = {ReachKind166::MainStem,
                              ReachKind166::Tributary,
                              ReachKind166::Distributary,
                              ReachKind166::Canal,
                              ReachKind166::Spillway};
  for (ReachKind166 value : all)
    if (name == reach_kind_name166(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool flow_regime_from166(const std::string& name,
                                FlowRegime166* out) {
  const FlowRegime166 all[] = {FlowRegime166::Perennial,
                               FlowRegime166::Seasonal,
                               FlowRegime166::Ephemeral,
                               FlowRegime166::Tidal,
                               FlowRegime166::Frozen};
  for (FlowRegime166 value : all)
    if (name == flow_regime_name166(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_line166(const std::string& line,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (line.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed166(std::string(head) + "_count_line");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_166(line.substr(prefix.size()), &parsed)) {
    *error = malformed166(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed166(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize166(const State166& state) {
  std::string out = "weftforge-water166 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_reaches_per_body=" +
         std::to_string(state.max_reaches_per_body);
  out += " max_total_discharge_per_body=" +
         std::to_string(state.max_total_discharge_per_body);
  out += "\n";
  out += "bodies count=" + std::to_string(state.bodies.size()) +
         "\n";
  for (const Body166& body : state.bodies) {
    out += "body id=" + body.id;
    out += " name=" + detail::encode_text166(body.name);
    out += " category=";
    out += category_name166(body.category);
    out += " surface_elevation_milli_m=" +
           std::to_string(body.surface_elevation_milli_m);
    out += " area_milli_km2=" +
           std::to_string(body.area_milli_km2);
    out += " mean_depth_milli_m=" +
           std::to_string(body.mean_depth_milli_m);
    out += " volume_milli_km3=" +
           std::to_string(body.volume_milli_km3);
    out += " capacity_volume_milli_km3=" +
           std::to_string(body.capacity_volume_milli_km3);
    out += " inflow_milli_m3s=" +
           std::to_string(body.inflow_milli_m3s);
    out += " outflow_milli_m3s=" +
           std::to_string(body.outflow_milli_m3s);
    out += " evaporation_milli_m3s=" +
           std::to_string(body.evaporation_milli_m3s);
    out += " salinity_milli_ppt=" +
           std::to_string(body.salinity_milli_ppt);
    out += " temperature_milli_c=" +
           std::to_string(body.temperature_milli_c);
    out += " reaches=" + std::to_string(body.reaches.size());
    out += "\n";
    for (const Reach166& reach : body.reaches) {
      out += "reach id=" + reach.id;
      out += " name=" + detail::encode_text166(reach.name);
      out += " kind=";
      out += reach_kind_name166(reach.kind);
      out += " regime=";
      out += flow_regime_name166(reach.regime);
      out += " flows_into=" + reach.flows_into;
      out += " length_milli_km=" +
             std::to_string(reach.length_milli_km);
      out += " width_milli_m=" +
             std::to_string(reach.width_milli_m);
      out += " depth_milli_m=" +
             std::to_string(reach.depth_milli_m);
      out += " gradient_milli_m_per_km=" +
             std::to_string(reach.gradient_milli_m_per_km);
      out += " discharge_milli_m3s=" +
             std::to_string(reach.discharge_milli_m3s);
      out += " velocity_milli_mps=" +
             std::to_string(reach.velocity_milli_mps);
      out += "\n";
    }
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, out-of-range parameters,
// reach defects) round-trip as diagnostics.
inline std::string deserialize166(const std::string& text,
                                  State166* target) {
  if (target == nullptr)
    return detail::err166("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines166(text);
  std::size_t at = 0;
  const auto next = [&lines, &at]() -> std::string {
    return at < lines.size() ? lines[at++] : std::string();
  };
  if (next() != "weftforge-water166 1")
    return detail::malformed166("header");
  State166 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields166(next());
    std::string authored;
    std::string capacity;
    std::string max_reaches;
    std::string max_discharge;
    if (fields.size() != 5 || fields[0] != "settings" ||
        !detail::field_value166(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value166(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value166(fields, 3,
                                "max_reaches_per_body",
                                &max_reaches) ||
        !detail::field_value166(
            fields, 4, "max_total_discharge_per_body",
            &max_discharge))
      return detail::malformed166("settings");
    bool authored_only = false;
    if (!detail::parse_flag166(authored, &authored_only))
      return detail::malformed166("settings_authored_only");
    if (!authored_only)
      return detail::err166("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_166(capacity, &parsed) ||
        parsed > kMaxBodies166)
      return detail::malformed166("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_166(max_reaches, &parsed) ||
        parsed > kMaxReachesPerBody166)
      return detail::malformed166("settings_max_reaches");
    candidate.max_reaches_per_body =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_166(
            max_discharge,
            &candidate.max_total_discharge_per_body))
      return detail::malformed166("settings_max_discharge");
  }
  std::size_t body_count = 0;
  {
    std::string error;
    if (!detail::parse_count_line166(next(), "bodies",
                                     kMaxBodies166, &body_count,
                                     &error))
      return error;
  }
  for (std::size_t i = 0; i < body_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields166(next());
    if (fields.size() != 15 || fields[0] != "body")
      return detail::malformed166("body_shape");
    Body166 body;
    std::string value;
    if (!detail::field_value166(fields, 1, "id", &body.id))
      return detail::malformed166("body_id_field");
    if (!detail::field_value166(fields, 2, "name", &value) ||
        !detail::decode_text166(value, &body.name))
      return detail::malformed166("body_name_escape");
    if (!detail::field_value166(fields, 3, "category", &value) ||
        !detail::category_from166(value, &body.category))
      return detail::malformed166("body_category");
    const auto number = [&fields, &value](
                            std::size_t at_field, const char* key,
                            std::int64_t* out) {
      return detail::field_value166(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_166(value, out);
    };
    if (!number(4, "surface_elevation_milli_m",
                &body.surface_elevation_milli_m))
      return detail::malformed166("body_surface_elevation");
    if (!number(5, "area_milli_km2", &body.area_milli_km2))
      return detail::malformed166("body_area");
    if (!number(6, "mean_depth_milli_m",
                &body.mean_depth_milli_m))
      return detail::malformed166("body_mean_depth");
    if (!number(7, "volume_milli_km3", &body.volume_milli_km3))
      return detail::malformed166("body_volume");
    if (!number(8, "capacity_volume_milli_km3",
                &body.capacity_volume_milli_km3))
      return detail::malformed166("body_capacity_volume");
    if (!number(9, "inflow_milli_m3s", &body.inflow_milli_m3s))
      return detail::malformed166("body_inflow");
    if (!number(10, "outflow_milli_m3s",
                &body.outflow_milli_m3s))
      return detail::malformed166("body_outflow");
    if (!number(11, "evaporation_milli_m3s",
                &body.evaporation_milli_m3s))
      return detail::malformed166("body_evaporation");
    if (!number(12, "salinity_milli_ppt",
                &body.salinity_milli_ppt))
      return detail::malformed166("body_salinity");
    if (!number(13, "temperature_milli_c",
                &body.temperature_milli_c))
      return detail::malformed166("body_temperature");
    std::uint64_t reach_count = 0;
    if (!detail::field_value166(fields, 14, "reaches", &value) ||
        !detail::parse_u64_166(value, &reach_count) ||
        reach_count > kMaxReachesPerBody166)
      return detail::malformed166("body_reach_count");
    for (std::uint64_t s = 0; s < reach_count; ++s) {
      const std::vector<std::string> reach_fields =
          detail::split_fields166(next());
      if (reach_fields.size() != 12 ||
          reach_fields[0] != "reach")
        return detail::malformed166("reach_shape");
      Reach166 reach;
      if (!detail::field_value166(reach_fields, 1, "id",
                                  &reach.id))
        return detail::malformed166("reach_id_field");
      if (!detail::field_value166(reach_fields, 2, "name",
                                  &value) ||
          !detail::decode_text166(value, &reach.name))
        return detail::malformed166("reach_name_escape");
      if (!detail::field_value166(reach_fields, 3, "kind",
                                  &value) ||
          !detail::reach_kind_from166(value, &reach.kind))
        return detail::malformed166("reach_kind");
      if (!detail::field_value166(reach_fields, 4, "regime",
                                  &value) ||
          !detail::flow_regime_from166(value, &reach.regime))
        return detail::malformed166("reach_regime");
      if (!detail::field_value166(reach_fields, 5, "flows_into",
                                  &reach.flows_into))
        return detail::malformed166("reach_flows_into_field");
      const auto reach_number =
          [&reach_fields, &value](std::size_t at_field,
                                  const char* key,
                                  std::int64_t* out) {
            return detail::field_value166(reach_fields,
                                          at_field, key, &value) &&
                   detail::parse_i64_166(value, out);
          };
      if (!reach_number(6, "length_milli_km",
                        &reach.length_milli_km))
        return detail::malformed166("reach_length");
      if (!reach_number(7, "width_milli_m",
                        &reach.width_milli_m))
        return detail::malformed166("reach_width");
      if (!reach_number(8, "depth_milli_m",
                        &reach.depth_milli_m))
        return detail::malformed166("reach_depth");
      if (!reach_number(9, "gradient_milli_m_per_km",
                        &reach.gradient_milli_m_per_km))
        return detail::malformed166("reach_gradient");
      if (!reach_number(10, "discharge_milli_m3s",
                        &reach.discharge_milli_m3s))
        return detail::malformed166("reach_discharge");
      if (!reach_number(11, "velocity_milli_mps",
                        &reach.velocity_milli_mps))
        return detail::malformed166("reach_velocity");
      body.reaches.push_back(reach);
    }
    candidate.bodies.push_back(body);
  }
  if (next() != "end") return detail::malformed166("missing_end");
  if (at != lines.size()) return detail::malformed166("trailing");
  const std::string error = validate_state166(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity166(
    const Diagnostic166& diagnostic) {
  return std::string(diagnostic_kind_name166(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit166(State166* state,
                             State166 candidate) {
  const std::string error = validate_state166(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic166& diagnostic : diagnostics166(*state))
    ++before[diagnostic_identity166(diagnostic)];
  for (const Diagnostic166& diagnostic :
       diagnostics166(candidate)) {
    const std::string identity =
        diagnostic_identity166(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err166("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Body166* mutable_body166(State166* state,
                                const std::string& id) {
  for (Body166& body : state->bodies)
    if (body.id == id) return &body;
  return nullptr;
}
inline Reach166* mutable_reach166(Body166* body,
                                  const std::string& reach_id) {
  for (Reach166& reach : body->reaches)
    if (reach.id == reach_id) return &reach;
  return nullptr;
}
inline std::string body_unknown166(const std::string& id) {
  return err166("BodyUnknown", "body=" + id);
}
inline std::string reach_unknown166(
    const std::string& id, const std::string& reach_id) {
  return err166("ReachUnknown",
                "body=" + id + ":reach=" + reach_id);
}
}  // namespace detail

inline std::string add_body166(State166* state,
                               const Body166& body) {
  if (state == nullptr)
    return detail::err166("NullTarget", "add_body");
  State166 candidate = *state;
  candidate.bodies.push_back(body);
  return detail::commit166(state, std::move(candidate));
}

inline std::string remove_body166(State166* state,
                                  const std::string& id) {
  if (state == nullptr)
    return detail::err166("NullTarget", "remove_body");
  if (state->find_body(id) == nullptr)
    return detail::body_unknown166(id);
  State166 candidate = *state;
  candidate.bodies.erase(
      std::remove_if(candidate.bodies.begin(),
                     candidate.bodies.end(),
                     [&id](const Body166& body) {
                       return body.id == id;
                     }),
      candidate.bodies.end());
  return detail::commit166(state, std::move(candidate));
}

inline std::string rename_body_id166(State166* state,
                                     const std::string& id,
                                     const std::string& new_id) {
  if (state == nullptr)
    return detail::err166("NullTarget", "rename_body_id");
  if (state->find_body(id) == nullptr)
    return detail::body_unknown166(id);
  State166 candidate = *state;
  detail::mutable_body166(&candidate, id)->id = new_id;
  return detail::commit166(state, std::move(candidate));
}

inline std::string set_body_name166(State166* state,
                                    const std::string& id,
                                    const std::string& name) {
  if (state == nullptr)
    return detail::err166("NullTarget", "set_body_name");
  if (state->find_body(id) == nullptr)
    return detail::body_unknown166(id);
  State166 candidate = *state;
  detail::mutable_body166(&candidate, id)->name = name;
  return detail::commit166(state, std::move(candidate));
}

// Category and every body parameter atomically, so
// no intermediate CategoryConflict or FlowImbalance
// is created.
inline std::string set_body_params166(
    State166* state, const std::string& id, Category166 category,
    std::int64_t surface_elevation_milli_m,
    std::int64_t area_milli_km2,
    std::int64_t mean_depth_milli_m,
    std::int64_t volume_milli_km3,
    std::int64_t capacity_volume_milli_km3,
    std::int64_t inflow_milli_m3s,
    std::int64_t outflow_milli_m3s,
    std::int64_t evaporation_milli_m3s,
    std::int64_t salinity_milli_ppt,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err166("NullTarget", "set_body_params");
  if (state->find_body(id) == nullptr)
    return detail::body_unknown166(id);
  State166 candidate = *state;
  Body166* body = detail::mutable_body166(&candidate, id);
  body->category = category;
  body->surface_elevation_milli_m = surface_elevation_milli_m;
  body->area_milli_km2 = area_milli_km2;
  body->mean_depth_milli_m = mean_depth_milli_m;
  body->volume_milli_km3 = volume_milli_km3;
  body->capacity_volume_milli_km3 = capacity_volume_milli_km3;
  body->inflow_milli_m3s = inflow_milli_m3s;
  body->outflow_milli_m3s = outflow_milli_m3s;
  body->evaporation_milli_m3s = evaporation_milli_m3s;
  body->salinity_milli_ppt = salinity_milli_ppt;
  body->temperature_milli_c = temperature_milli_c;
  return detail::commit166(state, std::move(candidate));
}

inline std::string add_reach166(State166* state,
                                const std::string& body_id,
                                const Reach166& reach) {
  if (state == nullptr)
    return detail::err166("NullTarget", "add_reach");
  if (state->find_body(body_id) == nullptr)
    return detail::body_unknown166(body_id);
  State166 candidate = *state;
  detail::mutable_body166(&candidate, body_id)
      ->reaches.push_back(reach);
  return detail::commit166(state, std::move(candidate));
}

inline std::string remove_reach166(State166* state,
                                   const std::string& body_id,
                                   const std::string& reach_id) {
  if (state == nullptr)
    return detail::err166("NullTarget", "remove_reach");
  const Body166* body = state->find_body(body_id);
  if (body == nullptr) return detail::body_unknown166(body_id);
  if (body->find_reach(reach_id) == nullptr)
    return detail::reach_unknown166(body_id, reach_id);
  State166 candidate = *state;
  Body166* target = detail::mutable_body166(&candidate, body_id);
  target->reaches.erase(
      std::remove_if(target->reaches.begin(),
                     target->reaches.end(),
                     [&reach_id](const Reach166& reach) {
                       return reach.id == reach_id;
                     }),
      target->reaches.end());
  return detail::commit166(state, std::move(candidate));
}

// Renaming a reach rewrites flows_into references
// to it in the same body, in the same candidate.
inline std::string rename_reach_id166(
    State166* state, const std::string& body_id,
    const std::string& reach_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err166("NullTarget", "rename_reach_id");
  const Body166* body = state->find_body(body_id);
  if (body == nullptr) return detail::body_unknown166(body_id);
  if (body->find_reach(reach_id) == nullptr)
    return detail::reach_unknown166(body_id, reach_id);
  State166 candidate = *state;
  Body166* target = detail::mutable_body166(&candidate, body_id);
  detail::mutable_reach166(target, reach_id)->id = new_id;
  for (Reach166& reach : target->reaches)
    if (reach.flows_into == reach_id) reach.flows_into = new_id;
  return detail::commit166(state, std::move(candidate));
}

// Kind, regime, confluence and every reach
// parameter atomically, so no intermediate
// ReachConflict or ContinuityConflict is created.
inline std::string set_reach166(State166* state,
                                const std::string& body_id,
                                const Reach166& reach) {
  if (state == nullptr)
    return detail::err166("NullTarget", "set_reach");
  const Body166* body = state->find_body(body_id);
  if (body == nullptr) return detail::body_unknown166(body_id);
  if (body->find_reach(reach.id) == nullptr)
    return detail::reach_unknown166(body_id, reach.id);
  State166 candidate = *state;
  *detail::mutable_reach166(
      detail::mutable_body166(&candidate, body_id), reach.id) =
      reach;
  return detail::commit166(state, std::move(candidate));
}

inline std::string swap_reach166(State166* state,
                                 const std::string& body_id,
                                 const std::string& first_id,
                                 const std::string& second_id) {
  if (state == nullptr)
    return detail::err166("NullTarget", "swap_reach");
  const Body166* body = state->find_body(body_id);
  if (body == nullptr) return detail::body_unknown166(body_id);
  if (body->find_reach(first_id) == nullptr)
    return detail::reach_unknown166(body_id, first_id);
  if (body->find_reach(second_id) == nullptr)
    return detail::reach_unknown166(body_id, second_id);
  State166 candidate = *state;
  Body166* target = detail::mutable_body166(&candidate, body_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->reaches.size(); ++s) {
    if (target->reaches[s].id == first_id) first = s;
    if (target->reaches[s].id == second_id) second = s;
  }
  std::swap(target->reaches[first], target->reaches[second]);
  return detail::commit166(state, std::move(candidate));
}

inline std::string set_capacity166(State166* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err166("NullTarget", "set_capacity");
  State166 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit166(state, std::move(candidate));
}

inline std::string set_limits166(
    State166* state, std::size_t max_reaches_per_body,
    std::int64_t max_total_discharge_per_body) {
  if (state == nullptr)
    return detail::err166("NullTarget", "set_limits");
  State166 candidate = *state;
  candidate.max_reaches_per_body = max_reaches_per_body;
  candidate.max_total_discharge_per_body =
      max_total_discharge_per_body;
  return detail::commit166(state, std::move(candidate));
}

inline std::string load_demo166(State166* state) {
  if (state == nullptr)
    return detail::err166("NullTarget", "load_demo");
  State166 candidate = make_demo_state166();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear166(State166* state) {
  if (state == nullptr)
    return detail::err166("NullTarget", "clear");
  State166 candidate = *state;
  candidate.bodies.clear();
  return detail::commit166(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// line. Fixes that would create a knock-on
// diagnostic (a category clamp unbalancing flow, a
// reach clamp breaking continuity) settle the
// affected authored figures in the same heal,
// disclosed, so the count still strictly drops.
namespace detail {
inline std::int64_t* body_field166(Body166* body,
                                   const std::string& field) {
  if (field == "surface_elevation_milli_m")
    return &body->surface_elevation_milli_m;
  if (field == "area_milli_km2") return &body->area_milli_km2;
  if (field == "mean_depth_milli_m")
    return &body->mean_depth_milli_m;
  if (field == "volume_milli_km3")
    return &body->volume_milli_km3;
  if (field == "capacity_volume_milli_km3")
    return &body->capacity_volume_milli_km3;
  if (field == "inflow_milli_m3s")
    return &body->inflow_milli_m3s;
  if (field == "outflow_milli_m3s")
    return &body->outflow_milli_m3s;
  if (field == "evaporation_milli_m3s")
    return &body->evaporation_milli_m3s;
  if (field == "salinity_milli_ppt")
    return &body->salinity_milli_ppt;
  if (field == "temperature_milli_c")
    return &body->temperature_milli_c;
  return nullptr;
}
inline std::int64_t* reach_field166(Reach166* reach,
                                    const std::string& field) {
  if (field == "length_milli_km")
    return &reach->length_milli_km;
  if (field == "width_milli_m") return &reach->width_milli_m;
  if (field == "depth_milli_m") return &reach->depth_milli_m;
  if (field == "gradient_milli_m_per_km")
    return &reach->gradient_milli_m_per_km;
  if (field == "discharge_milli_m3s")
    return &reach->discharge_milli_m3s;
  if (field == "velocity_milli_mps")
    return &reach->velocity_milli_mps;
  return nullptr;
}
// Rebalance authored flow exactly: outflow takes
// inflow minus evaporation; evaporation above
// inflow is trimmed to inflow with zero outflow.
inline void rebalance_flow166(Body166* body) {
  body->inflow_milli_m3s =
      clamp166(body->inflow_milli_m3s, 0, kMaxFlowMilliM3s166);
  body->evaporation_milli_m3s = clamp166(
      body->evaporation_milli_m3s, 0, kMaxFlowMilliM3s166);
  if (body->evaporation_milli_m3s > body->inflow_milli_m3s)
    body->evaporation_milli_m3s = body->inflow_milli_m3s;
  body->outflow_milli_m3s =
      body->inflow_milli_m3s - body->evaporation_milli_m3s;
}
// Clamp the category-window fields into the window,
// rebalance flow and raise capacity volume to the
// authored volume, so a body heal creates no
// CategoryConflict, FlowImbalance or
// VolumeOverLimit.
inline void settle_body166(Body166* body) {
  const CategoryRange166 range =
      category_range166(body->category);
  body->area_milli_km2 =
      clamp166(body->area_milli_km2, range.area_lo,
               range.area_hi);
  body->mean_depth_milli_m =
      clamp166(body->mean_depth_milli_m, range.depth_lo,
               range.depth_hi);
  body->salinity_milli_ppt =
      clamp166(body->salinity_milli_ppt, range.salinity_lo,
               range.salinity_hi);
  body->surface_elevation_milli_m = clamp166(
      body->surface_elevation_milli_m, range.elevation_lo,
      range.elevation_hi);
  body->temperature_milli_c =
      clamp166(body->temperature_milli_c,
               range.temperature_lo, range.temperature_hi);
  rebalance_flow166(body);
  if (body->volume_milli_km3 >
      body->capacity_volume_milli_km3) {
    body->capacity_volume_milli_km3 = std::min<std::int64_t>(
        kMaxVolumeMilliKm3_166, body->volume_milli_km3);
    if (body->volume_milli_km3 >
        body->capacity_volume_milli_km3)
      body->volume_milli_km3 =
          body->capacity_volume_milli_km3;
  }
}
// Fix kind / regime contradictions and settle
// discharge on continuity within the kind cap, so
// a reach heal creates no ReachConflict,
// ContinuityConflict or VolumeOverLimit. A
// continuity discharge above the kind cap trims
// velocity instead (disclosed by the heal line).
inline void settle_reach166(const Body166& body,
                            Reach166* reach) {
  if (reach->regime == FlowRegime166::Frozen &&
      (reach->velocity_milli_mps != 0 ||
       reach->discharge_milli_m3s != 0))
    reach->regime = FlowRegime166::Perennial;
  if (reach->regime == FlowRegime166::Tidal &&
      body.category != Category166::Ocean &&
      body.category != Category166::Wetland)
    reach->regime = FlowRegime166::Perennial;
  if (reach->kind == ReachKind166::Spillway &&
      body.category != Category166::Reservoir &&
      body.category != Category166::Lake)
    reach->kind = ReachKind166::Canal;
  if (reach->kind == ReachKind166::Canal &&
      reach->gradient_milli_m_per_km > kMaxCanalGradient166)
    reach->gradient_milli_m_per_km = kMaxCanalGradient166;
  reach->width_milli_m = clamp166(reach->width_milli_m,
                                  kMinWidthMilliM166,
                                  kMaxWidthMilliM166);
  reach->depth_milli_m =
      clamp166(reach->depth_milli_m, 0, kMaxReachDepthMilliM166);
  reach->velocity_milli_mps =
      clamp166(reach->velocity_milli_mps, 0,
               kMaxVelocityMilliMps166);
  const std::int64_t cap = discharge_cap166(reach->kind);
  std::int64_t expected = expected_discharge166(*reach);
  if (expected > cap && reach->width_milli_m > 0 &&
      reach->depth_milli_m > 0) {
    // velocity = cap * 1000000 / (width * depth),
    // divided in steps to stay inside int64.
    reach->velocity_milli_mps =
        cap / reach->width_milli_m * 1000000 /
        reach->depth_milli_m;
    if (reach->velocity_milli_mps > kMaxVelocityMilliMps166)
      reach->velocity_milli_mps = kMaxVelocityMilliMps166;
    expected = expected_discharge166(*reach);
  }
  reach->discharge_milli_m3s =
      clamp166(expected, 0, std::min(cap, kMaxFlowMilliM3s166));
}
// First outlet reach (empty flows_into, distinct
// row) that is not the given reach, or "".
inline std::string outlet_reach166(const Body166& body,
                                   const std::string& exclude) {
  std::set<std::string> seen;
  for (const Reach166& reach : body.reaches) {
    if (!seen.insert(reach.id).second) continue;
    if (reach.id != exclude && reach.flows_into.empty())
      return reach.id;
  }
  return "";
}
}  // namespace detail

inline std::string heal_first166(State166* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err166("NullTarget", "heal_first");
  const std::vector<Diagnostic166> diagnostics =
      diagnostics166(*state);
  if (diagnostics.empty())
    return detail::err166("NoDiagnostic", "heal_first");
  const Diagnostic166 first = diagnostics.front();
  State166 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind166::CapacityExceeded: {
      if (first.entity == "bodies") {
        candidate.capacity = std::min<std::size_t>(
            kMaxBodies166, candidate.bodies.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.reference == "reaches") {
        candidate.max_reaches_per_body =
            std::min<std::size_t>(
                kMaxReachesPerBody166,
                candidate.bodies[first.index].reaches.size());
        action = "raised authored max_reaches_per_body to " +
                 std::to_string(
                     candidate.max_reaches_per_body) +
                 " (disclosed placeholder)";
      } else {
        const std::int64_t total =
            total_discharge166(candidate.bodies[first.index]);
        candidate.max_total_discharge_per_body =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_discharge_per_body to " +
            std::to_string(
                candidate.max_total_discharge_per_body) +
            " (disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind166::DuplicateBodyId: {
      action = "dropped duplicate body row " + first.subject +
               " (disclosed placeholder)";
      candidate.bodies.erase(candidate.bodies.begin() +
                             static_cast<std::ptrdiff_t>(
                                 first.index));
      break;
    }
    case DiagnosticKind166::EmptyBodyName: {
      Body166& body = candidate.bodies[first.index];
      body.name = "Unnamed water body";
      action = "authored placeholder body name for " + body.id +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind166::ParameterOutOfRange: {
      Body166& body = candidate.bodies[first.index];
      if (first.entity == "body") {
        for (const detail::ParamDomain166& domain :
             detail::body_domains166(body)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::body_field166(&body, domain.field);
          const std::int64_t placeholder = detail::clamp166(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for " +
                   body.id + " (was " +
                   std::to_string(domain.value) +
                   ", category window, flow balance and "
                   "capacity settled, disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_body166(&body);
      } else {
        Reach166& reach = body.reaches[first.sub_index];
        const std::string field = first.reference.substr(
            reach.id.size() + 1);
        for (const detail::ParamDomain166& domain :
             detail::reach_domains166(reach)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::reach_field166(&reach, domain.field);
          const std::int64_t placeholder = detail::clamp166(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for reach " +
                   reach.id + " in " + body.id + " (was " +
                   std::to_string(domain.value) +
                   ", continuity settled, disclosed "
                   "placeholder)";
          *target = placeholder;
        }
        detail::settle_reach166(body, &reach);
      }
      break;
    }
    case DiagnosticKind166::CategoryConflict: {
      Body166& body = candidate.bodies[first.index];
      const CategoryRange166 range =
          category_range166(body.category);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp166(*target, lo, hi);
        if (placeholder == *target) return;
        if (!fixes.empty()) fixes += ", ";
        fixes += std::string(name) + " " +
                 std::to_string(placeholder) + " (was " +
                 std::to_string(*target) + ")";
        *target = placeholder;
      };
      fix("area_milli_km2", &body.area_milli_km2, range.area_lo,
          range.area_hi);
      fix("mean_depth_milli_m", &body.mean_depth_milli_m,
          range.depth_lo, range.depth_hi);
      fix("salinity_milli_ppt", &body.salinity_milli_ppt,
          range.salinity_lo, range.salinity_hi);
      fix("surface_elevation_milli_m",
          &body.surface_elevation_milli_m, range.elevation_lo,
          range.elevation_hi);
      fix("temperature_milli_c", &body.temperature_milli_c,
          range.temperature_lo, range.temperature_hi);
      detail::settle_body166(&body);
      action = "authored placeholder " + fixes + " for " +
               body.id + " category " +
               category_name166(body.category) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind166::DuplicateReachId: {
      Body166& body = candidate.bodies[first.index];
      action = "dropped duplicate reach row " +
               body.reaches[first.sub_index].id + " in " +
               body.id + " (disclosed placeholder)";
      body.reaches.erase(body.reaches.begin() +
                         static_cast<std::ptrdiff_t>(
                             first.sub_index));
      break;
    }
    case DiagnosticKind166::DuplicateReach: {
      Body166& body = candidate.bodies[first.index];
      Reach166& reach = body.reaches[first.sub_index];
      // Length is part of the signature and touches
      // no continuity figure; pick the first length
      // whose signature is new in this body.
      std::set<std::string> signatures;
      for (std::size_t s = 0; s < body.reaches.size(); ++s)
        if (s != first.sub_index)
          signatures.insert(
              detail::reach_signature166(body.reaches[s]));
      const std::int64_t was = reach.length_milli_km;
      std::int64_t placeholder = was;
      for (std::int64_t step = 1000; step <= kMaxLengthMilliKm166;
           step += 1000) {
        const std::int64_t up = was + step;
        const std::int64_t down = was - step;
        Reach166 probe = reach;
        if (up <= kMaxLengthMilliKm166) {
          probe.length_milli_km = up;
          if (signatures.find(detail::reach_signature166(probe)) ==
              signatures.end()) {
            placeholder = up;
            break;
          }
        }
        if (down >= 1) {
          probe.length_milli_km = down;
          if (signatures.find(detail::reach_signature166(probe)) ==
              signatures.end()) {
            placeholder = down;
            break;
          }
        }
      }
      action = "authored placeholder length_milli_km " +
               std::to_string(placeholder) + " for reach " +
               reach.id + " in " + body.id + " (was " +
               std::to_string(was) + ", disclosed placeholder)";
      reach.length_milli_km = placeholder;
      break;
    }
    case DiagnosticKind166::ReachConflict:
    case DiagnosticKind166::ContinuityConflict: {
      Body166& body = candidate.bodies[first.index];
      Reach166& reach = body.reaches[first.sub_index];
      detail::settle_reach166(body, &reach);
      action = "authored placeholder kind/regime/gradient/"
               "discharge settlement for reach " +
               reach.id + " in " + body.id + " (kind " +
               reach_kind_name166(reach.kind) + ", regime " +
               flow_regime_name166(reach.regime) +
               ", discharge_milli_m3s " +
               std::to_string(reach.discharge_milli_m3s) +
               ", disclosed placeholder)";
      break;
    }
    case DiagnosticKind166::FlowImbalance: {
      Body166& body = candidate.bodies[first.index];
      const std::int64_t was_outflow = body.outflow_milli_m3s;
      detail::rebalance_flow166(&body);
      action = "rebalanced placeholder outflow_milli_m3s to " +
               std::to_string(body.outflow_milli_m3s) + " for " +
               body.id + " (was " + std::to_string(was_outflow) +
               ", inflow equals outflow plus evaporation, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind166::DanglingConfluence:
    case DiagnosticKind166::ConfluenceCycle: {
      Body166& body = candidate.bodies[first.index];
      Reach166& reach = body.reaches[first.sub_index];
      const std::string was = reach.flows_into;
      const std::string outlet =
          detail::outlet_reach166(body, reach.id);
      reach.flows_into = outlet;
      action = "repointed placeholder flows_into of reach " +
               reach.id + " in " + body.id + " from " + was +
               " to " +
               (outlet.empty() ? std::string("outlet (empty)")
                               : outlet) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind166::VolumeOverLimit: {
      Body166& body = candidate.bodies[first.index];
      if (first.entity == "reach") {
        Reach166& reach = body.reaches[first.sub_index];
        const std::int64_t was = reach.discharge_milli_m3s;
        // Trim velocity so continuity discharge lands
        // on the kind cap (settle_reach166).
        reach.velocity_milli_mps = kMaxVelocityMilliMps166;
        detail::settle_reach166(body, &reach);
        action = "authored placeholder discharge_milli_m3s " +
                 std::to_string(reach.discharge_milli_m3s) +
                 " for reach " + reach.id + " in " + body.id +
                 " (was " + std::to_string(was) +
                 ", velocity trimmed to the kind cap, "
                 "disclosed placeholder)";
      } else {
        const std::int64_t was =
            body.capacity_volume_milli_km3;
        detail::settle_body166(&body);
        action = "raised placeholder "
                 "capacity_volume_milli_km3 to " +
                 std::to_string(body.capacity_volume_milli_km3) +
                 " for " + body.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
  }
  const std::string error = validate_state166(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count166(candidate) >= diagnostics.size())
    return detail::err166(
        "HealNotReducing",
        std::string(diagnostic_kind_name166(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name166(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_hydrology_simulation166() {
  return detail::err166(
      "RuntimeHydrologySimulationRefused",
      "authored_only=true:runtime_hydrology_simulation="
      "NOT_DONE");
}
inline std::string claim_persistence166() {
  return detail::err166("PersistenceRefused",
                        "serialize166=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window166() {
  return detail::err166("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe166(const State166& state) {
  const Summary166 summary = summary166(state);
  return "Water166 bodies=" +
         std::to_string(summary.body_count) + " distinct=" +
         std::to_string(summary.distinct_body_count) +
         " reaches=" + std::to_string(summary.reach_count) +
         " total_volume_milli_km3=" +
         std::to_string(summary.total_volume_milli_km3) +
         " mean_volume_milli_km3=" +
         std::to_string(summary.mean_volume_milli_km3) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_hydrology_simulation="
         "NOT_DONE persistence=NOT_DONE real_window="
         "NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Water Bodies panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe166 {
  bool drawn = false;
  std::string title;
  std::vector<BodyRow166> body_rows;
  std::vector<ReachRow166> reach_rows;
  std::vector<Diagnostic166> diagnostics;
  Summary166 summary;
  std::size_t body_count = 0;
  std::size_t reach_count = 0;
  std::int64_t total_volume_milli_km3 = 0;
  std::int64_t mean_volume_milli_km3 = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult166 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t connectivity_bars_shown = 0;
  std::size_t reach_strips_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t body_rows_shown = 0;
  std::size_t reach_rows_shown = 0;
};

namespace detail {
inline void apply_edit166(State166* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text166(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_body_id166(const State166& state,
                                     const std::string& base) {
  if (state.find_body(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_body(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note166(
    const BodyEvaluation166& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateBodyId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult166 render_section166(
    State166* state, Probe166* probe = nullptr) {
  SectionResult166 result;
  Probe166 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe166();
  if (state == nullptr) {
    result.error = detail::err166("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title =
      "Water-body definitions / reaches & flow (166)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Water-body definitions / reaches & flow (166)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Water Bodies below water68; "
      "authored_only, runtime hydrology simulation "
      "NOT_DONE, real window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##166"))
    detail::apply_edit166(
        state, load_demo166(state),
        "loaded authored demo (11 body rows, 10 distinct, "
        "50 reaches, 6 named diagnostics; authored data "
        "only, nothing is simulated)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##166"))
    detail::apply_edit166(state, clear166(state),
                          "cleared to no water-body "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##166")) {
    std::string healed;
    const std::string error = heal_first166(state, &healed);
    detail::apply_edit166(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add River##166")) {
    const std::string id =
        detail::unique_body_id166(*state, "river");
    Body166 body = make_body166(
        id, id, Category166::River, 500000, 2000000, 3000,
        6000, 12000, 320000, 300000, 20000, 500, 12000);
    body.reaches.push_back(make_reach166(
        "main_stem", "Main stem", ReachKind166::MainStem,
        FlowRegime166::Perennial, "", 120000, 50000, 4000,
        2000, 300000, 1500));
    body.reaches.push_back(make_reach166(
        "upper_tributary", "Upper tributary",
        ReachKind166::Tributary, FlowRegime166::Perennial,
        "main_stem", 60000, 20000, 2000, 5000, 40000, 1000));
    detail::apply_edit166(
        state, add_body166(state, body),
        "added river body " + id +
            " (main stem + tributary reaches)");
  }

  const std::vector<BodyRow166> body_rows = body_rows166(*state);
  const std::vector<ReachRow166> reach_rows =
      reach_rows166(*state);
  const std::vector<Diagnostic166> diagnostics =
      diagnostics166(*state);
  const Summary166 summary = summary166(*state);
  probe->body_rows = body_rows;
  probe->reach_rows = reach_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->body_count = summary.body_count;
  probe->reach_count = summary.reach_count;
  probe->total_volume_milli_km3 = summary.total_volume_milli_km3;
  probe->mean_volume_milli_km3 = summary.mean_volume_milli_km3;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu water-body definitions (%zu distinct, known "
      "total volume %lld milli km3, mean volume %lld, "
      "total area %lld milli km2, mean temperature %lld "
      "milli C, mean connectivity %lld permille, %zu "
      "withheld), %zu reaches, capacity %zu, %zu "
      "diagnostics (%zu body, %zu reach, %zu capacity), "
      "summary %s",
      summary.body_count, summary.distinct_body_count,
      static_cast<long long>(summary.total_volume_milli_km3),
      static_cast<long long>(summary.mean_volume_milli_km3),
      static_cast<long long>(summary.total_area_milli_km2),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_body_count, summary.reach_count,
      state->capacity, summary.diagnostic_count,
      summary.body_diag_count, summary.reach_diag_count,
      summary.capacity_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Connectivity bars: connectivity permille per
  // authored body row, volume ratio as a marker.
  // Withheld rows are grey and named, never shown
  // as a value.
  if (!state->bodies.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->bodies.size()) + 8.0f;
    if (ImGui::BeginChild(
            "##water166_connectivity", ImVec2(0.0f, canvas_h),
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
                    "body (category, area, mean depth)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "connectivity permille (marker: volume "
                    "ratio)");
      const ImU32 category_colors[8] = {
          IM_COL32(60, 140, 220, 255),  IM_COL32(90, 170, 230, 255),
          IM_COL32(40, 110, 200, 255),  IM_COL32(80, 190, 170, 255),
          IM_COL32(70, 170, 120, 255),  IM_COL32(160, 220, 240, 255),
          IM_COL32(100, 130, 190, 255), IM_COL32(30, 80, 170, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->bodies.size(); ++i) {
        const Body166& body = state->bodies[i];
        const bool duplicate = !seen.insert(body.id).second;
        const BodyEvaluation166 evaluation =
            evaluate_body166(*state, body.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, depth %lld)", body.id.c_str(),
            category_name166(body.category),
            static_cast<long long>(body.area_milli_km2),
            static_cast<long long>(body.mean_depth_milli_m));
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
              static_cast<int>(body.category);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * std::min(fraction, 1.0f),
                     bar_max.y),
              category_colors[color_index]);
          const float ratio_fraction = std::min(
              1.0f, static_cast<float>(
                        evaluation.volume_ratio_permille) /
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
              detail::withheld_note166(evaluation, duplicate);
        } else {
          note_text =
              std::to_string(evaluation.connectivity_permille) +
              " permille, volume ratio " +
              std::to_string(evaluation.volume_ratio_permille) +
              ", health " +
              std::to_string(evaluation.health_permille) + ", " +
              std::to_string(evaluation.reach_count) +
              " reaches";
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
        "bodies are grey and named, nothing is simulated.");
  }

  // Reach strips: one block per distinct reach,
  // width by discharge, coloured by kind. Withheld
  // bodies are grey and named.
  if (!state->bodies.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->bodies.size()) + 8.0f;
    if (ImGui::BeginChild(
            "##water166_reaches", ImVec2(0.0f, canvas_h), true,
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
                    "body (reaches, tributaries, kinds)");
      draw->AddText(ImVec2(plot_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "reach blocks by kind, width = discharge");
      const ImU32 kind_colors[5] = {
          IM_COL32(50, 130, 220, 255),  IM_COL32(90, 180, 230, 255),
          IM_COL32(240, 150, 80, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->bodies.size(); ++i) {
        const Body166& body = state->bodies[i];
        const bool duplicate = !seen.insert(body.id).second;
        const BodyEvaluation166 evaluation =
            evaluate_body166(*state, body.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu reaches, %zu tributaries, %zu kinds)",
            body.id.c_str(), evaluation.reach_count,
            evaluation.tributary_count,
            evaluation.distinct_kind_count);
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 plot_min(plot_x, y + 4.0f);
        const ImVec2 plot_max(plot_x + plot_w, y + strip_h - 6.0f);
        draw->AddRectFilled(plot_min, plot_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld &&
            evaluation.total_discharge_milli_m3s > 0) {
          float cursor = plot_x;
          for (const Reach166* reach :
               distinct_reaches166(body)) {
            const float block_w =
                plot_w *
                static_cast<float>(reach->discharge_milli_m3s) /
                static_cast<float>(
                    evaluation.total_discharge_milli_m3s);
            const int color_index =
                static_cast<int>(reach->kind);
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
                            reach->id.c_str());
            cursor += block_w;
          }
        }
        draw->AddRect(plot_min, plot_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0, 1.0f);
        std::string note_text;
        if (duplicate || evaluation.withheld) {
          note_text =
              detail::withheld_note166(evaluation, duplicate);
        } else {
          note_text = std::to_string(evaluation.reach_count) +
                      " reaches, total discharge " +
                      std::to_string(
                          evaluation
                              .total_discharge_milli_m3s) +
                      " milli m3/s";
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s", note_text.c_str());
        draw->AddText(ImVec2(plot_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.reach_strips_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Reach strips: authored reaches only (main stem "
        "blue, tributary pale blue, distributary orange, "
        "canal grey, spillway red); withheld bodies are "
        "grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic166& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!body_rows.empty() &&
      ImGui::BeginTable("##water166_bodies_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Body",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Category",
                            ImGuiTableColumnFlags_WidthFixed,
                            130.0f);
    ImGui::TableSetupColumn("Area / depth",
                            ImGuiTableColumnFlags_WidthFixed,
                            240.0f);
    ImGui::TableSetupColumn("Volume",
                            ImGuiTableColumnFlags_WidthFixed,
                            210.0f);
    ImGui::TableSetupColumn("Connectivity",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Reaches",
                            ImGuiTableColumnFlags_WidthFixed,
                            110.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const BodyRow166& row : body_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.body_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.category.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld milli km2, %lld milli m",
                  static_cast<long long>(row.area_milli_km2),
                  static_cast<long long>(row.mean_depth_milli_m));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli km3",
          static_cast<long long>(row.volume_milli_km3));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.volume_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu reaches", row.reach_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text166(row.status);
      ++result.body_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!reach_rows.empty() &&
      ImGui::BeginTable("##water166_reaches_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Body",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Reach",
                            ImGuiTableColumnFlags_WidthFixed,
                            160.0f);
    ImGui::TableSetupColumn("Kind / regime",
                            ImGuiTableColumnFlags_WidthFixed,
                            210.0f);
    ImGui::TableSetupColumn("Flows into",
                            ImGuiTableColumnFlags_WidthFixed,
                            160.0f);
    ImGui::TableSetupColumn("Discharge",
                            ImGuiTableColumnFlags_WidthFixed,
                            210.0f);
    ImGui::TableSetupColumn("Velocity / length",
                            ImGuiTableColumnFlags_WidthFixed,
                            220.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const ReachRow166& row : reach_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.body_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.reach_id.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%s / %s", row.kind.c_str(),
                  row.regime.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::TextUnformatted(row.flows_into.empty()
                                 ? "(outlet)"
                                 : row.flows_into.c_str());
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld milli m3/s",
          static_cast<long long>(row.discharge_milli_m3s));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text(
          "%lld milli m/s / %lld milli km",
          static_cast<long long>(row.velocity_milli_mps),
          static_cast<long long>(row.length_milli_km));
      ImGui::TableSetColumnIndex(6);
      detail::status_text166(row.status);
      ++result.reach_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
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
  probe->footer = describe166(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::water166
