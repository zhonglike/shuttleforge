// M8-M11 advance two-hundred-forty-seventh-cut
// C-group tests (2027-01-02): M9 forty-fifth-round
// camera_fresh_rerender rotation179 real ffmpeg
// strict-VBV default_2m encode replayed as
// observation (real_encode=false in test; window
// 1971952 <= cap 3000000, avg 1636856, PSNR
// 35.56, held=true, guarantees=true
// bound-checked only, dry fresh guarantees=false
// disclosed never upgraded never claimed
// dual-checked, frame source synthetic CPU
// per-frame re-render phase offset +409 disclosed
// fresh not capture not derived, legacy red
// 3031632 retained held=false, hardware encode
// NOT_VERIFIED), M10 advance246
// four-hundred-thirty-two stages joined to the
// summary-audit digest chain read-back layer
// (four-hundred-thirty-four stages, manifest
// exported to its own directory and read back,
// handed bytes crossed byte for byte, held prev
// manifest rebuilt and crossed, mismatched=3
// unaffected=2; forged manifest/prev and an
// existing target refuse by name with no
// lines/stages/JSON, no half product).
// Held-result fixtures are shape fixtures joined
// through the real earlier layers (default-init
// + move assignment, depth < 15, no deep
// initializer_list argument form).
// Self-contained main (single TU, no Catch). CPU
// software layer only; real GPU / vsync / audio /
// hardware encode NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra -fmax-include-depth=400
//   tests/test_m8_m11_advance247_m9m10.cpp -pthread
//   -o scratch247c/t247m9m10
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#if defined(_WIN32)
#include <windows.h>
#else
#include <pthread.h>
#endif
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance247_m9m10.h"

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
    if (l.find(needle) != std::string::npos) return true;
  return false;
}





// ---- M9 rotating forty-fifth-round fresh encode ----
VbvFourCategoryDryBatchInput dry_input(const char* label) {
  VbvFourCategoryDryBatchInput in;
  in.label = label;
  in.cases =
      vbv_multi_content_regression_cases_four_categories();
  return in;
}
std::vector<VbvFourCategoryDryBatchInput> dry_inputs() {
  std::vector<VbvFourCategoryDryBatchInput> inputs;
  inputs.push_back(dry_input("dry-a"));
  inputs.push_back(dry_input("dry-b"));
  inputs.push_back(dry_input("dry-c"));
  return inputs;
}

// ---- M9 rotating forty-fifth-round fresh encode ----
// Observation replay (real_encode=false) of this
// cut's real ffmpeg strict-VBV camera encode;
// never claimed as a live encode here.
VbvRotate45FreshEncodeInput fresh_replay_input() {
  VbvRotate45FreshEncodeInput in;
  VbvRotateEncodeObservation& obs = in.obs;
  obs.category = "camera_fresh_rerender";
  obs.frame_source =
      "camera_fresh_rerender_fresh_per_frame_rerender_"
      "synthetic_cpu_scene_640x360_not_derived_not_"
      "capture_not_advance26_tri_frames";
  obs.real_encode = false;
  obs.encoder = "observation_replay";
  obs.bitrate_bps = 2'000'000;  // default_2m
  obs.maxrate_bps = 2'400'000;
  obs.bufsize_bits = 600'000;  // bound == cap
  obs.window_cap_bps = 3'000'000;
  obs.measured_window_bps = 1'971'952;
  obs.measured_avg_bps = 1'636'856;
  obs.measured_psnr_db = 35.56;
  obs.psnr_floor_db = 30.0;
  obs.frames = 96;
  obs.width = 640;
  obs.height = 360;
  obs.fps = 24;
  obs.guarantees_window_cap = true;  // bound == cap
  in.fresh_per_frame_rerender = true;
  in.complexity_mean = 7.9566;
  in.complexity_peak = 7.9836;
  in.complexity_min = 7.9349;
  in.complexity_pairs = 95;
  return in;
}

void test_m9_rotate45_fresh() {
  CHECK(vbv_rotate_category(179) ==
        "camera_fresh_rerender");
  CHECK(vbv_rotate_category(178) == "beach_v17");
  CHECK(vbv_rotate_category(177) == "camera_motion");
  CHECK(vbv_rotate_category(176) == "synthetic_static");
  CHECK(kVbvRotate45FreshBoundBps == 3'000'000);
  CHECK(kVbvRotate45FreshBoundBps ==
        kVbvRotateWindowCapBps);
  CHECK(std::string(kVbvRotate45FreshProfile) ==
        "default_2m");
  const auto in = fresh_replay_input();
  const auto r =
      run_vbv_rotate45_fresh_encode(dry_inputs(), in);
  CHECK(r.ok());
  if (!r.ok())
    std::printf("m9 rotate45 fresh error: %s\n",
                r.error.c_str());
  CHECK(r.dry.ok());
  CHECK(r.rotation_index == 179);
  CHECK(r.rotation_round == 45);
  CHECK(r.dry.passed && r.dry.encode_runs == 0);
  CHECK(!r.real_encode);  // replay, explicit
  CHECK(r.fresh_per_frame_rerender);
  CHECK(r.profile_name == "default_2m");
  CHECK(r.window_within_cap);
  CHECK(r.psnr_above_floor);
  CHECK(r.held);
  CHECK(r.guarantees_window_cap);  // bound == cap
  CHECK(r.vbv_bound_bps == 3'000'000);
  CHECK(r.window_cap_bps == 3'000'000);
  CHECK(r.complexity_measured);
  CHECK(r.complexity_pairs == 95);
  CHECK(r.legacy_failure_window_bps == 3'031'632);
  CHECK(!r.legacy_held);
  CHECK(r.legacy_retained);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(r.lines, "M9_ROTATE45_FRESH_ENCODE "));
  CHECK(any_contains(r.lines, "rotation_index=179"));
  CHECK(any_contains(r.lines, "rotation_round=45"));
  CHECK(any_contains(
      r.lines, "selected_category=camera_fresh_rerender"));
  CHECK(any_contains(r.lines, "profile=default_2m"));
  CHECK(any_contains(
      r.lines,
      "fresh_per_frame_rerender=true synthetic=true"));
  CHECK(any_contains(r.lines, "derived=false capture=false"));
  CHECK(any_contains(r.lines,
                     "advance26_tri_frames=false"));
  CHECK(any_contains(r.lines, "vbv_bound_bps=3000000"));
  CHECK(any_contains(r.lines, "bound_equals_cap=true"));
  CHECK(any_contains(r.lines,
                     "guarantees_window_cap=true"));
  CHECK(any_contains(r.lines,
                     "guarantees_checked=bound_only"));
  CHECK(any_contains(r.lines, "dry_category_guarantees="
                     "false_disclosed"));
  CHECK(any_contains(r.lines,
                     "measured_window_bps=1971952"));
  CHECK(any_contains(r.lines,
                     "measured_avg_bps=1636856"));
  CHECK(any_contains(r.lines, "measured_psnr_db=35.56"));
  CHECK(any_contains(r.lines, "complexity_pairs=95"));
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
  const auto again =
      run_vbv_rotate45_fresh_encode(dry_inputs(), in);
  CHECK(again.ok() && again.hash == r.hash &&
        again.lines == r.lines);
  // Measured window miss: verdict, not refusal.
  auto over = in;
  over.obs.measured_window_bps = 3'031'632;
  const auto v_over =
      run_vbv_rotate45_fresh_encode(dry_inputs(), over);
  CHECK(v_over.ok() && !v_over.window_within_cap &&
        !v_over.held);
  CHECK(v_over.guarantees_window_cap);
  CHECK(v_over.legacy_retained && !v_over.legacy_held);
  // At cap exactly: held.
  auto at_cap = in;
  at_cap.obs.measured_window_bps = 3'000'000;
  const auto v_cap =
      run_vbv_rotate45_fresh_encode(dry_inputs(), at_cap);
  CHECK(v_cap.ok() && v_cap.held && v_cap.window_within_cap);
  // PSNR below floor: verdict, not refusal.
  auto low_psnr = in;
  low_psnr.obs.measured_psnr_db = 29.99;
  const auto v_psnr =
      run_vbv_rotate45_fresh_encode(dry_inputs(), low_psnr);
  CHECK(v_psnr.ok() && !v_psnr.psnr_above_floor &&
        !v_psnr.held);
}

void test_m9_refusals() {
  const auto in = fresh_replay_input();
  auto expect_refuse = [](VbvRotate45FreshEncodeInput bad_in,
                          const char* needle) {
    const auto out =
        run_vbv_rotate45_fresh_encode(dry_inputs(), bad_in);
    CHECK(!out.ok());
    CHECK(contains(out.error, needle));
    CHECK(out.lines.empty());
    CHECK(out.hash == 0);
    CHECK(!out.guarantees_window_cap);
    CHECK(out.legacy_failure_window_bps == 3'031'632);
    CHECK(!out.legacy_held && out.legacy_retained);
  };
  auto bad = in;
  bad.obs.category = "beach_v17";
  expect_refuse(bad, "CATEGORY_MISMATCH");
  bad = in;  // tight_2p5m profile refused by name
  bad.obs.bitrate_bps = 2'500'000;
  bad.obs.maxrate_bps = 2'800'000;
  bad.obs.bufsize_bits = 560'000;
  expect_refuse(bad, "PROFILE_MISMATCH");
  bad = in;  // guarantees downgrade never accepted
  bad.obs.guarantees_window_cap = false;
  expect_refuse(bad, "GUARANTEES_MUST_BE_TRUE");
  bad = in;  // replay posing as real
  bad.obs.real_encode = true;
  expect_refuse(bad, "REPLAY_POSES_AS_REAL");
  bad = in;  // real encoder name without real encode
  bad.obs.encoder = "ffmpeg_libx264_strict_vbv";
  expect_refuse(bad, "REAL_ENCODER_WITHOUT_REAL_ENCODE");
  bad = in;  // derived posing in the fresh slot
  bad.fresh_per_frame_rerender = false;
  expect_refuse(bad, "FRAME_SOURCE_NOT_FRESH");
  bad = in;  // advance26 tri impersonation
  bad.obs.frame_source =
      "fresh_per_frame_rerender_synthetic_cpu_"
      "advance26_tri_frames";
  expect_refuse(bad, "FRAME_SOURCE_ADVANCE26_TRI_CLAIM");
  bad = in;  // capture impersonation
  bad.obs.frame_source =
      "fresh_per_frame_rerender_synthetic_cpu_"
      "original_capture_not_advance26_tri_frames";
  expect_refuse(bad, "FRAME_SOURCE_CAPTURE_CLAIM");
  bad = in;  // undisclosed source
  bad.obs.frame_source = "frames_from_somewhere";
  expect_refuse(bad, "FRAME_SOURCE_UNDISCLOSED");
  bad = in;  // complexity mandatory
  bad.complexity_mean = 0.0;
  bad.complexity_peak = 0.0;
  bad.complexity_min = 0.0;
  bad.complexity_pairs = 0;
  expect_refuse(bad, "COMPLEXITY_MISSING");
  bad = in;  // complexity shape
  bad.complexity_pairs = 94;
  expect_refuse(bad, "COMPLEXITY_SHAPE_INVALID");
}



// Held advance52 result shape fixture (44 stages),
// joined through the real advance53 summary layer.
AvOffsetSvgBatchMulti3FortyTwoStageBatchIndexAuditExportFullExport
base52_fixture() {
  AvOffsetSvgBatchMulti3FortyTwoStageBatchIndexAuditExportFullExport
      base;
  base.stages =
      av_offset_svg_batch_multi3_fortytwo_stage_batch_index_audit_export_full_export_stages();
  base.document_count = 5;
  base.localized_ids.clear();
  base.localized_ids.push_back("doc_a");
  base.localized_ids.push_back("doc_b");
  base.localized_ids.push_back("doc_c");
  base.localized_index_positions.clear();
  base.localized_index_positions.push_back(0);
  base.localized_index_positions.push_back(2);
  base.localized_index_positions.push_back(4);
  base.mismatched = 3;
  base.unaffected = 2;
  base.total_bytes = 12345;
  base.verify_hash = 0x1111;
  base.audit_hash = 0x2222;
  base.index_hash = 0x3333;
  base.batch_hash = 0x4444;
  base.chain_hash = 0x5555;
  base.prev_chain_hash = 0x6666;
  base.hash = 0x7777;
  base.base.document_count = 5;
  base.base.localized_ids = base.localized_ids;
  base.base.localized_index_positions =
      base.localized_index_positions;
  base.base.mismatched = 3;
  base.base.unaffected = 2;
  base.base.total_bytes = 12345;
  base.base.verify_hash = 0x1111;
  base.base.audit_hash = 0x2222;
  base.base.index_hash = 0x3333;
  base.base.batch_hash = 0x4444;
  base.base.chain_hash = 0x6666;
  base.chain_json =
      build_av_offset_svg_batch_multi3_batch_index_audit_export_full_manifest(
          base.base);
  return base;
}

AvOffsetSvgBatchMulti3FortyFourStageBatchIndexAuditExportFullSummaryExport
base53_fixture() {
  const auto base52 = base52_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_fortyfour_stage_batch_index_audit_export_full_summary_export(
          base52,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_manifest(
              base52));
  CHECK(out.ok());
  CHECK(out.stages.size() == 46);
  return out;
}

AvOffsetSvgBatchMulti3FortySixStageBatchIndexAuditExportFullSummaryAuditExport
base54_fixture() {
  const auto base53 = base53_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_fortysix_stage_batch_index_audit_export_full_summary_audit_export(
          base53,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_manifest(
              base53));
  CHECK(out.ok());
  CHECK(out.stages.size() == 48);
  return out;
}

AvOffsetSvgBatchMulti3FortyEightStageBatchIndexAuditExportFullSummaryAuditDigestExport
base55_fixture() {
  const auto base54 = base54_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_fortyeight_stage_batch_index_audit_export_full_summary_audit_digest_export(
          base54,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_manifest(
              base54));
  CHECK(out.ok());
  CHECK(out.stages.size() == 50);
  return out;
}


AvOffsetSvgBatchMulti3FiftyStageBatchIndexAuditExportFullSummaryAuditDigestAuditExport
base56_fixture() {
  const auto base55 = base55_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_fifty_stage_batch_index_audit_export_full_summary_audit_digest_audit_export(
          base55,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_manifest(
              base55));
  CHECK(out.ok());
  CHECK(out.stages.size() == 52);
  return out;
}


AvOffsetSvgBatchMulti3FiftyTwoStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestExport
base57_fixture() {
  const auto base56 = base56_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_fiftytwo_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_export(
          base56,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_manifest(
              base56));
  CHECK(out.ok());
  CHECK(out.stages.size() == 54);
  return out;
}


AvOffsetSvgBatchMulti3FiftyFourStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditExport
base58_fixture() {
  const auto base57 = base57_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_fiftyfour_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_export(
          base57,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_manifest(
              base57));
  CHECK(out.ok());
  CHECK(out.stages.size() == 56);
  return out;
}


AvOffsetSvgBatchMulti3FiftySixStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestExport
base59_fixture() {
  const auto base58 = base58_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_fiftysix_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_export(
          base58,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_manifest(
              base58));
  CHECK(out.ok());
  CHECK(out.stages.size() == 58);
  return out;
}


AvOffsetSvgBatchMulti3FiftyEightStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditExport
base60_fixture() {
  const auto base59 = base59_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_fiftyeight_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_export(
          base59,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_manifest(
              base59));
  CHECK(out.ok());
  CHECK(out.stages.size() == 60);
  return out;
}

AvOffsetSvgBatchMulti3SixtyStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestExport
base61_fixture() {
  const auto base60 = base60_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_sixty_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_export(
          base60,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_manifest(
              base60));
  CHECK(out.ok());
  CHECK(out.stages.size() == 62);
  return out;
}


AvOffsetSvgBatchMulti3SixtyTwoStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditExport
base62_fixture() {
  const auto base61 = base61_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_sixtytwo_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_export(
          base61,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_manifest(
              base61));
  CHECK(out.ok());
  CHECK(out.stages.size() == 64);
  return out;
}


AvOffsetSvgBatchMulti3SixtyFourStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestExport
base63_fixture() {
  const auto base62 = base62_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_sixtyfour_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_export(
          base62,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_manifest(
              base62));
  CHECK(out.ok());
  CHECK(out.stages.size() == 66);
  return out;
}

AvOffsetSvgBatchMulti3SixtySixStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditExport
base64_fixture() {
  const auto base63 = base63_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_sixtysix_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_export(
          base63,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_manifest(
              base63));
  CHECK(out.ok());
  CHECK(out.stages.size() == 68);
  return out;
}


AvOffsetSvgBatchMulti3SixtyEightStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestExport
base65_fixture() {
  const auto base64 = base64_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_sixtyeight_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_export(
          base64,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_manifest(
              base64));
  CHECK(out.ok());
  CHECK(out.stages.size() == 70);
  return out;
}

AvOffsetSvgBatchMulti3SeventyStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditExport
base66_fixture() {
  const auto base65 = base65_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_seventy_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_export(
          base65,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_manifest(
              base65));
  CHECK(out.ok());
  CHECK(out.stages.size() == 72);
  return out;
}


AvOffsetSvgBatchMulti3SeventyTwoStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestExport
base67_fixture() {
  const auto base66 = base66_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_seventytwo_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_export(
          base66,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_manifest(
              base66));
  CHECK(out.ok());
  CHECK(out.stages.size() == 74);
  return out;
}

AvOffsetSvgBatchMulti3SeventyFourStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditExport
base68_fixture() {
  const auto base67 = base67_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_seventyfour_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_export(
          base67,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_manifest(
              base67));
  CHECK(out.ok());
  CHECK(out.stages.size() == 76);
  return out;
}

AvOffsetSvgBatchMulti3SeventySixStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestExport
base69_fixture() {
  const auto base68 = base68_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_seventysix_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_export(
          base68,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_manifest(
              base68));
  CHECK(out.ok());
  CHECK(out.stages.size() == 78);
  return out;
}

AvOffsetSvgBatchMulti3SeventyEightStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditExport
base70_fixture() {
  const auto base69 = base69_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_seventyeight_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_export(
          base69,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_manifest(
              base69));
  CHECK(out.ok());
  CHECK(out.stages.size() == 80);
  return out;
}


AvOffsetSvgBatchMulti3EightyStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestExport
base71_fixture() {
  const auto base70 = base70_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_eighty_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_export(
          base70,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest_manifest(
              base70));
  CHECK(out.ok());
  CHECK(out.stages.size() == 82);
  return out;
}


AvOffsetSvgBatchMulti3EightyTwoStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditExport
base72_fixture() {
  const auto base71 = base71_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_eighty_two_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_export(
          base71,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest_audit_manifest(
              base71));
  CHECK(out.ok());
  CHECK(out.stages.size() == 84);
  return out;
}

AvOffsetSvgBatchMulti3EightyFourStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestExport
base73_fixture() {
  const auto base72 = base72_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_eighty_four_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_export(
          base72,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest_audit_digest_manifest(
              base72));
  CHECK(out.ok());
  CHECK(out.stages.size() == 86);
  return out;
}


AvOffsetSvgBatchMulti3EightySixStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestExport
base74_fixture() {
  const auto base73 = base73_fixture();
  auto out =
      cross_check_av_offset_svg_batch_multi3_eighty_six_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_export(
          base73,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest_audit_digest_manifest(
              base73));
  CHECK(out.ok());
  CHECK(out.stages.size() == 88);
  return out;
}



Advance75M10Result base75_fixture() {
  const auto base74 = base74_fixture();
  auto out = cross_check_av_offset_svg_batch_multi3_eighty_eight_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_export(
      base74, build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest_audit_digest_audit_digest_manifest(base74));
  CHECK(out.ok());
  CHECK(out.stages.size() == 90);
  return out;
}

Advance76M10Result base76_fixture() {
  const auto base75 = base75_fixture();
  auto out = cross_check_advance76_m10_digest_export(
      base75, build_advance76_m10_manifest(base75));
  CHECK(out.ok());
  CHECK(out.stages.size() == 92);
  return out;
}

Advance77M10Result base77_fixture() {
  const auto base76 = base76_fixture();
  auto out = cross_check_advance77_m10_digest_export(
      base76, build_advance77_m10_manifest(base76));
  CHECK(out.ok());
  CHECK(out.stages.size() == 94);
  return out;
}

Advance78M10Result base78_fixture() {
  const auto base77 = base77_fixture();
  auto out = cross_check_advance78_m10_digest_export(
      base77, build_advance78_m10_manifest(base77));
  CHECK(out.ok());
  CHECK(out.stages.size() == 96);
  return out;
}

Advance79M10Result base79_fixture() {
  const auto base78 = base78_fixture();
  auto out = cross_check_advance79_m10_digest_export(
      base78, build_advance79_m10_manifest(base78));
  CHECK(out.ok());
  CHECK(out.stages.size() == 98);
  return out;
}

Advance80M10Result base80_fixture() {
  const auto base79 = base79_fixture();
  auto out = cross_check_advance80_m10_digest_export(
      base79, build_advance80_m10_manifest(base79));
  CHECK(out.ok());
  CHECK(out.stages.size() == 100);
  return out;
}

Advance81M10Result base81_fixture() {
  const auto base80 = base80_fixture();
  auto out = cross_check_advance81_m10_digest_export(
      base80, build_advance81_m10_manifest(base80));
  CHECK(out.ok());
  CHECK(out.stages.size() == 102);
  return out;
}

Advance82M10Result base82_fixture() {
  const auto base81 = base81_fixture();
  auto out = cross_check_advance82_m10_digest_export(
      base81, build_advance82_m10_manifest(base81));
  CHECK(out.ok());
  CHECK(out.stages.size() == 104);
  return out;
}

Advance83M10Result base83_fixture() {
  const auto base82 = base82_fixture();
  auto out = cross_check_advance83_m10_digest_export(
      base82, build_advance83_m10_manifest(base82));
  CHECK(out.ok());
  CHECK(out.stages.size() == 106);
  return out;
}


Advance84M10Result base84_fixture() {
  const auto base83 = base83_fixture();
  auto out = cross_check_advance84_m10_digest_export(
      base83, build_advance84_m10_manifest(base83));
  CHECK(out.ok());
  CHECK(out.stages.size() == 108);
  return out;
}

Advance85M10Result base85_fixture() {
  const auto base84 = base84_fixture();
  auto out = cross_check_advance85_m10_digest_export(
      base84, build_advance85_m10_manifest(base84));
  CHECK(out.ok());
  CHECK(out.stages.size() == 110);
  return out;
}

Advance86M10Result base86_fixture() {
  const auto base85 = base85_fixture();
  auto out = cross_check_advance86_m10_digest_export(
      base85, build_advance86_m10_manifest(base85));
  CHECK(out.ok());
  CHECK(out.stages.size() == 112);
  return out;
}

Advance87M10Result base87_fixture() {
  const auto base86 = base86_fixture();
  auto out = cross_check_advance87_m10_digest_export(
      base86, build_advance87_m10_manifest(base86));
  CHECK(out.ok());
  CHECK(out.stages.size() == 114);
  return out;
}

Advance88M10Result base88_fixture() {
  const auto base87 = base87_fixture();
  auto out = cross_check_advance88_m10_digest_export(
      base87, build_advance88_m10_manifest(base87));
  CHECK(out.ok());
  CHECK(out.stages.size() == 116);
  return out;
}

Advance89M10Result base89_fixture() {
  const auto base88 = base88_fixture();
  Advance89M10Result out;
  out = cross_check_advance89_m10_digest_export(
      base88, build_advance89_m10_manifest(base88));
  CHECK(out.ok());
  CHECK(out.stages.size() == 118);
  return out;
}


Advance90M10Result base90_fixture() {
  Advance89M10Result base89;
  base89 = base89_fixture();
  Advance90M10Result out;
  out = cross_check_advance90_m10_digest_export(
      base89, build_advance90_m10_manifest(base89));
  CHECK(out.ok());
  CHECK(out.stages.size() == 120);
  return out;
}

Advance91M10Result base91_fixture() {
  Advance90M10Result base90;
  base90 = base90_fixture();
  Advance91M10Result out;
  out = cross_check_advance91_m10_digest_export(
      base90, build_advance91_m10_manifest(base90));
  CHECK(out.ok());
  CHECK(out.stages.size() == 122);
  return out;
}

Advance92M10Result base92_fixture() {
  Advance91M10Result base91;
  base91 = base91_fixture();
  Advance92M10Result out;
  out = cross_check_advance92_m10_digest_export(
      base91, build_advance92_m10_manifest(base91));
  CHECK(out.ok());
  CHECK(out.stages.size() == 124);
  return out;
}

Advance93M10Result base93_fixture() {
  Advance92M10Result base92;
  base92 = base92_fixture();
  Advance93M10Result out;
  out = cross_check_advance93_m10_digest_export(
      base92, build_advance93_m10_manifest(base92));
  CHECK(out.ok());
  CHECK(out.stages.size() == 126);
  return out;
}

Advance94M10Result base94_fixture() {
  Advance93M10Result base93;
  base93 = base93_fixture();
  Advance94M10Result out;
  out = cross_check_advance94_m10_digest_export(
      base93, build_advance94_m10_manifest(base93));
  CHECK(out.ok());
  CHECK(out.stages.size() == 128);
  return out;
}

Advance95M10Result base95_fixture() {
  Advance94M10Result base94;
  base94 = base94_fixture();
  Advance95M10Result out;
  out = cross_check_advance95_m10_digest_export(
      base94, build_advance95_m10_manifest(base94));
  CHECK(out.ok());
  CHECK(out.stages.size() == 130);
  return out;
}

Advance96M10Result base96_fixture() {
  Advance95M10Result base95;
  base95 = base95_fixture();
  Advance96M10Result out;
  out = cross_check_advance96_m10_digest_export(
      base95, build_advance96_m10_manifest(base95));
  CHECK(out.ok());
  CHECK(out.stages.size() == 132);
  return out;
}

Advance97M10Result base97_fixture() {
  Advance96M10Result base96;
  base96 = base96_fixture();
  Advance97M10Result out;
  out = cross_check_advance97_m10_digest_export(
      base96, build_advance97_m10_manifest(base96));
  CHECK(out.ok());
  CHECK(out.stages.size() == 134);
  return out;
}

Advance98M10Result base98_fixture() {
  Advance97M10Result base97;
  base97 = base97_fixture();
  Advance98M10Result out;
  out = cross_check_advance98_m10_digest_export(
      base97, build_advance98_m10_manifest(base97));
  CHECK(out.ok());
  CHECK(out.stages.size() == 136);
  return out;
}

Advance99M10Result base99_fixture() {
  Advance98M10Result base98;
  base98 = base98_fixture();
  Advance99M10Result out;
  out = cross_check_advance99_m10_digest_export(
      base98, build_advance99_m10_manifest(base98));
  CHECK(out.ok());
  CHECK(out.stages.size() == 138);
  return out;
}

Advance100M10Result base100_fixture() {
  Advance99M10Result base99;
  base99 = base99_fixture();
  Advance100M10Result out;
  out = cross_check_advance100_m10_digest_export(
      base99, build_advance100_m10_manifest(base99));
  CHECK(out.ok());
  CHECK(out.stages.size() == 140);
  return out;
}


Advance101M10Result base101_fixture() {
  Advance100M10Result base100;
  base100 = base100_fixture();
  Advance101M10Result out;
  out = cross_check_advance101_m10_digest_export(
      base100, build_advance101_m10_manifest(base100));
  CHECK(out.ok());
  CHECK(out.stages.size() == 142);
  return out;
}

Advance102M10Result base102_fixture() {
  Advance101M10Result base101;
  base101 = base101_fixture();
  Advance102M10Result out;
  out = cross_check_advance102_m10_digest_export(
      base101, build_advance102_m10_manifest(base101));
  CHECK(out.ok());
  CHECK(out.stages.size() == 144);
  return out;
}

Advance103M10Result base103_fixture() {
  Advance102M10Result base102;
  base102 = base102_fixture();
  Advance103M10Result out;
  out = cross_check_advance103_m10_digest_export(
      base102, build_advance103_m10_manifest(base102));
  CHECK(out.ok());
  CHECK(out.stages.size() == 146);
  return out;
}

Advance104M10Result base104_fixture() {
  Advance103M10Result base103;
  base103 = base103_fixture();
  Advance104M10Result out;
  out = cross_check_advance104_m10_digest_export(
      base103, build_advance104_m10_manifest(base103));
  CHECK(out.ok());
  CHECK(out.stages.size() == 148);
  return out;
}


Advance105M10Result base105_fixture() {
  Advance104M10Result base104;
  base104 = base104_fixture();
  Advance105M10Result out;
  out = cross_check_advance105_m10_digest_export(
      base104, build_advance105_m10_manifest(base104));
  CHECK(out.ok());
  CHECK(out.stages.size() == 150);
  return out;
}

Advance106M10Result base106_fixture() {
  Advance105M10Result base105;
  base105 = base105_fixture();
  Advance106M10Result out;
  out = cross_check_advance106_m10_digest_export(
      base105, build_advance106_m10_manifest(base105));
  CHECK(out.ok());
  CHECK(out.stages.size() == 152);
  return out;
}

Advance107M10Result base107_fixture() {
  Advance106M10Result base106;
  base106 = base106_fixture();
  Advance107M10Result out;
  out = cross_check_advance107_m10_digest_export(
      base106, build_advance107_m10_manifest(base106));
  CHECK(out.ok());
  CHECK(out.stages.size() == 154);
  return out;
}

Advance108M10Result base108_fixture() {
  Advance107M10Result base107;
  base107 = base107_fixture();
  Advance108M10Result out;
  out = cross_check_advance108_m10_digest_export(
      base107, build_advance108_m10_manifest(base107));
  CHECK(out.ok());
  CHECK(out.stages.size() == 156);
  return out;
}

Advance109M10Result base109_fixture() {
  Advance108M10Result base108;
  base108 = base108_fixture();
  Advance109M10Result out;
  out = cross_check_advance109_m10_digest_export(
      base108, build_advance109_m10_manifest(base108));
  CHECK(out.ok());
  CHECK(out.stages.size() == 158);
  return out;
}


Advance110M10Result base110_fixture() {
  Advance109M10Result base109;
  base109 = base109_fixture();
  Advance110M10Result out;
  out = cross_check_advance110_m10_digest_export(
      base109, build_advance110_m10_manifest(base109));
  CHECK(out.ok());
  CHECK(out.stages.size() == 160);
  return out;
}


Advance111M10Result base111_fixture() {
  Advance110M10Result base110;
  base110 = base110_fixture();
  Advance111M10Result out;
  out = cross_check_advance111_m10_digest_export(
      base110, build_advance111_m10_manifest(base110));
  CHECK(out.ok());
  CHECK(out.stages.size() == 162);
  return out;
}

Advance112M10Result base112_fixture() {
  Advance111M10Result base111;
  base111 = base111_fixture();
  Advance112M10Result out;
  out = cross_check_advance112_m10_digest_export(
      base111, build_advance112_m10_manifest(base111));
  CHECK(out.ok());
  CHECK(out.stages.size() == 164);
  return out;
}


Advance113M10Result base113_fixture() {
  Advance112M10Result base112;
  base112 = base112_fixture();
  Advance113M10Result out;
  out = cross_check_advance113_m10_digest_export(
      base112, build_advance113_m10_manifest(base112));
  CHECK(out.ok());
  CHECK(out.stages.size() == 166);
  return out;
}

Advance114M10Result base114_fixture() {
  Advance113M10Result base113;
  base113 = base113_fixture();
  Advance114M10Result out;
  out = cross_check_advance114_m10_digest_export(
      base113, build_advance114_m10_manifest(base113));
  CHECK(out.ok());
  CHECK(out.stages.size() == 168);
  return out;
}

Advance115M10Result base115_fixture() {
  Advance114M10Result base114;
  base114 = base114_fixture();
  Advance115M10Result out;
  out = cross_check_advance115_m10_digest_export(
      base114, build_advance115_m10_manifest(base114));
  CHECK(out.ok());
  CHECK(out.stages.size() == 170);
  return out;
}

Advance116M10Result base116_fixture() {
  Advance115M10Result base115;
  base115 = base115_fixture();
  Advance116M10Result out;
  out = cross_check_advance116_m10_digest_export(
      base115, build_advance116_m10_manifest(base115));
  CHECK(out.ok());
  CHECK(out.stages.size() == 172);
  return out;
}

Advance117M10Result base117_fixture() {
  Advance116M10Result base116;
  base116 = base116_fixture();
  Advance117M10Result out;
  out = cross_check_advance117_m10_digest_export(
      base116, build_advance117_m10_manifest(base116));
  CHECK(out.ok());
  CHECK(out.stages.size() == 174);
  return out;
}


Advance118M10Result base118_fixture() {
  Advance117M10Result base117;
  base117 = base117_fixture();
  Advance118M10Result out;
  out = cross_check_advance118_m10_digest_export(
      base117, build_advance118_m10_manifest(base117));
  CHECK(out.ok());
  CHECK(out.stages.size() == 176);
  return out;
}

Advance119M10Result base119_fixture() {
  Advance118M10Result base118;
  base118 = base118_fixture();
  Advance119M10Result out;
  out = cross_check_advance119_m10_digest_export(
      base118, build_advance119_m10_manifest(base118));
  CHECK(out.ok());
  CHECK(out.stages.size() == 178);
  return out;
}

Advance120M10Result base120_fixture() {
  Advance119M10Result base119;
  base119 = base119_fixture();
  Advance120M10Result out;
  out = cross_check_advance120_m10_digest_export(
      base119, build_advance120_m10_manifest(base119));
  CHECK(out.ok());
  CHECK(out.stages.size() == 180);
  return out;
}

Advance121M10Result base121_fixture() {
  Advance120M10Result base120;
  base120 = base120_fixture();
  Advance121M10Result out;
  out = cross_check_advance121_m10_digest_export(
      base120, build_advance121_m10_manifest(base120));
  CHECK(out.ok());
  CHECK(out.stages.size() == 182);
  return out;
}


Advance122M10Result base122_fixture() {
  Advance121M10Result base121;
  base121 = base121_fixture();
  Advance122M10Result out;
  out = cross_check_advance122_m10_digest_export(
      base121, build_advance122_m10_manifest(base121));
  CHECK(out.ok());
  CHECK(out.stages.size() == 184);
  return out;
}

Advance123M10Result base123_fixture() {
  Advance122M10Result base122;
  base122 = base122_fixture();
  Advance123M10Result out;
  out = cross_check_advance123_m10_digest_export(
      base122, build_advance123_m10_manifest(base122));
  CHECK(out.ok());
  CHECK(out.stages.size() == 186);
  return out;
}

Advance124M10Result base124_fixture() {
  Advance123M10Result base123;
  base123 = base123_fixture();
  Advance124M10Result out;
  out = cross_check_advance124_m10_digest_export(
      base123, build_advance124_m10_manifest(base123));
  CHECK(out.ok());
  CHECK(out.stages.size() == 188);
  return out;
}

Advance125M10Result base125_fixture() {
  Advance124M10Result base124;
  base124 = base124_fixture();
  Advance125M10Result out;
  out = cross_check_advance125_m10_digest_export(
      base124, build_advance125_m10_manifest(base124));
  CHECK(out.ok());
  CHECK(out.stages.size() == 190);
  return out;
}

Advance126M10Result base126_fixture() {
  Advance125M10Result base125;
  base125 = base125_fixture();
  Advance126M10Result out;
  out = cross_check_advance126_m10_digest_export(
      base125, build_advance126_m10_manifest(base125));
  CHECK(out.ok());
  CHECK(out.stages.size() == 192);
  return out;
}

Advance127M10Result base127_fixture() {
  Advance126M10Result base126;
  base126 = base126_fixture();
  Advance127M10Result out;
  out = cross_check_advance127_m10_digest_export(
      base126, build_advance127_m10_manifest(base126));
  CHECK(out.ok());
  CHECK(out.stages.size() == 194);
  return out;
}

Advance128M10Result base128_fixture() {
  Advance127M10Result base127;
  base127 = base127_fixture();
  Advance128M10Result out;
  out = cross_check_advance128_m10_digest_export(
      base127, build_advance128_m10_manifest(base127));
  CHECK(out.ok());
  CHECK(out.stages.size() == 196);
  return out;
}

Advance129M10Result base129_fixture() {
  Advance128M10Result base128;
  base128 = base128_fixture();
  Advance129M10Result out;
  out = cross_check_advance129_m10_digest_export(
      base128, build_advance129_m10_manifest(base128));
  CHECK(out.ok());
  CHECK(out.stages.size() == 198);
  return out;
}

Advance130M10Result base130_fixture() {
  Advance129M10Result base129;
  base129 = base129_fixture();
  Advance130M10Result out;
  out = cross_check_advance130_m10_digest_export(
      base129, build_advance130_m10_manifest(base129));
  CHECK(out.ok());
  CHECK(out.stages.size() == 200);
  return out;
}

Advance131M10Result base131_fixture() {
  Advance130M10Result base130;
  base130 = base130_fixture();
  Advance131M10Result out;
  out = cross_check_advance131_m10_digest_export(
      base130, build_advance131_m10_manifest(base130));
  CHECK(out.ok());
  CHECK(out.stages.size() == 202);
  return out;
}


Advance132M10Result base132_fixture() {
  Advance131M10Result base131;
  base131 = base131_fixture();
  Advance132M10Result out;
  out = cross_check_advance132_m10_digest_export(
      base131, build_advance132_m10_manifest(base131));
  CHECK(out.ok());
  CHECK(out.stages.size() == 204);
  return out;
}


Advance133M10Result base133_fixture() {
  Advance132M10Result base132;
  base132 = base132_fixture();
  Advance133M10Result out;
  out = cross_check_advance133_m10_digest_export(
      base132, build_advance133_m10_manifest(base132));
  CHECK(out.ok());
  CHECK(out.stages.size() == 206);
  return out;
}


Advance134M10Result base134_fixture() {
  Advance133M10Result base133;
  base133 = base133_fixture();
  Advance134M10Result out;
  out = cross_check_advance134_m10_digest_export(
      base133, build_advance134_m10_manifest(base133));
  CHECK(out.ok());
  CHECK(out.stages.size() == 208);
  return out;
}

Advance135M10Result base135_fixture() {
  Advance134M10Result base134;
  base134 = base134_fixture();
  Advance135M10Result out;
  out = cross_check_advance135_m10_digest_export(
      base134, build_advance135_m10_manifest(base134));
  CHECK(out.ok());
  CHECK(out.stages.size() == 210);
  return out;
}

Advance136M10Result base136_fixture() {
  Advance135M10Result base135;
  base135 = base135_fixture();
  Advance136M10Result out;
  out = cross_check_advance136_m10_digest_export(
      base135, build_advance136_m10_manifest(base135));
  CHECK(out.ok());
  CHECK(out.stages.size() == 212);
  return out;
}

Advance137M10Result base137_fixture() {
  Advance136M10Result base136;
  base136 = base136_fixture();
  Advance137M10Result out;
  out = cross_check_advance137_m10_digest_export(
      base136, build_advance137_m10_manifest(base136));
  CHECK(out.ok());
  CHECK(out.stages.size() == 214);
  return out;
}

Advance138M10Result base138_fixture() {
  Advance137M10Result base137;
  base137 = base137_fixture();
  Advance138M10Result out;
  out = cross_check_advance138_m10_digest_export(
      base137, build_advance138_m10_manifest(base137));
  CHECK(out.ok());
  CHECK(out.stages.size() == 216);
  return out;
}

Advance139M10Result base139_fixture() {
  Advance138M10Result base138;
  base138 = base138_fixture();
  Advance139M10Result out;
  out = cross_check_advance139_m10_digest_export(
      base138, build_advance139_m10_manifest(base138));
  CHECK(out.ok());
  CHECK(out.stages.size() == 218);
  return out;
}

Advance140M10Result base140_fixture() {
  Advance139M10Result base139;
  base139 = base139_fixture();
  Advance140M10Result out;
  out = cross_check_advance140_m10_digest_export(
      base139, build_advance140_m10_manifest(base139));
  CHECK(out.ok());
  CHECK(out.stages.size() == 220);
  return out;
}

Advance141M10Result base141_fixture() {
  Advance140M10Result base140;
  base140 = base140_fixture();
  Advance141M10Result out;
  out = cross_check_advance141_m10_digest_export(
      base140, build_advance141_m10_manifest(base140));
  CHECK(out.ok());
  CHECK(out.stages.size() == 222);
  return out;
}


Advance142M10Result base142_fixture() {
  Advance141M10Result base141;
  base141 = base141_fixture();
  Advance142M10Result out;
  out = cross_check_advance142_m10_digest_export(
      base141, build_advance142_m10_manifest(base141));
  CHECK(out.ok());
  CHECK(out.stages.size() == 224);
  return out;
}

Advance143M10Result base143_fixture() {
  Advance142M10Result base142;
  base142 = base142_fixture();
  Advance143M10Result out;
  out = cross_check_advance143_m10_digest_export(
      base142, build_advance143_m10_manifest(base142));
  CHECK(out.ok());
  CHECK(out.stages.size() == 226);
  return out;
}

Advance144M10Result base144_fixture() {
  Advance143M10Result base143;
  base143 = base143_fixture();
  Advance144M10Result out;
  out = cross_check_advance144_m10_digest_export(
      base143, build_advance144_m10_manifest(base143));
  CHECK(out.ok());
  CHECK(out.stages.size() == 228);
  return out;
}

Advance145M10Result base145_fixture() {
  Advance144M10Result base144;
  base144 = base144_fixture();
  Advance145M10Result out;
  out = cross_check_advance145_m10_digest_export(
      base144, build_advance145_m10_manifest(base144));
  CHECK(out.ok());
  CHECK(out.stages.size() == 230);
  return out;
}

Advance146M10Result base146_fixture() {
  Advance145M10Result base145;
  base145 = base145_fixture();
  Advance146M10Result out;
  out = cross_check_advance146_m10_digest_export(
      base145, build_advance146_m10_manifest(base145));
  CHECK(out.ok());
  CHECK(out.stages.size() == 232);
  return out;
}

Advance147M10Result base147_fixture() {
  Advance146M10Result base146;
  base146 = base146_fixture();
  Advance147M10Result out;
  out = cross_check_advance147_m10_digest_export(
      base146, build_advance147_m10_manifest(base146));
  CHECK(out.ok());
  CHECK(out.stages.size() == 234);
  return out;
}

Advance148M10Result base148_fixture() {
  Advance147M10Result base147;
  base147 = base147_fixture();
  Advance148M10Result out;
  out = cross_check_advance148_m10_digest_export(
      base147, build_advance148_m10_manifest(base147));
  CHECK(out.ok());
  CHECK(out.stages.size() == 236);
  return out;
}

Advance149M10Result base149_fixture() {
  Advance148M10Result base148;
  base148 = base148_fixture();
  Advance149M10Result out;
  out = cross_check_advance149_m10_digest_export(
      base148, build_advance149_m10_manifest(base148));
  CHECK(out.ok());
  CHECK(out.stages.size() == 238);
  return out;
}

Advance150M10Result base150_fixture() {
  Advance149M10Result base149;
  base149 = base149_fixture();
  Advance150M10Result out;
  out = cross_check_advance150_m10_digest_export(
      base149, build_advance150_m10_manifest(base149));
  CHECK(out.ok());
  CHECK(out.stages.size() == 240);
  return out;
}

Advance151M10Result base151_fixture() {
  Advance150M10Result base150;
  base150 = base150_fixture();
  Advance151M10Result out;
  out = cross_check_advance151_m10_digest_export(
      base150, build_advance151_m10_manifest(base150));
  CHECK(out.ok());
  CHECK(out.stages.size() == 242);
  return out;
}

Advance152M10Result base152_fixture() {
  Advance151M10Result base151;
  base151 = base151_fixture();
  Advance152M10Result out;
  out = cross_check_advance152_m10_digest_export(
      base151, build_advance152_m10_manifest(base151));
  CHECK(out.ok());
  CHECK(out.stages.size() == 244);
  return out;
}

Advance153M10Result base153_fixture() {
  Advance152M10Result base;
  base = base152_fixture();
  Advance153M10Result out;
  out = cross_check_advance153_m10_digest_export(
      base, build_advance153_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 246);
  return out;
}

Advance154M10Result base154_fixture() {
  Advance153M10Result base;
  base = base153_fixture();
  Advance154M10Result out;
  out = cross_check_advance154_m10_digest_export(
      base, build_advance154_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 248);
  return out;
}

Advance155M10Result base155_fixture() {
  Advance154M10Result base;
  base = base154_fixture();
  Advance155M10Result out;
  out = cross_check_advance155_m10_digest_export(
      base, build_advance155_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 250);
  return out;
}

Advance156M10Result base156_fixture() {
  Advance155M10Result base;
  base = base155_fixture();
  Advance156M10Result out;
  out = cross_check_advance156_m10_digest_export(
      base, build_advance156_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 252);
  return out;
}

Advance157M10Result base157_fixture() {
  Advance156M10Result base;
  base = base156_fixture();
  Advance157M10Result out;
  out = cross_check_advance157_m10_digest_export(
      base, build_advance157_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 254);
  return out;
}

Advance158M10Result base158_fixture() {
  Advance157M10Result base;
  base = base157_fixture();
  Advance158M10Result out;
  out = cross_check_advance158_m10_digest_export(
      base, build_advance158_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 256);
  return out;
}

Advance159M10Result base159_fixture() {
  Advance158M10Result base;
  base = base158_fixture();
  Advance159M10Result out;
  out = cross_check_advance159_m10_digest_export(
      base, build_advance159_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 258);
  return out;
}

Advance160M10Result base160_fixture() {
  Advance159M10Result base;
  base = base159_fixture();
  Advance160M10Result out;
  out = cross_check_advance160_m10_digest_export(
      base, build_advance160_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 260);
  return out;
}

Advance161M10Result base161_fixture() {
  Advance160M10Result base;
  base = base160_fixture();
  Advance161M10Result out;
  out = cross_check_advance161_m10_digest_export(
      base, build_advance161_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 262);
  return out;
}

Advance162M10Result base162_fixture() {
  Advance161M10Result base;
  base = base161_fixture();
  Advance162M10Result out;
  out = cross_check_advance162_m10_digest_export(
      base, build_advance162_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 264);
  return out;
}


Advance163M10Result base163_fixture() {
  Advance162M10Result base;
  base = base162_fixture();
  Advance163M10Result out;
  out = cross_check_advance163_m10_digest_export(
      base, build_advance163_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 266);
  return out;
}


Advance164M10Result base164_fixture() {
  Advance163M10Result base;
  base = base163_fixture();
  Advance164M10Result out;
  out = cross_check_advance164_m10_digest_export(
      base, build_advance164_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 268);
  return out;
}


Advance165M10Result base165_fixture() {
  Advance164M10Result base;
  base = base164_fixture();
  Advance165M10Result out;
  out = cross_check_advance165_m10_digest_export(
      base, build_advance165_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 270);
  return out;
}

Advance166M10Result base166_fixture() {
  Advance165M10Result base;
  base = base165_fixture();
  Advance166M10Result out;
  out = cross_check_advance166_m10_digest_export(
      base, build_advance166_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 272);
  return out;
}

Advance167M10Result base167_fixture() {
  Advance166M10Result base;
  base = base166_fixture();
  Advance167M10Result out;
  out = cross_check_advance167_m10_digest_export(
      base, build_advance167_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 274);
  return out;
}

Advance168M10Result base168_fixture() {
  Advance167M10Result base;
  base = base167_fixture();
  Advance168M10Result out;
  out = cross_check_advance168_m10_digest_export(
      base, build_advance168_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 276);
  return out;
}

Advance169M10Result base169_fixture() {
  Advance168M10Result base;
  base = base168_fixture();
  Advance169M10Result out;
  out = cross_check_advance169_m10_digest_export(
      base, build_advance169_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 278);
  return out;
}

Advance170M10Result base170_fixture() {
  Advance169M10Result base;
  base = base169_fixture();
  Advance170M10Result out;
  out = cross_check_advance170_m10_digest_export(
      base, build_advance170_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 280);
  return out;
}

Advance171M10Result base171_fixture() {
  Advance170M10Result base;
  base = base170_fixture();
  Advance171M10Result out;
  out = cross_check_advance171_m10_digest_export(
      base, build_advance171_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 282);
  return out;
}

Advance172M10Result base172_fixture() {
  Advance171M10Result base;
  base = base171_fixture();
  Advance172M10Result out;
  out = cross_check_advance172_m10_digest_export(
      base, build_advance172_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 284);
  return out;
}

Advance173M10Result base173_fixture() {
  Advance172M10Result base;
  base = base172_fixture();
  Advance173M10Result out;
  out = cross_check_advance173_m10_digest_export(
      base, build_advance173_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 286);
  return out;
}


Advance174M10Result base174_fixture() {
  Advance173M10Result base;
  base = base173_fixture();
  Advance174M10Result out;
  out = cross_check_advance174_m10_digest_export(
      base, build_advance174_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 288);
  return out;
}


Advance175M10Result base175_fixture() {
  Advance174M10Result base;
  base = base174_fixture();
  Advance175M10Result out;
  out = cross_check_advance175_m10_digest_export(
      base, build_advance175_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 290);
  return out;
}


Advance176M10Result base176_fixture() {
  Advance175M10Result base;
  base = base175_fixture();
  Advance176M10Result out;
  out = cross_check_advance176_m10_digest_export(
      base, build_advance176_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 292);
  return out;
}


Advance177M10Result base177_fixture() {
  Advance176M10Result base;
  base = base176_fixture();
  Advance177M10Result out;
  out = cross_check_advance177_m10_digest_export(
      base, build_advance177_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 294);
  return out;
}

Advance178M10Result base178_fixture() {
  Advance177M10Result base;
  base = base177_fixture();
  Advance178M10Result out;
  out = cross_check_advance178_m10_digest_export(
      base, build_advance178_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 296);
  return out;
}

Advance179M10Result base179_fixture() {
  Advance178M10Result base;
  base = base178_fixture();
  Advance179M10Result out;
  out = cross_check_advance179_m10_digest_export(
      base, build_advance179_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 298);
  return out;
}


Advance180M10Result base180_fixture() {
  Advance179M10Result base;
  base = base179_fixture();
  Advance180M10Result out;
  out = cross_check_advance180_m10_digest_export(
      base, build_advance180_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 300);
  return out;
}

Advance181M10Result base181_fixture() {
  Advance180M10Result base;
  base = base180_fixture();
  Advance181M10Result out;
  out = cross_check_advance181_m10_digest_export(
      base, build_advance181_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 302);
  return out;
}

Advance182M10Result base182_fixture() {
  Advance181M10Result base;
  base = base181_fixture();
  Advance182M10Result out;
  out = cross_check_advance182_m10_digest_export(
      base, build_advance182_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 304);
  return out;
}

Advance183M10Result base183_fixture() {
  Advance182M10Result base;
  base = base182_fixture();
  Advance183M10Result out;
  out = cross_check_advance183_m10_digest_export(
      base, build_advance183_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 306);
  return out;
}

Advance184M10Result base184_fixture() {
  Advance183M10Result base;
  base = base183_fixture();
  Advance184M10Result out;
  out = cross_check_advance184_m10_digest_export(
      base, build_advance184_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 308);
  return out;
}

Advance185M10Result base185_fixture() {
  Advance184M10Result base;
  base = base184_fixture();
  Advance185M10Result out;
  out = cross_check_advance185_m10_digest_export(
      base, build_advance185_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 310);
  return out;
}

Advance186M10Result base186_fixture() {
  Advance185M10Result base;
  base = base185_fixture();
  Advance186M10Result out;
  out = cross_check_advance186_m10_digest_export(
      base, build_advance186_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 312);
  return out;
}


Advance187M10Result base187_fixture() {
  Advance186M10Result base;
  base = base186_fixture();
  Advance187M10Result out;
  out = cross_check_advance187_m10_digest_export(
      base, build_advance187_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 314);
  return out;
}

Advance188M10Result base188_fixture() {
  Advance187M10Result base;
  base = base187_fixture();
  Advance188M10Result out;
  out = cross_check_advance188_m10_digest_export(
      base, build_advance188_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 316);
  return out;
}

Advance189M10Result base189_fixture() {
  Advance188M10Result base;
  base = base188_fixture();
  auto out = cross_check_advance189_m10_digest_export(
      base, build_advance189_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 318);
  return out;
}

Advance190M10Result base190_fixture() {
  Advance189M10Result base;
  base = base189_fixture();
  auto out = cross_check_advance190_m10_digest_export(
      base, build_advance190_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 320);
  return out;
}

Advance191M10Result base191_fixture() {
  Advance190M10Result base;
  base = base190_fixture();
  auto out = cross_check_advance191_m10_digest_export(
      base, build_advance191_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 322);
  return out;
}

Advance192M10Result base192_fixture() {
  Advance191M10Result base;
  base = base191_fixture();
  auto out = cross_check_advance192_m10_digest_export(
      base, build_advance192_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 324);
  return out;
}

Advance193M10Result base193_fixture() {
  Advance192M10Result base;
  base = base192_fixture();
  auto out = cross_check_advance193_m10_digest_export(
      base, build_advance193_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 326);
  return out;
}


Advance194M10Result base194_fixture() {
  Advance193M10Result base;
  base = base193_fixture();
  auto out = cross_check_advance194_m10_digest_export(
      base, build_advance194_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 328);
  return out;
}

Advance195M10Result base195_fixture() {
  Advance194M10Result base;
  base = base194_fixture();
  auto out = cross_check_advance195_m10_digest_export(
      base, build_advance195_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 330);
  return out;
}


Advance196M10Result base196_fixture() {
  Advance195M10Result base;
  base = base195_fixture();
  auto out = cross_check_advance196_m10_digest_export(
      base, build_advance196_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 332);
  return out;
}

Advance197M10Result base197_fixture() {
  Advance196M10Result base;
  base = base196_fixture();
  auto out = cross_check_advance197_m10_digest_export(
      base, build_advance197_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 334);
  return out;
}

Advance198M10Result base198_fixture() {
  Advance197M10Result base;
  base = base197_fixture();
  auto out = cross_check_advance198_m10_digest_export(
      base, build_advance198_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 336);
  return out;
}

Advance199M10Result base199_fixture() {
  Advance198M10Result base;
  base = base198_fixture();
  auto out = cross_check_advance199_m10_digest_export(
      base, build_advance199_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 338);
  return out;
}

Advance200M10Result base200_fixture() {
  Advance199M10Result base;
  base = base199_fixture();
  auto out = cross_check_advance200_m10_digest_export(
      base, build_advance200_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 340);
  return out;
}

Advance201M10Result base201_fixture() {
  Advance200M10Result base;
  base = base200_fixture();
  Advance201M10Result out;
  out = cross_check_advance201_m10_digest_export(
      base, build_advance201_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 342);
  return out;
}

Advance202M10Result base202_fixture() {
  Advance201M10Result base;
  base = base201_fixture();
  Advance202M10Result out;
  out = cross_check_advance202_m10_digest_export(
      base, build_advance202_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 344);
  return out;
}

Advance203M10Result base203_fixture() {
  Advance202M10Result base;
  base = base202_fixture();
  Advance203M10Result out;
  out = cross_check_advance203_m10_digest_export(
      base, build_advance203_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 346);
  return out;
}

Advance204M10Result base204_fixture() {
  Advance203M10Result base;
  base = base203_fixture();
  Advance204M10Result out;
  out = cross_check_advance204_m10_digest_export(
      base, build_advance204_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 348);
  return out;
}

Advance205M10Result base205_fixture() {
  Advance204M10Result base;
  base = base204_fixture();
  Advance205M10Result out;
  out = cross_check_advance205_m10_digest_export(
      base, build_advance205_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 350);
  return out;
}

Advance206M10Result base206_fixture() {
  Advance205M10Result base;
  base = base205_fixture();
  Advance206M10Result out;
  out = cross_check_advance206_m10_digest_export(
      base, build_advance206_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 352);
  return out;
}

Advance207M10Result base207_fixture() {
  Advance206M10Result base;
  base = base206_fixture();
  Advance207M10Result out;
  out = cross_check_advance207_m10_digest_export(
      base, build_advance207_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 354);
  return out;
}

Advance208M10Result base208_fixture() {
  Advance207M10Result base;
  base = base207_fixture();
  Advance208M10Result out;
  out = cross_check_advance208_m10_digest_export(
      base, build_advance208_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 356);
  return out;
}

Advance209M10Result base209_fixture() {
  Advance208M10Result base;
  base = base208_fixture();
  Advance209M10Result out;
  out = cross_check_advance209_m10_digest_export(
      base, build_advance209_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 358);
  return out;
}

Advance210M10Result base210_fixture() {
  Advance209M10Result base;
  base = base209_fixture();
  const std::string manifest =
      build_advance210_m10_manifest(base);
  Advance210M10Result out;
  out = cross_check_advance210_m10_digest_export(
      base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 360);
  return out;
}

Advance211M10Result base211_fixture() {
  Advance210M10Result base;
  base = base210_fixture();
  const std::string manifest =
      build_advance211_m10_manifest(base);
  Advance211M10Result out;
  out = cross_check_advance211_m10_digest_export(
      base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 362);
  return out;
}


Advance212M10Result base212_fixture() {
  Advance211M10Result base;
  base = base211_fixture();
  const std::string manifest =
      build_advance212_m10_manifest(base);
  Advance212M10Result out;
  out = cross_check_advance212_m10_digest_export(
      base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 364);
  return out;
}


Advance213M10Result base213_fixture() {
  Advance212M10Result base;
  base = base212_fixture();
  const std::string manifest =
      build_advance213_m10_manifest(base);
  Advance213M10Result out;
  out = cross_check_advance213_m10_digest_export(
      base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 366);
  return out;
}


Advance214M10Result base214_fixture() {
  Advance213M10Result base;
  base = base213_fixture();
  const std::string manifest =
      build_advance214_m10_manifest(base);
  Advance214M10Result out;
  out = cross_check_advance214_m10_digest_export(
      base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 368);
  return out;
}

Advance215M10Result base215_fixture() {
  Advance214M10Result base;
  base = base214_fixture();
  const std::string manifest =
      build_advance215_m10_manifest(base);
  Advance215M10Result out;
  out = cross_check_advance215_m10_digest_export(
      base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 370);
  return out;
}

Advance216M10Result base216_fixture() {
  Advance215M10Result base;
  base = base215_fixture();
  const std::string manifest =
      build_advance216_m10_manifest(base);
  Advance216M10Result out;
  out = cross_check_advance216_m10_digest_export(
      base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 372);
  return out;
}


Advance217M10Result base217_fixture() {
  Advance216M10Result base;
  base = base216_fixture();
  const std::string manifest =
      build_advance217_m10_manifest(base);
  Advance217M10Result out;
  out = cross_check_advance217_m10_digest_export(
      base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 374);
  return out;
}


Advance218M10Result base218_fixture() {
  Advance217M10Result base;
  base = base217_fixture();
  const std::string manifest =
      build_advance218_m10_manifest(base);
  Advance218M10Result out;
  out = cross_check_advance218_m10_digest_export(
      base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 376);
  return out;
}

Advance219M10Result base219_fixture() {
  Advance218M10Result base;
  base = base218_fixture();
  const std::string manifest =
      build_advance219_m10_manifest(base);
  Advance219M10Result out;
  out = cross_check_advance219_m10_digest_export(
      base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 378);
  return out;
}

Advance220M10Result base220_fixture() {
  Advance219M10Result base;
  base = base219_fixture();
  const std::string manifest =
      build_advance220_m10_manifest(base);
  Advance220M10Result out;
  out = cross_check_advance220_m10_digest_export(
      base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 380);
  return out;
}

Advance221M10Result base221_fixture() {
  Advance220M10Result base;
  base = base220_fixture();
  const std::string manifest =
      build_advance221_m10_manifest(base);
  Advance221M10Result out;
  out = cross_check_advance221_m10_digest_export(
      base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 382);
  return out;
}

Advance222M10Result base222_fixture() {
  Advance221M10Result base;
  base = base221_fixture();
  const std::string manifest =
      build_advance222_m10_manifest(base);
  Advance222M10Result out;
  out = cross_check_advance222_m10_digest_export(
      base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 384);
  return out;
}

Advance223M10Result base223_fixture() {
  Advance222M10Result base;
  base = base222_fixture();
  const std::string manifest =
      build_advance223_m10_manifest(base);
  Advance223M10Result out;
  out = cross_check_advance223_m10_digest_export(
      base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 386);
  return out;
}

Advance224M10Result base224_fixture() {
  Advance223M10Result base;
  base = base223_fixture();
  const std::string manifest =
      build_advance224_m10_manifest(base);
  Advance224M10Result out;
  out = cross_check_advance224_m10_digest_export(
      base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 388);
  return out;
}

Advance225M10Result base225_fixture() {
  Advance224M10Result base;
  base = base224_fixture();
  const std::string manifest =
      build_advance225_m10_manifest(base);
  Advance225M10Result out;
  out = cross_check_advance225_m10_digest_export(
      base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 390);
  return out;
}

Advance226M10Result base226_fixture() {
  Advance225M10Result base;
  base = base225_fixture();
  const std::string manifest =
      build_advance226_m10_manifest(base);
  Advance226M10Result out;
  out = cross_check_advance226_m10_digest_export(
      base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 392);
  return out;
}

Advance227M10Result base227_fixture() {
  Advance226M10Result base;
  base = base226_fixture();
  const std::string manifest =
      build_advance227_m10_manifest(base);
  Advance227M10Result out;
  out = cross_check_advance227_m10_digest_export(
      base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 394);
  return out;
}

Advance228M10Result base228_fixture() {
  Advance227M10Result base;
  base = base227_fixture();
  Advance228M10Result out;
  out = cross_check_advance228_m10_digest_export(
      base, build_advance228_m10_manifest(base));
  CHECK(out.ok());
  return out;
}


Advance229M10Result base229_fixture() {
  Advance228M10Result base;
  base = base228_fixture();
  Advance229M10Result out;
  out = cross_check_advance229_m10_digest_export(
      base, build_advance229_m10_manifest(base));
  CHECK(out.ok());
  return out;
}


Advance230M10Result base230_fixture() {
  Advance229M10Result base;
  base = base229_fixture();
  Advance230M10Result out;
  out = cross_check_advance230_m10_digest_export(
      base, build_advance230_m10_manifest(base));
  CHECK(out.ok());
  return out;
}


Advance231M10Result base231_fixture() {
  Advance230M10Result base;
  base = base230_fixture();
  Advance231M10Result out;
  out = cross_check_advance231_m10_digest_export(
      base, build_advance231_m10_manifest(base));
  CHECK(out.ok());
  return out;
}

Advance232M10Result base232_fixture() {
  Advance231M10Result base;
  base = base231_fixture();
  Advance232M10Result out;
  out = cross_check_advance232_m10_digest_export(
      base, build_advance232_m10_manifest(base));
  CHECK(out.ok());
  return out;
}

Advance233M10Result base233_fixture() {
  Advance232M10Result base;
  base = base232_fixture();
  auto out = cross_check_advance233_m10_digest_export(
      base, build_advance233_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 406);
  return out;
}

Advance234M10Result base234_fixture() {
  Advance233M10Result base;
  base = base233_fixture();
  Advance234M10Result out;
  out = cross_check_advance234_m10_digest_export(
      base, build_advance234_m10_manifest(base));
  CHECK(out.ok());
  return out;
}

Advance235M10Result base235_fixture() {
  Advance234M10Result base;
  base = base234_fixture();
  Advance235M10Result out;
  out = cross_check_advance235_m10_digest_export(
      base, build_advance235_m10_manifest(base));
  CHECK(out.ok());
  return out;
}

Advance236M10Result base236_fixture() {
  Advance235M10Result base;
  base = base235_fixture();
  Advance236M10Result out;
  out = cross_check_advance236_m10_digest_export(
      base, build_advance236_m10_manifest(base));
  CHECK(out.ok());
  return out;
}

Advance237M10Result base237_fixture() {
  Advance237M10Result out;
  Advance236M10Result base;
  base = base236_fixture();
  out = cross_check_advance237_m10_digest_export(
      base, build_advance237_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 414);
  return out;
}

Advance238M10Result base238_fixture() {
  Advance238M10Result out;
  Advance237M10Result base;
  base = base237_fixture();
  out = cross_check_advance238_m10_digest_export(
      base, build_advance238_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 416);
  return out;
}

Advance239M10Result base239_fixture() {
  Advance239M10Result out;
  Advance238M10Result base;
  base = base238_fixture();
  out = cross_check_advance239_m10_digest_export(
      base, build_advance239_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 418);
  return out;
}

Advance240M10Result base240_fixture() {
  Advance239M10Result base;
  base = base239_fixture();
  Advance240M10Result out;
  out = cross_check_advance240_m10_digest_export(
      base, build_advance240_m10_manifest(base));
  CHECK(out.ok());
  return out;
}

Advance241M10Result base241_fixture() {
  Advance240M10Result base;
  base = base240_fixture();
  Advance241M10Result out;
  out = cross_check_advance241_m10_digest_export(
      base, build_advance241_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 422);
  return out;
}

Advance242M10Result base242_fixture() {
  Advance241M10Result base;
  base = base241_fixture();
  Advance242M10Result out;
  out = cross_check_advance242_m10_digest_export(
      base, build_advance242_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 424);
  return out;
}

Advance243M10Result base243_fixture() {
  Advance242M10Result base;
  base = base242_fixture();
  Advance243M10Result out;
  out = cross_check_advance243_m10_digest_export(
      base, build_advance243_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 426);
  return out;
}


Advance244M10Result base244_fixture() {
  Advance243M10Result base;
  base = base243_fixture();
  Advance244M10Result out;
  out = cross_check_advance244_m10_digest_export(
      base, build_advance244_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 428);
  return out;
}

Advance245M10Result base245_fixture() {
  Advance244M10Result base;
  base = base244_fixture();
  Advance245M10Result out;
  out = cross_check_advance245_m10_digest_export(
      base, build_advance245_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 430);
  return out;
}

Advance246M10Result base246_fixture() {
  Advance245M10Result base;
  base = base245_fixture();
  Advance246M10Result out;
  out = cross_check_advance246_m10_digest_export(
      base, build_advance246_m10_manifest(base));
  CHECK(out.ok());
  CHECK(out.stages.size() == 432);
  return out;
}

void test_m10_advance247_digest() {
  Advance246M10Result base;
  base = base246_fixture();
  const std::string manifest =
      build_advance247_m10_manifest(base);
  CHECK(contains(manifest, "\"stage_count\": 434"));
  CHECK(contains(manifest, "advance247_readback"));
  CHECK(contains(manifest, "advance247_cross_check"));
  Advance247M10Result out;
  out =
      cross_check_advance247_m10_digest_export(base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 434);
  CHECK(out.stages[432] ==
        "batch_index_audit_export_full_summary_audit_"
        "digest_chain_advance247_readback");
  CHECK(out.stages[433] ==
        "batch_index_audit_export_full_summary_audit_"
        "digest_chain_advance247_cross_check");
  CHECK(out.document_count == 5);
  CHECK(out.mismatched == 3);
  CHECK(out.unaffected == 2);
  CHECK(out.prev_chain_hash == base.chain_hash);
  CHECK(out.chain_hash != 0);
  CHECK(out.manifest_json == manifest);
  CHECK(out.prev_manifest_json == base.manifest_json);
  CHECK(out.lines.size() == 1);
  CHECK(contains(out.lines[0], "stages=434"));
  CHECK(contains(out.lines[0], "mismatched=3"));
  CHECK(contains(out.lines[0], "unaffected=2"));
  CHECK(contains(out.lines[0], "real_vsync=NOT_VERIFIED"));
  CHECK(contains(out.lines[0], "real_audio=NOT_VERIFIED"));
  CHECK(contains(out.lines[0], "real_gpu=NOT_VERIFIED"));
  CHECK(out.hash != 0);
}

void test_m10_advance247_export_and_refusals() {
  const fs::path dir = fs::temp_directory_path() /
      "wf_advance247_m10_digest";
  std::error_code ec;
  fs::remove_all(dir, ec);
  Advance246M10Result base;
  base = base246_fixture();
  Advance247M10Result out;
  out = export_advance247_m10_digest(base, dir);
  CHECK(out.ok());
  CHECK(out.stages.size() == 434);
  const fs::path path = dir /
      "batch_index_audit_export_full_summary_audit_"
      "digest_chain_advance247.json";
  CHECK(fs::exists(path));
  // Existing target refuses by name, never clobbers.
  Advance247M10Result again;
  again = export_advance247_m10_digest(base, dir);
  CHECK(!again.ok());
  CHECK(contains(again.error, "TARGET_EXISTS"));
  CHECK(again.lines.empty() && again.stages.empty());
  fs::remove_all(dir, ec);
  const std::string manifest =
      build_advance247_m10_manifest(base);
  // Forged handed manifest refuses by name.
  std::string forged = manifest;
  forged[forged.size() / 2] ^= 1;
  Advance247M10Result bad_forged;
  bad_forged =
      cross_check_advance247_m10_digest_export(base, forged);
  CHECK(!bad_forged.ok());
  CHECK(contains(bad_forged.error,
                 "MANIFEST_BYTES_DISAGREE"));
  CHECK(bad_forged.lines.empty() &&
        bad_forged.stages.empty() &&
        bad_forged.manifest_json.empty());
  // Empty manifest refuses by name.
  Advance247M10Result bad_empty;
  bad_empty =
      cross_check_advance247_m10_digest_export(base, "");
  CHECK(!bad_empty.ok());
  CHECK(contains(bad_empty.error, "MANIFEST_EMPTY"));
  // Tampered held prev manifest refuses by name.
  Advance246M10Result tampered;
  tampered = base;
  tampered.manifest_json += " ";
  Advance247M10Result bad_prev;
  bad_prev = cross_check_advance247_m10_digest_export(
      tampered, build_advance247_m10_manifest(tampered));
  CHECK(!bad_prev.ok());
  CHECK(contains(bad_prev.error,
                 "PREV_MANIFEST_BYTES_DISAGREE"));
  CHECK(bad_prev.lines.empty() && bad_prev.stages.empty());
  // Shape drift refuses by name.
  Advance246M10Result drift;
  drift = base;
  drift.mismatched = 2;
  Advance247M10Result bad_shape;
  bad_shape =
      cross_check_advance247_m10_digest_export(drift, manifest);
  CHECK(!bad_shape.ok());
  CHECK(contains(bad_shape.error, "BASE_SHAPE"));
  Advance246M10Result drift2;
  drift2 = base;
  drift2.stages.pop_back();
  Advance247M10Result bad_shape2;
  bad_shape2 =
      cross_check_advance247_m10_digest_export(drift2, manifest);
  CHECK(!bad_shape2.ok() &&
        contains(bad_shape2.error, "BASE_SHAPE"));
  // Refused base.
  Advance246M10Result refused;
  refused = base;
  refused.error = "M10_X_REFUSED";
  Advance247M10Result bad_base;
  bad_base =
      cross_check_advance247_m10_digest_export(refused, manifest);
  CHECK(!bad_base.ok() &&
        contains(bad_base.error, "BASE_REFUSED"));
  // Export with tampered base removes the file it wrote.
  const fs::path dir2 = fs::temp_directory_path() /
      "wf_advance247_m10_tamper";
  fs::remove_all(dir2, ec);
  Advance247M10Result bad_export;
  bad_export =
      export_advance247_m10_digest(tampered, dir2);
  CHECK(!bad_export.ok());
  CHECK(!fs::exists(dir2 /
      "batch_index_audit_export_full_summary_audit_"
      "digest_chain_advance247.json"));
  fs::remove_all(dir2, ec);
}

int run_all() {
  test_m9_rotate45_fresh();
  test_m9_refusals();
  test_m10_advance247_digest();
  test_m10_advance247_export_and_refusals();
  std::printf("advance247 m9m10: %d checks, %d failures\n",
              g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
}  // namespace

// The held-result fixture chain nests one result
// struct per advance layer by value; at advance235
// the default 8MB main-thread stack overflows
// (observed segfault at advance175 fixture
// nesting depth), so the suite runs on a
// worker thread with a 512MB stack. Checks and
// fixtures are unchanged.
int main() {
#if defined(_WIN32)
  auto entry = [](void*) -> DWORD {
    return static_cast<DWORD>(run_all());
  };
  HANDLE thread = CreateThread(
      nullptr, 512u * 1024u * 1024u, entry, nullptr,
      STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
  if (thread == nullptr) return run_all();
  WaitForSingleObject(thread, INFINITE);
  DWORD result = 1;
  GetExitCodeThread(thread, &result);
  CloseHandle(thread);
  return static_cast<int>(result);
#else
  pthread_attr_t attr;
  pthread_attr_init(&attr);
  pthread_attr_setstacksize(&attr, 512u * 1024u * 1024u);
  pthread_t thread;
  void* result = nullptr;
  auto entry = [](void*) -> void* {
    return reinterpret_cast<void*>(
        static_cast<std::intptr_t>(run_all()));
  };
  if (pthread_create(&thread, &attr, entry, nullptr) != 0)
    return run_all();
  pthread_join(thread, &result);
  pthread_attr_destroy(&attr);
  return static_cast<int>(
      reinterpret_cast<std::intptr_t>(result));
#endif
}
