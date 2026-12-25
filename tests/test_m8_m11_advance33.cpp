// M8-M11 advance thirty-third-cut tests (2026-12-26):
// M9 rotating spot-check second round synthetic
// class at rotation_index=4 (default_2m pinned,
// VBV bound 3000000 == cap 3000000,
// guarantees_window_cap=true dual-checked
// against bound + dry summary; observation
// replayed explicitly real_encode=false -- the
// real ffmpeg encode runs in the demo;
// synthetic+derived+not_original_capture
// disclosure required, capture/fresh claims
// refuse by name, legacy red 3031632 retained,
// measured misses are held=false verdicts),
// M10 cross-check joined to the batch export
// full chain in one call (export -> index ->
// verify -> tamper x2 -> localize x2 -> restore
// x2 -> reverify -> audit_multi -> cross_check
// -> reverify_after_cross_check; forged
// audit/index artifacts refuse by name), AICL
// detail-transition + advance27 panel-diff
// unified event stream (order, dedup of
// both-source events, detail-only steps,
// text/kind/order/diff-only conflicts refuse
// by name; AiPolicy offline,
// a3_online_authorized=false), M11 chain
// console rows + advance27 deterministic
// report merged single text (section order,
// merged_hash scope, formal_assets_present=0
// footer last, workers=1/4, tamper/forgery
// refuses with no text). Self-contained main
// (single TU, no Catch). CPU software layer
// only; real GPU / hardware encode
// NOT_VERIFIED, carrier 0/4, template 0/7,
// READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance33.cpp -pthread -o /tmp/t33
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance33.h"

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

// ---- M9 rotating second-round synthetic encode ----
// Observation replay (real_encode=false) in the
// shape of the demo's real derived-synthetic
// encode; never claimed as one here. The real
// ffmpeg encode runs in the demo.
VbvRotateEncodeObservation synthetic_replay_obs() {
  VbvRotateEncodeObservation obs;
  obs.category = "synthetic_static";
  obs.frame_source =
      "synthetic_static_synthetic_derived_from_single_"
      "still_ppm_640x360_not_original_capture_not_fresh_"
      "per_frame_rerender";
  obs.real_encode = false;
  obs.encoder = "observation_replay";
  obs.bitrate_bps = 2'000'000;  // default_2m
  obs.maxrate_bps = 2'400'000;
  obs.bufsize_bits = 600'000;  // bound 3000000 == cap
  obs.window_cap_bps = 3'000'000;
  obs.measured_window_bps = 1'850'000;
  obs.measured_avg_bps = 1'620'000;
  obs.measured_psnr_db = 41.25;
  obs.psnr_floor_db = 30.0;
  obs.frames = 96;
  obs.width = 640;
  obs.height = 360;
  obs.fps = 24;
  obs.guarantees_window_cap = true;  // bound == cap
  return obs;
}

void test_m9_rotate2_synthetic() {
  CHECK(vbv_rotate_category(4) == "synthetic_static");
  CHECK(vbv_rotate_category(5) == "camera_motion");
  CHECK(kVbvRotate2SyntheticBoundBps == 3'000'000);
  CHECK(kVbvRotate2SyntheticBoundBps ==
        kVbvRotateWindowCapBps);
  const VbvRotate2SyntheticEncode r =
      run_vbv_rotate2_synthetic_encode(
          dry_inputs(), synthetic_replay_obs());
  CHECK(r.ok());
  if (!r.ok()) std::printf("m9 error: %s\n", r.error.c_str());
  CHECK(r.rotate.ok());
  CHECK(r.rotate.rotation_index == 4);
  CHECK(r.rotate.selected_category == "synthetic_static");
  CHECK(r.rotate.dry.encode_runs == 0);
  CHECK(r.rotate.dry.render_runs == 0);
  CHECK(!r.real_encode);  // replay, explicit
  CHECK(r.rotate.encode_runs == 0);
  CHECK(r.profile_name == "default_2m");
  CHECK(r.window_within_cap);
  CHECK(r.psnr_above_floor);
  CHECK(r.held);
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
                     "M9_ROTATE2_SYNTHETIC_ENCODE "
                     "rotation_index=4 rotation_round=2 "
                     "selected_category=synthetic_static "
                     "profile=default_2m"));
  CHECK(any_contains(r.lines, "synthetic=true derived=true"));
  CHECK(any_contains(r.lines, "original_capture=false"));
  CHECK(any_contains(r.lines,
                     "fresh_per_frame_rerender=false"));
  CHECK(any_contains(r.lines, "vbv_bound_bps=3000000"));
  CHECK(any_contains(r.lines, "bound_within_cap=true"));
  CHECK(any_contains(r.lines, "guarantees_window_cap=true"));
  CHECK(any_contains(r.lines, "measured_window_bps=1850000"));
  CHECK(any_contains(r.lines, "measured_psnr_db=41.25"));
  CHECK(any_contains(r.lines, "real_encode=false"));
  CHECK(any_contains(r.lines, "held=true"));
  CHECK(any_contains(r.lines,
                     "legacy_failure_window_bps=3031632"));
  CHECK(any_contains(r.lines,
                     "hardware_encode=NOT_VERIFIED"));
  // False-guarantee categories still written out,
  // never upgraded (advance29 dry lines ride along).
  CHECK(any_contains(
      r.lines,
      "M9_DRY_BATCH_ROTATE_GUARANTEES "
      "category=camera_fresh_rerender "
      "guarantees_window_cap=false"));
  const VbvRotate2SyntheticEncode again =
      run_vbv_rotate2_synthetic_encode(
          dry_inputs(), synthetic_replay_obs());
  CHECK((again.ok() && again.hash == r.hash &&
        again.lines == r.lines));

  // Measured misses are verdicts, not refusals --
  // the guarantee is about the bound, the verdict
  // about the measured window/PSNR.
  VbvRotateEncodeObservation over = synthetic_replay_obs();
  over.measured_window_bps = 3'100'000;
  const VbvRotate2SyntheticEncode over_r =
      run_vbv_rotate2_synthetic_encode(dry_inputs(), over);
  CHECK((over_r.ok() && !over_r.window_within_cap &&
        !over_r.held && over_r.guarantees_window_cap));
  VbvRotateEncodeObservation at_cap = synthetic_replay_obs();
  at_cap.measured_window_bps = 3'000'000;
  const VbvRotate2SyntheticEncode at_cap_r =
      run_vbv_rotate2_synthetic_encode(dry_inputs(), at_cap);
  CHECK((at_cap_r.ok() && at_cap_r.held));
  VbvRotateEncodeObservation blurry = synthetic_replay_obs();
  blurry.measured_psnr_db = 28.5;
  const VbvRotate2SyntheticEncode blurry_r =
      run_vbv_rotate2_synthetic_encode(dry_inputs(), blurry);
  CHECK((blurry_r.ok() && !blurry_r.psnr_above_floor &&
        !blurry_r.held && blurry_r.window_within_cap));
}

void test_m9_rotate2_synthetic_refusals() {
  auto refused = [](const VbvRotateEncodeObservation& obs,
                    const char* needle) {
    const VbvRotate2SyntheticEncode r =
        run_vbv_rotate2_synthetic_encode(dry_inputs(), obs);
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
    auto obs = synthetic_replay_obs();
    obs.category = "camera_motion";  // index 5, not 4
    refused(obs, "CATEGORY_MISMATCH:rotation_index=4:"
                 "selected=synthetic_static");
  }
  {
    // tight_2p5m on the synthetic class refuses:
    // default_2m is pinned.
    auto obs = synthetic_replay_obs();
    obs.bitrate_bps = 2'500'000;
    obs.maxrate_bps = 2'800'000;
    obs.bufsize_bits = 560'000;
    refused(obs, "PROFILE_MISMATCH:profile=default_2m");
  }
  {
    // Downgrading guarantees refuses by name (dual
    // check: bound and dry summary both say true).
    auto obs = synthetic_replay_obs();
    obs.guarantees_window_cap = false;
    refused(obs, "GUARANTEES_MUST_BE_TRUE");
  }
  {
    // Derived synthetic posing as an original
    // capture refuses by name.
    auto obs = synthetic_replay_obs();
    obs.frame_source =
        "synthetic_static_synthetic_derived_ppm_640x360_"
        "original_capture";
    refused(obs, "FRAME_SOURCE_CAPTURE_CLAIM");
    auto obs2 = synthetic_replay_obs();
    obs2.frame_source = "camera_capture_ppm_640x360";
    refused(obs2, "FRAME_SOURCE_CAPTURE_CLAIM");
    auto obs3 = synthetic_replay_obs();
    obs3.frame_source =
        "synthetic_derived_original_frames_ppm";
    refused(obs3, "FRAME_SOURCE_CAPTURE_CLAIM");
  }
  {
    // Fresh-rerender claim on the derived path.
    auto obs = synthetic_replay_obs();
    obs.frame_source =
        "synthetic_static_synthetic_derived_fresh_per_"
        "frame_rerender_ppm_not_original_capture";
    refused(obs, "FRAME_SOURCE_FRESH_CLAIM");
  }
  {
    // Missing disclosure tokens refuse by name.
    auto obs = synthetic_replay_obs();
    obs.frame_source = "synthetic_static_ppm_640x360";
    refused(obs, "FRAME_SOURCE_UNDISCLOSED");
    auto obs2 = synthetic_replay_obs();
    obs2.frame_source =
        "synthetic_derived_ppm_640x360";  // no not_capture
    refused(obs2, "FRAME_SOURCE_UNDISCLOSED");
    auto obs3 = synthetic_replay_obs();
    obs3.frame_source =
        "derived_ppm_640x360_not_original_capture";
    refused(obs3, "FRAME_SOURCE_UNDISCLOSED");  // no synthetic
  }
  {
    auto obs = synthetic_replay_obs();
    obs.real_encode = true;  // encoder stays replay
    refused(obs, "ENCODER_UNEXPECTED:real_encode=true");
  }
  {
    auto obs = synthetic_replay_obs();
    obs.encoder = "ffmpeg_libx264_strict_vbv";
    refused(obs, "ENCODER_UNEXPECTED:real_encode=false");
  }
  {
    auto wet = dry_input("wet");
    wet.dry_run = false;
    const VbvRotate2SyntheticEncode r =
        run_vbv_rotate2_synthetic_encode(
            {dry_input("dry-a"), wet},
            synthetic_replay_obs());
    CHECK(!r.ok());
    CHECK(r.lines.empty());
    CHECK(contains(r.error, "ROTATE_REFUSED"));
    CHECK(contains(r.error, "DRY_BATCH_REFUSED"));
    CHECK(r.legacy_failure_window_bps == 3'031'632);
    CHECK(r.legacy_retained);
  }
}

// ---- M10 cross-check x batch export full chain ----
void test_m10_cross_check_batch_chain() {
  TempDir tmp("wf_adv33_cross_batch_chain");
  AvOffsetSvgBatchTwoTamperConfig cfg;
  cfg.tamper_ids = {"drift_zero", "drift_plus300"};
  const AvOffsetSvgBatchCrossCheckBatchChain full =
      run_av_offset_svg_batch_cross_check_batch_chain(
          chain_items(), tmp.dir, cfg);
  CHECK(full.ok());
  if (!full.ok())
    std::printf("full chain error: %s\n", full.error.c_str());
  const std::vector<std::string> want_stages = {
      "export",       "index",
      "verify_clean", "document_tamper_x2",
      "verify_refused", "tamper_localized_x2",
      "document_restore_x2", "verify_restored",
      "reverify",     "audit_multi",
      "cross_check",  "reverify_after_cross_check"};
  CHECK(full.stages == want_stages);
  CHECK(full.document_count == 5);
  CHECK(full.localized_ids ==
        (std::vector<std::string>{"drift_plus300",
                                  "drift_zero"}));
  CHECK(full.localized_index_positions ==
        (std::vector<std::int64_t>{0, 2}));
  CHECK(full.tamper_offsets == full.chain.tamper_offsets);
  CHECK(full.mismatched == 2);
  CHECK(full.unaffected == 3);
  CHECK(full.total_bytes == full.chain.exported.total_bytes);
  CHECK(full.verify_hash == full.chain.clean.hash);
  CHECK((full.chain.ok() && full.audit.ok() &&
        full.cross.ok()));
  CHECK(full.cross.rows.size() == 5);
  CHECK(full.cross.hash_checked == 5);
  CHECK(full.cross.peak_checked == 5);
  CHECK(full.reverified_after_cross_check.ok());
  CHECK(full.reverified_after_cross_check.hash ==
        full.chain.clean.hash);
  CHECK(full.reverified_after_cross_check.hash ==
        full.chain.restored.hash);
  CHECK(full.reverified_after_cross_check.hash ==
        full.chain.reverified.hash);
  // Directory left restored/clean after the chain.
  const AvOffsetSvgBatchVerification after =
      verify_av_offset_svg_batch(tmp.dir);
  CHECK((after.ok() && after.hash == full.verify_hash));
  for (const std::string& line : full.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(full.lines,
                     "M10_SVG_BATCH_CROSS_CHECK_BATCH_CHAIN_"
                     "STAGE stage=export ok=true"));
  CHECK(any_contains(full.lines,
                     "stage=audit_multi ok=true"));
  CHECK(any_contains(full.lines,
                     "stage=cross_check ok=true"));
  CHECK(any_contains(full.lines,
                     "stage=reverify_after_cross_check "
                     "ok=true"));
  CHECK(any_contains(full.lines,
                     "M10_SVG_BATCH_CROSS_CHECK_BATCH_CHAIN "
                     "documents=5 stages=12"));
  CHECK(any_contains(full.lines,
                     "localized_ids=drift_plus300,"
                     "drift_zero"));
  CHECK(any_contains(full.lines, "mismatched=2 unaffected=3"));
  CHECK(any_contains(full.lines,
                     "reverified_after_cross_check=true"));
  CHECK(any_contains(full.lines, "real_gpu=NOT_VERIFIED"));
  // Deterministic: same items, fresh directory,
  // same stage list and counts (paths inside the
  // audit JSON differ, so hashes are not compared).
  TempDir tmp2("wf_adv33_cross_batch_chain2");
  const AvOffsetSvgBatchCrossCheckBatchChain again =
      run_av_offset_svg_batch_cross_check_batch_chain(
          chain_items(), tmp2.dir, cfg);
  CHECK(again.ok());
  CHECK(again.stages == full.stages);
  CHECK(again.localized_ids == full.localized_ids);
  CHECK(again.tamper_offsets == full.tamper_offsets);
  CHECK(again.verify_hash == full.verify_hash);
  CHECK(again.total_bytes == full.total_bytes);
}

void test_m10_cross_check_batch_chain_refusals() {
  // Pre-write shape refusals through the wrapper:
  // named, no lines/stages, directory untouched.
  {
    TempDir tmp("wf_adv33_cross_batch_dup");
    AvOffsetSvgBatchTwoTamperConfig cfg;
    cfg.tamper_ids = {"drift_zero", "drift_zero"};
    const AvOffsetSvgBatchCrossCheckBatchChain full =
        run_av_offset_svg_batch_cross_check_batch_chain(
            chain_items(), tmp.dir, cfg);
    CHECK(!full.ok());
    CHECK(full.lines.empty());
    CHECK(full.stages.empty());
    CHECK(full.hash == 0);
    CHECK(contains(full.error, "CHAIN_REFUSED"));
    CHECK(contains(full.error, "TAMPER_ID_DUPLICATE"));
    CHECK(!fs::exists(tmp.dir));
  }
  {
    TempDir tmp("wf_adv33_cross_batch_unknown");
    AvOffsetSvgBatchTwoTamperConfig cfg;
    cfg.tamper_ids = {"drift_zero", "drift_nope"};
    const AvOffsetSvgBatchCrossCheckBatchChain full =
        run_av_offset_svg_batch_cross_check_batch_chain(
            chain_items(), tmp.dir, cfg);
    CHECK(!full.ok());
    CHECK(full.lines.empty());
    CHECK(full.stages.empty());
    CHECK(contains(full.error, "TAMPER_ID_UNKNOWN"));
    CHECK(!fs::exists(tmp.dir));
  }
  {
    TempDir tmp("wf_adv33_cross_batch_one");
    AvOffsetSvgBatchTwoTamperConfig cfg;
    cfg.tamper_ids = {"drift_zero"};
    const AvOffsetSvgBatchCrossCheckBatchChain full =
        run_av_offset_svg_batch_cross_check_batch_chain(
            chain_items(), tmp.dir, cfg);
    CHECK(!full.ok());
    CHECK(contains(full.error, "TAMPER_COUNT_INVALID"));
    CHECK(!fs::exists(tmp.dir));
  }
  // Forged artifacts refuse through the advance32
  // cross-check the chain joins (no rows/lines).
  TempDir tmp("wf_adv33_cross_batch_forge");
  AvOffsetSvgBatchTwoTamperConfig cfg;
  cfg.tamper_ids = {"drift_zero", "drift_plus300"};
  const AvOffsetSvgBatchCrossCheckBatchChain full =
      run_av_offset_svg_batch_cross_check_batch_chain(
          chain_items(), tmp.dir, cfg);
  CHECK(full.ok());
  auto forged_audit =
      [&full](const AvOffsetSvgBatchTwoTamperAuditJson& a,
              const char* needle) {
        const AvOffsetSvgBatchMultiLocalizedCrossCheck c =
            cross_check_av_offset_svg_batch_multi_localized_audit_index(a,
                                      full.chain.exported);
        CHECK(!c.ok());
        CHECK(c.rows.empty());
        CHECK(c.lines.empty());
        CHECK(c.hash == 0);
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
    auto e = full.chain.exported;
    e.entries[1].hash ^= 1u;
    const AvOffsetSvgBatchMultiLocalizedCrossCheck c =
        cross_check_av_offset_svg_batch_multi_localized_audit_index(full.audit, e);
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
    const AvOffsetSvgBatchMultiLocalizedCrossCheck c =
        cross_check_av_offset_svg_batch_multi_localized_audit_index(full.audit, e);
    CHECK((!c.ok() && c.rows.empty() && c.lines.empty()));
    CHECK(contains(c.error, "TOTAL_BYTES_MISMATCH"));
  }
}

// ---- AICL detail + panel-diff unified event stream ----
void test_aicl_detail_diff_event_merge() {
  const std::vector<AiclNavDetailMergedPruneStepInput>
      steps = prune_steps();
  CHECK(steps.size() == 15);
  const AiclDetailDiffEventMerge merged =
      build_aicl_detail_diff_event_merge(steps);
  CHECK(merged.ok());
  if (!merged.ok())
    std::printf("aicl merge error: %s\n",
                merged.error.c_str());
  CHECK(merged.step_count == 15);
  CHECK(merged.events.size() == 6);
  CHECK(merged.detail_events == 6);
  // Advance27 diffs carried on expand-hud,
  // expand-game and heal-prune steps name 4 of the
  // 6 transitions; collapse + re-expand steps
  // carried no diff (detail-only).
  CHECK(merged.diff_events == 4);
  CHECK(merged.deduped_events == 4);
  CHECK(merged.detail_only_events == 2);
  CHECK(merged.expand_events == 3);
  CHECK(merged.collapse_events == 1);
  CHECK(merged.prune_events == 2);
  CHECK(!merged.ai_policy_widened);
  CHECK(!merged.a3_online_authorized);
  CHECK(!merged.prune.ai_policy_widened);
  CHECK(!merged.prune.a3_online_authorized);
  const char* want_events[6] = {
      "ENTER_EXPAND:script:hud:expanded=1",
      "ENTER_EXPAND:pkg:game:expanded=2",
      "ENTER_COLLAPSE:pkg:game:expanded=1",
      "ENTER_EXPAND:pkg:game:expanded=2",
      "ENTER_TOGGLE_PRUNED:pkg:game:reason=row_healed:"
      "via=poll",
      "ENTER_TOGGLE_PRUNED:script:hud:reason=row_healed:"
      "via=poll"};
  const char* want_sources[6] = {"both", "both",
                                 "detail_transition",
                                 "detail_transition",
                                 "both", "both"};
  const std::int64_t want_step[6] = {6, 9, 10, 11, 13, 13};
  for (std::size_t i = 0; i < merged.events.size(); ++i) {
    const AiclDetailDiffMergedEvent& e = merged.events[i];
    std::printf("merged seq=%lld step=%s sources=%s %s\n",
                static_cast<long long>(e.sequence),
                e.step_label.c_str(), e.sources.c_str(),
                e.event.c_str());
    CHECK(e.sequence == static_cast<std::int64_t>(i) + 1);
    CHECK(e.event == want_events[i]);
    CHECK(e.sources == want_sources[i]);
    CHECK(e.step_index == want_step[i]);
    if (e.sources == "both")
      CHECK(e.diff_position >= 0);
    else
      CHECK(e.diff_position == -1);
  }
  // Prune step: diff order rises along detail order.
  CHECK(merged.events[4].diff_position == 0);
  CHECK(merged.events[5].diff_position == 1);
  CHECK(merged.events[4].detail_position == 0);
  CHECK(merged.events[5].detail_position == 1);
  // Text: header + two fixed-width lines per event
  // (provenance, then verbatim event untruncated).
  const std::vector<std::string> text_lines =
      split_lines(merged.text);
  CHECK(text_lines.size() == 13);
  for (const std::string& line : text_lines)
    CHECK(line.size() == 100);
  CHECK(contains(text_lines.front(),
                 "[DETAIL+DIFF EVENT STREAM]"));
  CHECK(contains(text_lines.front(), "deduped=4"));
  CHECK(contains(merged.text, "sources=both"));
  CHECK(contains(merged.text, "sources=detail_transition"));
  CHECK(contains(merged.text, "a3_online_authorized=false"));
  for (const std::string& line : merged.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(merged.lines,
                     "AICL_DETAIL_DIFF_MERGED_EVENT seq=1"));
  CHECK(any_contains(merged.lines, "kind=ENTER_COLLAPSE"));
  CHECK(any_contains(merged.lines,
                     "AICL_DETAIL_DIFF_EVENT_MERGE steps=15"));
  CHECK(any_contains(merged.lines, "deduped_events=4"));
  CHECK(any_contains(merged.lines, "detail_only_events=2"));
  CHECK(any_contains(merged.lines,
                     "a3_online_authorized=false"));
  const AiclDetailDiffEventMerge again =
      build_aicl_detail_diff_event_merge(steps);
  CHECK((again.ok() && again.hash == merged.hash &&
        again.text == merged.text &&
        again.lines == merged.lines));
}

void test_aicl_detail_diff_event_merge_refusals() {
  auto refused =
      [](const std::vector<AiclNavDetailMergedPruneStepInput>&
             steps,
         const AiclNavDetailMergedSequenceConfig& cfg,
         const char* needle) {
        const AiclDetailDiffEventMerge merged =
            build_aicl_detail_diff_event_merge(steps, cfg);
        CHECK(!merged.ok());
        CHECK(merged.events.empty());  // no partial stream
        CHECK(merged.text.empty());
        CHECK(merged.lines.empty());
        CHECK(merged.hash == 0);
        if (!contains(merged.error, needle))
          std::printf("merge refusal error: %s (want %s)\n",
                      merged.error.c_str(), needle);
        CHECK(contains(merged.error, needle));
        CHECK(!merged.ai_policy_widened);
        CHECK(!merged.a3_online_authorized);
      };
  const AiclNavDetailMergedSequenceConfig cfg;
  {
    // Diff names the same transition with different
    // verbatim text (expanded count forged): the
    // upstream layers check sets only, the merge
    // names the text conflict.
    auto steps = prune_steps();
    auto& diff = steps[6].merged.nav.diff;
    CHECK(diff.expansion_changes.size() == 1);
    diff.expansion_changes[0].event =
        "ENTER_EXPAND:script:hud:expanded=9";
    refused(steps, cfg,
            "EVENT_TEXT_CONFLICT:step=enter-expand-hud");
    const AiclDetailDiffEventMerge merged =
        build_aicl_detail_diff_event_merge(steps, cfg);
    CHECK(contains(merged.error,
                   "detail_event=ENTER_EXPAND:script:hud:"
                   "expanded=1"));
    CHECK(contains(merged.error,
                   "diff_event=ENTER_EXPAND:script:hud:"
                   "expanded=9"));
  }
  {
    // Diff event kind forged (prune relabelled as
    // collapse in the verbatim text, cause kept).
    auto steps = prune_steps();
    auto& diff = steps[13].merged.nav.diff;
    CHECK(diff.expansion_changes.size() == 2);
    diff.expansion_changes[0].event =
        "ENTER_COLLAPSE:pkg:game:expanded=1";
    refused(steps, cfg, "DIFF_EVENT_CONFLICT");
  }
  {
    // Matched diff events out of detail order on
    // the two-prune heal step.
    auto steps = prune_steps();
    auto& changes =
        steps[13].merged.nav.diff.expansion_changes;
    CHECK(changes.size() == 2);
    std::swap(changes[0], changes[1]);
    refused(steps, cfg,
            "EVENT_ORDER_CONFLICT:step=poll-healed-pruned");
  }
  {
    // No diff carried anywhere: single-source
    // stream is not a merge.
    auto steps = prune_steps();
    for (auto& step : steps)
      step.merged.nav.diff = AiclPanelExpansionDiff{};
    refused(steps, cfg, "NO_DEDUPED_EVENT");
  }
  {
    // Dropped expected prune event wraps the
    // advance32 refusal by name.
    auto steps = prune_steps();
    steps[13].expected_events.pop_back();
    refused(steps, cfg, "PRUNE_SEQUENCE_REFUSED");
    const AiclDetailDiffEventMerge merged =
        build_aicl_detail_diff_event_merge(steps, cfg);
    CHECK(contains(merged.error, "EXPECTED_EVENTS_MISMATCH"));
  }
  {
    AiclNavDetailMergedSequenceConfig widened;
    widened.ai_policy_widened = true;
    refused(prune_steps(), widened, "AI_POLICY_WIDENED");
  }
}

// ---- M11 chain console + deterministic merged text ----
void test_m11_chain_deterministic_merged() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  const ImportBatchProgressReport reversed =
      make_stream_report(true);
  const ImportBatchChainDeterministicMerged merged =
      render_import_batch_chain_deterministic_merged(
          {serial, reversed}, {1, 4});
  CHECK(merged.ok());
  if (!merged.ok())
    std::printf("m11 merged error: %s\n",
                merged.error.c_str());
  CHECK(merged.formal_assets_present == 0);
  CHECK(merged.console.rows.size() == 5);
  CHECK(merged.console_line_count == 8);
  CHECK(merged.deterministic_line_count ==
        merged.deterministic.deterministic_line_count);
  CHECK(merged.chain_hash == merged.console.chain_hash);
  CHECK(merged.chain_hash != 0);
  CHECK(merged.deterministic_hash ==
        merged.deterministic.deterministic_hash);
  CHECK(merged.deterministic_verdict);
  CHECK(merged.per_run_hashes_equal);
  // Header + [1/3] + 8 console + [2/3] + det lines
  // + [3/3] + merged_hash + footer.
  CHECK(merged.line_count ==
        1 + 1 + 8 + 1 + merged.deterministic_line_count +
            1 + 1 + 1);
  const std::vector<std::string> lines =
      split_lines(merged.text);
  CHECK(static_cast<std::int64_t>(lines.size()) ==
        merged.line_count);
  for (const std::string& line : lines)
    CHECK(line.size() == 100);
  std::printf("%s", merged.text.c_str());
  // Section order, exactly.
  CHECK(contains(lines[0], "[CHAIN+DETERMINISTIC MERGED]"));
  CHECK(contains(lines[0], "formal_assets_present=0"));
  CHECK(contains(lines[1], "[1/3 HASH CHAIN CONSOLE VERIFY]"));
  CHECK(contains(lines[2], "[HASH CHAIN CONSOLE VERIFY]"));
  const char* want_names[5] = {"genesis_canonical",
                               "deterministic_report",
                               "stream_counts",
                               "terminal_table",
                               "verdict_footer"};
  for (std::size_t i = 0; i < 5; ++i) {
    CHECK(lines[4 + i] == merged.console.rows[i]);
    CHECK(contains(lines[4 + i], want_names[i]));
    CHECK(contains(lines[4 + i], " OK "));
  }
  CHECK(contains(lines[9], "chain_verified=true"));
  CHECK(contains(lines[10], "[2/3 DETERMINISTIC REPORT]"));
  CHECK(contains(lines[11],
                 "M11 VERDICT+PROGRESS+DETERMINISM REPORT"));
  CHECK(contains(lines[13], "[1/3 VERDICT]"));
  const std::size_t det_end =
      11 + static_cast<std::size_t>(
               merged.deterministic_line_count);
  CHECK(lines[det_end - 1].rfind("formal_assets_present=0 ",
                                 0) == 0);
  CHECK(contains(lines[det_end], "[3/3 MERGED VERDICT]"));
  char hex[17];
  std::snprintf(hex, sizeof(hex), "%016llx",
                static_cast<unsigned long long>(
                    merged.chain_hash));
  CHECK(contains(lines[det_end], hex));
  std::snprintf(hex, sizeof(hex), "%016llx",
                static_cast<unsigned long long>(
                    merged.deterministic_hash));
  CHECK(contains(lines[det_end], hex));
  CHECK(contains(lines[det_end + 1], "merged_hash="));
  CHECK(contains(lines[det_end + 1],
                 "merged_hash_scope=lines_before_this_line"));
  CHECK(contains(lines.back(), "formal_assets_present=0"));
  CHECK(contains(lines.back(), "real_gpu=NOT_VERIFIED"));
  // merged_hash verifiable from the text alone:
  // FNV-1a over every line before the merged_hash
  // line; struct hash over the full text.
  std::string preimage;
  for (std::size_t i = 0; i < det_end + 1; ++i) {
    preimage += lines[i];
    preimage += '\n';
  }
  CHECK(advance20_detail::fnv1a(preimage) ==
        merged.merged_hash);
  CHECK(advance20_detail::fnv1a(merged.text) == merged.hash);
  for (const std::string& line : merged.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(merged.lines,
                     "M11_CHAIN_DETERMINISTIC_MERGED "
                     "workers=1,4 sections=3"));
  CHECK(any_contains(merged.lines, "segment_rows=5 link_ok=5"));
  CHECK(any_contains(merged.lines,
                     "formal_assets_present=0"));
  // Live order excluded: serial+serial merged text
  // identical to serial+reversed.
  const ImportBatchChainDeterministicMerged live_free =
      render_import_batch_chain_deterministic_merged(
          {serial, serial}, {1, 4});
  CHECK((live_free.ok() && live_free.text == merged.text &&
        live_free.hash == merged.hash &&
        live_free.merged_hash == merged.merged_hash));
  // Explicit console+deterministic overload agrees.
  const ImportBatchChainDeterministicMerged explicit_r =
      render_import_batch_chain_deterministic_merged(
          merged.console, merged.deterministic);
  CHECK((explicit_r.ok() && explicit_r.text == merged.text));
  // Width variant renders at exactly that width.
  ImportBatchChainDeterministicMergedConfig wide;
  wide.width = 140;
  const ImportBatchChainDeterministicMerged wide_r =
      render_import_batch_chain_deterministic_merged(
          {serial, reversed}, {1, 4}, wide);
  CHECK(wide_r.ok());
  if (!wide_r.ok())
    std::printf("m11 wide error: %s\n", wide_r.error.c_str());
  // Hashes are over the width-140 text/payloads, so
  // they differ from the width-100 render; the
  // verdicts must not.
  CHECK(wide_r.chain_hash != 0);
  CHECK(wide_r.deterministic_hash != 0);
  CHECK(wide_r.deterministic_verdict ==
        merged.deterministic_verdict);
  CHECK(wide_r.per_run_hashes_equal);
  for (const std::string& line : split_lines(wide_r.text))
    CHECK(line.size() == 140);
}

void test_m11_chain_deterministic_merged_refusals() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  const ImportBatchChainDeterministicMerged good =
      render_import_batch_chain_deterministic_merged(
          {serial, make_stream_report(true)}, {1, 4});
  CHECK(good.ok());
  auto refused_pair =
      [](const ImportBatchHashChainConsole& console,
         const ImportBatchDeterministicReport& det,
         const ImportBatchChainDeterministicMergedConfig& cfg,
         const char* needle) {
        const ImportBatchChainDeterministicMerged m =
            render_import_batch_chain_deterministic_merged(
                console, det, cfg);
        CHECK(!m.ok());
        CHECK(m.text.empty());  // no text on forgery
        CHECK(m.lines.empty());
        CHECK(m.hash == 0);
        CHECK(m.merged_hash == 0);
        if (!contains(m.error, needle))
          std::printf("m11 refusal error: %s (want %s)\n",
                      m.error.c_str(), needle);
        CHECK(contains(m.error, needle));
        CHECK(m.formal_assets_present == 0);
      };
  const ImportBatchChainDeterministicMergedConfig cfg;
  {
    // Tampered console row (payload forged in the
    // row copy; console text untouched).
    auto console = good.console;
    console.rows[2][60] =
        console.rows[2][60] == 'x' ? 'y' : 'x';
    refused_pair(console, good.deterministic, cfg,
                 "CONSOLE_ROW_SHAPE:segment=2");
  }
  {
    // Tampered console text (hash drift).
    auto console = good.console;
    const std::size_t at =
        console.text.find("stream_counts");
    CHECK(at != std::string::npos);
    console.text[at] = 'S';
    refused_pair(console, good.deterministic, cfg,
                 "CONSOLE_ROW_SHAPE");
  }
  {
    // Forged deterministic text byte (width kept):
    // deterministic hash drift names it.
    auto det = good.deterministic;
    const std::size_t at =
        det.deterministic_text.find("canonical");
    CHECK(at != std::string::npos);
    det.deterministic_text[at] = 'C';
    refused_pair(good.console, det, cfg,
                 "DETERMINISTIC_HASH_DRIFT");
  }
  {
    // Deterministic verdict forged over unequal
    // per-run hashes.
    auto det = good.deterministic;
    det.per_run_deterministic_hashes[1] ^= 1u;
    det.per_run_hashes_equal = false;
    det.deterministic = true;
    refused_pair(good.console, det, cfg,
                 "DETERMINISM_INCONSISTENT");
  }
  {
    auto det = good.deterministic;
    det.formal_assets_present = 1;
    refused_pair(good.console, det, cfg,
                 "FORMAL_ASSETS_PRESENT");
    auto console = good.console;
    console.formal_assets_present = 2;
    refused_pair(console, good.deterministic, cfg,
                 "FORMAL_ASSETS_PRESENT");
  }
  {
    ImportBatchChainDeterministicMergedConfig forged;
    forged.formal_assets_present = 1;
    refused_pair(good.console, good.deterministic, forged,
                 "FORMAL_ASSETS_PRESENT");
    ImportBatchChainDeterministicMergedConfig narrow;
    narrow.width = 80;
    refused_pair(good.console, good.deterministic, narrow,
                 "WIDTH_INVALID:80");
  }
  {
    // Workers other than {1,4} refuse upstream.
    const ImportBatchChainDeterministicMerged m =
        render_import_batch_chain_deterministic_merged(
            {serial, serial}, {1, 2});
    CHECK((!m.ok() && m.text.empty() && m.lines.empty()));
    CHECK(contains(m.error, "WORKERS_1_4_REQUIRED"));
    // Nonzero formal report refuses, no text.
    const ImportBatchChainDeterministicMerged m2 =
        render_import_batch_chain_deterministic_merged(
            {make_stream_report(false, 1), serial}, {1, 4});
    CHECK((!m2.ok() && m2.text.empty()));
    CHECK(contains(m2.error, "FORMAL"));
  }
}

}  // namespace

int main() {
  test_m9_rotate2_synthetic();
  test_m9_rotate2_synthetic_refusals();
  test_m10_cross_check_batch_chain();
  test_m10_cross_check_batch_chain_refusals();
  test_aicl_detail_diff_event_merge();
  test_aicl_detail_diff_event_merge_refusals();
  test_m11_chain_deterministic_merged();
  test_m11_chain_deterministic_merged_refusals();
  std::printf(
      "advance33 checks=%d failures=%d "
      "formal_assets_present=0 a3_online_authorized=false "
      "real_gpu=NOT_VERIFIED\n",
      g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
