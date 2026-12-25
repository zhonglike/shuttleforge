// M8-M11 advance thirty-second-cut tests (2026-12-26):
// M9 rotating camera_fresh_rerender spot-check at
// rotation_index=3 closing the four-class rotation
// (tight_2p5m pinned, VBV bound 3360000 > cap
// 3000000, guarantees_window_cap=false written out
// and dual-checked against bound + dry summary;
// advance26 measured observation replayed
// explicitly real_encode=false -- window 2677960,
// PSNR 37.87, complexity mean 3.3811 / peak 4.2077
// -- the real ffmpeg encode runs in the demo;
// fresh vs derived+not_fresh disclosure modes may
// not mix, legacy red 3031632 retained, measured
// misses are held=false verdicts), M10
// multi-localized audit JSON x batch index
// cross-check (advance31 audit + advance28/29
// cross-check link, full chain overload, forged
// JSON/index/struct fields refuse by name with no
// rows), AICL nav+detail merged sequence with
// named prune/collapse/expand detail events
// (Enter collapse + re-expand + heal poll prune,
// expected events exact, expansion-diff agreement,
// prune-justification verified against rows;
// AiPolicy offline, a3_online_authorized=false),
// M11 hash-chain console verify rows (five
// fixed-width segment rows prev/hash/OK, tamper
// refuses by name with no text, workers=1/4 chain,
// formal_assets_present=0). Self-contained main
// (single TU, no Catch). CPU software layer only;
// real GPU / hardware encode NOT_VERIFIED, carrier
// 0/4, template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance32.cpp -pthread -o /tmp/t32
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance32.h"

using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {

int g_checks = 0;
int g_failures = 0;

void check(bool cond, const char* expr, int line) {
  ++g_checks;
  if (!cond) {
    ++g_failures;
    std::printf("FAIL line %d: %s\n", line, expr);
  }
}
#define CHECK(cond) check(static_cast<bool>(cond), #cond, __LINE__)

bool contains(const std::string& hay, const char* needle) {
  return hay.find(needle) != std::string::npos;
}
bool any_contains(const std::vector<std::string>& lines,
                  const char* needle) {
  for (const std::string& l : lines)
    if (contains(l, needle)) return true;
  return false;
}
std::vector<std::string> split_lines(const std::string& s) {
  std::vector<std::string> out;
  std::size_t pos = 0;
  while (pos < s.size()) {
    const std::size_t nl = s.find('\n', pos);
    if (nl == std::string::npos) {
      out.push_back(s.substr(pos));
      break;
    }
    out.push_back(s.substr(pos, nl - pos));
    pos = nl + 1;
  }
  return out;
}
struct TempDir {
  fs::path dir;
  explicit TempDir(const std::string& name) {
    dir = fs::temp_directory_path() / name;
    std::error_code ec;
    fs::remove_all(dir, ec);
  }
  ~TempDir() {
    std::error_code ec;
    fs::remove_all(dir, ec);
  }
};


// ---- M10 two-document tamper chain ----
DissolveDocument doc_65s() {
  DissolveDocument doc;
  auto hard = [&doc](double at, const char* shot) {
    CameraCut c;
    c.at_s = at;
    c.shot = shot;
    c.transition = CutTransition::Hard;
    doc.cuts.push_back(c);
  };
  auto dissolve = [&doc](double at, double len,
                         const char* from, const char* to) {
    CameraCut c;
    c.at_s = at;
    c.shot = to;
    c.transition = CutTransition::Dissolve;
    c.dissolve_s = len;
    doc.cuts.push_back(c);
    DissolveTrack t;
    t.from_shot = from;
    t.to_shot = to;
    t.keys = {{at, 0.0f},
              {at + len / 2, 0.4f},
              {at + len, 1.0f}};
    doc.tracks.push_back(t);
  };
  hard(0.0, "shot_a");
  dissolve(8.0, 2.0, "shot_a", "shot_b");
  hard(20.0, "shot_c");
  dissolve(30.0, 1.5, "shot_c", "shot_d");
  hard(45.0, "shot_e");
  hard(55.0, "shot_f");
  return doc;
}
AvOffsetSvgBatchItem make_item(const char* id,
                               double drift_ppm,
                               const char* label) {
  FullFilmAlignConfig cfg;
  cfg.dissolve.initial_shot = "shot_a";
  cfg.dissolve.align.refresh_hz = 60.0;
  cfg.dissolve.align.fps = 24.0;
  cfg.dissolve.align.duration_s = 65.0;
  cfg.dissolve.align.drift_ppm = drift_ppm;
  AvOffsetSvgConfig base;
  base.width = 1280;
  base.height = 480;
  base.title = std::string("audit batch ") + id;
  AvOffsetSvgBatchItem item;
  item.id = id;
  item.file_name = std::string(id) + ".svg";
  item.document =
      build_full_film_multitrack_peak_annotated_svg(
          doc_65s(), cfg, 260, base, label);
  return item;
}
std::vector<AvOffsetSvgBatchItem> chain_items() {
  return {make_item("drift_plus300", 300.0, "peak-plus300"),
          make_item("drift_minus200", -200.0,
                    "peak-minus200"),
          make_item("drift_zero", 0.0, "peak-zero"),
          make_item("drift_plus150", 150.0, "peak-plus150"),
          make_item("drift_minus75", -75.0,
                    "peak-minus75")};
}


// ---- AICL marker + keyboard nav sequence ----
AiclPanelRow panel_row(const char* id, const char* status,
                       bool error) {
  AiclPanelRow row;
  row.id = id;
  row.kind = std::string(id).rfind("pkg:", 0) == 0
                 ? AiclPanelRowKind::Package
                 : AiclPanelRowKind::Script;
  row.title = id;
  row.status = status;
  row.status_class = error ? AiclPanelStatusClass::Warn
                           : AiclPanelStatusClass::Ok;
  row.detail = error ? "failed=1" : "loaded=1/1";
  if (error) row.error = "hud.aicl:2:5 E_PARSE broken";
  return row;
}
std::vector<AiclPanelRow> healthy_rows() {
  return {panel_row("pkg:game", "ALL_LOADED", false),
          panel_row("script:hud", "AICL_HOT_RELOAD_OK",
                    false),
          panel_row("script:menu", "AICL_HOT_RELOAD_OK",
                    false)};
}
std::vector<AiclPanelRow> broken_rows() {
  return {panel_row("pkg:game", "PARTIAL", true),
          panel_row("script:hud",
                    "AICL_HOT_RELOAD_ROLLED_BACK", true),
          panel_row("script:menu", "AICL_HOT_RELOAD_OK",
                    false)};
}

AiclMarkerKeyboardNavStepInput nav_step(
    const char* label, const char* key,
    const std::vector<AiclPanelRow>& rows,
    const char* focused_before, const char* focused_after,
    const std::vector<std::string>& expanded,
    const char* marker_sequence, const char* glyph_sequence,
    const char* refusal_error = "") {
  AiclMarkerKeyboardNavStepInput in;
  in.label = label;
  in.key = key;
  in.rows = rows;
  in.selected_id = "script:hud";  // selection never moves
  in.focused_before = focused_before;
  in.focused_after = focused_after;
  in.expanded_ids = expanded;
  in.expected_expanded_ids = expanded;
  // Panel order for the expected expanded set.
  in.expected_expanded_ids.clear();
  for (const AiclPanelRow& r : rows)
    for (const std::string& id : expanded)
      if (r.id == id) in.expected_expanded_ids.push_back(id);
  in.expected_focused_id = focused_after;
  in.expected_marker_sequence = marker_sequence;
  in.expected_glyph_sequence = glyph_sequence;
  in.refusal_error = refusal_error;
  return in;
}

std::vector<AiclMarkerKeyboardNavStepInput> nav_steps() {
  AiclPanelPollDiffer differ;
  differ.poll(healthy_rows());
  const AiclPanelPollDiff broken_diff =
      differ.poll(broken_rows());
  const AiclPanelPollDiff healed_diff =
      differ.poll(healthy_rows());
  auto expansion_diff =
      [](const AiclPanelPollDiff& base,
         const std::vector<std::string>& prev,
         const std::vector<std::string>& next,
         const std::vector<std::string>& events) {
        AiclPanelExpansionDiffInput in;
        in.base = base;
        in.prev_expanded_ids = prev;
        in.next_expanded_ids = next;
        in.events = events;
        return diff_aicl_panel_expansion(in);
      };
  const std::vector<AiclPanelRow> healthy = healthy_rows();
  const std::vector<AiclPanelRow> broken = broken_rows();
  std::vector<AiclMarkerKeyboardNavStepInput> steps;
  steps.push_back(nav_step("initial-healthy", "initial",
                           healthy, "", "script:hud", {},
                           "[>][>][>]", "[>]-[>]>" "[>]-"));
  steps.push_back(nav_step("arrow-down-menu", "ArrowDown",
                           healthy, "script:hud",
                           "script:menu", {}, "[>][>][>]",
                           "[>]-[>]-[>]>"));
  steps.push_back(nav_step(
      "arrow-down-at-end", "ArrowDown", healthy,
      "script:menu", "script:menu", {}, "[>][>][>]",
      "[>]-[>]-[>]>",
      "AICL_KEY_NAV_AT_END:script:menu"));
  steps.push_back(nav_step(
      "next-error-healthy", "NextError", healthy,
      "script:menu", "script:menu", {}, "[>][>][>]",
      "[>]-[>]-[>]>",
      "AICL_KEY_NAV_NO_NEXT_ERROR:after=script:menu:"
      "errors=0"));
  steps.push_back(nav_step("arrow-up-hud", "ArrowUp", healthy,
                           "script:menu", "script:hud", {},
                           "[>][>][>]", "[>]-[>]>" "[>]-"));
  steps.push_back(nav_step("poll-broken", "poll", broken,
                           "script:hud", "script:hud", {},
                           "[>][>][>]", "[>]-[>]>" "[>]-"));
  steps.back().diff = expansion_diff(
      broken_diff, {}, {},
      {"ENTER_TOGGLE_POLL_APPLIED:rows=3:expanded=0"});
  steps.push_back(nav_step("enter-expand-hud", "Enter",
                           broken, "script:hud", "script:hud",
                           {"script:hud"}, "[>][v][>]",
                           "[>]-[v]>[>]-"));
  steps.back().diff = expansion_diff(
      broken_diff, {}, {"script:hud"},
      {"ENTER_EXPAND:script:hud:expanded=1"});
  steps.push_back(nav_step(
      "next-error-none-after-hud", "NextError", broken,
      "script:hud", "script:hud", {"script:hud"},
      "[>][v][>]", "[>]-[v]>[>]-",
      "AICL_KEY_NAV_NO_NEXT_ERROR:after=script:hud:"
      "errors=2"));
  steps.push_back(nav_step("arrow-up-game", "ArrowUp", broken,
                           "script:hud", "pkg:game",
                           {"script:hud"}, "[>][v][>]",
                           "[>]>" "[v]-[>]-"));
  steps.push_back(nav_step("enter-expand-game", "Enter",
                           broken, "pkg:game", "pkg:game",
                           {"pkg:game", "script:hud"},
                           "[v][v][>]", "[v]>[v]-[>]-"));
  steps.back().diff = expansion_diff(
      broken_diff, {"script:hud"}, {"pkg:game", "script:hud"},
      {"ENTER_EXPAND:pkg:game:expanded=2"});
  steps.push_back(nav_step(
      "arrow-up-at-start", "ArrowUp", broken, "pkg:game",
      "pkg:game", {"pkg:game", "script:hud"}, "[v][v][>]",
      "[v]>[v]-[>]-", "AICL_KEY_NAV_AT_START:pkg:game"));
  steps.push_back(nav_step("poll-healed-pruned", "poll",
                           healthy, "pkg:game", "pkg:game",
                           {}, "[>][>][>]",
                           "[>]>" "[>]-[>]-"));
  steps.back().diff = expansion_diff(
      healed_diff, {"pkg:game", "script:hud"}, {},
      {"ENTER_TOGGLE_PRUNED:pkg:game:reason=row_healed:"
       "via=poll",
       "ENTER_TOGGLE_PRUNED:script:hud:reason=row_healed:"
       "via=poll"});
  steps.push_back(nav_step(
      "enter-healthy-game", "Enter", healthy, "pkg:game",
      "pkg:game", {}, "[>][>][>]", "[>]>" "[>]-[>]-",
      "AICL_PANEL_ENTER_TOGGLE_EXPAND_HEALTHY_ROW:pkg:game:"
      "status=ALL_LOADED:class=ok"));
  return steps;
}


// ---- M11 dual text + progress stream merge ----
ImportBatchProgressReport make_stream_report(
    bool reverse_live = false, int formal = 0,
    bool extra_progress = false) {
  ImportBatchProgressReport report;
  report.formal_assets_present = formal;
  auto is_failed = [](int i) { return i == 2 || i == 5; };
  for (int i = 0; i < 8; ++i) {
    const std::string id = "item" + std::to_string(i);
    report.terminal_by_item.emplace_back(
        id, is_failed(i) ? "FAILED" : "DONE");
  }
  std::int64_t seq = 0;
  auto push = [&report, &seq](int i,
                              ImportBatchProgressKind kind,
                              const std::string& detail,
                              std::int64_t completed = -1) {
    ImportBatchProgressEvent e;
    e.sequence = ++seq;
    e.item_id = "item" + std::to_string(i);
    e.kind = kind;
    e.schedule_index = i;
    e.completed = completed;
    e.total = 8;
    e.fraction = completed < 0
                     ? -1.0
                     : static_cast<double>(completed) / 8.0;
    e.detail = detail;
    report.events.push_back(e);
  };
  for (int i = 0; i < 8; ++i)
    push(i, ImportBatchProgressKind::Queued,
         "priority=" + std::to_string(100 - i));
  std::int64_t progress = 0;
  for (int n = 0; n < 8; ++n) {
    const int i = reverse_live ? 7 - n : n;
    push(i, ImportBatchProgressKind::Started, "started");
    const char* phases[3] = {"JOB_START", "PRE_IMPORT",
                             "POST_IMPORT"};
    const int phase_count = is_failed(i) ? 1 : 3;
    for (int p = 0; p < phase_count; ++p) {
      push(i, ImportBatchProgressKind::Progress, phases[p]);
      ++progress;
    }
  }
  if (extra_progress) {
    push(0, ImportBatchProgressKind::Progress, "JOB_START");
    ++progress;
  }
  for (int i = 0; i < 8; ++i)
    push(i,
         is_failed(i) ? ImportBatchProgressKind::Failed
                      : ImportBatchProgressKind::Done,
         is_failed(i) ? "toy failure item" +
                            std::to_string(i)
                      : "ok",
         i + 1);
  report.event_kind_counts["QUEUED"] = 8;
  report.event_kind_counts["STARTED"] = 8;
  report.event_kind_counts["PROGRESS"] = progress;
  report.event_kind_counts["DONE"] = 6;
  report.event_kind_counts["FAILED"] = 2;
  return report;
}


// ---- M9 rotating beach encode ----
VbvFourCategoryDryBatchInput dry_input(const char* label) {
  VbvFourCategoryDryBatchInput in;
  in.label = label;
  in.cases =
      vbv_multi_content_regression_cases_four_categories();
  return in;
}
std::vector<VbvFourCategoryDryBatchInput> dry_inputs() {
  return {dry_input("dry-a"), dry_input("dry-b"),
          dry_input("dry-c")};
}
// Observation replay (real_encode=false): values in
// the shape of the demo's real beach_v17 encode,
// never claimed as one here.

// ---- AICL nav + error-detail merged sequence ----
std::vector<AiclNavDetailMergedStepInput> merged_steps() {
  std::vector<AiclNavDetailMergedStepInput> out;
  for (const AiclMarkerKeyboardNavStepInput& nav :
       nav_steps()) {
    AiclNavDetailMergedStepInput in;
    in.nav = nav;
    // Expected detail ids: expanded set, panel order.
    for (const AiclPanelRow& row : nav.rows)
      for (const std::string& id : nav.expanded_ids)
        if (row.id == id) in.expected_detail_ids.push_back(id);
    for (const std::string& id : in.expected_detail_ids) {
      AiclPanelErrorDetailInput d;
      d.row_id = id;
      if (id == "script:hud") {
        d.rollback_state = "ACTIVE_VERSION_KEPT";
        d.active_version = 1;
        d.script_path = "hud.aicl";
      } else {
        d.rollback_state = "NOT_APPLICABLE";
        d.active_version = -1;
      }
      in.detail_inputs.push_back(d);
    }
    out.push_back(std::move(in));
  }
  return out;
}


// ---- M9 rotating fresh encode (rotation index 3) ----
// Observation replay (real_encode=false) of the
// advance26 measured fresh encode: tight_2p5m,
// window 2677960, PSNR 37.87, complexity mean
// 3.3811 / peak 4.2077 / min 2.6028 over 239 pairs.
// The real ffmpeg encode runs in the demo, never
// claimed here.
VbvRotateFreshEncodeInput fresh_replay_input() {
  VbvRotateFreshEncodeInput in;
  VbvRotateEncodeObservation& obs = in.obs;
  obs.category = "camera_fresh_rerender";
  obs.frame_source =
      "camera_fresh_rerender_fresh_per_frame_rerender_"
      "synthetic_tri_vulkan_llvmpipe_640x360_not_derived_"
      "advance26_measured";
  obs.real_encode = false;
  obs.encoder = "observation_replay";
  obs.bitrate_bps = 2'500'000;   // tight_2p5m
  obs.maxrate_bps = 2'800'000;
  obs.bufsize_bits = 560'000;    // bound 3360000 > cap
  obs.window_cap_bps = 3'000'000;
  obs.measured_window_bps = 2'677'960;
  obs.measured_avg_bps = 2'249'614;
  obs.measured_psnr_db = 37.87;
  obs.psnr_floor_db = 30.0;
  obs.frames = 240;
  obs.width = 640;
  obs.height = 360;
  obs.fps = 24;
  obs.guarantees_window_cap = false;  // tight, never upgraded
  in.fresh_per_frame_rerender = true;
  in.complexity_mean = 3.3811;
  in.complexity_peak = 4.2077;
  in.complexity_min = 2.6028;
  in.complexity_pairs = 239;
  return in;
}

void test_m9_rotate_fresh() {
  CHECK(vbv_rotate_category(3) == "camera_fresh_rerender");
  // Rotation closes: index 4 wraps to synthetic_static.
  CHECK(vbv_rotate_category(4) == "synthetic_static");
  CHECK(kVbvRotateFreshBoundBps == 3'360'000);
  CHECK(kVbvRotateFreshBoundBps > kVbvRotateWindowCapBps);
  const VbvRotateFreshEncode r =
      run_vbv_rotate_fresh_encode(dry_inputs(),
                                  fresh_replay_input());
  CHECK(r.ok());
  if (!r.ok()) std::printf("m9 error: %s\n", r.error.c_str());
  CHECK(r.rotate.ok());
  CHECK(r.rotate.rotation_index == 3);
  CHECK(r.rotate.selected_category ==
        "camera_fresh_rerender");
  CHECK(r.rotate.dry.encode_runs == 0);
  CHECK(r.rotate.dry.render_runs == 0);
  CHECK(!r.real_encode);  // replay, explicit
  CHECK(r.rotate.encode_runs == 0);
  CHECK(r.fresh_per_frame_rerender);
  CHECK(r.profile_name == "tight_2p5m");
  CHECK(r.window_within_cap);
  CHECK(r.psnr_above_floor);
  CHECK(r.held);
  CHECK(!r.guarantees_window_cap);
  CHECK(!r.rotate.guarantees_window_cap);
  CHECK(r.vbv_bound_bps == 3'360'000);
  CHECK(r.window_cap_bps == 3'000'000);
  CHECK(r.complexity_measured);
  CHECK(r.complexity_pairs == 239);
  CHECK(r.legacy_failure_window_bps == 3'031'632);
  CHECK(!r.legacy_held);
  CHECK(r.legacy_retained);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(r.lines,
                     "M9_ROTATE_FRESH_ENCODE rotation_"
                     "index=3 selected_category="
                     "camera_fresh_rerender "
                     "profile=tight_2p5m"));
  CHECK(any_contains(r.lines, "vbv_bound_bps=3360000"));
  CHECK(any_contains(r.lines, "bound_exceeds_cap=true"));
  CHECK(any_contains(r.lines, "guarantees_window_cap=false"));
  CHECK(any_contains(r.lines,
                     "fresh_per_frame_rerender=true"));
  CHECK(any_contains(r.lines, "complexity_mean=3.3811"));
  CHECK(any_contains(r.lines, "complexity_peak=4.2077"));
  CHECK(any_contains(r.lines,
                     "reference_advance26_window_bps="
                     "2677960"));
  CHECK(any_contains(r.lines,
                     "reference_advance26_psnr_db=37.87"));
  CHECK(any_contains(r.lines, "measured_window_bps=2677960"));
  CHECK(any_contains(r.lines, "real_encode=false"));
  CHECK(any_contains(r.lines, "held=true"));
  CHECK(any_contains(r.lines,
                     "legacy_failure_window_bps=3031632"));
  CHECK(any_contains(r.lines,
                     "hardware_encode=NOT_VERIFIED"));
  // False-guarantee categories written out, never
  // upgraded (advance29 dry lines ride along).
  CHECK(any_contains(
      r.lines,
      "M9_DRY_BATCH_ROTATE_GUARANTEES "
      "category=camera_fresh_rerender "
      "guarantees_window_cap=false"));
  const VbvRotateFreshEncode again =
      run_vbv_rotate_fresh_encode(dry_inputs(),
                                  fresh_replay_input());
  CHECK((again.ok() && again.hash == r.hash &&
        again.lines == r.lines));

  // Derived mode: honest not_fresh disclosure judges
  // the same profile, fresh flag false in the line.
  VbvRotateFreshEncodeInput derived = fresh_replay_input();
  derived.fresh_per_frame_rerender = false;
  derived.obs.frame_source =
      "camera_fresh_rerender_synthetic_derived_pan_crop_"
      "ppm_640x360_not_fresh_per_frame_rerender";
  derived.complexity_mean = 0.0;
  derived.complexity_peak = 0.0;
  derived.complexity_min = 0.0;
  derived.complexity_pairs = 0;
  const VbvRotateFreshEncode derived_r =
      run_vbv_rotate_fresh_encode(dry_inputs(), derived);
  CHECK(derived_r.ok());
  if (!derived_r.ok())
    std::printf("m9 derived error: %s\n",
                derived_r.error.c_str());
  CHECK(!derived_r.fresh_per_frame_rerender);
  CHECK(!derived_r.complexity_measured);
  CHECK(derived_r.held);
  CHECK(any_contains(derived_r.lines,
                     "fresh_per_frame_rerender=false"));
  CHECK(any_contains(derived_r.lines,
                     "not_fresh_per_frame_rerender"));
  CHECK(any_contains(derived_r.lines,
                     "complexity_measured=false"));

  // Measured misses are verdicts, not refusals.
  VbvRotateFreshEncodeInput over = fresh_replay_input();
  over.obs.measured_window_bps = 3'100'000;
  const VbvRotateFreshEncode over_r =
      run_vbv_rotate_fresh_encode(dry_inputs(), over);
  CHECK((over_r.ok() && !over_r.window_within_cap &&
        !over_r.held && !over_r.guarantees_window_cap));
  VbvRotateFreshEncodeInput at_cap = fresh_replay_input();
  at_cap.obs.measured_window_bps = 3'000'000;
  const VbvRotateFreshEncode at_cap_r =
      run_vbv_rotate_fresh_encode(dry_inputs(), at_cap);
  CHECK((at_cap_r.ok() && at_cap_r.held));
  VbvRotateFreshEncodeInput blurry = fresh_replay_input();
  blurry.obs.measured_psnr_db = 28.5;
  const VbvRotateFreshEncode blurry_r =
      run_vbv_rotate_fresh_encode(dry_inputs(), blurry);
  CHECK((blurry_r.ok() && !blurry_r.psnr_above_floor &&
        !blurry_r.held && blurry_r.window_within_cap));
}

void test_m9_rotate_fresh_refusals() {
  auto refused = [](const VbvRotateFreshEncodeInput& in,
                    const char* needle) {
    const VbvRotateFreshEncode r =
        run_vbv_rotate_fresh_encode(dry_inputs(), in);
    CHECK(!r.ok());
    CHECK(r.lines.empty());  // no half verdict
    CHECK(r.hash == 0);
    CHECK(!r.held);
    CHECK(contains(r.error, needle));
    CHECK(r.legacy_failure_window_bps == 3'031'632);
    CHECK(!r.legacy_held);
    CHECK(r.legacy_retained);
  };
  {
    auto in = fresh_replay_input();
    in.obs.category = "beach_v17";
    refused(in, "CATEGORY_MISMATCH:rotation_index=3:"
                "selected=camera_fresh_rerender");
  }
  {
    // default_2m on the fresh class refuses: tight
    // is pinned.
    auto in = fresh_replay_input();
    in.obs.bitrate_bps = 2'000'000;
    in.obs.maxrate_bps = 2'400'000;
    in.obs.bufsize_bits = 600'000;
    refused(in, "PROFILE_MISMATCH:profile=tight_2p5m");
  }
  {
    // Upgrading guarantees refuses by name (dual
    // check: bound and dry summary both say false).
    auto in = fresh_replay_input();
    in.obs.guarantees_window_cap = true;
    refused(in, "GUARANTEES_MUST_BE_FALSE");
  }
  {
    // Fresh flag with a not_fresh source: conflict.
    auto in = fresh_replay_input();
    in.obs.frame_source =
        "camera_fresh_rerender_synthetic_derived_ppm_"
        "not_fresh_per_frame_rerender";
    refused(in, "FRAME_SOURCE_MODE_CONFLICT");
  }
  {
    // Fresh flag, no fresh token.
    auto in = fresh_replay_input();
    in.obs.frame_source =
        "camera_synthetic_scene_ppm_640x360";
    refused(in, "FRAME_SOURCE_FRESH_UNDISCLOSED");
  }
  {
    // Fresh flag with a derived claim.
    auto in = fresh_replay_input();
    in.obs.frame_source =
        "fresh_per_frame_rerender_synthetic_derived_ppm";
    refused(in, "FRAME_SOURCE_DERIVED_CONFLICT");
  }
  {
    // Derived frames posing as fresh (no flag).
    auto in = fresh_replay_input();
    in.fresh_per_frame_rerender = false;
    refused(in, "FRAME_SOURCE_FRESH_CLAIM");
  }
  {
    // Derived mode without any disclosure token.
    auto in = fresh_replay_input();
    in.fresh_per_frame_rerender = false;
    in.obs.frame_source = "camera_synthetic_derived_ppm";
    refused(in, "FRAME_SOURCE_UNDISCLOSED");
  }
  {
    // Fresh mode without measured complexity.
    auto in = fresh_replay_input();
    in.complexity_mean = 0.0;
    in.complexity_peak = 0.0;
    in.complexity_min = 0.0;
    in.complexity_pairs = 0;
    refused(in, "COMPLEXITY_MISSING");
  }
  {
    // Complexity pairs must be frames-1, ordered.
    auto in = fresh_replay_input();
    in.complexity_pairs = 238;
    refused(in, "COMPLEXITY_SHAPE_INVALID");
    auto in2 = fresh_replay_input();
    in2.complexity_peak = 3.0;  // peak < mean
    refused(in2, "COMPLEXITY_SHAPE_INVALID");
  }
  {
    auto in = fresh_replay_input();
    in.obs.real_encode = true;  // encoder stays replay
    refused(in, "ENCODER_UNEXPECTED:real_encode=true");
  }
  {
    auto in = fresh_replay_input();
    in.obs.encoder = "ffmpeg_libx264_strict_vbv";
    refused(in, "ENCODER_UNEXPECTED:real_encode=false");
  }
  {
    auto wet = dry_input("wet");
    wet.dry_run = false;
    const VbvRotateFreshEncode r =
        run_vbv_rotate_fresh_encode(
            {dry_input("dry-a"), wet}, fresh_replay_input());
    CHECK(!r.ok());
    CHECK(r.lines.empty());
    CHECK(contains(r.error, "ROTATE_REFUSED"));
    CHECK(contains(r.error, "DRY_BATCH_REFUSED"));
  }
}

// ---- M10 multi-localized audit x index cross-check ----
AvOffsetSvgBatchTwoTamperChain make_chain(
    const fs::path& dir) {
  AvOffsetSvgBatchTwoTamperConfig cfg;
  cfg.tamper_ids = {"drift_zero", "drift_plus300"};
  return run_av_offset_svg_batch_two_tamper_localization_chain(
      chain_items(), dir, cfg);
}
bool replace_once(std::string& text, const std::string& from,
                  const std::string& to) {
  const std::size_t at = text.find(from);
  if (at == std::string::npos) return false;
  text.replace(at, from.size(), to);
  return true;
}

void test_m10_multi_localized_cross_check() {
  TempDir tmp("wf_adv32_multi_cross");
  const AvOffsetSvgBatchTwoTamperChain chain =
      make_chain(tmp.dir);
  CHECK(chain.ok());
  if (!chain.ok())
    std::printf("chain error: %s\n", chain.error.c_str());
  // Full chain overload: advance31 audit render +
  // advance28-style cross-check vs export index.
  const AvOffsetSvgBatchMultiLocalizedCrossCheck cross =
      cross_check_av_offset_svg_batch_multi_localized_audit_index(
          chain);
  CHECK(cross.ok());
  if (!cross.ok())
    std::printf("cross error: %s\n", cross.error.c_str());
  CHECK(cross.document_count == 5);
  CHECK(cross.rows.size() == 5);
  CHECK(cross.hash_checked == 5);
  CHECK(cross.peak_checked == 5);
  CHECK(cross.mismatched == 2);
  CHECK(cross.unaffected == 3);
  CHECK(cross.localized_ids ==
        (std::vector<std::string>{"drift_plus300",
                                  "drift_zero"}));
  CHECK(cross.localized_index_positions ==
        (std::vector<std::int64_t>{0, 2}));
  CHECK(cross.tamper_offsets == chain.tamper_offsets);
  CHECK(cross.total_bytes == chain.exported.total_bytes);
  CHECK(cross.verify_hash == chain.clean.hash);
  const bool want_match[5] = {false, true, false, true,
                              true};
  const bool want_localized[5] = {true, false, true, false,
                                  false};
  for (std::size_t i = 0; i < cross.rows.size(); ++i) {
    const auto& row = cross.rows[i];
    CHECK(row.index_position ==
          static_cast<std::int64_t>(i));
    CHECK(row.audit_match == want_match[i]);
    CHECK(row.localized == want_localized[i]);
    CHECK(row.hash == chain.exported.entries[i].hash);
    CHECK(row.bytes == chain.exported.entries[i].bytes);
    CHECK(row.peak_bucket_index ==
          chain.exported.entries[i].peak_bucket_index);
    if (row.localized)
      CHECK(row.tamper_offset ==
            chain.tamper_offsets[i == 0 ? 0 : 1]);
    else
      CHECK(row.tamper_offset == -1);
  }
  for (const std::string& line : cross.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(
      cross.lines,
      "M10_SVG_BATCH_MULTI_LOCALIZED_CROSS_DOCUMENT "
      "id=drift_plus300"));
  CHECK(any_contains(cross.lines, "localized=true"));
  CHECK(any_contains(
      cross.lines,
      "M10_SVG_BATCH_MULTI_LOCALIZED_CROSS_CHECK "
      "documents=5"));
  CHECK(any_contains(cross.lines,
                     "localized_ids=drift_plus300,"
                     "drift_zero"));
  CHECK(any_contains(cross.lines,
                     "localized_index_positions=0,2"));
  CHECK(any_contains(cross.lines,
                     "mismatched=2 unaffected=3"));
  CHECK(any_contains(cross.lines,
                     "peak_bucket_index_rederived=false"));
  // Explicit audit+export overload agrees exactly.
  const AvOffsetSvgBatchTwoTamperAuditJson audit =
      render_av_offset_svg_batch_two_tamper_audit_json(chain);
  CHECK(audit.ok());
  const AvOffsetSvgBatchMultiLocalizedCrossCheck cross2 =
      cross_check_av_offset_svg_batch_multi_localized_audit_index(
          audit, chain.exported);
  CHECK((cross2.ok() && cross2.hash == cross.hash &&
        cross2.lines == cross.lines));
}

void test_m10_multi_localized_cross_check_forgeries() {
  TempDir tmp("wf_adv32_multi_cross_forge");
  const AvOffsetSvgBatchTwoTamperChain chain =
      make_chain(tmp.dir);
  CHECK(chain.ok());
  const AvOffsetSvgBatchTwoTamperAuditJson good_audit =
      render_av_offset_svg_batch_two_tamper_audit_json(chain);
  CHECK(good_audit.ok());
  auto forged_audit = [&chain](
                          const AvOffsetSvgBatchTwoTamperAuditJson& a,
                          const char* needle) {
    const AvOffsetSvgBatchMultiLocalizedCrossCheck c =
        cross_check_av_offset_svg_batch_multi_localized_audit_index(
            a, chain.exported);
    CHECK(!c.ok());
    CHECK(c.rows.empty());  // no half cross-check
    CHECK(c.lines.empty());
    CHECK(c.hash == 0);
    CHECK(contains(c.error, needle));
  };
  auto forged_export = [&good_audit](
                           const AvOffsetSvgBatchExport& e,
                           const char* needle) {
    const AvOffsetSvgBatchMultiLocalizedCrossCheck c =
        cross_check_av_offset_svg_batch_multi_localized_audit_index(
            good_audit, e);
    CHECK(!c.ok());
    CHECK(c.rows.empty());
    CHECK(c.lines.empty());
    CHECK(c.hash == 0);
    CHECK(contains(c.error, needle));
  };
  {
    // Forged localized id inside the audit JSON.
    auto a = good_audit;
    CHECK(replace_once(a.json, "\"localized\":[{\"id\":"
                               "\"drift_plus300\"",
                       "\"localized\":[{\"id\":"
                       "\"drift_forged\""));
    forged_audit(a, "LOCALIZED_MISMATCH");
  }
  {
    // Forged tamper offset inside the audit JSON.
    auto a = good_audit;
    const std::string from =
        "\"tamper_offset\":" +
        std::to_string(chain.tamper_offsets[0]);
    CHECK(replace_once(a.json, from,
                       "\"tamper_offset\":999999999"));
    forged_audit(a, "LOCALIZED_MISMATCH");
  }
  {
    // Forged match flag: localized row claims match.
    auto a = good_audit;
    CHECK(replace_once(a.json, "\"match\":false",
                       "\"match\":true"));
    forged_audit(a, "AUDIT_MATCH_FLAG_INCONSISTENT");
  }
  {
    // Forged counts.
    auto a = good_audit;
    CHECK(replace_once(a.json, "\"mismatched\":2",
                       "\"mismatched\":1"));
    forged_audit(a, "MISMATCH_COUNT_MISMATCH");
  }
  {
    // Forged schema / extra key / real_gpu claim.
    auto a = good_audit;
    CHECK(replace_once(a.json, "tamper_audit_multi.v1",
                       "tamper_audit_multi.v2"));
    forged_audit(a, "AUDIT_SCHEMA_UNEXPECTED");
    auto b = good_audit;
    CHECK(replace_once(b.json, "\"real_gpu\":"
                               "\"NOT_VERIFIED\"}",
                       "\"real_gpu\":\"VERIFIED\"}"));
    forged_audit(b, "REAL_GPU_CLAIM");
    auto c = good_audit;
    CHECK(replace_once(c.json, "\"localized_count\":2",
                       "\"localized_count\":2,"
                       "\"forged\":1"));
    forged_audit(c, "audit");
  }
  {
    // Stale struct hash with agreeing fields.
    auto a = good_audit;
    a.hash ^= 1u;
    forged_audit(a, "AUDIT_HASH_DRIFT");
  }
  {
    // Forged peak inside the index JSON.
    auto e = chain.exported;
    const std::size_t at = e.index_json.find("\"peak_ms\":");
    CHECK(at != std::string::npos);
    // Flip the first peak digit after the decimal.
    std::size_t digit = e.index_json.find('.', at);
    CHECK(digit != std::string::npos);
    ++digit;
    e.index_json[digit] =
        e.index_json[digit] == '9'
            ? '0'
            : static_cast<char>(e.index_json[digit] + 1);
    forged_export(e, "PEAK_MISMATCH");
  }
  {
    // Forged entry hash (struct side).
    auto e = chain.exported;
    e.entries[1].hash ^= 1u;
    forged_export(e, "HASH_MISMATCH");
  }
  {
    // Forged total_bytes in index JSON.
    auto e = chain.exported;
    CHECK(replace_once(
        e.index_json,
        "\"total_bytes\":" +
            std::to_string(chain.exported.total_bytes),
        "\"total_bytes\":1"));
    forged_export(e, "TOTAL_BYTES_MISMATCH");
  }
  {
    // Refused chain wraps by name, no rows.
    AvOffsetSvgBatchTwoTamperChain refused_chain;
    refused_chain.error = "M10_SVG_BATCH_TWO_TAMPER_CHAIN_X";
    const AvOffsetSvgBatchMultiLocalizedCrossCheck c =
        cross_check_av_offset_svg_batch_multi_localized_audit_index(
            refused_chain);
    CHECK(!c.ok());
    CHECK(c.rows.empty());
    CHECK(c.lines.empty());
    CHECK(contains(c.error, "AUDIT_RENDER_REFUSED"));
    CHECK(contains(c.error, "CHAIN_REFUSED"));
  }
}

// ---- AICL merged + prune-event sequence ----
// Advance31 merged steps plus an Enter collapse and
// re-expand of pkg:game before the heal poll, so
// EXPAND / COLLAPSE / PRUNED all occur for real.
std::vector<AiclNavDetailMergedPruneStepInput>
prune_steps() {
  std::vector<AiclNavDetailMergedStepInput> merged =
      merged_steps();
  auto detail_input = [](const char* id) {
    AiclPanelErrorDetailInput d;
    d.row_id = id;
    if (std::string(id) == "script:hud") {
      d.rollback_state = "ACTIVE_VERSION_KEPT";
      d.active_version = 1;
      d.script_path = "hud.aicl";
    } else {
      d.rollback_state = "NOT_APPLICABLE";
      d.active_version = -1;
    }
    return d;
  };
  auto inserted = [&](const char* label,
                      const std::vector<std::string>& expanded,
                      const char* marker,
                      const char* glyph) {
    AiclNavDetailMergedStepInput in;
    in.nav = nav_step(label, "Enter", broken_rows(),
                      "pkg:game", "pkg:game", expanded,
                      marker, glyph);
    in.expected_detail_ids = in.nav.expected_expanded_ids;
    for (const std::string& id : in.expected_detail_ids)
      in.detail_inputs.push_back(detail_input(id.c_str()));
    return in;
  };
  // Insert after enter-expand-game (index 9).
  merged.insert(merged.begin() + 10,
                inserted("enter-reexpand-game",
                         {"pkg:game", "script:hud"},
                         "[v][v][>]", "[v]>[v]-[>]-"));
  merged.insert(merged.begin() + 10,
                inserted("enter-collapse-game",
                         {"script:hud"}, "[>][v][>]",
                         "[>]>[v]-[>]-"));
  std::vector<AiclNavDetailMergedPruneStepInput> out;
  for (AiclNavDetailMergedStepInput& m : merged) {
    AiclNavDetailMergedPruneStepInput in;
    const std::string label = m.nav.label;
    in.merged = std::move(m);
    if (label == "enter-expand-hud")
      in.expected_events = {
          "ENTER_EXPAND:script:hud:expanded=1"};
    else if (label == "enter-expand-game" ||
             label == "enter-reexpand-game")
      in.expected_events = {
          "ENTER_EXPAND:pkg:game:expanded=2"};
    else if (label == "enter-collapse-game")
      in.expected_events = {
          "ENTER_COLLAPSE:pkg:game:expanded=1"};
    else if (label == "poll-healed-pruned")
      in.expected_events = {
          "ENTER_TOGGLE_PRUNED:pkg:game:reason=row_healed:"
          "via=poll",
          "ENTER_TOGGLE_PRUNED:script:hud:reason="
          "row_healed:via=poll"};
    out.push_back(std::move(in));
  }
  return out;
}

void test_aicl_merged_prune() {
  const std::vector<AiclNavDetailMergedPruneStepInput>
      steps = prune_steps();
  CHECK(steps.size() == 15);
  const AiclNavDetailMergedPruneSequence seq =
      build_aicl_nav_detail_merged_prune_sequence(steps);
  CHECK(seq.ok());
  if (!seq.ok())
    std::printf("aicl prune error: %s\n", seq.error.c_str());
  CHECK(seq.step_count == 15);
  CHECK(seq.expand_events == 3);
  CHECK(seq.collapse_events == 1);
  CHECK(seq.prune_events == 2);
  CHECK(seq.prune_steps == 1);
  CHECK(seq.merged.detail_blocks == 10);
  CHECK(seq.merged.max_expanded == 2);
  CHECK(!seq.ai_policy_widened);
  CHECK(!seq.a3_online_authorized);
  CHECK(!seq.merged.ai_policy_widened);
  CHECK(!seq.merged.a3_online_authorized);
  CHECK(seq.steps.size() == 15);
  for (const AiclNavDetailMergedPruneStep& step :
       seq.steps) {
    std::printf("prune step %s key=%s events=%zu\n",
                step.label.c_str(), step.key.c_str(),
                step.events.size());
    for (const std::string& e : step.events)
      std::printf("  event %s\n", e.c_str());
  }
  // Collapse step: game detail gone, hud remains.
  CHECK(seq.steps[10].label == "enter-collapse-game");
  CHECK(seq.steps[10].collapsed_ids ==
        (std::vector<std::string>{"pkg:game"}));
  CHECK(seq.steps[10].detail_ids ==
        (std::vector<std::string>{"script:hud"}));
  CHECK(!contains(seq.merged.steps[10].merged_text,
                  "ERROR DETAIL id=pkg:game"));
  CHECK(contains(seq.merged.steps[10].merged_text,
                 "ERROR DETAIL id=script:hud"));
  // Healed poll: both pruned by name, detail empty.
  CHECK(seq.steps[13].label == "poll-healed-pruned");
  CHECK(seq.steps[13].pruned_ids ==
        (std::vector<std::string>{"pkg:game",
                                  "script:hud"}));
  CHECK(seq.steps[13].detail_ids.empty());
  CHECK(!contains(seq.merged.steps[13].merged_text,
                  "ERROR DETAIL id="));
  // Whole text: merged steps + prune event lines,
  // event lines fixed width.
  CHECK(contains(seq.text, "[DETAIL PRUNE EVENTS] "
                           "step=poll-healed-pruned"));
  CHECK(contains(seq.text,
                 "ENTER_TOGGLE_PRUNED:pkg:game:reason="
                 "row_healed:via=poll"));
  CHECK(contains(seq.text,
                 "ENTER_COLLAPSE:pkg:game:expanded=1"));
  CHECK(contains(seq.text, "a3_online_authorized=false"));
  int event_lines = 0;
  for (const std::string& line : split_lines(seq.text))
    if (line.rfind("[DETAIL PRUNE EVENTS]", 0) == 0) {
      ++event_lines;
      CHECK(line.size() == 100);
    }
  CHECK(event_lines == 15);
  for (const std::string& line : seq.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(seq.lines,
                     "MERGED_PRUNE_STEP "
                     "step=enter-collapse-game"));
  CHECK(any_contains(seq.lines,
                     "collapsed_ids=pkg:game"));
  CHECK(any_contains(seq.lines,
                     "pruned_ids=pkg:game,script:hud"));
  CHECK(any_contains(seq.lines,
                     "MERGED_PRUNE_SEQUENCE steps=15"));
  CHECK(any_contains(seq.lines, "expand_events=3"));
  CHECK(any_contains(seq.lines, "collapse_events=1"));
  CHECK(any_contains(seq.lines, "prune_events=2"));
  CHECK(any_contains(seq.lines, "final_expanded=0"));
  CHECK(any_contains(seq.lines,
                     "a3_online_authorized=false"));
  const AiclNavDetailMergedPruneSequence again =
      build_aicl_nav_detail_merged_prune_sequence(steps);
  CHECK((again.ok() && again.hash == seq.hash &&
        again.text == seq.text && again.lines == seq.lines));
}

void test_aicl_merged_prune_refusals() {
  auto refused =
      [](const std::vector<AiclNavDetailMergedPruneStepInput>&
             steps,
         const AiclNavDetailMergedSequenceConfig& cfg,
         const char* needle) {
        const AiclNavDetailMergedPruneSequence seq =
            build_aicl_nav_detail_merged_prune_sequence(
                steps, cfg);
        CHECK(!seq.ok());
        CHECK(seq.steps.empty());  // no partial sequence
        CHECK(seq.text.empty());
        CHECK(seq.lines.empty());
        CHECK(seq.hash == 0);
        if (!contains(seq.error, needle))
          std::printf("prune refusal error: %s (want %s)\n",
                      seq.error.c_str(), needle);
        CHECK(contains(seq.error, needle));
        CHECK(!seq.ai_policy_widened);
        CHECK(!seq.a3_online_authorized);
      };
  const AiclNavDetailMergedSequenceConfig cfg;
  {
    // Caller drops one prune event from expectation.
    auto steps = prune_steps();
    steps[13].expected_events.pop_back();
    refused(steps, cfg,
            "EXPECTED_EVENTS_MISMATCH:step="
            "poll-healed-pruned");
  }
  {
    // Collapse misnamed as a prune.
    auto steps = prune_steps();
    steps[10].expected_events = {
        "ENTER_TOGGLE_PRUNED:pkg:game:reason=row_healed:"
        "via=poll"};
    refused(steps, cfg, "EXPECTED_EVENTS_MISMATCH");
    const AiclNavDetailMergedPruneSequence seq =
        build_aicl_nav_detail_merged_prune_sequence(steps,
                                                    cfg);
    CHECK(contains(seq.error,
                   "ENTER_COLLAPSE:pkg:game:expanded=1"));
  }
  {
    // Poll "prune" while rows are still broken.
    auto steps = prune_steps();
    auto& healed = steps[13].merged;
    healed.nav.rows = broken_rows();
    healed.nav.expected_marker_sequence = "[>][>][>]";
    healed.nav.expected_glyph_sequence = "[>]>[>]-"
                                         "[>]-";
    healed.nav.diff = AiclPanelExpansionDiff{};
    refused(steps, cfg, "PRUNE_UNJUSTIFIED");
  }
  {
    // Forged expansion diff (pruned set shrunk):
    // the marker layer names it first, wrapped.
    auto steps = prune_steps();
    steps[13].merged.nav.diff.expanded_removed_pruned
        .pop_back();
    refused(steps, cfg, "MERGED_SEQUENCE_REFUSED");
    const AiclNavDetailMergedPruneSequence seq =
        build_aicl_nav_detail_merged_prune_sequence(steps,
                                                    cfg);
    CHECK(contains(seq.error, "DIFF_SUMMARY_MISMATCH"));
  }
  {
    // Sequence truncated before the heal: no prune.
    auto steps = prune_steps();
    steps.resize(12);  // through enter-reexpand-game
    refused(steps, cfg, "NO_PRUNE_EVENT");
  }
  {
    // Missing detail input wraps the merged refusal.
    auto steps = prune_steps();
    steps[9].merged.detail_inputs.pop_back();
    refused(steps, cfg, "MERGED_SEQUENCE_REFUSED");
    const AiclNavDetailMergedPruneSequence seq =
        build_aicl_nav_detail_merged_prune_sequence(steps,
                                                    cfg);
    CHECK(contains(seq.error, "DETAIL_INPUT_MISSING"));
  }
  {
    AiclNavDetailMergedSequenceConfig widened;
    widened.ai_policy_widened = true;
    refused(prune_steps(), widened, "AI_POLICY_WIDENED");
  }
}

// ---- M11 hash-chain console verify rows ----
void test_m11_hash_chain_console() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  const ImportBatchProgressReport reversed =
      make_stream_report(true);
  const ImportBatchProgressStreamHashChain chain =
      render_import_batch_progress_stream_hash_chain(
          {serial, reversed}, {1, 4});
  CHECK(chain.ok());
  if (!chain.ok())
    std::printf("m11 chain error: %s\n", chain.error.c_str());
  const ImportBatchHashChainConsole console =
      render_import_batch_hash_chain_console(chain);
  CHECK(console.ok());
  if (!console.ok())
    std::printf("m11 console error: %s\n",
                console.error.c_str());
  CHECK(console.rows.size() == 5);
  CHECK(console.segment_count == 5);
  CHECK(console.chain_hash == chain.chain_hash);
  CHECK(console.formal_assets_present == 0);
  CHECK(console.verification.verified);
  const char* want_names[5] = {"genesis_canonical",
                               "deterministic_report",
                               "stream_counts",
                               "terminal_table",
                               "verdict_footer"};
  for (std::size_t i = 0; i < console.rows.size(); ++i) {
    const std::string& row = console.rows[i];
    CHECK(row.size() == 100);
    CHECK(contains(row, want_names[i]));
    CHECK(contains(row, " OK "));
    // prev + hash hex columns present verbatim.
    char hex[17];
    std::snprintf(hex, sizeof(hex), "%016llx",
                  static_cast<unsigned long long>(
                      chain.segments[i].prev_hash));
    CHECK(contains(row, hex));
    std::snprintf(hex, sizeof(hex), "%016llx",
                  static_cast<unsigned long long>(
                      chain.segments[i].hash));
    CHECK(contains(row, hex));
    if (i > 0)
      CHECK(chain.segments[i].prev_hash ==
            chain.segments[i - 1].hash);
  }
  // Every text line exactly width; header/footer
  // carry formal=0, footer carries chain hash.
  const std::vector<std::string> lines =
      split_lines(console.text);
  CHECK(lines.size() == 8);  // header+columns+5+footer
  for (const std::string& line : lines)
    CHECK(line.size() == 100);
  CHECK(contains(lines.front(),
                 "[HASH CHAIN CONSOLE VERIFY]"));
  CHECK(contains(lines.front(),
                 "formal_assets_present=0"));
  CHECK(contains(lines[1], "SEGMENT"));
  CHECK(contains(lines[1], "PREV_HASH"));
  CHECK(contains(lines.back(), "chain_verified=true"));
  CHECK(contains(lines.back(),
                 "formal_assets_present=0"));
  std::printf("%s", console.text.c_str());
  for (const std::string& line : console.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(console.lines,
                     "M11_HASH_CHAIN_CONSOLE segments=5"));
  CHECK(any_contains(console.lines, "link_ok=5"));
  // Segments overload agrees; width variant renders
  // at exactly that width, same chain hash.
  const ImportBatchHashChainConsole again =
      render_import_batch_hash_chain_console(
          chain.segments, chain.chain_hash);
  CHECK((again.ok() && again.text == console.text &&
        again.hash == console.hash));
  ImportBatchHashChainConsoleConfig wide;
  wide.width = 140;
  const ImportBatchHashChainConsole wide_r =
      render_import_batch_hash_chain_console(chain, wide);
  CHECK(wide_r.ok());
  CHECK(wide_r.chain_hash == console.chain_hash);
  for (const std::string& line : split_lines(wide_r.text))
    CHECK(line.size() == 140);
  // Live order excluded: serial+serial console text
  // identical to serial+reversed.
  const ImportBatchProgressStreamHashChain live_free =
      render_import_batch_progress_stream_hash_chain(
          {serial, serial}, {1, 4});
  CHECK(live_free.ok());
  const ImportBatchHashChainConsole live_console =
      render_import_batch_hash_chain_console(live_free);
  CHECK((live_console.ok() &&
        live_console.text == console.text));
}

void test_m11_hash_chain_console_refusals() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  const ImportBatchProgressStreamHashChain chain =
      render_import_batch_progress_stream_hash_chain(
          {serial, make_stream_report(true)}, {1, 4});
  CHECK(chain.ok());
  auto tampered = [&chain](
                      const std::vector<
                          ImportBatchHashChainSegment>& segs,
                      std::uint64_t expected,
                      const char* needle) {
    const ImportBatchHashChainConsole c =
        render_import_batch_hash_chain_console(segs,
                                               expected);
    CHECK(!c.ok());
    CHECK(c.text.empty());  // no text on tamper
    CHECK(c.rows.empty());
    CHECK(c.lines.empty());
    CHECK(c.hash == 0);
    CHECK(c.chain_hash == 0);
    CHECK(contains(c.error, needle));
    CHECK(c.formal_assets_present == 0);
  };
  {
    auto segs = chain.segments;
    segs[2].payload += " forged=1";
    tampered(segs, chain.chain_hash,
             "SEGMENT_HASH_MISMATCH:segment=2:"
             "name=stream_counts");
  }
  {
    auto segs = chain.segments;
    segs[3].prev_hash ^= 1u;
    tampered(segs, chain.chain_hash,
             "SEGMENT_PREV_MISMATCH:segment=3:"
             "name=terminal_table");
  }
  {
    auto segs = chain.segments;
    segs[0].hash ^= 1u;
    tampered(segs, chain.chain_hash,
             "SEGMENT_HASH_MISMATCH:segment=0");
  }
  {
    auto segs = chain.segments;
    std::swap(segs[1], segs[2]);
    tampered(segs, chain.chain_hash,
             "SEGMENT_NAME_MISMATCH");
  }
  {
    auto segs = chain.segments;
    segs.pop_back();
    tampered(segs, chain.chain_hash,
             "SEGMENT_COUNT:segments=4");
  }
  tampered(chain.segments, chain.chain_hash ^ 1u,
           "FINAL_HASH_MISMATCH");
  tampered(chain.segments, 0, "EXPECTED_HASH_MISSING");
  {
    ImportBatchHashChainConsoleConfig forged_formal;
    forged_formal.formal_assets_present = 1;
    const ImportBatchHashChainConsole c =
        render_import_batch_hash_chain_console(
            chain, forged_formal);
    CHECK((!c.ok() && c.text.empty() && c.rows.empty()));
    CHECK(contains(c.error, "FORMAL_ASSETS_PRESENT"));
  }
  {
    ImportBatchHashChainConsoleConfig narrow;
    narrow.width = 80;
    const ImportBatchHashChainConsole c =
        render_import_batch_hash_chain_console(chain,
                                               narrow);
    CHECK((!c.ok() && c.text.empty() && c.rows.empty()));
    CHECK(contains(c.error, "WIDTH_INVALID:80"));
  }
  {
    // Refused chain / forged formal on chain struct.
    ImportBatchProgressStreamHashChain refused_chain;
    refused_chain.error = "IMPORT_BATCH_X";
    const ImportBatchHashChainConsole c =
        render_import_batch_hash_chain_console(
            refused_chain);
    CHECK((!c.ok() && c.text.empty()));
    CHECK(contains(c.error, "CHAIN_REFUSED"));
    ImportBatchProgressStreamHashChain forged = chain;
    forged.formal_assets_present = 2;
    const ImportBatchHashChainConsole c2 =
        render_import_batch_hash_chain_console(forged);
    CHECK((!c2.ok() && c2.text.empty()));
    CHECK(contains(c2.error, "FORMAL_ASSETS_PRESENT"));
  }
  {
    // Workers/formal gates still refuse upstream.
    const ImportBatchProgressStreamHashChain bad =
        render_import_batch_progress_stream_hash_chain(
            {serial, serial}, {1, 2});
    CHECK(!bad.ok());
    const ImportBatchHashChainConsole c =
        render_import_batch_hash_chain_console(bad);
    CHECK((!c.ok() && c.text.empty()));
    CHECK(contains(c.error, "CHAIN_REFUSED"));
  }
}

}  // namespace

int main() {
  test_m9_rotate_fresh();
  test_m9_rotate_fresh_refusals();
  test_m10_multi_localized_cross_check();
  test_m10_multi_localized_cross_check_forgeries();
  test_aicl_merged_prune();
  test_aicl_merged_prune_refusals();
  test_m11_hash_chain_console();
  test_m11_hash_chain_console_refusals();
  std::printf(
      "advance32 checks=%d failures=%d "
      "formal_assets_present=0 a3_online_authorized=false "
      "real_gpu=NOT_VERIFIED\n",
      g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
