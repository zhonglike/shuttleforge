// M8-M11 advance twenty-fifth-cut tests (2026-12-26):
// M9 camera_motion category real-encode spot check
// (case pinned to camera_motion_tight / tight_2p5m,
// guarantees_window_cap=false asserted and never
// upgraded by a measured window within cap, legacy
// red 3031632 retained, frame-source label mandatory;
// observations here are labelled replays -- advance16
// same-frames tight numbers and this cut's measured
// derived-frame encode -- the REAL ffmpeg encode is
// tools/m9_camera_spotcheck_demo.cpp driven by the
// evidence run), M10 SVG batch index verify-failure
// recovery sequence (export -> verify_clean -> one
// hex digit of the named hash claim inside index.json
// flipped -> named HASH_MISMATCH refusal -> index
// restored byte-exact -> verify clean with identical
// hash; documents untouched; unknown tamper id
// refuses before any write), AICL error-detail Enter
// toggle model (Enter expand/collapse the focused
// error row, nav keys preserve the expanded set,
// healthy/no-focus/unseeded/unknown-key/missing-
// detail-input named refusals with state untouched,
// poll apply prunes healed rows by name,
// ai_policy_widened=false; real .aicl wiring is
// tools/aicl_panel_enter_toggle_demo.cpp), M11
// verdict+progress merged snapshot console fixed-
// width rendering (header + merged lines verbatim
// re-validated at width + formal_assets_present=0
// footer last line; nonzero formal at any layer /
// width mismatch / forged line count named refusals
// with no text; real std::thread batch is
// tools/m11_verdict_progress_console_demo.cpp).
// Self-contained main (single TU, no Catch). CPU
// software layer only; real GPU / hardware encode
// NOT_VERIFIED, carrier 0/4, template 0/7, READY NONE,
// formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance25.cpp -pthread -o /tmp/t25
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance25.h"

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
  std::size_t file_count() const {
    std::error_code ec;
    if (!fs::exists(dir, ec)) return 0;
    std::size_t n = 0;
    for (const auto& e : fs::directory_iterator(dir)) {
      (void)e;
      ++n;
    }
    return n;
  }
};

// ---- M9 camera spot check ----
void test_m9_camera_resolve_and_held() {
  const VbvRegressionSpotCheckCase resolved =
      resolve_vbv_regression_camera_spotcheck_case();
  CHECK(resolved.ok());
  CHECK(resolved.found);
  CHECK((resolved.dry.ok() && resolved.dry.passed));
  CHECK(resolved.case_result.id == "camera_motion_tight");
  CHECK(resolved.case_result.category == "camera_motion");
  CHECK(resolved.case_result.profile_name ==
        kVbvProfileTightName);
  // Tight caliber: measured window held on the source
  // content, guarantee flag stays false.
  CHECK(!resolved.case_result.guarantees_window_cap);
  CHECK(resolved.case_result.frames == 240);
  CHECK(resolved.case_result.window_cap_bps == 3'000'000);

  // Replay of the advance16 same-frames tight encode
  // (per-frame true re-render source): window 2829760,
  // PSNR 35.10, avg 2490862.
  const AutoEncodeObservation adv16{2'829'760, 35.10,
                                    2'490'862, 240, 640,
                                    360};
  const VbvCameraRealEncodeSpotCheck v =
      verify_vbv_regression_camera_real_encode_spotcheck(
          adv16,
          "advance25 test replay of advance16 camera "
          "tight encode");
  CHECK(v.ok());
  CHECK(v.held);
  CHECK(!v.guarantees_window_cap);
  CHECK(v.spotcheck.window_within_cap);
  CHECK(v.spotcheck.category == "camera_motion");
  CHECK(v.spotcheck.profile_name == kVbvProfileTightName);
  CHECK(v.spotcheck.psnr_verdict ==
        "WITHIN_EXPECTED_INTERVAL");
  CHECK(contains(v.spotcheck.vbv_validation_error,
                 "VBV_WINDOW_BOUND_EXCEEDS_CAP:bound=3360000"
                 ":cap=3000000"));
  CHECK(v.legacy_failure_window_bps == 3'031'632);
  CHECK(!v.legacy_held);
  CHECK(v.legacy_retained);
  CHECK(any_contains(v.lines, "M9_CAMERA_SPOTCHECK case="
                              "camera_motion_tight"));
  CHECK(any_contains(v.lines, "window_margin_bps=170240"));
  CHECK(any_contains(v.lines, "guarantees_window_cap=false"));
  CHECK(any_contains(v.lines, "legacy_held=false"));
  CHECK(any_contains(v.lines, "legacy_retained=true"));
  CHECK(any_contains(v.lines, "hardware_encode=NOT_VERIFIED"));
  CHECK(any_contains(v.lines, "not a guarantee"));
  for (const std::string& line : v.lines)
    std::printf("%s\n", line.c_str());

  // Replay of this cut's measured encode: decoded
  // advance13 camera mp4 frames (derived, disclosed --
  // NOT a fresh per-frame re-render, NOT the advance16
  // frames) re-encoded at tight_2p5m. Window 2914808
  // (margin only 85192), PSNR 43.20 vs the decoded
  // derived frames (above the interval anchored to
  // original re-render content), avg 2504486.
  const AutoEncodeObservation adv25{2'914'808, 43.20,
                                    2'504'486, 240, 640,
                                    360};
  const VbvCameraRealEncodeSpotCheck d =
      verify_vbv_regression_camera_real_encode_spotcheck(
          adv25,
          "derived frames decoded from advance13 camera "
          "mp4, not per-frame re-render");
  CHECK(d.ok());
  CHECK(d.held);
  CHECK(!d.guarantees_window_cap);
  CHECK(d.spotcheck.window_within_cap);
  CHECK(d.spotcheck.psnr_verdict ==
        "ABOVE_EXPECTED_INTERVAL");
  CHECK(any_contains(d.lines, "window_margin_bps=85192"));
  CHECK(any_contains(
      d.lines,
      "frame_source=\"derived frames decoded from "
      "advance13 camera mp4, not per-frame re-render\""));
  CHECK(d.hash != v.hash);
  const VbvCameraRealEncodeSpotCheck d2 =
      verify_vbv_regression_camera_real_encode_spotcheck(
          adv25,
          "derived frames decoded from advance13 camera "
          "mp4, not per-frame re-render");
  CHECK((d2.ok() && d2.hash == d.hash && d2.lines == d.lines));
}

void test_m9_camera_verdicts_and_refusals() {
  const char* label = "advance25 test observation";
  const AutoEncodeObservation base{2'914'808, 43.20,
                                   2'504'486, 240, 640, 360};
  // Over-cap window (the legacy shape itself): verdict
  // held=false with lines, never softened.
  AutoEncodeObservation over = base;
  over.measured_worst_window_bps = 3'031'632;
  const VbvCameraRealEncodeSpotCheck over_v =
      verify_vbv_regression_camera_real_encode_spotcheck(
          over, label);
  CHECK(over_v.ok());
  CHECK(!over_v.held);
  CHECK(!over_v.spotcheck.window_within_cap);
  CHECK(!over_v.lines.empty());
  CHECK(any_contains(over_v.lines,
                     "window_margin_bps=-31632"));
  CHECK(any_contains(over_v.lines,
                     "MEASURED_OVER_CAP"));
  // PSNR below the expected interval: held=false even
  // with the window inside the cap.
  AutoEncodeObservation low = base;
  low.measured_psnr_db = 30.0;
  const VbvCameraRealEncodeSpotCheck low_v =
      verify_vbv_regression_camera_real_encode_spotcheck(
          low, label);
  CHECK(low_v.ok());
  CHECK(!low_v.held);
  CHECK(low_v.spotcheck.window_within_cap);
  CHECK(low_v.spotcheck.psnr_verdict ==
        "BELOW_EXPECTED_INTERVAL");
  // Named refusals, no lines.
  AutoEncodeObservation bad = base;
  bad.frames = 239;
  const VbvCameraRealEncodeSpotCheck frames_v =
      verify_vbv_regression_camera_real_encode_spotcheck(
          bad, label);
  CHECK((!frames_v.ok() && frames_v.lines.empty()));
  CHECK(contains(frames_v.error, "M9_CAMERA_SPOTCHECK_"
                                 "REFUSED:"));
  CHECK(contains(frames_v.error, "FRAME_COUNT_MISMATCH"));
  bad = base;
  bad.measured_worst_window_bps = 0;
  CHECK(contains(
      verify_vbv_regression_camera_real_encode_spotcheck(
          bad, label)
          .error,
      "WINDOW_INVALID:0"));
  CHECK(contains(
      verify_vbv_regression_camera_real_encode_spotcheck(
          base, "")
          .error,
      "FRAME_SOURCE_EMPTY"));
  CHECK(contains(
      verify_vbv_regression_camera_real_encode_spotcheck(
          base, "bad\tlabel")
          .error,
      "FRAME_SOURCE_CONTROL_CHAR"));
}

// ---- M10 index recovery sequence ----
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
  base.title = std::string("index recovery batch ") + id;
  AvOffsetSvgBatchItem item;
  item.id = id;
  item.file_name = std::string(id) + ".svg";
  item.document = build_full_film_multitrack_peak_annotated_svg(
      doc_65s(), cfg, 260, base, label);
  return item;
}
std::vector<AvOffsetSvgBatchItem> make_batch_items() {
  return {make_item("drift_plus300", 300.0, "peak-plus300"),
          make_item("drift_minus200", -200.0, "peak-minus200"),
          make_item("drift_zero", 0.0, "peak-zero")};
}

void test_m10_index_recovery_sequence() {
  TempDir tmp("wf_adv25_svg_index_recovery");
  AvOffsetSvgBatchIndexRecoveryConfig cfg;
  cfg.tamper_id = "drift_minus200";
  const AvOffsetSvgBatchIndexRecoverySequence seq =
      run_av_offset_svg_batch_index_verify_recovery_sequence(
          make_batch_items(), tmp.dir, cfg);
  CHECK(seq.ok());
  CHECK(seq.exported.ok());
  CHECK(seq.clean.ok());
  CHECK(seq.restored.ok());
  CHECK(seq.clean.documents.size() == 3);
  CHECK(seq.clean.total_bytes == seq.exported.total_bytes);
  CHECK(seq.restored.hash == seq.clean.hash);
  CHECK(seq.tampered_id == "drift_minus200");
  CHECK(seq.index_file == "index.json");
  CHECK(contains(seq.tamper_error,
                 "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:"
                 "drift_minus200"));
  const std::vector<std::string> want_stages = {
      "export",       "verify_clean", "index_tamper",
      "verify_refused", "index_restore", "verify_restored"};
  CHECK(seq.stages == want_stages);
  CHECK(seq.lines.size() == 5);
  for (const std::string& line : seq.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(seq.lines,
                     "M10_SVG_BATCH_INDEX_RECOVERY_EXPORT"));
  CHECK(any_contains(seq.lines, "VERIFY_CLEAN"));
  CHECK(any_contains(seq.lines, "TAMPER_REFUSED"));
  CHECK(any_contains(seq.lines,
                     "index_bytes_same_size=true"));
  CHECK(any_contains(seq.lines, "documents_untouched=true"));
  CHECK(any_contains(seq.lines, "RESTORED"));
  CHECK(any_contains(seq.lines,
                     "index_bytes_match_export=true"));
  CHECK(any_contains(
      seq.lines,
      "stages=export,verify_clean,index_tamper,"
      "verify_refused,index_restore,verify_restored"));
  CHECK(any_contains(seq.lines,
                     "peak_bucket_index_rederived=false"));
  CHECK(any_contains(seq.lines, "real_gpu=NOT_VERIFIED"));
  // Index on disk is back to the exact exported bytes;
  // the restored batch verifies clean standalone.
  CHECK(tmp.file_count() == 4);
  std::ifstream index_in(tmp.dir / "index.json",
                         std::ios::binary);
  std::stringstream ss;
  ss << index_in.rdbuf();
  CHECK(ss.str() == seq.exported.index_json);
  const AvOffsetSvgBatchVerification standalone =
      verify_av_offset_svg_batch(tmp.dir);
  CHECK(standalone.ok());
  CHECK(standalone.hash == seq.clean.hash);
  // Second sequence into the same directory: export
  // refuses by name, nothing clobbered, batch intact.
  const AvOffsetSvgBatchIndexRecoverySequence again =
      run_av_offset_svg_batch_index_verify_recovery_sequence(
          make_batch_items(), tmp.dir, cfg);
  CHECK((!again.ok() && again.lines.empty()));
  CHECK(contains(again.error, "EXPORT_REFUSED"));
  CHECK(contains(again.error, "TARGET_EXISTS"));
  CHECK(again.stages.empty());
  CHECK(verify_av_offset_svg_batch(tmp.dir).ok());
}

void test_m10_index_recovery_refusals() {
  // Unknown tamper id: refusal before any write.
  TempDir tmp("wf_adv25_svg_index_recovery_unknown");
  AvOffsetSvgBatchIndexRecoveryConfig cfg;
  cfg.tamper_id = "drift_nope";
  const AvOffsetSvgBatchIndexRecoverySequence seq =
      run_av_offset_svg_batch_index_verify_recovery_sequence(
          make_batch_items(), tmp.dir, cfg);
  CHECK((!seq.ok() && seq.lines.empty()));
  CHECK(contains(seq.error, "TAMPER_ID_UNKNOWN:drift_nope"));
  CHECK(contains(seq.error,
                 "known=drift_plus300,drift_minus200,"
                 "drift_zero"));
  CHECK(seq.stages.empty());
  CHECK(tmp.file_count() == 0);
  CHECK(!fs::exists(tmp.dir));
  // Index name disagreement between export and verify.
  cfg.tamper_id = "drift_zero";
  cfg.verify_cfg.index_file_name = "other.json";
  const AvOffsetSvgBatchIndexRecoverySequence mismatch =
      run_av_offset_svg_batch_index_verify_recovery_sequence(
          make_batch_items(), tmp.dir, cfg);
  CHECK(!mismatch.ok());
  CHECK(contains(mismatch.error, "INDEX_NAME_MISMATCH"));
  CHECK(tmp.file_count() == 0);
  // Single-document sequence holds end to end, tamper
  // on the only entry.
  TempDir single("wf_adv25_svg_index_recovery_single");
  AvOffsetSvgBatchIndexRecoveryConfig one_cfg;
  one_cfg.tamper_id = "drift_plus300";
  const AvOffsetSvgBatchIndexRecoverySequence one =
      run_av_offset_svg_batch_index_verify_recovery_sequence(
          {make_item("drift_plus300", 300.0, "peak-plus300")},
          single.dir, one_cfg);
  CHECK(one.ok());
  CHECK(one.clean.documents.size() == 1);
  CHECK(one.restored.hash == one.clean.hash);
  CHECK(contains(one.tamper_error,
                 "HASH_MISMATCH:drift_plus300"));
  CHECK(one.stages.size() == 6);
  CHECK(single.file_count() == 2);
}

// ---- AICL Enter toggle model ----
std::vector<AiclPanelRow> detail_rows() {
  std::vector<AiclPanelRow> rows;
  AiclPanelRow core;
  core.id = "pkg:core-lib";
  core.kind = AiclPanelRowKind::Package;
  core.title = "core-lib";
  core.status = "ALL_LOADED";
  core.status_class = AiclPanelStatusClass::Ok;
  core.detail = "loaded=2/2 failed=0 skipped=0 rolled_back=0";
  rows.push_back(core);
  AiclPanelRow game;
  game.id = "pkg:game";
  game.kind = AiclPanelRowKind::Package;
  game.title = "game";
  game.status = "PARTIAL";
  game.status_class = AiclPanelStatusClass::Warn;
  game.detail = "loaded=1/2 failed=1 skipped=0 rolled_back=1";
  game.error = "hud.aicl:2:5 E_PARSE declaration needs a name";
  game.jump = aicl_parse_error_jump(game.error);
  rows.push_back(game);
  AiclPanelRow hud;
  hud.id = "script:hud";
  hud.kind = AiclPanelRowKind::Script;
  hud.title = "hud";
  hud.status = "AICL_HOT_RELOAD_ROLLED_BACK";
  hud.status_class = AiclPanelStatusClass::Warn;
  hud.detail = "/tmp/wf/hud.aicl v1 active";
  hud.error =
      "AICL_HOT_RELOAD_ROLLED_BACK: E_PARSE declaration "
      "needs a name";
  hud.jump = aicl_parse_error_jump(hud.error, "/tmp/wf/hud.aicl");
  rows.push_back(hud);
  return rows;
}
std::vector<AiclPanelErrorDetailInput> detail_inputs() {
  return {{"script:hud", "ACTIVE_VERSION_KEPT", 1,
           "/tmp/wf/hud.aicl"},
          {"pkg:game", "NOT_APPLICABLE", -1, ""}};
}

void test_aicl_enter_toggle() {
  const std::vector<AiclPanelRow> rows = detail_rows();
  AiclPanelErrorDetailToggle toggle;
  // Enter before seeding refuses by name.
  const AiclPanelEnterToggleResult unseeded =
      toggle.handle_key_name("Enter");
  CHECK(!unseeded.ok());
  CHECK(contains(unseeded.error, "NOT_SEEDED:Enter"));
  CHECK(!unseeded.ai_policy_widened);
  const AiclPanelEnterToggleResult seeded = toggle.reset(
      rows, "script:hud", "script:hud", 2, detail_inputs());
  CHECK(seeded.ok());
  CHECK(seeded.action == "SEEDED");
  CHECK(toggle.seeded());
  CHECK(toggle.focused_id() == "script:hud");
  CHECK(toggle.expanded_ids().empty());

  // Enter expands the focused error row; focus and
  // selection do not move.
  const AiclPanelEnterToggleResult expanded =
      toggle.handle_key_name("Enter");
  CHECK(expanded.ok());
  CHECK(expanded.action == "EXPANDED");
  CHECK(expanded.row_id == "script:hud");
  CHECK(expanded.focused_before == "script:hud");
  CHECK(expanded.focused_after == "script:hud");
  CHECK(expanded.selected_id == "script:hud");
  CHECK(expanded.expanded_ids ==
        std::vector<std::string>{"script:hud"});
  CHECK(!expanded.ai_policy_widened);
  CHECK(any_contains(expanded.events,
                     "ENTER_EXPAND:script:hud"));
  const AiclPanelExpandedCursorText snap = toggle.render();
  CHECK(snap.ok());
  CHECK(snap.expanded_count == 1);
  CHECK(contains(snap.text, "ERROR DETAIL id=script:hud"));
  CHECK(contains(snap.text, "error_code=E_PARSE"));
  CHECK(contains(snap.text,
                 "rollback_state=ACTIVE_VERSION_KEPT"));
  CHECK(contains(snap.text, "expanded=1"));
  CHECK(!snap.ai_policy_widened);
  for (const std::string& line : split_lines(snap.text))
    CHECK(line.size() == 100);
  std::printf("AICL_ENTER_EXPANDED_BEGIN\n%s"
              "AICL_ENTER_EXPANDED_END\n",
              snap.text.c_str());

  // Enter again collapses; a third Enter re-expands.
  const AiclPanelEnterToggleResult collapsed =
      toggle.handle_key_name("Enter");
  CHECK(collapsed.ok());
  CHECK(collapsed.action == "COLLAPSED");
  CHECK(collapsed.expanded_ids.empty());
  CHECK(toggle.render().expanded_count == 0);
  CHECK(toggle.handle_key_name("Enter").action == "EXPANDED");

  // Nav keys move focus, expanded set preserved.
  const AiclPanelEnterToggleResult up =
      toggle.handle_key_name("ArrowUp");
  CHECK(up.ok());
  CHECK(up.action == "FOCUS_MOVED");
  CHECK(up.focused_after == "pkg:game");
  CHECK(up.expanded_ids ==
        std::vector<std::string>{"script:hud"});
  // Enter on pkg:game: expanded ids come back in
  // panel order regardless of toggle order.
  const AiclPanelEnterToggleResult both =
      toggle.handle_key_name("Enter");
  CHECK((both.ok() && both.action == "EXPANDED"));
  CHECK(both.expanded_ids ==
        (std::vector<std::string>{"pkg:game", "script:hud"}));
  const AiclPanelExpandedCursorText snap2 = toggle.render();
  CHECK((snap2.ok() && snap2.expanded_count == 2));
  CHECK(snap2.detail_lines.size() == 2);
  CHECK(contains(snap2.detail_lines[0], "id=pkg:game"));
  CHECK(contains(snap2.detail_lines[1], "id=script:hud"));

  // Healthy row: Enter refuses by name, state intact.
  CHECK(toggle.handle_key_name("ArrowUp").focused_after ==
        "pkg:core-lib");
  const AiclPanelEnterToggleResult healthy =
      toggle.handle_key_name("Enter");
  CHECK(!healthy.ok());
  CHECK(healthy.action == "NONE");
  CHECK(contains(healthy.error,
                 "EXPAND_HEALTHY_ROW:pkg:core-lib"));
  CHECK(healthy.expanded_ids.size() == 2);
  CHECK(toggle.is_expanded("pkg:game"));
  CHECK(toggle.is_expanded("script:hud"));
  // Unknown key refuses, naming the known set.
  const AiclPanelEnterToggleResult unknown =
      toggle.handle_key_name("Tab");
  CHECK(!unknown.ok());
  CHECK(contains(unknown.error, "UNKNOWN_KEY:Tab"));
  CHECK(contains(unknown.error, "known=Enter,ArrowUp"));
  CHECK(toggle.focused_id() == "pkg:core-lib");
  // NextError from the healthy row lands on pkg:game.
  const AiclPanelEnterToggleResult next =
      toggle.handle_key_name("NextError");
  CHECK(next.ok());
  CHECK(next.focused_after == "pkg:game");
  CHECK(next.expanded_ids.size() == 2);
}

void test_aicl_enter_toggle_refusals_and_poll() {
  const std::vector<AiclPanelRow> rows = detail_rows();
  // No focus: Enter refuses, nothing expands.
  AiclPanelErrorDetailToggle no_focus;
  CHECK(no_focus.reset(rows, "", "", 2, detail_inputs()).ok());
  const AiclPanelEnterToggleResult nf =
      no_focus.handle_key_name("Enter");
  CHECK(!nf.ok());
  CHECK(contains(nf.error, "NO_FOCUS:Enter"));
  CHECK(no_focus.expanded_ids().empty());
  // ArrowDown enters at the first row (advance20 rule).
  CHECK(no_focus.handle_key_name("ArrowDown").focused_after ==
        "pkg:core-lib");

  // Error row without a registered detail input: Enter
  // refuses instead of inventing rollback state; after
  // registering, Enter expands; removing the input
  // prunes the expansion by name.
  AiclPanelErrorDetailToggle bare;
  CHECK(bare.reset(rows, "script:hud", "script:hud", 2).ok());
  const AiclPanelEnterToggleResult missing =
      bare.handle_key_name("Enter");
  CHECK(!missing.ok());
  CHECK(contains(missing.error,
                 "DETAIL_INPUT_MISSING:script:hud"));
  CHECK(bare.expanded_ids().empty());
  CHECK(bare.update_detail_inputs(detail_inputs()).ok());
  CHECK(bare.handle_key_name("Enter").action == "EXPANDED");
  const AiclPanelEnterToggleResult pruned =
      bare.update_detail_inputs(
          {{"pkg:game", "NOT_APPLICABLE", -1, ""}});
  CHECK(pruned.ok());
  CHECK(pruned.action == "DETAIL_INPUTS_UPDATED");
  CHECK(pruned.expanded_ids.empty());
  CHECK(any_contains(pruned.events,
                     "ENTER_TOGGLE_PRUNED:script:hud"));
  CHECK(any_contains(pruned.events,
                     "detail_input_missing"));
  // Duplicate / unknown detail inputs refuse, previous
  // inputs stay (Enter still missing for hud).
  CHECK(contains(bare.update_detail_inputs(
                         {{"pkg:game", "NOT_APPLICABLE", -1,
                           ""},
                          {"pkg:game", "NOT_APPLICABLE", -1,
                           ""}})
                     .error,
                 "DETAIL_INPUT_DUPLICATE:pkg:game"));
  CHECK(contains(bare.update_detail_inputs(
                         {{"pkg:nope", "NOT_APPLICABLE", -1,
                           ""}})
                     .error,
                 "DETAIL_INPUT_ROW_UNKNOWN:pkg:nope"));

  // Poll apply: hud heals (v2), its expansion is
  // pruned by name, pkg:game stays expanded, focus
  // survives on script:hud.
  AiclPanelErrorDetailToggle toggle;
  AiclPanelPollDiffer differ;
  CHECK(differ.poll(rows).ok());
  CHECK(toggle.reset(rows, "script:hud", "script:hud", 2,
                     detail_inputs())
            .ok());
  CHECK(toggle.handle_key_name("Enter").action == "EXPANDED");
  CHECK(toggle.handle_key_name("ArrowUp").focused_after ==
        "pkg:game");
  CHECK(toggle.handle_key_name("Enter").action == "EXPANDED");
  CHECK(toggle.handle_key_name("ArrowDown").focused_after ==
        "script:hud");
  std::vector<AiclPanelRow> healed = rows;
  healed[2].status = "AICL_HOT_RELOAD_OK";
  healed[2].status_class = AiclPanelStatusClass::Ok;
  healed[2].detail = "/tmp/wf/hud.aicl v2 active";
  healed[2].error.clear();
  healed[2].jump = AiclErrorJump{};
  const AiclPanelPollDiff diff = differ.poll(healed);
  CHECK(diff.ok());
  const AiclPanelEnterToggleResult applied = toggle.apply(
      diff, healed,
      {{"pkg:game", "NOT_APPLICABLE", -1, ""}});
  CHECK(applied.ok());
  CHECK(applied.action == "POLL_APPLIED");
  CHECK(applied.focused_after == "script:hud");
  CHECK(applied.expanded_ids ==
        std::vector<std::string>{"pkg:game"});
  CHECK(any_contains(applied.events,
                     "ENTER_TOGGLE_PRUNED:script:hud"));
  CHECK(any_contains(applied.events, "row_healed"));
  CHECK(!applied.ai_policy_widened);
  // Enter on the healed hud row now refuses as healthy.
  const AiclPanelEnterToggleResult healthy =
      toggle.handle_key_name("Enter");
  CHECK(!healthy.ok());
  CHECK(contains(healthy.error,
                 "EXPAND_HEALTHY_ROW:script:hud"));
  const AiclPanelExpandedCursorText snap = toggle.render();
  CHECK((snap.ok() && snap.expanded_count == 1));
  CHECK(contains(snap.text, "ERROR DETAIL id=pkg:game"));
  CHECK(!contains(snap.text, "ERROR DETAIL id=script:hud"));
}

// ---- M11 merged console rendering ----
ImportBatchProgressReport make_report(bool item0_failed = false,
                                      int formal = 0) {
  ImportBatchProgressReport report;
  report.formal_assets_present = formal;
  std::int64_t seq = 0;
  std::int64_t done = 0;
  std::int64_t failed = 0;
  for (int i = 0; i < 8; ++i) {
    const std::string id = "item" + std::to_string(i);
    const bool is_failed =
        i == 2 || i == 5 || (item0_failed && i == 0);
    report.terminal_by_item.emplace_back(
        id, is_failed ? "FAILED" : "DONE");
    ImportBatchProgressEvent q;
    q.sequence = i + 1;
    q.item_id = id;
    q.kind = ImportBatchProgressKind::Queued;
    q.schedule_index = i;
    q.completed = -1;
    q.total = 8;
    q.fraction = -1.0;
    q.detail = "priority=" + std::to_string(100 - i);
    report.events.push_back(q);
  }
  seq = 8;
  for (int i = 0; i < 8; ++i) {
    const std::string id = "item" + std::to_string(i);
    const bool is_failed =
        i == 2 || i == 5 || (item0_failed && i == 0);
    if (is_failed)
      ++failed;
    else
      ++done;
    ImportBatchProgressEvent e;
    e.sequence = ++seq;
    e.item_id = id;
    e.kind = is_failed ? ImportBatchProgressKind::Failed
                       : ImportBatchProgressKind::Done;
    e.schedule_index = i;
    e.completed = i + 1;
    e.total = 8;
    e.fraction = static_cast<double>(i + 1) / 8.0;
    e.detail = is_failed ? "toy failure " + id : "ok";
    report.events.push_back(e);
  }
  report.event_kind_counts["QUEUED"] = 8;
  report.event_kind_counts["DONE"] = done;
  report.event_kind_counts["FAILED"] = failed;
  return report;
}

void test_m11_merged_console() {
  const ImportBatchProgressReport serial = make_report();
  const ImportBatchVerdictProgressMerged merged =
      render_import_batch_verdict_progress_merged(
          {serial, serial}, {1, 4});
  CHECK(merged.ok());
  const ImportBatchVerdictProgressConsoleText console =
      render_import_batch_verdict_progress_console(merged);
  CHECK(console.ok());
  CHECK(console.deterministic);
  CHECK(!console.snapshot_partial);
  CHECK(console.run_count == 2);
  CHECK(console.width == 100);
  CHECK(console.formal_assets_present == 0);
  // Header + separator + merged + separator + footer.
  CHECK(console.line_count == merged.line_count + 4);
  const std::vector<std::string> lines =
      split_lines(console.text);
  CHECK(static_cast<std::int64_t>(lines.size()) ==
        console.line_count);
  for (const std::string& line : lines)
    CHECK(line.size() == 100);
  CHECK(contains(lines.front(), "M11 VERDICT+PROGRESS "
                                "CONSOLE runs=2"));
  CHECK(contains(lines.front(), "deterministic=true"));
  // Footer is the last line and carries the formal
  // count verbatim.
  CHECK(lines.back().rfind("formal_assets_present=0 ", 0) ==
        0);
  CHECK(contains(lines.back(), "deterministic=true"));
  CHECK(contains(lines.back(),
                 "live_order_excluded_from_verdict=true"));
  // Merged lines ride verbatim between the separators.
  CHECK(contains(console.text,
                 "M11 VERDICT+PROGRESS MERGED SNAPSHOT"));
  CHECK(contains(console.text,
                 "VERDICT deterministic=true workers=1,4"));
  CHECK(contains(console.text, "RUN 1 workers=4 PROGRESS"));
  CHECK(contains(console.text, "DONE=6"));
  CHECK(contains(console.text, "FAILED=2"));
  CHECK(console.lines.size() == 1);
  CHECK(any_contains(console.lines,
                     "M11_VERDICT_PROGRESS_CONSOLE runs=2"));
  CHECK(any_contains(console.lines,
                     "formal_assets_present=0"));
  std::printf("M11_CONSOLE_BEGIN\n%sM11_CONSOLE_END\n",
              console.text.c_str());
  const ImportBatchVerdictProgressConsoleText again =
      render_import_batch_verdict_progress_console(merged);
  CHECK((again.ok() && again.hash == console.hash &&
        again.text == console.text));

  // Reports overload: merge + console in one call,
  // partial checkpoint snapshot labelled partial.
  ImportBatchVerdictProgressMergedConfig partial_cfg;
  partial_cfg.snapshot_event_count = 8;
  const ImportBatchVerdictProgressConsoleText partial =
      render_import_batch_verdict_progress_console(
          {serial, serial}, {1, 4}, partial_cfg);
  CHECK(partial.ok());
  CHECK(partial.snapshot_partial);
  CHECK(partial.deterministic);
  CHECK(contains(partial.text, "snapshot_partial=true"));
  CHECK(contains(partial.text, "PARTIAL events=8/16"));
  CHECK(split_lines(partial.text).back().rfind(
            "formal_assets_present=0 ", 0) == 0);

  // Differing run: console renders deterministic=
  // false, footer included, never softened.
  const ImportBatchProgressReport mutated = make_report(true);
  const ImportBatchVerdictProgressConsoleText diff =
      render_import_batch_verdict_progress_console(
          {serial, mutated}, {1, 4},
          ImportBatchVerdictProgressMergedConfig{});
  CHECK(diff.ok());
  CHECK(!diff.deterministic);
  CHECK(contains(diff.text, "VERDICT deterministic=false"));
  CHECK(contains(split_lines(diff.text).back(),
                 "deterministic=false"));

  // Narrow-but-valid width end to end.
  ImportBatchVerdictProgressMergedConfig narrow_cfg;
  narrow_cfg.width = 64;
  ImportBatchVerdictProgressConsoleConfig narrow_console;
  narrow_console.width = 64;
  const ImportBatchVerdictProgressConsoleText narrow =
      render_import_batch_verdict_progress_console(
          {serial, serial}, {1, 4}, narrow_cfg,
          narrow_console);
  CHECK(narrow.ok());
  for (const std::string& line : split_lines(narrow.text))
    CHECK(line.size() == 64);
  CHECK(split_lines(narrow.text).back().rfind(
            "formal_assets_present=0", 0) == 0);
}

void test_m11_merged_console_refusals() {
  const ImportBatchProgressReport serial = make_report();
  const ImportBatchVerdictProgressMerged merged =
      render_import_batch_verdict_progress_merged(
          {serial, serial}, {1, 4});
  CHECK(merged.ok());
  // Nonzero formal at the merged layer: named refusal,
  // no text.
  ImportBatchVerdictProgressMerged forged = merged;
  forged.formal_assets_present = 1;
  const ImportBatchVerdictProgressConsoleText formal_r =
      render_import_batch_verdict_progress_console(forged);
  CHECK((!formal_r.ok() && formal_r.text.empty()));
  CHECK(formal_r.lines.empty());
  CHECK(contains(formal_r.error,
                 "FORMAL_ASSETS_PRESENT:merged=1:expected=0"));
  // Nonzero formal in a progress snapshot layer.
  forged = merged;
  forged.progress_snapshots[1].formal_assets_present = 2;
  CHECK(contains(
      render_import_batch_verdict_progress_console(forged)
          .error,
      "FORMAL_ASSETS_PRESENT:progress_run=1=2:expected=0"));
  // Nonzero formal in the verdict console layer.
  forged = merged;
  forged.verdict_render.console.formal_assets_present = 3;
  CHECK(contains(
      render_import_batch_verdict_progress_console(forged)
          .error,
      "FORMAL_ASSETS_PRESENT:verdict_console=3:expected=0"));
  // Reports overload: a formal report is refused by
  // the advance24 merge gate, named through here.
  const ImportBatchProgressReport formal = make_report(false, 1);
  const ImportBatchVerdictProgressConsoleText formal_rep =
      render_import_batch_verdict_progress_console(
          {serial, formal}, {1, 4},
          ImportBatchVerdictProgressMergedConfig{});
  CHECK((!formal_rep.ok() && formal_rep.text.empty()));
  CHECK(contains(formal_rep.error, "MERGED_REFUSED"));
  CHECK(contains(formal_rep.error, "FORMAL_ASSETS_PRESENT"));
  // Width disagreement refuses instead of truncating.
  ImportBatchVerdictProgressConsoleConfig cfg;
  cfg.width = 64;
  const ImportBatchVerdictProgressConsoleText width_r =
      render_import_batch_verdict_progress_console(merged,
                                                   cfg);
  CHECK((!width_r.ok() && width_r.text.empty()));
  CHECK(contains(width_r.error,
                 "WIDTH_MISMATCH:console=64"));
  CHECK(contains(width_r.error, "merged_width=100"));
  cfg.width = 63;
  CHECK(contains(
      render_import_batch_verdict_progress_console(merged, cfg)
          .error,
      "WIDTH_INVALID:63"));
  // Forged merged error / line count refuse by name.
  forged = merged;
  forged.error = "FORGED";
  CHECK(contains(
      render_import_batch_verdict_progress_console(forged)
          .error,
      "MERGED_REFUSED:FORGED"));
  forged = merged;
  forged.line_count += 1;
  CHECK(contains(
      render_import_batch_verdict_progress_console(forged)
          .error,
      "MERGED_LINE_COUNT_MISMATCH"));
  forged = merged;
  forged.text.clear();
  forged.line_count = 0;
  CHECK(contains(
      render_import_batch_verdict_progress_console(forged)
          .error,
      "MERGED_TEXT_EMPTY"));
}

}  // namespace

int main() {
  test_m9_camera_resolve_and_held();
  test_m9_camera_verdicts_and_refusals();
  test_m10_index_recovery_sequence();
  test_m10_index_recovery_refusals();
  test_aicl_enter_toggle();
  test_aicl_enter_toggle_refusals_and_poll();
  test_m11_merged_console();
  test_m11_merged_console_refusals();
  std::printf("advance25 checks=%d failures=%d\n", g_checks,
              g_failures);
  if (g_failures == 0)
    std::printf("ADVANCE25_TESTS_OK\n");
  return g_failures == 0 ? 0 : 1;
}
