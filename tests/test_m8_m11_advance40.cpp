// M8-M11 advance fortieth-cut tests
// (2026-12-26): M9 rotating spot-check third round
// camera_fresh_rerender class at rotation_index=11
// (tight_2p5m pinned, VBV bound 3360000 > cap
// 3000000, guarantees_window_cap=false dual-checked
// against bound + dry summary, guarantees upgrade /
// default_2m refuse by name; observation replayed
// explicitly real_encode=false -- the real ffmpeg
// encode over synthetic CPU per-frame re-rendered
// frames runs in the demo; fresh+synthetic+cpu+
// not-tri disclosure required, derived / capture /
// tri claims and replay impersonation refuse by
// name, legacy red 3031632 retained held=false,
// measured misses are held=false verdicts), M10
// advance39 eighteen stages joined to the batch
// index export cross (index read back from disk,
// index x audit/entries crossed from the raw
// bytes, twenty stages, mismatched=3 unaffected=2;
// forged audit/index/entry, an existing index
// target and a bad tamper config refuse by name
// with no lines/stages/JSON, no half product),
// AICL advance39 detail-merge event text joined to
// the advance37 navigation sequence merge (event
// <-> text <-> nav step one-to-one; forged nav
// text/focus, duplicate event, dropped expected
// event and widened policy refuse with no text,
// a3_online_authorized=false), M11 advance39
// full-segment chain verification joined to the
// deterministic report tail (five segments
// re-verified, deterministic/per-run hashes
// crossed, formal_assets_present=0 footer last,
// toy fixture not formal, workers=1/4; tampered
// segment/text/footer/hash or formal claim
// refuses with no text).
// Self-contained main (single TU, no Catch). CPU
// software layer only; real GPU / vsync / audio /
// hardware encode NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance40.cpp -pthread -o /tmp/t40
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance40.h"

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


// ---- M9 rotating fresh encode ----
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

// ---- M9 rotating third-round fresh encode ----
// Observation replay (real_encode=false) in the
// shape of the demo's real fresh encode; never
// claimed as one here. Real ffmpeg runs in demo.
VbvRotate3FreshEncodeInput fresh_replay_input() {
  VbvRotate3FreshEncodeInput in;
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
  obs.measured_window_bps = 2'791'768;
  obs.measured_avg_bps = 2'431'104;
  obs.measured_psnr_db = 41.92;
  obs.psnr_floor_db = 30.0;
  obs.frames = 96;
  obs.width = 640;
  obs.height = 360;
  obs.fps = 24;
  obs.guarantees_window_cap = false;  // bound > cap
  in.fresh_per_frame_rerender = true;
  in.complexity_mean = 3.5123;
  in.complexity_peak = 4.4012;
  in.complexity_min = 2.6100;
  in.complexity_pairs = 95;
  return in;
}

void test_m9_rotate3_fresh() {
  const char* want_rotation[12] = {
      "synthetic_static", "camera_motion", "beach_v17",
      "camera_fresh_rerender", "synthetic_static",
      "camera_motion", "beach_v17",
      "camera_fresh_rerender", "synthetic_static",
      "camera_motion", "beach_v17",
      "camera_fresh_rerender"};
  for (int i = 0; i < 12; ++i)
    CHECK(vbv_rotate_category(i) == want_rotation[i]);
  CHECK(kVbvRotate3FreshBoundBps == 3'360'000);
  CHECK(kVbvRotate3FreshBoundBps > kVbvRotateWindowCapBps);
  CHECK(std::string(kVbvRotate3FreshProfile) == "tight_2p5m");
  const VbvRotate3FreshEncodeInput in = fresh_replay_input();
  const VbvRotate3FreshEncode r =
      run_vbv_rotate3_fresh_encode(dry_inputs(), in);
  CHECK(r.ok());
  if (!r.ok())
    std::printf("m9 rotate3 fresh error: %s\n", r.error.c_str());
  CHECK(r.rotate.ok());
  CHECK(r.rotate.rotation_index == 11);
  CHECK(r.rotate.selected_category == "camera_fresh_rerender");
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
  CHECK(any_contains(r.lines, "M9_ROTATE3_FRESH_ENCODE "));
  CHECK(any_contains(r.lines, "rotation_index=11"));
  CHECK(any_contains(r.lines, "rotation_round=3"));
  CHECK(any_contains(r.lines,
                     "selected_category=camera_fresh_rerender"));
  CHECK(any_contains(r.lines, "profile=tight_2p5m"));
  CHECK(any_contains(r.lines,
                     "fresh_per_frame_rerender=true "
                     "synthetic=true cpu_scene=true"));
  CHECK(any_contains(r.lines, "derived=false capture=false"));
  CHECK(any_contains(r.lines, "advance26_tri_frames=false"));
  CHECK(any_contains(r.lines, "vbv_bound_bps=3360000"));
  CHECK(any_contains(r.lines, "bound_exceeds_cap=true"));
  CHECK(any_contains(r.lines, "guarantees_window_cap=false"));
  CHECK(any_contains(r.lines,
                     "guarantees_dual_checked="
                     "bound+dry_summary"));
  CHECK(any_contains(r.lines, "never_upgraded=true"));
  CHECK(any_contains(r.lines, "measured_window_bps=2791768"));
  CHECK(any_contains(r.lines, "measured_psnr_db=41.92"));
  CHECK(any_contains(r.lines, "complexity_mean=3.5123"));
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
  const VbvRotate3FreshEncode again =
      run_vbv_rotate3_fresh_encode(dry_inputs(), in);
  CHECK(again.ok() && again.hash == r.hash &&
        again.lines == r.lines);
  {
    auto over = in;  // measured miss: verdict, not refusal
    over.obs.measured_window_bps = 3'031'632;
    const VbvRotate3FreshEncode v =
        run_vbv_rotate3_fresh_encode(dry_inputs(), over);
    CHECK(v.ok() && !v.window_within_cap && !v.held);
    CHECK(!v.guarantees_window_cap);
    CHECK(v.legacy_failure_window_bps == 3'031'632);
    CHECK(v.legacy_retained && !v.legacy_held);
  }
  {
    auto at_cap = in;
    at_cap.obs.measured_window_bps = 3'000'000;
    const VbvRotate3FreshEncode v =
        run_vbv_rotate3_fresh_encode(dry_inputs(), at_cap);
    CHECK(v.ok() && v.held && v.window_within_cap);
    CHECK(!v.guarantees_window_cap);
  }
  {
    auto blurry = in;
    blurry.obs.measured_psnr_db = 29.99;
    const VbvRotate3FreshEncode v =
        run_vbv_rotate3_fresh_encode(dry_inputs(), blurry);
    CHECK(v.ok() && !v.psnr_above_floor && !v.held);
    CHECK(v.window_within_cap);
  }
}

void test_m9_rotate3_fresh_refusals() {
  const VbvRotate3FreshEncodeInput in = fresh_replay_input();
  auto refused = [](const VbvRotate3FreshEncodeInput& o,
                    const char* needle) {
    const VbvRotate3FreshEncode r =
        run_vbv_rotate3_fresh_encode(dry_inputs(), o);
    CHECK(!r.ok());
    CHECK(r.lines.empty());
    CHECK(r.hash == 0);
    CHECK(!r.held);
    CHECK(!r.guarantees_window_cap);
    CHECK(!r.complexity_measured);
    if (!contains(r.error, needle))
      std::printf("m9 refusal: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(contains(r.error, "M9_ROTATE3_FRESH_ENCODE_"));
    CHECK(r.legacy_failure_window_bps == 3'031'632);
    CHECK(!r.legacy_held);
    CHECK(r.legacy_retained);
    CHECK(r.vbv_bound_bps == 3'360'000);
    CHECK(r.window_cap_bps == 3'000'000);
  };
  {
    auto o = in;  // guarantees upgrade claim
    o.obs.guarantees_window_cap = true;
    refused(o, "GUARANTEES_UPGRADE_REFUSED");
    const VbvRotate3FreshEncode r =
        run_vbv_rotate3_fresh_encode(dry_inputs(), o);
    CHECK(contains(r.error, "vbv_bound_bps=3360000"));
    CHECK(contains(r.error, "bound_exceeds_cap=true"));
    CHECK(contains(r.error, "never_upgraded=true"));
    CHECK(contains(r.error,
                   "guarantees_dual_checked=bound+dry_summary"));
  }
  {
    auto o = in;  // default_2m: tight_2p5m is pinned
    o.obs.bitrate_bps = 2'000'000;
    o.obs.maxrate_bps = 2'400'000;
    o.obs.bufsize_bits = 600'000;
    refused(o, "PROFILE_MISMATCH");
  }
  {
    auto o = in;  // advance26 tri impersonation
    o.obs.frame_source =
        "camera_fresh_rerender_fresh_per_frame_rerender_"
        "synthetic_cpu_advance26_tri_frames";
    refused(o, "FRAME_SOURCE_ADVANCE26_TRI_CLAIM");
  }
  {
    auto o = in;  // capture claim
    o.obs.frame_source =
        "camera_fresh_rerender_fresh_per_frame_rerender_"
        "synthetic_cpu_camera_capture_not_advance26_tri_"
        "frames";
    refused(o, "FRAME_SOURCE_CAPTURE_CLAIM");
  }
  {
    auto o = in;  // derived posing, fresh flag off
    o.fresh_per_frame_rerender = false;
    refused(o, "FRAME_SOURCE_NOT_FRESH");
  }
  {
    auto o = in;  // not_fresh token conflict
    o.obs.frame_source =
        "camera_fresh_rerender_synthetic_cpu_derived_ppm_"
        "not_fresh_per_frame_rerender_not_advance26_tri_"
        "frames";
    refused(o, "FRAME_SOURCE_MODE_CONFLICT");
  }
  {
    auto o = in;  // undisclosed (no cpu / not-tri)
    o.obs.frame_source =
        "camera_fresh_rerender_fresh_per_frame_rerender_"
        "synthetic_scene";
    refused(o, "FRAME_SOURCE_UNDISCLOSED");
  }
  {
    auto o = in;  // complexity missing
    o.complexity_mean = 0.0;
    o.complexity_peak = 0.0;
    o.complexity_min = 0.0;
    o.complexity_pairs = 0;
    refused(o, "COMPLEXITY_MISSING");
  }
  {
    auto o = in;  // complexity shape
    o.complexity_pairs = 94;
    refused(o, "COMPLEXITY_SHAPE_INVALID");
  }
  {
    auto o = in;  // replay posing as real
    o.obs.real_encode = true;
    refused(o, "REPLAY_POSES_AS_REAL");
  }
  {
    auto o = in;  // real encoder without real encode
    o.obs.encoder = "ffmpeg_libx264_strict_vbv";
    refused(o, "REAL_ENCODER_WITHOUT_REAL_ENCODE");
  }
  {
    auto o = in;  // wrong rotation class
    o.obs.category = "beach_v17";
    refused(o, "CATEGORY_MISMATCH");
  }
}

// ---- M10 eighteen stages + batch index cross ----
void test_m10_multi3_batch_index_cross() {
  TempDir chain_tmp("wf_adv40_multi3_index_chain");
  TempDir batch_tmp("wf_adv40_multi3_index_batch");
  TempDir audit_tmp("wf_adv40_multi3_index_audit");
  TempDir index_tmp("wf_adv40_multi3_index_export");
  const AvOffsetSvgBatchMulti3BatchIndexCross r =
      run_av_offset_svg_batch_multi3_batch_index_cross(
          chain_items(), chain_tmp.dir, batch_tmp.dir,
          audit_tmp.dir, index_tmp.dir, multi3_cfg());
  CHECK(r.ok());
  if (!r.ok()) {
    std::printf("m10 batch index cross error: %s\n",
                r.error.c_str());
    return;
  }
  CHECK(r.base.ok());
  CHECK(r.base.stages.size() == 18);
  CHECK(r.cross.ok());
  CHECK(r.stages ==
        av_offset_svg_batch_multi3_batch_index_cross_stages());
  CHECK(r.stages.size() == 20);
  CHECK(r.stages[17] == "audit_index_entries_cross_check");
  CHECK(r.stages[18] == "batch_index_export");
  CHECK(r.stages.back() == "batch_index_audit_cross_check");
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
  CHECK(r.index_hash == r.base.index_hash);
  CHECK(r.index_hash ==
        advance20_detail::fnv1a(r.index_json));
  CHECK(r.batch_hash == r.base.batch_hash);
  CHECK(r.audit_json == r.base.audit_json);
  CHECK(r.index_json == r.base.index_json);
  CHECK(r.tamper_error == r.base.tamper_error);
  CHECK(r.hash != 0);
  CHECK(fs::exists(audit_tmp.dir / "audit.json"));
  CHECK(fs::exists(batch_tmp.dir / "index.json"));
  CHECK(fs::exists(index_tmp.dir / "index.json"));
  for (const AvOffsetSvgBatchEntry& e :
       r.base.base.batch.entries)
    CHECK(fs::exists(batch_tmp.dir / e.file_name));
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  std::printf("%s", r.index_json.c_str());
  CHECK(any_contains(
      r.lines,
      "M10_SVG_BATCH_MULTI3_BATCH_INDEX_CROSS "
      "documents=5"));
  CHECK(any_contains(r.lines, "stages=20"));
  CHECK(any_contains(r.lines,
                     "batch_index_export,batch_index_"
                     "audit_cross_check"));
  CHECK(any_contains(r.lines, "index_bytes_equal_batch=true"));
  CHECK(any_contains(r.lines, "audit_bytes_equal_export=true"));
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
      "M10_SVG_BATCH_MULTI3_BATCH_INDEX_CROSS_STAGE "
      "stage=batch_index_audit_cross_check ok=true"));
  const AvOffsetSvgBatchVerification chain_after =
      verify_av_offset_svg_batch(chain_tmp.dir);
  CHECK(chain_after.ok() && chain_after.hash == r.verify_hash);
  const AvOffsetSvgBatchVerification batch_after =
      verify_av_offset_svg_batch(batch_tmp.dir);
  CHECK(batch_after.ok() && batch_after.hash == r.verify_hash);
  const AvOffsetSvgBatchMulti3BatchIndexCross again =
      cross_check_av_offset_svg_batch_multi3_batch_index_cross(
          r.base, r.audit_json, r.index_json,
          r.base.base.batch.entries);
  CHECK(again.ok() && again.hash == r.hash &&
        again.lines == r.lines && again.stages == r.stages &&
        again.audit_json == r.audit_json &&
        again.index_json == r.index_json);
}

void test_m10_multi3_batch_index_cross_refusals() {
  TempDir chain_tmp("wf_adv40_multi3_index_forge_chain");
  TempDir batch_tmp("wf_adv40_multi3_index_forge_batch");
  TempDir audit_tmp("wf_adv40_multi3_index_forge_audit");
  TempDir index_tmp("wf_adv40_multi3_index_forge_export");
  const AvOffsetSvgBatchMulti3BatchIndexCross good =
      run_av_offset_svg_batch_multi3_batch_index_cross(
          chain_items(), chain_tmp.dir, batch_tmp.dir,
          audit_tmp.dir, index_tmp.dir, multi3_cfg());
  CHECK(good.ok());
  if (!good.ok()) return;
  auto refused = [&good, &chain_tmp](
                     const std::string& audit_json,
                     const std::string& index_json,
                     const std::vector<AvOffsetSvgBatchEntry>&
                         entries,
                     const char* needle) {
    const AvOffsetSvgBatchMulti3BatchIndexCross r =
        cross_check_av_offset_svg_batch_multi3_batch_index_cross(
            good.base, audit_json, index_json, entries);
    CHECK(!r.ok());
    CHECK(r.lines.empty());
    CHECK(r.stages.empty());
    CHECK(r.audit_json.empty());
    CHECK(r.index_json.empty());
    CHECK(r.hash == 0);
    CHECK(r.document_count == 0);
    CHECK(r.audit_hash == 0);
    CHECK(r.index_hash == 0);
    if (!contains(r.error, needle))
      std::printf("m10 refusal: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(contains(
        r.error, "M10_SVG_BATCH_MULTI3_BATCH_INDEX_CROSS_"));
    const AvOffsetSvgBatchVerification after =
        verify_av_offset_svg_batch(chain_tmp.dir);
    CHECK(after.ok() && after.hash == good.verify_hash);
  };
  const std::vector<AvOffsetSvgBatchEntry> entries =
      good.base.base.batch.entries;
  {
    std::string json = good.index_json;  // forged entry id
    CHECK(replace_once(json, "\"id\":\"drift_zero\"",
                       "\"id\":\"drift_zer0\""));
    refused(good.audit_json, json, entries,
            "INDEX_BYTES_DISAGREE");
  }
  {
    std::string json = good.audit_json;  // forged count
    CHECK(replace_once(json, "\"document_count\":5",
                       "\"document_count\":4"));
    refused(json, good.index_json, entries,
            "AUDIT_BYTES_DISAGREE");
  }
  refused("", good.index_json, entries, "ARTIFACT_EMPTY");
  refused(good.audit_json, "", entries, "ARTIFACT_EMPTY");
  refused(good.audit_json, good.index_json, {},
          "ARTIFACT_EMPTY");
  {
    std::vector<AvOffsetSvgBatchEntry> forged = entries;
    forged[2].bytes += 1;
    refused(good.audit_json, good.index_json, forged,
            "ENTRY_DISAGREE");
  }
  {
    std::vector<AvOffsetSvgBatchEntry> forged = entries;
    std::swap(forged[0], forged[2]);
    refused(good.audit_json, good.index_json, forged,
            "ENTRY_DISAGREE");
  }
  {
    std::vector<AvOffsetSvgBatchEntry> forged = entries;
    forged.pop_back();
    refused(good.audit_json, good.index_json, forged,
            "ENTRIES_SHAPE");
  }
  {
    // Index export target exists: no clobber.
    TempDir chain2("wf_adv40_multi3_index_exists_chain");
    TempDir batch2("wf_adv40_multi3_index_exists_batch");
    TempDir audit2("wf_adv40_multi3_index_exists_audit");
    TempDir index2("wf_adv40_multi3_index_exists_export");
    std::error_code ec;
    fs::create_directories(index2.dir, ec);
    {
      std::ofstream pre(index2.dir / "index.json", std::ios::binary);  // binary: no CRLF translation (Windows)
      pre << "{}\n";
    }
    const AvOffsetSvgBatchMulti3BatchIndexCross r =
        run_av_offset_svg_batch_multi3_batch_index_cross(
            chain_items(), chain2.dir, batch2.dir, audit2.dir,
            index2.dir, multi3_cfg());
    CHECK(!r.ok());
    CHECK(r.lines.empty());
    CHECK(r.stages.empty());
    CHECK(r.index_json.empty());
    CHECK(contains(r.error,
                   "BATCH_INDEX_EXPORT_TARGET_EXISTS"));
    CHECK(fs::exists(index2.dir / "index.json"));
  }
  {
    // Bad tamper config: index dir untouched.
    TempDir chain3("wf_adv40_multi3_index_badcfg_chain");
    TempDir batch3("wf_adv40_multi3_index_badcfg_batch");
    TempDir audit3("wf_adv40_multi3_index_badcfg_audit");
    TempDir index3("wf_adv40_multi3_index_badcfg_export");
    AvOffsetSvgBatchThreeTamperConfig cfg;
    cfg.tamper_ids = {"drift_zero", "drift_plus300"};
    const AvOffsetSvgBatchMulti3BatchIndexCross r =
        run_av_offset_svg_batch_multi3_batch_index_cross(
            chain_items(), chain3.dir, batch3.dir, audit3.dir,
            index3.dir, cfg);
    CHECK(!r.ok());
    CHECK(r.lines.empty());
    CHECK(r.stages.empty());
    CHECK(r.index_json.empty());
    CHECK(contains(r.error, "AUDIT_EXPORT_CROSS_REFUSED"));
    CHECK(!fs::exists(index3.dir / "index.json"));
  }
}

// ---- AICL event text x nav sequence merge ----
void test_aicl_event_text_nav_merge() {
  const std::vector<AiclNavDetailMergedPruneStepInput> steps =
      prune_steps();
  CHECK(steps.size() == 15);
  const AiclEventTextNavMerge r =
      build_aicl_event_text_nav_merge(steps);
  CHECK(r.ok());
  if (!r.ok()) {
    std::printf("aicl event text nav merge error: %s\n",
                r.error.c_str());
    return;
  }
  CHECK(r.base.ok());
  CHECK(r.nav.ok());
  CHECK(r.step_count == 15);
  CHECK(r.event_count == 6);
  CHECK(r.detail_steps == 7);
  CHECK(r.detail_blocks == 10);
  CHECK(r.max_expanded == 2);
  CHECK(r.key_steps == r.nav.key_steps);
  CHECK(r.refusal_steps == r.nav.refusal_steps);
  CHECK(r.focus_moves == r.nav.focus_moves);
  CHECK(r.enter_toggles == r.nav.enter_toggles);
  CHECK(r.sequence_hash == r.base.sequence_hash);
  CHECK(r.sequence_hash == r.nav.sequence_hash);
  CHECK(!r.ai_policy_widened);
  CHECK(!r.a3_online_authorized);
  CHECK(r.base_line_count == r.base.line_count);
  CHECK(r.nav_line_count == r.nav.line_count);
  CHECK(r.line_count == r.base_line_count + 15 + 2);
  const std::vector<std::string> lines = split_lines(r.text);
  CHECK(static_cast<std::int64_t>(lines.size()) ==
        r.line_count);
  for (const std::string& line : lines)
    CHECK(line.size() == 100);
  const std::vector<std::string> base_lines =
      split_lines(r.base.text);
  for (std::size_t i = 0; i < base_lines.size(); ++i)
    CHECK(lines[i] == base_lines[i]);
  CHECK(contains(lines[base_lines.size()],
                 "nav i=0 initial-healthy key=initial"));
  CHECK(contains(lines[lines.size() - 2],
                 "nav_merge steps=15 events=6"));
  CHECK(contains(lines.back(),
                 "event_text_nav_merge_one_to_one"));
  CHECK(contains(lines.back(), "a3_online_authorized=false"));
  CHECK(contains(lines.back(), "gui=false"));
  CHECK(r.hash == advance20_detail::fnv1a(r.text));
  // One-to-one: nav step + expected events per step.
  std::size_t cursor = 0;
  for (std::size_t i = 0; i < steps.size(); ++i) {
    CHECK(r.nav.nav.steps[i].label ==
          steps[i].merged.nav.label);
    CHECK(r.nav.nav.steps[i].key == steps[i].merged.nav.key);
    CHECK(r.nav.nav.steps[i].focused_after ==
          steps[i].merged.nav.focused_after);
    for (const std::string& want : steps[i].expected_events) {
      CHECK(cursor < r.base.event_text.merge.events.size());
      if (cursor < r.base.event_text.merge.events.size()) {
        CHECK(r.base.event_text.merge.events[cursor].event ==
              want);
        CHECK(r.base.event_text.merge.events[cursor]
                  .step_label == steps[i].merged.nav.label);
      }
      ++cursor;
    }
  }
  CHECK(cursor == 6);
  std::printf("%s", r.text.c_str());
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(r.lines,
                     "AICL_EVENT_TEXT_NAV_MERGE "
                     "steps=15 events=6"));
  CHECK(any_contains(r.lines,
                     "detail_steps=7 detail_blocks=10 "
                     "max_expanded=2"));
  CHECK(any_contains(
      r.lines,
      "correspondence=event_text_nav_merge_one_to_one"));
  CHECK(any_contains(r.lines,
                     "missing_extra_duplicate_refused=true"));
  CHECK(any_contains(r.lines, "ai_policy_widened=false"));
  CHECK(any_contains(r.lines, "a3_online_authorized=false"));
  CHECK(any_contains(r.lines, "gui=false"));
  const AiclEventTextNavMerge again =
      cross_check_aicl_event_text_nav_merge(r.base, r.nav,
                                            steps);
  CHECK(again.ok() && again.hash == r.hash &&
        again.text == r.text && again.lines == r.lines);
}

void test_aicl_event_text_nav_merge_refusals() {
  const std::vector<AiclNavDetailMergedPruneStepInput> steps =
      prune_steps();
  const AiclEventTextNavMerge good =
      build_aicl_event_text_nav_merge(steps);
  CHECK(good.ok());
  if (!good.ok()) return;
  auto refused = [](const AiclDetailMergeEventText& base,
                    const AiclMergedTextNavSequence& nav,
                    const std::vector<
                        AiclNavDetailMergedPruneStepInput>&
                        inputs,
                    const AiclEventTextNavMergeConfig& cfg,
                    const char* needle) {
    const AiclEventTextNavMerge r =
        cross_check_aicl_event_text_nav_merge(base, nav, inputs,
                                              cfg);
    CHECK(!r.ok());
    CHECK(r.text.empty());
    CHECK(r.lines.empty());
    CHECK(r.hash == 0);
    CHECK(!r.a3_online_authorized);
    if (!contains(r.error, needle))
      std::printf("aicl refusal: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(contains(r.error, "AICL_EVENT_TEXT_NAV_MERGE_"));
  };
  const AiclEventTextNavMergeConfig cfg;
  {
    // Forged nav text byte.
    AiclMergedTextNavSequence nav = good.nav;
    CHECK(replace_once(nav.text, "nav steps=15",
                       "nav steps=16"));
    refused(good.base, nav, steps, cfg, "NAV_TEXT_DISAGREE");
  }
  {
    // Forged nav focus.
    AiclMergedTextNavSequence nav = good.nav;
    nav.nav.steps[0].focused_after = "script:menu";
    refused(good.base, nav, steps, cfg, "NAV_STEP_DISAGREE");
  }
  {
    // Forged nav label.
    AiclMergedTextNavSequence nav = good.nav;
    nav.nav.steps[1].label = "arrow-down-menx";
    refused(good.base, nav, steps, cfg, "NAV_STEP_DISAGREE");
  }
  {
    // Duplicate event.
    AiclDetailMergeEventText base = good.base;
    base.event_text.merge.events[5].event =
        base.event_text.merge.events[4].event;
    refused(base, good.nav, steps, cfg, "EVENT_DUPLICATE");
  }
  {
    // Dropped expected prune event.
    auto inputs = steps;
    for (auto& in : inputs)
      if (in.merged.nav.label == "poll-healed-pruned")
        in.expected_events.pop_back();
    const AiclEventTextNavMerge r =
        cross_check_aicl_event_text_nav_merge(good.base,
                                              good.nav, inputs);
    CHECK(!r.ok() && r.text.empty() && r.lines.empty());
    CHECK(contains(r.error, "AICL_EVENT_TEXT_NAV_MERGE_"));
    std::printf("aicl dropped expected refusal: %s\n",
                r.error.c_str());
  }
  {
    // Forged event count on the base side.
    AiclDetailMergeEventText base = good.base;
    base.event_count += 1;
    refused(base, good.nav, steps, cfg, "COUNT_DISAGREE");
  }
  {
    AiclEventTextNavMergeConfig widened;
    widened.ai_policy_widened = true;
    refused(good.base, good.nav, steps, widened,
            "AI_POLICY_WIDENED");
    const AiclEventTextNavMerge r =
        build_aicl_event_text_nav_merge(steps, widened);
    CHECK(!r.ok() && r.text.empty());
    CHECK(contains(r.error, "AI_POLICY_WIDENED"));
    CHECK(!r.a3_online_authorized);
  }
}

// ---- M11 chain full x deterministic tail ----
void test_m11_chain_full_deterministic_tail() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  const ImportBatchProgressReport reversed =
      make_stream_report(true);
  // Explicit container, not a braced
  // initializer_list argument: MSVC C1054
  // (Windows-host reverify5, advance47).
  std::vector<ImportBatchProgressReport>
      serial_reversed_reports_1;
  serial_reversed_reports_1.push_back(serial);
  serial_reversed_reports_1.push_back(reversed);
  const ImportBatchChainFullDeterministicTail r =
      render_import_batch_chain_full_deterministic_tail(
          serial_reversed_reports_1, {1, 4});
  CHECK(r.ok());
  if (!r.ok()) {
    std::printf("m11 deterministic tail error: %s\n",
                r.error.c_str());
    return;
  }
  CHECK(r.base.ok());
  CHECK(r.deterministic.ok());
  CHECK(r.verification.ok());
  CHECK(r.verification.verified);
  CHECK(r.segment_count == 5);
  CHECK(r.segments.size() == 5);
  CHECK(r.chain_hash != 0);
  CHECK(r.chain_hash == r.base.chain_hash);
  CHECK(r.chain_hash == r.verification.chain_hash);
  CHECK(r.chain_hash == r.segments.back().hash);
  CHECK(r.deterministic_hash == r.base.deterministic_hash);
  CHECK(r.deterministic_hash ==
        r.deterministic.deterministic_hash);
  CHECK(r.report_hash == r.base.report_hash);
  CHECK(r.merged_hash == r.base.merged_hash);
  CHECK(r.console_hash == r.base.console_hash);
  CHECK(r.per_run_deterministic_hashes.size() == 2);
  CHECK(r.per_run_deterministic_hashes[0] ==
        r.per_run_deterministic_hashes[1]);
  CHECK(r.deterministic_verdict);
  CHECK(r.per_run_hashes_equal);
  CHECK(r.toy_fixture_not_formal);
  CHECK(r.formal_assets_present == 0);
  CHECK(r.base_line_count == r.base.line_count);
  CHECK(r.line_count == r.base_line_count + 4);
  const std::vector<std::string> lines = split_lines(r.text);
  CHECK(static_cast<std::int64_t>(lines.size()) ==
        r.line_count);
  for (const std::string& line : lines)
    CHECK(line.size() == 100);
  const std::vector<std::string> base_lines =
      split_lines(r.base.text);
  for (std::size_t i = 0; i < base_lines.size(); ++i)
    CHECK(lines[i] == base_lines[i]);
  const char* want_names[5] = {"genesis_canonical",
                               "deterministic_report",
                               "stream_counts",
                               "terminal_table",
                               "verdict_footer"};
  for (std::size_t i = 0; i < 5; ++i) {
    CHECK(r.segments[i].name == want_names[i]);
    if (i > 0)
      CHECK(r.segments[i].prev_hash == r.segments[i - 1].hash);
  }
  CHECK(contains(lines[base_lines.size()],
                 "deterministic_tail det="));
  CHECK(contains(lines[base_lines.size()],
                 "per_run_equal=true"));
  CHECK(contains(lines[lines.size() - 2],
                 "deterministic_tail segments=5"));
  CHECK(contains(lines[lines.size() - 2], "verified=true"));
  CHECK(contains(lines.back(),
                 "chain_full_deterministic_tail segments=5"));
  CHECK(contains(lines.back(),
                 "toy_fixture_not_formal=true"));
  CHECK(contains(lines.back(), "formal_assets_present=0"));
  CHECK(r.footer_line ==
        "chain_full_deterministic_tail segments=5 "
        "toy_fixture_not_formal=true "
        "formal_assets_present=0");
  CHECK(r.hash == advance20_detail::fnv1a(r.text));
  std::printf("%s", r.text.c_str());
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(
      r.lines,
      "IMPORT_BATCH_CHAIN_FULL_DETERMINISTIC_TAIL "
      "segments=5"));
  CHECK(any_contains(r.lines, "segments_reverified=5"));
  CHECK(any_contains(r.lines, "deterministic_tail=true"));
  CHECK(any_contains(r.lines, "chain_hash_reverified=true"));
  CHECK(any_contains(
      r.lines, "per_run_deterministic_hashes_equal=true"));
  CHECK(any_contains(r.lines, "footer_last=true"));
  CHECK(any_contains(r.lines,
                     "deterministic_verdict=true"));
  CHECK(any_contains(r.lines, "per_run_hashes_equal=true"));
  CHECK(any_contains(r.lines, "toy_fixture_not_formal=true"));
  CHECK(any_contains(r.lines, "formal_assets_present=0"));
  CHECK(any_contains(r.lines, "real_gpu=NOT_VERIFIED"));
  const ImportBatchChainFullDeterministicTail explicit_r =
      render_import_batch_chain_full_deterministic_tail(
          r.base, r.segments, r.deterministic);
  CHECK(explicit_r.ok() && explicit_r.hash == r.hash &&
        explicit_r.text == r.text &&
        explicit_r.footer_line == r.footer_line);
  const ImportBatchChainFullDeterministicTail verified =
      verify_import_batch_chain_full_deterministic_tail_text(
          r.base, r.segments, r.deterministic, r.text);
  CHECK(verified.ok() && verified.hash == r.hash &&
        verified.text == r.text);
  // Explicit container (C1054, see above).
  std::vector<ImportBatchProgressReport>
      reversed_serial_reports_2;
  reversed_serial_reports_2.push_back(reversed);
  reversed_serial_reports_2.push_back(serial);
  const ImportBatchChainFullDeterministicTail swapped =
      render_import_batch_chain_full_deterministic_tail(
          reversed_serial_reports_2, {1, 4});
  CHECK(swapped.ok() && swapped.hash == r.hash &&
        swapped.text == r.text &&
        swapped.chain_hash == r.chain_hash);
}

void test_m11_chain_full_deterministic_tail_refusals() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  const ImportBatchProgressReport reversed =
      make_stream_report(true);
  // Explicit container (C1054, see above).
  std::vector<ImportBatchProgressReport>
      serial_reversed_reports_3;
  serial_reversed_reports_3.push_back(serial);
  serial_reversed_reports_3.push_back(reversed);
  const ImportBatchChainFullDeterministicTail good =
      render_import_batch_chain_full_deterministic_tail(
          serial_reversed_reports_3, {1, 4});
  CHECK(good.ok());
  if (!good.ok()) return;
  auto refused = [&good](
                     const ImportBatchConsoleMergeChainFull&
                         base,
                     const std::vector<
                         ImportBatchHashChainSegment>& segments,
                     const ImportBatchDeterministicReport& det,
                     const ImportBatchChainFullDeterministicTailConfig&
                         cfg,
                     const char* needle) {
    const ImportBatchChainFullDeterministicTail r =
        render_import_batch_chain_full_deterministic_tail(
            base, segments, det, cfg);
    CHECK(!r.ok());
    CHECK(r.text.empty());
    CHECK(r.lines.empty());
    CHECK(r.hash == 0);
    CHECK(r.formal_assets_present == 0);
    if (!contains(r.error, needle))
      std::printf("m11 refusal: %s (want %s)\n",
                  r.error.c_str(), needle);
    CHECK(contains(r.error, needle));
    CHECK(contains(
        r.error,
        "IMPORT_BATCH_CHAIN_FULL_DETERMINISTIC_TAIL_"));
  };
  const ImportBatchChainFullDeterministicTailConfig cfg;
  for (std::size_t i = 0; i < 5; ++i) {
    auto segments = good.segments;
    segments[i].payload += "x";
    refused(good.base, segments, good.deterministic, cfg,
            "SEGMENT_DISAGREE");
  }
  {
    auto segments = good.segments;
    segments[2].hash ^= 1;
    refused(good.base, segments, good.deterministic, cfg,
            "SEGMENT_DISAGREE");
  }
  {
    auto segments = good.segments;
    segments.pop_back();
    refused(good.base, segments, good.deterministic, cfg,
            "SEGMENT_COUNT");
  }
  {
    ImportBatchDeterministicReport det = good.deterministic;
    det.deterministic_hash ^= 1;
    refused(good.base, good.segments, det, cfg,
            "DETERMINISTIC_HASH_DISAGREE");
  }
  {
    ImportBatchDeterministicReport det = good.deterministic;
    det.per_run_deterministic_hashes[1] ^= 1;
    refused(good.base, good.segments, det, cfg,
            "DETERMINISTIC_HASH_DISAGREE");
  }
  {
    ImportBatchConsoleMergeChainFull base = good.base;
    CHECK(replace_once(base.text, "formal_assets_present=0",
                       "formal_assets_present=1"));
    refused(base, good.segments, good.deterministic, cfg,
            "CHAIN_FULL_TEXT_DISAGREE");
  }
  {
    ImportBatchChainFullDeterministicTailConfig formal_cfg;
    formal_cfg.formal_assets_present = 1;
    refused(good.base, good.segments, good.deterministic,
            formal_cfg, "FORMAL_ASSETS_PRESENT");
  }
  {
    ImportBatchChainFullDeterministicTailConfig toy_cfg;
    toy_cfg.toy_fixture_not_formal = false;
    refused(good.base, good.segments, good.deterministic,
            toy_cfg, "TOY_FIXTURE_NOT_ASSERTED");
  }
  {
    std::string forged = good.text;
    const std::size_t at =
        forged.rfind("formal_assets_present=0");
    CHECK(at != std::string::npos);
    forged[at + 22] = '1';
    const ImportBatchChainFullDeterministicTail r =
        verify_import_batch_chain_full_deterministic_tail_text(
            good.base, good.segments, good.deterministic,
            forged);
    CHECK(!r.ok() && r.text.empty() && r.lines.empty());
    CHECK(contains(r.error, "FOOTER_LINE_MISMATCH"));
  }
  {
    std::string forged = good.text;
    CHECK(replace_once(forged, "deterministic_tail segments=5",
                       "deterministic_tail segments=6"));
    const ImportBatchChainFullDeterministicTail r =
        verify_import_batch_chain_full_deterministic_tail_text(
            good.base, good.segments, good.deterministic,
            forged);
    CHECK(!r.ok() && r.text.empty() && r.lines.empty());
    CHECK(contains(r.error, "TEXT_BYTES_DISAGREE"));
  }
  {
    // Explicit container (C1054, see above).
    std::vector<ImportBatchProgressReport>
        serial_reversed_reports_4;
    serial_reversed_reports_4.push_back(serial);
    serial_reversed_reports_4.push_back(reversed);
    const ImportBatchChainFullDeterministicTail r =
        render_import_batch_chain_full_deterministic_tail(
            serial_reversed_reports_4, {1, 2});
    CHECK(!r.ok() && r.text.empty() && r.lines.empty());
    CHECK(contains(r.error, "WORKERS_1_4_REQUIRED"));
  }
}

}  // namespace

int main() {
  test_m9_rotate3_fresh();
  test_m9_rotate3_fresh_refusals();
  test_m10_multi3_batch_index_cross();
  test_m10_multi3_batch_index_cross_refusals();
  test_aicl_event_text_nav_merge();
  test_aicl_event_text_nav_merge_refusals();
  test_m11_chain_full_deterministic_tail();
  test_m11_chain_full_deterministic_tail_refusals();
  std::printf(
      "advance40 checks=%d failures=%d "
      "carrier=0/4 template=0/7 READY=NONE "
      "real_gpu=NOT_VERIFIED formal_assets=0\n",
      g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
