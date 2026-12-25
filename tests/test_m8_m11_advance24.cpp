// M8-M11 advance twenty-fourth-cut tests (2026-12-26):
// M9 regression dry + real-encode spot check (one dry
// case resolved by id, measured observation judged
// window-vs-cap + PSNR-vs-expected-interval; tight
// guarantees=false never upgraded by a measured pass;
// legacy red 3031632 retained; unknown case / bad
// observation / frame-count mismatch named refusals;
// the REAL ffmpeg encode is
// tools/m9_regression_spotcheck_demo.cpp driven by the
// evidence run, observations here are labelled replays
// of the advance19/21 measured numbers), M10 SVG batch
// export->index->verify->tamper->restore chain (index
// bytes match disk, clean verify cross-checked vs
// export, one-byte tamper named HASH_MISMATCH refusal,
// restore verifies with identical hash; unknown tamper
// id refuses before any write), AICL panel cursor
// error-detail expansion (verbatim named error wrapped
// not truncated, error code + jump location or
// not_reported_by_runtime, rollback state / active
// version consistency gates, healthy/unknown/duplicate
// expansion refusals, ai_policy_widened=false; real
// .aicl wiring is tools/aicl_panel_error_detail_
// demo.cpp), M11 verdict+progress merged snapshot
// (verdict console merged with per-run progress prefix
// snapshots, formal_assets_present=0 asserted,
// partial checkpoint snapshot, deterministic=false
// still renders, formal/width/count refusals with no
// text; real std::thread batch is
// tools/m11_verdict_progress_merged_demo.cpp).
// Self-contained main (single TU, no Catch). CPU
// software layer only; real GPU / hardware encode
// NOT_VERIFIED, carrier 0/4, template 0/7, READY NONE,
// formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance24.cpp -pthread -o /tmp/t24
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance24.h"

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

// ---- M9 regression spot check ----
void test_m9_spotcheck_resolve_and_held() {
  const VbvRegressionSpotCheckCase resolved =
      resolve_vbv_regression_spotcheck_case(
          "beach_v17_peak_fallback");
  CHECK(resolved.ok());
  CHECK(resolved.found);
  CHECK((resolved.dry.ok() && resolved.dry.passed));
  CHECK(resolved.dry.cases.size() == 3);
  CHECK(resolved.case_result.category == "beach_v17");
  CHECK(resolved.case_result.profile_name ==
        kVbvProfileDefaultName);
  CHECK(resolved.case_result.guarantees_window_cap);
  CHECK(resolved.case_result.frames == 240);
  CHECK(resolved.case_result.window_cap_bps == 3'000'000);

  // Replay of the advance19/21 measured same-frames
  // fallback encode (window 2669072, PSNR 44.37, avg
  // 1956312); the fresh real encode is the demo run.
  const AutoEncodeObservation obs{2'669'072, 44.37,
                                  1'956'312, 240, 640, 360};
  const VbvRegressionRealEncodeSpotCheck v =
      verify_vbv_regression_real_encode_spotcheck(
          "beach_v17_peak_fallback", obs,
          "advance24 test replay of advance21 measured "
          "beach encode");
  CHECK(v.ok());
  CHECK(v.held);
  CHECK(v.window_within_cap);
  CHECK(v.guarantees_window_cap);
  CHECK(v.vbv_validation_error.empty());
  CHECK(v.category == "beach_v17");
  CHECK(v.profile_name == kVbvProfileDefaultName);
  CHECK(v.psnr_verdict == "ABOVE_EXPECTED_INTERVAL");
  CHECK(v.expected_psnr_low_db > 0.0);
  CHECK(v.expected_psnr_high_db > v.expected_psnr_low_db);
  CHECK(v.target_bitrate_bps == 2'000'000);
  CHECK(v.legacy_failure_window_bps == 3'031'632);
  CHECK(!v.legacy_held);
  CHECK(v.legacy_retained);
  CHECK(v.lines.size() == 4);
  for (const std::string& line : v.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(v.lines, "real_encode=true"));
  CHECK(any_contains(v.lines, "MEASURED_WITHIN_CAP"));
  CHECK(any_contains(v.lines, "legacy_retained=true"));
  CHECK(any_contains(v.lines, "legacy_held=false"));
  CHECK(any_contains(v.lines, "hardware_encode=NOT_VERIFIED"));
  CHECK(any_contains(v.lines, "held=true"));
  const VbvRegressionRealEncodeSpotCheck v2 =
      verify_vbv_regression_real_encode_spotcheck(
          "beach_v17_peak_fallback", obs,
          "advance24 test replay of advance21 measured "
          "beach encode");
  CHECK((v2.ok() && v2.hash == v.hash && v2.lines == v.lines));
}

void test_m9_spotcheck_verdicts_and_refusals() {
  const char* label = "advance24 test observation";
  // Tight case: measured window within cap, guarantee
  // flag stays false and the bound error is written out.
  const AutoEncodeObservation tight_obs{2'829'760, 35.10,
                                        2'490'862, 240, 640,
                                        360};
  const VbvRegressionRealEncodeSpotCheck tight =
      verify_vbv_regression_real_encode_spotcheck(
          "camera_motion_tight", tight_obs, label);
  CHECK(tight.ok());
  CHECK(tight.held);
  CHECK(tight.window_within_cap);
  CHECK(!tight.guarantees_window_cap);
  CHECK(contains(tight.vbv_validation_error,
                 "VBV_WINDOW_BOUND_EXCEEDS_CAP:bound=3360000"
                 ":cap=3000000"));
  CHECK(any_contains(tight.lines,
                     "guarantees_window_cap=false"));
  CHECK(any_contains(tight.lines,
                     "not a guarantee"));
  CHECK(tight.psnr_verdict == "WITHIN_EXPECTED_INTERVAL");

  // Over-cap window: verdict held=false, lines present,
  // never softened (the legacy shape, 3031632 itself).
  AutoEncodeObservation over = tight_obs;
  over.measured_worst_window_bps = 3'031'632;
  const VbvRegressionRealEncodeSpotCheck over_v =
      verify_vbv_regression_real_encode_spotcheck(
          "camera_motion_tight", over, label);
  CHECK(over_v.ok());
  CHECK(!over_v.held);
  CHECK(!over_v.window_within_cap);
  CHECK(any_contains(over_v.lines, "MEASURED_OVER_CAP"));
  CHECK(any_contains(over_v.lines, "held=false"));

  // PSNR below the expected interval: held=false even
  // with the window inside the cap.
  AutoEncodeObservation low_psnr{2'669'072, 20.0, 1'956'312,
                                 240, 640, 360};
  const VbvRegressionRealEncodeSpotCheck low_v =
      verify_vbv_regression_real_encode_spotcheck(
          "beach_v17_peak_fallback", low_psnr, label);
  CHECK(low_v.ok());
  CHECK(!low_v.held);
  CHECK(low_v.window_within_cap);
  CHECK(low_v.psnr_verdict == "BELOW_EXPECTED_INTERVAL");

  // Named refusals, no lines.
  const VbvRegressionRealEncodeSpotCheck unknown =
      verify_vbv_regression_real_encode_spotcheck(
          "no_such_case", tight_obs, label);
  CHECK((!unknown.ok() && unknown.lines.empty()));
  CHECK(contains(unknown.error, "CASE_UNKNOWN:no_such_case"));
  CHECK(contains(unknown.error,
                 "known=synthetic_static_default,"
                 "camera_motion_tight,"
                 "beach_v17_peak_fallback"));
  CHECK(unknown.legacy_retained);
  AutoEncodeObservation bad = tight_obs;
  bad.frames = 239;
  CHECK(contains(verify_vbv_regression_real_encode_spotcheck(
                     "camera_motion_tight", bad, label)
                     .error,
                 "FRAME_COUNT_MISMATCH"));
  bad = tight_obs;
  bad.measured_worst_window_bps = 0;
  CHECK(contains(verify_vbv_regression_real_encode_spotcheck(
                     "camera_motion_tight", bad, label)
                     .error,
                 "WINDOW_INVALID:0"));
  bad = tight_obs;
  bad.measured_psnr_db = -1.0;
  CHECK(contains(verify_vbv_regression_real_encode_spotcheck(
                     "camera_motion_tight", bad, label)
                     .error,
                 "PSNR_INVALID"));
  bad = tight_obs;
  bad.measured_avg_bps = 0;
  CHECK(contains(verify_vbv_regression_real_encode_spotcheck(
                     "camera_motion_tight", bad, label)
                     .error,
                 "AVG_INVALID:0"));
  bad = tight_obs;
  bad.width = 0;
  CHECK(contains(verify_vbv_regression_real_encode_spotcheck(
                     "camera_motion_tight", bad, label)
                     .error,
                 "SHAPE_INVALID:size=0x360"));
  CHECK(contains(verify_vbv_regression_real_encode_spotcheck(
                     "camera_motion_tight", tight_obs, "")
                     .error,
                 "FRAME_SOURCE_EMPTY"));
  CHECK(contains(verify_vbv_regression_real_encode_spotcheck(
                     "camera_motion_tight", tight_obs,
                     "bad\tlabel")
                     .error,
                 "FRAME_SOURCE_CONTROL_CHAR"));
  VbvRegressionDryConfig bad_cfg;
  bad_cfg.gop_frames = 0;
  CHECK(contains(verify_vbv_regression_real_encode_spotcheck(
                     "camera_motion_tight", tight_obs, label,
                     bad_cfg)
                     .error,
                 "DRY_REFUSED"));
}

// ---- M10 SVG batch full chain ----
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
AvOffsetSvgBatchItem make_item(const char* id, double drift_ppm,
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
  base.title = std::string("chain batch ") + id;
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

void test_m10_batch_chain() {
  TempDir tmp("wf_adv24_svg_batch_chain");
  AvOffsetSvgBatchChainConfig cfg;
  cfg.tamper_id = "drift_zero";
  const AvOffsetSvgBatchExportVerifyChain chain =
      run_av_offset_svg_batch_export_verify_chain(
          make_batch_items(), tmp.dir, cfg);
  CHECK(chain.ok());
  CHECK(chain.exported.ok());
  CHECK(chain.clean.ok());
  CHECK(chain.restored.ok());
  CHECK(chain.clean.documents.size() == 3);
  CHECK(chain.clean.total_bytes ==
        chain.exported.total_bytes);
  CHECK(chain.restored.hash == chain.clean.hash);
  CHECK(chain.tampered_id == "drift_zero");
  CHECK(chain.tampered_file == "drift_zero.svg");
  CHECK(contains(chain.tamper_error,
                 "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:"
                 "drift_zero"));
  CHECK(chain.lines.size() == 5);
  for (const std::string& line : chain.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(chain.lines,
                     "M10_SVG_BATCH_CHAIN_EXPORT"));
  CHECK(any_contains(chain.lines,
                     "index_bytes_match_disk=true"));
  CHECK(any_contains(chain.lines, "VERIFY_CLEAN"));
  CHECK(any_contains(chain.lines, "entries_match_export=true"));
  CHECK(any_contains(chain.lines, "TAMPER_REFUSED"));
  CHECK(any_contains(chain.lines, "RESTORED"));
  CHECK(any_contains(chain.lines,
                     "stages=export,index,verify,"
                     "tamper_refused,restored"));
  CHECK(any_contains(chain.lines,
                     "peak_bucket_index_rederived=false"));
  CHECK(any_contains(chain.lines, "real_gpu=NOT_VERIFIED"));
  // Restored batch on disk verifies clean standalone.
  CHECK(tmp.file_count() == 4);
  const AvOffsetSvgBatchVerification standalone =
      verify_av_offset_svg_batch(tmp.dir);
  CHECK(standalone.ok());
  CHECK(standalone.hash == chain.clean.hash);
  // Second chain into the same directory: export
  // refuses by name, nothing clobbered.
  const AvOffsetSvgBatchExportVerifyChain again =
      run_av_offset_svg_batch_export_verify_chain(
          make_batch_items(), tmp.dir, cfg);
  CHECK((!again.ok() && again.lines.empty()));
  CHECK(contains(again.error, "EXPORT_REFUSED"));
  CHECK(contains(again.error, "TARGET_EXISTS"));
  CHECK(verify_av_offset_svg_batch(tmp.dir).ok());
}

void test_m10_batch_chain_refusals() {
  // Unknown tamper id: refusal before any write.
  TempDir tmp("wf_adv24_svg_chain_unknown");
  AvOffsetSvgBatchChainConfig cfg;
  cfg.tamper_id = "drift_nope";
  const AvOffsetSvgBatchExportVerifyChain chain =
      run_av_offset_svg_batch_export_verify_chain(
          make_batch_items(), tmp.dir, cfg);
  CHECK((!chain.ok() && chain.lines.empty()));
  CHECK(contains(chain.error, "TAMPER_ID_UNKNOWN:drift_nope"));
  CHECK(contains(chain.error,
                 "known=drift_plus300,drift_minus200,"
                 "drift_zero"));
  CHECK(tmp.file_count() == 0);
  CHECK(!fs::exists(tmp.dir));
  // Index name disagreement between export and verify.
  cfg.tamper_id = "drift_zero";
  cfg.verify_cfg.index_file_name = "other.json";
  const AvOffsetSvgBatchExportVerifyChain mismatch =
      run_av_offset_svg_batch_export_verify_chain(
          make_batch_items(), tmp.dir, cfg);
  CHECK(!mismatch.ok());
  CHECK(contains(mismatch.error, "INDEX_NAME_MISMATCH"));
  CHECK(tmp.file_count() == 0);
  // Single-document chain holds end to end.
  TempDir single("wf_adv24_svg_chain_single");
  AvOffsetSvgBatchChainConfig one_cfg;
  one_cfg.tamper_id = "drift_plus300";
  const AvOffsetSvgBatchExportVerifyChain one =
      run_av_offset_svg_batch_export_verify_chain(
          {make_item("drift_plus300", 300.0, "peak-plus300")},
          single.dir, one_cfg);
  CHECK(one.ok());
  CHECK(one.clean.documents.size() == 1);
  CHECK(one.restored.hash == one.clean.hash);
  CHECK(single.file_count() == 2);
}

// ---- AICL panel error-detail expansion ----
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
  // Real reloader shape: named outcome + E_ code, no
  // line reported by the runtime.
  hud.error =
      "AICL_HOT_RELOAD_ROLLED_BACK: E_PARSE declaration "
      "needs a name";
  hud.jump = aicl_parse_error_jump(hud.error, "/tmp/wf/hud.aicl");
  rows.push_back(hud);
  return rows;
}

void test_aicl_error_detail_expansion() {
  const std::vector<AiclPanelRow> rows = detail_rows();
  CHECK(rows[1].jump.valid);
  CHECK(rows[1].jump.file == "hud.aicl");
  CHECK(rows[1].jump.line == 2);
  CHECK(rows[1].jump.column == 5);
  CHECK(!rows[2].jump.valid);
  // Input order reversed vs panel order on purpose:
  // blocks must follow panel order (game, then hud).
  const std::vector<AiclPanelErrorDetailInput> expanded = {
      {"script:hud", "ACTIVE_VERSION_KEPT", 1,
       "/tmp/wf/hud.aicl"},
      {"pkg:game", "NOT_APPLICABLE", -1, ""},
  };
  const AiclPanelExpandedCursorText r =
      render_aicl_panel_expanded_cursor_text(
          rows, "script:hud", "script:hud", expanded);
  CHECK(r.ok());
  CHECK(r.row_count == 3);
  CHECK(r.expanded_count == 2);
  CHECK(r.focused_id == "script:hud");
  CHECK(!r.ai_policy_widened);
  CHECK(r.detail_lines.size() == 2);
  CHECK(contains(r.detail_lines[0], "id=pkg:game"));
  CHECK(contains(r.detail_lines[1], "id=script:hud"));
  for (const std::string& line : r.detail_lines)
    std::printf("%s\n", line.c_str());
  std::printf("AICL_EXPANDED_BEGIN\n%sAICL_EXPANDED_END\n",
              r.text.c_str());
  for (const std::string& line : split_lines(r.text))
    CHECK(line.size() == 100);
  CHECK(r.line_count ==
        static_cast<std::int64_t>(split_lines(r.text).size()));
  CHECK(contains(r.text, "ERROR DETAIL id=pkg:game"));
  CHECK(contains(r.text, "ERROR DETAIL id=script:hud"));
  CHECK(r.text.find("ERROR DETAIL id=pkg:game") <
        r.text.find("ERROR DETAIL id=script:hud"));
  CHECK(contains(r.text, "error_code=E_PARSE"));
  CHECK(contains(r.text, "location=hud.aicl:2:5"));
  CHECK(contains(r.text, "jump=valid"));
  CHECK(contains(r.text,
                 "location=not_reported_by_runtime"));
  CHECK(contains(r.text, "script=/tmp/wf/hud.aicl"));
  CHECK(contains(r.text,
                 "rollback_state=ACTIVE_VERSION_KEPT"));
  CHECK(contains(r.text, "active_version=1"));
  CHECK(contains(r.text, "rollback_state=NOT_APPLICABLE"));
  CHECK(contains(r.text, "active_version=none"));
  CHECK(contains(r.text, "expanded=2"));
  CHECK(contains(r.text, "ai_policy_widened=false"));
  CHECK(contains(r.detail_lines[1],
                 "named_error=\"AICL_HOT_RELOAD_ROLLED_BACK: "
                 "E_PARSE declaration needs a name\""));
  // Deterministic.
  const AiclPanelExpandedCursorText r2 =
      render_aicl_panel_expanded_cursor_text(
          rows, "script:hud", "script:hud", expanded);
  CHECK((r2.ok() && r2.hash == r.hash && r2.text == r.text));
  // Empty expansion: base snapshot + expanded=0 footer.
  const AiclPanelExpandedCursorText none =
      render_aicl_panel_expanded_cursor_text(
          rows, "script:hud", "script:hud", {});
  CHECK(none.ok());
  CHECK(none.expanded_count == 0);
  CHECK(none.detail_lines.empty());
  CHECK(contains(none.text, "expanded=0"));
  CHECK(!contains(none.text, "ERROR DETAIL"));
  // Long verbatim error wraps, tail never truncated.
  std::vector<AiclPanelRow> long_rows = rows;
  long_rows[2].error =
      "AICL_HOT_RELOAD_ROLLED_BACK: E_RUNTIME " +
      std::string(220, 'x') + " TAIL_MARKER_END";
  const AiclPanelExpandedCursorText wrapped =
      render_aicl_panel_expanded_cursor_text(
          long_rows, "script:hud", "script:hud",
          {{"script:hud", "ACTIVE_VERSION_KEPT", 3,
            "/tmp/wf/hud.aicl"}});
  CHECK(wrapped.ok());
  CHECK(contains(wrapped.text, "TAIL_MARKER_END"));
  CHECK(contains(wrapped.text, "error_code=E_RUNTIME"));
  CHECK(contains(wrapped.text, "active_version=3"));
  for (const std::string& line : split_lines(wrapped.text))
    CHECK(line.size() == 100);
  // NO_ACTIVE_VERSION + UNKNOWN_NOT_REPORTED shapes.
  const AiclPanelExpandedCursorText no_active =
      render_aicl_panel_expanded_cursor_text(
          rows, "script:hud", "script:hud",
          {{"script:hud", "NO_ACTIVE_VERSION", 0,
            "/tmp/wf/hud.aicl"}});
  CHECK(no_active.ok());
  CHECK(contains(no_active.text,
                 "rollback_state=NO_ACTIVE_VERSION"));
  CHECK(contains(no_active.text, "active_version=0"));
  const AiclPanelExpandedCursorText unknown_state =
      render_aicl_panel_expanded_cursor_text(
          rows, "pkg:game", "pkg:game",
          {{"pkg:game", "UNKNOWN_NOT_REPORTED", -1, ""}});
  CHECK(unknown_state.ok());
  CHECK(contains(unknown_state.text,
                 "rollback_state=UNKNOWN_NOT_REPORTED"));
}

void test_aicl_error_detail_refusals() {
  const std::vector<AiclPanelRow> rows = detail_rows();
  auto render = [&rows](
                    std::vector<AiclPanelErrorDetailInput> in) {
    return render_aicl_panel_expanded_cursor_text(
        rows, "script:hud", "script:hud", in);
  };
  // Healthy row has no error detail to expand.
  const AiclPanelExpandedCursorText healthy =
      render({{"pkg:core-lib", "NOT_APPLICABLE", -1, ""}});
  CHECK((!healthy.ok() && healthy.text.empty()));
  CHECK(contains(healthy.error,
                 "EXPAND_HEALTHY_ROW:pkg:core-lib"));
  CHECK(!healthy.ai_policy_widened);
  CHECK(contains(render({{"pkg:nope", "NOT_APPLICABLE", -1,
                           ""}})
                     .error,
                 "ROW_UNKNOWN:pkg:nope"));
  CHECK(contains(
      render({{"pkg:game", "NOT_APPLICABLE", -1, ""},
              {"pkg:game", "NOT_APPLICABLE", -1, ""}})
          .error,
      "DUPLICATE_ROW:pkg:game"));
  CHECK(contains(render({{"script:hud", "SOMEWHAT_KEPT", 1,
                           ""}})
                     .error,
                 "ROLLBACK_STATE_UNKNOWN:script:hud:"
                 "SOMEWHAT_KEPT"));
  // Rollback claim vs active version consistency.
  CHECK(contains(render({{"script:hud", "ACTIVE_VERSION_KEPT",
                           0, ""}})
                     .error,
                 "ROLLBACK_VERSION_INCONSISTENT"));
  CHECK(contains(render({{"script:hud", "NO_ACTIVE_VERSION",
                           1, ""}})
                     .error,
                 "ROLLBACK_VERSION_INCONSISTENT"));
  CHECK(contains(render({{"pkg:game", "NOT_APPLICABLE", 2,
                           ""}})
                     .error,
                 "ROLLBACK_VERSION_INCONSISTENT"));
  CHECK(contains(render({{"script:hud",
                           "ACTIVE_VERSION_KEPT", 1,
                           "bad\tpath.aicl"}})
                     .error,
                 "SCRIPT_PATH_CONTROL_CHAR:script:hud"));
  // Cursor gate refusals propagate by name, no text.
  AiclPanelExpandedCursorConfig bad_width;
  bad_width.width = 47;
  const AiclPanelExpandedCursorText width_r =
      render_aicl_panel_expanded_cursor_text(
          rows, "script:hud", "script:hud", {}, bad_width);
  CHECK((!width_r.ok() && width_r.text.empty()));
  CHECK(contains(width_r.error, "CURSOR_REFUSED"));
  CHECK(contains(width_r.error, "WIDTH_INVALID:47"));
  const AiclPanelExpandedCursorText focus_r =
      render_aicl_panel_expanded_cursor_text(
          rows, "script:hud", "script:nope", {});
  CHECK((!focus_r.ok() && focus_r.text.empty()));
  CHECK(contains(focus_r.error, "FOCUS_UNKNOWN:script:nope"));
  // Nav overload: seeded nav renders, order mismatch
  // and unseeded nav refuse by name.
  AiclWidgetKeyboardNav nav;
  CHECK(contains(render_aicl_panel_expanded_cursor_text(
                     nav, rows, {})
                     .error,
                 "NOT_SEEDED"));
  CHECK(nav.reset(rows, "script:hud", "script:hud", 2).ok());
  const AiclPanelExpandedCursorText via_nav =
      render_aicl_panel_expanded_cursor_text(
          nav, rows,
          {{"script:hud", "ACTIVE_VERSION_KEPT", 1,
            "/tmp/wf/hud.aicl"}});
  CHECK(via_nav.ok());
  CHECK(via_nav.focused_id == "script:hud");
  CHECK(via_nav.expanded_count == 1);
  std::vector<AiclPanelRow> shuffled = rows;
  std::swap(shuffled[0], shuffled[1]);
  CHECK(contains(render_aicl_panel_expanded_cursor_text(
                     nav, shuffled, {})
                     .error,
                 "ROWS_ORDER_MISMATCH"));
}

// ---- M11 verdict+progress merged snapshot ----
// Hand-built valid progress stream: QUEUED block then
// schedule-order terminals (real thread batch: demo).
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

void test_m11_merged_snapshot() {
  const ImportBatchProgressReport serial = make_report();
  const ImportBatchVerdictProgressMerged r =
      render_import_batch_verdict_progress_merged(
          {serial, serial}, {1, 4});
  CHECK(r.ok());
  CHECK(r.deterministic);
  CHECK(r.formal_assets_present == 0);
  CHECK(!r.snapshot_partial);
  CHECK(r.progress_snapshots.size() == 2);
  for (const ImportBatchProgressPrefixText& snap :
       r.progress_snapshots) {
    CHECK(snap.ok());
    CHECK(!snap.partial);
    CHECK(snap.event_count == 16);
    CHECK(snap.total_event_count == 16);
    CHECK(snap.formal_assets_present == 0);
  }
  for (const std::string& line : split_lines(r.text))
    CHECK(line.size() == 100);
  CHECK(r.line_count ==
        static_cast<std::int64_t>(split_lines(r.text).size()));
  std::printf("M11_MERGED_BEGIN\n%sM11_MERGED_END\n",
              r.text.c_str());
  CHECK(contains(r.text, "M11 VERDICT+PROGRESS MERGED"));
  CHECK(contains(r.text,
                 "VERDICT deterministic=true workers=1,4"));
  CHECK(contains(r.text, "RUN 0 workers=1 PROGRESS"));
  CHECK(contains(r.text, "RUN 1 workers=4 PROGRESS"));
  CHECK(contains(r.text, "events=16/16"));
  CHECK(contains(r.text, "partial=false"));
  CHECK(contains(r.text, "live_order=true"));
  CHECK(contains(r.text, "DONE=6"));
  CHECK(contains(r.text, "FAILED=2"));
  CHECK(contains(r.text, "formal_assets_present=0"));
  CHECK(contains(
      r.text,
      "live_order_excluded_from_verdict=true"));
  CHECK(any_contains(r.lines,
                     "M11_VERDICT_PROGRESS_MERGED runs=2"));
  CHECK(any_contains(r.lines, "deterministic=true"));
  CHECK(any_contains(r.lines, "formal_assets_present=0"));
  CHECK(any_contains(r.lines, "progress_snapshots=2"));
  const ImportBatchVerdictProgressMerged r2 =
      render_import_batch_verdict_progress_merged(
          {serial, serial}, {1, 4});
  CHECK((r2.ok() && r2.hash == r.hash && r2.text == r.text));

  // Partial checkpoint: QUEUED block only (8 events).
  ImportBatchVerdictProgressMergedConfig partial_cfg;
  partial_cfg.snapshot_event_count = 8;
  const ImportBatchVerdictProgressMerged partial =
      render_import_batch_verdict_progress_merged(
          {serial, serial}, {1, 4}, partial_cfg);
  CHECK(partial.ok());
  CHECK(partial.snapshot_partial);
  CHECK(partial.deterministic);
  CHECK(partial.progress_snapshots[0].partial);
  CHECK(partial.progress_snapshots[0].event_count == 8);
  CHECK(contains(partial.text, "events=8/16"));
  CHECK(contains(partial.text, "partial=true"));
  CHECK(contains(partial.text, "PARTIAL events=8/16"));
  CHECK(contains(partial.text,
                 "VERDICT deterministic=true"));
  CHECK(partial.formal_assets_present == 0);

  // Differing run: merged text renders deterministic=
  // false, never softened; progress shows DONE=5.
  const ImportBatchProgressReport mutated = make_report(true);
  const ImportBatchVerdictProgressMerged diff =
      render_import_batch_verdict_progress_merged(
          {serial, mutated}, {1, 4});
  CHECK(diff.ok());
  CHECK(!diff.deterministic);
  CHECK(contains(diff.text,
                 "VERDICT deterministic=false workers=1,4"));
  CHECK(contains(diff.text, "first_diff_workers=4"));
  CHECK(contains(diff.text, "DONE=5"));
  CHECK(diff.formal_assets_present == 0);
}

void test_m11_merged_refusals() {
  const ImportBatchProgressReport serial = make_report();
  // Nonzero formal count: refused, no merged text.
  const ImportBatchProgressReport formal = make_report(false, 1);
  const ImportBatchVerdictProgressMerged formal_r =
      render_import_batch_verdict_progress_merged(
          {serial, formal}, {1, 4});
  CHECK((!formal_r.ok() && formal_r.text.empty()));
  CHECK(formal_r.progress_snapshots.empty());
  CHECK(contains(formal_r.error, "FORMAL_ASSETS_PRESENT"));
  // Width / snapshot count gates.
  ImportBatchVerdictProgressMergedConfig cfg;
  cfg.width = 63;
  const ImportBatchVerdictProgressMerged width_r =
      render_import_batch_verdict_progress_merged(
          {serial, serial}, {1, 4}, cfg);
  CHECK((!width_r.ok() && width_r.text.empty()));
  CHECK(contains(width_r.error, "WIDTH_INVALID:63"));
  cfg.width = 100;
  cfg.snapshot_event_count = 0;
  CHECK(contains(render_import_batch_verdict_progress_merged(
                     {serial, serial}, {1, 4}, cfg)
                     .error,
                 "SNAPSHOT_EVENT_COUNT_INVALID:0"));
  cfg.snapshot_event_count = 17;  // past the 16 events
  const ImportBatchVerdictProgressMerged count_r =
      render_import_batch_verdict_progress_merged(
          {serial, serial}, {1, 4}, cfg);
  CHECK((!count_r.ok() && count_r.text.empty()));
  CHECK(contains(count_r.error, "PROGRESS_REFUSED:run=0"));
  CHECK(contains(count_r.error, "EVENT_COUNT_INVALID:17"));
  // Verdict refusals propagate: no runs, duplicate
  // workers.
  CHECK(contains(render_import_batch_verdict_progress_merged(
                     {}, {})
                     .error,
                 "VERDICT_REFUSED"));
  CHECK(contains(render_import_batch_verdict_progress_merged(
                     {serial, serial}, {4, 4})
                     .error,
                 "DUPLICATE_WORKERS"));
  // Narrow-but-valid width renders every line at width.
  cfg.snapshot_event_count = -1;
  cfg.width = 64;
  const ImportBatchVerdictProgressMerged narrow =
      render_import_batch_verdict_progress_merged(
          {serial, serial}, {1, 4}, cfg);
  CHECK(narrow.ok());
  for (const std::string& line : split_lines(narrow.text))
    CHECK(line.size() == 64);
}

}  // namespace

int main() {
  test_m9_spotcheck_resolve_and_held();
  test_m9_spotcheck_verdicts_and_refusals();
  test_m10_batch_chain();
  test_m10_batch_chain_refusals();
  test_aicl_error_detail_expansion();
  test_aicl_error_detail_refusals();
  test_m11_merged_snapshot();
  test_m11_merged_refusals();
  std::printf("advance24 checks=%d failures=%d\n", g_checks,
              g_failures);
  if (g_failures == 0)
    std::printf("ADVANCE24_TESTS_OK\n");
  return g_failures == 0 ? 0 : 1;
}
