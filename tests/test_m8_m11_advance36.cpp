// M8-M11 advance thirty-sixth-cut tests (2026-12-26):
// M9 rotating spot-check second round fresh class
// at rotation_index=7 (camera_fresh_rerender,
// tight_2p5m pinned, VBV bound 3360000 > cap
// 3000000, guarantees_window_cap=false dual-checked
// against bound + dry summary, guarantees upgrade
// refuses by name and is never upgraded;
// observation replayed explicitly real_encode=
// false -- the real ffmpeg encode over per-frame
// re-rendered synthetic scene frames runs in the
// demo; fresh-only disclosure with
// not_advance26_tri_frames required, advance26 tri
// / capture / derived / not_fresh claims refuse by
// name, complexity mandatory, legacy red 3031632
// retained held=false, measured misses are
// held=false verdicts), M10 multi3 raw-artifact
// cross-check (audit x index x entries, advance35)
// joined to the advance34 full chain (export ->
// index -> verify_clean -> tamper_x3 ->
// verify_refused -> localized_x3 -> restore_x3 ->
// verify_restored -> audit_multi ->
// cross_check_artifacts -> reverify, mismatched=3,
// neighbours match; forged artifacts refuse by
// name with no lines/stages, directory restored),
// AICL advance35 cross-check folded into the
// advance34 event-stream text sequence as one
// fixed-width merged text ([1/2] cross verbatim,
// [2/2] event sequence verbatim, merged_hash
// scope, a3_online_authorized=false footer last;
// tampered sequence / widened policy refuse with
// no text), M11 advance35 full-segment verify
// joined to the advance34 console merged report as
// one fixed-width text ([1/2] verify verbatim,
// [2/2] merged report verbatim, merged_hash scope,
// formal_assets_present=0 footer last, toy fixture
// not formal, workers=1/4; tampered segment/report
// or formal claim refuses with no text).
// Self-contained main (single TU, no Catch). CPU
// software layer only; real GPU / vsync / audio /
// hardware encode NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance36.cpp -pthread -o /tmp/t36
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance36.h"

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

// ---- M10 three-document tamper chain fixtures ----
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


// ---- M9 rotating second-round fresh encode ----
// Observation replay (real_encode=false) in the
// shape of the demo's real per-frame re-rendered
// synthetic-scene encode; never claimed as one
// here, and never the advance26 tri frames. The
// real ffmpeg encode runs in the demo.
VbvRotate2FreshEncodeInput fresh_replay_input() {
  VbvRotate2FreshEncodeInput in;
  VbvRotateEncodeObservation& obs = in.obs;
  obs.category = "camera_fresh_rerender";
  obs.frame_source =
      "camera_fresh_rerender_fresh_per_frame_rerender_"
      "synthetic_cpu_scene_640x360_not_derived_not_"
      "capture_not_advance26_tri_frames";
  obs.real_encode = false;
  obs.encoder = "observation_replay";
  obs.bitrate_bps = 2'500'000;  // tight_2p5m
  obs.maxrate_bps = 2'800'000;
  obs.bufsize_bits = 560'000;  // bound 3360000 > cap
  obs.window_cap_bps = 3'000'000;
  obs.measured_window_bps = 2'820'000;
  obs.measured_avg_bps = 2'410'000;
  obs.measured_psnr_db = 35.60;
  obs.psnr_floor_db = 30.0;
  obs.frames = 96;
  obs.width = 640;
  obs.height = 360;
  obs.fps = 24;
  obs.guarantees_window_cap = false;  // bound > cap
  in.fresh_per_frame_rerender = true;
  in.complexity_mean = 2.9140;
  in.complexity_peak = 3.8020;
  in.complexity_min = 2.1050;
  in.complexity_pairs = 95;  // frames - 1
  return in;
}

void test_m9_rotate2_fresh() {
  const char* want_rotation[8] = {
      "synthetic_static", "camera_motion", "beach_v17",
      "camera_fresh_rerender", "synthetic_static",
      "camera_motion", "beach_v17",
      "camera_fresh_rerender"};
  for (int i = 0; i < 8; ++i)
    CHECK(vbv_rotate_category(i) == want_rotation[i]);
  CHECK(kVbvRotate2FreshBoundBps == 3'360'000);
  CHECK(kVbvRotate2FreshBoundBps > kVbvRotateWindowCapBps);
  CHECK(std::string(kVbvRotate2FreshProfile) ==
        "tight_2p5m");
  const VbvRotate2FreshEncode r =
      run_vbv_rotate2_fresh_encode(dry_inputs(),
                                   fresh_replay_input());
  CHECK(r.ok());
  if (!r.ok()) {
    std::printf("m9 rotate2 fresh error: %s\n",
                r.error.c_str());
    return;
  }
  CHECK(r.rotate.ok());
  CHECK(r.rotate.rotation_index == 7);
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
  CHECK(!r.guarantees_window_cap);  // bound > cap
  CHECK(!r.rotate.guarantees_window_cap);
  CHECK(r.vbv_bound_bps == 3'360'000);
  CHECK(r.window_cap_bps == 3'000'000);
  CHECK(r.complexity_measured);
  CHECK(r.complexity_pairs == 95);
  CHECK(r.legacy_failure_window_bps == 3'031'632);
  CHECK(!r.legacy_held);
  CHECK(r.legacy_retained);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(r.lines, "M9_ROTATE2_FRESH_ENCODE "
                              "rotation_index=7"));
  CHECK(any_contains(r.lines, "rotation_round=2"));
  CHECK(any_contains(
      r.lines, "selected_category=camera_fresh_rerender"));
  CHECK(any_contains(r.lines, "profile=tight_2p5m"));
  CHECK(any_contains(r.lines,
                     "fresh_per_frame_rerender=true"));
  CHECK(any_contains(r.lines, "synthetic=true"));
  CHECK(any_contains(r.lines, "derived=false"));
  CHECK(any_contains(r.lines, "capture=false"));
  CHECK(any_contains(r.lines,
                     "advance26_tri_frames=false"));
  CHECK(any_contains(r.lines,
                     "not_advance26_tri_frames"));
  CHECK(any_contains(r.lines, "vbv_bound_bps=3360000"));
  CHECK(any_contains(r.lines, "bound_exceeds_cap=true"));
  CHECK(any_contains(r.lines,
                     "guarantees_window_cap=false"));
  CHECK(any_contains(
      r.lines, "guarantees_dual_checked=bound+dry_summary"));
  CHECK(any_contains(r.lines, "never_upgraded=true"));
  CHECK(any_contains(r.lines,
                     "measured_window_bps=2820000"));
  CHECK(any_contains(r.lines, "measured_psnr_db=35.60"));
  CHECK(any_contains(r.lines, "complexity_mean=2.9140"));
  CHECK(any_contains(r.lines, "complexity_pairs=95"));
  CHECK(any_contains(r.lines,
                     "reference_advance26_mean=3.3811"));
  CHECK(any_contains(r.lines, "reference_only=true"));
  CHECK(any_contains(r.lines, "real_encode=false"));
  CHECK(any_contains(r.lines, "held=true"));
  CHECK(any_contains(r.lines,
                     "legacy_failure_window_bps=3031632"));
  CHECK(any_contains(r.lines, "legacy_held=false"));
  CHECK(any_contains(r.lines, "legacy_retained=true"));
  CHECK(any_contains(r.lines,
                     "hardware_encode=NOT_VERIFIED"));
  CHECK(any_contains(r.lines, "real_gpu=NOT_VERIFIED"));
  CHECK(r.hash != 0);
  const VbvRotate2FreshEncode again =
      run_vbv_rotate2_fresh_encode(dry_inputs(),
                                   fresh_replay_input());
  CHECK((again.ok() && again.hash == r.hash &&
        again.lines == r.lines));
  // Measured window over cap: held=false verdict,
  // not a refusal (guarantees=false is honest).
  {
    auto in = fresh_replay_input();
    in.obs.measured_window_bps = 3'120'000;
    const VbvRotate2FreshEncode over =
        run_vbv_rotate2_fresh_encode(dry_inputs(), in);
    CHECK((over.ok() && !over.window_within_cap &&
          !over.held && !over.guarantees_window_cap));
    CHECK(over.legacy_failure_window_bps == 3'031'632);
    CHECK((over.legacy_retained && !over.legacy_held));
  }
  // Exactly at cap still holds.
  {
    auto in = fresh_replay_input();
    in.obs.measured_window_bps = 3'000'000;
    const VbvRotate2FreshEncode at_cap =
        run_vbv_rotate2_fresh_encode(dry_inputs(), in);
    CHECK((at_cap.ok() && at_cap.held &&
          at_cap.window_within_cap));
  }
  // PSNR below floor: held=false verdict.
  {
    auto in = fresh_replay_input();
    in.obs.measured_psnr_db = 28.50;
    const VbvRotate2FreshEncode blurry =
        run_vbv_rotate2_fresh_encode(dry_inputs(), in);
    CHECK((blurry.ok() && !blurry.psnr_above_floor &&
          !blurry.held));
  }
}

void test_m9_rotate2_fresh_refusals() {
  auto refused = [](const VbvRotate2FreshEncodeInput& in,
                    const char* needle) {
    const VbvRotate2FreshEncode r =
        run_vbv_rotate2_fresh_encode(dry_inputs(), in);
    CHECK(!r.ok());
    CHECK(r.lines.empty());  // no half verdict
    CHECK(r.hash == 0);
    CHECK(!r.held);
    CHECK(!r.guarantees_window_cap);
    CHECK(!r.complexity_measured);
    if (!contains(r.error, needle))
      std::printf("m9 refusal: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(contains(r.error, "M9_ROTATE2_FRESH_ENCODE_"));
    CHECK(r.legacy_failure_window_bps == 3'031'632);
    CHECK(!r.legacy_held);
    CHECK(r.legacy_retained);
    CHECK(r.vbv_bound_bps == 3'360'000);
    CHECK(r.window_cap_bps == 3'000'000);
  };
  {
    // Guarantees upgrade claim: named refusal,
    // dual check written out, never upgraded.
    auto in = fresh_replay_input();
    in.obs.guarantees_window_cap = true;
    refused(in, "GUARANTEES_UPGRADE_REFUSED");
    const VbvRotate2FreshEncode r =
        run_vbv_rotate2_fresh_encode(dry_inputs(), in);
    CHECK(contains(r.error, "vbv_bound_bps=3360000"));
    CHECK(contains(r.error, "window_cap_bps=3000000"));
    CHECK(contains(r.error, "bound_exceeds_cap=true"));
    CHECK(contains(r.error,
                   "guarantees_window_cap=false"));
    CHECK(contains(r.error, "bound+dry_summary"));
    CHECK(contains(r.error, "never_upgraded=true"));
  }
  {
    auto in = fresh_replay_input();
    in.obs.bitrate_bps = 2'000'000;  // default_2m
    in.obs.maxrate_bps = 2'400'000;
    in.obs.bufsize_bits = 600'000;
    refused(in, "PROFILE_MISMATCH");
    auto in2 = fresh_replay_input();
    in2.obs.category = "beach_v17";
    refused(in2, "CATEGORY_MISMATCH");
  }
  {
    // Derived claim / not_fresh / derived conflict:
    // fresh-only slot.
    auto in = fresh_replay_input();
    in.fresh_per_frame_rerender = false;
    refused(in, "FRAME_SOURCE_NOT_FRESH");
    auto in2 = fresh_replay_input();
    in2.obs.frame_source =
        "camera_fresh_rerender_synthetic_derived_ppm_"
        "not_fresh_per_frame_rerender_not_advance26_tri_"
        "frames";
    refused(in2, "FRAME_SOURCE_MODE_CONFLICT");
    auto in3 = fresh_replay_input();
    in3.obs.frame_source =
        "camera_fresh_rerender_fresh_per_frame_rerender_"
        "synthetic_derived_ppm_not_advance26_tri_frames";
    refused(in3, "FRAME_SOURCE_DERIVED_CONFLICT");
  }
  {
    // Advance26 tri impersonation, both spellings.
    auto in = fresh_replay_input();
    in.obs.frame_source =
        "camera_fresh_rerender_fresh_per_frame_rerender_"
        "synthetic_advance26_tri_frames";
    refused(in, "FRAME_SOURCE_ADVANCE26_TRI_CLAIM");
    auto in2 = fresh_replay_input();
    in2.obs.frame_source =
        "camera_fresh_rerender_fresh_per_frame_rerender_"
        "synthetic_tri_vulkan_frames";
    refused(in2, "FRAME_SOURCE_ADVANCE26_TRI_CLAIM");
    auto in3 = fresh_replay_input();
    in3.obs.frame_source =
        "camera_fresh_rerender_fresh_per_frame_rerender_"
        "synthetic_original_capture_not_advance26_tri_"
        "frames";
    refused(in3, "FRAME_SOURCE_CAPTURE_CLAIM");
    // Missing the not-tri disclosure token.
    auto in4 = fresh_replay_input();
    in4.obs.frame_source =
        "camera_fresh_rerender_fresh_per_frame_rerender_"
        "synthetic_cpu_scene_640x360_not_derived_not_"
        "capture";
    refused(in4, "FRAME_SOURCE_UNDISCLOSED");
    auto in5 = fresh_replay_input();
    in5.obs.frame_source = "fresh_ppm";
    refused(in5, "FRAME_SOURCE_UNDISCLOSED");
  }
  {
    // Complexity mandatory and shape-checked.
    auto in = fresh_replay_input();
    in.complexity_mean = 0.0;
    in.complexity_peak = 0.0;
    in.complexity_min = 0.0;
    in.complexity_pairs = 0;
    refused(in, "COMPLEXITY_MISSING");
    auto in2 = fresh_replay_input();
    in2.complexity_pairs = 94;  // != frames-1
    refused(in2, "COMPLEXITY_SHAPE_INVALID");
    auto in3 = fresh_replay_input();
    in3.complexity_peak = 1.0;  // peak < mean
    refused(in3, "COMPLEXITY_SHAPE_INVALID");
    auto in4 = fresh_replay_input();
    in4.complexity_min = 9.0;  // min > mean
    refused(in4, "COMPLEXITY_SHAPE_INVALID");
  }
  {
    // Replay impersonation, both directions.
    auto in = fresh_replay_input();
    in.obs.real_encode = true;  // encoder stays replay
    refused(in, "REPLAY_POSES_AS_REAL");
    auto in2 = fresh_replay_input();
    in2.obs.encoder = "ffmpeg_libx264_strict_vbv";
    refused(in2, "REAL_ENCODER_WITHOUT_REAL_ENCODE");
    auto in3 = fresh_replay_input();
    in3.obs.real_encode = true;
    in3.obs.encoder = "some_other_encoder";
    refused(in3, "ROTATE_REFUSED");
  }
  {
    // Empty dry batch refuses through advance29.
    const VbvRotate2FreshEncode r =
        run_vbv_rotate2_fresh_encode({},
                                     fresh_replay_input());
    CHECK((!r.ok() && r.lines.empty() && r.hash == 0));
    CHECK(contains(r.error, "ROTATE_REFUSED"));
    CHECK(contains(r.error, "DRY_BATCH_REFUSED"));
    CHECK(r.legacy_failure_window_bps == 3'031'632);
    CHECK((r.legacy_retained && !r.legacy_held));
  }
}

// ---- M10 multi3 cross x full chain ----
AvOffsetSvgBatchMulti3AuditArtifacts artifacts_of(
    const AvOffsetSvgBatchFullChainMultiLocalized& full) {
  AvOffsetSvgBatchMulti3AuditArtifacts artifacts;
  artifacts.audit_json = full.audit.json;
  artifacts.index_json = full.chain.exported.index_json;
  artifacts.entries = full.chain.exported.entries;
  artifacts.expected_verify_hash = full.verify_hash;
  return artifacts;
}
AvOffsetSvgBatchThreeTamperConfig multi3_cfg() {
  AvOffsetSvgBatchThreeTamperConfig cfg;
  cfg.tamper_ids = {"drift_zero", "drift_minus75",
                    "drift_plus300"};
  return cfg;
}

void test_m10_multi3_cross_fullchain() {
  TempDir tmp("wf_adv36_multi3_cross_fullchain");
  const AvOffsetSvgBatchMulti3CrossFullChain r =
      run_av_offset_svg_batch_multi3_cross_fullchain(
          chain_items(), tmp.dir, multi3_cfg());
  CHECK(r.ok());
  if (!r.ok()) {
    std::printf("m10 cross fullchain error: %s\n",
                r.error.c_str());
    return;
  }
  CHECK(r.full.ok());
  CHECK(r.cross.ok());
  CHECK(r.reverified.ok());
  CHECK(r.stages ==
        av_offset_svg_batch_multi3_cross_fullchain_stages());
  CHECK(r.stages.size() == 11);
  CHECK(r.stages.front() == "export");
  CHECK(r.stages[1] == "index");
  CHECK(r.stages[2] == "verify_clean");
  CHECK(r.stages[3] == "tamper_x3");
  CHECK(r.stages[5] == "localized_x3");
  CHECK(r.stages[6] == "restore_x3");
  CHECK(r.stages[8] == "audit_multi");
  CHECK(r.stages[9] == "cross_check_artifacts");
  CHECK(r.stages.back() == "reverify");
  CHECK(r.document_count == 5);
  CHECK(r.mismatched == 3);
  CHECK(r.unaffected == 2);
  CHECK(r.cross.mismatched == 3);
  CHECK(r.cross.hash_checked == 5);
  CHECK(r.cross.peak_checked == 5);
  CHECK(r.cross.rows.size() == 5);
  CHECK(r.localized_ids ==
        (std::vector<std::string>{"drift_plus300",
                                  "drift_zero",
                                  "drift_minus75"}));
  CHECK(r.localized_index_positions ==
        (std::vector<std::int64_t>{0, 2, 4}));
  CHECK(r.tamper_offsets == r.full.tamper_offsets);
  CHECK(r.total_bytes == r.full.total_bytes);
  CHECK(r.total_bytes == r.cross.total_bytes);
  CHECK(r.verify_hash == r.full.verify_hash);
  CHECK(r.verify_hash == r.cross.verify_hash);
  CHECK(r.reverified.hash == r.verify_hash);
  CHECK(r.reverified.total_bytes == r.total_bytes);
  CHECK(r.reverified.documents.size() == 5);
  CHECK(r.hash != 0);
  const bool want_match[5] = {false, true, false, true,
                              false};
  for (std::size_t i = 0; i < r.cross.rows.size(); ++i) {
    const auto& row = r.cross.rows[i];
    CHECK(row.index_position ==
          static_cast<std::int64_t>(i));
    CHECK(row.audit_match == want_match[i]);
    CHECK(row.localized == !want_match[i]);
    if (row.localized)
      CHECK(row.tamper_offset == r.tamper_offsets[i / 2]);
    else
      CHECK(row.tamper_offset == -1);
  }
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(
      r.lines,
      "M10_SVG_BATCH_MULTI3_CROSS_FULLCHAIN documents=5"));
  CHECK(any_contains(r.lines, "stages=11"));
  CHECK(any_contains(
      r.lines,
      "stage_list=export,index,verify_clean,tamper_x3,"
      "verify_refused,localized_x3,restore_x3,"
      "verify_restored,audit_multi,"
      "cross_check_artifacts,reverify"));
  CHECK(any_contains(r.lines,
                     "localized_ids=drift_plus300,"
                     "drift_zero,drift_minus75"));
  CHECK(any_contains(r.lines,
                     "localized_index_positions=0,2,4"));
  CHECK(any_contains(r.lines,
                     "mismatched=3 unaffected=2"));
  CHECK(any_contains(r.lines, "neighbours_match=true"));
  CHECK(any_contains(r.lines,
                     "artifacts_trusted_structs=false"));
  CHECK(any_contains(r.lines, "reverified=true"));
  CHECK(any_contains(r.lines,
                     "post_cross_reverify=true"));
  CHECK(any_contains(r.lines,
                     "peak_bucket_index_rederived=false"));
  CHECK(any_contains(r.lines, "real_vsync=NOT_VERIFIED"));
  CHECK(any_contains(r.lines, "real_audio=NOT_VERIFIED"));
  CHECK(any_contains(r.lines, "real_gpu=NOT_VERIFIED"));
  CHECK(any_contains(
      r.lines,
      "M10_SVG_BATCH_MULTI3_CROSS_FULLCHAIN_STAGE "
      "stage=cross_check_artifacts ok=true"));
  CHECK(any_contains(
      r.lines,
      "M10_SVG_BATCH_MULTI3_CROSS_FULLCHAIN_STAGE "
      "stage=reverify ok=true"));
  // Directory left restored/clean after the chain.
  const AvOffsetSvgBatchVerification after =
      verify_av_offset_svg_batch(tmp.dir);
  CHECK((after.ok() && after.hash == r.verify_hash));
  // From-full overload over the same artifacts
  // agrees exactly (hash + lines + stages).
  const AvOffsetSvgBatchMulti3CrossFullChain again =
      cross_av_offset_svg_batch_multi3_fullchain_from_full(
          r.full, artifacts_of(r.full), tmp.dir,
          AvOffsetSvgBatchVerifyConfig{});
  CHECK((again.ok() && again.hash == r.hash &&
        again.lines == r.lines && again.stages == r.stages));
}

void test_m10_multi3_cross_fullchain_refusals() {
  TempDir tmp("wf_adv36_multi3_forge");
  const AvOffsetSvgBatchFullChainMultiLocalized full =
      run_av_offset_svg_batch_full_chain_multi_localized(
          chain_items(), tmp.dir, multi3_cfg());
  CHECK(full.ok());
  if (!full.ok()) return;
  auto refused = [&full, &tmp](
                     const AvOffsetSvgBatchMulti3AuditArtifacts&
                         artifacts,
                     const char* needle) {
    const AvOffsetSvgBatchMulti3CrossFullChain r =
        cross_av_offset_svg_batch_multi3_fullchain_from_full(
            full, artifacts, tmp.dir,
            AvOffsetSvgBatchVerifyConfig{});
    CHECK(!r.ok());
    CHECK(r.lines.empty());   // no half chain
    CHECK(r.stages.empty());  // no half chain
    CHECK(r.hash == 0);
    CHECK(r.document_count == 0);
    CHECK(r.mismatched == 0);
    CHECK(r.verify_hash == 0);
    if (!contains(r.error, needle))
      std::printf("m10 refusal: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(contains(r.error,
                   "M10_SVG_BATCH_MULTI3_CROSS_FULLCHAIN_"));
    // Directory still restored/clean: forgery probes
    // never touch disk.
    const AvOffsetSvgBatchVerification after =
        verify_av_offset_svg_batch(tmp.dir);
    CHECK((after.ok() && after.hash == full.verify_hash));
  };
  {
    // Forged audit field (mismatched count).
    auto artifacts = artifacts_of(full);
    CHECK(replace_once(artifacts.audit_json,
                       "\"mismatched\":3",
                       "\"mismatched\":2"));
    refused(artifacts, "CROSS_REFUSED");
  }
  {
    // Forged index total_bytes.
    auto artifacts = artifacts_of(full);
    const std::string from = "\"total_bytes\":" +
        std::to_string(full.total_bytes);
    const std::string to = "\"total_bytes\":" +
        std::to_string(full.total_bytes + 1);
    CHECK(replace_once(artifacts.index_json, from, to));
    refused(artifacts, "TOTAL_BYTES_MISMATCH");
  }
  {
    // Forged entry hash.
    auto artifacts = artifacts_of(full);
    artifacts.entries[1].hash ^= 1u;
    refused(artifacts, "HASH_MISMATCH");
  }
  {
    // Forged entry peak bucket.
    auto artifacts = artifacts_of(full);
    artifacts.entries[3].peak_bucket_index += 1;
    refused(artifacts, "PEAK_BUCKET_MISMATCH");
  }
  {
    // Expected verify hash disagreement is named
    // before the cross even runs.
    auto artifacts = artifacts_of(full);
    artifacts.expected_verify_hash ^= 1u;
    refused(artifacts, "EXPECTED_VERIFY_HASH_DISAGREE");
  }
  {
    // Tamper config forgery through the one-call
    // chain: two ids refuse, directory untouched
    // shape (no lines/stages).
    TempDir tmp2("wf_adv36_multi3_badcfg");
    AvOffsetSvgBatchThreeTamperConfig cfg;
    cfg.tamper_ids = {"drift_zero", "drift_plus300"};
    const AvOffsetSvgBatchMulti3CrossFullChain r =
        run_av_offset_svg_batch_multi3_cross_fullchain(
            chain_items(), tmp2.dir, cfg);
    CHECK(!r.ok());
    CHECK(r.lines.empty());
    CHECK(r.stages.empty());
    CHECK(r.hash == 0);
    CHECK(contains(r.error, "FULL_CHAIN_REFUSED"));
    CHECK(contains(r.error, "TAMPER_COUNT_INVALID"));
  }
  {
    // Duplicate tamper ids refuse by name too.
    TempDir tmp3("wf_adv36_multi3_dupcfg");
    AvOffsetSvgBatchThreeTamperConfig cfg;
    cfg.tamper_ids = {"drift_zero", "drift_zero",
                      "drift_plus300"};
    const AvOffsetSvgBatchMulti3CrossFullChain r =
        run_av_offset_svg_batch_multi3_cross_fullchain(
            chain_items(), tmp3.dir, cfg);
    CHECK((!r.ok() && r.lines.empty() && r.stages.empty()));
    CHECK(contains(r.error, "TAMPER_ID_DUPLICATE"));
  }
}

// ---- AICL cross x event text merge ----
void test_aicl_cross_event_text_merge() {
  const std::vector<AiclNavDetailMergedPruneStepInput>
      steps = prune_steps();
  CHECK(steps.size() == 15);
  const AiclEventMergeTextSequence sequence =
      build_aicl_event_merge_text_sequence(steps);
  CHECK(sequence.ok());
  const AiclCrossEventTextMerge merged =
      merge_aicl_cross_check_event_text(sequence, steps);
  CHECK(merged.ok());
  if (!merged.ok()) {
    std::printf("aicl merge error: %s\n",
                merged.error.c_str());
    return;
  }
  CHECK(merged.cross.ok());
  CHECK(merged.step_count == 15);
  CHECK(merged.event_count == 6);
  CHECK(merged.diff_events == 4);
  CHECK(merged.deduped_events == 4);
  CHECK(merged.detail_only_events == 2);
  CHECK(merged.expand_events == 3);
  CHECK(merged.collapse_events == 1);
  CHECK(merged.prune_events == 2);
  CHECK(merged.expand_events + merged.collapse_events +
            merged.prune_events ==
        merged.event_count);
  CHECK(merged.deduped_events +
            merged.detail_only_events ==
        merged.event_count);
  CHECK(merged.sequence_hash == sequence.sequence_hash);
  CHECK(!merged.ai_policy_widened);
  CHECK(!merged.a3_online_authorized);
  CHECK(!merged.cross.a3_online_authorized);
  CHECK(merged.cross_line_count == merged.cross.line_count);
  CHECK(merged.sequence_line_count == sequence.line_count);
  // header + [1/2] + cross + [2/2] + sequence +
  // merged_hash + hash pair + footer.
  CHECK(merged.line_count ==
        1 + 1 + merged.cross_line_count + 1 +
            merged.sequence_line_count + 1 + 1 + 1);
  const std::vector<std::string> lines =
      split_lines(merged.text);
  CHECK(static_cast<std::int64_t>(lines.size()) ==
        merged.line_count);
  for (const std::string& line : lines)
    CHECK(line.size() == 100);
  std::printf("%s", merged.text.c_str());
  CHECK(contains(lines.front(),
                 "[CROSS EVENT TEXT MERGE] steps=15 "
                 "events=6"));
  CHECK(contains(lines.front(),
                 "a3_online_authorized=false"));
  CHECK(contains(lines[1], "[1/2] TEXT X DIFF CROSS"));
  CHECK(contains(lines[2],
                 "[TEXT SEQUENCE x DIFF CROSS]"));
  const std::size_t seq_header =
      static_cast<std::size_t>(2 + merged.cross_line_count);
  CHECK(contains(lines[seq_header],
                 "[2/2] EVENT TEXT SEQUENCE"));
  CHECK(contains(lines[seq_header + 1],
                 "[EVENT MERGE TEXT SEQUENCE]"));
  CHECK(contains(lines[lines.size() - 3],
                 "merged_hash="));
  CHECK(contains(lines[lines.size() - 3],
                 "scope=lines_before_merged_hash_line"));
  CHECK(contains(lines[lines.size() - 2],
                 "sequence_hash="));
  CHECK(contains(lines[lines.size() - 2], "cross_hash="));
  CHECK(contains(lines.back(),
                 "ai_policy_widened=false"));
  CHECK(contains(lines.back(),
                 "a3_online_authorized=false"));
  CHECK(contains(lines.back(), "gui=false"));
  // Verbatim halves: cross lines and sequence lines
  // appear byte-identical inside the merged text.
  const std::vector<std::string> cross_lines =
      split_lines(merged.cross.text);
  for (std::size_t i = 0; i < cross_lines.size(); ++i)
    CHECK(lines[2 + i] == cross_lines[i]);
  const std::vector<std::string> sequence_lines =
      split_lines(sequence.text);
  for (std::size_t i = 0; i < sequence_lines.size(); ++i)
    CHECK(lines[seq_header + 1 + i] == sequence_lines[i]);
  // merged_hash re-derived from the text alone:
  // FNV-1a over every line before the merged_hash
  // line, each with its newline.
  {
    std::string scope;
    for (std::size_t i = 0; i + 3 < lines.size(); ++i) {
      scope += lines[i];
      scope += '\n';
    }
    CHECK(advance20_detail::fnv1a(scope) ==
          merged.merged_hash);
  }
  CHECK(merged.hash == advance20_detail::fnv1a(merged.text));
  CHECK(merged.merged_hash != 0);
  for (const std::string& line : merged.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(merged.lines,
                     "AICL_CROSS_EVENT_TEXT_MERGE steps=15 "
                     "events=6"));
  CHECK(any_contains(merged.lines, "diff_events=4"));
  CHECK(any_contains(merged.lines,
                     "sequence_hash_reverified=true"));
  CHECK(any_contains(
      merged.lines,
      "merged_hash_scope=lines_before_merged_hash_line"));
  CHECK(any_contains(merged.lines,
                     "ai_policy_widened=false"));
  CHECK(any_contains(merged.lines,
                     "a3_online_authorized=false"));
  // Inputs overload agrees exactly.
  const AiclCrossEventTextMerge via_inputs =
      build_aicl_cross_event_text_merge(steps);
  CHECK((via_inputs.ok() && via_inputs.hash == merged.hash &&
        via_inputs.text == merged.text &&
        via_inputs.merged_hash == merged.merged_hash));
}

void test_aicl_cross_event_text_merge_refusals() {
  const std::vector<AiclNavDetailMergedPruneStepInput>
      steps = prune_steps();
  const AiclEventMergeTextSequence sequence =
      build_aicl_event_merge_text_sequence(steps);
  CHECK(sequence.ok());
  auto refused = [&steps](
                     const AiclEventMergeTextSequence& seq,
                     const AiclCrossEventTextMergeConfig& cfg,
                     const char* needle) {
    const AiclCrossEventTextMerge m =
        merge_aicl_cross_check_event_text(seq, steps, cfg);
    CHECK(!m.ok());
    CHECK(m.text.empty());  // no half merge text
    CHECK(m.lines.empty());
    CHECK(m.hash == 0);
    CHECK(m.merged_hash == 0);
    CHECK(m.line_count == 0);
    if (!contains(m.error, needle))
      std::printf("aicl merge refusal: %s (want %s)\n",
                  m.error.c_str(), needle);
    CHECK(contains(m.error, needle));
    CHECK(contains(m.error, "AICL_CROSS_EVENT_TEXT_MERGE_"));
    CHECK(!m.a3_online_authorized);
    CHECK(!m.ai_policy_widened);
  };
  const AiclCrossEventTextMergeConfig cfg;
  {
    // Tampered sequence text byte: cross refuses.
    AiclEventMergeTextSequence tampered = sequence;
    const std::size_t at =
        tampered.text.find("ENTER_EXPAND");
    CHECK(at != std::string::npos);
    tampered.text[at] = 'X';
    refused(tampered, cfg, "CROSS_REFUSED");
  }
  {
    // Forged sequence hash.
    AiclEventMergeTextSequence forged = sequence;
    forged.sequence_hash ^= 1u;
    refused(forged, cfg, "CROSS_REFUSED");
  }
  {
    // Widened policy claim, both entry points.
    AiclCrossEventTextMergeConfig widened;
    widened.ai_policy_widened = true;
    refused(sequence, widened, "AI_POLICY_WIDENED");
    const AiclCrossEventTextMerge m =
        build_aicl_cross_event_text_merge(steps, widened);
    CHECK((!m.ok() && m.text.empty() && m.lines.empty()));
    CHECK(contains(m.error, "AI_POLICY_WIDENED"));
    CHECK(!m.a3_online_authorized);
  }
  {
    // Sequence claiming A3 authorization.
    AiclEventMergeTextSequence claimed = sequence;
    claimed.a3_online_authorized = true;
    refused(claimed, cfg, "POLICY_WIDENED");
  }
  {
    // Width out of range / width drift vs sequence.
    AiclCrossEventTextMergeConfig narrow;
    narrow.width = 40;
    refused(sequence, narrow, "WIDTH_INVALID");
    AiclCrossEventTextMergeConfig drift;
    drift.width = 120;  // sequence built at 100
    refused(sequence, drift, "CROSS_REFUSED");
  }
  {
    // Refused sequence input.
    AiclEventMergeTextSequence bad;
    bad.error = "FORGED_SEQUENCE";
    refused(bad, cfg, "SEQUENCE_REFUSED");
  }
}

// ---- M11 full verify x console merged report ----
void test_m11_full_verify_console_merged_report() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  const ImportBatchProgressReport reversed =
      make_stream_report(true);
  const ImportBatchFullVerifyConsoleMergedReport merged =
      render_import_batch_full_verify_console_merged_report(
          {serial, reversed}, {1, 4});
  CHECK(merged.ok());
  if (!merged.ok()) {
    std::printf("m11 merged error: %s\n",
                merged.error.c_str());
    return;
  }
  CHECK(merged.verify.ok());
  CHECK(merged.report.ok());
  CHECK(merged.segment_count == 5);
  CHECK(merged.section_count == 3);
  CHECK(merged.verify.segments.size() == 5);
  CHECK(merged.chain_hash != 0);
  CHECK(merged.chain_hash == merged.report.chain_hash);
  CHECK(merged.chain_hash == merged.verify.chain_hash);
  CHECK(merged.verify.segments.back().hash ==
        merged.chain_hash);
  CHECK(merged.deterministic_hash ==
        merged.report.deterministic_hash);
  CHECK(merged.report_hash == merged.report.report_hash);
  CHECK(merged.report_hash == merged.verify.report_hash);
  CHECK(merged.deterministic_verdict);
  CHECK(merged.per_run_hashes_equal);
  CHECK(merged.toy_fixture_not_formal);
  CHECK(merged.formal_assets_present == 0);
  CHECK(merged.verify_line_count ==
        merged.verify.line_count);
  CHECK(merged.report_line_count ==
        merged.report.line_count);
  // header + [1/2] + verify + [2/2] + report +
  // merged_hash + hash pair + formal footer.
  CHECK(merged.line_count ==
        1 + 1 + merged.verify_line_count + 1 +
            merged.report_line_count + 1 + 1 + 1);
  const std::vector<std::string> lines =
      split_lines(merged.text);
  CHECK(static_cast<std::int64_t>(lines.size()) ==
        merged.line_count);
  for (const std::string& line : lines)
    CHECK(line.size() == 100);
  std::printf("%s", merged.text.c_str());
  CHECK(contains(lines.front(),
                 "[FULL VERIFY X MERGED REPORT] "
                 "segments=5"));
  CHECK(contains(lines.front(), "formal_assets_present=0"));
  CHECK(contains(lines.front(),
                 "toy_fixture_not_formal=true"));
  CHECK(contains(lines[1], "[1/2] FULL SEGMENT VERIFY"));
  CHECK(contains(lines[2],
                 "[MERGED REPORT x CHAIN FULL VERIFY]"));
  const std::size_t report_header =
      static_cast<std::size_t>(2 + merged.verify_line_count);
  CHECK(contains(lines[report_header],
                 "[2/2] CONSOLE MERGED REPORT"));
  CHECK(contains(lines[lines.size() - 3], "merged_hash="));
  CHECK(contains(lines[lines.size() - 3],
                 "scope=lines_before_merged_hash_line"));
  CHECK(contains(lines[lines.size() - 2], "chain_hash="));
  CHECK(contains(lines[lines.size() - 2], "report_hash="));
  CHECK(contains(lines.back(), "formal_assets_present=0"));
  CHECK(contains(lines.back(),
                 "toy_fixture_not_formal=true"));
  CHECK(contains(lines.back(), "real_gpu=NOT_VERIFIED"));
  // Verbatim halves byte-identical inside the merge.
  const std::vector<std::string> verify_lines =
      split_lines(merged.verify.text);
  for (std::size_t i = 0; i < verify_lines.size(); ++i)
    CHECK(lines[2 + i] == verify_lines[i]);
  const std::vector<std::string> report_lines =
      split_lines(merged.report.text);
  for (std::size_t i = 0; i < report_lines.size(); ++i)
    CHECK(lines[report_header + 1 + i] == report_lines[i]);
  // merged_hash re-derived from the text alone.
  {
    std::string scope;
    for (std::size_t i = 0; i + 3 < lines.size(); ++i) {
      scope += lines[i];
      scope += '\n';
    }
    CHECK(advance20_detail::fnv1a(scope) ==
          merged.merged_hash);
  }
  CHECK(merged.hash ==
        advance20_detail::fnv1a(merged.text));
  CHECK(merged.merged_hash != 0);
  const char* want_names[5] = {"genesis_canonical",
                               "deterministic_report",
                               "stream_counts",
                               "terminal_table",
                               "verdict_footer"};
  for (std::size_t i = 0; i < merged.verify.segments.size();
       ++i) {
    const auto& row = merged.verify.segments[i];
    CHECK(row.index == static_cast<std::int64_t>(i));
    CHECK(row.name == want_names[i]);
    CHECK(row.link_ok);
    CHECK(row.console_row_ok);
    CHECK(row.payload_bytes > 0);
  }
  for (const std::string& line : merged.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(
      merged.lines,
      "IMPORT_BATCH_FULL_VERIFY_CONSOLE_MERGED_REPORT "
      "segments=5 sections=3"));
  CHECK(any_contains(merged.lines,
                     "report_hash_reverified=true"));
  CHECK(any_contains(
      merged.lines,
      "merged_hash_scope=lines_before_merged_hash_line"));
  CHECK(any_contains(merged.lines,
                     "deterministic_verdict=true"));
  CHECK(any_contains(merged.lines,
                     "per_run_hashes_equal=true"));
  CHECK(any_contains(merged.lines,
                     "toy_fixture_not_formal=true"));
  CHECK(any_contains(merged.lines,
                     "formal_assets_present=0"));
  CHECK(any_contains(merged.lines,
                     "real_gpu=NOT_VERIFIED"));
  // Explicit report + segments agree with the
  // reports overload exactly.
  const ImportBatchMergedChainConsoleReport report =
      render_import_batch_merged_chain_console_report(
          {serial, reversed}, {1, 4});
  CHECK(report.ok());
  const ImportBatchProgressStreamHashChain chain =
      render_import_batch_progress_stream_hash_chain(
          {serial, reversed}, {1, 4});
  CHECK(chain.ok());
  const ImportBatchFullVerifyConsoleMergedReport explicit_m =
      render_import_batch_full_verify_console_merged_report(
          report, chain.segments);
  CHECK((explicit_m.ok() &&
        explicit_m.hash == merged.hash &&
        explicit_m.text == merged.text &&
        explicit_m.merged_hash == merged.merged_hash));
  // Reversed report order (workers 4 then 1 shape)
  // still merges to the same text: deterministic.
  const ImportBatchFullVerifyConsoleMergedReport swapped =
      render_import_batch_full_verify_console_merged_report(
          {reversed, serial}, {1, 4});
  CHECK((swapped.ok() && swapped.hash == merged.hash &&
        swapped.text == merged.text));
}

void test_m11_full_verify_console_merged_report_refusals() {
  const ImportBatchMergedChainConsoleReport report =
      render_import_batch_merged_chain_console_report(
          {make_stream_report(), make_stream_report(true)},
          {1, 4});
  CHECK(report.ok());
  const ImportBatchProgressStreamHashChain chain =
      render_import_batch_progress_stream_hash_chain(
          {make_stream_report(), make_stream_report(true)},
          {1, 4});
  CHECK(chain.ok());
  auto refused = [&report](
                     const ImportBatchMergedChainConsoleReport& r,
                     const std::vector<
                         ImportBatchHashChainSegment>& segments,
                     const ImportBatchFullVerifyConsoleMergedReportConfig&
                         cfg,
                     const char* needle) {
    const ImportBatchFullVerifyConsoleMergedReport m =
        render_import_batch_full_verify_console_merged_report(
            r, segments, cfg);
    CHECK(!m.ok());
    CHECK(m.text.empty());  // tamper: no text
    CHECK(m.lines.empty());
    CHECK(m.hash == 0);
    CHECK(m.merged_hash == 0);
    CHECK(m.line_count == 0);
    CHECK(m.segment_count == 0);
    if (!contains(m.error, needle))
      std::printf("m11 merged refusal: %s (want %s)\n",
                  m.error.c_str(), needle);
    CHECK(contains(m.error, needle));
    CHECK(contains(
        m.error,
        "IMPORT_BATCH_FULL_VERIFY_CONSOLE_MERGED_REPORT_"));
    CHECK(m.formal_assets_present == 0);
    (void)report;
  };
  const ImportBatchFullVerifyConsoleMergedReportConfig cfg;
  // Tampering ANY segment payload refuses by name.
  for (std::size_t i = 0; i < chain.segments.size(); ++i) {
    auto segments = chain.segments;
    segments[i].payload += "x";
    refused(report, segments, cfg, "FULL_VERIFY_REFUSED");
    const ImportBatchFullVerifyConsoleMergedReport m =
        render_import_batch_full_verify_console_merged_report(
            report, segments, cfg);
    CHECK(contains(m.error, "SEGMENT_HASH_MISMATCH"));
    CHECK(contains(m.error,
                   "segment=" + std::to_string(i)));
  }
  {
    auto segments = chain.segments;
    segments[2].prev_hash ^= 1u;
    refused(report, segments, cfg, "SEGMENT_PREV_MISMATCH");
    auto segments2 = chain.segments;
    segments2[3].hash ^= 1u;
    refused(report, segments2, cfg, "SEGMENT_HASH_MISMATCH");
    auto segments3 = chain.segments;
    segments3[1].name = "forged_segment";
    refused(report, segments3, cfg, "SEGMENT_NAME_MISMATCH");
    auto segments4 = chain.segments;
    segments4.pop_back();
    refused(report, segments4, cfg, "FULL_VERIFY_REFUSED");
  }
  {
    // Tampered report text / forged formal count in
    // the report struct refuse with no text.
    ImportBatchMergedChainConsoleReport tampered = report;
    const std::size_t at =
        tampered.text.find("formal_assets_present=0");
    CHECK(at != std::string::npos);
    tampered.text[at + 22] = '1';
    refused(tampered, chain.segments, cfg,
            "FULL_VERIFY_REFUSED");
    ImportBatchMergedChainConsoleReport forged = report;
    forged.formal_assets_present = 1;
    refused(forged, chain.segments, cfg,
            "FORMAL_ASSETS_PRESENT");
    ImportBatchMergedChainConsoleReport unasserted = report;
    unasserted.toy_fixture_not_formal = false;
    refused(unasserted, chain.segments, cfg,
            "FORMAL_ASSETS_PRESENT");
  }
  {
    // Formal claim / toy unasserted / width drift in
    // cfg refuse before anything renders.
    ImportBatchFullVerifyConsoleMergedReportConfig formal;
    formal.formal_assets_present = 2;
    refused(report, chain.segments, formal,
            "FORMAL_ASSETS_PRESENT");
    ImportBatchFullVerifyConsoleMergedReportConfig toy;
    toy.toy_fixture_not_formal = false;
    refused(report, chain.segments, toy,
            "TOY_FIXTURE_NOT_ASSERTED");
    ImportBatchFullVerifyConsoleMergedReportConfig narrow;
    narrow.width = 40;
    refused(report, chain.segments, narrow,
            "WIDTH_INVALID");
    ImportBatchFullVerifyConsoleMergedReportConfig drift;
    drift.width = 120;  // report built at 100
    refused(report, chain.segments, drift,
            "FULL_VERIFY_REFUSED");
  }
  {
    // Workers other than {1,4} refuse by name.
    const ImportBatchFullVerifyConsoleMergedReport m =
        render_import_batch_full_verify_console_merged_report(
            {make_stream_report(), make_stream_report(true)},
            {2, 4});
    CHECK((!m.ok() && m.text.empty() && m.lines.empty()));
    CHECK(contains(m.error, "WORKERS_1_4_REQUIRED"));
    CHECK(m.formal_assets_present == 0);
    const ImportBatchFullVerifyConsoleMergedReport m2 =
        render_import_batch_full_verify_console_merged_report(
            {make_stream_report()}, {1});
    CHECK((!m2.ok() && m2.text.empty()));
    CHECK(contains(m2.error, "WORKERS_1_4_REQUIRED"));
    // Formal claim through the reports overload.
    ImportBatchFullVerifyConsoleMergedReportConfig formal;
    formal.formal_assets_present = 1;
    const ImportBatchFullVerifyConsoleMergedReport m3 =
        render_import_batch_full_verify_console_merged_report(
            {make_stream_report(), make_stream_report(true)},
            {1, 4}, formal);
    CHECK((!m3.ok() && m3.text.empty()));
    CHECK(contains(m3.error, "FORMAL_ASSETS_PRESENT"));
  }
}

}  // namespace

int main() {
  test_m9_rotate2_fresh();
  test_m9_rotate2_fresh_refusals();
  test_m10_multi3_cross_fullchain();
  test_m10_multi3_cross_fullchain_refusals();
  test_aicl_cross_event_text_merge();
  test_aicl_cross_event_text_merge_refusals();
  test_m11_full_verify_console_merged_report();
  test_m11_full_verify_console_merged_report_refusals();
  std::printf(
      "advance36 checks=%d failures=%d "
      "formal_assets_present=0 a3_online_authorized=false "
      "real_gpu=NOT_VERIFIED\n",
      g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
