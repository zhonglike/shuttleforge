// One-hundred-forty-fifth cut B group: lightmap
// density / bake-progress preview data layer
// (editor_lightbake145.h), mounted as a section of
// the existing Lighting panel (panels78
// draw_lighting over lighting59) below the cascade
// split preview. Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - density rows: allocated texels, effective
//     density texel/m, ratio against target,
//     required UV fraction and recommended tier,
//     too-low / too-high / no-UV / degenerate
//     objects named with withheld values never
//     faked, overfull pages named;
//   - simulated bake preview state machine:
//     idle / queued / baking / paused / done /
//     failed / cancelled, progress percent, ETA
//     estimate or withheld, cancel / retry,
//     simulated_preview_only, queue blocked by
//     no-UV objects, structural edits refused
//     while a preview job is active;
//   - transactional edits (add / remove page and
//     object, set tier / UV / world area / target
//     density, move page, thresholds, estimated
//     total, demo, clear) with named refusals
//     byte-identical;
//   - strict serialization round-trip and named
//     malformed-text refusals;
//   - headless Lighting panel frames (the real
//     draw_lighting with the lightbake section
//     inside) CPU-rasterized to PNG evidence.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: real lightmap bake NOT_DONE, real
// lighting solve NOT_DONE, packing solver
// NOT_DONE, mesh import NOT_DONE, persistence
// NOT_DONE; real window / real click / GPU
// NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor145.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance145-20261227).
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
#include "weftforge/editor/editor_lightbake145.h"
#include "weftforge/editor/editor_panels78.h"
#include "weftforge/editor/editor_recent118.h"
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

namespace lb = wf::editor::lightbake145;
namespace lit59 = wf::editor::lighting59;
namespace p78 = wf::editor::panels78;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

lb::Page145 page(const char* id, int tier_px) {
  lb::Page145 entry;
  entry.id = id;
  entry.tier_px = tier_px;
  return entry;
}

lb::Object145 object(const char* id, const char* page_id,
                     bool has_uv, double uv_area,
                     double world_area, double target,
                     int tier_px) {
  lb::Object145 entry;
  entry.id = id;
  entry.page_id = page_id;
  entry.has_uv = has_uv;
  entry.uv_area = uv_area;
  entry.world_area_m2 = world_area;
  entry.target_density = target;
  entry.tier_px = tier_px;
  return entry;
}

const lb::ObjectRow145* row_of(
    const std::vector<lb::ObjectRow145>& rows,
    const char* id) {
  for (const lb::ObjectRow145& row : rows)
    if (row.object_id == id) return &row;
  return nullptr;
}

void refused_edit(lb::State145& state,
                  const std::string& error,
                  const char* needle, const char* what,
                  const std::string& before) {
  check(contains(error, needle), what);
  check(lb::serialize145(state) == before,
        "refusal leaves state byte-identical");
}

void test_verdict_and_density() {
  check(!lb::kRealWindowVerified &&
            !lb::kRealClickVerified && !lb::kGpuVerified &&
            !lb::kRegisteredAsPanel &&
            lb::kEmbeddedInLightingPanel &&
            lb::kEditorAppMounted && !lb::kRealBakeDone &&
            !lb::kLightingSolveDone &&
            !lb::kPackingSolverDone &&
            !lb::kMeshImportDone && !lb::kPersistenceDone &&
            lb::kSimulatedPreviewOnly &&
            lb::kAppPanelCount145 == 68 &&
            !lb::kA3Authorized && !lb::kBeyondUeClaimed,
        "145 verdict flags");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  const c112::AppCodepoints112 codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114 &&
            codepoints.merge_codepoints.size() == 359,
        "CJK atlas merge 359 ripple zero");
  check(contains(lb::claim_real_bake145(),
                 "RealBakeNotDone"),
        "real bake claim refused by name");
  check(contains(lb::claim_lighting_solve145(),
                 "LightingSolveNotDone"),
        "lighting solve claim refused by name");
  check(contains(lb::claim_real_gpu145(),
                 "RealGpuNotVerified"),
        "real GPU claim refused by name");
  check(lb::is_valid_tier145(32) &&
            lb::is_valid_tier145(4096) &&
            !lb::is_valid_tier145(100) &&
            !lb::is_valid_tier145(0),
        "resolution tiers named set");
  check(lb::recommended_tier145(1.0) == 32 &&
            lb::recommended_tier145(512.0) == 512 &&
            lb::recommended_tier145(513.0) == 1024 &&
            lb::recommended_tier145(4096.0) == 4096 &&
            lb::recommended_tier145(4097.0) == -1 &&
            lb::recommended_tier145(-1.0) == -1,
        "recommended tier ladder");

  lb::State145 state;
  check(lb::load_demo145(&state).empty(), "load demo");
  check(lb::validate_state145(state).empty(),
        "demo validates");
  check(state.pages.size() == 2 &&
            state.objects.size() == 5,
        "demo pages and objects");
  const std::vector<lb::ObjectRow145> rows =
      lb::object_rows145(state);
  check(rows.size() == 5, "five density rows");
  const lb::ObjectRow145* floor_row =
      row_of(rows, "floor_main");
  check(floor_row != nullptr &&
            near(floor_row->allocated_texels, 262144.0) &&
            near(floor_row->effective_density, 128.0) &&
            near(floor_row->density_ratio, 1.0) &&
            near(floor_row->required_texels, 262144.0) &&
            near(floor_row->required_uv_fraction, 0.25) &&
            near(floor_row->required_side_px, 512.0) &&
            floor_row->recommended_tier_px == 512 &&
            floor_row->status == "ok",
        "floor_main exact density row");
  const lb::ObjectRow145* wall_row =
      row_of(rows, "wall_north");
  check(wall_row != nullptr && wall_row->too_low &&
            near(wall_row->effective_density, 64.0) &&
            near(wall_row->density_ratio, 0.5) &&
            wall_row->recommended_tier_px == 512 &&
            wall_row->tier_below_recommended &&
            contains(wall_row->status, "DensityTooLow"),
        "wall_north too low named");
  const lb::ObjectRow145* crate_row =
      row_of(rows, "crate_small");
  check(crate_row != nullptr && crate_row->too_high &&
            near(crate_row->effective_density, 256.0) &&
            near(crate_row->density_ratio, 2.0) &&
            contains(crate_row->status, "DensityTooHigh"),
        "crate_small too high named");
  const lb::ObjectRow145* roof_row =
      row_of(rows, "roof_panel");
  check(roof_row != nullptr &&
            near(roof_row->effective_density, 64.0) &&
            near(roof_row->density_ratio, 1.0) &&
            roof_row->status == "ok",
        "roof_panel exact density row");
  const lb::ObjectRow145* prop_row =
      row_of(rows, "prop_no_uv");
  check(prop_row != nullptr && prop_row->no_uv &&
            prop_row->allocated_texels == -1.0 &&
            prop_row->effective_density == -1.0 &&
            prop_row->density_ratio == -1.0 &&
            near(prop_row->required_texels, 8192.0) &&
            prop_row->recommended_tier_px == 128 &&
            contains(prop_row->status, "NoUv"),
        "prop_no_uv withheld not faked");
  const std::vector<lb::PageRow145> page_rows =
      lb::page_rows145(state);
  check(page_rows.size() == 2 &&
            near(page_rows[0].uv_occupancy, 0.375) &&
            near(page_rows[0].free_fraction, 0.625) &&
            page_rows[0].object_count == 3 &&
            !page_rows[0].overfull &&
            page_rows[0].status == "ok" &&
            near(page_rows[1].uv_occupancy, 0.0625),
        "page occupancy rows");
  const std::vector<std::string> blocked =
      lb::blocked_objects145(state);
  check(blocked.size() == 1 &&
            blocked[0] == "prop_no_uv",
        "queue blocked list names prop_no_uv");
  check(contains(lb::describe145(state), "too_low=1") &&
            contains(lb::describe145(state), "too_high=1") &&
            contains(lb::describe145(state), "no_uv=1") &&
            contains(lb::describe145(state),
                     "simulated_preview_only=true") &&
            contains(lb::describe145(state),
                     "real_bake=NOT_DONE") &&
            contains(lb::describe145(state),
                     "lighting_solve=NOT_DONE") &&
            contains(lb::describe145(state),
                     "registry=68"),
        "describe caliber");

  // Degenerate UV / degenerate world rows are
  // named and withheld; an overfull page is named
  // on the page row and flagged on its objects.
  check(lb::add_object145(
            &state, object("deg_uv", "page_b", true, 0.0,
                           4.0, 64.0, 256))
            .empty(),
        "add degenerate uv object");
  check(lb::add_object145(
            &state, object("deg_world", "page_b", true,
                           0.25, 0.0, 64.0, 256))
            .empty(),
        "add degenerate world object");
  check(lb::add_page145(&state, page("page_full", 256))
            .empty(),
        "add overfull page");
  check(lb::add_object145(
            &state, object("big_a", "page_full", true, 0.75,
                           1.0, 64.0, 256))
            .empty(),
        "add big_a");
  check(lb::add_object145(
            &state, object("big_b", "page_full", true, 0.5,
                           1.0, 64.0, 256))
            .empty(),
        "add big_b");
  const std::vector<lb::ObjectRow145> rows2 =
      lb::object_rows145(state);
  const lb::ObjectRow145* deg_uv = row_of(rows2, "deg_uv");
  check(deg_uv != nullptr && deg_uv->degenerate_uv &&
            deg_uv->effective_density == -1.0 &&
            deg_uv->density_ratio == -1.0 &&
            contains(deg_uv->status, "DegenerateUv"),
        "degenerate uv withheld named");
  const lb::ObjectRow145* deg_world =
      row_of(rows2, "deg_world");
  check(deg_world != nullptr &&
            deg_world->degenerate_world &&
            deg_world->effective_density == -1.0 &&
            deg_world->required_texels == -1.0 &&
            deg_world->recommended_tier_px == -1 &&
            contains(deg_world->status,
                     "DegenerateWorldArea"),
        "degenerate world withheld named");
  const std::vector<lb::PageRow145> page_rows2 =
      lb::page_rows145(state);
  check(page_rows2.size() == 3 &&
            page_rows2[2].overfull &&
            near(page_rows2[2].uv_occupancy, 1.25) &&
            near(page_rows2[2].free_fraction, -0.25) &&
            contains(page_rows2[2].status, "PageOverfull"),
        "overfull page named");
  const lb::ObjectRow145* big_a = row_of(rows2, "big_a");
  check(big_a != nullptr && big_a->page_overfull,
        "object on overfull page flagged");

  // Threshold edits re-name rows: widening the
  // band clears too-low / too-high naming.
  check(lb::set_density_thresholds145(&state, 0.4, 2.5)
            .empty(),
        "widen density thresholds");
  const std::vector<lb::ObjectRow145> rows3 =
      lb::object_rows145(state);
  const lb::ObjectRow145* wall3 =
      row_of(rows3, "wall_north");
  const lb::ObjectRow145* crate3 =
      row_of(rows3, "crate_small");
  check(wall3 != nullptr && !wall3->too_low &&
            contains(wall3->status,
                     "TierBelowRecommended") &&
            crate3 != nullptr && !crate3->too_high &&
            crate3->status == "ok",
        "threshold band re-names rows");
}

void test_bake_state_machine() {
  lb::State145 state;
  check(lb::load_demo145(&state).empty(), "sm load demo");
  std::string before = lb::serialize145(state);
  refused_edit(state, lb::queue_bake_preview145(&state),
               "BakeQueueBlocked:object=prop_no_uv",
               "queue blocked by no-uv object", before);
  refused_edit(state, lb::start_bake_preview145(&state),
               "BakeTransitionRefused:from=idle",
               "start from idle refused", before);
  refused_edit(state, lb::cancel_bake_preview145(&state),
               "BakeTransitionRefused",
               "cancel from idle refused", before);
  refused_edit(state, lb::retry_bake_preview145(&state),
               "BakeTransitionRefused",
               "retry from idle refused", before);
  check(lb::job_row145(state).eta_s == -1.0 &&
            lb::job_row145(state).status == "idle" &&
            lb::job_row145(state).simulated_preview_only,
        "idle ETA withheld simulated only");

  // Author UVs for the prop, then the full happy
  // path queued -> baking -> paused -> baking ->
  // done with percent and ETA estimates.
  check(lb::set_object_uv145(&state, "prop_no_uv", true,
                             0.03125)
            .empty(),
        "author prop UVs");
  check(lb::queue_bake_preview145(&state).empty(),
        "queue preview");
  lb::JobRow145 job = lb::job_row145(state);
  check(job.status == "queued" && job.attempt == 1 &&
            near(job.percent, 0.0) &&
            near(job.eta_s, 120.0) &&
            job.blocked_object_ids.empty(),
        "queued row ETA is authored estimate");
  before = lb::serialize145(state);
  refused_edit(
      state,
      lb::add_object145(
          &state, object("late", "page_a", true, 0.1, 1.0,
                         64.0, 128)),
      "BakePreviewActive",
      "structural edit refused while queued", before);
  refused_edit(state,
               lb::advance_bake_preview145(&state, 100, 12.0),
               "BakeTransitionRefused:from=queued",
               "advance while queued refused", before);
  check(lb::start_bake_preview145(&state).empty(),
        "start preview");
  check(lb::job_row145(state).eta_s == -1.0,
        "baking ETA withheld before progress");
  check(lb::advance_bake_preview145(&state, 420, 50.4)
            .empty(),
        "advance preview 42 percent");
  job = lb::job_row145(state);
  check(job.status == "baking" &&
            job.progress_permille == 420 &&
            near(job.percent, 42.0) &&
            near(job.eta_s, 50.4 * 580.0 / 420.0, 1e-9) &&
            near(job.rate_permille_per_s, 420.0 / 50.4) &&
            job.remaining_permille == 580 &&
            contains(job.status_line,
                     "simulated_preview_only=true") &&
            contains(job.status_line,
                     "real_bake=NOT_DONE"),
        "baking row percent ETA rate");
  before = lb::serialize145(state);
  refused_edit(state,
               lb::advance_bake_preview145(&state, 0, 1.0),
               "AdvanceOutOfRange",
               "zero advance refused", before);
  refused_edit(state,
               lb::set_density_thresholds145(&state, 0.5,
                                             2.0),
               "BakePreviewActive",
               "threshold edit refused while baking",
               before);
  check(lb::pause_bake_preview145(&state).empty(),
        "pause preview");
  before = lb::serialize145(state);
  refused_edit(state,
               lb::advance_bake_preview145(&state, 10, 1.0),
               "BakeTransitionRefused:from=paused",
               "advance while paused refused", before);
  check(near(lb::job_row145(state).eta_s,
             50.4 * 580.0 / 420.0),
        "paused ETA estimate held");
  check(lb::resume_bake_preview145(&state).empty(),
        "resume preview");
  check(lb::advance_bake_preview145(&state, 580, 69.6)
            .empty(),
        "advance preview to done");
  job = lb::job_row145(state);
  check(job.status == "done" &&
            job.progress_permille == 1000 &&
            near(job.percent, 100.0) &&
            near(job.eta_s, 0.0),
        "done row percent ETA zero");
  before = lb::serialize145(state);
  refused_edit(state, lb::cancel_bake_preview145(&state),
               "BakeTransitionRefused:from=done",
               "cancel done refused", before);
  refused_edit(state, lb::queue_bake_preview145(&state),
               "BakeTransitionRefused:from=done",
               "queue done refused use retry", before);

  // Retry from done, simulate failure, retry from
  // failed, cancel while baking, retry from
  // cancelled: attempt counts every queueing.
  check(lb::retry_bake_preview145(&state).empty(),
        "retry from done");
  check(state.job.attempt == 2 &&
            state.job.progress_permille == 0 &&
            state.job.status == lb::JobStatus145::Queued,
        "retry resets progress counts attempt");
  check(lb::start_bake_preview145(&state).empty(),
        "restart preview");
  check(lb::advance_bake_preview145(&state, 100, 12.0)
            .empty(),
        "advance retry");
  before = lb::serialize145(state);
  refused_edit(state,
               lb::fail_bake_preview145(&state, "none"),
               "FailureReasonInvalid",
               "reserved failure reason refused", before);
  check(lb::fail_bake_preview145(&state,
                                 "simulated_failure")
            .empty(),
        "simulate failure");
  job = lb::job_row145(state);
  check(job.status == "failed" && job.eta_s == -1.0 &&
            contains(job.status_line,
                     "failure=simulated_failure"),
        "failed row ETA withheld reason named");
  check(lb::retry_bake_preview145(&state).empty(),
        "retry from failed");
  check(state.job.attempt == 3 &&
            state.job.failure_reason.empty(),
        "retry clears failure reason");
  check(lb::cancel_bake_preview145(&state).empty(),
        "cancel queued preview");
  check(lb::job_row145(state).status == "cancelled" &&
            lb::job_row145(state).eta_s == -1.0,
        "cancelled row ETA withheld");
  check(lb::retry_bake_preview145(&state).empty(),
        "retry from cancelled");
  check(state.job.attempt == 4, "attempt counts queues");
  check(lb::start_bake_preview145(&state).empty(),
        "start after cancel retry");
  check(lb::advance_bake_preview145(&state, 250, 30.0)
            .empty(),
        "advance after cancel retry");
  check(lb::cancel_bake_preview145(&state).empty(),
        "cancel while baking keeps progress");
  check(state.job.progress_permille == 250,
        "cancelled progress retained");

  // Empty state cannot queue; clear resets the job.
  lb::State145 empty;
  before = lb::serialize145(empty);
  refused_edit(empty, lb::queue_bake_preview145(&empty),
               "BakeQueueEmpty", "queue empty refused",
               before);
  check(lb::clear145(&state).empty(), "clear after cancel");
  check(state.pages.empty() && state.objects.empty() &&
            state.job.status == lb::JobStatus145::Idle &&
            state.job.attempt == 0,
        "clear resets pages objects job");
}

void test_edits_and_refusals() {
  lb::State145 state;
  check(lb::add_page145(&state, page("page_a", 1024))
            .empty(),
        "add page_a");
  check(lb::add_object145(
            &state, object("floor_main", "page_a", true,
                           0.25, 16.0, 128.0, 512))
            .empty(),
        "add floor_main");
  std::string before = lb::serialize145(state);
  refused_edit(state,
               lb::add_page145(&state, page("page_a", 512)),
               "DuplicatePage", "duplicate page refused",
               before);
  refused_edit(state,
               lb::add_page145(&state, page("page_b", 100)),
               "TierInvalid", "bad page tier refused",
               before);
  refused_edit(state,
               lb::add_page145(&state, page("bad id!", 512)),
               "PageIdInvalid", "bad page id refused",
               before);
  refused_edit(state, lb::remove_page145(&state, "page_a"),
               "PageInUse:page=page_a",
               "remove page in use refused", before);
  refused_edit(state, lb::remove_page145(&state, "ghost"),
               "PageMissing", "remove missing page refused",
               before);
  refused_edit(
      state,
      lb::add_object145(
          &state, object("floor_main", "page_a", true, 0.1,
                         1.0, 64.0, 128)),
      "DuplicateObject", "duplicate object refused", before);
  refused_edit(
      state,
      lb::add_object145(
          &state, object("orphan", "ghost", true, 0.1, 1.0,
                         64.0, 128)),
      "PageMissing", "object on missing page refused",
      before);
  refused_edit(
      state,
      lb::add_object145(
          &state, object("too_big_uv", "page_a", true, 1.5,
                         1.0, 64.0, 128)),
      "UvAreaOutOfRange", "uv area past page refused",
      before);
  refused_edit(
      state,
      lb::add_object145(
          &state, object("no_uv_area", "page_a", false, 0.1,
                         1.0, 64.0, 128)),
      "NoUvWithArea", "no-uv with area refused", before);
  refused_edit(
      state,
      lb::add_object145(
          &state, object("neg_world", "page_a", true, 0.1,
                         -1.0, 64.0, 128)),
      "WorldAreaOutOfRange", "negative world refused",
      before);
  refused_edit(
      state,
      lb::add_object145(
          &state, object("zero_target", "page_a", true, 0.1,
                         1.0, 0.0, 128)),
      "TargetDensityOutOfRange", "zero target refused",
      before);
  refused_edit(
      state,
      lb::add_object145(
          &state, object("bad_tier", "page_a", true, 0.1,
                         1.0, 64.0, 999)),
      "TierInvalid", "bad object tier refused", before);
  refused_edit(
      state,
      lb::add_object145(
          &state,
          object("nan_uv", "page_a", true,
                 std::numeric_limits<double>::quiet_NaN(),
                 1.0, 64.0, 128)),
      "UvAreaOutOfRange", "NaN uv refused", before);
  refused_edit(state,
               lb::remove_object145(&state, "ghost"),
               "ObjectMissing",
               "remove missing object refused", before);
  refused_edit(state,
               lb::set_object_uv145(&state, "ghost", true,
                                    0.1),
               "ObjectMissing", "edit missing object refused",
               before);
  refused_edit(state,
               lb::set_page_tier145(&state, "page_a", 100),
               "TierInvalid", "set bad page tier refused",
               before);
  refused_edit(state,
               lb::set_density_thresholds145(&state, 0.9,
                                             0.85),
               "DensityHighRatioOutOfRange",
               "inverted thresholds refused", before);
  refused_edit(state,
               lb::set_density_thresholds145(&state, 0.05,
                                             2.0),
               "DensityLowRatioOutOfRange",
               "low threshold floor refused", before);
  refused_edit(state,
               lb::set_estimated_total145(&state, 0.0),
               "EstimatedTotalOutOfRange",
               "zero estimated total refused", before);
  refused_edit(state,
               lb::move_object_to_page145(&state,
                                          "floor_main",
                                          "ghost"),
               "PageMissing", "move to missing page refused",
               before);
  check(contains(lb::add_page145(nullptr, page("p", 512)),
                 "NullTarget"),
        "null add page refused");
  check(contains(lb::queue_bake_preview145(nullptr),
                 "NullTarget"),
        "null queue refused");
  check(contains(lb::load_demo145(nullptr), "NullTarget"),
        "null load demo refused");

  // Valid edits land and re-derive rows.
  check(lb::add_page145(&state, page("page_b", 512))
            .empty(),
        "add page_b");
  check(lb::move_object_to_page145(&state, "floor_main",
                                   "page_b")
            .empty(),
        "move floor to page_b");
  std::vector<lb::ObjectRow145> rows =
      lb::object_rows145(state);
  check(rows.size() == 1 &&
            near(rows[0].effective_density, 64.0) &&
            rows[0].too_low,
        "moved object density re-derived");
  check(lb::set_page_tier145(&state, "page_b", 1024)
            .empty(),
        "raise page_b tier");
  rows = lb::object_rows145(state);
  check(near(rows[0].effective_density, 128.0) &&
            rows[0].status == "ok",
        "page tier edit re-derives density");
  check(lb::set_object_target_density145(&state,
                                         "floor_main",
                                         256.0)
            .empty(),
        "raise target density");
  rows = lb::object_rows145(state);
  check(near(rows[0].density_ratio, 0.5) &&
            rows[0].too_low &&
            rows[0].recommended_tier_px == 1024,
        "target edit re-derives ratio and tier");
  check(lb::set_object_world_area145(&state, "floor_main",
                                     4.0)
            .empty(),
        "shrink world area");
  rows = lb::object_rows145(state);
  check(near(rows[0].effective_density, 256.0) &&
            near(rows[0].density_ratio, 1.0),
        "world edit re-derives density");
  check(lb::set_object_tier145(&state, "floor_main", 512)
            .empty(),
        "set object tier");
  check(lb::set_estimated_total145(&state, 240.0).empty(),
        "set estimated total");
  check(lb::remove_object145(&state, "floor_main").empty(),
        "remove object");
  check(lb::remove_page145(&state, "page_a").empty() &&
            lb::remove_page145(&state, "page_b").empty(),
        "remove emptied pages");
  check(state.pages.empty() && state.objects.empty(),
        "edits land empty state");

  // Capacity refusal by name.
  lb::State145 full;
  for (std::size_t i = 0; i < lb::kMaxPages145; ++i) {
    lb::Page145 entry;
    entry.id = "page_" + std::to_string(i);
    entry.tier_px = 256;
    check(lb::add_page145(&full, entry).empty(),
          "fill page capacity");
  }
  before = lb::serialize145(full);
  refused_edit(full,
               lb::add_page145(&full, page("page_over", 256)),
               "TooManyPages", "page capacity refused",
               before);
}

void test_serialization() {
  lb::State145 state;
  check(lb::load_demo145(&state).empty(), "ser load demo");
  check(lb::set_object_uv145(&state, "prop_no_uv", true,
                             0.03125)
            .empty(),
        "ser author prop UVs");
  check(lb::queue_bake_preview145(&state).empty() &&
            lb::start_bake_preview145(&state).empty() &&
            lb::advance_bake_preview145(&state, 420, 50.4)
                .empty(),
        "ser baking state");
  const std::string text = lb::serialize145(state);
  check(contains(text, "weftforge-lightbake145 1") &&
            contains(text, "simulated_preview_only=1") &&
            contains(text, "status=baking") &&
            contains(text, "progress_permille=420"),
        "serialized form carries simulated flag");
  lb::State145 restored;
  check(lb::deserialize145(text, &restored).empty(),
        "deserialize round-trip");
  check(lb::serialize145(restored) == text,
        "round-trip byte-identical");
  check(restored.job.status == lb::JobStatus145::Baking &&
            restored.objects.size() == 5,
        "round-trip state fields");

  const auto malformed = [&restored](const std::string& bad,
                                     const char* needle,
                                     const char* what) {
    const std::string before = lb::serialize145(restored);
    const std::string error =
        lb::deserialize145(bad, &restored);
    check(contains(error, needle), what);
    check(lb::serialize145(restored) == before,
          "malformed leaves target byte-identical");
  };
  std::string bad = text;
  bad.replace(0, 22, "weftforge-lightbake145 2");
  malformed(bad, "MalformedText:header", "bad header");
  bad = text;
  bad.replace(bad.find("low="), 4, "low=x");
  malformed(bad, "MalformedText:settings_line",
            "bad settings number");
  bad = text;
  bad.replace(bad.find("pages count=2"), 13,
              "pages count=3");
  malformed(bad, "MalformedText", "page count mismatch");
  bad = text;
  bad.replace(bad.find("objects count=5"), 15,
              "objects count=4");
  malformed(bad, "MalformedText", "object count mismatch");
  bad = text;
  bad.replace(bad.find("tier=1024"), 9, "tier=100");
  malformed(bad, "TierInvalid", "serialized bad tier");
  bad = text;
  bad.replace(bad.find("has_uv=1"), 8, "has_uv=2");
  malformed(bad, "MalformedText:object_line",
            "bad has_uv flag");
  bad = text;
  bad.replace(bad.find("status=baking"), 13,
              "status=cooking");
  malformed(bad, "BakeStatusUnknown", "unknown job status");
  bad = text;
  bad.replace(bad.find("simulated_preview_only=1"), 24,
              "simulated_preview_only=0");
  malformed(bad, "SimulatedPreviewOnlyRequired",
            "simulated flag required");
  bad = text;
  bad.replace(bad.find("progress_permille=420"), 21,
              "progress_permille=1000");
  malformed(bad, "JobStateInconsistent",
            "baking at 1000 inconsistent");
  bad = text.substr(0, text.size() - 4);
  malformed(bad, "MalformedText:end_line", "missing end");
  malformed(text + "extra\n", "MalformedText:trailing",
            "trailing lines refused");
  malformed("", "MalformedText:header", "empty text");
  check(contains(lb::deserialize145(text, nullptr),
                 "NullTarget"),
        "deserialize null refused");

  // Duplicate ids inside serialized text refuse by
  // name through whole-state validation.
  bad = text;
  const std::size_t at = bad.find("object id=wall_north");
  bad.replace(at, 20, "object id=floor_main");
  malformed(bad, "DuplicateObject",
            "serialized duplicate object");
}

// ---- Headless frames -----------------------------
// The real Lighting panel (draw_lighting) with the
// lightbake section inside, CPU-rasterized.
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



lit59::LightingPanel sample_lighting() {
  lit59::LightingPanel panel;
  lit59::Light sun;
  sun.id = "sun";
  sun.kind = lit59::LightKind::Directional;
  sun.intensity = 3.0;
  sun.cast_shadow = true;
  sun.direction[0] = 0.5;
  sun.direction[1] = -1.0;
  sun.direction[2] = 0.25;
  panel.lights.push_back(sun);
  lit59::Light lamp;
  lamp.id = "lamp";
  lamp.kind = lit59::LightKind::Point;
  lamp.intensity = 40.0;
  lamp.range = 12.0;
  lamp.position[1] = 2.5;
  panel.lights.push_back(lamp);
  lit59::Light spot;
  spot.id = "spot";
  spot.kind = lit59::LightKind::Spot;
  spot.intensity = 80.0;
  spot.range = 20.0;
  spot.inner_cone_deg = 15.0;
  spot.outer_cone_deg = 30.0;
  panel.lights.push_back(spot);
  check(lit59::validate_panel(panel).empty(),
        "frame lighting validates");
  return panel;
}

struct Frame145 {
  p78::LightingState state;
  lit59::LightingPanel panel;
  p78::LightingResult result;
};

void render_frame145(Frame145& frame, UiContext& ui,
                     int width, int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p78::draw_lighting(
      "Lighting###lighting", &frame.state, &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "lighting panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 1440;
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

  Frame145 frame;
  frame.panel = sample_lighting();
  frame.state.selected_id = "spot";
  lb::State145& preview = frame.state.lightbake145;
  check(lb::load_demo145(&preview).empty(),
        "frame load authored demo");
  preview.last_status =
      "loaded authored demo (2 pages, 5 objects, "
      "nothing imported, nothing baked)";
  preview.last_error =
      "Lightbake145BakeQueueBlocked:object=prop_no_uv";
  render_frame145(frame, ui, width, height);
  const lb::Probe145& probe =
      frame.result.lightbake145_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.draw.rows_shown == 3 &&
            probe.page_count == 2 &&
            probe.object_count == 5 &&
            probe.too_low_count == 1 &&
            probe.too_high_count == 1 &&
            probe.no_uv_count == 1 &&
            probe.rows.size() == 5 &&
            probe.page_rows.size() == 2 &&
            probe.job_status == "idle" &&
            probe.simulated_preview_only,
        "lightbake section inside lighting panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer, "real_bake=NOT_DONE") &&
            contains(probe.footer,
                     "lighting_solve=NOT_DONE") &&
            contains(probe.footer,
                     "simulated_preview_only=true") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber");
  const std::vector<std::uint8_t> en_image =
      capture("lightbake145_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en lighting panel rasterized");
  std::printf("EVIDENCE en footer=%s\n",
              probe.footer.c_str());

  // Author the prop UVs, then queue / start /
  // advance the simulated preview to 42.0%: the
  // progress bar and ETA estimate stand in frame,
  // sibling density rows still read.
  check(lb::set_object_uv145(&preview, "prop_no_uv", true,
                             0.03125)
            .empty(),
        "frame author prop UVs");
  check(lb::queue_bake_preview145(&preview).empty() &&
            lb::start_bake_preview145(&preview).empty() &&
            lb::advance_bake_preview145(&preview, 420, 50.4)
                .empty(),
        "frame bake preview to 42 percent");
  preview.last_error.clear();
  preview.last_status =
      "bake preview baking (simulated only; real "
      "bake NOT_DONE)";
  render_frame145(frame, ui, width, height);
  check(probe.drawn && probe.job_status == "baking" &&
            probe.progress_permille == 420 &&
            near(probe.eta_s, 50.4 * 580.0 / 420.0) &&
            probe.no_uv_count == 0 &&
            probe.rows.size() == 5 &&
            contains(probe.rows[1].status,
                     "DensityTooLow") &&
            probe.rows[0].status == "ok",
        "baking preview stands in frame, rows read");
  (void)capture("lightbake145_en_baking.png");

  // Null targets refused by name (legacy paths).
  p78::LightingResult null_result = p78::draw_lighting(
      "Lighting###lighting", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "lighting null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance145-20261227";
  test_verdict_and_density();
  test_bake_state_machine();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor145 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
