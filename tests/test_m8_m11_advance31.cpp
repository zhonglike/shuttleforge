// M8-M11 advance thirty-first-cut tests (2026-12-26):
// M9 rotating beach_v17 spot-check observation at
// default_2m peak fallback (bound 3000000 == cap
// 3000000, guarantees_window_cap=true written out
// and dual-checked against bound + dry summary,
// derived/synthetic + not_fresh_per_frame_rerender
// frame disclosure, real_encode=false observation
// replay explicitly -- the real ffmpeg encode runs
// in the demo, never claimed here -- legacy red
// 3031632 retained, measured misses are held=false
// verdicts, shape refusals named with no lines),
// M10 two-tamper audit JSON multi-localized (fixed
// key order, localized[2] in index order with
// tamper offsets, strict re-validation: forged
// match flags / ids / positions / counts / offsets
// / stages / verify hash refuse by name with empty
// JSON), AICL nav sequence + error-detail merged
// text (advance30 keyboard nav steps, Enter-expanded
// detail blocks merged under each marker panel,
// exact detail-input coverage, missing/extra/
// duplicate inputs refuse the whole sequence;
// AiPolicy offline, a3_online_authorized=false),
// M11 progress-stream merge + deterministic hash
// chain (workers=1/4, five chained segments over
// deterministic payloads only, live order excluded,
// tampered payload/prev/hash/order/count/final
// refuse by name, canonical_hash + chain_hash
// double-render identical, formal_assets_present=0
// footer last line). Self-contained main (single
// TU, no Catch). CPU software layer only; real GPU
// / hardware encode NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance31.cpp -pthread -o /tmp/t31
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance31.h"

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
VbvRotateEncodeObservation beach_replay_obs() {
  VbvRotateEncodeObservation obs;
  obs.category = "beach_v17";
  obs.frame_source =
      "beach_v17_synthetic_derived_pan_crop_ppm_"
      "640x360_not_fresh_per_frame_rerender_not_"
      "original_beach_v17_frames";
  obs.real_encode = false;
  obs.encoder = "observation_replay";
  obs.bitrate_bps = 2'000'000;   // default_2m fallback
  obs.maxrate_bps = 2'400'000;
  obs.bufsize_bits = 600'000;    // bound 3000000 == cap
  obs.window_cap_bps = 3'000'000;
  obs.measured_window_bps = 2'669'072;
  obs.measured_avg_bps = 1'956'312;
  obs.measured_psnr_db = 43.02;
  obs.psnr_floor_db = 30.0;
  obs.frames = 96;
  obs.width = 640;
  obs.height = 360;
  obs.fps = 24;
  obs.guarantees_window_cap = true;  // bound == cap
  return obs;
}

void test_m9_rotate_beach() {
  CHECK(vbv_rotate_category(2) == "beach_v17");
  CHECK(kVbvRotateBeachBoundBps == 3'000'000);
  CHECK(kVbvRotateBeachBoundBps == kVbvRotateWindowCapBps);
  const VbvRotateBeachEncode r =
      run_vbv_rotate_beach_encode(dry_inputs(),
                                  beach_replay_obs());
  CHECK(r.ok());
  if (!r.ok()) std::printf("m9 error: %s\n", r.error.c_str());
  CHECK(r.rotate.ok());
  CHECK(r.rotate.rotation_index == 2);
  CHECK(r.rotate.selected_category == "beach_v17");
  CHECK(r.rotate.dry.encode_runs == 0);
  CHECK(r.rotate.dry.render_runs == 0);
  // Replay is explicit: no real encode claimed here.
  CHECK(!r.real_encode);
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
                     "M9_ROTATE_BEACH_ENCODE rotation_"
                     "index=2 selected_category=beach_v17 "
                     "profile=default_2m peak_fallback=true"));
  CHECK(any_contains(r.lines, "vbv_bound_bps=3000000"));
  CHECK(any_contains(r.lines, "bound_within_cap=true"));
  CHECK(any_contains(r.lines, "guarantees_window_cap=true"));
  CHECK(any_contains(r.lines,
                     "fresh_per_frame_rerender=false"));
  CHECK(any_contains(r.lines,
                     "original_beach_v17_frames=false"));
  CHECK(any_contains(r.lines,
                     "not_fresh_per_frame_rerender"));
  CHECK(any_contains(r.lines, "real_encode=false"));
  CHECK(any_contains(r.lines, "held=true"));
  CHECK(any_contains(r.lines,
                     "legacy_failure_window_bps=3031632"));
  CHECK(any_contains(r.lines,
                     "hardware_encode=NOT_VERIFIED"));
  // Deterministic.
  const VbvRotateBeachEncode again =
      run_vbv_rotate_beach_encode(dry_inputs(),
                                  beach_replay_obs());
  CHECK((again.ok() && again.hash == r.hash &&
        again.lines == r.lines));

  // Measured misses are verdicts, not refusals: an
  // over-cap measured window is held=false even
  // though the VBV bound guarantees the cap shape.
  VbvRotateEncodeObservation over = beach_replay_obs();
  over.measured_window_bps = 3'100'000;
  const VbvRotateBeachEncode over_r =
      run_vbv_rotate_beach_encode(dry_inputs(), over);
  CHECK(over_r.ok());
  CHECK(!over_r.window_within_cap);
  CHECK(over_r.psnr_above_floor);
  CHECK(!over_r.held);
  CHECK(over_r.guarantees_window_cap);
  CHECK(any_contains(over_r.lines, "held=false"));
  // Exactly at the cap still holds (window <= cap).
  VbvRotateEncodeObservation at_cap = beach_replay_obs();
  at_cap.measured_window_bps = 3'000'000;
  const VbvRotateBeachEncode at_cap_r =
      run_vbv_rotate_beach_encode(dry_inputs(), at_cap);
  CHECK((at_cap_r.ok() && at_cap_r.window_within_cap &&
        at_cap_r.held));
  VbvRotateEncodeObservation blurry = beach_replay_obs();
  blurry.measured_psnr_db = 28.5;
  const VbvRotateBeachEncode blurry_r =
      run_vbv_rotate_beach_encode(dry_inputs(), blurry);
  CHECK((blurry_r.ok() && !blurry_r.psnr_above_floor &&
        !blurry_r.held && blurry_r.window_within_cap));
}

void test_m9_rotate_beach_refusals() {
  auto refused = [](const VbvRotateEncodeObservation& obs,
                    const char* needle) {
    const VbvRotateBeachEncode r =
        run_vbv_rotate_beach_encode(dry_inputs(), obs);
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
    auto obs = beach_replay_obs();
    obs.category = "camera_motion";
    refused(obs, "CATEGORY_MISMATCH:rotation_index=2:"
                 "selected=beach_v17");
  }
  {
    // tight_2p5m on the beach class refuses: the
    // peak rule falls back to default_2m.
    auto obs = beach_replay_obs();
    obs.bitrate_bps = 2'500'000;
    obs.maxrate_bps = 2'800'000;
    obs.bufsize_bits = 560'000;
    refused(obs, "PROFILE_MISMATCH:profile=default_2m");
    const VbvRotateBeachEncode r =
        run_vbv_rotate_beach_encode(dry_inputs(), obs);
    CHECK(contains(r.error, "peak_fallback=true"));
  }
  {
    // Downgrading guarantees refuses by name: bound
    // 3000000 == cap 3000000, written out.
    auto obs = beach_replay_obs();
    obs.guarantees_window_cap = false;
    refused(obs, "GUARANTEES_MUST_BE_TRUE");
    const VbvRotateBeachEncode r =
        run_vbv_rotate_beach_encode(dry_inputs(), obs);
    CHECK(contains(r.error, "vbv_bound_bps=3000000"));
    CHECK(contains(r.error, "window_cap_bps=3000000"));
  }
  {
    auto obs = beach_replay_obs();
    obs.frame_source = "beach_v17_derived_ppm_640x360";
    refused(obs, "FRAME_SOURCE_UNDISCLOSED");
  }
  {
    auto obs = beach_replay_obs();
    obs.frame_source =
        "beach_v17_derived_fresh_per_frame_rerender";
    refused(obs, "FRAME_SOURCE_FRESH_CLAIM");
  }
  {
    // No derived/synthetic disclosure at all: the
    // advance29 layer refuses, wrapped by name.
    auto obs = beach_replay_obs();
    obs.frame_source =
        "beach_pan_crop_ppm_not_fresh_per_frame_rerender";
    refused(obs, "ROTATE_REFUSED");
    const VbvRotateBeachEncode r =
        run_vbv_rotate_beach_encode(dry_inputs(), obs);
    CHECK(contains(r.error, "FRAME_SOURCE_UNDISCLOSED"));
  }
  {
    auto obs = beach_replay_obs();
    obs.real_encode = true;  // encoder stays replay
    refused(obs, "ENCODER_UNEXPECTED:real_encode=true");
  }
  {
    auto obs = beach_replay_obs();
    obs.encoder = "ffmpeg_libx264_strict_vbv";
    refused(obs, "ENCODER_UNEXPECTED:real_encode=false");
  }
  {
    auto wet = dry_input("wet");
    wet.dry_run = false;
    const VbvRotateBeachEncode r =
        run_vbv_rotate_beach_encode(
            {dry_input("dry-a"), wet}, beach_replay_obs());
    CHECK(!r.ok());
    CHECK(r.lines.empty());
    CHECK(contains(r.error, "ROTATE_REFUSED"));
    CHECK(contains(r.error, "DRY_BATCH_REFUSED"));
  }
}

// ---- M10 two-tamper audit JSON (multi-localized) ----
AvOffsetSvgBatchTwoTamperChain make_chain(
    const fs::path& dir) {
  AvOffsetSvgBatchTwoTamperConfig cfg;
  cfg.tamper_ids = {"drift_zero", "drift_plus300"};
  return run_av_offset_svg_batch_two_tamper_localization_chain(
      chain_items(), dir, cfg);
}

void test_m10_two_tamper_audit_json() {
  TempDir tmp("wf_adv31_two_tamper_audit");
  const AvOffsetSvgBatchTwoTamperChain chain =
      make_chain(tmp.dir);
  CHECK(chain.ok());
  if (!chain.ok())
    std::printf("chain error: %s\n", chain.error.c_str());
  const AvOffsetSvgBatchTwoTamperAuditJson audit =
      render_av_offset_svg_batch_two_tamper_audit_json(chain);
  CHECK(audit.ok());
  if (!audit.ok())
    std::printf("audit error: %s\n", audit.error.c_str());
  CHECK(audit.document_count == 5);
  CHECK(audit.localized.size() == 2);
  CHECK(audit.localized[0].id == "drift_plus300");
  CHECK(audit.localized[0].file == "drift_plus300.svg");
  CHECK(audit.localized[0].index_position == 0);
  CHECK(audit.localized[1].id == "drift_zero");
  CHECK(audit.localized[1].file == "drift_zero.svg");
  CHECK(audit.localized[1].index_position == 2);
  CHECK(audit.localized[0].tamper_offset ==
        chain.tamper_offsets[0]);
  CHECK(audit.localized[1].tamper_offset ==
        chain.tamper_offsets[1]);
  CHECK(audit.localized[0].tamper_offset > 0);
  CHECK(audit.mismatched == 2);
  CHECK(audit.unaffected == 3);
  CHECK((!audit.json.empty() && audit.json.back() == '\n'));
  std::printf("%s", audit.json.c_str());
  for (const std::string& line : audit.lines)
    std::printf("%s\n", line.c_str());
  // Fixed key order, top level and localized entries.
  const char* keys[] = {"\"schema\":",
                        "\"document_count\":",
                        "\"localized_count\":2",
                        "\"localized\":[{\"id\":",
                        "\"mismatched\":2",
                        "\"unaffected\":3",
                        "\"tamper_error\":",
                        "\"stages\":[",
                        "\"audit\":[",
                        "\"verify_hash\":",
                        "\"peak_bucket_index_rederived\":false",
                        "\"real_gpu\":\"NOT_VERIFIED\"}"};
  std::size_t at = 0;
  for (const char* key : keys) {
    const std::size_t found = audit.json.find(key, at);
    CHECK(found != std::string::npos);
    if (found != std::string::npos)
      at = found + std::string(key).size();
  }
  CHECK(contains(audit.json,
                 "\"schema\":\"wf.m10.svg_batch_tamper_"
                 "audit_multi.v1\""));
  CHECK(contains(audit.json,
                 "\"id\":\"drift_plus300\",\"file\":"
                 "\"drift_plus300.svg\""));
  CHECK(contains(audit.json, "\"index_position\":0,"
                             "\"tamper_offset\":"));
  CHECK(contains(audit.json, "\"index_position\":2,"
                             "\"tamper_offset\":"));
  CHECK(contains(audit.json, "\"match\":false"));
  CHECK(contains(audit.json, "\"match\":true"));
  CHECK(contains(audit.json,
                 "HASH_MISMATCH:drift_plus300"));
  CHECK(any_contains(audit.lines,
                     "TWO_TAMPER_AUDIT_JSON schema="));
  CHECK(any_contains(audit.lines,
                     "localized_ids=drift_plus300,"
                     "drift_zero"));
  CHECK(any_contains(audit.lines,
                     "localized_index_positions=0,2"));
  CHECK(any_contains(audit.lines,
                     "mismatched=2 unaffected=3"));
  // Re-render of the same chain: identical JSON +
  // hash. (A chain in another directory carries
  // that directory in its audit paths, so its JSON
  // bytes legitimately differ; localized ids /
  // positions / offsets must still agree.)
  const AvOffsetSvgBatchTwoTamperAuditJson again =
      render_av_offset_svg_batch_two_tamper_audit_json(chain);
  CHECK((again.ok() && again.json == audit.json &&
        again.hash == audit.hash));
  TempDir tmp2("wf_adv31_two_tamper_audit_b");
  const AvOffsetSvgBatchTwoTamperAuditJson other =
      render_av_offset_svg_batch_two_tamper_audit_json(
          make_chain(tmp2.dir));
  CHECK(other.ok());
  CHECK(other.localized.size() == 2);
  CHECK(other.localized[0].id == audit.localized[0].id);
  CHECK(other.localized[1].id == audit.localized[1].id);
  CHECK(other.localized[0].index_position ==
        audit.localized[0].index_position);
  CHECK(other.localized[0].tamper_offset ==
        audit.localized[0].tamper_offset);
  CHECK(other.mismatched == audit.mismatched);
}

void test_m10_two_tamper_audit_json_forgeries() {
  TempDir tmp("wf_adv31_two_tamper_audit_forge");
  const AvOffsetSvgBatchTwoTamperChain good =
      make_chain(tmp.dir);
  CHECK(good.ok());
  auto forged = [](const AvOffsetSvgBatchTwoTamperChain& c,
                   const char* needle) {
    const AvOffsetSvgBatchTwoTamperAuditJson a =
        render_av_offset_svg_batch_two_tamper_audit_json(c);
    CHECK(!a.ok());
    CHECK(a.json.empty());  // no half-finished audit
    CHECK(a.lines.empty());
    CHECK(a.localized.empty());
    CHECK(a.hash == 0);
    CHECK(contains(a.error, needle));
  };
  {
    auto c = good;
    c.audit[0].matches = true;  // localized row "matches"
    forged(c, "AUDIT_MATCH_FLAG_INCONSISTENT");
  }
  {
    auto c = good;
    c.audit[0].actual_hash = c.audit[0].expected_hash;
    c.audit[0].matches = true;
    forged(c, "LOCALIZED_ROW_MATCHES");
  }
  {
    auto c = good;
    c.audit[1].actual_hash ^= 1u;  // neighbour tampered
    c.audit[1].matches = false;
    forged(c, "NEIGHBOUR_MISMATCHED");
  }
  {
    auto c = good;
    c.localized_ids = {"drift_zero", "drift_zero"};
    c.mismatched_ids = c.localized_ids;
    forged(c, "LOCALIZED_ID_INVALID");
  }
  {
    auto c = good;
    c.localized_index_positions = {2, 0};  // not increasing
    forged(c, "LOCALIZED_POSITIONS_INVALID");
  }
  {
    auto c = good;
    c.localized_ids = {"drift_zero", "drift_plus300"};
    c.mismatched_ids = c.localized_ids;
    forged(c, "TAMPER_ERROR_UNEXPECTED");
  }
  {
    auto c = good;
    c.mismatched = 1;
    forged(c, "COUNTS_UNEXPECTED");
  }
  {
    auto c = good;
    c.tamper_offsets[1] = c.audit[2].expected_bytes;
    forged(c, "TAMPER_OFFSET_INVALID");
  }
  {
    auto c = good;
    c.stages.pop_back();
    forged(c, "STAGES_UNEXPECTED");
  }
  {
    auto c = good;
    c.reverified.hash ^= 1u;
    forged(c, "VERIFY_HASH_DRIFT");
  }
  {
    auto c = good;
    c.audit[3].expected_hash ^= 1u;  // vs index entry
    forged(c, "AUDIT_INDEX_ENTRY_MISMATCH");
  }
  {
    auto c = good;
    c.audit[4].id = c.audit[3].id;
    forged(c, "AUDIT_ID_DUPLICATE");
  }
  {
    AvOffsetSvgBatchTwoTamperChain refused_chain;
    refused_chain.error = "M10_SVG_BATCH_TWO_TAMPER_CHAIN_X";
    forged(refused_chain, "CHAIN_REFUSED");
  }
}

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

void test_aicl_nav_detail_merged() {
  const std::vector<AiclNavDetailMergedStepInput> steps =
      merged_steps();
  CHECK(steps.size() == 13);
  const AiclNavDetailMergedSequence seq =
      build_aicl_nav_detail_merged_sequence(steps);
  CHECK(seq.ok());
  if (!seq.ok())
    std::printf("aicl merged error: %s\n", seq.error.c_str());
  CHECK(seq.step_count == 13);
  CHECK(seq.nav_sequence.step_count == 13);
  CHECK(seq.nav_sequence.key_steps == 5);
  CHECK(seq.nav_sequence.refusal_steps == 5);
  CHECK(seq.nav_sequence.enter_toggles == 2);
  CHECK(seq.detail_steps == 5);
  CHECK(seq.detail_blocks == 7);
  CHECK(seq.max_expanded == 2);
  CHECK(!seq.ai_policy_widened);
  CHECK(!seq.a3_online_authorized);
  CHECK(seq.steps.size() == 13);
  for (const AiclNavDetailMergedStep& step : seq.steps) {
    CHECK(step.detail.ok());
    CHECK(!step.detail.ai_policy_widened);
    CHECK(step.detail_ids == step.nav_step.expanded_ids);
    CHECK(step.detail_lines.size() ==
          step.detail_ids.size());
    CHECK(contains(step.merged_text,
                   "[ERROR DETAIL EXPANSION] step="));
    CHECK(contains(step.merged_text,
                   "a3_online_authorized=false"));
    // Marker panel text merged verbatim at the head.
    CHECK(step.merged_text.rfind(
              step.nav_step.marker_text.text, 0) == 0);
    for (const std::string& line :
         split_lines(step.merged_text))
      CHECK(line.size() == 100);
    std::printf("=== merged step %s key=%s expanded=%zu "
                "===\n",
                step.label.c_str(), step.key.c_str(),
                step.detail_ids.size());
    std::printf("%s", step.merged_text.c_str());
  }
  // No expansion: explicit expanded=0 section, no
  // invented detail block.
  CHECK(seq.steps[0].detail_ids.empty());
  CHECK(contains(seq.steps[0].merged_text, "expanded=0"));
  CHECK(!contains(seq.steps[0].merged_text,
                  "ERROR DETAIL id="));
  // Enter-expand hud: one block, rollback kept v1.
  CHECK(seq.steps[6].detail_ids ==
        (std::vector<std::string>{"script:hud"}));
  CHECK(contains(seq.steps[6].merged_text,
                 "+-- ERROR DETAIL id=script:hud"));
  CHECK(contains(seq.steps[6].merged_text,
                 "rollback_state=ACTIVE_VERSION_KEPT"));
  CHECK(contains(seq.steps[6].merged_text,
                 "active_version=1"));
  CHECK(contains(seq.steps[6].merged_text, "E_PARSE"));
  CHECK(contains(seq.steps[6].detail_lines[0],
                 "AICL_PANEL_ERROR_DETAIL id=script:hud"));
  // Enter-expand game: two blocks in panel order.
  CHECK(seq.steps[9].detail_ids ==
        (std::vector<std::string>{"pkg:game", "script:hud"}));
  {
    const std::string& text = seq.steps[9].merged_text;
    const std::size_t game_at =
        text.find("ERROR DETAIL id=pkg:game");
    const std::size_t hud_at =
        text.find("ERROR DETAIL id=script:hud");
    CHECK(game_at != std::string::npos);
    CHECK(hud_at != std::string::npos);
    CHECK(game_at < hud_at);
  }
  CHECK(contains(seq.steps[9].merged_text,
                 "rollback_state=NOT_APPLICABLE"));
  // Healed poll prunes: detail section back to 0.
  CHECK(seq.steps[11].detail_ids.empty());
  CHECK(!contains(seq.steps[11].merged_text,
                  "ERROR DETAIL id="));
  // Whole-sequence merged text carries every step.
  CHECK(contains(seq.merged_text,
                 "=== step initial-healthy"));
  CHECK(contains(seq.merged_text,
                 "=== step enter-expand-game"));
  CHECK(contains(seq.merged_text,
                 "=== step enter-healthy-game"));
  for (const std::string& line : seq.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(seq.lines,
                     "NAV_DETAIL_MERGED_STEP "
                     "step=enter-expand-hud"));
  CHECK(any_contains(seq.lines, "detail_ids=script:hud"));
  CHECK(any_contains(seq.lines,
                     "detail_ids=pkg:game,script:hud"));
  CHECK(any_contains(seq.lines,
                     "NAV_DETAIL_MERGED_SEQUENCE steps=13"));
  CHECK(any_contains(seq.lines, "detail_blocks=7"));
  CHECK(any_contains(seq.lines,
                     "a3_online_authorized=false"));
  // Deterministic.
  const AiclNavDetailMergedSequence again =
      build_aicl_nav_detail_merged_sequence(steps);
  CHECK((again.ok() && again.hash == seq.hash &&
        again.merged_text == seq.merged_text &&
        again.lines == seq.lines));
}

void test_aicl_nav_detail_merged_refusals() {
  auto refused =
      [](const std::vector<AiclNavDetailMergedStepInput>&
             steps,
         const AiclNavDetailMergedSequenceConfig& cfg,
         const char* needle) {
        const AiclNavDetailMergedSequence seq =
            build_aicl_nav_detail_merged_sequence(steps, cfg);
        CHECK(!seq.ok());
        CHECK(seq.steps.empty());  // no partial sequence
        CHECK(seq.merged_text.empty());
        CHECK(seq.lines.empty());
        CHECK(seq.hash == 0);
        CHECK(contains(seq.error, needle));
        CHECK(!seq.ai_policy_widened);
        CHECK(!seq.a3_online_authorized);
      };
  const AiclNavDetailMergedSequenceConfig cfg;
  {
    // Expanded row without a detail input.
    auto steps = merged_steps();
    steps[9].detail_inputs.pop_back();
    refused(steps, cfg,
            "DETAIL_INPUT_MISSING:step=enter-expand-game");
  }
  {
    // Detail input for a collapsed row.
    auto steps = merged_steps();
    AiclPanelErrorDetailInput extra;
    extra.row_id = "script:hud";
    extra.rollback_state = "ACTIVE_VERSION_KEPT";
    extra.active_version = 1;
    steps[0].detail_inputs.push_back(extra);
    refused(steps, cfg,
            "DETAIL_INPUT_EXTRA:step=initial-healthy");
  }
  {
    auto steps = merged_steps();
    steps[6].detail_inputs.push_back(
        steps[6].detail_inputs[0]);
    refused(steps, cfg, "DETAIL_INPUT_DUPLICATE");
  }
  {
    auto steps = merged_steps();
    steps[6].expected_detail_ids = {"pkg:game"};
    refused(steps, cfg, "EXPECTED_DETAIL_MISMATCH");
  }
  {
    // Unknown rollback state: detail render refuses.
    auto steps = merged_steps();
    steps[6].detail_inputs[0].rollback_state = "MAYBE_KEPT";
    refused(steps, cfg, "DETAIL_RENDER_REFUSED");
    const AiclNavDetailMergedSequence seq =
        build_aicl_nav_detail_merged_sequence(steps, cfg);
    CHECK(contains(seq.error, "ROLLBACK_STATE_UNKNOWN"));
  }
  {
    // Rollback/version inconsistency refuses too.
    auto steps = merged_steps();
    steps[6].detail_inputs[0].active_version = 0;
    refused(steps, cfg, "ROLLBACK_VERSION_INCONSISTENT");
  }
  {
    // Nav-layer mismatch wraps by name.
    auto steps = merged_steps();
    steps[6].nav.expected_glyph_sequence = "[>]-[v]-[>]-";
    refused(steps, cfg, "NAV_SEQUENCE_REFUSED");
    const AiclNavDetailMergedSequence seq =
        build_aicl_nav_detail_merged_sequence(steps, cfg);
    CHECK(contains(seq.error, "GLYPH_SEQUENCE_MISMATCH"));
  }
  {
    AiclNavDetailMergedSequenceConfig widened;
    widened.ai_policy_widened = true;
    refused(merged_steps(), widened, "AI_POLICY_WIDENED");
  }
}

// ---- M11 stream merge + deterministic hash chain ----
void test_m11_progress_stream_hash_chain() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  const ImportBatchProgressReport reversed =
      make_stream_report(true);
  const ImportBatchProgressStreamHashChain r =
      render_import_batch_progress_stream_hash_chain(
          {serial, reversed}, {1, 4});
  CHECK(r.ok());
  if (!r.ok()) std::printf("m11 error: %s\n", r.error.c_str());
  CHECK(r.segments.size() == 5);
  const char* want_names[5] = {"genesis_canonical",
                               "deterministic_report",
                               "stream_counts",
                               "terminal_table",
                               "verdict_footer"};
  for (std::size_t i = 0; i < r.segments.size(); ++i) {
    CHECK(r.segments[i].name == want_names[i]);
    CHECK(!r.segments[i].payload.empty());
    CHECK(r.segments[i].hash != 0);
    if (i > 0)
      CHECK(r.segments[i].prev_hash ==
            r.segments[i - 1].hash);
  }
  CHECK(r.chain_hash == r.segments.back().hash);
  CHECK(r.hash == r.chain_hash);
  CHECK(r.canonical_equal);
  CHECK(r.canonical_hash != 0);
  CHECK(r.canonical_hash == r.stream.canonical_hash);
  CHECK(r.deterministic);
  CHECK(r.formal_assets_present == 0);
  CHECK(contains(r.segments[0].payload,
                 "canonical_equal=true"));
  CHECK(contains(r.segments[0].payload,
                 "formal_assets_present=0"));
  CHECK(contains(r.segments[2].payload, "workers=1"));
  CHECK(contains(r.segments[2].payload, "workers=4"));
  CHECK(contains(r.segments[2].payload,
                 "stream_counts_equal=true"));
  CHECK(contains(r.segments[3].payload, "item2:FAILED"));
  CHECK(contains(r.segments[3].payload, "item5:FAILED"));
  CHECK(contains(r.segments[4].payload,
                 "deterministic=true"));
  // Merged text: advance30 merge verbatim first,
  // chain section, formal footer last.
  CHECK(r.merged_text.rfind(r.stream.merged_text, 0) == 0);
  CHECK(contains(r.merged_text,
                 "[DETERMINISTIC HASH CHAIN] segments=5"));
  CHECK(contains(r.merged_text,
                 "segment=genesis_canonical"));
  CHECK(contains(r.merged_text, "segment=verdict_footer"));
  const std::vector<std::string> merged_lines =
      split_lines(r.merged_text);
  CHECK(!merged_lines.empty());
  CHECK(merged_lines.back().rfind(
            "formal_assets_present=0 ", 0) == 0);
  CHECK(contains(merged_lines.back(), "chain_hash="));
  CHECK(contains(merged_lines.back(),
                 "chain_verified=true"));
  CHECK(contains(merged_lines.back(),
                 "deterministic=true"));
  std::printf("%s", r.merged_text.c_str());
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(r.lines, "M11_HASH_CHAIN_SEGMENT "
                              "index=0 "
                              "name=genesis_canonical"));
  CHECK(any_contains(r.lines, "M11_HASH_CHAIN_VERIFIED "
                              "segments=5"));
  CHECK(any_contains(r.lines,
                     "M11_PROGRESS_STREAM_HASH_CHAIN "
                     "workers=1,4"));
  CHECK(any_contains(r.lines, "live_order_excluded=true"));
  // Verify round-trip.
  const ImportBatchHashChainVerification verified =
      verify_import_batch_hash_chain_segments(r.segments,
                                             r.chain_hash);
  CHECK((verified.ok() && verified.verified));
  CHECK(verified.segment_count == 5);
  CHECK(verified.chain_hash == r.chain_hash);
  // Double render: canonical + chain identical.
  const ImportBatchProgressStreamHashChain again =
      render_import_batch_progress_stream_hash_chain(
          {serial, reversed}, {1, 4});
  CHECK((again.ok() && again.chain_hash == r.chain_hash &&
        again.canonical_hash == r.canonical_hash &&
        again.lines == r.lines &&
        again.merged_text == r.merged_text));
  // Live order excluded: serial+serial chains the
  // same as serial+reversed (deterministic payloads).
  const ImportBatchProgressStreamHashChain live_free =
      render_import_batch_progress_stream_hash_chain(
          {serial, serial}, {1, 4});
  CHECK(live_free.ok());
  if (!live_free.ok())
    std::printf("m11 live-free error: %s\n",
                live_free.error.c_str());
  CHECK(live_free.chain_hash == r.chain_hash);
  CHECK(live_free.canonical_hash == r.canonical_hash);
  // Differing stream counts: deterministic=false
  // verdict, chain over actual payloads verifies.
  const ImportBatchProgressStreamHashChain diff =
      render_import_batch_progress_stream_hash_chain(
          {serial, make_stream_report(true, 0, true)},
          {1, 4});
  CHECK(diff.ok());
  if (!diff.ok())
    std::printf("m11 diff error: %s\n", diff.error.c_str());
  CHECK(!diff.deterministic);
  CHECK(diff.chain_hash != r.chain_hash);
  CHECK(contains(diff.segments[4].payload,
                 "deterministic=false"));
  CHECK(contains(diff.merged_text, "deterministic=false"));
  const ImportBatchHashChainVerification diff_verified =
      verify_import_batch_hash_chain_segments(
          diff.segments, diff.chain_hash);
  CHECK((diff_verified.ok() && diff_verified.verified));
}

void test_m11_hash_chain_tamper_refusals() {
  const ImportBatchProgressReport serial =
      make_stream_report();
  const ImportBatchProgressStreamHashChain r =
      render_import_batch_progress_stream_hash_chain(
          {serial, make_stream_report(true)}, {1, 4});
  CHECK(r.ok());
  auto tampered = [&r](
                      const std::vector<
                          ImportBatchHashChainSegment>& segs,
                      std::uint64_t expected,
                      const char* needle) {
    const ImportBatchHashChainVerification v =
        verify_import_batch_hash_chain_segments(segs,
                                               expected);
    CHECK(!v.ok());
    CHECK(!v.verified);
    CHECK(v.lines.empty());  // no half verdict
    CHECK(v.chain_hash == 0);
    CHECK(contains(v.error, needle));
  };
  {
    auto segs = r.segments;
    segs[2].payload += " forged=1";
    tampered(segs, r.chain_hash,
             "SEGMENT_HASH_MISMATCH:segment=2:"
             "name=stream_counts");
  }
  {
    auto segs = r.segments;
    segs[3].prev_hash ^= 1u;
    tampered(segs, r.chain_hash,
             "SEGMENT_PREV_MISMATCH:segment=3:"
             "name=terminal_table");
  }
  {
    auto segs = r.segments;
    segs[0].hash ^= 1u;
    tampered(segs, r.chain_hash,
             "SEGMENT_HASH_MISMATCH:segment=0");
  }
  {
    auto segs = r.segments;
    std::swap(segs[1], segs[2]);
    tampered(segs, r.chain_hash, "SEGMENT_NAME_MISMATCH");
  }
  {
    auto segs = r.segments;
    segs.pop_back();
    tampered(segs, r.chain_hash, "SEGMENT_COUNT:segments=4");
  }
  {
    auto segs = r.segments;
    segs[4].payload.clear();
    tampered(segs, r.chain_hash, "SEGMENT_PAYLOAD_INVALID");
  }
  tampered(r.segments, r.chain_hash ^ 1u,
           "FINAL_HASH_MISMATCH");
  tampered(r.segments, 0, "EXPECTED_HASH_MISSING");
  // Render-layer refusals wrap the advance30 gates.
  auto refused = [](const ImportBatchProgressStreamHashChain&
                        c,
                    const char* needle) {
    CHECK(!c.ok());
    CHECK(c.merged_text.empty());
    CHECK(c.lines.empty());
    CHECK(c.segments.empty());
    CHECK(c.chain_hash == 0);
    CHECK(contains(c.error, needle));
    CHECK(c.formal_assets_present == 0);
  };
  refused(render_import_batch_progress_stream_hash_chain(
              {serial, serial}, {1, 2}),
          "STREAM_REFUSED");
  refused(render_import_batch_progress_stream_hash_chain(
              {serial, make_stream_report(true, 1)}, {1, 4}),
          "FORMAL_ASSETS_PRESENT");
  {
    ImportBatchProgressReport forged = make_stream_report();
    ImportBatchProgressEvent dup = forged.events.front();
    dup.sequence =
        static_cast<std::int64_t>(forged.events.size()) + 1;
    forged.events.push_back(dup);
    forged.event_kind_counts["QUEUED"] = 9;
    refused(render_import_batch_progress_stream_hash_chain(
                {serial, forged}, {1, 4}),
            "STREAM_INVALID");
  }
}

}  // namespace

int main() {
  test_m9_rotate_beach();
  test_m9_rotate_beach_refusals();
  test_m10_two_tamper_audit_json();
  test_m10_two_tamper_audit_json_forgeries();
  test_aicl_nav_detail_merged();
  test_aicl_nav_detail_merged_refusals();
  test_m11_progress_stream_hash_chain();
  test_m11_hash_chain_tamper_refusals();
  std::printf(
      "advance31 checks=%d failures=%d "
      "formal_assets_present=0 a3_online_authorized=false "
      "real_gpu=NOT_VERIFIED\n",
      g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
