#pragma once

// Shuttleforge editor step: navmesh bake preview
// data layer (one-hundred-forty-sixth cut B group,
// 2026-12-27). The Navmesh Bake panel (panels84
// draw_navmesh_bake over navmesh63) authors bake
// params, areas and off-mesh links and shows a
// readiness estimate, but there was no way to
// inspect area-type costs, agent fit, tile / cell
// coverage per authored region, or to preview how
// a bake job would report progress. This cut adds
// that preview data layer as a section of the
// existing Navmesh Bake panel, below the bake
// plan: it is not a new panel, it is not
// registered, the panel registry stays 68 and the
// i18n table stays 114; the section copy is
// English matching the panel, so the CJK atlas
// merge (359) ripple is zero. editor_app.cpp is
// unchanged (reached through the existing navmesh
// dispatch; the navbake state lives in panels84
// NavmeshState).
//
// Model: authored area types (id, kind, traversal
// cost), authored agent profiles (radius, height,
// max slope, max step height; one active agent),
// authored bake settings (cell size / height,
// tile size in cells, bake bounds, authored
// estimated total, high-cost threshold) and
// authored region rows (region name, area type,
// geometry centre / extent, authored slope sample,
// step height, clearance, connected flag). No
// geometry is imported and no mesh is read:
// every number is authored data (load_demo146
// seeds a disclosed authored example).
//
// Coverage rows: footprint = extent_x * extent_z,
// cells covered = footprint / cell_size^2, tiles
// touched from the region rectangle against the
// tile grid, coverage fraction against the bake
// bounds. A region with no geometry, a degenerate
// footprint or no slope sample is named per row
// and its coverage / reachable values are
// withheld (-1), never faked. A not-walkable,
// too-steep (slope past the active agent), step-
// too-high, low-clearance, disconnected
// (unreachable) or out-of-bounds region is named
// per row with reachable cells honestly zero.
// High traversal cost past the authored threshold
// is named. Summary coverage is known coverage
// only: while a region is withheld the summary
// names CoverageIncomplete, and authored overlap
// past the bounds names OverCoverage. No
// pathfinding is solved and no connectivity is
// derived: connected is authored data.
//
// Bake job preview: a simulated state machine
// (idle / queued / baking / paused / done /
// failed / cancelled) with progress permille,
// percent, an ETA estimate from the authored
// estimated total and the simulated elapsed
// time, cancel and retry. It is
// simulated_preview_only=true everywhere:
// advancing it moves authored preview numbers, it
// never bakes a navmesh and never solves a path.
// Real navmesh bake NOT_DONE, pathfinding solve
// NOT_DONE, geometry import NOT_DONE; the claim
// functions refuse by name. Queueing is refused
// by name while any region has no geometry, a
// degenerate footprint or no slope sample, while
// no agent is active, or while no region is
// reachable; structural edits are refused by name
// while a preview job is queued / baking /
// paused, so the preview denominator never
// changes under a running preview.
//
// Every edit is transactional: add / remove area
// type (in use refused), set area kind / cost,
// add / remove agent (active refused), set active
// agent, set agent radius / height / slope /
// step, set cell size / height, tile size, bounds,
// estimated total, cost threshold, add / remove
// region, set region area / geometry / slope /
// step / clearance / connected, queue / start /
// pause / resume / cancel / retry / fail /
// advance the preview job, load demo and clear
// validate a candidate state whole and commit
// only on success; a named refusal (duplicate or
// missing area / agent / region, parameter out of
// range, cell past agent radius, bake transition
// refused, capacity, null) leaves the state
// byte-identical (serialize146). Serialization is
// strict text with a strict parser: malformed
// input is refused by name and the target state
// is untouched.
//
// Honest gaps: real navmesh bake NOT_DONE,
// pathfinding solve NOT_DONE, geometry import
// NOT_DONE, navbake persistence to disk or
// project files NOT_DONE (serialize146 is a
// canonical in-memory text form, not a saved
// format wired to files); real window, real
// click/drag and GPU rendering NOT_VERIFIED
// (headless injected ImGui IO + CPU
// rasterisation only). A3 is not authorized and
// no AiPolicy is widened here. Header-only;
// needs the vendored ImGui include path for the
// section render.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

namespace wf::editor::navbake146 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInNavmeshPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRealNavmeshBakeDone = false;
inline constexpr bool kPathfindingSolveDone = false;
inline constexpr bool kGeometryImportDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kSimulatedPreviewOnly = true;
inline constexpr std::size_t kAppPanelCount146 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxAreaTypes146 = 64;
inline constexpr std::size_t kMaxAgents146 = 64;
inline constexpr std::size_t kMaxRegions146 = 4096;
inline constexpr std::size_t kMaxIdLen146 = 64;
inline constexpr double kMaxAreaCost146 = 1000.0;
inline constexpr double kMaxEstimatedTotalS146 = 86400.0;
inline constexpr double kExtentEpsilon146 = 1e-9;
inline constexpr std::uint64_t kMaxEstimatedVoxels146 =
    512ull * 1024ull * 1024ull;

enum class AreaKind146 {
  Walkable,
  NotWalkable,
  Jump,
  Swim,
  Door,
  Custom
};

inline const char* area_kind_name146(AreaKind146 kind) {
  switch (kind) {
    case AreaKind146::Walkable: return "walkable";
    case AreaKind146::NotWalkable: return "not_walkable";
    case AreaKind146::Jump: return "jump";
    case AreaKind146::Swim: return "swim";
    case AreaKind146::Door: return "door";
    case AreaKind146::Custom: return "custom";
  }
  return "unknown";
}

inline bool area_kind_from_name146(const std::string& name,
                                   AreaKind146* kind) {
  if (name == "walkable")
    *kind = AreaKind146::Walkable;
  else if (name == "not_walkable")
    *kind = AreaKind146::NotWalkable;
  else if (name == "jump")
    *kind = AreaKind146::Jump;
  else if (name == "swim")
    *kind = AreaKind146::Swim;
  else if (name == "door")
    *kind = AreaKind146::Door;
  else if (name == "custom")
    *kind = AreaKind146::Custom;
  else
    return false;
  return true;
}

enum class JobStatus146 {
  Idle,
  Queued,
  Baking,
  Paused,
  Done,
  Failed,
  Cancelled
};

inline const char* job_status_name146(JobStatus146 status) {
  switch (status) {
    case JobStatus146::Idle: return "idle";
    case JobStatus146::Queued: return "queued";
    case JobStatus146::Baking: return "baking";
    case JobStatus146::Paused: return "paused";
    case JobStatus146::Done: return "done";
    case JobStatus146::Failed: return "failed";
    case JobStatus146::Cancelled: return "cancelled";
  }
  return "unknown";
}

inline bool job_active146(JobStatus146 status) {
  return status == JobStatus146::Queued ||
         status == JobStatus146::Baking ||
         status == JobStatus146::Paused;
}

namespace detail {
inline std::string err146(const char* name,
                          const std::string& detail) {
  std::string out = "Navbake146";
  out += name;
  if (!detail.empty()) out += ":" + detail;
  return out;
}
inline std::string num146(double value) {
  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%.17g", value);
  return buffer;
}
inline bool id_ok146(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLen146) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline bool finite_in146(double value, double lo, double hi) {
  return std::isfinite(value) && value >= lo && value <= hi;
}
}  // namespace detail

// ---- State -----------------------------------------
struct Settings146 {
  double cell_size = 0.5;    // xz voxel size, metres
  double cell_height = 0.25; // y voxel size, metres
  int tile_size_cells = 32;  // tile edge in cells
  double bounds_width_m = 64.0;
  double bounds_depth_m = 64.0;
  double bounds_height_m = 16.0;
  // Authored simulated estimate for ETA preview.
  double estimated_total_s = 90.0;
  // Area cost above this names HighCost per row.
  double cost_threshold = 2.5;
  bool operator==(const Settings146& other) const {
    return cell_size == other.cell_size &&
           cell_height == other.cell_height &&
           tile_size_cells == other.tile_size_cells &&
           bounds_width_m == other.bounds_width_m &&
           bounds_depth_m == other.bounds_depth_m &&
           bounds_height_m == other.bounds_height_m &&
           estimated_total_s == other.estimated_total_s &&
           cost_threshold == other.cost_threshold;
  }
};

struct AreaType146 {
  std::string id;
  AreaKind146 kind = AreaKind146::Walkable;
  // Traversal cost multiplier, >= 1 keeps any
  // future heuristic admissible; below 1 refused.
  double cost = 1.0;
  bool operator==(const AreaType146& other) const {
    return id == other.id && kind == other.kind &&
           cost == other.cost;
  }
};

struct Agent146 {
  std::string id;
  double radius_m = 0.6;
  double height_m = 1.8;
  double max_slope_deg = 45.0;
  double max_step_height_m = 0.4;
  bool operator==(const Agent146& other) const {
    return id == other.id && radius_m == other.radius_m &&
           height_m == other.height_m &&
           max_slope_deg == other.max_slope_deg &&
           max_step_height_m == other.max_step_height_m;
  }
};

struct Region146 {
  std::string id;       // region name
  std::string area_id;  // area type id
  bool has_geometry = true;
  // Top-down authored rectangle, metres from the
  // bake bounds centre. has_geometry=false
  // requires both extents exactly zero; a zero
  // extent with geometry is degenerate.
  double center_x_m = 0.0;
  double center_z_m = 0.0;
  double extent_x_m = 0.0;
  double extent_z_m = 0.0;
  // Authored slope sample. has_slope=false
  // requires slope_deg exactly zero and the steep
  // verdict is withheld, never guessed.
  bool has_slope = true;
  double slope_deg = 0.0;
  double step_height_m = 0.0;
  double clearance_m = 10.0;
  // Authored connectivity to the spawn side; no
  // path is solved to derive it (NOT_DONE).
  bool connected = true;
  bool operator==(const Region146& other) const {
    return id == other.id && area_id == other.area_id &&
           has_geometry == other.has_geometry &&
           center_x_m == other.center_x_m &&
           center_z_m == other.center_z_m &&
           extent_x_m == other.extent_x_m &&
           extent_z_m == other.extent_z_m &&
           has_slope == other.has_slope &&
           slope_deg == other.slope_deg &&
           step_height_m == other.step_height_m &&
           clearance_m == other.clearance_m &&
           connected == other.connected;
  }
};

// Simulated bake preview job. Advancing it moves
// authored preview numbers only; no navmesh is
// baked and no path is solved (NOT_DONE).
struct Job146 {
  JobStatus146 status = JobStatus146::Idle;
  int progress_permille = 0;  // 0..1000
  double elapsed_preview_s = 0.0;
  int attempt = 0;
  std::string failure_reason;  // failed only
  bool simulated_preview_only = true;
  bool operator==(const Job146& other) const {
    return status == other.status &&
           progress_permille == other.progress_permille &&
           elapsed_preview_s == other.elapsed_preview_s &&
           attempt == other.attempt &&
           failure_reason == other.failure_reason &&
           simulated_preview_only ==
               other.simulated_preview_only;
  }
};

struct State146 {
  Settings146 settings;
  std::vector<AreaType146> areas;
  std::vector<Agent146> agents;
  std::string active_agent_id;  // empty = none
  std::vector<Region146> regions;
  Job146 job;
  // UI-only, excluded from serialization.
  std::string last_error;
  std::string last_status;
};

inline State146 make_default_state146() { return State146(); }

inline const AreaType146* find_area146(
    const State146& state, const std::string& id) {
  for (const AreaType146& area : state.areas)
    if (area.id == id) return &area;
  return nullptr;
}

inline const Agent146* find_agent146(const State146& state,
                                     const std::string& id) {
  for (const Agent146& agent : state.agents)
    if (agent.id == id) return &agent;
  return nullptr;
}

inline const Agent146* active_agent146(const State146& state) {
  if (state.active_agent_id.empty()) return nullptr;
  return find_agent146(state, state.active_agent_id);
}

inline const Region146* find_region146(
    const State146& state, const std::string& id) {
  for (const Region146& region : state.regions)
    if (region.id == id) return &region;
  return nullptr;
}

// ---- Validation ------------------------------------
inline std::string validate_state146(const State146& state) {
  const Settings146& settings = state.settings;
  if (!detail::finite_in146(settings.cell_size, 0.01, 10.0))
    return detail::err146(
        "CellSizeOutOfRange",
        "cell_size=" + detail::num146(settings.cell_size));
  if (!detail::finite_in146(settings.cell_height, 0.01, 10.0))
    return detail::err146(
        "CellHeightOutOfRange",
        "cell_height=" +
            detail::num146(settings.cell_height));
  if (settings.tile_size_cells < 8 ||
      settings.tile_size_cells > 512)
    return detail::err146(
        "TileSizeOutOfRange",
        "tile_size_cells=" +
            std::to_string(settings.tile_size_cells));
  if (!detail::finite_in146(settings.bounds_width_m, 1.0,
                            100000.0) ||
      !detail::finite_in146(settings.bounds_depth_m, 1.0,
                            100000.0) ||
      !detail::finite_in146(settings.bounds_height_m, 0.1,
                            10000.0))
    return detail::err146(
        "BoundsOutOfRange",
        "width=" + detail::num146(settings.bounds_width_m) +
            " depth=" +
            detail::num146(settings.bounds_depth_m) +
            " height=" +
            detail::num146(settings.bounds_height_m));
  if (!detail::finite_in146(settings.estimated_total_s, 1.0,
                            kMaxEstimatedTotalS146))
    return detail::err146(
        "EstimatedTotalOutOfRange",
        "estimated_total_s=" +
            detail::num146(settings.estimated_total_s));
  if (!detail::finite_in146(settings.cost_threshold, 1.0,
                            kMaxAreaCost146))
    return detail::err146(
        "CostThresholdOutOfRange",
        "cost_threshold=" +
            detail::num146(settings.cost_threshold));
  // Estimated voxel grid cap, overflow-safe: a
  // preview denominator a baker could never hold
  // is refused by name, not estimated anyway.
  {
    const double cells_x = std::ceil(settings.bounds_width_m /
                                     settings.cell_size);
    const double cells_y = std::ceil(
        settings.bounds_height_m / settings.cell_height);
    const double cells_z = std::ceil(settings.bounds_depth_m /
                                     settings.cell_size);
    if (!(cells_x * cells_y * cells_z <=
          static_cast<double>(kMaxEstimatedVoxels146)))
      return detail::err146(
          "EstimatedGridTooLarge",
          "cells=" + detail::num146(cells_x) + "x" +
              detail::num146(cells_y) + "x" +
              detail::num146(cells_z));
  }
  if (state.areas.size() > kMaxAreaTypes146)
    return detail::err146(
        "TooManyAreaTypes",
        "areas=" + std::to_string(state.areas.size()));
  if (state.agents.size() > kMaxAgents146)
    return detail::err146(
        "TooManyAgents",
        "agents=" + std::to_string(state.agents.size()));
  if (state.regions.size() > kMaxRegions146)
    return detail::err146(
        "TooManyRegions",
        "regions=" + std::to_string(state.regions.size()));
  for (std::size_t i = 0; i < state.areas.size(); ++i) {
    const AreaType146& area = state.areas[i];
    if (!detail::id_ok146(area.id))
      return detail::err146("AreaIdInvalid",
                            "area=" + area.id);
    for (std::size_t j = i + 1; j < state.areas.size(); ++j)
      if (state.areas[j].id == area.id)
        return detail::err146("DuplicateArea",
                              "area=" + area.id);
    if (static_cast<int>(area.kind) < 0 ||
        static_cast<int>(area.kind) > 5)
      return detail::err146("AreaKindInvalid",
                            "area=" + area.id);
    if (!detail::finite_in146(area.cost, 1.0,
                              kMaxAreaCost146))
      return detail::err146(
          "AreaCostOutOfRange",
          "area=" + area.id +
              " cost=" + detail::num146(area.cost));
  }
  for (std::size_t i = 0; i < state.agents.size(); ++i) {
    const Agent146& agent = state.agents[i];
    if (!detail::id_ok146(agent.id))
      return detail::err146("AgentIdInvalid",
                            "agent=" + agent.id);
    for (std::size_t j = i + 1; j < state.agents.size(); ++j)
      if (state.agents[j].id == agent.id)
        return detail::err146("DuplicateAgent",
                              "agent=" + agent.id);
    if (!detail::finite_in146(agent.radius_m, 0.01, 10.0))
      return detail::err146(
          "AgentRadiusOutOfRange",
          "agent=" + agent.id +
              " radius=" + detail::num146(agent.radius_m));
    if (!detail::finite_in146(agent.height_m, 0.01, 20.0))
      return detail::err146(
          "AgentHeightOutOfRange",
          "agent=" + agent.id +
              " height=" + detail::num146(agent.height_m));
    if (!detail::finite_in146(agent.max_slope_deg, 0.0, 89.0))
      return detail::err146(
          "AgentSlopeOutOfRange",
          "agent=" + agent.id + " max_slope_deg=" +
              detail::num146(agent.max_slope_deg));
    if (!detail::finite_in146(agent.max_step_height_m, 0.0,
                              20.0))
      return detail::err146(
          "AgentStepOutOfRange",
          "agent=" + agent.id + " max_step_height_m=" +
              detail::num146(agent.max_step_height_m));
    if (agent.max_step_height_m >= agent.height_m)
      return detail::err146(
          "StepNotBelowAgentHeight",
          "agent=" + agent.id + " max_step_height_m=" +
              detail::num146(agent.max_step_height_m) +
              " height=" + detail::num146(agent.height_m));
  }
  if (state.agents.empty()) {
    if (!state.active_agent_id.empty())
      return detail::err146(
          "ActiveAgentMissing",
          "agent=" + state.active_agent_id);
  } else if (state.active_agent_id.empty()) {
    return detail::err146("ActiveAgentMissing", "agent=none");
  } else if (find_agent146(state, state.active_agent_id) ==
             nullptr) {
    return detail::err146("AgentMissing",
                          "agent=" + state.active_agent_id);
  }
  const Agent146* active = active_agent146(state);
  if (active != nullptr) {
    if (settings.cell_size > active->radius_m)
      return detail::err146(
          "CellSizeExceedsAgentRadius",
          "cell_size=" + detail::num146(settings.cell_size) +
              " agent=" + active->id +
              " radius=" + detail::num146(active->radius_m));
    if (settings.cell_height > active->height_m)
      return detail::err146(
          "CellHeightExceedsAgentHeight",
          "cell_height=" +
              detail::num146(settings.cell_height) +
              " agent=" + active->id +
              " height=" + detail::num146(active->height_m));
  }
  for (std::size_t i = 0; i < state.regions.size(); ++i) {
    const Region146& region = state.regions[i];
    if (!detail::id_ok146(region.id))
      return detail::err146("RegionIdInvalid",
                            "region=" + region.id);
    for (std::size_t j = i + 1; j < state.regions.size();
         ++j)
      if (state.regions[j].id == region.id)
        return detail::err146("DuplicateRegion",
                              "region=" + region.id);
    if (find_area146(state, region.area_id) == nullptr)
      return detail::err146(
          "AreaMissing", "region=" + region.id +
                             " area=" + region.area_id);
    if (!detail::finite_in146(region.center_x_m, -100000.0,
                              100000.0) ||
        !detail::finite_in146(region.center_z_m, -100000.0,
                              100000.0))
      return detail::err146("RegionCenterOutOfRange",
                            "region=" + region.id);
    if (!detail::finite_in146(region.extent_x_m, 0.0,
                              100000.0) ||
        !detail::finite_in146(region.extent_z_m, 0.0,
                              100000.0))
      return detail::err146(
          "RegionExtentOutOfRange",
          "region=" + region.id + " extent_x=" +
              detail::num146(region.extent_x_m) +
              " extent_z=" +
              detail::num146(region.extent_z_m));
    if (!region.has_geometry &&
        (region.extent_x_m != 0.0 || region.extent_z_m != 0.0))
      return detail::err146(
          "NoGeometryWithExtent",
          "region=" + region.id + " extent_x=" +
              detail::num146(region.extent_x_m) +
              " extent_z=" +
              detail::num146(region.extent_z_m));
    if (!detail::finite_in146(region.slope_deg, 0.0, 90.0))
      return detail::err146(
          "RegionSlopeOutOfRange",
          "region=" + region.id +
              " slope_deg=" + detail::num146(region.slope_deg));
    if (!region.has_slope && region.slope_deg != 0.0)
      return detail::err146(
          "SlopeUnknownWithValue",
          "region=" + region.id +
              " slope_deg=" + detail::num146(region.slope_deg));
    if (!detail::finite_in146(region.step_height_m, 0.0,
                              20.0))
      return detail::err146(
          "RegionStepOutOfRange",
          "region=" + region.id + " step_height_m=" +
              detail::num146(region.step_height_m));
    if (!detail::finite_in146(region.clearance_m, 0.0,
                              1000.0))
      return detail::err146(
          "RegionClearanceOutOfRange",
          "region=" + region.id + " clearance_m=" +
              detail::num146(region.clearance_m));
  }
  const Job146& job = state.job;
  if (!job.simulated_preview_only)
    return detail::err146("SimulatedPreviewOnlyRequired",
                          "job");
  if (job.progress_permille < 0 ||
      job.progress_permille > 1000)
    return detail::err146(
        "ProgressOutOfRange",
        "progress_permille=" +
            std::to_string(job.progress_permille));
  if (!detail::finite_in146(job.elapsed_preview_s, 0.0,
                            kMaxEstimatedTotalS146))
    return detail::err146(
        "ElapsedOutOfRange",
        "elapsed_preview_s=" +
            detail::num146(job.elapsed_preview_s));
  if (job.attempt < 0 || job.attempt > 10000)
    return detail::err146(
        "AttemptOutOfRange",
        "attempt=" + std::to_string(job.attempt));
  const std::string status = job_status_name146(job.status);
  if (job.status == JobStatus146::Idle &&
      (job.progress_permille != 0 ||
       job.elapsed_preview_s != 0.0 || job.attempt != 0))
    return detail::err146("JobStateInconsistent",
                          "status=" + status);
  if (job.status != JobStatus146::Idle && job.attempt < 1)
    return detail::err146("JobStateInconsistent",
                          "status=" + status + " attempt=0");
  if (job.status == JobStatus146::Queued &&
      (job.progress_permille != 0 ||
       job.elapsed_preview_s != 0.0))
    return detail::err146("JobStateInconsistent",
                          "status=" + status);
  if ((job.status == JobStatus146::Baking ||
       job.status == JobStatus146::Paused ||
       job.status == JobStatus146::Failed ||
       job.status == JobStatus146::Cancelled) &&
      job.progress_permille >= 1000)
    return detail::err146("JobStateInconsistent",
                          "status=" + status);
  if (job.status == JobStatus146::Done &&
      job.progress_permille != 1000)
    return detail::err146("JobStateInconsistent",
                          "status=" + status);
  if (job.status == JobStatus146::Failed) {
    if (!detail::id_ok146(job.failure_reason) ||
        job.failure_reason == "none")
      return detail::err146(
          "FailureReasonInvalid",
          "reason=" + job.failure_reason);
  } else if (!job.failure_reason.empty()) {
    return detail::err146("JobStateInconsistent",
                          "status=" + status +
                              " failure_reason set");
  }
  return "";
}

// ---- Coverage rows ---------------------------------
// One named row per region. Withheld values are
// -1 and the status names why; nothing is faked
// for a region with no geometry, a degenerate
// footprint or no slope sample.
struct RegionRow146 {
  std::string region_id;
  std::string area_id;
  std::string area_kind;
  double area_cost = 0.0;
  bool has_geometry = true;
  double center_x_m = 0.0;
  double center_z_m = 0.0;
  double extent_x_m = 0.0;
  double extent_z_m = 0.0;
  double footprint_m2 = -1.0;
  double coverage_fraction = -1.0;  // of bake bounds
  double cells_covered = -1.0;
  long long tiles_touched = -1;
  // -1 withheld (missing authored data), 0 when
  // authored data says the active agent cannot
  // reach or traverse the region.
  double reachable_cells = -1.0;
  double cost_weighted_cells = -1.0;
  bool has_slope = true;
  double slope_deg = -1.0;  // -1 unknown
  double step_height_m = 0.0;
  double clearance_m = 0.0;
  bool connected = true;
  bool no_geometry = false;
  bool degenerate = false;
  bool slope_unknown = false;
  bool agent_missing = false;
  bool not_walkable = false;
  bool too_steep = false;
  bool step_too_high = false;
  bool low_clearance = false;
  bool disconnected = false;
  bool out_of_bounds = false;
  bool high_cost = false;
  bool reachable = false;
  std::string status;
};

struct AreaRow146 {
  std::string area_id;
  std::string area_kind;
  double cost = 0.0;
  std::size_t region_count = 0;
  // Known footprint only; incomplete=true while
  // an assigned region is withheld.
  double footprint_known_m2 = 0.0;
  double reachable_footprint_m2 = 0.0;
  bool incomplete = false;
  bool unused = false;
  std::string status;
};

struct Summary146 {
  double bounds_area_m2 = 0.0;
  double tile_world_m = 0.0;
  std::uint64_t cells_x = 0;
  std::uint64_t cells_y = 0;
  std::uint64_t cells_z = 0;
  std::uint64_t tiles_x = 0;
  std::uint64_t tiles_z = 0;
  std::uint64_t tiles_total = 0;
  std::uint64_t estimated_voxels = 0;
  double footprint_known_m2 = 0.0;
  double coverage_known_fraction = 0.0;
  double reachable_footprint_m2 = 0.0;
  double reachable_coverage_fraction = 0.0;
  double covered_cells_known = 0.0;
  double reachable_cells = 0.0;
  double cost_weighted_cells = 0.0;
  std::size_t reachable_count = 0;
  std::size_t too_steep_count = 0;
  std::size_t unreachable_count = 0;
  std::size_t withheld_count = 0;
  std::size_t high_cost_count = 0;
  std::size_t out_of_bounds_count = 0;
  bool incomplete = false;
  bool over_coverage = false;
  std::string status;
};

inline std::vector<RegionRow146> region_rows146(
    const State146& state) {
  const Settings146& settings = state.settings;
  const Agent146* active = active_agent146(state);
  const double bounds_area =
      settings.bounds_width_m * settings.bounds_depth_m;
  const double tile_world =
      static_cast<double>(settings.tile_size_cells) *
      settings.cell_size;
  std::vector<RegionRow146> rows;
  for (const Region146& region : state.regions) {
    RegionRow146 row;
    row.region_id = region.id;
    row.area_id = region.area_id;
    const AreaType146* area = find_area146(state, region.area_id);
    row.area_kind =
        area != nullptr ? area_kind_name146(area->kind) : "";
    row.area_cost = area != nullptr ? area->cost : 0.0;
    row.has_geometry = region.has_geometry;
    row.center_x_m = region.center_x_m;
    row.center_z_m = region.center_z_m;
    row.extent_x_m = region.extent_x_m;
    row.extent_z_m = region.extent_z_m;
    row.has_slope = region.has_slope;
    row.slope_deg = region.has_slope ? region.slope_deg : -1.0;
    row.step_height_m = region.step_height_m;
    row.clearance_m = region.clearance_m;
    row.connected = region.connected;
    row.no_geometry = !region.has_geometry;
    row.degenerate =
        region.has_geometry &&
        (region.extent_x_m <= kExtentEpsilon146 ||
         region.extent_z_m <= kExtentEpsilon146);
    row.slope_unknown = !region.has_slope;
    row.agent_missing = active == nullptr;
    row.not_walkable =
        area != nullptr &&
        area->kind == AreaKind146::NotWalkable;
    row.high_cost = row.area_cost > settings.cost_threshold;
    row.disconnected = !region.connected;
    if (active != nullptr && region.has_slope)
      row.too_steep =
          region.slope_deg > active->max_slope_deg;
    if (active != nullptr) {
      row.step_too_high =
          region.step_height_m > active->max_step_height_m;
      row.low_clearance =
          region.clearance_m < active->height_m;
    }
    if (region.has_geometry && !row.degenerate) {
      const double min_x =
          region.center_x_m - region.extent_x_m / 2.0;
      const double max_x =
          region.center_x_m + region.extent_x_m / 2.0;
      const double min_z =
          region.center_z_m - region.extent_z_m / 2.0;
      const double max_z =
          region.center_z_m + region.extent_z_m / 2.0;
      row.out_of_bounds =
          min_x < -settings.bounds_width_m / 2.0 - 1e-9 ||
          max_x > settings.bounds_width_m / 2.0 + 1e-9 ||
          min_z < -settings.bounds_depth_m / 2.0 - 1e-9 ||
          max_z > settings.bounds_depth_m / 2.0 + 1e-9;
      row.footprint_m2 = region.extent_x_m * region.extent_z_m;
      row.coverage_fraction =
          bounds_area > 0.0
              ? row.footprint_m2 / bounds_area
              : -1.0;
      row.cells_covered =
          row.footprint_m2 /
          (settings.cell_size * settings.cell_size);
      if (tile_world > 0.0) {
        const double lo_x = std::floor(
            (min_x + settings.bounds_width_m / 2.0) /
            tile_world);
        const double hi_x = std::floor(
            (max_x + settings.bounds_width_m / 2.0 - 1e-9) /
            tile_world);
        const double lo_z = std::floor(
            (min_z + settings.bounds_depth_m / 2.0) /
            tile_world);
        const double hi_z = std::floor(
            (max_z + settings.bounds_depth_m / 2.0 - 1e-9) /
            tile_world);
        row.tiles_touched =
            static_cast<long long>(hi_x - lo_x + 1.0) *
            static_cast<long long>(hi_z - lo_z + 1.0);
      }
    }
    const bool withheld = row.no_geometry || row.degenerate ||
                          row.slope_unknown ||
                          row.agent_missing;
    if (!withheld) {
      const bool blocked = row.not_walkable || row.too_steep ||
                           row.step_too_high ||
                           row.low_clearance ||
                           row.disconnected ||
                           row.out_of_bounds;
      row.reachable = !blocked;
      row.reachable_cells =
          row.reachable ? row.cells_covered : 0.0;
      row.cost_weighted_cells =
          row.reachable_cells * row.area_cost;
    }
    if (row.no_geometry)
      row.status = detail::err146("NoGeometry",
                                  "region=" + region.id);
    else if (row.degenerate)
      row.status = detail::err146(
          "DegenerateFootprint", "region=" + region.id);
    else if (row.slope_unknown)
      row.status = detail::err146("SlopeUnknown",
                                  "region=" + region.id);
    else if (row.agent_missing)
      row.status = detail::err146("AgentMissing",
                                  "region=" + region.id);
    else if (row.not_walkable)
      row.status = detail::err146("NotWalkable",
                                  "region=" + region.id);
    else if (row.too_steep)
      row.status = detail::err146("TooSteep",
                                  "region=" + region.id);
    else if (row.step_too_high)
      row.status = detail::err146("StepTooHigh",
                                  "region=" + region.id);
    else if (row.low_clearance)
      row.status = detail::err146("LowClearance",
                                  "region=" + region.id);
    else if (row.disconnected)
      row.status = detail::err146(
          "UnreachableDisconnected", "region=" + region.id);
    else if (row.out_of_bounds)
      row.status = detail::err146("OutOfBounds",
                                  "region=" + region.id);
    else if (row.high_cost)
      row.status = detail::err146("HighCost",
                                  "region=" + region.id);
    else
      row.status = "ok";
    rows.push_back(row);
  }
  return rows;
}

inline std::vector<AreaRow146> area_rows146(
    const State146& state) {
  const std::vector<RegionRow146> regions =
      region_rows146(state);
  std::vector<AreaRow146> rows;
  for (const AreaType146& area : state.areas) {
    AreaRow146 row;
    row.area_id = area.id;
    row.area_kind = area_kind_name146(area.kind);
    row.cost = area.cost;
    for (const RegionRow146& region : regions) {
      if (region.area_id != area.id) continue;
      ++row.region_count;
      if (region.footprint_m2 >= 0.0)
        row.footprint_known_m2 += region.footprint_m2;
      else
        row.incomplete = true;
      if (region.reachable && region.footprint_m2 >= 0.0)
        row.reachable_footprint_m2 += region.footprint_m2;
    }
    row.unused = row.region_count == 0;
    if (row.incomplete)
      row.status = detail::err146("AreaCoverageIncomplete",
                                  "area=" + area.id);
    else if (row.unused)
      row.status = detail::err146("AreaUnused",
                                  "area=" + area.id);
    else
      row.status = "ok";
    rows.push_back(row);
  }
  return rows;
}

// Regions that block queueing the preview job:
// missing authored data, named per region. Too
// steep / unreachable / not-walkable regions are
// legitimate preview outcomes and do not block.
inline std::vector<std::string> blocked_regions146(
    const State146& state) {
  std::vector<std::string> blocked;
  for (const RegionRow146& row : region_rows146(state))
    if (row.no_geometry || row.degenerate ||
        row.slope_unknown)
      blocked.push_back(row.region_id);
  return blocked;
}

inline Summary146 summary146(const State146& state) {
  Summary146 summary;
  const Settings146& settings = state.settings;
  summary.bounds_area_m2 =
      settings.bounds_width_m * settings.bounds_depth_m;
  summary.tile_world_m =
      static_cast<double>(settings.tile_size_cells) *
      settings.cell_size;
  const auto cells = [](double extent, double cell) {
    return static_cast<std::uint64_t>(
        std::ceil(extent / cell));
  };
  summary.cells_x =
      cells(settings.bounds_width_m, settings.cell_size);
  summary.cells_y =
      cells(settings.bounds_height_m, settings.cell_height);
  summary.cells_z =
      cells(settings.bounds_depth_m, settings.cell_size);
  summary.tiles_x =
      cells(settings.bounds_width_m, summary.tile_world_m);
  summary.tiles_z =
      cells(settings.bounds_depth_m, summary.tile_world_m);
  summary.tiles_total = summary.tiles_x * summary.tiles_z;
  summary.estimated_voxels =
      summary.cells_x * summary.cells_y * summary.cells_z;
  std::string first_blocked;
  for (const RegionRow146& row : region_rows146(state)) {
    if (row.footprint_m2 >= 0.0) {
      summary.footprint_known_m2 += row.footprint_m2;
      summary.covered_cells_known += row.cells_covered;
    }
    if (row.reachable) {
      ++summary.reachable_count;
      summary.reachable_footprint_m2 += row.footprint_m2;
      summary.reachable_cells += row.reachable_cells;
      summary.cost_weighted_cells +=
          row.cost_weighted_cells;
    }
    if (row.too_steep) ++summary.too_steep_count;
    if (row.disconnected || row.not_walkable)
      ++summary.unreachable_count;
    if (row.no_geometry || row.degenerate ||
        row.slope_unknown) {
      ++summary.withheld_count;
      if (first_blocked.empty())
        first_blocked = row.region_id;
    }
    if (row.high_cost) ++summary.high_cost_count;
    if (row.out_of_bounds) ++summary.out_of_bounds_count;
  }
  if (summary.bounds_area_m2 > 0.0) {
    summary.coverage_known_fraction =
        summary.footprint_known_m2 / summary.bounds_area_m2;
    summary.reachable_coverage_fraction =
        summary.reachable_footprint_m2 /
        summary.bounds_area_m2;
  }
  summary.incomplete = summary.withheld_count > 0;
  summary.over_coverage =
      summary.coverage_known_fraction > 1.0 + 1e-9;
  if (summary.over_coverage)
    summary.status = detail::err146(
        "OverCoverage",
        "coverage_known=" +
            detail::num146(summary.coverage_known_fraction));
  else if (summary.incomplete)
    summary.status = detail::err146(
        "CoverageIncomplete", "region=" + first_blocked);
  else
    summary.status = "ok";
  return summary;
}

// ---- Bake job preview row --------------------------
struct JobRow146 {
  std::string status;
  int progress_permille = 0;
  double percent = 0.0;
  // ETA estimate in simulated seconds; -1 withheld
  // (idle / failed / cancelled, or baking with no
  // simulated progress yet). Done reports 0.
  double eta_s = -1.0;
  double rate_permille_per_s = -1.0;
  int remaining_permille = 1000;
  int attempt = 0;
  bool simulated_preview_only = true;
  std::vector<std::string> blocked_region_ids;
  std::string status_line;
};

inline JobRow146 job_row146(const State146& state) {
  JobRow146 row;
  const Job146& job = state.job;
  row.status = job_status_name146(job.status);
  row.progress_permille = job.progress_permille;
  row.percent =
      static_cast<double>(job.progress_permille) / 10.0;
  row.remaining_permille = 1000 - job.progress_permille;
  row.attempt = job.attempt;
  row.simulated_preview_only = job.simulated_preview_only;
  row.blocked_region_ids = blocked_regions146(state);
  if (job.status == JobStatus146::Done) {
    row.eta_s = 0.0;
  } else if (job.status == JobStatus146::Queued) {
    row.eta_s = state.settings.estimated_total_s;
  } else if ((job.status == JobStatus146::Baking ||
              job.status == JobStatus146::Paused) &&
             job.progress_permille > 0 &&
             job.elapsed_preview_s > 0.0) {
    row.eta_s = job.elapsed_preview_s *
                static_cast<double>(row.remaining_permille) /
                static_cast<double>(job.progress_permille);
    row.rate_permille_per_s =
        static_cast<double>(job.progress_permille) /
        job.elapsed_preview_s;
  }
  char buffer[256];
  std::snprintf(
      buffer, sizeof(buffer),
      "navmesh bake preview %s %.1f%% attempt=%d "
      "simulated_preview_only=true real_bake=NOT_DONE",
      row.status.c_str(), row.percent, row.attempt);
  row.status_line = buffer;
  if (job.status == JobStatus146::Failed)
    row.status_line += " failure=" + job.failure_reason;
  return row;
}

// ---- Serialization ---------------------------------
// Canonical strict text form (settings, area
// types, agents, regions, preview job, fixed
// field order, %.17g doubles). Identity form for
// byte-identical refusal checks and strict
// round-trip; not a saved format wired to files
// (persistence NOT_DONE). UI status excluded.
inline std::string serialize146(const State146& state) {
  const Settings146& settings = state.settings;
  std::string out = "weftforge-navbake146 1\n";
  out += "settings cell_size=" +
         detail::num146(settings.cell_size);
  out += " cell_height=" +
         detail::num146(settings.cell_height);
  out += " tile_size_cells=" +
         std::to_string(settings.tile_size_cells);
  out += " bounds_width=" +
         detail::num146(settings.bounds_width_m);
  out += " bounds_depth=" +
         detail::num146(settings.bounds_depth_m);
  out += " bounds_height=" +
         detail::num146(settings.bounds_height_m);
  out += " estimated_total_s=" +
         detail::num146(settings.estimated_total_s);
  out += " cost_threshold=" +
         detail::num146(settings.cost_threshold);
  out += " active_agent=";
  out += state.active_agent_id.empty()
             ? "none"
             : state.active_agent_id;
  out += "\n";
  out += "areas count=" +
         std::to_string(state.areas.size()) + "\n";
  for (const AreaType146& area : state.areas) {
    out += "area id=" + area.id;
    out += " kind=";
    out += area_kind_name146(area.kind);
    out += " cost=" + detail::num146(area.cost);
    out += "\n";
  }
  out += "agents count=" +
         std::to_string(state.agents.size()) + "\n";
  for (const Agent146& agent : state.agents) {
    out += "agent id=" + agent.id;
    out += " radius=" + detail::num146(agent.radius_m);
    out += " height=" + detail::num146(agent.height_m);
    out += " max_slope=" +
           detail::num146(agent.max_slope_deg);
    out += " max_step=" +
           detail::num146(agent.max_step_height_m);
    out += "\n";
  }
  out += "regions count=" +
         std::to_string(state.regions.size()) + "\n";
  for (const Region146& region : state.regions) {
    out += "region id=" + region.id;
    out += " area=" + region.area_id;
    out += region.has_geometry ? " has_geometry=1"
                               : " has_geometry=0";
    out += " center_x=" +
           detail::num146(region.center_x_m);
    out += " center_z=" +
           detail::num146(region.center_z_m);
    out += " extent_x=" +
           detail::num146(region.extent_x_m);
    out += " extent_z=" +
           detail::num146(region.extent_z_m);
    out += region.has_slope ? " has_slope=1"
                            : " has_slope=0";
    out += " slope=" + detail::num146(region.slope_deg);
    out += " step=" +
           detail::num146(region.step_height_m);
    out += " clearance=" +
           detail::num146(region.clearance_m);
    out += region.connected ? " connected=1\n"
                            : " connected=0\n";
  }
  out += "job status=";
  out += job_status_name146(state.job.status);
  out += " progress_permille=" +
         std::to_string(state.job.progress_permille);
  out += " elapsed_s=" +
         detail::num146(state.job.elapsed_preview_s);
  out += " attempt=" + std::to_string(state.job.attempt);
  out += " failure=";
  out += state.job.failure_reason.empty()
             ? "none"
             : state.job.failure_reason;
  out += state.job.simulated_preview_only
             ? " simulated_preview_only=1\n"
             : " simulated_preview_only=0\n";
  out += "end\n";
  return out;
}

namespace detail {
inline std::vector<std::string> split_lines146(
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
inline std::vector<std::string> split_fields146(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin < line.size()) {
    const std::size_t sp = line.find(' ', begin);
    if (sp == std::string::npos) {
      fields.push_back(line.substr(begin));
      break;
    }
    fields.push_back(line.substr(begin, sp - begin));
    begin = sp + 1;
  }
  return fields;
}
inline bool field146(const std::vector<std::string>& fields,
                     std::size_t at, const char* key,
                     std::string* value) {
  if (at >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[at].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[at].substr(prefix.size());
  return !value->empty();
}
inline bool parse_double146(const std::string& text,
                            double* value) {
  if (text.empty()) return false;
  char* end = nullptr;
  const double parsed = std::strtod(text.c_str(), &end);
  if (end == text.c_str() || *end != '\0' ||
      !std::isfinite(parsed))
    return false;
  *value = parsed;
  return true;
}
inline bool parse_count146(const std::string& text,
                           std::size_t* value) {
  if (text.empty() || text.size() > 10) return false;
  std::size_t parsed = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    parsed = parsed * 10 + static_cast<std::size_t>(c - '0');
  }
  *value = parsed;
  return true;
}
inline bool parse_bool146(const std::string& text,
                          bool* value) {
  if (text == "0") {
    *value = false;
    return true;
  }
  if (text == "1") {
    *value = true;
    return true;
  }
  return false;
}
inline std::string malformed146(const std::string& where) {
  return err146("MalformedText", where);
}
}  // namespace detail

// Strict parser: exact header, exact field order,
// counts must match the lines that follow, numbers
// must parse whole and finite, no trailing lines,
// simulated_preview_only must be 1. Any
// malformation is refused by name and the target
// state is left byte-identical.
inline std::string deserialize146(const std::string& text,
                                  State146* state) {
  if (state == nullptr)
    return detail::err146("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines146(text);
  std::size_t at = 0;
  const auto next_fields = [&]() {
    std::vector<std::string> fields;
    if (at < lines.size())
      fields = detail::split_fields146(lines[at]);
    ++at;
    return fields;
  };
  if (lines.empty() || lines[0] != "weftforge-navbake146 1")
    return detail::malformed146("header");
  at = 1;
  State146 candidate;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  {
    const std::vector<std::string> fields = next_fields();
    std::string cell_size;
    std::string cell_height;
    std::string tile;
    std::string width;
    std::string depth;
    std::string height;
    std::string estimated;
    std::string threshold;
    std::string active;
    std::size_t tile_value = 0;
    Settings146& settings = candidate.settings;
    if (fields.size() != 10 || fields[0] != "settings" ||
        !detail::field146(fields, 1, "cell_size",
                          &cell_size) ||
        !detail::field146(fields, 2, "cell_height",
                          &cell_height) ||
        !detail::field146(fields, 3, "tile_size_cells",
                          &tile) ||
        !detail::field146(fields, 4, "bounds_width",
                          &width) ||
        !detail::field146(fields, 5, "bounds_depth",
                          &depth) ||
        !detail::field146(fields, 6, "bounds_height",
                          &height) ||
        !detail::field146(fields, 7, "estimated_total_s",
                          &estimated) ||
        !detail::field146(fields, 8, "cost_threshold",
                          &threshold) ||
        !detail::field146(fields, 9, "active_agent",
                          &active) ||
        !detail::parse_double146(cell_size,
                                 &settings.cell_size) ||
        !detail::parse_double146(cell_height,
                                 &settings.cell_height) ||
        !detail::parse_count146(tile, &tile_value) ||
        tile_value > 1000000 ||
        !detail::parse_double146(width,
                                 &settings.bounds_width_m) ||
        !detail::parse_double146(depth,
                                 &settings.bounds_depth_m) ||
        !detail::parse_double146(
            height, &settings.bounds_height_m) ||
        !detail::parse_double146(
            estimated, &settings.estimated_total_s) ||
        !detail::parse_double146(threshold,
                                 &settings.cost_threshold))
      return detail::malformed146("settings_line");
    settings.tile_size_cells =
        static_cast<int>(tile_value);
    candidate.active_agent_id =
        active == "none" ? "" : active;
  }
  std::size_t area_count = 0;
  {
    const std::vector<std::string> fields = next_fields();
    std::string count;
    if (fields.size() != 2 || fields[0] != "areas" ||
        !detail::field146(fields, 1, "count", &count) ||
        !detail::parse_count146(count, &area_count))
      return detail::malformed146("areas_line");
  }
  if (area_count > kMaxAreaTypes146)
    return detail::err146(
        "TooManyAreaTypes",
        "areas=" + std::to_string(area_count));
  for (std::size_t i = 0; i < area_count; ++i) {
    const std::vector<std::string> fields = next_fields();
    std::string id;
    std::string kind;
    std::string cost;
    AreaType146 area;
    if (fields.size() != 4 || fields[0] != "area" ||
        !detail::field146(fields, 1, "id", &id) ||
        !detail::field146(fields, 2, "kind", &kind) ||
        !detail::field146(fields, 3, "cost", &cost) ||
        !detail::parse_double146(cost, &area.cost))
      return detail::malformed146(
          "area_line=" + std::to_string(i));
    if (!area_kind_from_name146(kind, &area.kind))
      return detail::err146("AreaKindUnknown",
                            "kind=" + kind);
    area.id = id;
    candidate.areas.push_back(area);
  }
  std::size_t agent_count = 0;
  {
    const std::vector<std::string> fields = next_fields();
    std::string count;
    if (fields.size() != 2 || fields[0] != "agents" ||
        !detail::field146(fields, 1, "count", &count) ||
        !detail::parse_count146(count, &agent_count))
      return detail::malformed146("agents_line");
  }
  if (agent_count > kMaxAgents146)
    return detail::err146(
        "TooManyAgents",
        "agents=" + std::to_string(agent_count));
  for (std::size_t i = 0; i < agent_count; ++i) {
    const std::vector<std::string> fields = next_fields();
    std::string id;
    std::string radius;
    std::string height;
    std::string slope;
    std::string step;
    Agent146 agent;
    if (fields.size() != 6 || fields[0] != "agent" ||
        !detail::field146(fields, 1, "id", &id) ||
        !detail::field146(fields, 2, "radius", &radius) ||
        !detail::field146(fields, 3, "height", &height) ||
        !detail::field146(fields, 4, "max_slope", &slope) ||
        !detail::field146(fields, 5, "max_step", &step) ||
        !detail::parse_double146(radius, &agent.radius_m) ||
        !detail::parse_double146(height, &agent.height_m) ||
        !detail::parse_double146(slope,
                                 &agent.max_slope_deg) ||
        !detail::parse_double146(
            step, &agent.max_step_height_m))
      return detail::malformed146(
          "agent_line=" + std::to_string(i));
    agent.id = id;
    candidate.agents.push_back(agent);
  }
  std::size_t region_count = 0;
  {
    const std::vector<std::string> fields = next_fields();
    std::string count;
    if (fields.size() != 2 || fields[0] != "regions" ||
        !detail::field146(fields, 1, "count", &count) ||
        !detail::parse_count146(count, &region_count))
      return detail::malformed146("regions_line");
  }
  if (region_count > kMaxRegions146)
    return detail::err146(
        "TooManyRegions",
        "regions=" + std::to_string(region_count));
  for (std::size_t i = 0; i < region_count; ++i) {
    const std::vector<std::string> fields = next_fields();
    std::string id;
    std::string area_id;
    std::string has_geometry;
    std::string center_x;
    std::string center_z;
    std::string extent_x;
    std::string extent_z;
    std::string has_slope;
    std::string slope;
    std::string step;
    std::string clearance;
    std::string connected;
    Region146 region;
    if (fields.size() != 13 || fields[0] != "region" ||
        !detail::field146(fields, 1, "id", &id) ||
        !detail::field146(fields, 2, "area", &area_id) ||
        !detail::field146(fields, 3, "has_geometry",
                          &has_geometry) ||
        !detail::field146(fields, 4, "center_x",
                          &center_x) ||
        !detail::field146(fields, 5, "center_z",
                          &center_z) ||
        !detail::field146(fields, 6, "extent_x",
                          &extent_x) ||
        !detail::field146(fields, 7, "extent_z",
                          &extent_z) ||
        !detail::field146(fields, 8, "has_slope",
                          &has_slope) ||
        !detail::field146(fields, 9, "slope", &slope) ||
        !detail::field146(fields, 10, "step", &step) ||
        !detail::field146(fields, 11, "clearance",
                          &clearance) ||
        !detail::field146(fields, 12, "connected",
                          &connected) ||
        !detail::parse_bool146(has_geometry,
                               &region.has_geometry) ||
        !detail::parse_double146(center_x,
                                 &region.center_x_m) ||
        !detail::parse_double146(center_z,
                                 &region.center_z_m) ||
        !detail::parse_double146(extent_x,
                                 &region.extent_x_m) ||
        !detail::parse_double146(extent_z,
                                 &region.extent_z_m) ||
        !detail::parse_bool146(has_slope,
                               &region.has_slope) ||
        !detail::parse_double146(slope, &region.slope_deg) ||
        !detail::parse_double146(step,
                                 &region.step_height_m) ||
        !detail::parse_double146(clearance,
                                 &region.clearance_m) ||
        !detail::parse_bool146(connected,
                               &region.connected))
      return detail::malformed146(
          "region_line=" + std::to_string(i));
    region.id = id;
    region.area_id = area_id;
    candidate.regions.push_back(region);
  }
  {
    const std::vector<std::string> fields = next_fields();
    std::string status;
    std::string progress;
    std::string elapsed;
    std::string attempt;
    std::string failure;
    std::string simulated;
    std::size_t progress_value = 0;
    std::size_t attempt_value = 0;
    if (fields.size() != 7 || fields[0] != "job" ||
        !detail::field146(fields, 1, "status", &status) ||
        !detail::field146(fields, 2, "progress_permille",
                          &progress) ||
        !detail::field146(fields, 3, "elapsed_s", &elapsed) ||
        !detail::field146(fields, 4, "attempt", &attempt) ||
        !detail::field146(fields, 5, "failure", &failure) ||
        !detail::field146(fields, 6,
                          "simulated_preview_only",
                          &simulated) ||
        !detail::parse_count146(progress, &progress_value) ||
        progress_value > 1000000 ||
        !detail::parse_double146(
            elapsed, &candidate.job.elapsed_preview_s) ||
        !detail::parse_count146(attempt, &attempt_value) ||
        attempt_value > 1000000)
      return detail::malformed146("job_line");
    if (simulated != "1")
      return detail::err146("SimulatedPreviewOnlyRequired",
                            "job");
    candidate.job.simulated_preview_only = true;
    candidate.job.progress_permille =
        static_cast<int>(progress_value);
    candidate.job.attempt = static_cast<int>(attempt_value);
    candidate.job.failure_reason =
        failure == "none" ? "" : failure;
    if (status == "idle")
      candidate.job.status = JobStatus146::Idle;
    else if (status == "queued")
      candidate.job.status = JobStatus146::Queued;
    else if (status == "baking")
      candidate.job.status = JobStatus146::Baking;
    else if (status == "paused")
      candidate.job.status = JobStatus146::Paused;
    else if (status == "done")
      candidate.job.status = JobStatus146::Done;
    else if (status == "failed")
      candidate.job.status = JobStatus146::Failed;
    else if (status == "cancelled")
      candidate.job.status = JobStatus146::Cancelled;
    else
      return detail::err146("BakeStatusUnknown",
                            "status=" + status);
  }
  if (at >= lines.size() || lines[at] != "end")
    return detail::malformed146("end_line");
  ++at;
  if (at != lines.size())
    return detail::malformed146(
        "trailing_lines=" +
        std::to_string(lines.size() - at));
  const std::string valid = validate_state146(candidate);
  if (!valid.empty()) return valid;
  *state = std::move(candidate);
  return "";
}

namespace detail {
// Commit a candidate only when it validates whole;
// on refusal the state is untouched. UI status
// carries over.
inline std::string commit146(State146* state,
                             State146 candidate) {
  const std::string valid = validate_state146(candidate);
  if (!valid.empty()) return valid;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
// Structural edits are refused while a preview job
// is active, so the preview denominator never
// changes under a running preview.
inline std::string active_guard146(const State146& state,
                                   const char* edit) {
  if (!job_active146(state.job.status)) return "";
  return err146("BakePreviewActive",
                std::string("edit=") + edit + " status=" +
                    job_status_name146(state.job.status));
}
inline Region146 demo_region146(const char* id,
                                const char* area_id,
                                bool has_geometry,
                                double center_x_m,
                                double center_z_m,
                                double extent_x_m,
                                double extent_z_m,
                                double slope_deg,
                                double step_height_m,
                                double clearance_m,
                                bool connected) {
  Region146 region;
  region.id = id;
  region.area_id = area_id;
  region.has_geometry = has_geometry;
  region.center_x_m = center_x_m;
  region.center_z_m = center_z_m;
  region.extent_x_m = extent_x_m;
  region.extent_z_m = extent_z_m;
  region.has_slope = true;
  region.slope_deg = slope_deg;
  region.step_height_m = step_height_m;
  region.clearance_m = clearance_m;
  region.connected = connected;
  return region;
}
}  // namespace detail

// ---- Transactional edits ---------------------------
inline std::string add_area146(State146* state,
                               const AreaType146& area) {
  if (state == nullptr)
    return detail::err146("NullTarget", "add_area");
  const std::string guard =
      detail::active_guard146(*state, "add_area");
  if (!guard.empty()) return guard;
  if (find_area146(*state, area.id) != nullptr)
    return detail::err146("DuplicateArea",
                          "area=" + area.id);
  if (state->areas.size() >= kMaxAreaTypes146)
    return detail::err146(
        "TooManyAreaTypes",
        "areas=" + std::to_string(state->areas.size()));
  State146 candidate = *state;
  candidate.areas.push_back(area);
  return detail::commit146(state, std::move(candidate));
}

// Removing an area type a region still uses is
// refused by name; regions are never silently
// dropped or retargeted.
inline std::string remove_area146(State146* state,
                                  const std::string& id) {
  if (state == nullptr)
    return detail::err146("NullTarget", "remove_area");
  const std::string guard =
      detail::active_guard146(*state, "remove_area");
  if (!guard.empty()) return guard;
  if (find_area146(*state, id) == nullptr)
    return detail::err146("AreaMissing", "area=" + id);
  for (const Region146& region : state->regions)
    if (region.area_id == id)
      return detail::err146(
          "AreaInUse",
          "area=" + id + " region=" + region.id);
  State146 candidate = *state;
  candidate.areas.erase(
      std::remove_if(candidate.areas.begin(),
                     candidate.areas.end(),
                     [&id](const AreaType146& area) {
                       return area.id == id;
                     }),
      candidate.areas.end());
  return detail::commit146(state, std::move(candidate));
}

namespace detail {
template <typename Mutate>
inline std::string edit_area146(State146* state,
                                const std::string& id,
                                const char* edit,
                                Mutate mutate) {
  if (state == nullptr) return err146("NullTarget", edit);
  const std::string guard = active_guard146(*state, edit);
  if (!guard.empty()) return guard;
  if (find_area146(*state, id) == nullptr)
    return err146("AreaMissing", "area=" + id);
  State146 candidate = *state;
  for (AreaType146& area : candidate.areas)
    if (area.id == id) mutate(&area);
  return commit146(state, std::move(candidate));
}
template <typename Mutate>
inline std::string edit_agent146(State146* state,
                                 const std::string& id,
                                 const char* edit,
                                 Mutate mutate) {
  if (state == nullptr) return err146("NullTarget", edit);
  const std::string guard = active_guard146(*state, edit);
  if (!guard.empty()) return guard;
  if (find_agent146(*state, id) == nullptr)
    return err146("AgentMissing", "agent=" + id);
  State146 candidate = *state;
  for (Agent146& agent : candidate.agents)
    if (agent.id == id) mutate(&agent);
  return commit146(state, std::move(candidate));
}
template <typename Mutate>
inline std::string edit_region146(State146* state,
                                  const std::string& id,
                                  const char* edit,
                                  Mutate mutate) {
  if (state == nullptr) return err146("NullTarget", edit);
  const std::string guard = active_guard146(*state, edit);
  if (!guard.empty()) return guard;
  if (find_region146(*state, id) == nullptr)
    return err146("RegionMissing", "region=" + id);
  State146 candidate = *state;
  for (Region146& region : candidate.regions)
    if (region.id == id) mutate(&region);
  return commit146(state, std::move(candidate));
}
template <typename Mutate>
inline std::string edit_settings146(State146* state,
                                    const char* edit,
                                    Mutate mutate) {
  if (state == nullptr) return err146("NullTarget", edit);
  const std::string guard = active_guard146(*state, edit);
  if (!guard.empty()) return guard;
  State146 candidate = *state;
  mutate(&candidate.settings);
  return commit146(state, std::move(candidate));
}
}  // namespace detail

inline std::string set_area_kind146(State146* state,
                                    const std::string& id,
                                    AreaKind146 kind) {
  return detail::edit_area146(
      state, id, "set_area_kind",
      [kind](AreaType146* area) { area->kind = kind; });
}

inline std::string set_area_cost146(State146* state,
                                    const std::string& id,
                                    double cost) {
  return detail::edit_area146(
      state, id, "set_area_cost",
      [cost](AreaType146* area) { area->cost = cost; });
}

// The first agent added becomes the active agent
// (disclosed in the section status); later agents
// leave the active agent untouched.
inline std::string add_agent146(State146* state,
                                const Agent146& agent) {
  if (state == nullptr)
    return detail::err146("NullTarget", "add_agent");
  const std::string guard =
      detail::active_guard146(*state, "add_agent");
  if (!guard.empty()) return guard;
  if (find_agent146(*state, agent.id) != nullptr)
    return detail::err146("DuplicateAgent",
                          "agent=" + agent.id);
  if (state->agents.size() >= kMaxAgents146)
    return detail::err146(
        "TooManyAgents",
        "agents=" + std::to_string(state->agents.size()));
  State146 candidate = *state;
  candidate.agents.push_back(agent);
  if (candidate.active_agent_id.empty())
    candidate.active_agent_id = agent.id;
  return detail::commit146(state, std::move(candidate));
}

// Removing the active agent is refused by name;
// activate another agent first. There is no
// silent fallback agent.
inline std::string remove_agent146(State146* state,
                                   const std::string& id) {
  if (state == nullptr)
    return detail::err146("NullTarget", "remove_agent");
  const std::string guard =
      detail::active_guard146(*state, "remove_agent");
  if (!guard.empty()) return guard;
  if (find_agent146(*state, id) == nullptr)
    return detail::err146("AgentMissing", "agent=" + id);
  if (state->active_agent_id == id)
    return detail::err146("ActiveAgentInUse",
                          "agent=" + id);
  State146 candidate = *state;
  candidate.agents.erase(
      std::remove_if(candidate.agents.begin(),
                     candidate.agents.end(),
                     [&id](const Agent146& agent) {
                       return agent.id == id;
                     }),
      candidate.agents.end());
  return detail::commit146(state, std::move(candidate));
}

inline std::string set_active_agent146(
    State146* state, const std::string& id) {
  if (state == nullptr)
    return detail::err146("NullTarget", "set_active_agent");
  const std::string guard =
      detail::active_guard146(*state, "set_active_agent");
  if (!guard.empty()) return guard;
  if (find_agent146(*state, id) == nullptr)
    return detail::err146("AgentMissing", "agent=" + id);
  State146 candidate = *state;
  candidate.active_agent_id = id;
  return detail::commit146(state, std::move(candidate));
}

inline std::string set_agent_radius146(
    State146* state, const std::string& id, double radius_m) {
  return detail::edit_agent146(
      state, id, "set_agent_radius",
      [radius_m](Agent146* agent) {
        agent->radius_m = radius_m;
      });
}

inline std::string set_agent_height146(
    State146* state, const std::string& id, double height_m) {
  return detail::edit_agent146(
      state, id, "set_agent_height",
      [height_m](Agent146* agent) {
        agent->height_m = height_m;
      });
}

inline std::string set_agent_max_slope146(
    State146* state, const std::string& id,
    double max_slope_deg) {
  return detail::edit_agent146(
      state, id, "set_agent_max_slope",
      [max_slope_deg](Agent146* agent) {
        agent->max_slope_deg = max_slope_deg;
      });
}

inline std::string set_agent_max_step146(
    State146* state, const std::string& id,
    double max_step_height_m) {
  return detail::edit_agent146(
      state, id, "set_agent_max_step",
      [max_step_height_m](Agent146* agent) {
        agent->max_step_height_m = max_step_height_m;
      });
}

inline std::string set_cell_size146(State146* state,
                                    double cell_size) {
  return detail::edit_settings146(
      state, "set_cell_size",
      [cell_size](Settings146* settings) {
        settings->cell_size = cell_size;
      });
}

inline std::string set_cell_height146(State146* state,
                                      double cell_height) {
  return detail::edit_settings146(
      state, "set_cell_height",
      [cell_height](Settings146* settings) {
        settings->cell_height = cell_height;
      });
}

inline std::string set_tile_size146(State146* state,
                                    int tile_size_cells) {
  return detail::edit_settings146(
      state, "set_tile_size",
      [tile_size_cells](Settings146* settings) {
        settings->tile_size_cells = tile_size_cells;
      });
}

inline std::string set_bounds146(State146* state,
                                 double bounds_width_m,
                                 double bounds_depth_m,
                                 double bounds_height_m) {
  return detail::edit_settings146(
      state, "set_bounds",
      [bounds_width_m, bounds_depth_m,
       bounds_height_m](Settings146* settings) {
        settings->bounds_width_m = bounds_width_m;
        settings->bounds_depth_m = bounds_depth_m;
        settings->bounds_height_m = bounds_height_m;
      });
}

inline std::string set_estimated_total146(
    State146* state, double estimated_total_s) {
  return detail::edit_settings146(
      state, "set_estimated_total",
      [estimated_total_s](Settings146* settings) {
        settings->estimated_total_s = estimated_total_s;
      });
}

inline std::string set_cost_threshold146(
    State146* state, double cost_threshold) {
  return detail::edit_settings146(
      state, "set_cost_threshold",
      [cost_threshold](Settings146* settings) {
        settings->cost_threshold = cost_threshold;
      });
}

inline std::string add_region146(State146* state,
                                 const Region146& region) {
  if (state == nullptr)
    return detail::err146("NullTarget", "add_region");
  const std::string guard =
      detail::active_guard146(*state, "add_region");
  if (!guard.empty()) return guard;
  if (find_region146(*state, region.id) != nullptr)
    return detail::err146("DuplicateRegion",
                          "region=" + region.id);
  if (state->regions.size() >= kMaxRegions146)
    return detail::err146(
        "TooManyRegions",
        "regions=" + std::to_string(state->regions.size()));
  State146 candidate = *state;
  candidate.regions.push_back(region);
  return detail::commit146(state, std::move(candidate));
}

inline std::string remove_region146(State146* state,
                                    const std::string& id) {
  if (state == nullptr)
    return detail::err146("NullTarget", "remove_region");
  const std::string guard =
      detail::active_guard146(*state, "remove_region");
  if (!guard.empty()) return guard;
  if (find_region146(*state, id) == nullptr)
    return detail::err146("RegionMissing", "region=" + id);
  State146 candidate = *state;
  candidate.regions.erase(
      std::remove_if(candidate.regions.begin(),
                     candidate.regions.end(),
                     [&id](const Region146& region) {
                       return region.id == id;
                     }),
      candidate.regions.end());
  return detail::commit146(state, std::move(candidate));
}

inline std::string set_region_area146(
    State146* state, const std::string& id,
    const std::string& area_id) {
  return detail::edit_region146(
      state, id, "set_region_area",
      [&area_id](Region146* region) {
        region->area_id = area_id;
      });
}

inline std::string set_region_geometry146(
    State146* state, const std::string& id,
    bool has_geometry, double center_x_m, double center_z_m,
    double extent_x_m, double extent_z_m) {
  return detail::edit_region146(
      state, id, "set_region_geometry",
      [has_geometry, center_x_m, center_z_m, extent_x_m,
       extent_z_m](Region146* region) {
        region->has_geometry = has_geometry;
        region->center_x_m = center_x_m;
        region->center_z_m = center_z_m;
        region->extent_x_m = extent_x_m;
        region->extent_z_m = extent_z_m;
      });
}

inline std::string set_region_slope146(
    State146* state, const std::string& id, bool has_slope,
    double slope_deg) {
  return detail::edit_region146(
      state, id, "set_region_slope",
      [has_slope, slope_deg](Region146* region) {
        region->has_slope = has_slope;
        region->slope_deg = slope_deg;
      });
}

inline std::string set_region_step146(
    State146* state, const std::string& id,
    double step_height_m) {
  return detail::edit_region146(
      state, id, "set_region_step",
      [step_height_m](Region146* region) {
        region->step_height_m = step_height_m;
      });
}

inline std::string set_region_clearance146(
    State146* state, const std::string& id,
    double clearance_m) {
  return detail::edit_region146(
      state, id, "set_region_clearance",
      [clearance_m](Region146* region) {
        region->clearance_m = clearance_m;
      });
}

inline std::string set_region_connected146(
    State146* state, const std::string& id, bool connected) {
  return detail::edit_region146(
      state, id, "set_region_connected",
      [connected](Region146* region) {
        region->connected = connected;
      });
}

inline std::string clear146(State146* state) {
  if (state == nullptr)
    return detail::err146("NullTarget", "clear");
  const std::string guard =
      detail::active_guard146(*state, "clear");
  if (!guard.empty()) return guard;
  State146 candidate = *state;
  candidate.areas.clear();
  candidate.agents.clear();
  candidate.active_agent_id.clear();
  candidate.regions.clear();
  candidate.job = Job146();
  return detail::commit146(state, std::move(candidate));
}

// Seed the disclosed authored example: three area
// types, two agents (humanoid active), six
// regions over 64x64 m bounds at cell 0.5 m /
// tile 32 cells (tile 16 m, 4x4 tiles). plaza is
// reachable, mud_field reachable at high cost,
// cliff_path too steep for the humanoid, island
// disconnected (unreachable), cave_mouth step too
// high with low clearance, and unsurveyed has no
// geometry so queueing the preview is blocked by
// name until its geometry is authored. Known
// coverage 3072/4096, reachable coverage
// 2048/4096. Nothing is imported, nothing baked.
inline std::string load_demo146(State146* state) {
  if (state == nullptr)
    return detail::err146("NullTarget", "load_demo");
  const std::string guard =
      detail::active_guard146(*state, "load_demo");
  if (!guard.empty()) return guard;
  State146 candidate = *state;
  candidate.settings = Settings146();
  candidate.areas.clear();
  candidate.agents.clear();
  candidate.regions.clear();
  candidate.job = Job146();
  AreaType146 ground;
  ground.id = "ground";
  ground.kind = AreaKind146::Walkable;
  ground.cost = 1.0;
  candidate.areas.push_back(ground);
  AreaType146 mud;
  mud.id = "mud";
  mud.kind = AreaKind146::Walkable;
  mud.cost = 3.0;
  candidate.areas.push_back(mud);
  AreaType146 water;
  water.id = "water";
  water.kind = AreaKind146::Swim;
  water.cost = 5.0;
  candidate.areas.push_back(water);
  Agent146 humanoid;
  humanoid.id = "humanoid";
  humanoid.radius_m = 0.6;
  humanoid.height_m = 1.8;
  humanoid.max_slope_deg = 45.0;
  humanoid.max_step_height_m = 0.4;
  candidate.agents.push_back(humanoid);
  Agent146 vehicle;
  vehicle.id = "vehicle";
  vehicle.radius_m = 1.2;
  vehicle.height_m = 2.5;
  vehicle.max_slope_deg = 30.0;
  vehicle.max_step_height_m = 0.2;
  candidate.agents.push_back(vehicle);
  candidate.active_agent_id = "humanoid";
  candidate.regions.push_back(detail::demo_region146(
      "plaza", "ground", true, -16.0, -16.0, 32.0, 32.0,
      5.0, 0.1, 10.0, true));
  candidate.regions.push_back(detail::demo_region146(
      "mud_field", "mud", true, 16.0, -16.0, 32.0, 32.0,
      10.0, 0.1, 10.0, true));
  candidate.regions.push_back(detail::demo_region146(
      "cliff_path", "ground", true, -16.0, 8.0, 32.0, 16.0,
      60.0, 0.1, 10.0, true));
  candidate.regions.push_back(detail::demo_region146(
      "island", "ground", true, 16.0, 8.0, 16.0, 16.0, 5.0,
      0.1, 10.0, false));
  candidate.regions.push_back(detail::demo_region146(
      "cave_mouth", "ground", true, 16.0, 24.0, 16.0, 16.0,
      5.0, 0.6, 1.5, true));
  candidate.regions.push_back(detail::demo_region146(
      "unsurveyed", "ground", false, -16.0, 24.0, 0.0, 0.0,
      5.0, 0.1, 10.0, true));
  return detail::commit146(state, std::move(candidate));
}

// ---- Bake preview transitions ----------------------
// Simulated preview only: these transitions move
// authored preview numbers, they never bake a
// navmesh and never solve a path (NOT_DONE).
namespace detail {
inline std::string transition_refused146(
    const State146& state, const char* to) {
  return err146("BakeTransitionRefused",
                std::string("from=") +
                    job_status_name146(state.job.status) +
                    " to=" + to);
}
inline std::string queue_gate146(const State146& state) {
  if (state.regions.empty())
    return err146("BakeQueueEmpty", "regions=0");
  if (active_agent146(state) == nullptr)
    return err146("BakeQueueNoAgent", "agent=none");
  const std::vector<std::string> blocked =
      blocked_regions146(state);
  if (!blocked.empty())
    return err146("BakeQueueBlocked",
                  "region=" + blocked.front());
  for (const RegionRow146& row : region_rows146(state))
    if (row.reachable) return "";
  return err146("BakeQueueNoReachableRegion",
                "regions=" +
                    std::to_string(state.regions.size()));
}
}  // namespace detail

inline std::string queue_bake_preview146(State146* state) {
  if (state == nullptr)
    return detail::err146("NullTarget", "queue_bake");
  if (state->job.status != JobStatus146::Idle)
    return detail::transition_refused146(*state, "queued");
  const std::string gate = detail::queue_gate146(*state);
  if (!gate.empty()) return gate;
  State146 candidate = *state;
  candidate.job.status = JobStatus146::Queued;
  candidate.job.progress_permille = 0;
  candidate.job.elapsed_preview_s = 0.0;
  candidate.job.attempt += 1;
  candidate.job.failure_reason.clear();
  return detail::commit146(state, std::move(candidate));
}

inline std::string start_bake_preview146(State146* state) {
  if (state == nullptr)
    return detail::err146("NullTarget", "start_bake");
  if (state->job.status != JobStatus146::Queued)
    return detail::transition_refused146(*state, "baking");
  State146 candidate = *state;
  candidate.job.status = JobStatus146::Baking;
  return detail::commit146(state, std::move(candidate));
}

inline std::string pause_bake_preview146(State146* state) {
  if (state == nullptr)
    return detail::err146("NullTarget", "pause_bake");
  if (state->job.status != JobStatus146::Baking)
    return detail::transition_refused146(*state, "paused");
  State146 candidate = *state;
  candidate.job.status = JobStatus146::Paused;
  return detail::commit146(state, std::move(candidate));
}

inline std::string resume_bake_preview146(State146* state) {
  if (state == nullptr)
    return detail::err146("NullTarget", "resume_bake");
  if (state->job.status != JobStatus146::Paused)
    return detail::transition_refused146(*state, "baking");
  State146 candidate = *state;
  candidate.job.status = JobStatus146::Baking;
  return detail::commit146(state, std::move(candidate));
}

inline std::string cancel_bake_preview146(State146* state) {
  if (state == nullptr)
    return detail::err146("NullTarget", "cancel_bake");
  if (!job_active146(state->job.status))
    return detail::transition_refused146(*state,
                                         "cancelled");
  State146 candidate = *state;
  candidate.job.status = JobStatus146::Cancelled;
  return detail::commit146(state, std::move(candidate));
}

// Retry from a terminal preview state (done /
// failed / cancelled) re-queues with progress and
// simulated elapsed reset and the attempt counted.
inline std::string retry_bake_preview146(State146* state) {
  if (state == nullptr)
    return detail::err146("NullTarget", "retry_bake");
  const JobStatus146 status = state->job.status;
  if (status != JobStatus146::Done &&
      status != JobStatus146::Failed &&
      status != JobStatus146::Cancelled)
    return detail::transition_refused146(*state, "queued");
  const std::string gate = detail::queue_gate146(*state);
  if (!gate.empty()) return gate;
  State146 candidate = *state;
  candidate.job.status = JobStatus146::Queued;
  candidate.job.progress_permille = 0;
  candidate.job.elapsed_preview_s = 0.0;
  candidate.job.attempt += 1;
  candidate.job.failure_reason.clear();
  return detail::commit146(state, std::move(candidate));
}

// Simulated failure for previewing the failed
// state; the reason is an authored token.
inline std::string fail_bake_preview146(
    State146* state, const std::string& reason) {
  if (state == nullptr)
    return detail::err146("NullTarget", "fail_bake");
  if (!job_active146(state->job.status))
    return detail::transition_refused146(*state, "failed");
  if (!detail::id_ok146(reason) || reason == "none")
    return detail::err146("FailureReasonInvalid",
                          "reason=" + reason);
  State146 candidate = *state;
  candidate.job.status = JobStatus146::Failed;
  candidate.job.failure_reason = reason;
  return detail::commit146(state, std::move(candidate));
}

// Advance the simulated preview by authored
// permille and simulated seconds. Reaching 1000
// permille lands in done. This moves preview
// numbers only; no cell is baked.
inline std::string advance_bake_preview146(
    State146* state, int delta_permille, double delta_s) {
  if (state == nullptr)
    return detail::err146("NullTarget", "advance_bake");
  if (state->job.status != JobStatus146::Baking)
    return detail::transition_refused146(*state, "advance");
  if (delta_permille < 1 || delta_permille > 1000 ||
      !detail::finite_in146(delta_s, 0.0,
                            kMaxEstimatedTotalS146))
    return detail::err146(
        "AdvanceOutOfRange",
        "delta_permille=" + std::to_string(delta_permille) +
            " delta_s=" + detail::num146(delta_s));
  State146 candidate = *state;
  candidate.job.progress_permille += delta_permille;
  candidate.job.elapsed_preview_s += delta_s;
  if (candidate.job.progress_permille >= 1000) {
    candidate.job.progress_permille = 1000;
    candidate.job.status = JobStatus146::Done;
  }
  return detail::commit146(state, std::move(candidate));
}

inline std::string claim_real_navmesh_bake146() {
  return detail::err146("RealNavmeshBakeNotDone",
                        "navbake146");
}
inline std::string claim_pathfinding146() {
  return detail::err146("PathfindingNotDone", "navbake146");
}
inline std::string claim_geometry_import146() {
  return detail::err146("GeometryImportNotDone",
                        "navbake146");
}
inline std::string claim_real_gpu146() {
  return detail::err146("RealGpuNotVerified", "navbake146");
}

inline std::string describe146(const State146& state) {
  const Summary146 summary = summary146(state);
  const JobRow146 job = job_row146(state);
  std::string out = "navbake146 areas=";
  out += std::to_string(state.areas.size());
  out += " agents=" + std::to_string(state.agents.size());
  out += " active_agent=";
  out += state.active_agent_id.empty()
             ? "none"
             : state.active_agent_id;
  out += " regions=" + std::to_string(state.regions.size());
  out += " reachable=" +
         std::to_string(summary.reachable_count);
  out += " too_steep=" +
         std::to_string(summary.too_steep_count);
  out += " unreachable=" +
         std::to_string(summary.unreachable_count);
  out += " withheld=" +
         std::to_string(summary.withheld_count);
  char coverage[128];
  std::snprintf(coverage, sizeof(coverage),
                " coverage_known=%.4g reachable_coverage=%.4g"
                " tiles=%llu",
                summary.coverage_known_fraction,
                summary.reachable_coverage_fraction,
                static_cast<unsigned long long>(
                    summary.tiles_total));
  out += coverage;
  out += " job=" + job.status;
  char progress[64];
  std::snprintf(progress, sizeof(progress),
                " progress=%.1f%%", job.percent);
  out += progress;
  out += " simulated_preview_only=true";
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " real_navmesh_bake=NOT_DONE";
  out += " pathfinding=NOT_DONE";
  out += " geometry_import=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
// English copy matching the Navmesh Bake panel;
// drawn inside draw_navmesh_bake below the bake
// plan. Controls edit through the transactional
// API above; the canvas draws the bake bounds
// top-down with the tile grid and authored region
// rectangles coloured by coverage status (preview
// drawing only, no navmesh is baked), and the
// tables draw area types, agents, per-region
// coverage rows with too-steep / unreachable /
// withheld regions named per row, and the
// simulated bake preview job with its progress
// bar.

struct Probe146 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t area_count = 0;
  std::size_t agent_count = 0;
  std::size_t region_count = 0;
  std::size_t reachable_count = 0;
  std::size_t too_steep_count = 0;
  std::size_t unreachable_count = 0;
  std::size_t withheld_count = 0;
  std::string active_agent_id;
  std::string job_status;
  int progress_permille = 0;
  double eta_s = -1.0;
  bool simulated_preview_only = true;
  Summary146 summary;
  std::vector<AreaRow146> area_rows;
  std::vector<RegionRow146> rows;
  JobRow146 job_row;
};

struct SectionResult146 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t area_rows_shown = 0;
  std::size_t agent_rows_shown = 0;
};

namespace detail {
inline void apply_edit146(State146* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline ImU32 status_colour146(const RegionRow146& row) {
  if (row.no_geometry || row.degenerate ||
      row.slope_unknown || row.agent_missing)
    return IM_COL32(220, 60, 200, 210);
  if (row.too_steep || row.not_walkable)
    return IM_COL32(225, 70, 60, 210);
  if (row.disconnected || row.out_of_bounds)
    return IM_COL32(235, 130, 60, 210);
  if (row.step_too_high || row.low_clearance)
    return IM_COL32(235, 190, 70, 210);
  if (row.high_cost) return IM_COL32(90, 140, 235, 210);
  return IM_COL32(90, 200, 110, 200);
}
inline void status_text146(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "ok");
  } else {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", status.c_str());
    ImGui::PopStyleColor();
  }
}
}  // namespace detail

inline SectionResult146 render_section146(
    State146* state, Probe146* probe = nullptr) {
  SectionResult146 result;
  Probe146 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe146();
  if (state == nullptr) {
    result.error = detail::err146("NullTarget",
                                  "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title =
      "Navmesh bake preview (simulated only)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Navmesh bake preview (simulated only)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Navmesh Bake; "
      "simulated_preview_only, real navmesh bake "
      "NOT_DONE, pathfinding NOT_DONE, real window "
      "NOT_VERIFIED)");

  // Authored demo / clear and the simulated job
  // transitions through the transactional API; a
  // refusal stands by name below.
  if (ImGui::SmallButton("Load Authored Demo"))
    detail::apply_edit146(
        state, load_demo146(state),
        "loaded authored demo (3 area types, 2 "
        "agents, 6 regions, nothing imported, "
        "nothing baked)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear"))
    detail::apply_edit146(state, clear146(state),
                          "cleared navbake preview");
  ImGui::SameLine();
  if (ImGui::SmallButton("Queue Bake Preview"))
    detail::apply_edit146(
        state, queue_bake_preview146(state),
        "bake preview queued (simulated only)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Start"))
    detail::apply_edit146(
        state, start_bake_preview146(state),
        "bake preview baking (simulated only)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Pause"))
    detail::apply_edit146(state,
                          pause_bake_preview146(state),
                          "bake preview paused");
  ImGui::SameLine();
  if (ImGui::SmallButton("Resume"))
    detail::apply_edit146(state,
                          resume_bake_preview146(state),
                          "bake preview resumed");
  ImGui::SameLine();
  if (ImGui::SmallButton("Advance +10%"))
    detail::apply_edit146(
        state,
        advance_bake_preview146(
            state, 100,
            state->settings.estimated_total_s / 10.0),
        "bake preview advanced (simulated numbers "
        "only)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Cancel"))
    detail::apply_edit146(state,
                          cancel_bake_preview146(state),
                          "bake preview cancelled");
  ImGui::SameLine();
  if (ImGui::SmallButton("Retry"))
    detail::apply_edit146(
        state, retry_bake_preview146(state),
        "bake preview re-queued (simulated only)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Simulate Failure"))
    detail::apply_edit146(
        state,
        fail_bake_preview146(state, "simulated_failure"),
        "bake preview failed (simulated)");

  // Bake settings sliders through the transactional
  // API; a refused value (cell past the active
  // agent radius, edit while baking) stands named.
  float cell_size =
      static_cast<float>(state->settings.cell_size);
  ImGui::SetNextItemWidth(110.0f);
  if (ImGui::SliderFloat("Cell size (m)", &cell_size, 0.05f,
                         2.0f, "%.3g"))
    detail::apply_edit146(
        state,
        set_cell_size146(state,
                         static_cast<double>(cell_size)),
        "cell size updated");
  ImGui::SameLine();
  float cell_height =
      static_cast<float>(state->settings.cell_height);
  ImGui::SetNextItemWidth(110.0f);
  if (ImGui::SliderFloat("Cell height (m)", &cell_height,
                         0.05f, 2.0f, "%.3g"))
    detail::apply_edit146(
        state,
        set_cell_height146(
            state, static_cast<double>(cell_height)),
        "cell height updated");
  ImGui::SameLine();
  int tile_size = state->settings.tile_size_cells;
  ImGui::SetNextItemWidth(110.0f);
  if (ImGui::SliderInt("Tile size (cells)", &tile_size, 8,
                       128))
    detail::apply_edit146(
        state, set_tile_size146(state, tile_size),
        "tile size updated");
  ImGui::SameLine();
  float threshold =
      static_cast<float>(state->settings.cost_threshold);
  ImGui::SetNextItemWidth(110.0f);
  if (ImGui::SliderFloat("Cost threshold", &threshold,
                         1.0f, 10.0f, "%.3g"))
    detail::apply_edit146(
        state,
        set_cost_threshold146(
            state, static_cast<double>(threshold)),
        "cost threshold updated");
  ImGui::SameLine();
  float estimated =
      static_cast<float>(state->settings.estimated_total_s);
  ImGui::SetNextItemWidth(110.0f);
  if (ImGui::SliderFloat("Est. total (sim s)",
                         &estimated, 10.0f, 3600.0f, "%.0f"))
    detail::apply_edit146(
        state,
        set_estimated_total146(
            state, static_cast<double>(estimated)),
        "estimated total updated (simulated)");
  ImGui::TextDisabled(
      "(%zu area types, %zu agents, active %s, %zu "
      "authored regions; coverage measured from "
      "authored rectangles, no geometry imported)",
      state->areas.size(), state->agents.size(),
      state->active_agent_id.empty()
          ? "none"
          : state->active_agent_id.c_str(),
      state->regions.size());

  const std::vector<RegionRow146> rows =
      region_rows146(*state);
  const std::vector<AreaRow146> area_rows =
      area_rows146(*state);
  const Summary146 summary = summary146(*state);
  const JobRow146 job = job_row146(*state);
  probe->rows = rows;
  probe->area_rows = area_rows;
  probe->summary = summary;
  probe->job_row = job;
  probe->area_count = state->areas.size();
  probe->agent_count = state->agents.size();
  probe->region_count = state->regions.size();
  probe->reachable_count = summary.reachable_count;
  probe->too_steep_count = summary.too_steep_count;
  probe->unreachable_count = summary.unreachable_count;
  probe->withheld_count = summary.withheld_count;
  probe->active_agent_id = state->active_agent_id;
  probe->job_status = job.status;
  probe->progress_permille = job.progress_permille;
  probe->eta_s = job.eta_s;
  probe->simulated_preview_only =
      job.simulated_preview_only;

  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "bounds %.4g x %.4g m, tile %.4g m, tiles "
      "%llu x %llu = %llu, cells %llu x %llu x %llu, "
      "estimated voxels %llu, coverage known %.4g, "
      "reachable coverage %.4g, summary %s",
      state->settings.bounds_width_m,
      state->settings.bounds_depth_m, summary.tile_world_m,
      static_cast<unsigned long long>(summary.tiles_x),
      static_cast<unsigned long long>(summary.tiles_z),
      static_cast<unsigned long long>(summary.tiles_total),
      static_cast<unsigned long long>(summary.cells_x),
      static_cast<unsigned long long>(summary.cells_y),
      static_cast<unsigned long long>(summary.cells_z),
      static_cast<unsigned long long>(
          summary.estimated_voxels),
      summary.coverage_known_fraction,
      summary.reachable_coverage_fraction,
      summary.status.c_str());
  ImGui::PopStyleColor();

  // Top-down canvas: bake bounds, tile grid lines,
  // authored region rectangles coloured by coverage
  // status. Preview drawing only; no navmesh is
  // baked and no path is solved (NOT_DONE).
  if (ImGui::BeginChild("##navbake146_canvas",
                        ImVec2(0.0f, 380.0f), true,
                        ImGuiWindowFlags_NoScrollbar |
                            ImGuiWindowFlags_NoScrollWithMouse)) {
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const double bounds_w = state->settings.bounds_width_m;
    const double bounds_d = state->settings.bounds_depth_m;
    const float scale = static_cast<float>(std::min(
        560.0 / std::max(bounds_w, 1.0),
        300.0 / std::max(bounds_d, 1.0)));
    const ImVec2 box_min(origin.x + 12.0f, origin.y + 26.0f);
    const ImVec2 box_max(
        box_min.x + static_cast<float>(bounds_w) * scale,
        box_min.y + static_cast<float>(bounds_d) * scale);
    draw->AddRectFilled(box_min, box_max,
                        IM_COL32(28, 30, 38, 255));
    char bounds_label[160];
    std::snprintf(bounds_label, sizeof(bounds_label),
                  "bake bounds %.4g x %.4g m, tile %.4g m "
                  "(%llu x %llu tiles)",
                  bounds_w, bounds_d, summary.tile_world_m,
                  static_cast<unsigned long long>(
                      summary.tiles_x),
                  static_cast<unsigned long long>(
                      summary.tiles_z));
    draw->AddText(ImVec2(box_min.x, origin.y + 6.0f),
                  IM_COL32(215, 218, 226, 255), bounds_label);
    const auto to_canvas_x = [&](double world_x) {
      return box_min.x +
             static_cast<float>(world_x + bounds_w / 2.0) *
                 scale;
    };
    const auto to_canvas_z = [&](double world_z) {
      return box_min.y +
             static_cast<float>(world_z + bounds_d / 2.0) *
                 scale;
    };
    int no_geometry_chips = 0;
    for (const RegionRow146& row : rows) {
      if (row.no_geometry || row.degenerate) {
        const ImVec2 chip_min(
            box_min.x + 6.0f +
                static_cast<float>(no_geometry_chips) *
                    22.0f,
            box_max.y - 24.0f);
        draw->AddRectFilled(
            chip_min,
            ImVec2(chip_min.x + 18.0f, chip_min.y + 18.0f),
            IM_COL32(220, 60, 200, 230));
        ++no_geometry_chips;
        continue;
      }
      const float x0 = std::clamp(
          to_canvas_x(row.center_x_m - row.extent_x_m / 2.0),
          box_min.x, box_max.x);
      const float x1 = std::clamp(
          to_canvas_x(row.center_x_m + row.extent_x_m / 2.0),
          box_min.x, box_max.x);
      const float z0 = std::clamp(
          to_canvas_z(row.center_z_m - row.extent_z_m / 2.0),
          box_min.y, box_max.y);
      const float z1 = std::clamp(
          to_canvas_z(row.center_z_m + row.extent_z_m / 2.0),
          box_min.y, box_max.y);
      if (x1 <= x0 || z1 <= z0) continue;
      draw->AddRectFilled(ImVec2(x0, z0), ImVec2(x1, z1),
                          detail::status_colour146(row));
      draw->AddRect(ImVec2(x0, z0), ImVec2(x1, z1),
                    IM_COL32(20, 22, 28, 255), 0.0f, 0, 1.0f);
      if (x1 - x0 > 64.0f && z1 - z0 > 24.0f)
        draw->AddText(ImVec2(x0 + 4.0f, z0 + 4.0f),
                      IM_COL32(10, 12, 16, 255),
                      row.region_id.c_str());
    }
    // Tile grid over the regions.
    if (summary.tiles_x > 0 && summary.tiles_x <= 64)
      for (std::uint64_t i = 1; i < summary.tiles_x; ++i) {
        const float x = box_min.x +
                        static_cast<float>(i) *
                            static_cast<float>(
                                summary.tile_world_m) *
                            scale;
        if (x < box_max.x)
          draw->AddLine(ImVec2(x, box_min.y),
                        ImVec2(x, box_max.y),
                        IM_COL32(200, 205, 220, 120), 1.0f);
      }
    if (summary.tiles_z > 0 && summary.tiles_z <= 64)
      for (std::uint64_t i = 1; i < summary.tiles_z; ++i) {
        const float z = box_min.y +
                        static_cast<float>(i) *
                            static_cast<float>(
                                summary.tile_world_m) *
                            scale;
        if (z < box_max.y)
          draw->AddLine(ImVec2(box_min.x, z),
                        ImVec2(box_max.x, z),
                        IM_COL32(200, 205, 220, 120), 1.0f);
      }
    draw->AddRect(box_min, box_max,
                  IM_COL32(200, 205, 220, 255), 0.0f, 0,
                  1.5f);
    if (state->regions.empty())
      draw->AddText(
          ImVec2(box_min.x + 12.0f, box_min.y + 12.0f),
          IM_COL32(160, 165, 178, 255),
          "No authored regions (none is invented); "
          "load the authored demo");
    const float legend_x = box_max.x + 24.0f;
    float legend_y = box_min.y;
    const auto legend = [&](ImU32 colour, const char* text) {
      draw->AddRectFilled(
          ImVec2(legend_x, legend_y),
          ImVec2(legend_x + 16.0f, legend_y + 16.0f),
          colour);
      draw->AddText(ImVec2(legend_x + 22.0f, legend_y),
                    IM_COL32(215, 218, 226, 255), text);
      legend_y += 24.0f;
    };
    legend(IM_COL32(90, 200, 110, 255), "reachable");
    legend(IM_COL32(90, 140, 235, 255),
           "reachable, high cost");
    legend(IM_COL32(225, 70, 60, 255),
           "too steep / not walkable");
    legend(IM_COL32(235, 130, 60, 255),
           "unreachable / out of bounds");
    legend(IM_COL32(235, 190, 70, 255),
           "step too high / low clearance");
    legend(IM_COL32(220, 60, 200, 255),
           "withheld: no geometry / slope unknown");
    draw->AddText(
        ImVec2(legend_x, legend_y + 8.0f),
        IM_COL32(160, 165, 178, 255),
        "top-down authored rectangles;\n"
        "tile grid overlaid; no navmesh\n"
        "baked, no path solved");
  }
  ImGui::EndChild();

  // Agent rows; the active agent drives the
  // slope / step / clearance verdicts.
  if (!state->agents.empty() &&
      ImGui::BeginTable("##navbake146_agents", 6,
                        ImGuiTableFlags_Borders |
                            ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Agent", ImGuiTableColumnFlags_WidthFixed, 130.0f);
    ImGui::TableSetupColumn(
        "Radius m", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Height m", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Max slope deg", ImGuiTableColumnFlags_WidthFixed,
        120.0f);
    ImGui::TableSetupColumn(
        "Max step m", ImGuiTableColumnFlags_WidthFixed,
        110.0f);
    ImGui::TableSetupColumn("Active",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const Agent146& agent : state->agents) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(agent.id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::Text("%.4g", agent.radius_m);
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%.4g", agent.height_m);
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%.4g", agent.max_slope_deg);
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%.4g", agent.max_step_height_m);
      ImGui::TableSetColumnIndex(5);
      if (agent.id == state->active_agent_id)
        ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                           "active");
      else
        ImGui::TextDisabled("-");
      ++result.agent_rows_shown;
    }
    ImGui::EndTable();
  }

  // Area type rows; incomplete / unused named.
  if (!area_rows.empty() &&
      ImGui::BeginTable("##navbake146_areas", 7,
                        ImGuiTableFlags_Borders |
                            ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Area type", ImGuiTableColumnFlags_WidthFixed,
        130.0f);
    ImGui::TableSetupColumn(
        "Kind", ImGuiTableColumnFlags_WidthFixed, 110.0f);
    ImGui::TableSetupColumn(
        "Cost", ImGuiTableColumnFlags_WidthFixed, 70.0f);
    ImGui::TableSetupColumn(
        "Regions", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn(
        "Footprint known m2",
        ImGuiTableColumnFlags_WidthFixed, 150.0f);
    ImGui::TableSetupColumn(
        "Reachable m2", ImGuiTableColumnFlags_WidthFixed,
        120.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const AreaRow146& area_row : area_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(area_row.area_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(area_row.area_kind.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%.4g", area_row.cost);
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%zu", area_row.region_count);
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%.6g", area_row.footprint_known_m2);
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%.6g", area_row.reachable_footprint_m2);
      ImGui::TableSetColumnIndex(6);
      detail::status_text146(area_row.status);
      ++result.area_rows_shown;
    }
    ImGui::EndTable();
  }

  // Per-region coverage rows; too-steep /
  // unreachable / withheld regions named per row,
  // with withheld values shown as withheld.
  if (rows.empty()) {
    ImGui::TextDisabled(
        "No navbake regions; load the authored demo "
        "above (none is invented)");
  } else if (ImGui::BeginTable(
                 "##navbake146_rows", 10,
                 ImGuiTableFlags_Borders |
                     ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Region", ImGuiTableColumnFlags_WidthFixed, 130.0f);
    ImGui::TableSetupColumn(
        "Area", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Cost", ImGuiTableColumnFlags_WidthFixed, 60.0f);
    ImGui::TableSetupColumn(
        "Footprint m2", ImGuiTableColumnFlags_WidthFixed,
        110.0f);
    ImGui::TableSetupColumn(
        "Coverage", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Cells", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Reachable cells", ImGuiTableColumnFlags_WidthFixed,
        130.0f);
    ImGui::TableSetupColumn(
        "Slope deg", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Tiles", ImGuiTableColumnFlags_WidthFixed, 60.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const RegionRow146& row : rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.region_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.area_id.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%.4g", row.area_cost);
      ImGui::TableSetColumnIndex(3);
      if (row.footprint_m2 >= 0.0)
        ImGui::Text("%.6g", row.footprint_m2);
      else
        ImGui::TextDisabled("withheld");
      ImGui::TableSetColumnIndex(4);
      if (row.coverage_fraction >= 0.0)
        ImGui::Text("%.4g", row.coverage_fraction);
      else
        ImGui::TextDisabled("withheld");
      ImGui::TableSetColumnIndex(5);
      if (row.cells_covered >= 0.0)
        ImGui::Text("%.6g", row.cells_covered);
      else
        ImGui::TextDisabled("withheld");
      ImGui::TableSetColumnIndex(6);
      if (row.reachable_cells >= 0.0)
        ImGui::Text("%.6g", row.reachable_cells);
      else
        ImGui::TextDisabled("withheld");
      ImGui::TableSetColumnIndex(7);
      if (row.slope_deg >= 0.0)
        ImGui::Text("%.4g", row.slope_deg);
      else
        ImGui::TextDisabled("unknown");
      ImGui::TableSetColumnIndex(8);
      if (row.tiles_touched >= 0)
        ImGui::Text("%lld", row.tiles_touched);
      else
        ImGui::TextDisabled("withheld");
      ImGui::TableSetColumnIndex(9);
      detail::status_text146(row.status);
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Simulated bake preview job: status, progress
  // bar, ETA estimate or withheld, attempt, and
  // the regions blocking queueing, named.
  ImGui::TextUnformatted("Bake preview job");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(simulated_preview_only=true; real navmesh "
      "bake NOT_DONE, pathfinding NOT_DONE)");
  char progress_label[128];
  std::snprintf(progress_label, sizeof(progress_label),
                "%s %.1f%% attempt %d", job.status.c_str(),
                job.percent, job.attempt);
  ImGui::ProgressBar(
      static_cast<float>(job.progress_permille) / 1000.0f,
      ImVec2(460.0f, 0.0f), progress_label);
  ImGui::SameLine();
  if (job.eta_s >= 0.0)
    ImGui::Text("ETA estimate %.4g simulated s", job.eta_s);
  else
    ImGui::TextDisabled("ETA withheld");
  ImGui::TextDisabled("%s", job.status_line.c_str());
  if (!job.blocked_region_ids.empty()) {
    std::string blocked = "queue blocked by:";
    for (const std::string& id : job.blocked_region_ids)
      blocked += " " + id;
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", blocked.c_str());
    ImGui::PopStyleColor();
  }

  if (!state->last_error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.45f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", state->last_error.c_str());
    ImGui::PopStyleColor();
  } else if (!state->last_status.empty()) {
    ImGui::TextDisabled("%s", state->last_status.c_str());
  }
  probe->footer = describe146(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::navbake146
