// M8-M11 advance thirty-ninth-cut tests
// (2026-12-26): M9 rotating spot-check third round
// beach_v17 class at rotation_index=10 (default_2m
// peak fallback pinned, VBV bound 3000000 == cap
// 3000000, guarantees_window_cap=true dual-checked
// against bound + dry summary, guarantees downgrade
// / tight_2p5m refuse by name; observation replayed
// explicitly real_encode=false -- the real ffmpeg
// encode over synthetic derived pan-crop frames
// runs in the demo; synthetic+derived disclosure
// required, capture / fresh claims and replay
// impersonation refuse by name, legacy red 3031632
// retained held=false, measured misses are
// held=false verdicts), M10 advance38 sixteen
// stages joined to the audit export cross-check
// (audit export read back from disk, audit x
// index/entries crossed from the raw bytes,
// eighteen stages; forged audit/index/entry, an
// existing audit target and a bad tamper config
// refuse by name with no lines/stages/JSON, no half
// product), AICL advance38 error-detail merge
// joined to the advance34 event-stream text
// (events one-to-one with cross rows, detail steps
// and caller expected events; forged verbatim /
// kind, duplicate, missing/extra expected events
// and widened policy refuse with no text,
// a3_online_authorized=false), M11 advance38 merged
// verify text joined to the five-segment hash
// chain full re-verification (every segment
// re-verified and crossed against console/verify
// rows, formal_assets_present=0 footer last, toy
// fixture not formal, workers=1/4; tampered
// segment/text/footer or formal claim refuses with
// no text).
// Self-contained main (single TU, no Catch). CPU
// software layer only; real GPU / vsync / audio /
// hardware encode NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance39.cpp -pthread -o /tmp/t39
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance39.h"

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


AvOffsetSvgBatchThreeTamperConfig multi3_cfg() {
  AvOffsetSvgBatchThreeTamperConfig cfg;
  cfg.tamper_ids = {"drift_zero", "drift_minus75",
                    "drift_plus300"};
  return cfg;
}

// ---- M9 rotating third-round beach encode ----
// Observation replay (real_encode=false) in the
// shape of the demo's real derived pan-crop
// encode; never claimed as one here. The real
// ffmpeg encode runs in the demo.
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
  obs.measured_window_bps = 2'669'072;
  obs.measured_avg_bps = 1'956'312;
  obs.measured_psnr_db = 44.37;
  obs.psnr_floor_db = 30.0;
  obs.frames = 96;
  obs.width = 640;
  obs.height = 360;
  obs.fps = 24;
  obs.guarantees_window_cap = true;  // bound == cap
  return obs;
}

void test_m9_rotate3_beach() {
  const char* want_rotation[11] = {
      "synthetic_static", "camera_motion", "beach_v17",
      "camera_fresh_rerender", "synthetic_static",
      "camera_motion", "beach_v17",
      "camera_fresh_rerender", "synthetic_static",
      "camera_motion", "beach_v17"};
  for (int i = 0; i < 11; ++i)
    CHECK(vbv_rotate_category(i) == want_rotation[i]);
  CHECK(kVbvRotate3BeachBoundBps == 3'000'000);
  CHECK(kVbvRotate3BeachBoundBps == kVbvRotateWindowCapBps);
  CHECK(std::string(kVbvRotate3BeachProfile) == "default_2m");
  const VbvRotateEncodeObservation obs = beach_replay_obs();
  const VbvRotate3BeachEncode r =
      run_vbv_rotate3_beach_encode(dry_inputs(), obs);
  CHECK(r.ok());
  if (!r.ok())
    std::printf("m9 rotate3 beach error: %s\n",
                r.error.c_str());
  CHECK(r.rotate.ok());
  CHECK(r.rotate.rotation_index == 10);
  CHECK(r.rotate.selected_category == "beach_v17");
  CHECK(r.rotate.dry.encode_runs == 0);
  CHECK(r.rotate.dry.render_runs == 0);
  CHECK(!r.real_encode);  // replay, explicit
  CHECK(r.rotate.encode_runs == 0);
  CHECK(r.profile_name == "default_2m");
  CHECK(r.window_within_cap);
  CHECK(r.psnr_above_floor);
  CHECK(r.held);
  CHECK(r.guarantees_window_cap);  // bound == cap
  CHECK(r.rotate.guarantees_window_cap);
  CHECK(r.vbv_bound_bps == 3'000'000);
  CHECK(r.window_cap_bps == 3'000'000);
  CHECK(r.legacy_failure_window_bps == 3'031'632);
  CHECK(!r.legacy_held);
  CHECK(r.legacy_retained);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(r.lines, "M9_ROTATE3_BEACH_ENCODE "));
  CHECK(any_contains(r.lines, "rotation_index=10"));
  CHECK(any_contains(r.lines, "rotation_round=3"));
  CHECK(any_contains(r.lines, "selected_category=beach_v17"));
  CHECK(any_contains(r.lines, "profile=default_2m"));
  CHECK(any_contains(r.lines, "peak_fallback=true"));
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
  CHECK(any_contains(r.lines, "guarantees_window_cap=true"));
  CHECK(any_contains(r.lines,
                     "guarantees_dual_checked="
                     "bound+dry_summary"));
  CHECK(any_contains(r.lines, "measured_window_bps=2669072"));
  CHECK(any_contains(r.lines, "measured_psnr_db=44.37"));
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
  const VbvRotate3BeachEncode again =
      run_vbv_rotate3_beach_encode(dry_inputs(), obs);
  CHECK(again.ok() && again.hash == r.hash &&
        again.lines == r.lines);
  {
    // Measured window over cap: held=false verdict,
    // not a refusal; guarantees stay true (bound ==
    // cap), legacy red still retained.
    auto over = obs;
    over.measured_window_bps = 3'031'632;
    const VbvRotate3BeachEncode v =
        run_vbv_rotate3_beach_encode(dry_inputs(), over);
    CHECK(v.ok() && !v.window_within_cap && !v.held);
    CHECK(v.guarantees_window_cap);
    CHECK(v.legacy_failure_window_bps == 3'031'632);
    CHECK(v.legacy_retained && !v.legacy_held);
  }
  {
    auto at_cap = obs;
    at_cap.measured_window_bps = 3'000'000;
    const VbvRotate3BeachEncode v =
        run_vbv_rotate3_beach_encode(dry_inputs(), at_cap);
    CHECK(v.ok() && v.held && v.window_within_cap);
    CHECK(v.guarantees_window_cap);
  }
  {
    auto blurry = obs;
    blurry.measured_psnr_db = 29.99;
    const VbvRotate3BeachEncode v =
        run_vbv_rotate3_beach_encode(dry_inputs(), blurry);
    CHECK(v.ok() && !v.psnr_above_floor && !v.held);
    CHECK(v.window_within_cap);
  }
}

void test_m9_rotate3_beach_refusals() {
  const VbvRotateEncodeObservation obs = beach_replay_obs();
  auto refused = [](const VbvRotateEncodeObservation& o,
                    const char* needle) {
    const VbvRotate3BeachEncode r =
        run_vbv_rotate3_beach_encode(dry_inputs(), o);
    CHECK(!r.ok());
    CHECK(r.lines.empty());  // no half verdict
    CHECK(r.hash == 0);
    CHECK(!r.held);
    CHECK(!r.guarantees_window_cap);
    if (!contains(r.error, needle))
      std::printf("m9 refusal: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(contains(r.error, "M9_ROTATE3_BEACH_ENCODE_"));
    CHECK(r.legacy_failure_window_bps == 3'031'632);
    CHECK(!r.legacy_held);
    CHECK(r.legacy_retained);
    CHECK(r.vbv_bound_bps == 3'000'000);
    CHECK(r.window_cap_bps == 3'000'000);
  };
  {
    auto o = obs;  // guarantees downgrade claim
    o.guarantees_window_cap = false;
    refused(o, "GUARANTEES_MUST_BE_TRUE");
    const VbvRotate3BeachEncode r =
        run_vbv_rotate3_beach_encode(dry_inputs(), o);
    CHECK(contains(r.error, "vbv_bound_bps=3000000"));
    CHECK(contains(r.error, "bound_equals_cap=true"));
    CHECK(contains(r.error, "never_downgraded=true"));
  }
  {
    auto o = obs;  // tight_2p5m: default_2m is pinned
    o.bitrate_bps = 2'500'000;
    o.maxrate_bps = 2'800'000;
    o.bufsize_bits = 560'000;
    refused(o, "PROFILE_MISMATCH");
  }
  {
    auto o = obs;  // posing as the original beach frames
    o.frame_source =
        "beach_v17_synthetic_derived_pan_crop_ppm_"
        "640x360_original_beach_v17_frames_not_fresh_"
        "per_frame_rerender";
    refused(o, "FRAME_SOURCE_CAPTURE_CLAIM");
  }
  {
    auto o = obs;  // posing as a camera capture
    o.frame_source =
        "beach_v17_synthetic_derived_camera_capture_"
        "ppm_not_original_capture_not_fresh_per_frame_"
        "rerender";
    refused(o, "FRAME_SOURCE_CAPTURE_CLAIM");
  }
  {
    auto o = obs;  // posing as a fresh re-render
    o.frame_source =
        "beach_v17_synthetic_derived_fresh_per_frame_"
        "rerender_ppm_not_original_capture";
    refused(o, "FRAME_SOURCE_FRESH_CLAIM");
  }
  {
    auto o = obs;  // undisclosed source
    o.frame_source = "beach_v17_derived_ppm";
    refused(o, "FRAME_SOURCE_UNDISCLOSED");
  }
  {
    auto o = obs;  // replay posing as a real encode
    o.real_encode = true;
    o.encoder = "observation_replay";
    refused(o, "REPLAY_POSES_AS_REAL");
  }
  {
    auto o = obs;  // real encoder without real encode
    o.encoder = "ffmpeg_libx264_strict_vbv";
    refused(o, "REAL_ENCODER_WITHOUT_REAL_ENCODE");
  }
  {
    auto o = obs;  // wrong rotation class
    o.category = "camera_motion";
    refused(o, "CATEGORY_MISMATCH");
  }
}

// ---- M10 sixteen stages + audit export cross ----
void test_m10_multi3_audit_export_cross() {
  TempDir chain_tmp("wf_adv39_multi3_audit_chain");
  TempDir batch_tmp("wf_adv39_multi3_audit_batch");
  TempDir audit_tmp("wf_adv39_multi3_audit_export");
  const AvOffsetSvgBatchMulti3AuditExportCross r =
      run_av_offset_svg_batch_multi3_audit_export_cross(
          chain_items(), chain_tmp.dir, batch_tmp.dir,
          audit_tmp.dir, multi3_cfg());
  CHECK(r.ok());
  if (!r.ok()) {
    std::printf("m10 audit export cross error: %s\n",
                r.error.c_str());
    return;
  }
  CHECK(r.base.ok());
  CHECK(r.base.stages.size() == 16);
  CHECK(r.cross.ok());
  CHECK(r.stages ==
        av_offset_svg_batch_multi3_audit_export_cross_stages());
  CHECK(r.stages.size() == 18);
  CHECK(r.stages[15] == "batch_index_cross_check");
  CHECK(r.stages[16] == "audit_export");
  CHECK(r.stages.back() == "audit_index_entries_cross_check");
  CHECK(r.document_count == 5);
  CHECK(r.mismatched == 3);
  CHECK(r.unaffected == 2);
  CHECK(r.hash_checked == 5);
  CHECK(r.peak_checked == 5);
  CHECK(r.localized_ids ==
        (std::vector<std::string>{"drift_plus300",
                                  "drift_zero",
                                  "drift_minus75"}));
  CHECK(r.localized_index_positions ==
        (std::vector<std::int64_t>{0, 2, 4}));
  CHECK(r.tamper_offsets == r.base.tamper_offsets);
  CHECK(r.total_bytes == r.base.total_bytes);
  CHECK(r.verify_hash == r.base.verify_hash);
  CHECK(r.audit_hash == r.base.audit_hash);
  CHECK(r.audit_hash ==
        advance20_detail::fnv1a(r.audit_json));
  CHECK(r.index_hash == r.base.index_hash);
  CHECK(r.batch_hash == r.base.batch_hash);
  CHECK(r.audit_json == r.base.full.json);
  CHECK(r.index_json == r.base.index_json);
  CHECK(r.tamper_error == r.base.tamper_error);
  CHECK(r.hash != 0);
  CHECK(fs::exists(audit_tmp.dir / "audit.json"));
  CHECK(fs::exists(batch_tmp.dir / "index.json"));
  for (const AvOffsetSvgBatchEntry& e : r.base.batch.entries)
    CHECK(fs::exists(batch_tmp.dir / e.file_name));
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  std::printf("%s", r.audit_json.c_str());
  CHECK(any_contains(
      r.lines,
      "M10_SVG_BATCH_MULTI3_AUDIT_EXPORT_CROSS "
      "documents=5"));
  CHECK(any_contains(r.lines, "stages=18"));
  CHECK(any_contains(r.lines, "audit_export,audit_index_"
                              "entries_cross_check"));
  CHECK(any_contains(r.lines, "audit_bytes_equal_chain=true"));
  CHECK(any_contains(r.lines, "index_bytes_equal_batch=true"));
  CHECK(any_contains(r.lines, "entries_checked=5"));
  CHECK(any_contains(r.lines, "hash_checked=5"));
  CHECK(any_contains(r.lines, "peak_checked=5"));
  CHECK(any_contains(r.lines,
                     "localized_ids=drift_plus300,"
                     "drift_zero,drift_minus75"));
  CHECK(any_contains(r.lines, "mismatched=3 unaffected=2"));
  CHECK(any_contains(r.lines,
                     "artifacts_trusted_structs=false"));
  CHECK(any_contains(r.lines, "real_vsync=NOT_VERIFIED"));
  CHECK(any_contains(r.lines, "real_audio=NOT_VERIFIED"));
  CHECK(any_contains(r.lines, "real_gpu=NOT_VERIFIED"));
  CHECK(any_contains(
      r.lines,
      "M10_SVG_BATCH_MULTI3_AUDIT_EXPORT_CROSS_STAGE "
      "stage=audit_index_entries_cross_check ok=true"));
  const AvOffsetSvgBatchVerification chain_after =
      verify_av_offset_svg_batch(chain_tmp.dir);
  CHECK(chain_after.ok() && chain_after.hash == r.verify_hash);
  const AvOffsetSvgBatchVerification batch_after =
      verify_av_offset_svg_batch(batch_tmp.dir);
  CHECK(batch_after.ok() && batch_after.hash == r.verify_hash);
  // Cross-check overload over the same artifacts
  // agrees exactly.
  const AvOffsetSvgBatchMulti3AuditExportCross again =
      cross_check_av_offset_svg_batch_multi3_audit_export_cross(
          r.base, r.audit_json, r.index_json,
          r.base.batch.entries);
  CHECK(again.ok() && again.hash == r.hash &&
        again.lines == r.lines && again.stages == r.stages &&
        again.audit_json == r.audit_json &&
        again.index_json == r.index_json);
}

void test_m10_multi3_audit_export_cross_refusals() {
  TempDir chain_tmp("wf_adv39_multi3_audit_forge_chain");
  TempDir batch_tmp("wf_adv39_multi3_audit_forge_batch");
  TempDir audit_tmp("wf_adv39_multi3_audit_forge_export");
  const AvOffsetSvgBatchMulti3AuditExportCross good =
      run_av_offset_svg_batch_multi3_audit_export_cross(
          chain_items(), chain_tmp.dir, batch_tmp.dir,
          audit_tmp.dir, multi3_cfg());
  CHECK(good.ok());
  if (!good.ok()) return;
  auto refused = [&good, &chain_tmp](
                     const std::string& audit_json,
                     const std::string& index_json,
                     const std::vector<AvOffsetSvgBatchEntry>&
                         entries,
                     const char* needle) {
    const AvOffsetSvgBatchMulti3AuditExportCross r =
        cross_check_av_offset_svg_batch_multi3_audit_export_cross(
            good.base, audit_json, index_json, entries);
    CHECK(!r.ok());
    CHECK(r.lines.empty());       // no half product
    CHECK(r.stages.empty());      // no half product
    CHECK(r.audit_json.empty());  // no half product
    CHECK(r.index_json.empty());  // no half product
    CHECK(r.hash == 0);
    CHECK(r.document_count == 0);
    CHECK(r.audit_hash == 0);
    CHECK(r.index_hash == 0);
    if (!contains(r.error, needle))
      std::printf("m10 refusal: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(contains(
        r.error, "M10_SVG_BATCH_MULTI3_AUDIT_EXPORT_CROSS_"));
    const AvOffsetSvgBatchVerification after =
        verify_av_offset_svg_batch(chain_tmp.dir);
    CHECK(after.ok() && after.hash == good.verify_hash);
  };
  const std::vector<AvOffsetSvgBatchEntry> entries =
      good.base.batch.entries;
  {
    std::string json = good.audit_json;  // forged count
    CHECK(replace_once(json, "\"document_count\":5",
                       "\"document_count\":4"));
    refused(json, good.index_json, entries,
            "AUDIT_BYTES_DISAGREE");
  }
  {
    std::string json = good.audit_json;  // forged schema
    CHECK(replace_once(json, "multi3", "multi9"));
    refused(json, good.index_json, entries,
            "AUDIT_BYTES_DISAGREE");
  }
  {
    std::string json = good.index_json;  // forged entry id
    CHECK(replace_once(json, "\"id\":\"drift_zero\"",
                       "\"id\":\"drift_zer0\""));
    refused(good.audit_json, json, entries,
            "INDEX_BYTES_DISAGREE");
  }
  refused("", good.index_json, entries, "ARTIFACT_EMPTY");
  refused(good.audit_json, "", entries, "ARTIFACT_EMPTY");
  refused(good.audit_json, good.index_json, {},
          "ARTIFACT_EMPTY");
  {
    std::vector<AvOffsetSvgBatchEntry> forged = entries;
    forged[2].bytes += 1;  // forged entry struct
    refused(good.audit_json, good.index_json, forged,
            "ENTRY_DISAGREE");
  }
  {
    std::vector<AvOffsetSvgBatchEntry> forged = entries;
    std::swap(forged[0], forged[2]);  // swapped entries
    refused(good.audit_json, good.index_json, forged,
            "ENTRY_DISAGREE");
  }
  {
    std::vector<AvOffsetSvgBatchEntry> forged = entries;
    forged.pop_back();  // dropped entry
    refused(good.audit_json, good.index_json, forged,
            "ENTRIES_SHAPE");
  }
  {
    // Audit export target already exists: no clobber,
    // no half product.
    TempDir chain2("wf_adv39_multi3_audit_exists_chain");
    TempDir batch2("wf_adv39_multi3_audit_exists_batch");
    TempDir audit2("wf_adv39_multi3_audit_exists_export");
    std::error_code ec;
    fs::create_directories(audit2.dir, ec);
    {
      std::ofstream pre(audit2.dir / "audit.json", std::ios::binary);  // binary: no CRLF translation (Windows)
      pre << "{}\n";
    }
    const AvOffsetSvgBatchMulti3AuditExportCross r =
        run_av_offset_svg_batch_multi3_audit_export_cross(
            chain_items(), chain2.dir, batch2.dir, audit2.dir,
            multi3_cfg());
    CHECK(!r.ok());
    CHECK(r.lines.empty());
    CHECK(r.stages.empty());
    CHECK(r.audit_json.empty());
    CHECK(contains(r.error, "AUDIT_EXPORT_TARGET_EXISTS"));
    CHECK(fs::exists(audit2.dir / "audit.json"));
  }
  {
    // Tamper config forgery through the one-call
    // chain: two ids refuse, audit dir untouched.
    TempDir chain3("wf_adv39_multi3_audit_badcfg_chain");
    TempDir batch3("wf_adv39_multi3_audit_badcfg_batch");
    TempDir audit3("wf_adv39_multi3_audit_badcfg_export");
    AvOffsetSvgBatchThreeTamperConfig cfg;
    cfg.tamper_ids = {"drift_zero", "drift_plus300"};
    const AvOffsetSvgBatchMulti3AuditExportCross r =
        run_av_offset_svg_batch_multi3_audit_export_cross(
            chain_items(), chain3.dir, batch3.dir, audit3.dir,
            cfg);
    CHECK(!r.ok());
    CHECK(r.lines.empty());
    CHECK(r.stages.empty());
    CHECK(r.audit_json.empty());
    CHECK(contains(r.error, "BATCH_EXPORT_INDEX_REFUSED"));
    CHECK(!fs::exists(audit3.dir / "audit.json"));
  }
}

// ---- AICL detail merge x event-stream text ----
void test_aicl_detail_merge_event_text() {
  const std::vector<AiclNavDetailMergedPruneStepInput> steps =
      prune_steps();
  CHECK(steps.size() == 15);
  const AiclDetailMergeEventText r =
      build_aicl_detail_merge_event_text(steps);
  CHECK(r.ok());
  if (!r.ok()) {
    std::printf("aicl detail merge event text error: %s\n",
                r.error.c_str());
    return;
  }
  CHECK(r.detail_merge.ok());
  CHECK(r.event_text.ok());
  CHECK(r.step_count == 15);
  CHECK(r.event_count == 6);
  CHECK(r.detail_steps == 7);
  CHECK(r.detail_blocks == 10);
  CHECK(r.max_expanded == 2);
  CHECK(r.expand_events == 3);
  CHECK(r.collapse_events == 1);
  CHECK(r.prune_events == 2);
  CHECK(r.deduped_events + r.detail_only_events == 6);
  CHECK(r.sequence_hash == r.event_text.sequence_hash);
  CHECK(r.sequence_hash == r.detail_merge.sequence_hash);
  CHECK(!r.ai_policy_widened);
  CHECK(!r.a3_online_authorized);
  CHECK(r.detail_line_count == r.detail_merge.line_count);
  CHECK(r.event_line_count == r.event_text.line_count);
  CHECK(r.line_count == r.detail_line_count + 6 + 2);
  const std::vector<std::string> lines = split_lines(r.text);
  CHECK(static_cast<std::int64_t>(lines.size()) ==
        r.line_count);
  for (const std::string& line : lines)
    CHECK(line.size() == 100);
  // Advance38 text verbatim, then event lines.
  const std::vector<std::string> detail_lines =
      split_lines(r.detail_merge.text);
  for (std::size_t i = 0; i < detail_lines.size(); ++i)
    CHECK(lines[i] == detail_lines[i]);
  CHECK(contains(lines[detail_lines.size()],
                 "event seq=1 step=enter-expand-hud "
                 "kind=ENTER_EXPAND id=script:hud"));
  CHECK(contains(lines[lines.size() - 2],
                 "event_merge steps=15 events=6"));
  CHECK(contains(lines.back(),
                 "detail_merge_event_text_one_to_one"));
  CHECK(contains(lines.back(), "a3_online_authorized=false"));
  CHECK(contains(lines.back(), "gui=false"));
  CHECK(r.hash == advance20_detail::fnv1a(r.text));
  // One-to-one: event verbatim texts against the
  // caller expected events, step by step.
  std::size_t cursor = 0;
  for (std::size_t i = 0; i < steps.size(); ++i) {
    for (const std::string& want : steps[i].expected_events) {
      CHECK(cursor < r.event_text.merge.events.size());
      if (cursor < r.event_text.merge.events.size()) {
        CHECK(r.event_text.merge.events[cursor].event == want);
        CHECK(r.event_text.merge.events[cursor].step_index ==
              static_cast<std::int64_t>(i));
        CHECK(r.event_text.merge.events[cursor].sequence ==
              static_cast<std::int64_t>(cursor) + 1);
      }
      ++cursor;
    }
    CHECK(r.detail_merge.detail.steps[i].detail_ids ==
          steps[i].merged.expected_detail_ids);
  }
  CHECK(cursor == 6);
  std::printf("%s", r.text.c_str());
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(r.lines,
                     "AICL_DETAIL_MERGE_EVENT_TEXT "
                     "steps=15 events=6"));
  CHECK(any_contains(r.lines,
                     "detail_steps=7 detail_blocks=10 "
                     "max_expanded=2"));
  CHECK(any_contains(r.lines, "expand_events=3"));
  CHECK(any_contains(r.lines, "collapse_events=1"));
  CHECK(any_contains(r.lines, "prune_events=2"));
  CHECK(any_contains(
      r.lines,
      "correspondence=detail_merge_event_text_one_to_one"));
  CHECK(any_contains(r.lines,
                     "missing_extra_duplicate_refused=true"));
  CHECK(any_contains(r.lines, "ai_policy_widened=false"));
  CHECK(any_contains(r.lines, "a3_online_authorized=false"));
  CHECK(any_contains(r.lines, "gui=false"));
  const AiclDetailMergeEventText again =
      cross_check_aicl_detail_merge_event_text(
          r.detail_merge, r.event_text, steps);
  CHECK(again.ok() && again.hash == r.hash &&
        again.text == r.text && again.lines == r.lines);
}

void test_aicl_detail_merge_event_text_refusals() {
  const std::vector<AiclNavDetailMergedPruneStepInput> steps =
      prune_steps();
  const AiclDetailMergeEventText good =
      build_aicl_detail_merge_event_text(steps);
  CHECK(good.ok());
  if (!good.ok()) return;
  auto refused = [](const AiclNavSequenceDetailMerge& detail,
                    const AiclEventMergeTextSequence& event_text,
                    const std::vector<
                        AiclNavDetailMergedPruneStepInput>&
                        inputs,
                    const AiclDetailMergeEventTextConfig& cfg,
                    const char* needle) {
    const AiclDetailMergeEventText r =
        cross_check_aicl_detail_merge_event_text(
            detail, event_text, inputs, cfg);
    CHECK(!r.ok());
    CHECK(r.text.empty());   // no partial result
    CHECK(r.lines.empty());  // no partial result
    CHECK(r.hash == 0);
    CHECK(!r.a3_online_authorized);
    if (!contains(r.error, needle))
      std::printf("aicl refusal: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(contains(r.error, "AICL_DETAIL_MERGE_EVENT_TEXT_"));
  };
  const AiclDetailMergeEventTextConfig cfg;
  {
    // Forged verbatim event line in the text.
    AiclEventMergeTextSequence event_text = good.event_text;
    CHECK(replace_once(event_text.text,
                       "event=ENTER_EXPAND:script:hud",
                       "event=ENTER_EXPAND:script:hux"));
    refused(good.detail_merge, event_text, steps, cfg,
            "EVENT_TEXT_DISAGREE");
  }
  {
    // Forged event kind in the merge struct.
    AiclEventMergeTextSequence event_text = good.event_text;
    event_text.merge.events[0].kind = "ENTER_COLLAPSE";
    refused(good.detail_merge, event_text, steps, cfg,
            "EVENT_TEXT_DISAGREE");
  }
  {
    // Duplicate event.
    AiclEventMergeTextSequence event_text = good.event_text;
    // Two prune events share the heal step; making
    // the second a copy of the first is a duplicate.
    event_text.merge.events[5].event =
        event_text.merge.events[4].event;
    refused(good.detail_merge, event_text, steps, cfg,
            "EVENT_DUPLICATE");
  }
  {
    // Dropped expected prune event in the inputs.
    auto inputs = steps;
    for (auto& in : inputs)
      if (in.merged.nav.label == "poll-healed-pruned")
        in.expected_events.pop_back();
    refused(good.detail_merge, good.event_text, inputs, cfg,
            "EXPECTED_EVENTS_DISAGREE");
  }
  {
    // Extra expected event in the inputs.
    auto inputs = steps;
    inputs[0].expected_events.push_back(
        "ENTER_EXPAND:pkg:game:expanded=1");
    refused(good.detail_merge, good.event_text, inputs, cfg,
            "EXPECTED_EVENTS_DISAGREE");
  }
  {
    // Forged detail count on the detail merge side.
    AiclNavSequenceDetailMerge detail = good.detail_merge;
    detail.event_count += 1;
    refused(detail, good.event_text, steps, cfg,
            "COUNT_DISAGREE");
  }
  {
    AiclDetailMergeEventTextConfig widened;
    widened.ai_policy_widened = true;
    refused(good.detail_merge, good.event_text, steps,
            widened, "AI_POLICY_WIDENED");
    const AiclDetailMergeEventText r =
        build_aicl_detail_merge_event_text(steps, widened);
    CHECK(!r.ok() && r.text.empty());
    CHECK(contains(r.error, "AI_POLICY_WIDENED"));
    CHECK(!r.a3_online_authorized);
  }
}

// ---- M11 console merge x hash chain full ----
void test_m11_console_merge_chain_full() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  const ImportBatchProgressReport reversed =
      make_stream_report(true);
  const ImportBatchConsoleMergeChainFull r =
      render_import_batch_console_merge_chain_full(
          {serial, reversed}, {1, 4});
  CHECK(r.ok());
  if (!r.ok()) {
    std::printf("m11 chain full error: %s\n",
                r.error.c_str());
    return;
  }
  CHECK(r.merged.ok());
  CHECK(r.verification.ok());
  CHECK(r.verification.verified);
  CHECK(r.segment_count == 5);
  CHECK(r.segments.size() == 5);
  CHECK(r.chain_hash != 0);
  CHECK(r.chain_hash == r.merged.chain_hash);
  CHECK(r.chain_hash == r.verification.chain_hash);
  CHECK(r.chain_hash == r.segments.back().hash);
  CHECK(r.deterministic_hash == r.merged.deterministic_hash);
  CHECK(r.report_hash == r.merged.report_hash);
  CHECK(r.merged_hash == r.merged.merged_hash);
  CHECK(r.console_hash == r.merged.console_hash);
  CHECK(r.deterministic_verdict);
  CHECK(r.per_run_hashes_equal);
  CHECK(r.toy_fixture_not_formal);
  CHECK(r.formal_assets_present == 0);
  CHECK(r.merged_line_count == r.merged.line_count);
  CHECK(r.line_count == r.merged_line_count + 7);
  const std::vector<std::string> lines = split_lines(r.text);
  CHECK(static_cast<std::int64_t>(lines.size()) ==
        r.line_count);
  for (const std::string& line : lines)
    CHECK(line.size() == 100);
  // Advance38 text verbatim, then chain-full lines,
  // formal footer last.
  const std::vector<std::string> merged_lines =
      split_lines(r.merged.text);
  for (std::size_t i = 0; i < merged_lines.size(); ++i)
    CHECK(lines[i] == merged_lines[i]);
  const char* want_names[5] = {"genesis_canonical",
                               "deterministic_report",
                               "stream_counts",
                               "terminal_table",
                               "verdict_footer"};
  for (std::size_t i = 0; i < 5; ++i) {
    CHECK(r.segments[i].name == want_names[i]);
    CHECK(contains(lines[merged_lines.size() + i],
                   "chain_full i=" + std::to_string(i)));
    CHECK(contains(lines[merged_lines.size() + i],
                   want_names[i]));
    CHECK(contains(lines[merged_lines.size() + i], "ok=true"));
    if (i > 0)
      CHECK(r.segments[i].prev_hash == r.segments[i - 1].hash);
  }
  CHECK(contains(lines[lines.size() - 2],
                 "chain_full segments=5"));
  CHECK(contains(lines[lines.size() - 2], "verified=true"));
  CHECK(contains(lines.back(), "chain_full_merge segments=5"));
  CHECK(contains(lines.back(),
                 "toy_fixture_not_formal=true"));
  CHECK(contains(lines.back(), "formal_assets_present=0"));
  CHECK(r.footer_line ==
        "chain_full_merge segments=5 "
        "toy_fixture_not_formal=true "
        "formal_assets_present=0");
  CHECK(r.hash == advance20_detail::fnv1a(r.text));
  std::printf("%s", r.text.c_str());
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(
      r.lines,
      "IMPORT_BATCH_CONSOLE_MERGE_CHAIN_FULL segments=5"));
  CHECK(any_contains(r.lines, "segments_reverified=5"));
  CHECK(any_contains(r.lines, "console_rows=5"));
  CHECK(any_contains(r.lines, "rows_aligned=true"));
  CHECK(any_contains(r.lines, "chain_hash_reverified=true"));
  CHECK(any_contains(r.lines, "footer_last=true"));
  CHECK(any_contains(r.lines,
                     "deterministic_verdict=true"));
  CHECK(any_contains(r.lines, "per_run_hashes_equal=true"));
  CHECK(any_contains(r.lines, "toy_fixture_not_formal=true"));
  CHECK(any_contains(r.lines, "formal_assets_present=0"));
  CHECK(any_contains(r.lines, "real_gpu=NOT_VERIFIED"));
  // Explicit merged + segments agree with the reports
  // overload; handed text verifies; swapped report
  // order merges identically (workers=1/4 both).
  const ImportBatchConsoleMergeChainFull explicit_r =
      render_import_batch_console_merge_chain_full(
          r.merged, r.segments);
  CHECK(explicit_r.ok() && explicit_r.hash == r.hash &&
        explicit_r.text == r.text &&
        explicit_r.footer_line == r.footer_line);
  const ImportBatchConsoleMergeChainFull verified =
      verify_import_batch_console_merge_chain_full_text(
          r.merged, r.segments, r.text);
  CHECK(verified.ok() && verified.hash == r.hash &&
        verified.text == r.text);
  const ImportBatchConsoleMergeChainFull swapped =
      render_import_batch_console_merge_chain_full(
          {reversed, serial}, {1, 4});
  CHECK(swapped.ok() && swapped.hash == r.hash &&
        swapped.text == r.text &&
        swapped.chain_hash == r.chain_hash);
}

void test_m11_console_merge_chain_full_refusals() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  const ImportBatchProgressReport reversed =
      make_stream_report(true);
  const ImportBatchConsoleMergeChainFull good =
      render_import_batch_console_merge_chain_full(
          {serial, reversed}, {1, 4});
  CHECK(good.ok());
  if (!good.ok()) return;
  auto refused = [&good](
                     const ImportBatchChainTailConsoleMerge&
                         merged,
                     const std::vector<
                         ImportBatchHashChainSegment>& segments,
                     const ImportBatchConsoleMergeChainFullConfig&
                         cfg,
                     const char* needle) {
    const ImportBatchConsoleMergeChainFull r =
        render_import_batch_console_merge_chain_full(
            merged, segments, cfg);
    CHECK(!r.ok());
    CHECK(r.text.empty());   // no text on refusal
    CHECK(r.lines.empty());  // no lines on refusal
    CHECK(r.hash == 0);
    CHECK(r.formal_assets_present == 0);
    if (!contains(r.error, needle))
      std::printf("m11 refusal: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(contains(r.error,
                   "IMPORT_BATCH_CONSOLE_MERGE_CHAIN_FULL_"));
  };
  const ImportBatchConsoleMergeChainFullConfig cfg;
  for (std::size_t i = 0; i < 5; ++i) {
    auto segments = good.segments;  // tampered payload
    segments[i].payload += "x";
    refused(good.merged, segments, cfg, "SEGMENT_DISAGREE");
  }
  {
    auto segments = good.segments;  // tampered hash
    segments[2].hash ^= 1;
    refused(good.merged, segments, cfg, "SEGMENT_DISAGREE");
  }
  {
    auto segments = good.segments;  // renamed segment
    segments[1].name = "deterministic_reporx";
    refused(good.merged, segments, cfg, "SEGMENT_DISAGREE");
  }
  {
    auto segments = good.segments;  // dropped segment
    segments.pop_back();
    refused(good.merged, segments, cfg, "SEGMENT_COUNT");
  }
  {
    // Tampered merged text (footer formal claim).
    ImportBatchChainTailConsoleMerge merged = good.merged;
    CHECK(replace_once(merged.text,
                       "formal_assets_present=0",
                       "formal_assets_present=1"));
    refused(merged, good.segments, cfg,
            "MERGED_TEXT_DISAGREE");
  }
  {
    ImportBatchConsoleMergeChainFullConfig formal_cfg;
    formal_cfg.formal_assets_present = 1;
    refused(good.merged, good.segments, formal_cfg,
            "FORMAL_ASSETS_PRESENT");
  }
  {
    ImportBatchConsoleMergeChainFullConfig toy_cfg;
    toy_cfg.toy_fixture_not_formal = false;
    refused(good.merged, good.segments, toy_cfg,
            "TOY_FIXTURE_NOT_ASSERTED");
  }
  {
    // Forged footer in handed text.
    std::string forged = good.text;
    const std::size_t at =
        forged.rfind("formal_assets_present=0");
    CHECK(at != std::string::npos);
    forged[at + 22] = '1';
    const ImportBatchConsoleMergeChainFull r =
        verify_import_batch_console_merge_chain_full_text(
            good.merged, good.segments, forged);
    CHECK(!r.ok() && r.text.empty() && r.lines.empty());
    CHECK(contains(r.error, "FOOTER_LINE_MISMATCH"));
  }
  {
    // Forged segment line in handed text.
    std::string forged = good.text;
    CHECK(replace_once(forged, "chain_full i=2 stream_counts",
                       "chain_full i=2 stream_countx"));
    const ImportBatchConsoleMergeChainFull r =
        verify_import_batch_console_merge_chain_full_text(
            good.merged, good.segments, forged);
    CHECK(!r.ok() && r.text.empty() && r.lines.empty());
    CHECK(contains(r.error, "TEXT_BYTES_DISAGREE"));
  }
  {
    const ImportBatchConsoleMergeChainFull r =
        render_import_batch_console_merge_chain_full(
            {serial, reversed}, {1, 2});
    CHECK(!r.ok() && r.text.empty() && r.lines.empty());
    CHECK(contains(r.error, "WORKERS_1_4_REQUIRED"));
  }
}

}  // namespace

int main() {
  test_m9_rotate3_beach();
  test_m9_rotate3_beach_refusals();
  test_m10_multi3_audit_export_cross();
  test_m10_multi3_audit_export_cross_refusals();
  test_aicl_detail_merge_event_text();
  test_aicl_detail_merge_event_text_refusals();
  test_m11_console_merge_chain_full();
  test_m11_console_merge_chain_full_refusals();
  std::printf(
      "advance39 checks=%d failures=%d "
      "carrier=0/4 template=0/7 READY=NONE "
      "real_gpu=NOT_VERIFIED formal_assets=0\n",
      g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
