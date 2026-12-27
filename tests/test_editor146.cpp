// One-hundred-forty-sixth cut B group: navmesh
// bake preview data layer (editor_navbake146.h),
// mounted as a section of the existing Navmesh
// Bake panel (panels84 draw_navmesh_bake over
// navmesh63) below the bake plan. Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - coverage rows: area types with kind / cost,
//     agent radius / height / slope / step fit,
//     cell / tile / bounds settings, footprint,
//     coverage fraction, cells, tiles touched,
//     reachable and cost-weighted cells, too-steep
//     / unreachable / step-too-high / low-clearance
//     / not-walkable / out-of-bounds / high-cost
//     regions named, no-geometry / degenerate /
//     slope-unknown regions named with withheld
//     values never faked, incomplete and
//     over-coverage summaries named;
//   - simulated bake preview state machine:
//     idle / queued / baking / paused / done /
//     failed / cancelled, progress percent, ETA
//     estimate or withheld, cancel / retry,
//     simulated_preview_only, queue blocked by
//     withheld regions, structural edits refused
//     while a preview job is active;
//   - transactional edits (add / remove area type,
//     agent and region, set kind / cost, active
//     agent, agent params, cell / tile / bounds,
//     region area / geometry / slope / step /
//     clearance / connected, demo, clear) with
//     named refusals byte-identical;
//   - strict serialization round-trip and named
//     malformed-text refusals;
//   - headless Navmesh Bake panel frames (the real
//     draw_navmesh_bake with the navbake section
//     inside) CPU-rasterized to PNG evidence.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: real navmesh bake NOT_DONE,
// pathfinding solve NOT_DONE, geometry import
// NOT_DONE, persistence NOT_DONE; real window /
// real click / GPU NOT_VERIFIED (injected ImGui
// IO + CPU rasterisation only). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor146.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance146-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_navbake146.h"
#include "weftforge/editor/editor_panels84.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_theme108.h"
#include "weftforge/editor/ui_context.h"

namespace {
int g_checks = 0;
int g_fail = 0;
void check(bool cond, const char* what) {
  ++g_checks;
  if (!cond) {
    ++g_fail;
    std::printf("FAIL %s\n", what);
  }
}
bool contains(const std::string& s, const char* needle) {
  return s.find(needle) != std::string::npos;
}
bool near(double a, double b, double eps = 1e-9) {
  return std::fabs(a - b) <= eps;
}

namespace nb = wf::editor::navbake146;
namespace nav63 = wf::editor::navmesh63;
namespace p84 = wf::editor::panels84;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

nb::AreaType146 area_type(const char* id, nb::AreaKind146 kind,
                          double cost) {
  nb::AreaType146 entry;
  entry.id = id;
  entry.kind = kind;
  entry.cost = cost;
  return entry;
}

nb::Agent146 agent(const char* id, double radius, double height,
                   double slope, double step) {
  nb::Agent146 entry;
  entry.id = id;
  entry.radius_m = radius;
  entry.height_m = height;
  entry.max_slope_deg = slope;
  entry.max_step_height_m = step;
  return entry;
}

nb::Region146 region(const char* id, const char* area_id,
                     bool has_geometry, double center_x,
                     double center_z, double extent_x,
                     double extent_z, bool has_slope,
                     double slope, double step,
                     double clearance, bool connected) {
  nb::Region146 entry;
  entry.id = id;
  entry.area_id = area_id;
  entry.has_geometry = has_geometry;
  entry.center_x_m = center_x;
  entry.center_z_m = center_z;
  entry.extent_x_m = extent_x;
  entry.extent_z_m = extent_z;
  entry.has_slope = has_slope;
  entry.slope_deg = slope;
  entry.step_height_m = step;
  entry.clearance_m = clearance;
  entry.connected = connected;
  return entry;
}

const nb::RegionRow146* row_of(
    const std::vector<nb::RegionRow146>& rows,
    const char* id) {
  for (const nb::RegionRow146& row : rows)
    if (row.region_id == id) return &row;
  return nullptr;
}

void refused_edit(nb::State146& state,
                  const std::string& error,
                  const char* needle, const char* what,
                  const std::string& before) {
  check(contains(error, needle), what);
  check(nb::serialize146(state) == before,
        "refusal leaves state byte-identical");
}

void test_verdict_and_coverage() {
  check(!nb::kRealWindowVerified &&
            !nb::kRealClickVerified && !nb::kGpuVerified &&
            !nb::kRegisteredAsPanel &&
            nb::kEmbeddedInNavmeshPanel &&
            nb::kEditorAppMounted &&
            !nb::kRealNavmeshBakeDone &&
            !nb::kPathfindingSolveDone &&
            !nb::kGeometryImportDone &&
            !nb::kPersistenceDone &&
            nb::kSimulatedPreviewOnly &&
            nb::kAppPanelCount146 == 68 &&
            !nb::kA3Authorized && !nb::kBeyondUeClaimed,
        "146 verdict flags");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  const c112::AppCodepoints112 codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114 &&
            codepoints.merge_codepoints.size() == 359,
        "CJK atlas merge 359 ripple zero");
  check(contains(nb::claim_real_navmesh_bake146(),
                 "RealNavmeshBakeNotDone"),
        "real navmesh bake claim refused by name");
  check(contains(nb::claim_pathfinding146(),
                 "PathfindingNotDone"),
        "pathfinding claim refused by name");
  check(contains(nb::claim_geometry_import146(),
                 "GeometryImportNotDone"),
        "geometry import claim refused by name");
  check(contains(nb::claim_real_gpu146(),
                 "RealGpuNotVerified"),
        "real GPU claim refused by name");
  nb::AreaKind146 kind = nb::AreaKind146::Custom;
  check(nb::area_kind_from_name146("not_walkable", &kind) &&
            kind == nb::AreaKind146::NotWalkable &&
            !nb::area_kind_from_name146("hovering", &kind),
        "area kind names strict");

  nb::State146 state;
  check(nb::load_demo146(&state).empty(), "load demo");
  check(nb::validate_state146(state).empty(),
        "demo validates");
  check(state.areas.size() == 3 && state.agents.size() == 2 &&
            state.regions.size() == 6 &&
            state.active_agent_id == "humanoid",
        "demo areas agents regions active");
  const std::vector<nb::RegionRow146> rows =
      nb::region_rows146(state);
  check(rows.size() == 6, "six coverage rows");
  const nb::RegionRow146* plaza = row_of(rows, "plaza");
  check(plaza != nullptr && plaza->reachable &&
            near(plaza->footprint_m2, 1024.0) &&
            near(plaza->coverage_fraction, 0.25) &&
            near(plaza->cells_covered, 4096.0) &&
            plaza->tiles_touched == 4 &&
            near(plaza->reachable_cells, 4096.0) &&
            near(plaza->cost_weighted_cells, 4096.0) &&
            plaza->status == "ok",
        "plaza reachable coverage row");
  const nb::RegionRow146* mud = row_of(rows, "mud_field");
  check(mud != nullptr && mud->reachable && mud->high_cost &&
            near(mud->area_cost, 3.0) &&
            near(mud->cost_weighted_cells, 12288.0) &&
            contains(mud->status, "HighCost"),
        "mud_field high cost named reachable");
  const nb::RegionRow146* cliff = row_of(rows, "cliff_path");
  check(cliff != nullptr && cliff->too_steep &&
            !cliff->reachable &&
            near(cliff->footprint_m2, 512.0) &&
            near(cliff->cells_covered, 2048.0) &&
            cliff->tiles_touched == 2 &&
            cliff->reachable_cells == 0.0 &&
            contains(cliff->status, "TooSteep"),
        "cliff_path too steep named zero reachable");
  const nb::RegionRow146* island = row_of(rows, "island");
  check(island != nullptr && island->disconnected &&
            island->reachable_cells == 0.0 &&
            contains(island->status,
                     "UnreachableDisconnected"),
        "island unreachable named");
  const nb::RegionRow146* cave = row_of(rows, "cave_mouth");
  check(cave != nullptr && cave->step_too_high &&
            cave->low_clearance &&
            cave->reachable_cells == 0.0 &&
            contains(cave->status, "StepTooHigh"),
        "cave_mouth step and clearance named");
  const nb::RegionRow146* unsurveyed =
      row_of(rows, "unsurveyed");
  check(unsurveyed != nullptr && unsurveyed->no_geometry &&
            unsurveyed->footprint_m2 == -1.0 &&
            unsurveyed->coverage_fraction == -1.0 &&
            unsurveyed->cells_covered == -1.0 &&
            unsurveyed->tiles_touched == -1 &&
            unsurveyed->reachable_cells == -1.0 &&
            unsurveyed->cost_weighted_cells == -1.0 &&
            contains(unsurveyed->status, "NoGeometry"),
        "unsurveyed withheld not faked");
  const nb::Summary146 summary = nb::summary146(state);
  check(near(summary.bounds_area_m2, 4096.0) &&
            near(summary.tile_world_m, 16.0) &&
            summary.cells_x == 128 && summary.cells_y == 64 &&
            summary.cells_z == 128 && summary.tiles_x == 4 &&
            summary.tiles_z == 4 && summary.tiles_total == 16 &&
            summary.estimated_voxels == 1048576 &&
            near(summary.footprint_known_m2, 3072.0) &&
            near(summary.coverage_known_fraction, 0.75) &&
            near(summary.reachable_footprint_m2, 2048.0) &&
            near(summary.reachable_coverage_fraction, 0.5) &&
            near(summary.covered_cells_known, 12288.0) &&
            near(summary.reachable_cells, 8192.0) &&
            near(summary.cost_weighted_cells, 16384.0) &&
            summary.reachable_count == 2 &&
            summary.too_steep_count == 1 &&
            summary.unreachable_count == 1 &&
            summary.withheld_count == 1 &&
            summary.high_cost_count == 1 &&
            summary.incomplete && !summary.over_coverage &&
            contains(summary.status,
                     "CoverageIncomplete:region=unsurveyed"),
        "demo summary known coverage incomplete named");
  const std::vector<nb::AreaRow146> area_rows =
      nb::area_rows146(state);
  check(area_rows.size() == 3 &&
            area_rows[0].region_count == 5 &&
            near(area_rows[0].footprint_known_m2, 2048.0) &&
            near(area_rows[0].reachable_footprint_m2, 1024.0) &&
            area_rows[0].incomplete &&
            contains(area_rows[0].status,
                     "AreaCoverageIncomplete") &&
            area_rows[1].status == "ok" &&
            area_rows[2].unused &&
            contains(area_rows[2].status, "AreaUnused"),
        "area rows incomplete and unused named");
  const std::vector<std::string> blocked =
      nb::blocked_regions146(state);
  check(blocked.size() == 1 && blocked[0] == "unsurveyed",
        "queue blocked list names unsurveyed");
  check(contains(nb::describe146(state), "reachable=2") &&
            contains(nb::describe146(state), "too_steep=1") &&
            contains(nb::describe146(state),
                     "withheld=1") &&
            contains(nb::describe146(state),
                     "simulated_preview_only=true") &&
            contains(nb::describe146(state),
                     "real_navmesh_bake=NOT_DONE") &&
            contains(nb::describe146(state),
                     "pathfinding=NOT_DONE") &&
            contains(nb::describe146(state), "registry=68"),
        "describe caliber");

  // Degenerate / slope-unknown / not-walkable /
  // out-of-bounds / low-clearance rows are named;
  // withheld rows keep -1, authored-unreachable
  // rows report honest zero.
  check(nb::add_region146(
            &state,
            region("degenerate", "ground", true, 0.0, 0.0,
                   0.0, 8.0, true, 5.0, 0.1, 10.0, true))
            .empty(),
        "add degenerate region");
  check(nb::add_region146(
            &state,
            region("slope_unknown", "ground", true, 0.0, 0.0,
                   8.0, 8.0, false, 0.0, 0.1, 10.0, true))
            .empty(),
        "add slope unknown region");
  check(nb::add_area146(
            &state, area_type("blocked",
                              nb::AreaKind146::NotWalkable,
                              1.0))
            .empty(),
        "add not walkable area");
  check(nb::add_region146(
            &state,
            region("lava_wall", "blocked", true, 0.0, 0.0,
                   8.0, 8.0, true, 0.0, 0.0, 10.0, true))
            .empty(),
        "add not walkable region");
  check(nb::add_region146(
            &state,
            region("edge_spill", "ground", true, 30.0, 0.0,
                   16.0, 8.0, true, 5.0, 0.1, 10.0, true))
            .empty(),
        "add out of bounds region");
  check(nb::add_region146(
            &state,
            region("low_tunnel", "ground", true, 0.0, 0.0,
                   8.0, 8.0, true, 5.0, 0.1, 1.0, true))
            .empty(),
        "add low clearance region");
  const std::vector<nb::RegionRow146> rows2 =
      nb::region_rows146(state);
  const nb::RegionRow146* degenerate =
      row_of(rows2, "degenerate");
  check(degenerate != nullptr && degenerate->degenerate &&
            degenerate->footprint_m2 == -1.0 &&
            degenerate->reachable_cells == -1.0 &&
            contains(degenerate->status,
                     "DegenerateFootprint"),
        "degenerate footprint withheld named");
  const nb::RegionRow146* slope_unknown =
      row_of(rows2, "slope_unknown");
  check(slope_unknown != nullptr &&
            slope_unknown->slope_unknown &&
            slope_unknown->slope_deg == -1.0 &&
            near(slope_unknown->footprint_m2, 64.0) &&
            slope_unknown->reachable_cells == -1.0 &&
            contains(slope_unknown->status, "SlopeUnknown"),
        "slope unknown withheld named");
  const nb::RegionRow146* lava = row_of(rows2, "lava_wall");
  check(lava != nullptr && lava->not_walkable &&
            lava->reachable_cells == 0.0 &&
            contains(lava->status, "NotWalkable"),
        "not walkable named zero reachable");
  const nb::RegionRow146* spill = row_of(rows2, "edge_spill");
  check(spill != nullptr && spill->out_of_bounds &&
            spill->reachable_cells == 0.0 &&
            contains(spill->status, "OutOfBounds"),
        "out of bounds named");
  const nb::RegionRow146* tunnel =
      row_of(rows2, "low_tunnel");
  check(tunnel != nullptr && tunnel->low_clearance &&
            !tunnel->step_too_high &&
            contains(tunnel->status, "LowClearance"),
        "low clearance named");
  check(nb::blocked_regions146(state).size() == 3,
        "blocked list counts withheld regions");

  // Authored overlap past the bounds names
  // OverCoverage in the summary.
  check(nb::add_region146(
            &state,
            region("whole_map", "ground", true, 0.0, 0.0,
                   64.0, 64.0, true, 5.0, 0.1, 10.0, true))
            .empty(),
        "add overlapping whole map region");
  const nb::Summary146 summary2 = nb::summary146(state);
  check(summary2.over_coverage &&
            summary2.coverage_known_fraction > 1.0 &&
            contains(summary2.status, "OverCoverage"),
        "over coverage named");

  // Agent fit re-derives rows: raising the
  // humanoid slope limit makes the cliff reachable;
  // switching to the vehicle re-names by its limits.
  nb::State146 fit;
  check(nb::load_demo146(&fit).empty(), "fit load demo");
  check(nb::set_agent_max_slope146(&fit, "humanoid", 65.0)
            .empty(),
        "raise humanoid slope limit");
  std::vector<nb::RegionRow146> fit_rows =
      nb::region_rows146(fit);
  const nb::RegionRow146* cliff_fit =
      row_of(fit_rows, "cliff_path");
  check(cliff_fit != nullptr && cliff_fit->reachable &&
            cliff_fit->status == "ok",
        "slope limit edit re-derives cliff reachable");
  check(nb::set_active_agent146(&fit, "vehicle").empty(),
        "activate vehicle");
  fit_rows = nb::region_rows146(fit);
  cliff_fit = row_of(fit_rows, "cliff_path");
  const nb::RegionRow146* plaza_fit =
      row_of(fit_rows, "plaza");
  check(cliff_fit != nullptr && cliff_fit->too_steep &&
            plaza_fit != nullptr && plaza_fit->reachable,
        "vehicle limits re-derive rows");

  // Cell / tile edits re-derive cells and tiles.
  check(nb::set_active_agent146(&fit, "humanoid").empty(),
        "reactivate humanoid");
  check(nb::set_cell_size146(&fit, 0.25).empty(),
        "halve cell size");
  nb::Summary146 fit_summary = nb::summary146(fit);
  fit_rows = nb::region_rows146(fit);
  plaza_fit = row_of(fit_rows, "plaza");
  check(fit_summary.cells_x == 256 &&
            near(fit_summary.tile_world_m, 8.0) &&
            fit_summary.tiles_total == 64 &&
            plaza_fit != nullptr &&
            near(plaza_fit->cells_covered, 16384.0) &&
            plaza_fit->tiles_touched == 16,
        "cell edit re-derives cells tiles");
  check(nb::set_tile_size146(&fit, 64).empty(),
        "double tile size");
  fit_summary = nb::summary146(fit);
  check(near(fit_summary.tile_world_m, 16.0) &&
            fit_summary.tiles_total == 16,
        "tile edit re-derives tile grid");

  // No active agent: verdicts withheld by name,
  // queue refused by name.
  nb::State146 no_agent;
  check(nb::add_area146(
            &no_agent,
            area_type("ground", nb::AreaKind146::Walkable,
                      1.0))
            .empty(),
        "no-agent add area");
  check(nb::add_region146(
            &no_agent,
            region("plaza", "ground", true, 0.0, 0.0, 16.0,
                   16.0, true, 5.0, 0.1, 10.0, true))
            .empty(),
        "no-agent add region");
  const std::vector<nb::RegionRow146> no_agent_rows =
      nb::region_rows146(no_agent);
  check(no_agent_rows.size() == 1 &&
            no_agent_rows[0].agent_missing &&
            no_agent_rows[0].reachable_cells == -1.0 &&
            contains(no_agent_rows[0].status, "AgentMissing"),
        "agent missing withheld named");
  const std::string no_agent_before =
      nb::serialize146(no_agent);
  refused_edit(no_agent, nb::queue_bake_preview146(&no_agent),
               "BakeQueueNoAgent", "queue no agent refused",
               no_agent_before);
}

void test_bake_state_machine() {
  nb::State146 state;
  check(nb::load_demo146(&state).empty(), "sm load demo");
  std::string before = nb::serialize146(state);
  refused_edit(state, nb::queue_bake_preview146(&state),
               "BakeQueueBlocked:region=unsurveyed",
               "queue blocked by no-geometry region", before);
  refused_edit(state, nb::start_bake_preview146(&state),
               "BakeTransitionRefused:from=idle",
               "start from idle refused", before);
  refused_edit(state, nb::cancel_bake_preview146(&state),
               "BakeTransitionRefused",
               "cancel from idle refused", before);
  refused_edit(state, nb::retry_bake_preview146(&state),
               "BakeTransitionRefused",
               "retry from idle refused", before);
  check(nb::job_row146(state).eta_s == -1.0 &&
            nb::job_row146(state).status == "idle" &&
            nb::job_row146(state).simulated_preview_only,
        "idle ETA withheld simulated only");

  // Author the unsurveyed geometry, then the full
  // happy path queued -> baking -> paused ->
  // baking -> done with percent and ETA estimates.
  check(nb::set_region_geometry146(&state, "unsurveyed",
                                   true, -16.0, 24.0, 32.0,
                                   16.0)
            .empty(),
        "author unsurveyed geometry");
  const nb::Summary146 summary = nb::summary146(state);
  check(near(summary.coverage_known_fraction, 0.875) &&
            near(summary.reachable_coverage_fraction, 0.625) &&
            summary.status == "ok" &&
            summary.reachable_count == 3,
        "authored geometry completes coverage");
  check(nb::queue_bake_preview146(&state).empty(),
        "queue preview");
  nb::JobRow146 job = nb::job_row146(state);
  check(job.status == "queued" && job.attempt == 1 &&
            near(job.percent, 0.0) && near(job.eta_s, 90.0) &&
            job.blocked_region_ids.empty(),
        "queued row ETA is authored estimate");
  before = nb::serialize146(state);
  refused_edit(
      state,
      nb::add_region146(
          &state,
          region("late", "ground", true, 0.0, 0.0, 8.0, 8.0,
                 true, 5.0, 0.1, 10.0, true)),
      "BakePreviewActive",
      "structural edit refused while queued", before);
  refused_edit(state,
               nb::advance_bake_preview146(&state, 100, 9.0),
               "BakeTransitionRefused:from=queued",
               "advance while queued refused", before);
  check(nb::start_bake_preview146(&state).empty(),
        "start preview");
  check(nb::job_row146(state).eta_s == -1.0,
        "baking ETA withheld before progress");
  check(nb::advance_bake_preview146(&state, 420, 37.8)
            .empty(),
        "advance preview 42 percent");
  job = nb::job_row146(state);
  check(job.status == "baking" &&
            job.progress_permille == 420 &&
            near(job.percent, 42.0) &&
            near(job.eta_s, 52.2) &&
            near(job.rate_permille_per_s, 420.0 / 37.8) &&
            job.remaining_permille == 580 &&
            contains(job.status_line,
                     "simulated_preview_only=true") &&
            contains(job.status_line,
                     "real_bake=NOT_DONE"),
        "baking row percent ETA rate");
  before = nb::serialize146(state);
  refused_edit(state,
               nb::advance_bake_preview146(&state, 0, 1.0),
               "AdvanceOutOfRange", "zero advance refused",
               before);
  refused_edit(state, nb::set_cell_size146(&state, 0.25),
               "BakePreviewActive",
               "settings edit refused while baking", before);
  check(nb::pause_bake_preview146(&state).empty(),
        "pause preview");
  before = nb::serialize146(state);
  refused_edit(state,
               nb::advance_bake_preview146(&state, 10, 1.0),
               "BakeTransitionRefused:from=paused",
               "advance while paused refused", before);
  check(near(nb::job_row146(state).eta_s, 52.2),
        "paused ETA estimate held");
  check(nb::resume_bake_preview146(&state).empty(),
        "resume preview");
  check(nb::advance_bake_preview146(&state, 580, 52.2)
            .empty(),
        "advance preview to done");
  job = nb::job_row146(state);
  check(job.status == "done" &&
            job.progress_permille == 1000 &&
            near(job.percent, 100.0) && near(job.eta_s, 0.0),
        "done row percent ETA zero");
  before = nb::serialize146(state);
  refused_edit(state, nb::cancel_bake_preview146(&state),
               "BakeTransitionRefused:from=done",
               "cancel done refused", before);
  refused_edit(state, nb::queue_bake_preview146(&state),
               "BakeTransitionRefused:from=done",
               "queue done refused use retry", before);

  // Retry from done, simulate failure, retry from
  // failed, cancel while baking, retry from
  // cancelled: attempt counts every queueing.
  check(nb::retry_bake_preview146(&state).empty(),
        "retry from done");
  check(state.job.attempt == 2 &&
            state.job.progress_permille == 0 &&
            state.job.status == nb::JobStatus146::Queued,
        "retry resets progress counts attempt");
  check(nb::start_bake_preview146(&state).empty(),
        "restart preview");
  check(nb::advance_bake_preview146(&state, 100, 9.0)
            .empty(),
        "advance retry");
  before = nb::serialize146(state);
  refused_edit(state,
               nb::fail_bake_preview146(&state, "none"),
               "FailureReasonInvalid",
               "reserved failure reason refused", before);
  check(nb::fail_bake_preview146(&state,
                                 "simulated_failure")
            .empty(),
        "simulate failure");
  job = nb::job_row146(state);
  check(job.status == "failed" && job.eta_s == -1.0 &&
            contains(job.status_line,
                     "failure=simulated_failure"),
        "failed row ETA withheld reason named");
  check(nb::retry_bake_preview146(&state).empty(),
        "retry from failed");
  check(state.job.attempt == 3 &&
            state.job.failure_reason.empty(),
        "retry clears failure reason");
  check(nb::cancel_bake_preview146(&state).empty(),
        "cancel queued preview");
  check(nb::job_row146(state).status == "cancelled" &&
            nb::job_row146(state).eta_s == -1.0,
        "cancelled row ETA withheld");
  check(nb::retry_bake_preview146(&state).empty(),
        "retry from cancelled");
  check(state.job.attempt == 4, "attempt counts queues");
  check(nb::start_bake_preview146(&state).empty(),
        "start after cancel retry");
  check(nb::advance_bake_preview146(&state, 250, 22.5)
            .empty(),
        "advance after cancel retry");
  check(nb::cancel_bake_preview146(&state).empty(),
        "cancel while baking keeps progress");
  check(state.job.progress_permille == 250,
        "cancelled progress retained");

  // Empty state cannot queue; a state with no
  // reachable region cannot queue; clear resets.
  nb::State146 empty;
  before = nb::serialize146(empty);
  refused_edit(empty, nb::queue_bake_preview146(&empty),
               "BakeQueueEmpty", "queue empty refused",
               before);
  nb::State146 cliff_only;
  check(nb::load_demo146(&cliff_only).empty(),
        "cliff-only load demo");
  check(nb::set_region_geometry146(&cliff_only,
                                   "unsurveyed", true, -16.0,
                                   24.0, 32.0, 16.0)
            .empty(),
        "cliff-only author geometry");
  check(nb::set_region_connected146(&cliff_only, "plaza",
                                    false)
            .empty() &&
            nb::set_region_connected146(&cliff_only,
                                        "mud_field", false)
                .empty() &&
            nb::set_region_connected146(&cliff_only,
                                        "unsurveyed", false)
                .empty(),
        "disconnect every reachable region");
  before = nb::serialize146(cliff_only);
  refused_edit(cliff_only,
               nb::queue_bake_preview146(&cliff_only),
               "BakeQueueNoReachableRegion",
               "queue with no reachable region refused",
               before);
  check(nb::clear146(&state).empty(), "clear after cancel");
  check(state.areas.empty() && state.agents.empty() &&
            state.regions.empty() &&
            state.active_agent_id.empty() &&
            state.job.status == nb::JobStatus146::Idle &&
            state.job.attempt == 0,
        "clear resets areas agents regions job");
}

void test_edits_and_refusals() {
  nb::State146 state;
  check(nb::add_area146(
            &state,
            area_type("ground", nb::AreaKind146::Walkable,
                      1.0))
            .empty(),
        "add ground area");
  check(nb::add_agent146(&state,
                         agent("humanoid", 0.6, 1.8, 45.0,
                               0.4))
            .empty(),
        "add humanoid agent");
  check(state.active_agent_id == "humanoid",
        "first agent becomes active");
  check(nb::add_region146(
            &state,
            region("plaza", "ground", true, -16.0, -16.0,
                   32.0, 32.0, true, 5.0, 0.1, 10.0, true))
            .empty(),
        "add plaza region");
  std::string before = nb::serialize146(state);
  refused_edit(
      state,
      nb::add_area146(
          &state,
          area_type("ground", nb::AreaKind146::Swim, 2.0)),
      "DuplicateArea", "duplicate area refused", before);
  refused_edit(
      state,
      nb::add_area146(
          &state,
          area_type("cheap", nb::AreaKind146::Walkable,
                    0.5)),
      "AreaCostOutOfRange", "cost below one refused", before);
  refused_edit(state, nb::remove_area146(&state, "ground"),
               "AreaInUse:area=ground",
               "remove area in use refused", before);
  refused_edit(state, nb::remove_area146(&state, "ghost"),
               "AreaMissing", "remove missing area refused",
               before);
  refused_edit(state,
               nb::add_agent146(
                   &state, agent("humanoid", 0.6, 1.8, 45.0,
                                 0.4)),
               "DuplicateAgent", "duplicate agent refused",
               before);
  refused_edit(state,
               nb::add_agent146(
                   &state, agent("giant", 0.6, 1.0, 45.0,
                                 1.0)),
               "StepNotBelowAgentHeight",
               "step not below height refused", before);
  refused_edit(state, nb::remove_agent146(&state, "humanoid"),
               "ActiveAgentInUse",
               "remove active agent refused", before);
  refused_edit(state, nb::set_active_agent146(&state, "ghost"),
               "AgentMissing",
               "activate missing agent refused", before);
  refused_edit(
      state, nb::set_agent_radius146(&state, "humanoid", 0.4),
      "CellSizeExceedsAgentRadius",
      "radius below cell size refused", before);
  refused_edit(state,
               nb::set_agent_max_slope146(&state, "humanoid",
                                          95.0),
               "AgentSlopeOutOfRange",
               "slope past limit refused", before);
  refused_edit(state, nb::set_cell_size146(&state, 1.0),
               "CellSizeExceedsAgentRadius",
               "cell past agent radius refused", before);
  refused_edit(state, nb::set_cell_height146(&state, 2.0),
               "CellHeightExceedsAgentHeight",
               "cell height past agent refused", before);
  refused_edit(state, nb::set_tile_size146(&state, 4),
               "TileSizeOutOfRange", "tiny tile refused",
               before);
  refused_edit(state,
               nb::set_bounds146(&state, 0.0, 64.0, 16.0),
               "BoundsOutOfRange", "zero bounds refused",
               before);
  refused_edit(state,
               nb::set_bounds146(&state, 100000.0, 100000.0,
                                 16.0),
               "EstimatedGridTooLarge",
               "estimated grid cap refused", before);
  refused_edit(state, nb::set_estimated_total146(&state, 0.0),
               "EstimatedTotalOutOfRange",
               "zero estimated total refused", before);
  refused_edit(state, nb::set_cost_threshold146(&state, 0.5),
               "CostThresholdOutOfRange",
               "threshold below one refused", before);
  refused_edit(
      state,
      nb::add_region146(
          &state,
          region("plaza", "ground", true, 0.0, 0.0, 8.0, 8.0,
                 true, 5.0, 0.1, 10.0, true)),
      "DuplicateRegion", "duplicate region refused", before);
  refused_edit(
      state,
      nb::add_region146(
          &state,
          region("orphan", "ghost", true, 0.0, 0.0, 8.0, 8.0,
                 true, 5.0, 0.1, 10.0, true)),
      "AreaMissing", "region on missing area refused",
      before);
  refused_edit(
      state,
      nb::add_region146(
          &state,
          region("ghost_geom", "ground", false, 0.0, 0.0,
                 8.0, 8.0, true, 5.0, 0.1, 10.0, true)),
      "NoGeometryWithExtent",
      "no-geometry with extent refused", before);
  refused_edit(
      state,
      nb::add_region146(
          &state,
          region("ghost_slope", "ground", true, 0.0, 0.0,
                 8.0, 8.0, false, 12.0, 0.1, 10.0, true)),
      "SlopeUnknownWithValue",
      "slope unknown with value refused", before);
  refused_edit(
      state,
      nb::add_region146(
          &state,
          region("nan_slope", "ground", true, 0.0, 0.0, 8.0,
                 8.0, true,
                 std::numeric_limits<double>::quiet_NaN(),
                 0.1, 10.0, true)),
      "RegionSlopeOutOfRange", "NaN slope refused", before);
  refused_edit(state, nb::remove_region146(&state, "ghost"),
               "RegionMissing",
               "remove missing region refused", before);
  refused_edit(state,
               nb::set_region_area146(&state, "plaza",
                                      "ghost"),
               "AreaMissing",
               "retarget to missing area refused", before);
  refused_edit(state,
               nb::set_area_cost146(&state, "ground", 0.0),
               "AreaCostOutOfRange",
               "zero area cost refused", before);
  check(contains(nb::add_area146(
                     nullptr,
                     area_type("x", nb::AreaKind146::Walkable,
                               1.0)),
                 "NullTarget"),
        "null add area refused");
  check(contains(nb::queue_bake_preview146(nullptr),
                 "NullTarget"),
        "null queue refused");
  check(contains(nb::load_demo146(nullptr), "NullTarget"),
        "null load demo refused");

  // Valid edits land and re-derive rows.
  check(nb::add_area146(
            &state,
            area_type("mud", nb::AreaKind146::Walkable, 3.0))
            .empty(),
        "add mud area");
  check(nb::set_region_area146(&state, "plaza", "mud")
            .empty(),
        "retarget plaza to mud");
  std::vector<nb::RegionRow146> rows =
      nb::region_rows146(state);
  check(rows.size() == 1 && rows[0].high_cost &&
            near(rows[0].cost_weighted_cells, 12288.0),
        "area edit re-derives cost row");
  check(nb::set_area_cost146(&state, "mud", 2.0).empty(),
        "lower mud cost");
  rows = nb::region_rows146(state);
  check(!rows[0].high_cost && rows[0].status == "ok",
        "cost edit clears high cost");
  check(nb::set_area_kind146(&state, "mud",
                             nb::AreaKind146::NotWalkable)
            .empty(),
        "mud becomes not walkable");
  rows = nb::region_rows146(state);
  check(rows[0].not_walkable &&
            rows[0].reachable_cells == 0.0,
        "kind edit re-derives reachable");
  check(nb::set_area_kind146(&state, "mud",
                             nb::AreaKind146::Walkable)
            .empty(),
        "mud walkable again");
  check(nb::add_agent146(
            &state, agent("vehicle", 1.2, 2.5, 30.0, 0.2))
            .empty(),
        "add vehicle agent");
  check(state.active_agent_id == "humanoid",
        "later agent leaves active untouched");
  check(nb::set_agent_radius146(&state, "vehicle", 1.4)
            .empty() &&
            nb::set_agent_height146(&state, "vehicle", 2.6)
                .empty() &&
            nb::set_agent_max_step146(&state, "vehicle", 0.3)
                .empty(),
        "agent param edits land");
  check(nb::remove_agent146(&state, "vehicle").empty(),
        "remove inactive agent");
  check(nb::set_region_slope146(&state, "plaza", true, 60.0)
            .empty(),
        "steepen plaza slope");
  rows = nb::region_rows146(state);
  check(rows[0].too_steep, "slope edit re-derives steep");
  check(nb::set_region_slope146(&state, "plaza", true, 5.0)
            .empty() &&
            nb::set_region_step146(&state, "plaza", 0.6)
                .empty(),
        "step edit lands");
  rows = nb::region_rows146(state);
  check(rows[0].step_too_high, "step edit re-derives row");
  check(nb::set_region_step146(&state, "plaza", 0.1)
            .empty() &&
            nb::set_region_clearance146(&state, "plaza", 1.0)
                .empty(),
        "clearance edit lands");
  rows = nb::region_rows146(state);
  check(rows[0].low_clearance,
        "clearance edit re-derives row");
  check(nb::set_region_clearance146(&state, "plaza", 10.0)
            .empty() &&
            nb::set_region_connected146(&state, "plaza",
                                        false)
                .empty(),
        "connected edit lands");
  rows = nb::region_rows146(state);
  check(rows[0].disconnected,
        "connected edit re-derives row");
  check(nb::set_bounds146(&state, 128.0, 64.0, 16.0)
            .empty(),
        "widen bounds");
  check(near(nb::summary146(state).coverage_known_fraction,
             0.125),
        "bounds edit re-derives coverage");
  check(nb::set_estimated_total146(&state, 180.0).empty() &&
            nb::set_cost_threshold146(&state, 1.5).empty(),
        "estimate and threshold edits land");
  check(nb::remove_region146(&state, "plaza").empty(),
        "remove region");
  check(nb::remove_area146(&state, "ground").empty() &&
            nb::remove_area146(&state, "mud").empty(),
        "remove emptied areas");

  // Capacity refusal by name.
  nb::State146 full;
  for (std::size_t i = 0; i < nb::kMaxAreaTypes146; ++i) {
    nb::AreaType146 entry;
    entry.id = "area_" + std::to_string(i);
    entry.kind = nb::AreaKind146::Walkable;
    entry.cost = 1.0;
    check(nb::add_area146(&full, entry).empty(),
          "fill area capacity");
  }
  before = nb::serialize146(full);
  refused_edit(
      full,
      nb::add_area146(
          &full,
          area_type("area_over", nb::AreaKind146::Walkable,
                    1.0)),
      "TooManyAreaTypes", "area capacity refused", before);
}

void test_serialization() {
  nb::State146 state;
  check(nb::load_demo146(&state).empty(), "ser load demo");
  check(nb::set_region_geometry146(&state, "unsurveyed",
                                   true, -16.0, 24.0, 32.0,
                                   16.0)
            .empty(),
        "ser author unsurveyed geometry");
  check(nb::queue_bake_preview146(&state).empty() &&
            nb::start_bake_preview146(&state).empty() &&
            nb::advance_bake_preview146(&state, 420, 37.8)
                .empty(),
        "ser baking state");
  const std::string text = nb::serialize146(state);
  check(contains(text, "weftforge-navbake146 1") &&
            contains(text, "simulated_preview_only=1") &&
            contains(text, "status=baking") &&
            contains(text, "progress_permille=420") &&
            contains(text, "active_agent=humanoid") &&
            contains(text, "tile_size_cells=32"),
        "serialized form carries simulated flag");
  nb::State146 restored;
  check(nb::deserialize146(text, &restored).empty(),
        "deserialize round-trip");
  check(nb::serialize146(restored) == text,
        "round-trip byte-identical");
  check(restored.job.status == nb::JobStatus146::Baking &&
            restored.regions.size() == 6 &&
            restored.active_agent_id == "humanoid",
        "round-trip state fields");

  const auto malformed = [&restored](const std::string& bad,
                                     const char* needle,
                                     const char* what) {
    const std::string before = nb::serialize146(restored);
    const std::string error =
        nb::deserialize146(bad, &restored);
    check(contains(error, needle), what);
    check(nb::serialize146(restored) == before,
          "malformed leaves target byte-identical");
  };
  const auto replaced = [&text](const char* from,
                                const char* to) {
    std::string bad = text;
    const std::size_t at = bad.find(from);
    bad.replace(at, std::string(from).size(), to);
    return bad;
  };
  malformed(replaced("weftforge-navbake146 1",
                     "weftforge-navbake146 2"),
            "MalformedText:header", "bad header");
  malformed(replaced("cell_size=0.5", "cell_size=x"),
            "MalformedText:settings_line",
            "bad settings number");
  malformed(replaced("tile_size_cells=32",
                     "tile_size_cells=4"),
            "TileSizeOutOfRange", "serialized bad tile");
  malformed(replaced("areas count=3", "areas count=4"),
            "MalformedText", "area count mismatch");
  malformed(replaced("regions count=6", "regions count=5"),
            "MalformedText", "region count mismatch");
  malformed(replaced("kind=walkable", "kind=hovering"),
            "AreaKindUnknown", "unknown area kind");
  malformed(replaced("cost=1", "cost=0.5"),
            "AreaCostOutOfRange", "serialized bad cost");
  malformed(replaced("has_geometry=1", "has_geometry=2"),
            "MalformedText:region_line",
            "bad has_geometry flag");
  malformed(replaced("connected=1", "connected=2"),
            "MalformedText:region_line", "bad connected flag");
  malformed(replaced("active_agent=humanoid",
                     "active_agent=ghost"),
            "AgentMissing", "serialized missing active agent");
  malformed(replaced("status=baking", "status=cooking"),
            "BakeStatusUnknown", "unknown job status");
  malformed(replaced("simulated_preview_only=1",
                     "simulated_preview_only=0"),
            "SimulatedPreviewOnlyRequired",
            "simulated flag required");
  malformed(replaced("progress_permille=420",
                     "progress_permille=1000"),
            "JobStateInconsistent",
            "baking at 1000 inconsistent");
  malformed(text.substr(0, text.size() - 4),
            "MalformedText:end_line", "missing end");
  malformed(text + "extra\n", "MalformedText:trailing",
            "trailing lines refused");
  malformed("", "MalformedText:header", "empty text");
  check(contains(nb::deserialize146(text, nullptr),
                 "NullTarget"),
        "deserialize null refused");

  // Duplicate ids inside serialized text refuse by
  // name through whole-state validation.
  malformed(replaced("region id=mud_field", "region id=plaza"),
            "DuplicateRegion", "serialized duplicate region");
  malformed(replaced("agent id=vehicle", "agent id=humanoid"),
            "DuplicateAgent", "serialized duplicate agent");
}

// ---- Headless frames -----------------------------
// The real Navmesh Bake panel (draw_navmesh_bake)
// with the navbake section inside, CPU-rasterized.
// EditorApp::frame needs an RHI device, so this is
// the real panel window, not a captured whole
// EditorApp frame.
std::vector<std::uint8_t> rasterize(
    const std::uint8_t* atlas_rgba, int atlas_w, int atlas_h,
    const th::Color& bg, int width, int height) {
  std::vector<std::uint8_t> image(
      static_cast<std::size_t>(width) *
          static_cast<std::size_t>(height) * 4,
      255);
  for (std::size_t i = 0; i + 3 < image.size(); i += 4) {
    image[i] = bg.r;
    image[i + 1] = bg.g;
    image[i + 2] = bg.b;
    image[i + 3] = 255;
  }
  const ImDrawData* draw = ImGui::GetDrawData();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "raster draw data present");
  if (draw == nullptr) return image;
  for (int list_index = 0; list_index < draw->CmdListsCount;
       ++list_index) {
    const ImDrawList* list = draw->CmdLists[list_index];
    for (const ImDrawCmd& cmd : list->CmdBuffer) {
      const int clip_x0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.x)));
      const int clip_y0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.y)));
      const int clip_x1 = std::min(
          width, static_cast<int>(std::ceil(cmd.ClipRect.z)));
      const int clip_y1 = std::min(
          height, static_cast<int>(std::ceil(cmd.ClipRect.w)));
      for (unsigned int e = 0; e + 2 < cmd.ElemCount; e += 3) {
        const ImDrawVert& a =
            list->VtxBuffer[list->IdxBuffer[cmd.IdxOffset + e]];
        const ImDrawVert& b = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 1]];
        const ImDrawVert& c = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 2]];
        const float area = (b.pos.x - a.pos.x) *
                               (c.pos.y - a.pos.y) -
                           (b.pos.y - a.pos.y) *
                               (c.pos.x - a.pos.x);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(
            clip_x0,
            static_cast<int>(std::floor(std::min(
                a.pos.x, std::min(b.pos.x, c.pos.x)))));
        const int x1 = std::min(
            clip_x1,
            static_cast<int>(std::ceil(std::max(
                a.pos.x, std::max(b.pos.x, c.pos.x)))));
        const int y0 = std::max(
            clip_y0,
            static_cast<int>(std::floor(std::min(
                a.pos.y, std::min(b.pos.y, c.pos.y)))));
        const int y1 = std::min(
            clip_y1,
            static_cast<int>(std::ceil(std::max(
                a.pos.y, std::max(b.pos.y, c.pos.y)))));
        for (int y = y0; y < y1; ++y) {
          for (int x = x0; x < x1; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            const float w0 = ((b.pos.x - px) * (c.pos.y - py) -
                              (b.pos.y - py) * (c.pos.x - px)) /
                             area;
            const float w1 = ((c.pos.x - px) * (a.pos.y - py) -
                              (c.pos.y - py) * (a.pos.x - px)) /
                             area;
            const float w2 = 1.0f - w0 - w1;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            const float u = w0 * a.uv.x + w1 * b.uv.x +
                            w2 * c.uv.x;
            const float v = w0 * a.uv.y + w1 * b.uv.y +
                            w2 * c.uv.y;
            const int tx = std::clamp(
                static_cast<int>(u * static_cast<float>(atlas_w)),
                0, atlas_w - 1);
            const int ty = std::clamp(
                static_cast<int>(v * static_cast<float>(atlas_h)),
                0, atlas_h - 1);
            const std::size_t texel =
                (static_cast<std::size_t>(ty) *
                     static_cast<std::size_t>(atlas_w) +
                 static_cast<std::size_t>(tx)) *
                4;
            const ImDrawVert* verts[3] = {&a, &b, &c};
            const float weights[3] = {w0, w1, w2};
            float src[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            for (int k = 0; k < 3; ++k) {
              const std::uint32_t col = verts[k]->col;
              src[0] += weights[k] *
                        static_cast<float>(col & 0xffu);
              src[1] += weights[k] *
                        static_cast<float>((col >> 8) & 0xffu);
              src[2] += weights[k] *
                        static_cast<float>((col >> 16) & 0xffu);
              src[3] += weights[k] *
                        static_cast<float>((col >> 24) & 0xffu);
            }
            const float alpha =
                (src[3] / 255.0f) *
                (static_cast<float>(atlas_rgba[texel + 3]) /
                 255.0f);
            if (alpha <= 0.0f) continue;
            const std::size_t pixel =
                (static_cast<std::size_t>(y) *
                     static_cast<std::size_t>(width) +
                 static_cast<std::size_t>(x)) *
                4;
            for (int ch = 0; ch < 3; ++ch) {
              const float tex = static_cast<float>(
                  atlas_rgba[texel + static_cast<std::size_t>(ch)]);
              const float shaded = src[ch] * tex / 255.0f;
              const float dst =
                  static_cast<float>(image[pixel + ch]);
              image[pixel + ch] = static_cast<std::uint8_t>(
                  std::clamp(shaded * alpha + dst * (1.0f - alpha),
                             0.0f, 255.0f));
            }
            image[pixel + 3] = 255;
          }
        }
      }
    }
  }
  return image;
}

std::size_t count_non_clear(const std::vector<std::uint8_t>& img,
                            const th::Color& bg) {
  std::size_t count = 0;
  for (std::size_t i = 0; i + 3 < img.size(); i += 4)
    if (img[i] != bg.r || img[i + 1] != bg.g ||
        img[i + 2] != bg.b)
      ++count;
  return count;
}

bool png_sig_ok(const std::vector<std::uint8_t>& png) {
  const std::uint8_t sig[8] = {137, 80, 78, 71,
                               13,  10, 26, 10};
  if (png.size() < 24) return false;
  for (int i = 0; i < 8; ++i)
    if (png[static_cast<std::size_t>(i)] != sig[i])
      return false;
  return true;
}
std::uint32_t png_be32(const std::vector<std::uint8_t>& png,
                       std::size_t at) {
  return (static_cast<std::uint32_t>(png[at]) << 24) |
         (static_cast<std::uint32_t>(png[at + 1]) << 16) |
         (static_cast<std::uint32_t>(png[at + 2]) << 8) |
         png[at + 3];
}

void write_evidence_png(const std::string& dir,
                        const char* name,
                        const std::vector<std::uint8_t>& image,
                        int width, int height) {
  std::filesystem::create_directories(dir);
  const std::string path = dir + "/" + name;
  const int written = stbi_write_png(
      path.c_str(), width, height, 4, image.data(), width * 4);
  check(written != 0, "evidence png written");
  std::ifstream in(path, std::ios::binary);
  std::vector<std::uint8_t> png(
      (std::istreambuf_iterator<char>(in)),
      std::istreambuf_iterator<char>());
  check(png_sig_ok(png), "evidence png signature");
  check(png_be32(png, 16) == static_cast<std::uint32_t>(width) &&
            png_be32(png, 20) ==
                static_cast<std::uint32_t>(height),
        "evidence png IHDR dimensions");
  check(png.size() > 5000, "evidence png size sane");
  std::printf("EVIDENCE png=%s bytes=%zu canvas=%dx%d\n",
              path.c_str(), png.size(), width, height);
}


nav63::NavmeshPanel sample_navmesh() {
  nav63::NavmeshPanel panel;
  nav63::Area ground;
  ground.id = "ground";
  ground.area_id = 1;
  ground.cost = 1.0f;
  ground.flags = nav63::AreaFlagWalkable;
  panel.areas.push_back(ground);
  nav63::Area mud;
  mud.id = "mud";
  mud.area_id = 2;
  mud.cost = 3.0f;
  mud.flags = nav63::AreaFlagWalkable;
  panel.areas.push_back(mud);
  nav63::OffMeshLink link;
  link.id = "link_a";
  link.start = nav63::Point3{0.0f, 0.0f, 0.0f};
  link.end = nav63::Point3{10.0f, 0.0f, 0.0f};
  link.start_area_id = "ground";
  link.end_area_id = "mud";
  link.bidirectional = true;
  link.radius = 0.5f;
  panel.links.push_back(link);
  check(nav63::validate_panel(panel).empty(),
        "frame navmesh validates");
  return panel;
}

struct Frame146 {
  p84::NavmeshState state;
  nav63::NavmeshPanel panel;
  p84::NavmeshResult result;
};

void render_frame146(Frame146& frame, UiContext& ui,
                     int width, int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p84::draw_navmesh_bake(
      "Navmesh Bake###navmesh", &frame.state, &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "navmesh panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 1400;
  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font =
        ui.font_pixels(font_w, font_h);
    check(font != nullptr && font_w > 0,
          "frame font pixels");
    const th::Color bg = th::gray(18);
    const std::vector<std::uint8_t> image = rasterize(
        font, static_cast<int>(font_w),
        static_cast<int>(font_h), bg, width, height);
    check(count_non_clear(image, bg) > 30000, "frame ink");
    write_evidence_png(dir, name, image, width, height);
    return image;
  };

  Frame146 frame;
  frame.panel = sample_navmesh();
  frame.state.selected_area = "ground";
  frame.state.selected_link = "link_a";
  nb::State146& preview = frame.state.navbake146;
  check(nb::load_demo146(&preview).empty(),
        "frame load authored demo");
  preview.last_status =
      "loaded authored demo (3 area types, 2 agents, "
      "6 regions, nothing imported, nothing baked)";
  preview.last_error =
      "Navbake146BakeQueueBlocked:region=unsurveyed";
  render_frame146(frame, ui, width, height);
  const nb::Probe146& probe =
      frame.result.navbake146_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.areas_shown == 2 &&
            frame.result.links_shown == 1 &&
            !frame.result.registered && !frame.result.baked &&
            probe.area_count == 3 &&
            probe.agent_count == 2 &&
            probe.region_count == 6 &&
            probe.reachable_count == 2 &&
            probe.too_steep_count == 1 &&
            probe.unreachable_count == 1 &&
            probe.withheld_count == 1 &&
            probe.active_agent_id == "humanoid" &&
            probe.rows.size() == 6 &&
            probe.area_rows.size() == 3 &&
            probe.job_status == "idle" &&
            probe.simulated_preview_only,
        "navbake section inside navmesh panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "real_navmesh_bake=NOT_DONE") &&
            contains(probe.footer, "pathfinding=NOT_DONE") &&
            contains(probe.footer,
                     "simulated_preview_only=true") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber");
  const std::vector<std::uint8_t> en_image =
      capture("navbake146_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en navmesh panel rasterized");
  std::printf("EVIDENCE en footer=%s\n",
              probe.footer.c_str());

  // Author the unsurveyed geometry, then queue /
  // start / advance the simulated preview to
  // 42.0%: the progress bar and ETA estimate stand
  // in frame, sibling coverage rows still read.
  check(nb::set_region_geometry146(&preview, "unsurveyed",
                                   true, -16.0, 24.0, 32.0,
                                   16.0)
            .empty(),
        "frame author unsurveyed geometry");
  check(nb::queue_bake_preview146(&preview).empty() &&
            nb::start_bake_preview146(&preview).empty() &&
            nb::advance_bake_preview146(&preview, 420, 37.8)
                .empty(),
        "frame bake preview to 42 percent");
  preview.last_error.clear();
  preview.last_status =
      "bake preview baking (simulated only; real "
      "navmesh bake NOT_DONE)";
  render_frame146(frame, ui, width, height);
  check(probe.drawn && probe.job_status == "baking" &&
            probe.progress_permille == 420 &&
            near(probe.eta_s, 52.2) &&
            probe.withheld_count == 0 &&
            probe.reachable_count == 3 &&
            probe.rows.size() == 6 &&
            contains(probe.rows[2].status, "TooSteep") &&
            contains(probe.rows[3].status,
                     "UnreachableDisconnected") &&
            probe.rows[0].status == "ok",
        "baking preview stands in frame, rows read");
  (void)capture("navbake146_en_baking.png");

  // Null targets refused by name (legacy paths).
  p84::NavmeshResult null_result = p84::draw_navmesh_bake(
      "Navmesh Bake###navmesh", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "navmesh null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance146-20261227";
  test_verdict_and_coverage();
  test_bake_state_machine();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor146 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
