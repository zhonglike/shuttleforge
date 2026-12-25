// M8-M11 advance thirty-fifth-cut tests (2026-12-26):
// M9 rotating spot-check second round beach class
// at rotation_index=6 (default_2m peak fallback
// pinned, VBV bound 3000000 == cap 3000000,
// guarantees_window_cap=true dual-checked against
// bound + dry summary, never downgraded;
// observation replayed explicitly real_encode=
// false -- the real ffmpeg encode runs in the
// demo; synthetic+derived+not_original_capture+
// not_fresh_per_frame_rerender disclosure required,
// capture/fake-fresh/replay-impersonation claims
// refuse by name, legacy red 3031632 retained
// held=false, measured misses are held=false
// verdicts), M10 three-localized audit artifacts
// cross-checked from the raw bytes (audit_multi(3)
// JSON schema wf.m10.svg_batch_tamper_audit_
// multi3.v1 x export index JSON x entries, exactly
// three mismatched, neighbours match, counts/
// stages/tamper_error/verify_hash crossed, forged
// fields refuse by name with no rows/lines), AICL
// advance34 text sequence crossed step by step
// against the advance27/33 diff event stream
// (event<->text<->diff one-to-one, expand/collapse/
// prune counts, sequence_hash re-verified;
// AiPolicy offline, a3_online_authorized=false),
// M11 advance34 merged report (three sections)
// crossed against the advance31 five-segment hash
// chain with full per-segment verification (prev/
// hash/payload/order/final, report_hash scope,
// formal_assets_present=0 footer last, toy fixture
// not formal, workers=1/4, tamper any segment or
// section refuses with no text).
// Self-contained main (single TU, no Catch). CPU
// software layer only; real GPU / vsync / audio /
// hardware encode NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance35.cpp -pthread -o /tmp/t35
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance35.h"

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

// ---- M9 rotating second-round beach encode ----
// Observation replay (real_encode=false) in the
// shape of the demo's real derived pan-crop encode;
// never claimed as one here. The real ffmpeg
// encode runs in the demo.
VbvRotateEncodeObservation beach_replay_obs() {
  VbvRotateEncodeObservation obs;
  obs.category = "beach_v17";
  obs.frame_source =
      "beach_v17_synthetic_derived_pan_crop_ppm_"
      "640x360_not_original_capture_not_fresh_per_frame_"
      "rerender";
  obs.real_encode = false;
  obs.encoder = "observation_replay";
  obs.bitrate_bps = 2'000'000;  // default_2m
  obs.maxrate_bps = 2'400'000;
  obs.bufsize_bits = 600'000;  // bound 3000000 == cap
  obs.window_cap_bps = 3'000'000;
  obs.measured_window_bps = 2'750'000;
  obs.measured_avg_bps = 1'920'000;
  obs.measured_psnr_db = 36.40;
  obs.psnr_floor_db = 30.0;
  obs.frames = 96;
  obs.width = 640;
  obs.height = 360;
  obs.fps = 24;
  obs.guarantees_window_cap = true;  // bound == cap
  return obs;
}

void test_m9_rotate2_beach() {
  const char* want_rotation[8] = {
      "synthetic_static", "camera_motion", "beach_v17",
      "camera_fresh_rerender", "synthetic_static",
      "camera_motion", "beach_v17",
      "camera_fresh_rerender"};
  for (std::int64_t i = 0; i < 8; ++i)
    CHECK(vbv_rotate_category(i) == want_rotation[i]);
  CHECK(kVbvRotate2BeachBoundBps == 3'000'000);
  CHECK(kVbvRotate2BeachBoundBps == kVbvRotateWindowCapBps);
  CHECK(std::string(kVbvRotate2BeachProfile) == "default_2m");
  const VbvRotate2BeachEncode r =
      run_vbv_rotate2_beach_encode(dry_inputs(),
                                   beach_replay_obs());
  CHECK(r.ok());
  if (!r.ok()) std::printf("m9 error: %s\n", r.error.c_str());
  CHECK(r.rotate.ok());
  CHECK(r.rotate.rotation_index == 6);
  CHECK(r.rotate.selected_category == "beach_v17");
  CHECK(r.rotate.dry.encode_runs == 0);
  CHECK(r.rotate.dry.render_runs == 0);
  CHECK(!r.real_encode);  // replay, explicit
  CHECK(r.rotate.encode_runs == 0);
  CHECK(r.profile_name == "default_2m");
  CHECK(r.window_within_cap);
  CHECK(r.psnr_above_floor);
  CHECK(r.held);
  // Bound equals cap: guarantees true, dual-checked
  // against bound and dry summary.
  CHECK(r.guarantees_window_cap);
  CHECK(r.rotate.guarantees_window_cap);
  CHECK(r.vbv_bound_bps == 3'000'000);
  CHECK(r.window_cap_bps == 3'000'000);
  CHECK(r.legacy_failure_window_bps == 3'031'632);
  CHECK(!r.legacy_held);
  CHECK(r.legacy_retained);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(r.lines,
                     "M9_ROTATE2_BEACH_ENCODE "
                     "rotation_index=6 rotation_round=2 "
                     "selected_category=beach_v17 "
                     "profile=default_2m peak_fallback=true"));
  CHECK(any_contains(r.lines,
                     "synthetic=true derived=true "
                     "pan_crop=true"));
  CHECK(any_contains(r.lines, "original_capture=false"));
  CHECK(any_contains(r.lines, "camera_capture=false"));
  CHECK(any_contains(r.lines,
                     "original_beach_v17_frames=false"));
  CHECK(any_contains(r.lines,
                     "fresh_per_frame_rerender=false"));
  CHECK(any_contains(r.lines, "vbv_bound_bps=3000000"));
  CHECK(any_contains(r.lines, "bound_equals_cap=true"));
  CHECK(any_contains(r.lines,
                     "guarantees_window_cap=true"));
  CHECK(any_contains(
      r.lines, "guarantees_dual_checked=bound+dry_summary"));
  CHECK(any_contains(r.lines, "measured_window_bps=2750000"));
  CHECK(any_contains(r.lines, "measured_psnr_db=36.40"));
  CHECK(any_contains(r.lines, "real_encode=false"));
  CHECK(any_contains(r.lines, "held=true"));
  CHECK(any_contains(r.lines,
                     "legacy_failure_window_bps=3031632"));
  CHECK(any_contains(r.lines, "legacy_held=false"));
  CHECK(any_contains(r.lines, "legacy_retained=true"));
  CHECK(any_contains(r.lines,
                     "hardware_encode=NOT_VERIFIED"));
  CHECK(any_contains(r.lines, "real_gpu=NOT_VERIFIED"));
  const VbvRotate2BeachEncode again =
      run_vbv_rotate2_beach_encode(dry_inputs(),
                                   beach_replay_obs());
  CHECK((again.ok() && again.hash == r.hash &&
        again.lines == r.lines));

  // Measured misses are verdicts, not refusals;
  // guarantees stays true (bound == cap) either way.
  VbvRotateEncodeObservation over = beach_replay_obs();
  over.measured_window_bps = 3'100'000;
  const VbvRotate2BeachEncode over_r =
      run_vbv_rotate2_beach_encode(dry_inputs(), over);
  CHECK((over_r.ok() && !over_r.window_within_cap &&
        !over_r.held && over_r.guarantees_window_cap));
  CHECK(over_r.legacy_failure_window_bps == 3'031'632);
  CHECK((over_r.legacy_retained && !over_r.legacy_held));
  VbvRotateEncodeObservation at_cap = beach_replay_obs();
  at_cap.measured_window_bps = 3'000'000;
  const VbvRotate2BeachEncode at_cap_r =
      run_vbv_rotate2_beach_encode(dry_inputs(), at_cap);
  CHECK((at_cap_r.ok() && at_cap_r.held &&
        at_cap_r.guarantees_window_cap));
  VbvRotateEncodeObservation blurry = beach_replay_obs();
  blurry.measured_psnr_db = 28.5;
  const VbvRotate2BeachEncode blurry_r =
      run_vbv_rotate2_beach_encode(dry_inputs(), blurry);
  CHECK((blurry_r.ok() && !blurry_r.psnr_above_floor &&
        !blurry_r.held && blurry_r.window_within_cap));
}

void test_m9_rotate2_beach_refusals() {
  auto refused = [](const VbvRotateEncodeObservation& obs,
                    const char* needle) {
    const VbvRotate2BeachEncode r =
        run_vbv_rotate2_beach_encode(dry_inputs(), obs);
    CHECK(!r.ok());
    CHECK(r.lines.empty());  // no half verdict
    CHECK(r.hash == 0);
    CHECK(!r.held);
    CHECK(!r.guarantees_window_cap);
    if (!contains(r.error, needle))
      std::printf("m9 refusal error: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    // Legacy red retained on every refusal too.
    CHECK(r.legacy_failure_window_bps == 3'031'632);
    CHECK(!r.legacy_held);
    CHECK(r.legacy_retained);
    CHECK(r.vbv_bound_bps == 3'000'000);
    CHECK(r.window_cap_bps == 3'000'000);
  };
  {
    auto obs = beach_replay_obs();
    obs.category = "camera_motion";  // index 5, not 6
    refused(obs, "CATEGORY_MISMATCH:rotation_index=6:"
                 "selected=beach_v17");
    auto obs2 = beach_replay_obs();
    obs2.category = "camera_fresh_rerender";  // index 7
    refused(obs2, "CATEGORY_MISMATCH");
  }
  {
    // tight_2p5m on the beach class refuses:
    // default_2m peak fallback is pinned.
    auto obs = beach_replay_obs();
    obs.bitrate_bps = 2'500'000;
    obs.maxrate_bps = 2'800'000;
    obs.bufsize_bits = 560'000;
    obs.guarantees_window_cap = false;
    refused(obs, "PROFILE_MISMATCH:profile=default_2m");
    auto obs2 = beach_replay_obs();
    obs2.window_cap_bps = 2'900'000;
    refused(obs2, "PROFILE_MISMATCH");
  }
  {
    // Downgrading guarantees refuses by name (dual
    // check: bound and dry summary both say true).
    auto obs = beach_replay_obs();
    obs.guarantees_window_cap = false;
    refused(obs, "GUARANTEES_MUST_BE_TRUE");
    const VbvRotate2BeachEncode r =
        run_vbv_rotate2_beach_encode(dry_inputs(), obs);
    CHECK(contains(r.error, "vbv_bound_bps=3000000"));
    CHECK(contains(r.error, "bound_equals_cap=true"));
    CHECK(contains(r.error, "never_downgraded=true"));
  }
  {
    // Derived pan-crop posing as a capture / as the
    // original beach frames refuses.
    auto obs = beach_replay_obs();
    obs.frame_source =
        "beach_v17_synthetic_derived_pan_crop_ppm_"
        "640x360_original_capture_not_fresh_per_frame_"
        "rerender";
    refused(obs, "FRAME_SOURCE_CAPTURE_CLAIM");
    auto obs2 = beach_replay_obs();
    obs2.frame_source =
        "beach_v17_synthetic_derived_original_beach_v17_"
        "frames_ppm_not_original_capture_not_fresh_per_"
        "frame_rerender";
    refused(obs2, "FRAME_SOURCE_CAPTURE_CLAIM");
    auto obs3 = beach_replay_obs();
    obs3.frame_source =
        "synthetic_derived_camera_capture_ppm_not_"
        "original_capture_not_fresh_per_frame_rerender";
    refused(obs3, "FRAME_SOURCE_CAPTURE_CLAIM");
    auto obs4 = beach_replay_obs();
    obs4.frame_source =
        "synthetic_derived_original_frames_ppm_not_"
        "original_capture_not_fresh_per_frame_rerender";
    refused(obs4, "FRAME_SOURCE_CAPTURE_CLAIM");
  }
  {
    // Fake fresh claim refuses.
    auto obs = beach_replay_obs();
    obs.frame_source =
        "beach_v17_synthetic_derived_fresh_per_frame_"
        "rerender_ppm_not_original_capture";
    refused(obs, "FRAME_SOURCE_FRESH_CLAIM");
    // Undisclosed sources refuse (each token).
    auto obs2 = beach_replay_obs();
    obs2.frame_source = "beach_v17_derived_ppm";
    refused(obs2, "FRAME_SOURCE_UNDISCLOSED");
    auto obs3 = beach_replay_obs();
    obs3.frame_source =
        "beach_v17_synthetic_derived_pan_crop_ppm_not_"
        "fresh_per_frame_rerender";
    refused(obs3, "FRAME_SOURCE_UNDISCLOSED");
    auto obs4 = beach_replay_obs();
    obs4.frame_source =
        "beach_v17_synthetic_derived_pan_crop_ppm_not_"
        "original_capture";
    refused(obs4, "FRAME_SOURCE_UNDISCLOSED");
    auto obs5 = beach_replay_obs();
    obs5.frame_source =
        "beach_v17_derived_pan_crop_ppm_not_original_"
        "capture_not_fresh_per_frame_rerender";
    refused(obs5, "FRAME_SOURCE_UNDISCLOSED");
  }
  {
    // Replay impersonation, both directions.
    auto obs = beach_replay_obs();
    obs.real_encode = true;  // encoder stays replay
    refused(obs, "REPLAY_POSES_AS_REAL");
    auto obs2 = beach_replay_obs();
    obs2.encoder = "ffmpeg_libx264_strict_vbv";
    refused(obs2, "REAL_ENCODER_WITHOUT_REAL_ENCODE");
    auto obs3 = beach_replay_obs();
    obs3.real_encode = true;
    obs3.encoder = "some_other_encoder";
    refused(obs3, "ROTATE_REFUSED");
  }
  {
    // Empty dry batch refuses through advance29.
    const VbvRotate2BeachEncode r =
        run_vbv_rotate2_beach_encode({}, beach_replay_obs());
    CHECK((!r.ok() && r.lines.empty() && r.hash == 0));
    CHECK(contains(r.error, "ROTATE_REFUSED"));
    CHECK(contains(r.error, "DRY_BATCH_REFUSED"));
    CHECK(r.legacy_failure_window_bps == 3'031'632);
    CHECK((r.legacy_retained && !r.legacy_held));
  }
}

// ---- M10 multi3 audit artifacts cross-check ----
AvOffsetSvgBatchMulti3AuditArtifacts artifacts_of(
    const AvOffsetSvgBatchFullChainMultiLocalized& full) {
  AvOffsetSvgBatchMulti3AuditArtifacts artifacts;
  artifacts.audit_json = full.audit.json;
  artifacts.index_json = full.chain.exported.index_json;
  artifacts.entries = full.chain.exported.entries;
  artifacts.expected_verify_hash = full.verify_hash;
  return artifacts;
}

void test_m10_multi3_audit_cross_check() {
  TempDir tmp("wf_adv35_multi3_cross");
  AvOffsetSvgBatchThreeTamperConfig cfg;
  cfg.tamper_ids = {"drift_zero", "drift_minus75",
                    "drift_plus300"};
  const AvOffsetSvgBatchFullChainMultiLocalized full =
      run_av_offset_svg_batch_full_chain_multi_localized(
          chain_items(), tmp.dir, cfg);
  CHECK(full.ok());
  if (!full.ok())
    std::printf("full chain error: %s\n", full.error.c_str());
  CHECK(contains(full.audit.json,
                 "wf.m10.svg_batch_tamper_audit_multi3.v1"));
  const AvOffsetSvgBatchMulti3AuditArtifacts artifacts =
      artifacts_of(full);
  const AvOffsetSvgBatchMulti3AuditCrossCheck cross =
      cross_check_av_offset_svg_batch_multi3_audit_artifacts(
          artifacts);
  CHECK(cross.ok());
  if (!cross.ok()) {
    std::printf("m10 cross error: %s\n", cross.error.c_str());
    return;
  }
  CHECK(cross.document_count == 5);
  CHECK(cross.rows.size() == 5);
  CHECK(cross.hash_checked == 5);
  CHECK(cross.peak_checked == 5);
  CHECK(cross.mismatched == 3);
  CHECK(cross.unaffected == 2);
  CHECK(cross.localized_ids ==
        (std::vector<std::string>{"drift_plus300",
                                  "drift_zero",
                                  "drift_minus75"}));
  CHECK(cross.localized_index_positions ==
        (std::vector<std::int64_t>{0, 2, 4}));
  CHECK(cross.tamper_offsets == full.tamper_offsets);
  CHECK(cross.total_bytes == full.total_bytes);
  CHECK(cross.verify_hash == full.verify_hash);
  CHECK(cross.audit_hash ==
        advance20_detail::fnv1a(artifacts.audit_json));
  CHECK(cross.index_hash ==
        advance20_detail::fnv1a(artifacts.index_json));
  CHECK(cross.hash != 0);
  const bool want_match[5] = {false, true, false, true,
                              false};
  for (std::size_t i = 0; i < cross.rows.size(); ++i) {
    const auto& row = cross.rows[i];
    const auto& entry = artifacts.entries[i];
    CHECK(row.index_position == static_cast<std::int64_t>(i));
    CHECK(row.id == entry.id);
    CHECK(row.file_name == entry.file_name);
    CHECK(row.hash == entry.hash);
    CHECK(row.bytes == entry.bytes);
    CHECK(row.peak_bucket_index == entry.peak_bucket_index);
    CHECK(row.audit_match == want_match[i]);
    CHECK(row.localized == !want_match[i]);
    if (row.localized)
      CHECK(row.tamper_offset == full.tamper_offsets[i / 2]);
    else
      CHECK(row.tamper_offset == -1);
  }
  for (const std::string& line : cross.lines)
    std::printf("%s\n", line.c_str());
  CHECK(cross.lines.size() == 6);
  CHECK(any_contains(cross.lines,
                     "M10_SVG_BATCH_MULTI3_AUDIT_CROSS_"
                     "DOCUMENT id=drift_plus300"));
  CHECK(any_contains(cross.lines, "neighbour_match=true"));
  CHECK(any_contains(
      cross.lines,
      "M10_SVG_BATCH_MULTI3_AUDIT_CROSS_CHECK schema="
      "wf.m10.svg_batch_tamper_audit_multi3.v1 documents=5"));
  CHECK(any_contains(cross.lines,
                     "localized_ids=drift_plus300,"
                     "drift_zero,drift_minus75"));
  CHECK(any_contains(cross.lines,
                     "localized_index_positions=0,2,4"));
  CHECK(any_contains(cross.lines,
                     "mismatched=3 unaffected=2"));
  CHECK(any_contains(cross.lines, "neighbours_match=true"));
  CHECK(any_contains(cross.lines, "stages=8"));
  CHECK(any_contains(cross.lines,
                     "tamper_error_first=drift_plus300"));
  CHECK(any_contains(cross.lines,
                     "artifacts_trusted_structs=false"));
  CHECK(any_contains(cross.lines,
                     "peak_bucket_index_rederived=false"));
  CHECK(any_contains(cross.lines, "real_vsync=NOT_VERIFIED"));
  CHECK(any_contains(cross.lines, "real_audio=NOT_VERIFIED"));
  CHECK(any_contains(cross.lines, "real_gpu=NOT_VERIFIED"));
  // Deterministic over the same raw artifacts; the
  // full-chain overload agrees exactly.
  const AvOffsetSvgBatchMulti3AuditCrossCheck again =
      cross_check_av_offset_svg_batch_multi3_audit_artifacts(
          artifacts);
  CHECK((again.ok() && again.hash == cross.hash &&
        again.lines == cross.lines));
  const AvOffsetSvgBatchMulti3AuditCrossCheck via_full =
      cross_check_av_offset_svg_batch_multi3_audit_artifacts(
          full);
  CHECK((via_full.ok() && via_full.hash == cross.hash &&
        via_full.rows.size() == cross.rows.size()));
  // Directory left restored/clean after the chain.
  const AvOffsetSvgBatchVerification after =
      verify_av_offset_svg_batch(tmp.dir);
  CHECK((after.ok() && after.hash == full.verify_hash));
}

void test_m10_multi3_audit_cross_check_refusals() {
  TempDir tmp("wf_adv35_multi3_forge");
  AvOffsetSvgBatchThreeTamperConfig cfg;
  cfg.tamper_ids = {"drift_zero", "drift_minus75",
                    "drift_plus300"};
  const AvOffsetSvgBatchFullChainMultiLocalized full =
      run_av_offset_svg_batch_full_chain_multi_localized(
          chain_items(), tmp.dir, cfg);
  CHECK(full.ok());
  const AvOffsetSvgBatchMulti3AuditArtifacts good =
      artifacts_of(full);
  auto forged =
      [](const AvOffsetSvgBatchMulti3AuditArtifacts& a,
         const char* needle) {
        const AvOffsetSvgBatchMulti3AuditCrossCheck c =
            cross_check_av_offset_svg_batch_multi3_audit_artifacts(
                a);
        CHECK(!c.ok());
        CHECK(c.rows.empty());  // no half cross-check
        CHECK(c.lines.empty());
        CHECK(c.hash == 0);
        CHECK(c.mismatched == 0);
        if (!contains(c.error, needle))
          std::printf("m10 forge error: %s (want %s)\n",
                      c.error.c_str(), needle);
        CHECK(contains(c.error, needle));
        CHECK(contains(
            c.error,
            "M10_SVG_BATCH_MULTI3_AUDIT_CROSS_CHECK_"));
      };
  {
    auto a = good;
    a.expected_verify_hash = 0;
    forged(a, "EXPECTED_VERIFY_HASH_MISSING");
    auto b = good;
    b.expected_verify_hash ^= 1u;
    forged(b, "VERIFY_HASH_MISMATCH");
    auto c = good;
    c.audit_json.clear();
    forged(c, "ARTIFACT_EMPTY");
    auto d = good;
    d.entries.clear();
    forged(d, "ARTIFACT_EMPTY");
    auto e = good;
    e.entries.pop_back();
    forged(e, "DOCUMENT_COUNT_MISMATCH");
    auto f = good;
    f.audit_json = "{\"schema\":";
    forged(f, "AUDIT_JSON_INVALID");
    auto g = good;
    g.index_json = "not json";
    forged(g, "INDEX_JSON_INVALID");
  }
  {
    auto a = good;
    CHECK(replace_once(
        a.audit_json,
        "wf.m10.svg_batch_tamper_audit_multi3.v1",
        "wf.m10.svg_batch_tamper_audit_multi.v1"));
    forged(a, "AUDIT_SCHEMA_UNEXPECTED");
    auto b = good;
    CHECK(replace_once(b.audit_json, "\"localized_count\":3",
                       "\"localized_count\":2"));
    forged(b, "MISMATCH_COUNT_MISMATCH");
    auto c = good;
    CHECK(replace_once(c.audit_json, "\"mismatched\":3",
                       "\"mismatched\":2"));
    forged(c, "MISMATCH_COUNT_MISMATCH");
    auto d = good;
    CHECK(replace_once(d.audit_json, "\"unaffected\":2",
                       "\"unaffected\":3"));
    forged(d, "MISMATCH_COUNT_MISMATCH");
    auto e = good;
    CHECK(replace_once(e.audit_json, "\"document_count\":5",
                       "\"document_count\":6"));
    forged(e, "DOCUMENT_COUNT_MISMATCH");
    auto f = good;
    CHECK(replace_once(f.audit_json,
                       "\"peak_bucket_index_rederived\":false",
                       "\"peak_bucket_index_rederived\":true"));
    forged(f, "PEAK_REDERIVED_CLAIM");
    auto g = good;
    CHECK(replace_once(g.audit_json,
                       "\"real_gpu\":\"NOT_VERIFIED\"}",
                       "\"real_gpu\":\"VERIFIED\"}"));
    forged(g, "REAL_GPU_CLAIM");
    auto h = good;
    CHECK(replace_once(h.index_json,
                       "\"real_gpu\":\"NOT_VERIFIED\"}",
                       "\"real_gpu\":\"VERIFIED\"}"));
    forged(h, "REAL_GPU_CLAIM");
  }
  {
    // Localized claim forgeries.
    auto a = good;
    CHECK(replace_once(a.audit_json, "\"id\":\"drift_zero\"",
                       "\"id\":\"drift_forged\""));
    forged(a, "LOCALIZED_ROW_MISMATCH");
    auto b = good;
    CHECK(replace_once(
        b.audit_json,
        "\"tamper_offset\":" +
            std::to_string(full.tamper_offsets[0]),
        "\"tamper_offset\":999999999"));
    forged(b, "TAMPER_OFFSET_INVALID");
    auto c = good;
    CHECK(replace_once(c.audit_json,
                       "\"index_position\":0,\"tamper_offset\"",
                       "\"index_position\":3,\"tamper_offset\""));
    forged(c, "LOCALIZED_ORDER_INVALID");
    auto d = good;
    CHECK(replace_once(d.audit_json, "\"tamper_x3\"",
                       "\"tamper_x2\""));
    forged(d, "STAGES_UNEXPECTED");
    auto e = good;
    CHECK(replace_once(
        e.audit_json,
        "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:drift_plus300",
        "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:drift_zero"));
    forged(e, "TAMPER_ERROR_UNEXPECTED");
    auto f = good;
    char hex[17];
    std::snprintf(hex, sizeof(hex), "%016llx",
                  static_cast<unsigned long long>(
                      full.verify_hash));
    CHECK(replace_once(f.audit_json,
                       std::string("\"verify_hash\":\"") + hex +
                           "\"",
                       "\"verify_hash\":\"0000000000000000\""));
    forged(f, "VERIFY_HASH_MISMATCH");
  }
  {
    // Audit row forgeries.
    auto a = good;
    CHECK(replace_once(a.audit_json, "\"match\":false",
                       "\"match\":true"));
    forged(a, "AUDIT_MATCH_FLAG_INCONSISTENT");
    auto b = good;
    // Neighbour (index 1) forged to mismatch
    // consistently: actual hash zeroed + match false.
    char hex[17];
    std::snprintf(hex, sizeof(hex), "%016llx",
                  static_cast<unsigned long long>(
                      good.entries[1].hash));
    CHECK(replace_once(b.audit_json,
                       std::string("\"actual_hash\":\"") + hex +
                           "\"",
                       "\"actual_hash\":\"0000000000000000\""));
    CHECK(replace_once(b.audit_json, "\"match\":true",
                       "\"match\":false"));
    forged(b, "NEIGHBOUR_MISMATCHED");
    auto c = good;
    CHECK(replace_once(c.audit_json,
                       "\"expected_bytes\":" +
                           std::to_string(good.entries[0].bytes),
                       "\"expected_bytes\":1"));
    forged(c, "BYTES_MISMATCH");
  }
  {
    // Index / entry forgeries.
    auto a = good;
    CHECK(replace_once(a.index_json,
                       "\"total_bytes\":" +
                           std::to_string(full.total_bytes),
                       "\"total_bytes\":1"));
    forged(a, "TOTAL_BYTES_MISMATCH");
    auto b = good;
    const std::size_t at = b.index_json.find("\"peak_ms\":");
    CHECK(at != std::string::npos);
    std::size_t digit = b.index_json.find('.', at);
    CHECK(digit != std::string::npos);
    ++digit;
    b.index_json[digit] =
        b.index_json[digit] == '9'
            ? '0'
            : static_cast<char>(b.index_json[digit] + 1);
    forged(b, "PEAK_MISMATCH");
    auto c = good;
    c.entries[1].hash ^= 1u;
    forged(c, "HASH_MISMATCH");
    auto d = good;
    d.entries[2].bytes += 1;
    forged(d, "BYTES_MISMATCH");
    auto e = good;
    e.entries[3].peak_bucket_index += 1;
    forged(e, "PEAK_BUCKET_MISMATCH");
    auto f = good;
    f.entries[4].label = "peak-forged";
    forged(f, "LABEL_MISMATCH");
    auto g = good;
    g.entries[1].id = "drift_forged";
    forged(g, "IDENTITY_MISMATCH");
    auto h = good;
    h.entries[0].peak_ms += 5.0;
    forged(h, "PEAK_MISMATCH");
  }
  {
    // Refused full chain refuses through the overload.
    AvOffsetSvgBatchFullChainMultiLocalized broken;
    broken.error = "SYNTHETIC_REFUSAL";
    const AvOffsetSvgBatchMulti3AuditCrossCheck c =
        cross_check_av_offset_svg_batch_multi3_audit_artifacts(
            broken);
    CHECK((!c.ok() && c.rows.empty() && c.lines.empty()));
    CHECK(contains(c.error, "FULL_CHAIN_REFUSED"));
    CHECK(contains(c.error, "SYNTHETIC_REFUSAL"));
  }
}

// ---- AICL text sequence x diff event stream ----
void test_aicl_text_sequence_diff_cross() {
  const std::vector<AiclNavDetailMergedPruneStepInput>
      steps = prune_steps();
  CHECK(steps.size() == 15);
  const AiclEventMergeTextSequence sequence =
      build_aicl_event_merge_text_sequence(steps);
  CHECK(sequence.ok());
  const AiclTextSequenceDiffCrossCheck cross =
      cross_check_aicl_text_sequence_diff_events(sequence,
                                                 steps);
  CHECK(cross.ok());
  if (!cross.ok()) {
    std::printf("aicl cross error: %s\n", cross.error.c_str());
    return;
  }
  CHECK(cross.step_count == 15);
  CHECK(cross.steps.size() == 15);
  CHECK(cross.event_count == 6);
  CHECK(cross.diff_events == 4);
  CHECK(cross.deduped_events == 4);
  CHECK(cross.detail_only_events == 2);
  CHECK(cross.expand_events == 3);
  CHECK(cross.collapse_events == 1);
  CHECK(cross.prune_events == 2);
  CHECK(cross.expand_events + cross.collapse_events +
            cross.prune_events ==
        cross.event_count);
  CHECK(cross.deduped_events + cross.detail_only_events ==
        cross.event_count);
  CHECK(cross.sequence_hash == sequence.sequence_hash);
  CHECK(!cross.ai_policy_widened);
  CHECK(!cross.a3_online_authorized);
  CHECK(cross.hash == advance20_detail::fnv1a(cross.text));
  // Header + 15 step rows + hash line + footer.
  CHECK(cross.line_count == 1 + 15 + 1 + 1);
  const std::vector<std::string> lines =
      split_lines(cross.text);
  CHECK(static_cast<std::int64_t>(lines.size()) ==
        cross.line_count);
  for (const std::string& line : lines)
    CHECK(line.size() == 100);
  std::printf("%s", cross.text.c_str());
  CHECK(contains(lines.front(),
                 "[TEXT SEQUENCE x DIFF CROSS] steps=15 "
                 "events=6 diff=4"));
  CHECK(contains(lines.front(), "a3_online_authorized=false"));
  CHECK(contains(lines.back(), "a3_online_authorized=false"));
  CHECK(contains(lines[lines.size() - 2],
                 "sequence_hash_reverified=true"));
  // Per-step rows: diff carried only where the
  // advance27 stream named the event (both), the
  // inserted collapse/re-expand are detail-only.
  const std::int64_t want_diff[15] = {0, 0, 0, 0, 0, 0, 1, 0,
                                      0, 1, 0, 0, 0, 2, 0};
  const std::int64_t want_events[15] = {0, 0, 0, 0, 0, 0, 1, 0,
                                        0, 1, 1, 1, 0, 2, 0};
  for (std::size_t i = 0; i < cross.steps.size(); ++i) {
    const auto& row = cross.steps[i];
    CHECK(row.step_index == static_cast<std::int64_t>(i));
    CHECK(row.label == sequence.steps[i].label);
    CHECK(row.key == sequence.steps[i].key);
    CHECK(row.text_events == want_events[i]);
    CHECK(row.diff_events == want_diff[i]);
    CHECK(row.deduped_events == want_diff[i]);
    CHECK(row.detail_only_events ==
          want_events[i] - want_diff[i]);
    CHECK(row.expand_events + row.collapse_events +
              row.prune_events ==
          row.text_events);
    CHECK(row.hash == sequence.steps[i].hash);
    if (row.text_events == 0) {
      CHECK(row.first_sequence == -1);
      CHECK(row.last_sequence == -1);
    } else {
      CHECK(row.first_sequence >= 1);
      CHECK(row.last_sequence >= row.first_sequence);
      CHECK(row.last_sequence - row.first_sequence + 1 ==
            row.text_events);
    }
  }
  CHECK(cross.steps[6].label == "enter-expand-hud");
  CHECK(cross.steps[6].expand_events == 1);
  CHECK(cross.steps[10].label == "enter-collapse-game");
  CHECK(cross.steps[10].collapse_events == 1);
  CHECK(cross.steps[10].detail_only_events == 1);
  CHECK(cross.steps[11].label == "enter-reexpand-game");
  CHECK(cross.steps[11].expand_events == 1);
  CHECK(cross.steps[13].label == "poll-healed-pruned");
  CHECK(cross.steps[13].prune_events == 2);
  CHECK(cross.steps[13].first_sequence == 5);
  CHECK(cross.steps[13].last_sequence == 6);
  for (const std::string& line : cross.lines)
    std::printf("%s\n", line.c_str());
  CHECK(cross.lines.size() == 16);
  CHECK(any_contains(cross.lines,
                     "AICL_TEXT_SEQUENCE_DIFF_STEP "
                     "step_index=13 step=poll-healed-pruned"));
  CHECK(any_contains(
      cross.lines,
      "AICL_TEXT_SEQUENCE_DIFF_CROSS_CHECK steps=15 "
      "events=6 diff_events=4 deduped_events=4 "
      "detail_only_events=2"));
  CHECK(any_contains(cross.lines, "expand_events=3"));
  CHECK(any_contains(cross.lines, "collapse_events=1"));
  CHECK(any_contains(cross.lines, "prune_events=2"));
  CHECK(any_contains(cross.lines,
                     "sequence_hash_reverified=true"));
  CHECK(any_contains(
      cross.lines,
      "correspondence=event_text_diff_one_to_one"));
  CHECK(any_contains(cross.lines,
                     "ai_policy_widened=false"));
  CHECK(any_contains(cross.lines,
                     "a3_online_authorized=false"));
  // Inputs overload and rebuild agree exactly.
  const AiclTextSequenceDiffCrossCheck built =
      build_aicl_text_sequence_diff_cross_check(steps);
  CHECK((built.ok() && built.hash == cross.hash &&
        built.text == cross.text && built.lines == cross.lines));
  const AiclTextSequenceDiffCrossCheck again =
      cross_check_aicl_text_sequence_diff_events(sequence,
                                                 steps);
  CHECK((again.ok() && again.hash == cross.hash));
  // Width variant crosses at exactly that width.
  AiclTextSequenceDiffCrossConfig wide;
  wide.width = 140;
  const AiclTextSequenceDiffCrossCheck wide_r =
      build_aicl_text_sequence_diff_cross_check(steps, wide);
  CHECK(wide_r.ok());
  if (!wide_r.ok())
    std::printf("aicl wide error: %s\n", wide_r.error.c_str());
  for (const std::string& line : split_lines(wide_r.text))
    CHECK(line.size() == 140);
  CHECK((wide_r.event_count == 6 && wide_r.diff_events == 4));
  CHECK(wide_r.sequence_hash != cross.sequence_hash);
}

void test_aicl_text_sequence_diff_cross_refusals() {
  const std::vector<AiclNavDetailMergedPruneStepInput>
      steps = prune_steps();
  const AiclEventMergeTextSequence good =
      build_aicl_event_merge_text_sequence(steps);
  CHECK(good.ok());
  auto refused = [&steps](
                     const AiclEventMergeTextSequence& sequence,
                     const std::vector<
                         AiclNavDetailMergedPruneStepInput>&
                         inputs,
                     const AiclTextSequenceDiffCrossConfig& cfg,
                     const char* needle) {
    const AiclTextSequenceDiffCrossCheck c =
        cross_check_aicl_text_sequence_diff_events(
            sequence, inputs, cfg);
    CHECK(!c.ok());
    CHECK(c.text.empty());  // no half cross-check
    CHECK(c.steps.empty());
    CHECK(c.lines.empty());
    CHECK(c.hash == 0);
    CHECK(c.sequence_hash == 0);
    if (!contains(c.error, needle))
      std::printf("aicl cross refusal: %s (want %s)\n",
                  c.error.c_str(), needle);
    CHECK(contains(c.error, needle));
    CHECK(!c.ai_policy_widened);
    CHECK(!c.a3_online_authorized);
    (void)steps;
  };
  const AiclTextSequenceDiffCrossConfig cfg;
  {
    AiclTextSequenceDiffCrossConfig widened;
    widened.ai_policy_widened = true;
    refused(good, steps, widened, "AI_POLICY_WIDENED");
    AiclTextSequenceDiffCrossConfig invalid;
    invalid.width = 40;
    refused(good, steps, invalid, "WIDTH_INVALID:40");
    // Sequence rendered at 100 crossed at 140.
    AiclTextSequenceDiffCrossConfig mismatch;
    mismatch.width = 140;
    refused(good, steps, mismatch, "TEXT_LINE_SHAPE");
    auto fewer = steps;
    fewer.pop_back();
    refused(good, fewer, cfg, "SEQUENCE_SHAPE");
    auto sequence = good;
    sequence.a3_online_authorized = true;
    refused(sequence, steps, cfg, "POLICY_WIDENED");
    auto sequence2 = good;
    sequence2.error = "SYNTHETIC_REFUSAL";
    refused(sequence2, steps, cfg, "SEQUENCE_REFUSED");
  }
  {
    // Text forgeries: header / footer / hash scope.
    auto sequence = good;
    CHECK(replace_once(sequence.text, "steps=15 events=6",
                       "steps=16 events=6"));
    refused(sequence, steps, cfg, "TEXT_HEADER_DRIFT");
    auto sequence2 = good;
    const std::size_t at =
        sequence2.text.rfind("a3_online_authorized=false");
    CHECK(at != std::string::npos);
    sequence2.text.replace(at, 26, "a3_online_authorized=true ");
    refused(sequence2, steps, cfg, "TEXT_FOOTER_DRIFT");
    auto sequence3 = good;
    const std::size_t at3 = sequence3.text.find("expanded=1");
    CHECK(at3 != std::string::npos);
    sequence3.text[at3 + 9] = '9';
    refused(sequence3, steps, cfg, "SEQUENCE_HASH_DRIFT");
    auto sequence4 = good;
    sequence4.sequence_hash ^= 1u;
    refused(sequence4, steps, cfg, "SEQUENCE_HASH_DRIFT");
    auto sequence5 = good;
    sequence5.hash ^= 1u;
    refused(sequence5, steps, cfg, "TEXT_HASH_DRIFT");
  }
  {
    // Merged-event / step forgeries against text.
    auto sequence = good;
    sequence.merge.events[0].event =
        "ENTER_EXPAND:script:hud:expanded=9";
    refused(sequence, steps, cfg,
            "EVENT_TEXT_CORRESPONDENCE");
    auto sequence2 = good;
    sequence2.steps[6].label = "enter-expand-forged";
    refused(sequence2, steps, cfg, "STEP_SHAPE");
    auto sequence3 = good;
    sequence3.steps[13].first_sequence = 4;
    refused(sequence3, steps, cfg,
            "STEP_SEQUENCE_RANGE_DRIFT");
    auto sequence4 = good;
    sequence4.expand_events = 2;
    sequence4.collapse_events = 2;
    refused(sequence4, steps, cfg, "SEQUENCE_SHAPE");
  }
  {
    // Diff-stream forgeries against the text.
    auto inputs = steps;
    inputs[6].merged.nav.diff.expansion_changes[0].event =
        "ENTER_EXPAND:script:hud:expanded=9";
    refused(good, inputs, cfg, "DIFF_EVENT_MISMATCH");
    auto inputs2 = steps;
    inputs2[6].merged.nav.diff.expansion_changes[0].cause =
        "ENTER_COLLAPSE";
    refused(good, inputs2, cfg, "DIFF_EVENT_SHAPE");
    auto inputs3 = steps;
    inputs3[6].merged.nav.diff = AiclPanelExpansionDiff{};
    refused(good, inputs3, cfg, "DIFF_POSITION_DRIFT");
    auto inputs4 = steps;
    // Diff bolted onto a detail-only step.
    inputs4[10].merged.nav.diff =
        steps[6].merged.nav.diff;
    refused(good, inputs4, cfg, "DETAIL_ONLY_WITH_DIFF");
    auto inputs5 = steps;
    inputs5[13].merged.nav.diff.expansion_changes.pop_back();
    refused(good, inputs5, cfg, "DIFF_POSITION_DRIFT");
    auto inputs6 = steps;
    inputs6[6].merged.nav.diff.a3_online_authorized = true;
    refused(good, inputs6, cfg, "DIFF_POLICY_WIDENED");
    auto inputs7 = steps;
    std::swap(
        inputs7[13].merged.nav.diff.expansion_changes[0],
        inputs7[13].merged.nav.diff.expansion_changes[1]);
    refused(good, inputs7, cfg, "DIFF_EVENT_MISMATCH");
  }
  {
    // Inputs overload: widened claim and an upstream
    // diff conflict refuse with no text.
    AiclTextSequenceDiffCrossConfig widened;
    widened.ai_policy_widened = true;
    const AiclTextSequenceDiffCrossCheck c =
        build_aicl_text_sequence_diff_cross_check(steps,
                                                  widened);
    CHECK((!c.ok() && c.text.empty() && c.steps.empty()));
    CHECK(contains(c.error, "AI_POLICY_WIDENED"));
    CHECK(!c.a3_online_authorized);
    auto inputs = steps;
    inputs[6].merged.nav.diff.expansion_changes[0].event =
        "ENTER_EXPAND:script:hud:expanded=9";
    const AiclTextSequenceDiffCrossCheck conflict =
        build_aicl_text_sequence_diff_cross_check(inputs);
    CHECK((!conflict.ok() && conflict.text.empty()));
    CHECK(contains(conflict.error, "SEQUENCE_REFUSED"));
    CHECK(!conflict.a3_online_authorized);
  }
}

// ---- M11 merged report x hash chain full verify ----
void test_m11_merged_report_chain_full_verify() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  const ImportBatchProgressReport reversed =
      make_stream_report(true);
  const ImportBatchMergedReportChainFullVerify verify =
      verify_import_batch_merged_report_chain_full(
          {serial, reversed}, {1, 4});
  CHECK(verify.ok());
  if (!verify.ok()) {
    std::printf("m11 verify error: %s\n", verify.error.c_str());
    return;
  }
  CHECK(verify.segment_count == 5);
  CHECK(verify.segments.size() == 5);
  CHECK(verify.section_count == 3);
  CHECK(verify.console_line_count == 8);
  CHECK(verify.merged_line_count > 0);
  CHECK(verify.chain_hash != 0);
  CHECK(verify.deterministic_hash != 0);
  CHECK(verify.merged_hash != 0);
  CHECK(verify.report_hash != 0);
  CHECK(verify.deterministic_verdict);
  CHECK(verify.per_run_hashes_equal);
  CHECK(verify.toy_fixture_not_formal);
  CHECK(verify.formal_assets_present == 0);
  CHECK(verify.hash == advance20_detail::fnv1a(verify.text));
  // Header + 5 segment rows + chain line + footer.
  CHECK(verify.line_count == 1 + 5 + 1 + 1);
  const std::vector<std::string> lines =
      split_lines(verify.text);
  CHECK(static_cast<std::int64_t>(lines.size()) ==
        verify.line_count);
  for (const std::string& line : lines)
    CHECK(line.size() == 100);
  std::printf("%s", verify.text.c_str());
  CHECK(contains(lines.front(),
                 "[MERGED REPORT x CHAIN FULL VERIFY] "
                 "sections=3 segments=5"));
  CHECK(contains(lines.front(), "formal_assets_present=0"));
  CHECK(contains(lines.back(), "formal_assets_present=0"));
  CHECK(contains(lines.back(), "toy_fixture_not_formal=true"));
  CHECK(contains(lines.back(), "real_gpu=NOT_VERIFIED"));
  CHECK(contains(lines[6], "report_hash_reverified=true"));
  const char* want_names[5] = {"genesis_canonical",
                               "deterministic_report",
                               "stream_counts",
                               "terminal_table",
                               "verdict_footer"};
  // Explicit report + segments agree with the
  // reports overload, segment by segment.
  const ImportBatchMergedChainConsoleReport report =
      render_import_batch_merged_chain_console_report(
          {serial, reversed}, {1, 4});
  CHECK(report.ok());
  const ImportBatchProgressStreamHashChain chain =
      render_import_batch_progress_stream_hash_chain(
          {serial, reversed}, {1, 4});
  CHECK(chain.ok());
  CHECK(chain.chain_hash == report.chain_hash);
  CHECK(chain.chain_hash == verify.chain_hash);
  CHECK(report.report_hash == verify.report_hash);
  CHECK(report.merged_line_count == verify.merged_line_count);
  for (std::size_t i = 0; i < verify.segments.size(); ++i) {
    const auto& row = verify.segments[i];
    const auto& seg = chain.segments[i];
    CHECK(row.index == static_cast<std::int64_t>(i));
    CHECK(row.name == want_names[i]);
    CHECK(row.name == seg.name);
    CHECK(row.prev_hash == seg.prev_hash);
    CHECK(row.hash == seg.hash);
    CHECK(row.payload_bytes ==
          static_cast<std::int64_t>(seg.payload.size()));
    CHECK(row.link_ok);
    CHECK(row.console_row_ok);
    CHECK(seg.hash ==
          import_batch_hash_chain_segment_hash(
              seg.prev_hash, seg.name, seg.payload));
    if (i > 0)
      CHECK(row.prev_hash == verify.segments[i - 1].hash);
    CHECK(contains(lines[1 + i], want_names[i]));
    CHECK(contains(lines[1 + i], " OK bytes="));
  }
  CHECK(verify.segments.back().hash == verify.chain_hash);
  const ImportBatchMergedReportChainFullVerify explicit_r =
      verify_import_batch_merged_report_chain_full(
          report, chain.segments);
  CHECK((explicit_r.ok() && explicit_r.text == verify.text &&
        explicit_r.hash == verify.hash &&
        explicit_r.lines == verify.lines));
  for (const std::string& line : verify.lines)
    std::printf("%s\n", line.c_str());
  CHECK(verify.lines.size() == 6);
  CHECK(any_contains(verify.lines,
                     "M11_MERGED_REPORT_CHAIN_SEGMENT "
                     "index=0 name=genesis_canonical"));
  CHECK(any_contains(verify.lines,
                     "index=4 name=verdict_footer"));
  CHECK(any_contains(verify.lines, "link_ok=true"));
  CHECK(any_contains(verify.lines, "console_row_ok=true"));
  CHECK(any_contains(
      verify.lines,
      "M11_MERGED_REPORT_CHAIN_FULL_VERIFY workers=1,4 "
      "sections=3 segments=5 link_ok=5 console_rows_ok=5"));
  CHECK(any_contains(verify.lines,
                     "report_hash_reverified=true"));
  CHECK(any_contains(verify.lines,
                     "toy_fixture_not_formal=true"));
  CHECK(any_contains(verify.lines,
                     "formal_assets_present=0"));
  CHECK(any_contains(verify.lines, "real_gpu=NOT_VERIFIED"));
  // Live order excluded: serial+serial verifies to
  // the identical text/hash.
  const ImportBatchMergedReportChainFullVerify live_free =
      verify_import_batch_merged_report_chain_full(
          {serial, serial}, {1, 4});
  CHECK((live_free.ok() && live_free.text == verify.text &&
        live_free.hash == verify.hash));
  // Width variant verifies at exactly that width.
  ImportBatchMergedReportChainFullVerifyConfig wide;
  wide.width = 140;
  const ImportBatchMergedReportChainFullVerify wide_r =
      verify_import_batch_merged_report_chain_full(
          {serial, reversed}, {1, 4}, wide);
  CHECK(wide_r.ok());
  if (!wide_r.ok())
    std::printf("m11 wide error: %s\n", wide_r.error.c_str());
  CHECK(wide_r.chain_hash != 0);  // width rides payloads
  for (const std::string& line : split_lines(wide_r.text))
    CHECK(line.size() == 140);
}

void test_m11_merged_report_chain_full_verify_refusals() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  const ImportBatchMergedChainConsoleReport report =
      render_import_batch_merged_chain_console_report(
          {serial, make_stream_report(true)}, {1, 4});
  CHECK(report.ok());
  const ImportBatchProgressStreamHashChain chain =
      render_import_batch_progress_stream_hash_chain(
          {serial, make_stream_report(true)}, {1, 4});
  CHECK(chain.ok());
  auto refused = [&report](
                     const ImportBatchMergedChainConsoleReport& r,
                     const std::vector<
                         ImportBatchHashChainSegment>& segments,
                     const ImportBatchMergedReportChainFullVerifyConfig&
                         cfg,
                     const char* needle) {
    const ImportBatchMergedReportChainFullVerify v =
        verify_import_batch_merged_report_chain_full(
            r, segments, cfg);
    CHECK(!v.ok());
    CHECK(v.text.empty());  // tamper: no text
    CHECK(v.segments.empty());
    CHECK(v.lines.empty());
    CHECK(v.hash == 0);
    CHECK(v.chain_hash == 0);
    if (!contains(v.error, needle))
      std::printf("m11 verify refusal: %s (want %s)\n",
                  v.error.c_str(), needle);
    CHECK(contains(v.error, needle));
    CHECK(v.formal_assets_present == 0);
    (void)report;
  };
  const ImportBatchMergedReportChainFullVerifyConfig cfg;
  // Tampering ANY segment payload refuses by name.
  for (std::size_t i = 0; i < chain.segments.size(); ++i) {
    auto segments = chain.segments;
    segments[i].payload += "x";
    refused(report, segments, cfg, "SEGMENT_CHAIN_REFUSED");
    const ImportBatchMergedReportChainFullVerify v =
        verify_import_batch_merged_report_chain_full(
            report, segments, cfg);
    CHECK(contains(v.error, "SEGMENT_HASH_MISMATCH"));
    CHECK(contains(v.error,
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
    std::swap(segments4[1], segments4[2]);
    refused(report, segments4, cfg, "SEGMENT_NAME_MISMATCH");
    auto segments5 = chain.segments;
    segments5.pop_back();
    refused(report, segments5, cfg, "SEGMENT_COUNT");
    auto segments6 = chain.segments;
    segments6.push_back(segments6.back());
    refused(report, segments6, cfg, "SEGMENT_COUNT");
    auto segments7 = chain.segments;
    segments7[0].payload.clear();
    refused(report, segments7, cfg, "SEGMENT_PAYLOAD_INVALID");
    // Chain from different reports: final hash drift.
    const ImportBatchProgressStreamHashChain other =
        render_import_batch_progress_stream_hash_chain(
            {make_stream_report(false, 0, true), serial},
            {1, 4});
    CHECK(other.ok());
    refused(report, other.segments, cfg,
            "FINAL_HASH_MISMATCH");
  }
  {
    // Report section forgeries.
    auto r = report;
    const std::size_t at = r.text.find("canonical");
    CHECK(at != std::string::npos);
    r.text[at] = 'C';
    refused(r, chain.segments, cfg,
            "MERGED_SECTION_NOT_VERBATIM");
    auto r2 = report;
    const std::size_t at2 =
        r2.text.rfind("formal_assets_present=0");
    CHECK(at2 != std::string::npos);
    r2.text[at2 + 22] = '1';
    refused(r2, chain.segments, cfg, "SECTION_DRIFT");
    auto r3 = report;
    char hex[17];
    std::snprintf(hex, sizeof(hex), "%016llx",
                  static_cast<unsigned long long>(
                      report.chain_hash));
    CHECK(replace_once(
        r3.text,
        std::string("[3/3 CONSOLIDATED VERDICT] "
                    "chain_hash=") +
            hex,
        "[3/3 CONSOLIDATED VERDICT] "
        "chain_hash=0000000000000000"));
    refused(r3, chain.segments, cfg, "SECTION_DRIFT");
    auto r4 = report;
    std::snprintf(hex, sizeof(hex), "%016llx",
                  static_cast<unsigned long long>(
                      report.report_hash));
    CHECK(replace_once(r4.text,
                       std::string("report_hash=") + hex,
                       "report_hash=0000000000000000"));
    refused(r4, chain.segments, cfg, "REPORT_HASH_DRIFT");
    auto r5 = report;
    r5.console.rows[2][60] =
        r5.console.rows[2][60] == 'x' ? 'y' : 'x';
    refused(r5, chain.segments, cfg,
            "CONSOLE_ROW_DISAGREE:segment=2");
    auto r6 = report;
    r6.chain_hash ^= 1u;
    refused(r6, chain.segments, cfg, "REPORT_HASH_DISAGREE");
    auto r7 = report;
    r7.formal_assets_present = 1;
    refused(r7, chain.segments, cfg, "FORMAL_ASSETS_PRESENT");
    auto r8 = report;
    r8.toy_fixture_not_formal = false;
    refused(r8, chain.segments, cfg, "FORMAL_ASSETS_PRESENT");
    auto r9 = report;
    r9.error = "SYNTHETIC_REFUSAL";
    refused(r9, chain.segments, cfg, "REPORT_REFUSED");
    auto r10 = report;
    CHECK(replace_once(r10.text, "[1/3 ADVANCE33 MERGED TEXT]",
                       "[1/3 FORGED MERGED TEXT]   "));
    refused(r10, chain.segments, cfg, "SECTION_DRIFT");
    auto r11 = report;
    CHECK(replace_once(
        r11.text, "[2/3 ADVANCE32 CHAIN CONSOLE VERIFY ROWS]",
        "[2/3 FORGED CHAIN CONSOLE VERIFY ROWS]   "));
    refused(r11, chain.segments, cfg, "SECTION_DRIFT");
  }
  {
    ImportBatchMergedReportChainFullVerifyConfig forged;
    forged.formal_assets_present = 1;
    refused(report, chain.segments, forged,
            "FORMAL_ASSETS_PRESENT");
    ImportBatchMergedReportChainFullVerifyConfig unasserted;
    unasserted.toy_fixture_not_formal = false;
    refused(report, chain.segments, unasserted,
            "TOY_FIXTURE_NOT_ASSERTED");
    ImportBatchMergedReportChainFullVerifyConfig narrow;
    narrow.width = 80;
    refused(report, chain.segments, narrow,
            "WIDTH_INVALID:80");
    ImportBatchMergedReportChainFullVerifyConfig mismatch;
    mismatch.width = 140;
    refused(report, chain.segments, mismatch,
            "REPORT_LINE_SHAPE");
  }
  {
    // Workers other than {1,4} / formal input refuse
    // through the reports overload, no text.
    const ImportBatchMergedReportChainFullVerify v =
        verify_import_batch_merged_report_chain_full(
            {serial, serial}, {1, 2});
    CHECK((!v.ok() && v.text.empty() && v.segments.empty()));
    CHECK(contains(v.error, "WORKERS_1_4_REQUIRED"));
    CHECK(v.formal_assets_present == 0);
    const ImportBatchMergedReportChainFullVerify v2 =
        verify_import_batch_merged_report_chain_full(
            {make_stream_report(false, 1), serial}, {1, 4});
    CHECK((!v2.ok() && v2.text.empty()));
    CHECK(contains(v2.error, "FORMAL"));
    const ImportBatchMergedReportChainFullVerify v3 =
        verify_import_batch_merged_report_chain_full(
            {serial}, {1, 4});
    CHECK((!v3.ok() && v3.text.empty()));
  }
}

}  // namespace

int main() {
  test_m9_rotate2_beach();
  test_m9_rotate2_beach_refusals();
  test_m10_multi3_audit_cross_check();
  test_m10_multi3_audit_cross_check_refusals();
  test_aicl_text_sequence_diff_cross();
  test_aicl_text_sequence_diff_cross_refusals();
  test_m11_merged_report_chain_full_verify();
  test_m11_merged_report_chain_full_verify_refusals();
  std::printf(
      "advance35 checks=%d failures=%d "
      "formal_assets_present=0 a3_online_authorized=false "
      "real_gpu=NOT_VERIFIED\n",
      g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
