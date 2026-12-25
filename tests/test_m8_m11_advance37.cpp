// M8-M11 advance thirty-seventh-cut tests
// (2026-12-26): M9 rotating spot-check third round
// synthetic_static class at rotation_index=8
// (default_2m pinned, VBV bound 3000000 == cap
// 3000000, guarantees_window_cap=true dual-checked
// against bound + dry summary, guarantees downgrade
// / tight_2p5m refuse by name and are never
// downgraded; observation replayed explicitly
// real_encode=false -- the real ffmpeg encode over
// synthetic derived frames runs in the demo;
// synthetic+derived disclosure required, capture /
// fresh claims and replay impersonation refuse by
// name, legacy red 3031632 retained held=false,
// measured misses are held=false verdicts), M10
// multi3 cross full-chain (advance36, eleven
// stages) joined to the multi3 audit JSON export
// (schema wf.m10.svg_batch_tamper_audit_multi3.v1,
// fixed key order, three localized id/position/
// offset entries, counts and tamper_error crossed
// against the full-chain result, thirteen stages;
// forged JSON refuses by name with no lines/stages/
// JSON, directory restored), AICL advance36 cross x
// event merged text joined to the keyboard
// navigation sequence (ArrowUp/ArrowDown/NextError/
// Enter focus movement re-derived per step, named
// AT_END/AT_START/NO_NEXT_ERROR/healthy-Enter
// refusals truthful and snapshot-keeping, event <->
// text line <-> nav step one-to-one; tampered text
// / forged nav / widened policy refuse with no
// text, a3_online_authorized=false), M11 advance36
// merged report text joined to the deterministic
// five-segment hash-chain tail line (name/order/
// prev/payload/recomputed hash/final chain_hash
// re-verified, verify rows crossed, tail line last
// with formal_assets_present=0, toy fixture not
// formal, workers=1/4; tampered segment/tail or
// formal claim refuses with no text).
// Self-contained main (single TU, no Catch). CPU
// software layer only; real GPU / vsync / audio /
// hardware encode NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance37.cpp -pthread -o /tmp/t37
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance37.h"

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

// ---- M9 rotating third-round synthetic encode ----
// Observation replay (real_encode=false) in the
// shape of the demo's real derived-synthetic
// encode; never claimed as one here. The real
// ffmpeg encode runs in the demo.
VbvRotateEncodeObservation synthetic_replay_obs() {
  VbvRotateEncodeObservation obs;
  obs.category = "synthetic_static";
  obs.frame_source =
      "synthetic_static_synthetic_derived_from_single_"
      "still_cpu_dither_ppm_640x360_not_original_capture_"
      "not_fresh_per_frame_rerender";
  obs.real_encode = false;
  obs.encoder = "observation_replay";
  obs.bitrate_bps = 2'000'000;  // default_2m
  obs.maxrate_bps = 2'400'000;
  obs.bufsize_bits = 600'000;  // bound 3000000 == cap
  obs.window_cap_bps = 3'000'000;
  obs.measured_window_bps = 2'669'072;
  obs.measured_avg_bps = 1'956'312;
  obs.measured_psnr_db = 43.41;
  obs.psnr_floor_db = 30.0;
  obs.frames = 96;
  obs.width = 640;
  obs.height = 360;
  obs.fps = 24;
  obs.guarantees_window_cap = true;  // bound == cap
  return obs;
}

void test_m9_rotate3_synthetic() {
  const char* want_rotation[9] = {
      "synthetic_static", "camera_motion", "beach_v17",
      "camera_fresh_rerender", "synthetic_static",
      "camera_motion", "beach_v17",
      "camera_fresh_rerender", "synthetic_static"};
  for (int i = 0; i < 9; ++i)
    CHECK(vbv_rotate_category(i) == want_rotation[i]);
  CHECK(kVbvRotate3SyntheticBoundBps == 3'000'000);
  CHECK(kVbvRotate3SyntheticBoundBps ==
        kVbvRotateWindowCapBps);
  CHECK(std::string(kVbvRotate3SyntheticProfile) ==
        "default_2m");
  const VbvRotateEncodeObservation obs =
      synthetic_replay_obs();
  const VbvRotate3SyntheticEncode r =
      run_vbv_rotate3_synthetic_encode(dry_inputs(), obs);
  CHECK(r.ok());
  if (!r.ok())
    std::printf("m9 rotate3 error: %s\n", r.error.c_str());
  CHECK(r.rotate.ok());
  CHECK(r.rotate.rotation_index == 8);
  CHECK(r.rotate.selected_category == "synthetic_static");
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
  CHECK(any_contains(r.lines, "M9_ROTATE3_SYNTHETIC_ENCODE "));
  CHECK(any_contains(r.lines, "rotation_index=8"));
  CHECK(any_contains(r.lines, "rotation_round=3"));
  CHECK(any_contains(r.lines,
                     "selected_category=synthetic_static"));
  CHECK(any_contains(r.lines, "profile=default_2m"));
  CHECK(any_contains(r.lines, "synthetic=true derived=true"));
  CHECK(any_contains(r.lines, "original_capture=false"));
  CHECK(any_contains(r.lines, "camera_capture=false"));
  CHECK(any_contains(r.lines,
                     "fresh_per_frame_rerender=false"));
  CHECK(any_contains(r.lines, "vbv_bound_bps=3000000"));
  CHECK(any_contains(r.lines, "bound_equals_cap=true"));
  CHECK(any_contains(r.lines, "guarantees_window_cap=true"));
  CHECK(any_contains(r.lines,
                     "guarantees_dual_checked="
                     "bound+dry_summary"));
  CHECK(any_contains(r.lines, "never_downgraded=true"));
  CHECK(any_contains(r.lines,
                     "measured_window_bps=2669072"));
  CHECK(any_contains(r.lines, "measured_psnr_db=43.41"));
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
  const VbvRotate3SyntheticEncode again =
      run_vbv_rotate3_synthetic_encode(dry_inputs(), obs);
  CHECK((again.ok() && again.hash == r.hash &&
        again.lines == r.lines));
  {
    // Measured window over cap: held=false verdict,
    // not a refusal; legacy red still retained.
    auto over = obs;
    over.measured_window_bps = 3'031'632;
    const VbvRotate3SyntheticEncode v =
        run_vbv_rotate3_synthetic_encode(dry_inputs(), over);
    CHECK((v.ok() && !v.window_within_cap && !v.held));
    CHECK(v.guarantees_window_cap);
    CHECK(v.legacy_failure_window_bps == 3'031'632);
    CHECK((v.legacy_retained && !v.legacy_held));
  }
  {
    auto at_cap = obs;
    at_cap.measured_window_bps = 3'000'000;
    const VbvRotate3SyntheticEncode v =
        run_vbv_rotate3_synthetic_encode(dry_inputs(),
                                         at_cap);
    CHECK((v.ok() && v.held && v.window_within_cap));
  }
  {
    auto blurry = obs;
    blurry.measured_psnr_db = 29.99;
    const VbvRotate3SyntheticEncode v =
        run_vbv_rotate3_synthetic_encode(dry_inputs(),
                                         blurry);
    CHECK((v.ok() && !v.psnr_above_floor && !v.held));
    CHECK(v.window_within_cap);
  }
}

void test_m9_rotate3_synthetic_refusals() {
  const VbvRotateEncodeObservation obs =
      synthetic_replay_obs();
  auto refused = [](const VbvRotateEncodeObservation& o,
                    const char* needle) {
    const VbvRotate3SyntheticEncode r =
        run_vbv_rotate3_synthetic_encode(dry_inputs(), o);
    CHECK(!r.ok());
    CHECK(r.lines.empty());  // no half verdict
    CHECK(r.hash == 0);
    CHECK(!r.held);
    CHECK(!r.guarantees_window_cap);
    if (!contains(r.error, needle))
      std::printf("m9 refusal: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(contains(r.error, "M9_ROTATE3_SYNTHETIC_ENCODE_"));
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
    const VbvRotate3SyntheticEncode r =
        run_vbv_rotate3_synthetic_encode(dry_inputs(), o);
    CHECK(contains(r.error, "vbv_bound_bps=3000000"));
    CHECK(contains(r.error, "window_cap_bps=3000000"));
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
    auto o = obs;  // posing as an original capture
    o.frame_source =
        "synthetic_static_synthetic_derived_ppm_640x360_"
        "original_capture";
    refused(o, "FRAME_SOURCE_CAPTURE_CLAIM");
  }
  {
    auto o = obs;  // posing as a camera capture
    o.frame_source =
        "synthetic_static_synthetic_derived_camera_"
        "capture_ppm_not_original_capture";
    refused(o, "FRAME_SOURCE_CAPTURE_CLAIM");
  }
  {
    auto o = obs;  // posing as a fresh re-render
    o.frame_source =
        "synthetic_static_synthetic_derived_fresh_per_"
        "frame_rerender_ppm_not_original_capture";
    refused(o, "FRAME_SOURCE_FRESH_CLAIM");
  }
  {
    auto o = obs;  // undisclosed source
    o.frame_source = "synthetic_static_ppm_640x360";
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

// ---- M10 multi3 full-chain audit JSON ----
void test_m10_multi3_fullchain_audit_json() {
  TempDir tmp("wf_adv37_multi3_audit_json");
  const AvOffsetSvgBatchMulti3FullChainAuditJson r =
      run_av_offset_svg_batch_multi3_fullchain_audit_json(
          chain_items(), tmp.dir, multi3_cfg());
  CHECK(r.ok());
  if (!r.ok()) {
    std::printf("m10 audit json error: %s\n",
                r.error.c_str());
    return;
  }
  CHECK(r.chain.ok());
  CHECK(r.chain.stages.size() == 11);
  CHECK(r.audit.ok());
  CHECK(r.stages ==
        av_offset_svg_batch_multi3_fullchain_audit_json_stages());
  CHECK(r.stages.size() == 13);
  CHECK(r.stages[10] == "reverify");
  CHECK(r.stages[11] == "audit_json_export");
  CHECK(r.stages.back() == "audit_json_cross_check");
  CHECK(r.document_count == 5);
  CHECK(r.mismatched == 3);
  CHECK(r.unaffected == 2);
  CHECK(r.localized_ids ==
        (std::vector<std::string>{"drift_plus300",
                                  "drift_zero",
                                  "drift_minus75"}));
  CHECK(r.localized_index_positions ==
        (std::vector<std::int64_t>{0, 2, 4}));
  CHECK(r.tamper_offsets == r.chain.tamper_offsets);
  CHECK(r.total_bytes == r.chain.total_bytes);
  CHECK(r.verify_hash == r.chain.verify_hash);
  CHECK(r.audit_hash == r.chain.cross.audit_hash);
  CHECK(r.audit_hash == advance20_detail::fnv1a(r.json));
  CHECK(r.json == r.chain.full.audit.json);
  CHECK(r.json == r.audit.json);
  CHECK(r.tamper_error == r.chain.full.chain.tamper_error);
  CHECK(contains(r.tamper_error,
                 "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:"
                 "drift_plus300"));
  CHECK(r.hash != 0);
  // Schema + fixed key order read from the bytes.
  CHECK(r.json.rfind("{\"schema\":\"wf.m10.svg_batch_"
                     "tamper_audit_multi3.v1\",",
                     0) == 0);
  const char* keys[] = {"\"schema\":",
                        "\"document_count\":",
                        "\"localized_count\":",
                        "\"localized\":",
                        "\"mismatched\":",
                        "\"unaffected\":",
                        "\"tamper_error\":",
                        "\"stages\":",
                        "\"audit\":",
                        "\"verify_hash\":",
                        "\"peak_bucket_index_rederived\":",
                        "\"real_gpu\":"};
  std::size_t at = 0;
  for (const char* key : keys) {
    const std::size_t found = r.json.find(key, at);
    CHECK(found != std::string::npos);
    if (found == std::string::npos) break;
    at = found + std::string(key).size();
  }
  CHECK(contains(r.json, "\"document_count\":5,"));
  CHECK(contains(r.json, "\"localized_count\":3,"));
  CHECK(contains(r.json, "\"mismatched\":3,"));
  CHECK(contains(r.json, "\"unaffected\":2,"));
  for (std::size_t k = 0; k < 3; ++k) {
    const std::string entry =
        "{\"id\":\"" + r.localized_ids[k] +
        "\",\"file\":\"" + r.localized_ids[k] +
        ".svg\",\"path\":\"";
    CHECK(contains(r.json, entry));
    CHECK(contains(r.json,
                   "\"index_position\":" +
                       std::to_string(
                           r.localized_index_positions[k]) +
                       ",\"tamper_offset\":" +
                       std::to_string(r.tamper_offsets[k]) +
                       "}"));
  }
  CHECK(contains(r.json, "\"tamper_error\":\"" +
                             r.tamper_error + "\""));
  CHECK(contains(r.json,
                 "\"peak_bucket_index_rederived\":false,"
                 "\"real_gpu\":\"NOT_VERIFIED\"}\n"));
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  std::printf("%s", r.json.c_str());
  CHECK(any_contains(
      r.lines,
      "M10_SVG_BATCH_MULTI3_FULLCHAIN_AUDIT_JSON "
      "documents=5"));
  CHECK(any_contains(r.lines, "stages=13"));
  CHECK(any_contains(
      r.lines,
      "stage_list=export,index,verify_clean,tamper_x3,"
      "verify_refused,localized_x3,restore_x3,"
      "verify_restored,audit_multi,"
      "cross_check_artifacts,reverify,audit_json_export,"
      "audit_json_cross_check"));
  CHECK(any_contains(
      r.lines,
      "schema=wf.m10.svg_batch_tamper_audit_multi3.v1"));
  CHECK(any_contains(r.lines, "key_order=fixed"));
  CHECK(any_contains(r.lines,
                     "localized_ids=drift_plus300,"
                     "drift_zero,drift_minus75"));
  CHECK(any_contains(r.lines,
                     "localized_index_positions=0,2,4"));
  CHECK(any_contains(r.lines, "mismatched=3 unaffected=2"));
  CHECK(any_contains(r.lines, "counts_match=true"));
  CHECK(any_contains(r.lines, "tamper_error_match=true"));
  CHECK(any_contains(r.lines, "json_bytes_equal_export=true"));
  CHECK(any_contains(r.lines,
                     "artifacts_trusted_structs=false"));
  CHECK(any_contains(r.lines, "real_vsync=NOT_VERIFIED"));
  CHECK(any_contains(r.lines, "real_audio=NOT_VERIFIED"));
  CHECK(any_contains(r.lines, "real_gpu=NOT_VERIFIED"));
  CHECK(any_contains(
      r.lines,
      "M10_SVG_BATCH_MULTI3_FULLCHAIN_AUDIT_JSON_STAGE "
      "stage=audit_json_cross_check ok=true"));
  // Directory left restored/clean after the chain.
  const AvOffsetSvgBatchVerification after =
      verify_av_offset_svg_batch(tmp.dir);
  CHECK((after.ok() && after.hash == r.verify_hash));
  // Cross-check overload over the same handed JSON
  // agrees exactly (hash + lines + stages + json).
  const AvOffsetSvgBatchMulti3FullChainAuditJson again =
      cross_check_av_offset_svg_batch_multi3_fullchain_audit_json(
          r.chain, r.json);
  CHECK((again.ok() && again.hash == r.hash &&
        again.lines == r.lines && again.stages == r.stages &&
        again.json == r.json));
}

void test_m10_multi3_fullchain_audit_json_refusals() {
  TempDir tmp("wf_adv37_multi3_audit_forge");
  const AvOffsetSvgBatchMulti3CrossFullChain chain =
      run_av_offset_svg_batch_multi3_cross_fullchain(
          chain_items(), tmp.dir, multi3_cfg());
  CHECK(chain.ok());
  if (!chain.ok()) return;
  const std::string good_json = chain.full.audit.json;
  auto refused = [&chain, &tmp](const std::string& json,
                                const char* needle) {
    const AvOffsetSvgBatchMulti3FullChainAuditJson r =
        cross_check_av_offset_svg_batch_multi3_fullchain_audit_json(
            chain, json);
    CHECK(!r.ok());
    CHECK(r.lines.empty());   // no half chain
    CHECK(r.stages.empty());  // no half chain
    CHECK(r.json.empty());    // no half export
    CHECK(r.hash == 0);
    CHECK(r.document_count == 0);
    CHECK(r.mismatched == 0);
    CHECK(r.verify_hash == 0);
    CHECK(r.audit_hash == 0);
    if (!contains(r.error, needle))
      std::printf("m10 refusal: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(contains(
        r.error, "M10_SVG_BATCH_MULTI3_FULLCHAIN_AUDIT_JSON_"));
    const AvOffsetSvgBatchVerification after =
        verify_av_offset_svg_batch(tmp.dir);
    CHECK((after.ok() && after.hash == chain.verify_hash));
  };
  {
    std::string json = good_json;  // forged schema
    CHECK(replace_once(json, "tamper_audit_multi3.v1",
                       "tamper_audit_multi3.v2"));
    refused(json, "SCHEMA_MISMATCH");
  }
  {
    std::string json = good_json;  // swapped key order
    CHECK(replace_once(json,
                       "\"mismatched\":3,\"unaffected\":2",
                       "\"unaffected\":2,\"mismatched\":3"));
    refused(json, "KEY_ORDER_DRIFT");
  }
  {
    std::string json = good_json;  // forged localized offset
    const std::string from = "\"tamper_offset\":" +
        std::to_string(chain.tamper_offsets[0]) + "}";
    const std::string to = "\"tamper_offset\":" +
        std::to_string(chain.tamper_offsets[0] + 1) + "}";
    CHECK(replace_once(json, from, to));
    refused(json, "LOCALIZED_ENTRY_MISMATCH");
  }
  {
    std::string json = good_json;  // forged localized id
    CHECK(replace_once(json, "\"id\":\"drift_zero\"",
                       "\"id\":\"drift_zer0\""));
    refused(json, "LOCALIZED_ENTRY_MISMATCH");
  }
  {
    std::string json = good_json;  // forged counts
    CHECK(replace_once(json, "\"mismatched\":3",
                       "\"mismatched\":2"));
    refused(json, "COUNTS_MISMATCH");
  }
  {
    std::string json = good_json;  // forged tamper_error
    CHECK(replace_once(
        json,
        "\"tamper_error\":\"M10_SVG_BATCH_VERIFY_HASH_"
        "MISMATCH:drift_plus300",
        "\"tamper_error\":\"M10_SVG_BATCH_VERIFY_HASH_"
        "MISMATCH:drift_zero"));
    refused(json, "TAMPER_ERROR_MISMATCH");
  }
  {
    std::string json = good_json;  // forged verify_hash
    const std::size_t at = json.find("\"verify_hash\":\"");
    CHECK(at != std::string::npos);
    json[at + 15] = json[at + 15] == '0' ? '1' : '0';
    refused(json, "VERIFY_HASH_MISMATCH");
  }
  {
    std::string json = good_json;  // forged tail
    CHECK(replace_once(json, "\"real_gpu\":\"NOT_VERIFIED\"",
                       "\"real_gpu\":\"VERIFIED\""));
    refused(json, "TAIL_MISMATCH");
  }
  refused("", "AUDIT_JSON_EMPTY");
  {
    // Tamper config forgery through the one-call
    // chain: two ids refuse, no lines/stages/json.
    TempDir tmp2("wf_adv37_multi3_badcfg");
    AvOffsetSvgBatchThreeTamperConfig cfg;
    cfg.tamper_ids = {"drift_zero", "drift_plus300"};
    const AvOffsetSvgBatchMulti3FullChainAuditJson r =
        run_av_offset_svg_batch_multi3_fullchain_audit_json(
            chain_items(), tmp2.dir, cfg);
    CHECK(!r.ok());
    CHECK(r.lines.empty());
    CHECK(r.stages.empty());
    CHECK(r.json.empty());
    CHECK(r.hash == 0);
    CHECK(contains(r.error, "FULLCHAIN_REFUSED"));
    CHECK(contains(r.error, "TAMPER_COUNT_INVALID"));
  }
}

// ---- AICL merged text x keyboard nav sequence ----
void test_aicl_merged_text_nav_sequence() {
  const std::vector<AiclNavDetailMergedPruneStepInput>
      steps = prune_steps();
  CHECK(steps.size() == 15);
  const AiclMergedTextNavSequence r =
      build_aicl_merged_text_nav_sequence(steps);
  CHECK(r.ok());
  if (!r.ok()) {
    std::printf("aicl nav sequence error: %s\n",
                r.error.c_str());
    return;
  }
  CHECK(r.merged.ok());
  CHECK(r.nav.ok());
  CHECK(r.step_count == 15);
  CHECK(r.event_count == 6);
  CHECK(r.key_steps == 7);
  CHECK(r.refusal_steps == 5);
  CHECK(r.focus_moves == 3);
  CHECK(r.enter_toggles == 4);
  CHECK(r.at_end_refusals == 1);
  CHECK(r.at_start_refusals == 1);
  CHECK(r.no_next_error_refusals == 2);
  CHECK(r.enter_refusals == 1);
  CHECK(r.sequence_hash == r.merged.sequence_hash);
  CHECK(!r.ai_policy_widened);
  CHECK(!r.a3_online_authorized);
  CHECK(r.merged_line_count == r.merged.line_count);
  CHECK(r.line_count == r.merged_line_count + 3);
  const std::vector<std::string> lines = split_lines(r.text);
  CHECK(static_cast<std::int64_t>(lines.size()) ==
        r.line_count);
  for (const std::string& line : lines)
    CHECK(line.size() == 100);
  // Merged text verbatim, then nav tail + a3 footer.
  for (std::size_t i = 0;
       i < static_cast<std::size_t>(r.merged_line_count); ++i)
    CHECK(lines[i] ==
          split_lines(r.merged.text)[i]);
  CHECK(contains(lines[lines.size() - 3],
                 "nav steps=15 keys=7 refusals=5 "
                 "focus_moves=3 enter_toggles=4"));
  CHECK(contains(lines[lines.size() - 2],
                 "nav_refusals at_end=1 at_start=1 "
                 "no_next_error=2 enter=1"));
  CHECK(contains(lines.back(),
                 "event_text_nav_one_to_one"));
  CHECK(contains(lines.back(), "a3_online_authorized=false"));
  CHECK(contains(lines.back(), "gui=false"));
  CHECK(r.hash == advance20_detail::fnv1a(r.text));
  // Per-step identity across input/cross/nav.
  for (std::size_t i = 0; i < steps.size(); ++i) {
    CHECK(r.nav.steps[i].label == steps[i].merged.nav.label);
    CHECK(r.nav.steps[i].key == steps[i].merged.nav.key);
    CHECK(r.merged.cross.steps[i].label ==
          steps[i].merged.nav.label);
    CHECK(r.nav.steps[i].focused_after ==
          steps[i].merged.nav.focused_after);
    CHECK(r.nav.steps[i].refused ==
          !steps[i].merged.nav.refusal_error.empty());
  }
  CHECK(contains(r.text, "[STEP 6/15] label=enter-expand-hud "
                         "key=Enter events=1"));
  CHECK(contains(r.text, "    event=ENTER_EXPAND:script:hud:"
                         "expanded=1"));
  CHECK(contains(r.text, "s=13 poll-healed-pruned ev=2"));
  std::printf("%s", r.text.c_str());
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(r.lines,
                     "AICL_MERGED_TEXT_NAV_SEQUENCE steps=15 "
                     "events=6"));
  CHECK(any_contains(r.lines, "key_steps=7 refusal_steps=5"));
  CHECK(any_contains(r.lines,
                     "focus_moves=3 enter_toggles=4"));
  CHECK(any_contains(r.lines, "at_end_refusals=1"));
  CHECK(any_contains(r.lines, "at_start_refusals=1"));
  CHECK(any_contains(r.lines, "no_next_error_refusals=2"));
  CHECK(any_contains(r.lines,
                     "keys=ArrowUp,ArrowDown,NextError,"
                     "Enter"));
  CHECK(any_contains(
      r.lines, "correspondence=event_text_nav_one_to_one"));
  CHECK(any_contains(r.lines, "ai_policy_widened=false"));
  CHECK(any_contains(r.lines, "a3_online_authorized=false"));
  CHECK(any_contains(r.lines, "gui=false"));
  // Cross-check overload over the same artifacts
  // agrees exactly.
  const AiclMergedTextNavSequence again =
      cross_check_aicl_merged_text_nav_sequence(
          r.merged, r.nav, steps);
  CHECK((again.ok() && again.hash == r.hash &&
        again.text == r.text && again.lines == r.lines));
}

void test_aicl_merged_text_nav_sequence_refusals() {
  const std::vector<AiclNavDetailMergedPruneStepInput>
      steps = prune_steps();
  const AiclMergedTextNavSequence good =
      build_aicl_merged_text_nav_sequence(steps);
  CHECK(good.ok());
  if (!good.ok()) return;
  auto refused = [&steps](
                     const AiclCrossEventTextMerge& merged,
                     const AiclMarkerKeyboardNavSequence& nav,
                     const std::vector<
                         AiclNavDetailMergedPruneStepInput>&
                         inputs,
                     const AiclMergedTextNavSequenceConfig& cfg,
                     const char* needle) {
    const AiclMergedTextNavSequence r =
        cross_check_aicl_merged_text_nav_sequence(
            merged, nav, inputs, cfg);
    CHECK(!r.ok());
    CHECK(r.text.empty());  // no half join
    CHECK(r.lines.empty());
    CHECK(r.hash == 0);
    CHECK(r.step_count == 0);
    CHECK(!r.a3_online_authorized);
    if (!contains(r.error, needle))
      std::printf("aicl nav refusal: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(contains(r.error,
                   "AICL_MERGED_TEXT_NAV_SEQUENCE_"));
    (void)steps;
  };
  const AiclMergedTextNavSequenceConfig cfg;
  {
    // Tampered verbatim event line in merged text.
    AiclCrossEventTextMerge merged = good.merged;
    CHECK(replace_once(merged.text,
                       "    event=ENTER_EXPAND",
                       "    event=ENTER_EXPANX"));
    refused(merged, good.nav, steps, cfg,
            "EVENT_TEXT_DISAGREE");
  }
  {
    // Tampered step header key.
    AiclCrossEventTextMerge merged = good.merged;
    CHECK(replace_once(
        merged.text,
        "[STEP 1/15] label=arrow-down-menu key=ArrowDown",
        "[STEP 1/15] label=arrow-down-menu key=ArrowUp  "));
    refused(merged, good.nav, steps, cfg,
            "STEP_HEADER_DISAGREE");
  }
  {
    // Forged nav focus snapshot.
    AiclMarkerKeyboardNavSequence nav = good.nav;
    nav.steps[1].focused_after = "pkg:game";
    refused(good.merged, nav, steps, cfg,
            "NAV_SNAPSHOT_DISAGREE");
  }
  {
    // Forged refusal class: ArrowDown claiming
    // AT_START (input and nav forged consistently).
    auto inputs = steps;
    inputs[2].merged.nav.refusal_error =
        "AICL_KEY_NAV_AT_START:script:menu";
    AiclMarkerKeyboardNavSequence nav = good.nav;
    nav.steps[2].refusal_error =
        "AICL_KEY_NAV_AT_START:script:menu";
    refused(good.merged, nav, inputs, cfg,
            "REFUSAL_CLASS_MISMATCH");
  }
  {
    // Dropped step: counts disagree.
    auto inputs = steps;
    inputs.pop_back();
    refused(good.merged, good.nav, inputs, cfg,
            "STEP_COUNT_DISAGREE");
  }
  {
    AiclMergedTextNavSequenceConfig widened;
    widened.ai_policy_widened = true;
    refused(good.merged, good.nav, steps, widened,
            "AI_POLICY_WIDENED");
    const AiclMergedTextNavSequence r =
        build_aicl_merged_text_nav_sequence(steps, widened);
    CHECK((!r.ok() && r.text.empty()));
    CHECK(contains(r.error, "AI_POLICY_WIDENED"));
  }
  {
    AiclCrossEventTextMerge claimed = good.merged;
    claimed.a3_online_authorized = true;
    refused(claimed, good.nav, steps, cfg, "POLICY_WIDENED");
  }
}

// ---- M11 merged report hash-chain tail ----
void test_m11_merged_report_hash_chain_tail() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  const ImportBatchProgressReport reversed =
      make_stream_report(true);
  const ImportBatchMergedReportHashChainTail r =
      render_import_batch_merged_report_hash_chain_tail(
          {serial, reversed}, {1, 4});
  CHECK(r.ok());
  if (!r.ok()) {
    std::printf("m11 tail error: %s\n", r.error.c_str());
    return;
  }
  CHECK(r.merged.ok());
  CHECK(r.segments.size() == 5);
  CHECK(r.segment_count == 5);
  CHECK(r.chain_hash != 0);
  CHECK(r.chain_hash == r.merged.chain_hash);
  CHECK(r.chain_hash == r.segments.back().hash);
  CHECK(r.deterministic_hash == r.merged.deterministic_hash);
  CHECK(r.report_hash == r.merged.report_hash);
  CHECK(r.merged_hash == r.merged.merged_hash);
  CHECK(r.deterministic_verdict);
  CHECK(r.per_run_hashes_equal);
  CHECK(r.toy_fixture_not_formal);
  CHECK(r.formal_assets_present == 0);
  CHECK(r.merged_line_count == r.merged.line_count);
  CHECK(r.line_count == r.merged_line_count + 1);
  const std::vector<std::string> lines = split_lines(r.text);
  CHECK(static_cast<std::int64_t>(lines.size()) ==
        r.line_count);
  for (const std::string& line : lines)
    CHECK(line.size() == 100);
  // Merged text verbatim, tail line last.
  const std::vector<std::string> merged_lines =
      split_lines(r.merged.text);
  for (std::size_t i = 0; i < merged_lines.size(); ++i)
    CHECK(lines[i] == merged_lines[i]);
  CHECK(contains(lines[merged_lines.size() - 1],
                 "formal_assets_present=0"));
  CHECK(contains(lines.back(), "chain_tail segments=5"));
  CHECK(contains(lines.back(), "chain_hash="));
  CHECK(contains(lines.back(), "formal_assets_present=0"));
  CHECK(r.tail_line.rfind("chain_tail segments=5 "
                          "chain_hash=",
                          0) == 0);
  CHECK(r.hash == advance20_detail::fnv1a(r.text));
  // Whole chain re-verified segment by segment.
  const char* want_names[5] = {"genesis_canonical",
                               "deterministic_report",
                               "stream_counts",
                               "terminal_table",
                               "verdict_footer"};
  std::uint64_t prev = advance17_detail::kHashSeed;
  for (std::size_t i = 0; i < r.segments.size(); ++i) {
    const ImportBatchHashChainSegment& seg = r.segments[i];
    CHECK(seg.name == want_names[i]);
    CHECK(seg.prev_hash == prev);
    CHECK(seg.hash == import_batch_hash_chain_segment_hash(
                          seg.prev_hash, seg.name,
                          seg.payload));
    CHECK(!seg.payload.empty());
    prev = seg.hash;
  }
  CHECK(prev == r.chain_hash);
  std::printf("%s", r.text.c_str());
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(
      r.lines,
      "IMPORT_BATCH_MERGED_REPORT_HASH_CHAIN_TAIL "
      "segments=5"));
  CHECK(any_contains(r.lines,
                     "segment_names=genesis_canonical,"
                     "deterministic_report,stream_counts,"
                     "terminal_table,verdict_footer"));
  CHECK(any_contains(r.lines,
                     "final_segment=verdict_footer"));
  CHECK(any_contains(r.lines, "chain_hash_reverified=true"));
  CHECK(any_contains(r.lines, "tail_line=\"chain_tail "));
  CHECK(any_contains(r.lines,
                     "deterministic_verdict=true"));
  CHECK(any_contains(r.lines, "per_run_hashes_equal=true"));
  CHECK(any_contains(r.lines, "toy_fixture_not_formal=true"));
  CHECK(any_contains(r.lines, "formal_assets_present=0"));
  CHECK(any_contains(r.lines, "real_gpu=NOT_VERIFIED"));
  // Explicit merged + segments agree with the
  // reports overload exactly; handed text verifies.
  const ImportBatchProgressStreamHashChain chain =
      render_import_batch_progress_stream_hash_chain(
          {serial, reversed}, {1, 4});
  CHECK(chain.ok());
  const ImportBatchMergedReportHashChainTail explicit_r =
      render_import_batch_merged_report_hash_chain_tail(
          r.merged, chain.segments);
  CHECK((explicit_r.ok() && explicit_r.hash == r.hash &&
        explicit_r.text == r.text &&
        explicit_r.tail_line == r.tail_line));
  const ImportBatchMergedReportHashChainTail verified =
      verify_import_batch_merged_report_hash_chain_tail_text(
          r.merged, chain.segments, r.text);
  CHECK((verified.ok() && verified.hash == r.hash &&
        verified.text == r.text));
  // Reversed report order still tails identically.
  const ImportBatchMergedReportHashChainTail swapped =
      render_import_batch_merged_report_hash_chain_tail(
          {reversed, serial}, {1, 4});
  CHECK((swapped.ok() && swapped.hash == r.hash &&
        swapped.text == r.text &&
        swapped.chain_hash == r.chain_hash));
}

void test_m11_merged_report_hash_chain_tail_refusals() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  const ImportBatchProgressReport reversed =
      make_stream_report(true);
  const ImportBatchFullVerifyConsoleMergedReport merged =
      render_import_batch_full_verify_console_merged_report(
          {serial, reversed}, {1, 4});
  CHECK(merged.ok());
  const ImportBatchProgressStreamHashChain chain =
      render_import_batch_progress_stream_hash_chain(
          {serial, reversed}, {1, 4});
  CHECK(chain.ok());
  if (!merged.ok() || !chain.ok()) return;
  const ImportBatchMergedReportHashChainTailConfig cfg;
  auto refused = [&merged](
                     const std::vector<
                         ImportBatchHashChainSegment>& segments,
                     const ImportBatchMergedReportHashChainTailConfig&
                         c,
                     const char* needle) {
    const ImportBatchMergedReportHashChainTail r =
        render_import_batch_merged_report_hash_chain_tail(
            merged, segments, c);
    CHECK(!r.ok());
    CHECK(r.text.empty());  // tamper: no text
    CHECK(r.tail_line.empty());
    CHECK(r.lines.empty());
    CHECK(r.hash == 0);
    CHECK(r.segment_count == 0);
    CHECK(r.chain_hash == 0);
    CHECK(r.formal_assets_present == 0);
    if (!contains(r.error, needle))
      std::printf("m11 tail refusal: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(contains(
        r.error, "IMPORT_BATCH_MERGED_REPORT_HASH_CHAIN_TAIL_"));
  };
  // Tampering any segment payload refuses by name.
  for (std::size_t i = 0; i < chain.segments.size(); ++i) {
    auto segments = chain.segments;
    segments[i].payload += "x";
    refused(segments, cfg, "SEGMENT_HASH_MISMATCH");
  }
  {
    auto segments = chain.segments;
    segments[2].prev_hash ^= 1u;
    refused(segments, cfg, "SEGMENT_PREV_MISMATCH");
    auto segments2 = chain.segments;
    segments2[3].hash ^= 1u;
    refused(segments2, cfg, "SEGMENT_HASH_MISMATCH");
    auto segments3 = chain.segments;
    segments3[1].name = "forged_segment";
    refused(segments3, cfg, "SEGMENT_NAME_MISMATCH");
    auto segments4 = chain.segments;
    std::swap(segments4[1], segments4[2]);
    refused(segments4, cfg, "SEGMENT_NAME_MISMATCH");
    auto segments5 = chain.segments;
    segments5.pop_back();
    refused(segments5, cfg, "SEGMENT_COUNT");
  }
  {
    // Forged tail line / tampered body in handed text.
    const ImportBatchMergedReportHashChainTail good =
        render_import_batch_merged_report_hash_chain_tail(
            merged, chain.segments, cfg);
    CHECK(good.ok());
    std::string forged_tail = good.text;
    const std::size_t at = forged_tail.rfind("chain_hash=");
    CHECK(at != std::string::npos);
    forged_tail[at + 11] =
        forged_tail[at + 11] == '0' ? '1' : '0';
    const ImportBatchMergedReportHashChainTail bad =
        verify_import_batch_merged_report_hash_chain_tail_text(
            merged, chain.segments, forged_tail, cfg);
    CHECK((!bad.ok() && bad.text.empty() && bad.hash == 0));
    CHECK(contains(bad.error, "TAIL_LINE_MISMATCH"));
    std::string forged_body = good.text;
    const std::size_t body_at =
        forged_body.find("formal_assets_present=0");
    CHECK(body_at != std::string::npos);
    forged_body[body_at + 22] = '1';
    const ImportBatchMergedReportHashChainTail bad2 =
        verify_import_batch_merged_report_hash_chain_tail_text(
            merged, chain.segments, forged_body, cfg);
    CHECK((!bad2.ok() && bad2.text.empty()));
    CHECK(contains(bad2.error, "TEXT_BYTES_DISAGREE"));
    const ImportBatchMergedReportHashChainTail bad3 =
        verify_import_batch_merged_report_hash_chain_tail_text(
            merged, chain.segments, "", cfg);
    CHECK((!bad3.ok() && contains(bad3.error, "TEXT_EMPTY")));
  }
  {
    ImportBatchMergedReportHashChainTailConfig formal;
    formal.formal_assets_present = 2;
    refused(chain.segments, formal, "FORMAL_ASSETS_PRESENT");
    ImportBatchMergedReportHashChainTailConfig unasserted;
    unasserted.toy_fixture_not_formal = false;
    refused(chain.segments, unasserted,
            "TOY_FIXTURE_NOT_ASSERTED");
    ImportBatchMergedReportHashChainTailConfig narrow;
    narrow.width = 80;
    refused(chain.segments, narrow, "WIDTH_INVALID");
  }
  {
    // Workers other than {1,4} refuse by name.
    const ImportBatchMergedReportHashChainTail r =
        render_import_batch_merged_report_hash_chain_tail(
            {serial, reversed}, {2, 4});
    CHECK((!r.ok() && r.text.empty()));
    CHECK(contains(r.error, "WORKERS_1_4_REQUIRED"));
    // Formal report claim refuses through the tail.
    auto forged = merged;
    forged.formal_assets_present = 1;
    const ImportBatchMergedReportHashChainTail bad =
        render_import_batch_merged_report_hash_chain_tail(
            forged, chain.segments, cfg);
    CHECK((!bad.ok() && bad.text.empty()));
    CHECK(contains(bad.error, "MERGED_SHAPE"));
  }
}

}  // namespace

int main() {
  test_m9_rotate3_synthetic();
  test_m9_rotate3_synthetic_refusals();
  test_m10_multi3_fullchain_audit_json();
  test_m10_multi3_fullchain_audit_json_refusals();
  test_aicl_merged_text_nav_sequence();
  test_aicl_merged_text_nav_sequence_refusals();
  test_m11_merged_report_hash_chain_tail();
  test_m11_merged_report_hash_chain_tail_refusals();
  std::printf(
      "advance37 checks=%d failures=%d "
      "formal_assets_present=0 a3_online_authorized=false "
      "real_gpu=NOT_VERIFIED\n",
      g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
