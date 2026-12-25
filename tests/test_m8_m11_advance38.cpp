// M8-M11 advance thirty-eighth-cut tests
// (2026-12-26): M9 rotating spot-check third round
// camera_motion class at rotation_index=9
// (tight_2p5m pinned, VBV bound 3360000 > cap
// 3000000, guarantees_window_cap=false dual-checked
// against bound + dry summary, guarantees upgrade /
// default_2m refuse by name and are never upgraded;
// observation replayed explicitly real_encode=false
// -- the real ffmpeg encode over synthetic derived
// pan-crop frames runs in the demo; synthetic+
// derived disclosure required, capture / fresh
// claims and replay impersonation refuse by name,
// legacy red 3031632 retained held=false, measured
// misses are held=false verdicts), M10 multi3
// full-chain audit JSON (advance37, thirteen
// stages) joined to the batch multi-document
// export index layer (batch export to a second
// directory, index JSON read back and crossed
// entry-by-entry and byte-by-byte against the
// chain, sixteen stages; forged batch entry /
// index schema/key order/entry/count/tail refuses
// by name with no lines/stages/index JSON, no half
// product, chain directory restored), AICL
// advance37 navigation sequence joined to the
// error-detail expansion merge check (detail ids /
// ERROR DETAIL blocks / detail inputs / expected
// ids correspond one-to-one with each nav step's
// expanded set; missing/extra/duplicate/order
// drift and widened policy refuse with no text,
// a3_online_authorized=false), M11 advance37
// chain-tail report joined to the advance32
// console verify rows in one merged report
// (row-for-row alignment against segments and
// verify rows, formal_assets_present=0 footer
// last, toy fixture not formal, workers=1/4;
// tampered row/segment/footer or formal claim
// refuses with no text).
// Self-contained main (single TU, no Catch). CPU
// software layer only; real GPU / vsync / audio /
// hardware encode NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance38.cpp -pthread -o /tmp/t38
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance38.h"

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

// ---- M9 rotating third-round camera encode ----
// Observation replay (real_encode=false) in the
// shape of the demo's real derived pan-crop
// encode; never claimed as one here. The real
// ffmpeg encode runs in the demo.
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
  obs.measured_window_bps = 2'915'072;
  obs.measured_avg_bps = 2'438'312;
  obs.measured_psnr_db = 38.41;
  obs.psnr_floor_db = 30.0;
  obs.frames = 96;
  obs.width = 640;
  obs.height = 360;
  obs.fps = 24;
  obs.guarantees_window_cap = false;  // bound > cap
  return obs;
}

void test_m9_rotate3_camera() {
  const char* want_rotation[10] = {
      "synthetic_static", "camera_motion", "beach_v17",
      "camera_fresh_rerender", "synthetic_static",
      "camera_motion", "beach_v17",
      "camera_fresh_rerender", "synthetic_static",
      "camera_motion"};
  for (int i = 0; i < 10; ++i)
    CHECK(vbv_rotate_category(i) == want_rotation[i]);
  CHECK(kVbvRotate3CameraBoundBps == 3'360'000);
  CHECK(kVbvRotate3CameraBoundBps > kVbvRotateWindowCapBps);
  CHECK(std::string(kVbvRotate3CameraProfile) == "tight_2p5m");
  const VbvRotateEncodeObservation obs = camera_replay_obs();
  const VbvRotate3CameraEncode r =
      run_vbv_rotate3_camera_encode(dry_inputs(), obs);
  CHECK(r.ok());
  if (!r.ok())
    std::printf("m9 rotate3 camera error: %s\n",
                r.error.c_str());
  CHECK(r.rotate.ok());
  CHECK(r.rotate.rotation_index == 9);
  CHECK(r.rotate.selected_category == "camera_motion");
  CHECK(r.rotate.dry.encode_runs == 0);
  CHECK(r.rotate.dry.render_runs == 0);
  CHECK(!r.real_encode);  // replay, explicit
  CHECK(r.rotate.encode_runs == 0);
  CHECK(r.profile_name == "tight_2p5m");
  CHECK(r.window_within_cap);
  CHECK(r.psnr_above_floor);
  CHECK(r.held);
  CHECK(!r.guarantees_window_cap);  // bound > cap
  CHECK(!r.rotate.guarantees_window_cap);
  CHECK(r.vbv_bound_bps == 3'360'000);
  CHECK(r.window_cap_bps == 3'000'000);
  CHECK(r.legacy_failure_window_bps == 3'031'632);
  CHECK(!r.legacy_held);
  CHECK(r.legacy_retained);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(r.lines, "M9_ROTATE3_CAMERA_ENCODE "));
  CHECK(any_contains(r.lines, "rotation_index=9"));
  CHECK(any_contains(r.lines, "rotation_round=3"));
  CHECK(any_contains(r.lines,
                     "selected_category=camera_motion"));
  CHECK(any_contains(r.lines, "profile=tight_2p5m"));
  CHECK(any_contains(r.lines,
                     "synthetic=true derived=true "
                     "pan_crop=true"));
  CHECK(any_contains(r.lines, "original_capture=false"));
  CHECK(any_contains(r.lines, "camera_capture=false"));
  CHECK(any_contains(r.lines,
                     "fresh_per_frame_rerender=false"));
  CHECK(any_contains(r.lines, "vbv_bound_bps=3360000"));
  CHECK(any_contains(r.lines, "bound_exceeds_cap=true"));
  CHECK(any_contains(r.lines, "guarantees_window_cap=false"));
  CHECK(any_contains(r.lines,
                     "guarantees_dual_checked="
                     "bound+dry_summary"));
  CHECK(any_contains(r.lines, "never_upgraded=true"));
  CHECK(any_contains(r.lines, "measured_window_bps=2915072"));
  CHECK(any_contains(r.lines, "measured_psnr_db=38.41"));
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
  const VbvRotate3CameraEncode again =
      run_vbv_rotate3_camera_encode(dry_inputs(), obs);
  CHECK((again.ok() && again.hash == r.hash &&
        again.lines == r.lines));
  {
    // Measured window over cap: held=false verdict,
    // not a refusal; guarantees stay false, legacy
    // red still retained.
    auto over = obs;
    over.measured_window_bps = 3'031'632;
    const VbvRotate3CameraEncode v =
        run_vbv_rotate3_camera_encode(dry_inputs(), over);
    CHECK((v.ok() && !v.window_within_cap && !v.held));
    CHECK(!v.guarantees_window_cap);
    CHECK(v.legacy_failure_window_bps == 3'031'632);
    CHECK((v.legacy_retained && !v.legacy_held));
  }
  {
    auto at_cap = obs;
    at_cap.measured_window_bps = 3'000'000;
    const VbvRotate3CameraEncode v =
        run_vbv_rotate3_camera_encode(dry_inputs(), at_cap);
    CHECK((v.ok() && v.held && v.window_within_cap));
    CHECK(!v.guarantees_window_cap);  // never upgraded
  }
  {
    auto blurry = obs;
    blurry.measured_psnr_db = 29.99;
    const VbvRotate3CameraEncode v =
        run_vbv_rotate3_camera_encode(dry_inputs(), blurry);
    CHECK((v.ok() && !v.psnr_above_floor && !v.held));
    CHECK(v.window_within_cap);
  }
}

void test_m9_rotate3_camera_refusals() {
  const VbvRotateEncodeObservation obs = camera_replay_obs();
  auto refused = [](const VbvRotateEncodeObservation& o,
                    const char* needle) {
    const VbvRotate3CameraEncode r =
        run_vbv_rotate3_camera_encode(dry_inputs(), o);
    CHECK(!r.ok());
    CHECK(r.lines.empty());  // no half verdict
    CHECK(r.hash == 0);
    CHECK(!r.held);
    CHECK(!r.guarantees_window_cap);
    if (!contains(r.error, needle))
      std::printf("m9 refusal: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(contains(r.error, "M9_ROTATE3_CAMERA_ENCODE_"));
    CHECK(r.legacy_failure_window_bps == 3'031'632);
    CHECK(!r.legacy_held);
    CHECK(r.legacy_retained);
    CHECK(r.vbv_bound_bps == 3'360'000);
    CHECK(r.window_cap_bps == 3'000'000);
  };
  {
    auto o = obs;  // guarantees upgrade claim
    o.guarantees_window_cap = true;
    refused(o, "GUARANTEES_MUST_BE_FALSE");
    const VbvRotate3CameraEncode r =
        run_vbv_rotate3_camera_encode(dry_inputs(), o);
    CHECK(contains(r.error, "vbv_bound_bps=3360000"));
    CHECK(contains(r.error, "window_cap_bps=3000000"));
    CHECK(contains(r.error, "bound_exceeds_cap=true"));
    CHECK(contains(r.error, "never_upgraded=true"));
  }
  {
    auto o = obs;  // default_2m: tight_2p5m is pinned
    o.bitrate_bps = 2'000'000;
    o.maxrate_bps = 2'400'000;
    o.bufsize_bits = 600'000;
    refused(o, "PROFILE_MISMATCH");
  }
  {
    auto o = obs;  // posing as an original capture
    o.frame_source =
        "camera_motion_synthetic_derived_pan_crop_ppm_"
        "640x360_original_capture_not_fresh_per_frame_"
        "rerender";
    refused(o, "FRAME_SOURCE_CAPTURE_CLAIM");
  }
  {
    auto o = obs;  // posing as a camera capture
    o.frame_source =
        "camera_motion_synthetic_derived_camera_capture_"
        "ppm_not_original_capture_not_fresh_per_frame_"
        "rerender";
    refused(o, "FRAME_SOURCE_CAPTURE_CLAIM");
  }
  {
    auto o = obs;  // posing as a fresh re-render
    o.frame_source =
        "camera_motion_synthetic_derived_fresh_per_frame_"
        "rerender_ppm_not_original_capture";
    refused(o, "FRAME_SOURCE_FRESH_CLAIM");
  }
  {
    auto o = obs;  // undisclosed source
    o.frame_source = "camera_motion_derived_ppm";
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
    o.category = "synthetic_static";
    refused(o, "CATEGORY_MISMATCH");
  }
}

// ---- M10 multi3 batch export index ----
void test_m10_multi3_batch_export_index() {
  TempDir chain_tmp("wf_adv38_multi3_batch_chain");
  TempDir batch_tmp("wf_adv38_multi3_batch_export");
  const AvOffsetSvgBatchMulti3BatchExportIndex r =
      run_av_offset_svg_batch_multi3_batch_export_index(
          chain_items(), chain_tmp.dir, batch_tmp.dir,
          multi3_cfg());
  CHECK(r.ok());
  if (!r.ok()) {
    std::printf("m10 batch index error: %s\n",
                r.error.c_str());
    return;
  }
  CHECK(r.full.ok());
  CHECK(r.full.stages.size() == 13);
  CHECK(r.batch.ok());
  CHECK(r.stages ==
        av_offset_svg_batch_multi3_batch_export_index_stages());
  CHECK(r.stages.size() == 16);
  CHECK(r.stages[12] == "audit_json_cross_check");
  CHECK(r.stages[13] == "batch_export");
  CHECK(r.stages[14] == "batch_index_json");
  CHECK(r.stages.back() == "batch_index_cross_check");
  CHECK(r.document_count == 5);
  CHECK(r.mismatched == 3);
  CHECK(r.unaffected == 2);
  CHECK(r.localized_ids ==
        (std::vector<std::string>{"drift_plus300",
                                  "drift_zero",
                                  "drift_minus75"}));
  CHECK(r.localized_index_positions ==
        (std::vector<std::int64_t>{0, 2, 4}));
  CHECK(r.tamper_offsets == r.full.tamper_offsets);
  CHECK(r.total_bytes == r.full.total_bytes);
  CHECK(r.total_bytes == r.batch.total_bytes);
  CHECK(r.verify_hash == r.full.verify_hash);
  CHECK(r.audit_hash == r.full.audit_hash);
  CHECK(r.index_hash ==
        advance20_detail::fnv1a(r.index_json));
  CHECK(r.batch_hash == r.batch.hash);
  CHECK(r.index_json == r.batch.index_json);
  CHECK(r.index_json ==
        r.full.chain.full.chain.exported.index_json);
  CHECK(r.tamper_error == r.full.tamper_error);
  CHECK(r.hash != 0);
  // Batch entries in document order, localized at
  // their index positions.
  const char* want_ids[5] = {"drift_plus300",
                             "drift_minus200", "drift_zero",
                             "drift_plus150",
                             "drift_minus75"};
  CHECK(r.batch.entries.size() == 5);
  for (std::size_t i = 0; i < r.batch.entries.size(); ++i) {
    CHECK(r.batch.entries[i].id == want_ids[i]);
    CHECK(r.batch.entries[i].file_name ==
          std::string(want_ids[i]) + ".svg");
    CHECK(r.batch.entries[i].bytes > 0);
    CHECK(r.batch.entries[i].hash != 0);
    CHECK(fs::exists(batch_tmp.dir /
                     r.batch.entries[i].file_name));
  }
  for (std::size_t k = 0; k < 3; ++k)
    CHECK(r.batch
              .entries[static_cast<std::size_t>(
                  r.localized_index_positions[k])]
              .id == r.localized_ids[k]);
  CHECK(fs::exists(batch_tmp.dir / "index.json"));
  // Index schema + fixed key order from the bytes.
  CHECK(r.index_json.rfind(
            "{\"schema\":\"weftforge.m10_svg_batch_index."
            "v1\",",
            0) == 0);
  const char* keys[] = {"\"schema\":",
                        "\"document_count\":",
                        "\"total_bytes\":",
                        "\"documents\":",
                        "\"real_gpu\":"};
  std::size_t at = 0;
  for (const char* key : keys) {
    const std::size_t found = r.index_json.find(key, at);
    CHECK(found != std::string::npos);
    if (found == std::string::npos) break;
    at = found + std::string(key).size();
  }
  CHECK(contains(r.index_json, "\"document_count\":5,"));
  CHECK(contains(r.index_json,
                 "\"total_bytes\":" +
                     std::to_string(r.total_bytes) + ","));
  for (const AvOffsetSvgBatchEntry& e : r.batch.entries) {
    CHECK(contains(r.index_json,
                   "{\"id\":\"" + e.id + "\",\"file\":\"" +
                       e.file_name + "\",\"bytes\":" +
                       std::to_string(e.bytes) + ","));
    CHECK(contains(r.index_json,
                   "\"peak_bucket_index\":" +
                       std::to_string(e.peak_bucket_index) +
                       ",\"label\":\"" + e.label + "\"}"));
  }
  CHECK(contains(r.index_json,
                 "],\"real_gpu\":\"NOT_VERIFIED\"}\n"));
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  std::printf("%s", r.index_json.c_str());
  CHECK(any_contains(
      r.lines,
      "M10_SVG_BATCH_MULTI3_BATCH_EXPORT_INDEX "
      "documents=5"));
  CHECK(any_contains(r.lines, "stages=16"));
  CHECK(any_contains(r.lines, "batch_export,batch_index_"
                              "json,batch_index_cross_"
                              "check"));
  CHECK(any_contains(
      r.lines,
      "document_ids=drift_plus300,drift_minus200,"
      "drift_zero,drift_plus150,drift_minus75"));
  CHECK(any_contains(
      r.lines,
      "index_schema=weftforge.m10_svg_batch_index.v1"));
  CHECK(any_contains(r.lines, "index_key_order=fixed"));
  CHECK(any_contains(r.lines, "index_bytes_equal_batch=true"));
  CHECK(any_contains(r.lines, "index_bytes_equal_chain=true"));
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
      "M10_SVG_BATCH_MULTI3_BATCH_EXPORT_INDEX_STAGE "
      "stage=batch_index_cross_check ok=true"));
  // Chain directory restored; batch directory holds
  // the exported batch and verifies clean.
  const AvOffsetSvgBatchVerification chain_after =
      verify_av_offset_svg_batch(chain_tmp.dir);
  CHECK((chain_after.ok() && chain_after.hash == r.verify_hash));
  const AvOffsetSvgBatchVerification batch_after =
      verify_av_offset_svg_batch(batch_tmp.dir);
  CHECK((batch_after.ok() && batch_after.hash == r.verify_hash));
  // Cross-check overload over the same artifacts
  // agrees exactly.
  const AvOffsetSvgBatchMulti3BatchExportIndex again =
      cross_check_av_offset_svg_batch_multi3_batch_export_index(
          r.full, r.batch, r.index_json);
  CHECK((again.ok() && again.hash == r.hash &&
        again.lines == r.lines && again.stages == r.stages &&
        again.index_json == r.index_json));
}

void test_m10_multi3_batch_export_index_refusals() {
  TempDir chain_tmp("wf_adv38_multi3_batch_forge_chain");
  TempDir batch_tmp("wf_adv38_multi3_batch_forge_export");
  const AvOffsetSvgBatchMulti3BatchExportIndex good =
      run_av_offset_svg_batch_multi3_batch_export_index(
          chain_items(), chain_tmp.dir, batch_tmp.dir,
          multi3_cfg());
  CHECK(good.ok());
  if (!good.ok()) return;
  auto refused = [&good, &chain_tmp](
                     const AvOffsetSvgBatchExport& batch,
                     const std::string& index_json,
                     const char* needle) {
    const AvOffsetSvgBatchMulti3BatchExportIndex r =
        cross_check_av_offset_svg_batch_multi3_batch_export_index(
            good.full, batch, index_json);
    CHECK(!r.ok());
    CHECK(r.lines.empty());       // no half product
    CHECK(r.stages.empty());      // no half product
    CHECK(r.index_json.empty());  // no half product
    CHECK(r.hash == 0);
    CHECK(r.document_count == 0);
    CHECK(r.index_hash == 0);
    CHECK(r.batch_hash == 0);
    if (!contains(r.error, needle))
      std::printf("m10 refusal: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(contains(
        r.error, "M10_SVG_BATCH_MULTI3_BATCH_EXPORT_INDEX_"));
    const AvOffsetSvgBatchVerification after =
        verify_av_offset_svg_batch(chain_tmp.dir);
    CHECK((after.ok() && after.hash == good.verify_hash));
  };
  {
    std::string json = good.index_json;  // forged schema
    CHECK(replace_once(json, "m10_svg_batch_index.v1",
                       "m10_svg_batch_index.v2"));
    refused(good.batch, json, "INDEX_SCHEMA_MISMATCH");
  }
  {
    std::string json = good.index_json;  // swapped keys
    const std::string from =
        "\"document_count\":5,\"total_bytes\":" +
        std::to_string(good.total_bytes);
    const std::string to =
        "\"total_bytes\":" +
        std::to_string(good.total_bytes) +
        ",\"document_count\":5";
    CHECK(replace_once(json, from, to));
    refused(good.batch, json, "INDEX_KEY_ORDER_DRIFT");
  }
  {
    std::string json = good.index_json;  // forged count
    CHECK(replace_once(json, "\"document_count\":5",
                       "\"document_count\":4"));
    refused(good.batch, json, "INDEX_COUNTS_MISMATCH");
  }
  {
    std::string json = good.index_json;  // forged entry id
    CHECK(replace_once(json, "\"id\":\"drift_zero\"",
                       "\"id\":\"drift_zer0\""));
    refused(good.batch, json, "INDEX_ENTRY_MISMATCH");
  }
  {
    std::string json = good.index_json;  // forged entry hash
    const std::size_t at = json.find("\"hash\":\"");
    CHECK(at != std::string::npos);
    json[at + 8] = json[at + 8] == '0' ? '1' : '0';
    refused(good.batch, json, "INDEX_ENTRY_MISMATCH");
  }
  {
    std::string json = good.index_json;  // forged tail
    CHECK(replace_once(json, "\"real_gpu\":\"NOT_VERIFIED\"",
                       "\"real_gpu\":\"VERIFIED\""));
    refused(good.batch, json, "INDEX_TAIL_MISMATCH");
  }
  refused(good.batch, "", "INDEX_JSON_EMPTY");
  {
    // Forged batch entry struct (index untouched).
    AvOffsetSvgBatchExport batch = good.batch;
    batch.entries[2].bytes += 1;
    refused(batch, good.index_json, "BATCH_ENTRY_DISAGREE");
  }
  {
    AvOffsetSvgBatchExport batch = good.batch;
    std::swap(batch.entries[0], batch.entries[2]);
    refused(batch, good.index_json, "BATCH_ENTRY_DISAGREE");
  }
  {
    // Batch export into the chain directory refuses
    // (no clobber) with no half product.
    TempDir chain2("wf_adv38_multi3_batch_same_dir");
    const AvOffsetSvgBatchMulti3BatchExportIndex r =
        run_av_offset_svg_batch_multi3_batch_export_index(
            chain_items(), chain2.dir, chain2.dir,
            multi3_cfg());
    CHECK(!r.ok());
    CHECK(r.lines.empty());
    CHECK(r.stages.empty());
    CHECK(r.index_json.empty());
    CHECK(contains(r.error, "BATCH_EXPORT_REFUSED"));
    CHECK(contains(r.error, "TARGET_EXISTS"));
    const AvOffsetSvgBatchVerification after =
        verify_av_offset_svg_batch(chain2.dir);
    CHECK(after.ok());
  }
  {
    // Tamper config forgery through the one-call
    // chain: two ids refuse, batch dir untouched.
    TempDir chain3("wf_adv38_multi3_batch_badcfg_chain");
    TempDir batch3("wf_adv38_multi3_batch_badcfg_export");
    AvOffsetSvgBatchThreeTamperConfig cfg;
    cfg.tamper_ids = {"drift_zero", "drift_plus300"};
    const AvOffsetSvgBatchMulti3BatchExportIndex r =
        run_av_offset_svg_batch_multi3_batch_export_index(
            chain_items(), chain3.dir, batch3.dir, cfg);
    CHECK(!r.ok());
    CHECK(r.lines.empty());
    CHECK(r.stages.empty());
    CHECK(r.index_json.empty());
    CHECK(contains(r.error, "FULLCHAIN_AUDIT_JSON_REFUSED"));
    CHECK(!fs::exists(batch3.dir / "index.json"));
  }
}

// ---- AICL nav sequence x detail expansion merge ----
void test_aicl_nav_sequence_detail_merge() {
  const std::vector<AiclNavDetailMergedPruneStepInput> steps =
      prune_steps();
  CHECK(steps.size() == 15);
  const AiclNavSequenceDetailMerge r =
      build_aicl_nav_sequence_detail_merge(steps);
  CHECK(r.ok());
  if (!r.ok()) {
    std::printf("aicl detail merge error: %s\n",
                r.error.c_str());
    return;
  }
  CHECK(r.nav_sequence.ok());
  CHECK(r.detail.ok());
  CHECK(r.step_count == 15);
  CHECK(r.event_count == 6);
  CHECK(r.key_steps == 7);
  CHECK(r.refusal_steps == 5);
  CHECK(r.focus_moves == 3);
  CHECK(r.enter_toggles == 4);
  CHECK(r.detail_steps == 7);
  CHECK(r.detail_blocks == 10);
  CHECK(r.max_expanded == 2);
  CHECK(r.detail_steps == r.detail.detail_steps);
  CHECK(r.detail_blocks == r.detail.detail_blocks);
  CHECK(r.max_expanded == r.detail.max_expanded);
  CHECK(r.sequence_hash == r.nav_sequence.sequence_hash);
  CHECK(!r.ai_policy_widened);
  CHECK(!r.a3_online_authorized);
  CHECK(r.nav_line_count == r.nav_sequence.line_count);
  CHECK(r.line_count == r.nav_line_count + 15 + 2);
  const std::vector<std::string> lines = split_lines(r.text);
  CHECK(static_cast<std::int64_t>(lines.size()) ==
        r.line_count);
  for (const std::string& line : lines)
    CHECK(line.size() == 100);
  // Advance37 text verbatim, then detail lines.
  const std::vector<std::string> nav_lines =
      split_lines(r.nav_sequence.text);
  for (std::size_t i = 0; i < nav_lines.size(); ++i)
    CHECK(lines[i] == nav_lines[i]);
  CHECK(contains(lines[nav_lines.size()],
                 "detail step=initial-healthy key=initial "
                 "expanded=0 detail_ids=none blocks=0"));
  CHECK(contains(lines[nav_lines.size() + 6],
                 "detail step=enter-expand-hud key=Enter "
                 "expanded=1 detail_ids=script:hud "
                 "blocks=1"));
  CHECK(contains(lines[nav_lines.size() + 9],
                 "detail step=enter-expand-game key=Enter "
                 "expanded=2 "
                 "detail_ids=pkg:game,script:hud blocks=2"));
  CHECK(contains(lines[lines.size() - 2],
                 "detail_merge steps=15 detail_steps=7 "
                 "detail_blocks=10 max_expanded=2"));
  CHECK(contains(lines.back(),
                 "detail_blocks_expanded_nav_one_to_one"));
  CHECK(contains(lines.back(), "a3_online_authorized=false"));
  CHECK(contains(lines.back(), "gui=false"));
  CHECK(r.hash == advance20_detail::fnv1a(r.text));
  // One-to-one per step: detail ids/blocks/inputs
  // against the nav expanded set.
  for (std::size_t i = 0; i < steps.size(); ++i) {
    CHECK(r.detail.steps[i].label ==
          steps[i].merged.nav.label);
    CHECK(r.detail.steps[i].detail_ids ==
          r.nav_sequence.nav.steps[i].expanded_ids);
    CHECK(r.detail.steps[i].detail_ids ==
          steps[i].merged.expected_detail_ids);
    CHECK(r.detail.steps[i].detail_lines.size() ==
          r.detail.steps[i].detail_ids.size());
    std::vector<std::string> input_ids;
    for (const AiclPanelErrorDetailInput& d :
         steps[i].merged.detail_inputs)
      input_ids.push_back(d.row_id);
    CHECK(input_ids == r.detail.steps[i].detail_ids);
  }
  std::printf("%s", r.text.c_str());
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(r.lines,
                     "AICL_NAV_SEQUENCE_DETAIL_MERGE "
                     "steps=15 events=6"));
  CHECK(any_contains(r.lines, "key_steps=7 refusal_steps=5"));
  CHECK(any_contains(r.lines,
                     "detail_steps=7 detail_blocks=10 "
                     "max_expanded=2"));
  CHECK(any_contains(
      r.lines,
      "correspondence=detail_blocks_expanded_nav_"
      "one_to_one"));
  CHECK(any_contains(r.lines,
                     "missing_extra_duplicate_refused=true"));
  CHECK(any_contains(r.lines, "ai_policy_widened=false"));
  CHECK(any_contains(r.lines, "a3_online_authorized=false"));
  CHECK(any_contains(r.lines, "gui=false"));
  const AiclNavSequenceDetailMerge again =
      cross_check_aicl_nav_sequence_detail_merge(
          r.nav_sequence, r.detail, steps);
  CHECK((again.ok() && again.hash == r.hash &&
        again.text == r.text && again.lines == r.lines));
}

void test_aicl_nav_sequence_detail_merge_refusals() {
  const std::vector<AiclNavDetailMergedPruneStepInput> steps =
      prune_steps();
  const AiclNavSequenceDetailMerge good =
      build_aicl_nav_sequence_detail_merge(steps);
  CHECK(good.ok());
  if (!good.ok()) return;
  auto refused = [](const AiclMergedTextNavSequence& nav_seq,
                    const AiclNavDetailMergedSequence& detail,
                    const std::vector<
                        AiclNavDetailMergedPruneStepInput>&
                        inputs,
                    const AiclNavSequenceDetailMergeConfig& cfg,
                    const char* needle) {
    const AiclNavSequenceDetailMerge r =
        cross_check_aicl_nav_sequence_detail_merge(
            nav_seq, detail, inputs, cfg);
    CHECK(!r.ok());
    CHECK(r.text.empty());  // no partial result
    CHECK(r.lines.empty());
    CHECK(r.hash == 0);
    CHECK(r.step_count == 0);
    CHECK(r.detail_blocks == 0);
    CHECK(!r.a3_online_authorized);
    if (!contains(r.error, needle))
      std::printf("aicl detail refusal: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(contains(r.error,
                   "AICL_NAV_SEQUENCE_DETAIL_MERGE_"));
  };
  const AiclNavSequenceDetailMergeConfig cfg;
  {
    // Missing detail id (enter-expand-game, index 9).
    AiclNavDetailMergedSequence detail = good.detail;
    detail.steps[9].detail_ids.pop_back();
    refused(good.nav_sequence, detail, steps, cfg,
            "DETAIL_ID_MISSING");
  }
  {
    // Extra detail id on a collapsed step.
    AiclNavDetailMergedSequence detail = good.detail;
    detail.steps[0].detail_ids.push_back("script:menu");
    refused(good.nav_sequence, detail, steps, cfg,
            "DETAIL_ID_EXTRA");
  }
  {
    // Duplicate detail id.
    AiclNavDetailMergedSequence detail = good.detail;
    detail.steps[6].detail_ids.push_back("script:hud");
    refused(good.nav_sequence, detail, steps, cfg,
            "DETAIL_ID_DUPLICATE");
  }
  {
    // Detail ids out of panel order.
    AiclNavDetailMergedSequence detail = good.detail;
    std::swap(detail.steps[9].detail_ids[0],
              detail.steps[9].detail_ids[1]);
    refused(good.nav_sequence, detail, steps, cfg,
            "DETAIL_ID_ORDER_DISAGREE");
  }
  {
    // Forged ERROR DETAIL block id in merged text.
    AiclNavDetailMergedSequence detail = good.detail;
    CHECK(replace_once(detail.steps[6].merged_text,
                       "ERROR DETAIL id=script:hud",
                       "ERROR DETAIL id=script:men"));
    refused(good.nav_sequence, detail, steps, cfg,
            "DETAIL_BLOCK_MISSING");
  }
  {
    // Missing detail input (caller side).
    auto inputs = steps;
    inputs[9].merged.detail_inputs.pop_back();
    refused(good.nav_sequence, good.detail, inputs, cfg,
            "DETAIL_INPUT_MISSING");
  }
  {
    // Extra detail input (caller side).
    auto inputs = steps;
    AiclPanelErrorDetailInput extra;
    extra.row_id = "script:menu";
    extra.rollback_state = "NOT_APPLICABLE";
    extra.active_version = -1;
    inputs[6].merged.detail_inputs.push_back(extra);
    refused(good.nav_sequence, good.detail, inputs, cfg,
            "DETAIL_INPUT_EXTRA");
  }
  {
    // Duplicate detail input (caller side).
    auto inputs = steps;
    inputs[6].merged.detail_inputs.push_back(
        inputs[6].merged.detail_inputs[0]);
    refused(good.nav_sequence, good.detail, inputs, cfg,
            "DETAIL_INPUT_DUPLICATE");
  }
  {
    // Forged detail counts.
    AiclNavDetailMergedSequence detail = good.detail;
    detail.detail_blocks += 1;
    refused(good.nav_sequence, detail, steps, cfg,
            "DETAIL_COUNT_DISAGREE");
  }
  {
    AiclNavSequenceDetailMergeConfig widened;
    widened.ai_policy_widened = true;
    refused(good.nav_sequence, good.detail, steps, widened,
            "AI_POLICY_WIDENED");
    const AiclNavSequenceDetailMerge r =
        build_aicl_nav_sequence_detail_merge(steps, widened);
    CHECK((!r.ok() && r.text.empty()));
    CHECK(contains(r.error, "AI_POLICY_WIDENED"));
    CHECK(!r.a3_online_authorized);
  }
  {
    AiclNavDetailMergedSequence claimed = good.detail;
    claimed.a3_online_authorized = true;
    refused(good.nav_sequence, claimed, steps, cfg,
            "POLICY_WIDENED");
  }
}

// ---- M11 chain-tail x console verify merge ----
void test_m11_chain_tail_console_merge() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  const ImportBatchProgressReport reversed =
      make_stream_report(true);
  const ImportBatchChainTailConsoleMerge r =
      render_import_batch_chain_tail_console_merge(
          {serial, reversed}, {1, 4});
  CHECK(r.ok());
  if (!r.ok()) {
    std::printf("m11 console merge error: %s\n",
                r.error.c_str());
    return;
  }
  CHECK(r.tailed.ok());
  CHECK(r.console.ok());
  CHECK(r.segment_count == 5);
  CHECK(r.chain_hash != 0);
  CHECK(r.chain_hash == r.tailed.chain_hash);
  CHECK(r.chain_hash == r.console.chain_hash);
  CHECK(r.deterministic_hash == r.tailed.deterministic_hash);
  CHECK(r.report_hash == r.tailed.report_hash);
  CHECK(r.merged_hash == r.tailed.merged_hash);
  CHECK(r.console_hash == r.console.hash);
  CHECK(r.console_hash ==
        advance20_detail::fnv1a(r.console.text));
  CHECK(r.deterministic_verdict);
  CHECK(r.per_run_hashes_equal);
  CHECK(r.toy_fixture_not_formal);
  CHECK(r.formal_assets_present == 0);
  CHECK(r.tailed_line_count == r.tailed.line_count);
  CHECK(r.console_line_count == 8);
  CHECK(r.line_count == r.tailed_line_count + 8 + 1);
  const std::vector<std::string> lines = split_lines(r.text);
  CHECK(static_cast<std::int64_t>(lines.size()) ==
        r.line_count);
  for (const std::string& line : lines)
    CHECK(line.size() == 100);
  // Tailed text verbatim, console verbatim, footer
  // formal_assets_present=0 last.
  const std::vector<std::string> tailed_lines =
      split_lines(r.tailed.text);
  for (std::size_t i = 0; i < tailed_lines.size(); ++i)
    CHECK(lines[i] == tailed_lines[i]);
  CHECK(contains(tailed_lines.back(), "chain_tail segments=5"));
  const std::vector<std::string> console_lines =
      split_lines(r.console.text);
  CHECK(console_lines.size() == 8);
  for (std::size_t i = 0; i < console_lines.size(); ++i)
    CHECK(lines[tailed_lines.size() + i] == console_lines[i]);
  CHECK(contains(console_lines[0],
                 "[HASH CHAIN CONSOLE VERIFY] segments=5"));
  CHECK(contains(console_lines.back(),
                 "chain_verified=true segments=5"));
  CHECK(contains(lines.back(), "console_merge rows=5"));
  CHECK(contains(lines.back(),
                 "toy_fixture_not_formal=true"));
  CHECK(contains(lines.back(), "formal_assets_present=0"));
  CHECK(r.footer_line ==
        "console_merge rows=5 toy_fixture_not_formal=true "
        "formal_assets_present=0");
  CHECK(r.hash == advance20_detail::fnv1a(r.text));
  // Row-for-row alignment against segments.
  const char* want_names[5] = {"genesis_canonical",
                               "deterministic_report",
                               "stream_counts",
                               "terminal_table",
                               "verdict_footer"};
  CHECK(r.console.rows.size() == 5);
  for (std::size_t i = 0; i < 5; ++i) {
    CHECK(r.tailed.segments[i].name == want_names[i]);
    CHECK(contains(r.console.rows[i], want_names[i]));
    CHECK(contains(r.console.rows[i], " OK "));
    CHECK(console_lines[2 + i] == r.console.rows[i]);
    CHECK(r.tailed.merged.verify.segments[i].name ==
          want_names[i]);
    CHECK(r.tailed.merged.verify.segments[i].link_ok);
    CHECK(r.tailed.merged.verify.segments[i].console_row_ok);
  }
  std::printf("%s", r.text.c_str());
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(
      r.lines,
      "IMPORT_BATCH_CHAIN_TAIL_CONSOLE_MERGE segments=5"));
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
  // Explicit tailed + console agree with the reports
  // overload; handed text verifies; swapped report
  // order merges identically.
  const ImportBatchChainTailConsoleMerge explicit_r =
      render_import_batch_chain_tail_console_merge(
          r.tailed, r.console);
  CHECK((explicit_r.ok() && explicit_r.hash == r.hash &&
        explicit_r.text == r.text &&
        explicit_r.footer_line == r.footer_line));
  const ImportBatchChainTailConsoleMerge verified =
      verify_import_batch_chain_tail_console_merge_text(
          r.tailed, r.console, r.text);
  CHECK((verified.ok() && verified.hash == r.hash &&
        verified.text == r.text));
  const ImportBatchChainTailConsoleMerge swapped =
      render_import_batch_chain_tail_console_merge(
          {reversed, serial}, {1, 4});
  CHECK((swapped.ok() && swapped.hash == r.hash &&
        swapped.text == r.text &&
        swapped.chain_hash == r.chain_hash));
}

void test_m11_chain_tail_console_merge_refusals() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  const ImportBatchProgressReport reversed =
      make_stream_report(true);
  const ImportBatchChainTailConsoleMerge good =
      render_import_batch_chain_tail_console_merge(
          {serial, reversed}, {1, 4});
  CHECK(good.ok());
  if (!good.ok()) return;
  const ImportBatchChainTailConsoleMergeConfig cfg;
  auto refused = [&good](
                     const ImportBatchMergedReportHashChainTail&
                         tailed,
                     const ImportBatchHashChainConsole& console,
                     const ImportBatchChainTailConsoleMergeConfig&
                         c,
                     const char* needle) {
    const ImportBatchChainTailConsoleMerge r =
        render_import_batch_chain_tail_console_merge(
            tailed, console, c);
    CHECK(!r.ok());
    CHECK(r.text.empty());  // tamper: no text
    CHECK(r.footer_line.empty());
    CHECK(r.lines.empty());
    CHECK(r.hash == 0);
    CHECK(r.segment_count == 0);
    CHECK(r.chain_hash == 0);
    CHECK(r.formal_assets_present == 0);
    if (!contains(r.error, needle))
      std::printf("m11 merge refusal: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(contains(
        r.error, "IMPORT_BATCH_CHAIN_TAIL_CONSOLE_MERGE_"));
    (void)good;
  };
  // Tampering any console row refuses by name.
  for (std::size_t i = 0; i < good.console.rows.size(); ++i) {
    ImportBatchHashChainConsole console = good.console;
    console.rows[i][10] =
        console.rows[i][10] == 'x' ? 'y' : 'x';
    refused(good.tailed, console, cfg,
            "CONSOLE_ROW_TEXT_DISAGREE");
  }
  {
    // Forged console text byte (row area).
    ImportBatchHashChainConsole console = good.console;
    const std::size_t at = console.text.find("genesis_");
    CHECK(at != std::string::npos);
    console.text[at] = 'x';
    refused(good.tailed, console, cfg, "CONSOLE_HASH_DISAGREE");
  }
  {
    // Tampered segment payload behind the tail.
    ImportBatchMergedReportHashChainTail tailed = good.tailed;
    tailed.segments[2].payload += "x";
    refused(tailed, good.console, cfg, "SEGMENT_HASH_MISMATCH");
  }
  {
    // Forged chain_tail line in the tailed text.
    ImportBatchMergedReportHashChainTail tailed = good.tailed;
    const std::size_t at = tailed.text.rfind("chain_hash=");
    CHECK(at != std::string::npos);
    tailed.text[at + 11] =
        tailed.text[at + 11] == '0' ? '1' : '0';
    refused(tailed, good.console, cfg,
            "CHAIN_TAIL_LINE_MISMATCH");
  }
  {
    // Forged footer / console row in handed text.
    std::string forged_footer = good.text;
    const std::size_t at =
        forged_footer.rfind("formal_assets_present=0");
    CHECK(at != std::string::npos);
    forged_footer[at + 22] = '1';
    const ImportBatchChainTailConsoleMerge bad =
        verify_import_batch_chain_tail_console_merge_text(
            good.tailed, good.console, forged_footer, cfg);
    CHECK((!bad.ok() && bad.text.empty() && bad.hash == 0));
    CHECK(contains(bad.error, "FOOTER_LINE_MISMATCH"));
    std::string forged_row = good.text;
    const std::size_t row_at = forged_row.find("stream_counts");
    CHECK(row_at != std::string::npos);
    forged_row[row_at] = 'x';
    const ImportBatchChainTailConsoleMerge bad2 =
        verify_import_batch_chain_tail_console_merge_text(
            good.tailed, good.console, forged_row, cfg);
    CHECK((!bad2.ok() && bad2.text.empty()));
    CHECK(contains(bad2.error, "TEXT_BYTES_DISAGREE"));
    const ImportBatchChainTailConsoleMerge bad3 =
        verify_import_batch_chain_tail_console_merge_text(
            good.tailed, good.console, "", cfg);
    CHECK((!bad3.ok() && contains(bad3.error, "TEXT_EMPTY")));
  }
  {
    ImportBatchChainTailConsoleMergeConfig formal;
    formal.formal_assets_present = 2;
    refused(good.tailed, good.console, formal,
            "FORMAL_ASSETS_PRESENT");
    ImportBatchChainTailConsoleMergeConfig unasserted;
    unasserted.toy_fixture_not_formal = false;
    refused(good.tailed, good.console, unasserted,
            "TOY_FIXTURE_NOT_ASSERTED");
    ImportBatchChainTailConsoleMergeConfig narrow;
    narrow.width = 80;
    refused(good.tailed, good.console, narrow, "WIDTH_INVALID");
  }
  {
    const ImportBatchChainTailConsoleMerge r =
        render_import_batch_chain_tail_console_merge(
            {serial, reversed}, {2, 4});
    CHECK((!r.ok() && r.text.empty()));
    CHECK(contains(r.error, "WORKERS_1_4_REQUIRED"));
    ImportBatchHashChainConsole console = good.console;
    console.formal_assets_present = 1;
    refused(good.tailed, console, cfg, "CONSOLE_SHAPE");
  }
}

}  // namespace

int main() {
  test_m9_rotate3_camera();
  test_m9_rotate3_camera_refusals();
  test_m10_multi3_batch_export_index();
  test_m10_multi3_batch_export_index_refusals();
  test_aicl_nav_sequence_detail_merge();
  test_aicl_nav_sequence_detail_merge_refusals();
  test_m11_chain_tail_console_merge();
  test_m11_chain_tail_console_merge_refusals();
  std::printf(
      "advance38 checks=%d failures=%d "
      "formal_assets_present=0 a3_online_authorized=false "
      "real_gpu=NOT_VERIFIED\n",
      g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
