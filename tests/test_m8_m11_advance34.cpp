// M8-M11 advance thirty-fourth-cut tests (2026-12-26):
// M9 rotating spot-check second round camera class
// at rotation_index=5 (tight_2p5m pinned, VBV bound
// 3360000 > cap 3000000, guarantees_window_cap=
// false dual-checked against bound + dry summary,
// never upgraded; observation replayed explicitly
// real_encode=false -- the real ffmpeg encode runs
// in the demo; synthetic+derived+not_original_
// capture+not_fresh_per_frame_rerender disclosure
// required, capture/fresh claims refuse by name,
// legacy red 3031632 retained held=false, measured
// misses are held=false verdicts), M10 full chain
// with three localized tampers in eleven stages
// (export -> index -> verify_clean -> tamper_x3 ->
// verify_refused -> localized_x3 -> restore_x3 ->
// verify_restored -> audit_multi -> cross_check ->
// reverify; forged audit/index artifacts refuse by
// name, no half chain), AICL event-merge stream
// joined to a per-step fixed-width text sequence
// (kind/seq/step/marker per event, event<->text
// one-to-one correspondence, tamper refuses with
// no text; AiPolicy offline,
// a3_online_authorized=false), M11 advance33 merged
// text + advance32 chain console verify rows
// consolidated into one report text (section order,
// report_hash scope, formal_assets_present=0
// footer last, toy fixture not formal, workers=1/4,
// tamper/forgery refuses with no text).
// Self-contained main (single TU, no Catch). CPU
// software layer only; real GPU / vsync / audio /
// hardware encode NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance34.cpp -pthread -o /tmp/t34
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance34.h"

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
bool contains(const std::string& hay,
              const std::string& needle) {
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

bool replace_once(std::string& text, const std::string& from,
                  const std::string& to) {
  const std::size_t at = text.find(from);
  if (at == std::string::npos) return false;
  text.replace(at, from.size(), to);
  return true;
}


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

// ---- M9 rotating second-round camera encode ----
// Observation replay (real_encode=false) in the
// shape of the demo's real derived pan-crop encode;
// never claimed as one here. The real ffmpeg
// encode runs in the demo.
VbvRotateEncodeObservation camera_replay_obs() {
  VbvRotateEncodeObservation obs;
  obs.category = "camera_motion";
  obs.frame_source =
      "camera_motion_synthetic_derived_pan_crop_ppm_"
      "640x360_not_original_capture_not_fresh_per_frame_"
      "rerender";
  obs.real_encode = false;
  obs.encoder = "observation_replay";
  obs.bitrate_bps = 2'500'000;  // tight_2p5m
  obs.maxrate_bps = 2'800'000;
  obs.bufsize_bits = 560'000;  // bound 3360000 > cap
  obs.window_cap_bps = 3'000'000;
  obs.measured_window_bps = 2'850'000;
  obs.measured_avg_bps = 2'410'000;
  obs.measured_psnr_db = 34.60;
  obs.psnr_floor_db = 30.0;
  obs.frames = 96;
  obs.width = 640;
  obs.height = 360;
  obs.fps = 24;
  obs.guarantees_window_cap = false;  // bound > cap
  return obs;
}

void test_m9_rotate2_camera() {
  CHECK(vbv_rotate_category(4) == "synthetic_static");
  CHECK(vbv_rotate_category(5) == "camera_motion");
  CHECK(vbv_rotate_category(6) == "beach_v17");
  CHECK(kVbvRotate2CameraBoundBps == 3'360'000);
  CHECK(kVbvRotate2CameraBoundBps > kVbvRotateWindowCapBps);
  const VbvRotate2CameraEncode r =
      run_vbv_rotate2_camera_encode(dry_inputs(),
                                    camera_replay_obs());
  CHECK(r.ok());
  if (!r.ok()) std::printf("m9 error: %s\n", r.error.c_str());
  CHECK(r.rotate.ok());
  CHECK(r.rotate.rotation_index == 5);
  CHECK(r.rotate.selected_category == "camera_motion");
  CHECK(r.rotate.dry.encode_runs == 0);
  CHECK(r.rotate.dry.render_runs == 0);
  CHECK(!r.real_encode);  // replay, explicit
  CHECK(r.rotate.encode_runs == 0);
  CHECK(r.profile_name == "tight_2p5m");
  CHECK(r.window_within_cap);
  CHECK(r.psnr_above_floor);
  CHECK(r.held);
  // Bound exceeds cap: guarantees stays false even
  // on a measured pass, dual-checked.
  CHECK(!r.guarantees_window_cap);
  CHECK(!r.rotate.guarantees_window_cap);
  CHECK(r.vbv_bound_bps == 3'360'000);
  CHECK(r.window_cap_bps == 3'000'000);
  CHECK(r.legacy_failure_window_bps == 3'031'632);
  CHECK(!r.legacy_held);
  CHECK(r.legacy_retained);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(r.lines,
                     "M9_ROTATE2_CAMERA_ENCODE "
                     "rotation_index=5 rotation_round=2 "
                     "selected_category=camera_motion "
                     "profile=tight_2p5m"));
  CHECK(any_contains(r.lines,
                     "synthetic=true derived=true "
                     "pan_crop=true"));
  CHECK(any_contains(r.lines, "original_capture=false"));
  CHECK(any_contains(r.lines, "camera_capture=false"));
  CHECK(any_contains(r.lines,
                     "fresh_per_frame_rerender=false"));
  CHECK(any_contains(r.lines, "vbv_bound_bps=3360000"));
  CHECK(any_contains(r.lines, "bound_exceeds_cap=true"));
  CHECK(any_contains(r.lines,
                     "guarantees_window_cap=false"));
  CHECK(any_contains(
      r.lines, "guarantees_dual_checked=bound+dry_summary"));
  CHECK(any_contains(r.lines, "measured_window_bps=2850000"));
  CHECK(any_contains(r.lines, "measured_psnr_db=34.60"));
  CHECK(any_contains(r.lines, "real_encode=false"));
  CHECK(any_contains(r.lines, "held=true"));
  CHECK(any_contains(r.lines,
                     "legacy_failure_window_bps=3031632"));
  CHECK(any_contains(r.lines, "legacy_held=false"));
  CHECK(any_contains(r.lines,
                     "hardware_encode=NOT_VERIFIED"));
  CHECK(any_contains(r.lines, "real_gpu=NOT_VERIFIED"));
  // False-guarantee categories still written out,
  // never upgraded (advance29 dry lines ride along).
  CHECK(any_contains(
      r.lines,
      "M9_DRY_BATCH_ROTATE_GUARANTEES "
      "category=camera_motion "
      "guarantees_window_cap=false"));
  const VbvRotate2CameraEncode again =
      run_vbv_rotate2_camera_encode(dry_inputs(),
                                    camera_replay_obs());
  CHECK((again.ok() && again.hash == r.hash &&
        again.lines == r.lines));

  // Measured misses are verdicts, not refusals.
  VbvRotateEncodeObservation over = camera_replay_obs();
  over.measured_window_bps = 3'100'000;
  const VbvRotate2CameraEncode over_r =
      run_vbv_rotate2_camera_encode(dry_inputs(), over);
  CHECK((over_r.ok() && !over_r.window_within_cap &&
        !over_r.held && !over_r.guarantees_window_cap));
  VbvRotateEncodeObservation at_cap = camera_replay_obs();
  at_cap.measured_window_bps = 3'000'000;
  const VbvRotate2CameraEncode at_cap_r =
      run_vbv_rotate2_camera_encode(dry_inputs(), at_cap);
  CHECK((at_cap_r.ok() && at_cap_r.held &&
        !at_cap_r.guarantees_window_cap));
  VbvRotateEncodeObservation blurry = camera_replay_obs();
  blurry.measured_psnr_db = 28.5;
  const VbvRotate2CameraEncode blurry_r =
      run_vbv_rotate2_camera_encode(dry_inputs(), blurry);
  CHECK((blurry_r.ok() && !blurry_r.psnr_above_floor &&
        !blurry_r.held && blurry_r.window_within_cap));
}

void test_m9_rotate2_camera_refusals() {
  auto refused = [](const VbvRotateEncodeObservation& obs,
                    const char* needle) {
    const VbvRotate2CameraEncode r =
        run_vbv_rotate2_camera_encode(dry_inputs(), obs);
    CHECK(!r.ok());
    CHECK(r.lines.empty());  // no half verdict
    CHECK(r.hash == 0);
    CHECK(!r.held);
    CHECK(!r.guarantees_window_cap);
    if (!contains(r.error, needle))
      std::printf("m9 refusal error: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(r.legacy_failure_window_bps == 3'031'632);
    CHECK(!r.legacy_held);
    CHECK(r.legacy_retained);
  };
  {
    auto obs = camera_replay_obs();
    obs.category = "synthetic_static";  // index 4, not 5
    refused(obs, "CATEGORY_MISMATCH:rotation_index=5:"
                 "selected=camera_motion");
  }
  {
    // default_2m on the camera class refuses:
    // tight_2p5m is pinned.
    auto obs = camera_replay_obs();
    obs.bitrate_bps = 2'000'000;
    obs.maxrate_bps = 2'400'000;
    obs.bufsize_bits = 600'000;
    refused(obs, "PROFILE_MISMATCH:profile=tight_2p5m");
  }
  {
    // Upgrading guarantees refuses by name (dual
    // check: bound and dry summary both say false).
    auto obs = camera_replay_obs();
    obs.guarantees_window_cap = true;
    refused(obs, "GUARANTEES_MUST_BE_FALSE");
    const VbvRotate2CameraEncode r =
        run_vbv_rotate2_camera_encode(dry_inputs(), obs);
    CHECK(contains(r.error, "vbv_bound_bps=3360000"));
    CHECK(contains(r.error, "never_upgraded=true"));
  }
  {
    // Derived pan-crop posing as a capture refuses.
    auto obs = camera_replay_obs();
    obs.frame_source =
        "camera_motion_synthetic_derived_pan_crop_ppm_"
        "640x360_original_capture_not_fresh_per_frame_"
        "rerender";
    refused(obs, "FRAME_SOURCE_CAPTURE_CLAIM");
    auto obs2 = camera_replay_obs();
    obs2.frame_source =
        "camera_motion_synthetic_derived_camera_capture_"
        "ppm_not_original_capture_not_fresh_per_frame_"
        "rerender";
    refused(obs2, "FRAME_SOURCE_CAPTURE_CLAIM");
    auto obs3 = camera_replay_obs();
    obs3.frame_source =
        "synthetic_derived_original_frames_ppm_not_"
        "original_capture_not_fresh_per_frame_rerender";
    refused(obs3, "FRAME_SOURCE_CAPTURE_CLAIM");
  }
  {
    // Fresh-rerender claim on the derived path.
    auto obs = camera_replay_obs();
    obs.frame_source =
        "camera_motion_synthetic_derived_fresh_per_frame_"
        "rerender_ppm_not_original_capture";
    refused(obs, "FRAME_SOURCE_FRESH_CLAIM");
  }
  {
    // Missing disclosure tokens refuse by name.
    auto obs = camera_replay_obs();
    obs.frame_source = "camera_motion_pan_crop_ppm_640x360";
    refused(obs, "FRAME_SOURCE_UNDISCLOSED");
    auto obs2 = camera_replay_obs();
    obs2.frame_source =
        "synthetic_derived_pan_crop_ppm_not_fresh_per_"
        "frame_rerender";  // no not_original_capture
    refused(obs2, "FRAME_SOURCE_UNDISCLOSED");
    auto obs3 = camera_replay_obs();
    obs3.frame_source =
        "derived_pan_crop_ppm_not_original_capture_not_"
        "fresh_per_frame_rerender";  // no synthetic
    refused(obs3, "FRAME_SOURCE_UNDISCLOSED");
    auto obs4 = camera_replay_obs();
    obs4.frame_source =
        "synthetic_derived_pan_crop_ppm_not_original_"
        "capture";  // no not_fresh token
    refused(obs4, "FRAME_SOURCE_UNDISCLOSED");
  }
  {
    auto obs = camera_replay_obs();
    obs.real_encode = true;  // encoder stays replay
    refused(obs, "ENCODER_UNEXPECTED:real_encode=true");
  }
  {
    auto obs = camera_replay_obs();
    obs.encoder = "ffmpeg_libx264_strict_vbv";
    refused(obs, "ENCODER_UNEXPECTED:real_encode=false");
  }
  {
    auto wet = dry_input("wet");
    wet.dry_run = false;
    const VbvRotate2CameraEncode r =
        run_vbv_rotate2_camera_encode(
            {dry_input("dry-a"), wet}, camera_replay_obs());
    CHECK(!r.ok());
    CHECK(r.lines.empty());
    CHECK(contains(r.error, "ROTATE_REFUSED"));
    CHECK(contains(r.error, "DRY_BATCH_REFUSED"));
    CHECK(r.legacy_failure_window_bps == 3'031'632);
    CHECK(r.legacy_retained);
  }
}

// ---- M10 full chain, three localized tampers ----
void test_m10_full_chain_multi_localized() {
  TempDir tmp("wf_adv34_full_chain_multi");
  AvOffsetSvgBatchThreeTamperConfig cfg;
  cfg.tamper_ids = {"drift_zero", "drift_minus75",
                    "drift_plus300"};
  const AvOffsetSvgBatchFullChainMultiLocalized full =
      run_av_offset_svg_batch_full_chain_multi_localized(
          chain_items(), tmp.dir, cfg);
  CHECK(full.ok());
  if (!full.ok())
    std::printf("full chain error: %s\n", full.error.c_str());
  const std::vector<std::string> want_stages = {
      "export",        "index",
      "verify_clean",  "tamper_x3",
      "verify_refused", "localized_x3",
      "restore_x3",    "verify_restored",
      "audit_multi",   "cross_check",
      "reverify"};
  CHECK(full.stages == want_stages);
  CHECK(full.stages.size() == 11);
  CHECK(full.document_count == 5);
  CHECK(full.localized_ids ==
        (std::vector<std::string>{"drift_plus300",
                                  "drift_zero",
                                  "drift_minus75"}));
  CHECK(full.localized_index_positions ==
        (std::vector<std::int64_t>{0, 2, 4}));
  CHECK(full.tamper_offsets == full.chain.tamper_offsets);
  CHECK(full.tamper_offsets.size() == 3);
  CHECK(full.mismatched == 3);
  CHECK(full.unaffected == 2);
  CHECK(full.total_bytes == full.chain.exported.total_bytes);
  CHECK(full.verify_hash == full.chain.clean.hash);
  CHECK((full.chain.ok() && full.audit.ok() &&
        full.cross.ok()));
  CHECK(full.chain.stages.size() == 8);
  CHECK(full.audit.localized.size() == 3);
  CHECK(full.audit.mismatched == 3);
  CHECK(full.audit.unaffected == 2);
  CHECK(contains(full.audit.json, "\"localized_count\":3"));
  CHECK(contains(full.audit.json,
                 "wf.m10.svg_batch_tamper_audit_multi3.v1"));
  CHECK(full.cross.rows.size() == 5);
  CHECK(full.cross.hash_checked == 5);
  CHECK(full.cross.peak_checked == 5);
  CHECK(full.cross.mismatched == 3);
  CHECK(full.reverified.ok());
  CHECK(full.reverified.hash == full.chain.clean.hash);
  CHECK(full.reverified.hash == full.chain.restored.hash);
  const bool want_match[5] = {false, true, false, true,
                              false};
  for (std::size_t i = 0; i < full.cross.rows.size(); ++i) {
    CHECK(full.cross.rows[i].audit_match == want_match[i]);
    CHECK(full.cross.rows[i].localized == !want_match[i]);
  }
  // Directory left restored/clean after the chain.
  const AvOffsetSvgBatchVerification after =
      verify_av_offset_svg_batch(tmp.dir);
  CHECK((after.ok() && after.hash == full.verify_hash));
  for (const std::string& line : full.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(full.lines,
                     "M10_SVG_BATCH_FULL_CHAIN_MULTI_"
                     "LOCALIZED_STAGE stage=export "
                     "ok=true"));
  CHECK(any_contains(full.lines, "stage=tamper_x3 ok=true"));
  CHECK(any_contains(full.lines,
                     "stage=localized_x3 ok=true"));
  CHECK(any_contains(full.lines, "stage=restore_x3 ok=true"));
  CHECK(any_contains(full.lines, "stage=audit_multi ok=true"));
  CHECK(any_contains(full.lines, "stage=cross_check ok=true"));
  CHECK(any_contains(full.lines, "stage=reverify ok=true"));
  CHECK(any_contains(full.lines,
                     "M10_SVG_BATCH_FULL_CHAIN_MULTI_"
                     "LOCALIZED documents=5 stages=11"));
  CHECK(any_contains(full.lines,
                     "localized_ids=drift_plus300,"
                     "drift_zero,drift_minus75"));
  CHECK(any_contains(full.lines, "mismatched=3 unaffected=2"));
  CHECK(any_contains(full.lines, "reverified=true"));
  CHECK(any_contains(full.lines, "real_vsync=NOT_VERIFIED"));
  CHECK(any_contains(full.lines, "real_audio=NOT_VERIFIED"));
  CHECK(any_contains(full.lines, "real_gpu=NOT_VERIFIED"));
  // Deterministic: same items, fresh directory,
  // same stages/counts/offsets/verify hash (paths
  // inside the audit JSON differ, so the full hash
  // is not compared).
  TempDir tmp2("wf_adv34_full_chain_multi2");
  const AvOffsetSvgBatchFullChainMultiLocalized again =
      run_av_offset_svg_batch_full_chain_multi_localized(
          chain_items(), tmp2.dir, cfg);
  CHECK(again.ok());
  CHECK(again.stages == full.stages);
  CHECK(again.localized_ids == full.localized_ids);
  CHECK(again.tamper_offsets == full.tamper_offsets);
  CHECK(again.verify_hash == full.verify_hash);
  CHECK(again.total_bytes == full.total_bytes);
}

void test_m10_full_chain_multi_localized_refusals() {
  // Pre-write shape refusals: named, no
  // lines/stages, directory untouched.
  auto shape = [](const std::vector<std::string>& ids,
                  const char* name, const char* needle) {
    TempDir tmp(name);
    AvOffsetSvgBatchThreeTamperConfig cfg;
    cfg.tamper_ids = ids;
    const AvOffsetSvgBatchFullChainMultiLocalized full =
        run_av_offset_svg_batch_full_chain_multi_localized(
            chain_items(), tmp.dir, cfg);
    CHECK(!full.ok());
    CHECK(full.lines.empty());
    CHECK(full.stages.empty());
    CHECK(full.hash == 0);
    CHECK(contains(full.error, "CHAIN_REFUSED"));
    if (!contains(full.error, needle))
      std::printf("m10 shape error: %s (want %s)\n",
                  full.error.c_str(), needle);
    CHECK(contains(full.error, needle));
    CHECK(!fs::exists(tmp.dir));
  };
  shape({"drift_zero", "drift_zero", "drift_plus300"},
        "wf_adv34_full_dup", "TAMPER_ID_DUPLICATE");
  shape({"drift_zero", "drift_nope", "drift_plus300"},
        "wf_adv34_full_unknown", "TAMPER_ID_UNKNOWN");
  shape({"drift_zero", "drift_plus300"}, "wf_adv34_full_two",
        "TAMPER_COUNT_INVALID");
  shape({"drift_zero", "drift_plus300", "drift_minus75",
         "drift_minus200"},
        "wf_adv34_full_four", "TAMPER_COUNT_INVALID");
  {
    // Too few documents (3 tampered + 0 unaffected).
    TempDir tmp("wf_adv34_full_few");
    AvOffsetSvgBatchThreeTamperConfig cfg;
    cfg.tamper_ids = {"drift_zero", "drift_plus300",
                      "drift_minus75"};
    const auto items = chain_items();
    const AvOffsetSvgBatchFullChainMultiLocalized full =
        run_av_offset_svg_batch_full_chain_multi_localized(
            {items[0], items[2], items[4]}, tmp.dir, cfg);
    CHECK((!full.ok() && full.lines.empty() &&
          full.stages.empty()));
    CHECK(contains(full.error, "TOO_FEW_DOCUMENTS"));
    CHECK(!fs::exists(tmp.dir));
  }
  // Forged artifacts refuse through the three-
  // localized cross-check (no rows/lines).
  TempDir tmp("wf_adv34_full_forge");
  AvOffsetSvgBatchThreeTamperConfig cfg;
  cfg.tamper_ids = {"drift_zero", "drift_minus75",
                    "drift_plus300"};
  const AvOffsetSvgBatchFullChainMultiLocalized full =
      run_av_offset_svg_batch_full_chain_multi_localized(
          chain_items(), tmp.dir, cfg);
  CHECK(full.ok());
  auto forged_audit =
      [&full](const AvOffsetSvgBatchThreeTamperAuditJson& a,
              const char* needle) {
        const AvOffsetSvgBatchThreeLocalizedCrossCheck c =
            cross_check_av_offset_svg_batch_three_localized_audit_index(
                a, full.chain.exported);
        CHECK(!c.ok());
        CHECK(c.rows.empty());
        CHECK(c.lines.empty());
        CHECK(c.hash == 0);
        if (!contains(c.error, needle))
          std::printf("m10 forge error: %s (want %s)\n",
                      c.error.c_str(), needle);
        CHECK(contains(c.error, needle));
      };
  {
    auto a = full.audit;
    CHECK(replace_once(a.json,
                       "\"localized\":[{\"id\":"
                       "\"drift_plus300\"",
                       "\"localized\":[{\"id\":"
                       "\"drift_forged\""));
    forged_audit(a, "LOCALIZED_MISMATCH");
  }
  {
    auto a = full.audit;
    CHECK(replace_once(a.json, "\"match\":false",
                       "\"match\":true"));
    forged_audit(a, "AUDIT_MATCH_FLAG_INCONSISTENT");
  }
  {
    auto a = full.audit;
    CHECK(replace_once(a.json, "\"localized_count\":3",
                       "\"localized_count\":2"));
    forged_audit(a, "MISMATCH_COUNT_MISMATCH");
  }
  {
    auto a = full.audit;
    a.hash ^= 1u;
    forged_audit(a, "AUDIT_HASH_DRIFT");
  }
  {
    auto e = full.chain.exported;
    e.entries[1].hash ^= 1u;
    const AvOffsetSvgBatchThreeLocalizedCrossCheck c =
        cross_check_av_offset_svg_batch_three_localized_audit_index(
            full.audit, e);
    CHECK((!c.ok() && c.rows.empty() && c.lines.empty()));
    CHECK(contains(c.error, "HASH_MISMATCH"));
  }
  {
    auto e = full.chain.exported;
    CHECK(replace_once(
        e.index_json,
        "\"total_bytes\":" +
            std::to_string(full.chain.exported.total_bytes),
        "\"total_bytes\":1"));
    const AvOffsetSvgBatchThreeLocalizedCrossCheck c =
        cross_check_av_offset_svg_batch_three_localized_audit_index(
            full.audit, e);
    CHECK((!c.ok() && c.rows.empty() && c.lines.empty()));
    CHECK(contains(c.error, "TOTAL_BYTES_MISMATCH"));
  }
  {
    // Forged chain refuses through the audit
    // renderer with empty JSON (no half audit).
    auto chain = full.chain;
    chain.localized_ids[2] = "drift_forged";
    const AvOffsetSvgBatchThreeTamperAuditJson a =
        render_av_offset_svg_batch_three_tamper_audit_json(
            chain);
    CHECK((!a.ok() && a.json.empty() && a.lines.empty()));
    CHECK(contains(a.error, "MISMATCHED_SET_UNEXPECTED"));
  }
}

// ---- AICL event merge -> per-step text sequence ----
void test_aicl_event_merge_text_sequence() {
  const std::vector<AiclNavDetailMergedPruneStepInput>
      steps = prune_steps();
  CHECK(steps.size() == 15);
  const AiclEventMergeTextSequence seq =
      build_aicl_event_merge_text_sequence(steps);
  CHECK(seq.ok());
  if (!seq.ok())
    std::printf("aicl sequence error: %s\n",
                seq.error.c_str());
  CHECK(seq.step_count == 15);
  CHECK(seq.steps.size() == 15);
  CHECK(seq.event_count == 6);
  CHECK(seq.steps_with_events == 5);
  CHECK(seq.deduped_events == 4);
  CHECK(seq.detail_only_events == 2);
  CHECK(seq.expand_events == 3);
  CHECK(seq.collapse_events == 1);
  CHECK(seq.prune_events == 2);
  CHECK(!seq.ai_policy_widened);
  CHECK(!seq.a3_online_authorized);
  CHECK(!seq.merge.ai_policy_widened);
  CHECK(!seq.merge.a3_online_authorized);
  // Header + 15 step headers + 2*6 event lines +
  // sequence_hash + footer.
  CHECK(seq.line_count == 1 + 15 + 12 + 1 + 1);
  const std::vector<std::string> lines = split_lines(seq.text);
  CHECK(static_cast<std::int64_t>(lines.size()) ==
        seq.line_count);
  for (const std::string& line : lines)
    CHECK(line.size() == 100);
  std::printf("%s", seq.text.c_str());
  CHECK(contains(lines.front(),
                 "[EVENT MERGE TEXT SEQUENCE]"));
  CHECK(contains(lines.front(), "steps=15 events=6"));
  CHECK(contains(lines.front(), "a3_online_authorized=false"));
  CHECK(contains(lines.back(), "a3_online_authorized=false"));
  CHECK(contains(lines[lines.size() - 2], "sequence_hash="));
  CHECK(contains(lines[lines.size() - 2],
                 "sequence_hash_scope=lines_before_this_"
                 "line"));
  // sequence_hash verifiable from the text alone.
  std::string preimage;
  for (std::size_t i = 0; i + 2 < lines.size(); ++i) {
    preimage += lines[i];
    preimage += '\n';
  }
  CHECK(advance20_detail::fnv1a(preimage) ==
        seq.sequence_hash);
  CHECK(advance20_detail::fnv1a(seq.text) == seq.hash);
  // Per-step blocks: zero-event steps present with
  // seq=none; event steps carry seq range + marker.
  int step_headers = 0;
  int none_headers = 0;
  for (const std::string& line : lines) {
    if (line.rfind("[STEP ", 0) == 0) ++step_headers;
    if (contains(line, "seq=none marker=[-]")) ++none_headers;
  }
  CHECK(step_headers == 15);
  CHECK(none_headers == 10);
  CHECK(seq.steps[0].event_count == 0);
  CHECK(seq.steps[0].first_sequence == -1);
  CHECK(contains(seq.steps[0].text, "[STEP 0/15]"));
  CHECK(seq.steps[6].label == "enter-expand-hud");
  CHECK(seq.steps[6].event_count == 1);
  CHECK(seq.steps[6].first_sequence == 1);
  CHECK(seq.steps[6].last_sequence == 1);
  CHECK(contains(seq.steps[6].text, "kind=ENTER_EXPAND"));
  CHECK(contains(seq.steps[6].text, "marker=[v]"));
  CHECK(seq.steps[10].label == "enter-collapse-game");
  CHECK(contains(seq.steps[10].text,
                 "kind=ENTER_COLLAPSE"));
  CHECK(contains(seq.steps[10].text, "marker=[>]"));
  CHECK(seq.steps[13].label == "poll-healed-pruned");
  CHECK(seq.steps[13].event_count == 2);
  CHECK(seq.steps[13].first_sequence == 5);
  CHECK(seq.steps[13].last_sequence == 6);
  CHECK(contains(seq.steps[13].text,
                 "kind=ENTER_TOGGLE_PRUNED"));
  CHECK(contains(seq.steps[13].text, "marker=[x]"));
  // Event <-> text one-to-one: every merged event
  // verbatim appears exactly once as an event line,
  // in sequence order.
  std::size_t cursor = 0;
  for (const AiclDetailDiffMergedEvent& e : seq.merge.events) {
    bool found = false;
    for (std::size_t i = cursor; i < lines.size(); ++i) {
      std::string trimmed = lines[i];
      while (!trimmed.empty() && trimmed.back() == ' ')
        trimmed.pop_back();
      if (trimmed == "    event=" + e.event) {
        // Provenance line directly above names
        // seq/step/kind/marker.
        CHECK(contains(lines[i - 1],
                       "seq=" + std::to_string(e.sequence)));
        CHECK(contains(lines[i - 1],
                       "step_index=" +
                           std::to_string(e.step_index)));
        CHECK(contains(lines[i - 1], "kind=" + e.kind));
        CHECK(contains(lines[i - 1],
                       "marker=" +
                           aicl_event_merge_marker(e.kind)));
        cursor = i + 1;
        found = true;
        break;
      }
    }
    CHECK(found);
  }
  for (const std::string& line : seq.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(seq.lines,
                     "AICL_EVENT_MERGE_TEXT_EVENT seq=1"));
  CHECK(any_contains(seq.lines, "marker=[x]"));
  CHECK(any_contains(seq.lines,
                     "AICL_EVENT_MERGE_TEXT_SEQUENCE "
                     "steps=15"));
  CHECK(any_contains(seq.lines, "steps_with_events=5"));
  CHECK(any_contains(seq.lines,
                     "correspondence=event_text_one_to_one"));
  CHECK(any_contains(seq.lines,
                     "a3_online_authorized=false"));
  // Render overload over the same merge agrees;
  // rebuild is deterministic.
  const AiclEventMergeTextSequence rendered =
      render_aicl_event_merge_text_sequence(seq.merge);
  CHECK((rendered.ok() && rendered.text == seq.text &&
        rendered.hash == seq.hash &&
        rendered.sequence_hash == seq.sequence_hash));
  const AiclEventMergeTextSequence again =
      build_aicl_event_merge_text_sequence(steps);
  CHECK((again.ok() && again.hash == seq.hash &&
        again.text == seq.text && again.lines == seq.lines));
  // Width variant renders at exactly that width.
  AiclEventMergeTextSequenceConfig wide;
  wide.width = 140;
  const AiclEventMergeTextSequence wide_r =
      build_aicl_event_merge_text_sequence(steps, wide);
  CHECK(wide_r.ok());
  if (!wide_r.ok())
    std::printf("aicl wide error: %s\n", wide_r.error.c_str());
  for (const std::string& line : split_lines(wide_r.text))
    CHECK(line.size() == 140);
  CHECK(wide_r.event_count == 6);
}

void test_aicl_event_merge_text_sequence_refusals() {
  const AiclEventMergeTextSequence good =
      build_aicl_event_merge_text_sequence(prune_steps());
  CHECK(good.ok());
  auto refused_merge =
      [](const AiclDetailDiffEventMerge& merge,
         const AiclEventMergeTextSequenceConfig& cfg,
         const char* needle) {
        const AiclEventMergeTextSequence seq =
            render_aicl_event_merge_text_sequence(merge, cfg);
        CHECK(!seq.ok());
        CHECK(seq.text.empty());  // no half sequence
        CHECK(seq.steps.empty());
        CHECK(seq.lines.empty());
        CHECK(seq.hash == 0);
        CHECK(seq.sequence_hash == 0);
        if (!contains(seq.error, needle))
          std::printf("aicl sequence refusal: %s (want %s)\n",
                      seq.error.c_str(), needle);
        CHECK(contains(seq.error, needle));
        CHECK(!seq.ai_policy_widened);
        CHECK(!seq.a3_online_authorized);
      };
  const AiclEventMergeTextSequenceConfig cfg;
  {
    // Tampered verbatim event in the merge struct:
    // merge-text correspondence names it.
    auto merge = good.merge;
    merge.events[0].event =
        "ENTER_EXPAND:script:hud:expanded=9";
    refused_merge(merge, cfg, "EVENT_TEXT_CORRESPONDENCE");
  }
  {
    // Tampered merge text byte (width kept).
    auto merge = good.merge;
    const std::size_t at = merge.text.find("expanded=1");
    CHECK(at != std::string::npos);
    merge.text[at + 9] = '9';
    refused_merge(merge, cfg, "EVENT_TEXT_CORRESPONDENCE");
  }
  {
    // Sequence gap forged.
    auto merge = good.merge;
    merge.events[2].sequence = 99;
    refused_merge(merge, cfg, "EVENT_SEQUENCE_GAP");
  }
  {
    // Kind forged (marker table would drift).
    auto merge = good.merge;
    merge.events[0].kind = "ENTER_COLLAPSE";
    refused_merge(merge, cfg, "EVENT_KIND_SHAPE");
  }
  {
    // Count forged (diff_events no longer equals
    // deduped_events: shape check names it first).
    auto merge = good.merge;
    merge.deduped_events = 6;
    merge.detail_only_events = 0;
    refused_merge(merge, cfg, "MERGE_SHAPE");
  }
  {
    // A3 claim forged on the merge.
    auto merge = good.merge;
    merge.a3_online_authorized = true;
    refused_merge(merge, cfg, "MERGE_POLICY_WIDENED");
  }
  {
    // Width mismatch against the merge text.
    AiclEventMergeTextSequenceConfig narrow;
    narrow.width = 90;
    refused_merge(good.merge, narrow,
                  "MERGE_TEXT_LINE_SHAPE");
    AiclEventMergeTextSequenceConfig invalid;
    invalid.width = 40;
    refused_merge(good.merge, invalid, "WIDTH_INVALID:40");
  }
  {
    // Widened claim / upstream conflict refuse
    // through the inputs overload, no text.
    AiclEventMergeTextSequenceConfig widened;
    widened.ai_policy_widened = true;
    const AiclEventMergeTextSequence seq =
        build_aicl_event_merge_text_sequence(prune_steps(),
                                             widened);
    CHECK((!seq.ok() && seq.text.empty() &&
          seq.steps.empty()));
    CHECK(contains(seq.error, "AI_POLICY_WIDENED"));
    auto steps = prune_steps();
    steps[6].merged.nav.diff.expansion_changes[0].event =
        "ENTER_EXPAND:script:hud:expanded=9";
    const AiclEventMergeTextSequence conflict =
        build_aicl_event_merge_text_sequence(steps);
    CHECK((!conflict.ok() && conflict.text.empty()));
    CHECK(contains(conflict.error, "MERGE_REFUSED"));
    CHECK(contains(conflict.error, "EVENT_TEXT_CONFLICT"));
  }
}

// ---- M11 merged text + console rows report ----
void test_m11_merged_chain_console_report() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  const ImportBatchProgressReport reversed =
      make_stream_report(true);
  const ImportBatchMergedChainConsoleReport report =
      render_import_batch_merged_chain_console_report(
          {serial, reversed}, {1, 4});
  CHECK(report.ok());
  if (!report.ok())
    std::printf("m11 report error: %s\n",
                report.error.c_str());
  CHECK(report.formal_assets_present == 0);
  CHECK(report.toy_fixture_not_formal);
  CHECK(report.console.rows.size() == 5);
  CHECK(report.console_line_count == 8);
  CHECK(report.merged_line_count == report.merged.line_count);
  CHECK(report.chain_hash == report.console.chain_hash);
  CHECK(report.chain_hash == report.merged.chain_hash);
  CHECK(report.chain_hash != 0);
  CHECK(report.deterministic_hash ==
        report.merged.deterministic_hash);
  CHECK(report.merged_hash == report.merged.merged_hash);
  CHECK(report.deterministic_verdict);
  CHECK(report.per_run_hashes_equal);
  // Header + [1/3] + merged lines + [2/3] + 8
  // console lines + [3/3] + report_hash + footer.
  CHECK(report.line_count ==
        1 + 1 + report.merged_line_count + 1 + 8 + 1 + 1 + 1);
  const std::vector<std::string> lines =
      split_lines(report.text);
  CHECK(static_cast<std::int64_t>(lines.size()) ==
        report.line_count);
  for (const std::string& line : lines)
    CHECK(line.size() == 100);
  std::printf("%s", report.text.c_str());
  // Section order, exactly.
  CHECK(contains(lines[0], "[MERGED+CONSOLE REPORT]"));
  CHECK(contains(lines[0], "toy_fixture_not_formal=true"));
  CHECK(contains(lines[0], "formal_assets_present=0"));
  CHECK(contains(lines[1], "[1/3 ADVANCE33 MERGED TEXT]"));
  CHECK(contains(lines[2], "[CHAIN+DETERMINISTIC MERGED]"));
  const std::size_t console_section =
      2 + static_cast<std::size_t>(report.merged_line_count);
  CHECK(contains(lines[console_section],
                 "[2/3 ADVANCE32 CHAIN CONSOLE VERIFY "
                 "ROWS]"));
  CHECK(contains(lines[console_section + 1],
                 "[HASH CHAIN CONSOLE VERIFY]"));
  const char* want_names[5] = {"genesis_canonical",
                               "deterministic_report",
                               "stream_counts",
                               "terminal_table",
                               "verdict_footer"};
  for (std::size_t i = 0; i < 5; ++i) {
    // Console rows in [2/3] agree row-for-row with
    // the rows inside the advance33 merged text.
    CHECK(lines[console_section + 3 + i] ==
          report.console.rows[i]);
    CHECK(lines[console_section + 3 + i] == lines[6 + i]);
    CHECK(contains(lines[console_section + 3 + i],
                   want_names[i]));
    CHECK(contains(lines[console_section + 3 + i], " OK "));
  }
  const std::size_t verdict_at = console_section + 1 + 8;
  CHECK(contains(lines[verdict_at],
                 "[3/3 CONSOLIDATED VERDICT]"));
  char hex[17];
  std::snprintf(hex, sizeof(hex), "%016llx",
                static_cast<unsigned long long>(
                    report.chain_hash));
  CHECK(contains(lines[verdict_at], hex));
  std::snprintf(hex, sizeof(hex), "%016llx",
                static_cast<unsigned long long>(
                    report.deterministic_hash));
  CHECK(contains(lines[verdict_at], hex));
  CHECK(contains(lines[verdict_at + 1], "report_hash="));
  CHECK(contains(lines[verdict_at + 1],
                 "report_hash_scope=lines_before_this_"
                 "line"));
  CHECK(contains(lines.back(), "formal_assets_present=0"));
  CHECK(contains(lines.back(), "toy_fixture_not_formal=true"));
  CHECK(contains(lines.back(), "real_gpu=NOT_VERIFIED"));
  // report_hash verifiable from the text alone.
  std::string preimage;
  for (std::size_t i = 0; i < verdict_at + 1; ++i) {
    preimage += lines[i];
    preimage += '\n';
  }
  CHECK(advance20_detail::fnv1a(preimage) ==
        report.report_hash);
  CHECK(advance20_detail::fnv1a(report.text) == report.hash);
  for (const std::string& line : report.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(report.lines,
                     "M11_MERGED_CHAIN_CONSOLE_REPORT "
                     "workers=1,4 sections=3"));
  CHECK(any_contains(report.lines, "segment_rows=5 link_ok=5"));
  CHECK(any_contains(report.lines,
                     "rows_agree_merged_console=true"));
  CHECK(any_contains(report.lines,
                     "toy_fixture_not_formal=true"));
  CHECK(any_contains(report.lines,
                     "formal_assets_present=0"));
  // Live order excluded: serial+serial report text
  // identical to serial+reversed (hashes equal).
  const ImportBatchMergedChainConsoleReport live_free =
      render_import_batch_merged_chain_console_report(
          {serial, serial}, {1, 4});
  CHECK((live_free.ok() && live_free.text == report.text &&
        live_free.hash == report.hash &&
        live_free.report_hash == report.report_hash));
  // Explicit merged+console overload agrees.
  const ImportBatchMergedChainConsoleReport explicit_r =
      render_import_batch_merged_chain_console_report(
          report.merged, report.console);
  CHECK((explicit_r.ok() && explicit_r.text == report.text));
  // Width variant renders at exactly that width.
  ImportBatchMergedChainConsoleReportConfig wide;
  wide.width = 140;
  const ImportBatchMergedChainConsoleReport wide_r =
      render_import_batch_merged_chain_console_report(
          {serial, reversed}, {1, 4}, wide);
  CHECK(wide_r.ok());
  if (!wide_r.ok())
    std::printf("m11 wide error: %s\n", wide_r.error.c_str());
  CHECK(wide_r.chain_hash != 0);
  CHECK(wide_r.report_hash != 0);
  CHECK(wide_r.deterministic_verdict ==
        report.deterministic_verdict);
  for (const std::string& line : split_lines(wide_r.text))
    CHECK(line.size() == 140);
}

void test_m11_merged_chain_console_report_refusals() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  const ImportBatchMergedChainConsoleReport good =
      render_import_batch_merged_chain_console_report(
          {serial, make_stream_report(true)}, {1, 4});
  CHECK(good.ok());
  auto refused_pair =
      [](const ImportBatchChainDeterministicMerged& merged,
         const ImportBatchHashChainConsole& console,
         const ImportBatchMergedChainConsoleReportConfig& cfg,
         const char* needle) {
        const ImportBatchMergedChainConsoleReport r =
            render_import_batch_merged_chain_console_report(
                merged, console, cfg);
        CHECK(!r.ok());
        CHECK(r.text.empty());  // no text on forgery
        CHECK(r.lines.empty());
        CHECK(r.hash == 0);
        CHECK(r.report_hash == 0);
        if (!contains(r.error, needle))
          std::printf("m11 refusal error: %s (want %s)\n",
                      r.error.c_str(), needle);
        CHECK(contains(r.error, needle));
        CHECK(r.formal_assets_present == 0);
      };
  const ImportBatchMergedChainConsoleReportConfig cfg;
  {
    // Tampered console row.
    auto console = good.console;
    console.rows[2][60] =
        console.rows[2][60] == 'x' ? 'y' : 'x';
    refused_pair(good.merged, console, cfg,
                 "CONSOLE_ROW_DISAGREE:segment=2");
  }
  {
    // Tampered merged text byte (width kept):
    // merged_hash preimage names it.
    auto merged = good.merged;
    const std::size_t at = merged.text.find("canonical");
    CHECK(at != std::string::npos);
    merged.text[at] = 'C';
    refused_pair(merged, good.console, cfg,
                 "MERGED_HASH_DRIFT");
  }
  {
    // Forged merged_hash struct field.
    auto merged = good.merged;
    merged.merged_hash ^= 1u;
    refused_pair(merged, good.console, cfg,
                 "MERGED_VERDICT_DRIFT");
  }
  {
    // Console from a different chain hash.
    auto console = good.console;
    console.chain_hash ^= 1u;
    refused_pair(good.merged, console, cfg,
                 "CHAIN_HASH_DISAGREE");
  }
  {
    auto merged = good.merged;
    merged.formal_assets_present = 1;
    refused_pair(merged, good.console, cfg,
                 "FORMAL_ASSETS_PRESENT");
    auto console = good.console;
    console.formal_assets_present = 2;
    refused_pair(good.merged, console, cfg,
                 "FORMAL_ASSETS_PRESENT");
    ImportBatchMergedChainConsoleReportConfig forged;
    forged.formal_assets_present = 1;
    refused_pair(good.merged, good.console, forged,
                 "FORMAL_ASSETS_PRESENT");
  }
  {
    ImportBatchMergedChainConsoleReportConfig narrow;
    narrow.width = 80;
    refused_pair(good.merged, good.console, narrow,
                 "WIDTH_INVALID:80");
    // Width in range but not the artifacts' width.
    ImportBatchMergedChainConsoleReportConfig mismatch;
    mismatch.width = 140;
    refused_pair(good.merged, good.console, mismatch,
                 "MERGED_LINE_SHAPE");
    ImportBatchMergedChainConsoleReportConfig unasserted;
    unasserted.toy_fixture_not_formal = false;
    refused_pair(good.merged, good.console, unasserted,
                 "TOY_FIXTURE_NOT_ASSERTED");
  }
  {
    // Workers other than {1,4} refuse upstream.
    const ImportBatchMergedChainConsoleReport r =
        render_import_batch_merged_chain_console_report(
            {serial, serial}, {1, 2});
    CHECK((!r.ok() && r.text.empty() && r.lines.empty()));
    CHECK(contains(r.error, "WORKERS_1_4_REQUIRED"));
    // Nonzero formal report refuses, no text.
    const ImportBatchMergedChainConsoleReport r2 =
        render_import_batch_merged_chain_console_report(
            {make_stream_report(false, 1), serial}, {1, 4});
    CHECK((!r2.ok() && r2.text.empty()));
    CHECK(contains(r2.error, "FORMAL"));
  }
}

}  // namespace

int main() {
  test_m9_rotate2_camera();
  test_m9_rotate2_camera_refusals();
  test_m10_full_chain_multi_localized();
  test_m10_full_chain_multi_localized_refusals();
  test_aicl_event_merge_text_sequence();
  test_aicl_event_merge_text_sequence_refusals();
  test_m11_merged_chain_console_report();
  test_m11_merged_chain_console_report_refusals();
  std::printf(
      "advance34 checks=%d failures=%d "
      "formal_assets_present=0 a3_online_authorized=false "
      "real_gpu=NOT_VERIFIED\n",
      g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
