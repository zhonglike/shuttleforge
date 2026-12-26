// M8-M11 advance ninety-third-cut C-group tests
// (2026-12-26): M9 fourteen-round rotation closure
// summary over 56 pinned records (indices 0..55,
// 14 rounds x 4 categories, observation values
// replayed explicitly real_encode=false, held
// recomputed 56/56, guarantees 28/28 never
// upgraded, max window 2915072 index 9, min PSNR
// 34.23 index 52, fourteenth round rotation
// 52 synthetic 1844176/34.23 guarantees=true,
// 53 camera 1902368/50.07 false, 54 beach
// 1440416/50.22 true, 55 fresh 2445352/40.79
// false, frame-source disclosure caliber
// unchanged, legacy red 3031632 retained
// held=false, any record drift refuses by name
// with no lines; summary only this cut, no new
// encode, no_new_encode_this_cut=true written
// out, hardware encode NOT_VERIFIED), M10
// advance92 one-hundred-twenty-four stages joined
// to the summary-audit digest chain read-back
// layer (one-hundred-twenty-six stages, manifest
// exported to its own directory and read back,
// handed bytes crossed byte for byte, held prev
// manifest rebuilt and crossed, mismatched=3
// unaffected=2; forged manifest/prev and an
// existing target refuse by name with no
// lines/stages/JSON, no half product).
// Held-result fixtures are shape fixtures joined
// through the real advance53..91 layers.
// Self-contained main (single TU, no Catch). CPU
// software layer only; real GPU / vsync / audio /
// hardware encode NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance93_m9m10.cpp -pthread
//   -o /tmp/t93m9m10
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance93_m9m10.h"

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

// ---- M9 fourteen-round closure summary ----
void test_m9_closure() {
  const auto records = vbv_rotate_fourteen_closure_pinned_records();
  CHECK(records.size() == 56);
  CHECK(kVbvRotateFourteenClosureRecords == 56);
  CHECK(kVbvRotateFourteenClosureRounds == 14);
  for (std::size_t i = 0; i < records.size(); ++i) {
    const auto& r = records[i];
    CHECK(r.rotation_index == static_cast<std::int64_t>(i));
    CHECK(r.category == vbv_rotate_category(r.rotation_index));
    CHECK(r.rotation_round ==
          static_cast<std::int64_t>(i / 4 + 1));
    CHECK(r.measured_window_bps <= 3'000'000);
    CHECK(r.measured_psnr_db >= 30.0);
    CHECK(r.held);
    CHECK(r.guarantees_window_cap ==
          (r.vbv_bound_bps <= 3'000'000));
  }
  CHECK(records[0].category == "synthetic_static");
  CHECK(records[0].measured_window_bps == 420'000);
  CHECK(records[31].category == "camera_fresh_rerender");
  CHECK(records[31].measured_window_bps == 2'561'912);
  CHECK(!records[31].guarantees_window_cap);
  // Tenth round (advance69..72 real encodes,
  // replayed here; no new encode this cut).
  CHECK(records[36].category == "synthetic_static");
  CHECK(records[36].rotation_round == 10);
  CHECK(records[36].profile_name == "default_2m");
  CHECK(records[36].measured_window_bps == 1'844'752);
  CHECK(records[36].measured_psnr_db == 42.12);
  CHECK(records[36].guarantees_window_cap);
  CHECK(records[37].category == "camera_motion");
  CHECK(records[37].profile_name == "tight_2p5m");
  CHECK(records[37].measured_window_bps == 1'475'224);
  CHECK(records[37].measured_psnr_db == 46.14);
  CHECK(!records[37].guarantees_window_cap);
  CHECK(records[38].category == "beach_v17");
  CHECK(records[38].measured_window_bps == 1'212'200);
  CHECK(records[38].measured_psnr_db == 49.38);
  CHECK(records[38].guarantees_window_cap);
  CHECK(records[39].category == "camera_fresh_rerender");
  CHECK(records[39].profile_name == "tight_2p5m");
  CHECK(records[39].measured_window_bps == 2'294'056);
  CHECK(records[39].measured_psnr_db == 42.13);
  CHECK(!records[39].guarantees_window_cap);
  // Eleventh round (advance74..77 real encodes,
  // replayed here; no new encode this cut).
  CHECK(records[40].category == "synthetic_static");
  CHECK(records[40].rotation_round == 11);
  CHECK(records[40].profile_name == "default_2m");
  CHECK(records[40].measured_window_bps == 1'865'088);
  CHECK(records[40].measured_psnr_db == 37.77);
  CHECK(records[40].guarantees_window_cap);
  CHECK(records[41].category == "camera_motion");
  CHECK(records[41].profile_name == "tight_2p5m");
  CHECK(records[41].measured_window_bps == 1'263'144);
  CHECK(records[41].measured_psnr_db == 52.23);
  CHECK(!records[41].guarantees_window_cap);
  CHECK(records[42].category == "beach_v17");
  CHECK(records[42].measured_window_bps == 1'411'608);
  CHECK(records[42].measured_psnr_db == 47.26);
  CHECK(records[42].guarantees_window_cap);
  CHECK(records[43].category == "camera_fresh_rerender");
  CHECK(records[43].profile_name == "tight_2p5m");
  CHECK(records[43].measured_window_bps == 2'242'008);
  CHECK(records[43].measured_psnr_db == 41.34);
  CHECK(!records[43].guarantees_window_cap);
  // Twelfth round (advance79..82 real encodes,
  // replayed here; no new encode this cut).
  CHECK(records[44].category == "synthetic_static");
  CHECK(records[44].rotation_round == 12);
  CHECK(records[44].profile_name == "default_2m");
  CHECK(records[44].measured_window_bps == 1'974'296);
  CHECK(records[44].measured_psnr_db == 34.36);
  CHECK(records[44].guarantees_window_cap);
  CHECK(records[45].category == "camera_motion");
  CHECK(records[45].profile_name == "tight_2p5m");
  CHECK(records[45].measured_window_bps == 1'709'688);
  CHECK(records[45].measured_psnr_db == 47.80);
  CHECK(!records[45].guarantees_window_cap);
  CHECK(records[46].category == "beach_v17");
  CHECK(records[46].measured_window_bps == 1'409'408);
  CHECK(records[46].measured_psnr_db == 49.04);
  CHECK(records[46].guarantees_window_cap);
  CHECK(records[47].category == "camera_fresh_rerender");
  CHECK(records[47].profile_name == "tight_2p5m");
  CHECK(records[47].measured_window_bps == 2'237'296);
  CHECK(records[47].measured_psnr_db == 40.74);
  CHECK(!records[47].guarantees_window_cap);
  // Thirteenth round (advance84..87 real encodes,
  // replayed here; no new encode this cut).
  CHECK(records[48].category == "synthetic_static");
  CHECK(records[48].rotation_round == 13);
  CHECK(records[48].profile_name == "default_2m");
  CHECK(records[48].measured_window_bps == 1'752'480);
  CHECK(records[48].measured_psnr_db == 34.69);
  CHECK(records[48].guarantees_window_cap);
  CHECK(records[49].category == "camera_motion");
  CHECK(records[49].profile_name == "tight_2p5m");
  CHECK(records[49].measured_window_bps == 1'459'536);
  CHECK(records[49].measured_psnr_db == 54.25);
  CHECK(!records[49].guarantees_window_cap);
  CHECK(records[50].category == "beach_v17");
  CHECK(records[50].measured_window_bps == 1'658'712);
  CHECK(records[50].measured_psnr_db == 47.07);
  CHECK(records[50].guarantees_window_cap);
  CHECK(records[51].category == "camera_fresh_rerender");
  CHECK(records[51].profile_name == "tight_2p5m");
  CHECK(records[51].measured_window_bps == 2'643'912);
  CHECK(records[51].measured_psnr_db == 44.21);
  CHECK(!records[51].guarantees_window_cap);
  // Fourteenth round (advance89..92 real encodes,
  // replayed here; no new encode this cut; frame
  // source disclosure caliber unchanged: synthetic
  // derived / synthetic CPU per-frame re-render).
  CHECK(records[52].category == "synthetic_static");
  CHECK(records[52].rotation_round == 14);
  CHECK(records[52].profile_name == "default_2m");
  CHECK(records[52].measured_window_bps == 1'844'176);
  CHECK(records[52].measured_psnr_db == 34.23);
  CHECK(records[52].guarantees_window_cap);
  CHECK(records[53].category == "camera_motion");
  CHECK(records[53].profile_name == "tight_2p5m");
  CHECK(records[53].measured_window_bps == 1'902'368);
  CHECK(records[53].measured_psnr_db == 50.07);
  CHECK(!records[53].guarantees_window_cap);
  CHECK(records[54].category == "beach_v17");
  CHECK(records[54].measured_window_bps == 1'440'416);
  CHECK(records[54].measured_psnr_db == 50.22);
  CHECK(records[54].guarantees_window_cap);
  CHECK(records[55].category == "camera_fresh_rerender");
  CHECK(records[55].profile_name == "tight_2p5m");
  CHECK(records[55].measured_window_bps == 2'445'352);
  CHECK(records[55].measured_psnr_db == 40.79);
  CHECK(!records[55].guarantees_window_cap);
  const auto out = summarize_vbv_rotate_fourteen_round_closure(records);
  CHECK(out.ok());
  CHECK(out.record_count == 56);
  CHECK(out.round_count == 14);
  CHECK(out.held_count == 56);
  CHECK(out.guarantees_true_count == 28);
  CHECK(out.guarantees_false_count == 28);
  CHECK(out.max_window_bps == 2'915'072);
  CHECK(out.max_window_index == 9);
  CHECK(out.min_psnr_db == 34.23);
  CHECK(out.min_psnr_index == 52);
  CHECK(!out.real_encode);
  CHECK(out.no_new_encode_this_cut);
  CHECK(out.legacy_failure_window_bps == 3'031'632);
  CHECK(!out.legacy_held);
  CHECK(out.legacy_retained);
  CHECK(out.lines.size() == 1);
  CHECK(contains(out.lines[0], "records=56"));
  CHECK(contains(out.lines[0], "rounds=14"));
  CHECK(contains(out.lines[0], "held=56"));
  CHECK(contains(out.lines[0], "guarantees_true=28"));
  CHECK(contains(out.lines[0], "guarantees_false=28"));
  CHECK(contains(out.lines[0], "max_window_bps=2915072"));
  CHECK(contains(out.lines[0], "min_psnr_db=34.23"));
  CHECK(contains(out.lines[0], "real_encode=false"));
  CHECK(contains(out.lines[0],
                 "no_new_encode_this_cut=true"));
  CHECK(contains(out.lines[0],
                 "legacy_failure_window_bps=3031632"));
  CHECK(contains(out.lines[0], "legacy_retained=true"));
  CHECK(contains(out.lines[0], "hardware_encode=NOT_VERIFIED"));
  CHECK(out.hash != 0);
  const auto again =
      summarize_vbv_rotate_fourteen_round_closure(records);
  CHECK(again.hash == out.hash);
}

void test_m9_closure_refusals() {
  const auto records = vbv_rotate_fourteen_closure_pinned_records();
  auto expect_refuse = [](std::vector<VbvRotateClosureRecord> recs,
                          const char* needle) {
    const auto out = summarize_vbv_rotate_fourteen_round_closure(recs);
    CHECK(!out.ok());
    CHECK(contains(out.error, needle));
    CHECK(out.lines.empty());
    CHECK(out.hash == 0);
    CHECK(!out.real_encode && out.no_new_encode_this_cut);
    CHECK(out.legacy_failure_window_bps == 3'031'632);
    CHECK(!out.legacy_held && out.legacy_retained);
  };
  expect_refuse({}, "RECORD_COUNT");
  expect_refuse({records.begin(), records.end() - 1},
                "RECORD_COUNT");
  { auto r = records; r.push_back(r.back());
    expect_refuse(r, "RECORD_COUNT"); }
  { auto r = records; r[5].rotation_index = 6;
    expect_refuse(r, "field=rotation_index"); }
  { auto r = records; r[5].category = "beach_v17";
    expect_refuse(r, "field=category"); }
  { auto r = records; r[5].rotation_round = 1;
    expect_refuse(r, "field=rotation_round"); }
  { auto r = records; r[5].profile_name = "default_2m";
    expect_refuse(r, "field=profile_name"); }
  { auto r = records; r[5].vbv_bound_bps = 3'000'000;
    expect_refuse(r, "field=vbv_bound_bps"); }
  { auto r = records; r[5].guarantees_window_cap = true;
    expect_refuse(r, "field=guarantees_window_cap"); }
  { auto r = records; r[5].measured_window_bps = 3'031'632;
    expect_refuse(r, "field=measured_window_bps"); }
  { auto r = records; r[5].measured_psnr_db = 29.99;
    expect_refuse(r, "field=measured_psnr_db"); }
  { auto r = records; r[5].held = false;
    expect_refuse(r, "field=held"); }
  { auto r = records;
    std::swap(r[0], r[1]);
    expect_refuse(r, "RECORD_DRIFT"); }
  // Tenth-round drift refuses by name too:
  // guarantees upgrade on the fresh record and a
  // legacy-red window on the synthetic record.
  { auto r = records; r[39].guarantees_window_cap = true;
    expect_refuse(r, "field=guarantees_window_cap"); }
  { auto r = records; r[36].measured_window_bps = 3'031'632;
    expect_refuse(r, "field=measured_window_bps"); }
  { auto r = records; r[38].held = false;
    expect_refuse(r, "field=held"); }
  { auto r = records; r[37].measured_psnr_db = 46.15;
    expect_refuse(r, "field=measured_psnr_db"); }
  // Eleventh-round drift refuses by name too:
  // guarantees upgrade on the fresh record and a
  // legacy-red window on the synthetic record.
  { auto r = records; r[43].guarantees_window_cap = true;
    expect_refuse(r, "field=guarantees_window_cap"); }
  { auto r = records; r[40].measured_window_bps = 3'031'632;
    expect_refuse(r, "field=measured_window_bps"); }
  { auto r = records; r[42].held = false;
    expect_refuse(r, "field=held"); }
  { auto r = records; r[41].measured_psnr_db = 52.24;
    expect_refuse(r, "field=measured_psnr_db"); }
  // Twelfth-round drift refuses by name too:
  // guarantees upgrade on the fresh record and a
  // legacy-red window on the synthetic record.
  { auto r = records; r[47].guarantees_window_cap = true;
    expect_refuse(r, "field=guarantees_window_cap"); }
  { auto r = records; r[44].measured_window_bps = 3'031'632;
    expect_refuse(r, "field=measured_window_bps"); }
  { auto r = records; r[46].held = false;
    expect_refuse(r, "field=held"); }
  { auto r = records; r[45].measured_psnr_db = 47.81;
    expect_refuse(r, "field=measured_psnr_db"); }
  // Thirteenth-round drift refuses by name too:
  // guarantees upgrade on the fresh record and a
  // legacy-red window on the synthetic record.
  { auto r = records; r[51].guarantees_window_cap = true;
    expect_refuse(r, "field=guarantees_window_cap"); }
  { auto r = records; r[48].measured_window_bps = 3'031'632;
    expect_refuse(r, "field=measured_window_bps"); }
  { auto r = records; r[50].held = false;
    expect_refuse(r, "field=held"); }
  { auto r = records; r[49].measured_psnr_db = 54.26;
    expect_refuse(r, "field=measured_psnr_db"); }

  // Fourteenth-round drift refuses by name too:
  // guarantees upgrade on the fresh record and a
  // legacy-red window on the synthetic record.
  { auto r = records; r[55].guarantees_window_cap = true;
    expect_refuse(r, "field=guarantees_window_cap"); }
  { auto r = records; r[52].measured_window_bps = 3'031'632;
    expect_refuse(r, "field=measured_window_bps"); }
  { auto r = records; r[54].held = false;
    expect_refuse(r, "field=held"); }
  { auto r = records; r[53].measured_psnr_db = 50.08;
    expect_refuse(r, "field=measured_psnr_db"); }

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
  base.localized_ids = {"doc_a", "doc_b", "doc_c"};
  base.localized_index_positions = {0, 2, 4};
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

void test_m10_advance93_digest() {
  Advance92M10Result base;
  base = base92_fixture();
  const std::string manifest =
      build_advance93_m10_manifest(base);
  CHECK(contains(manifest, "\"stage_count\": 126"));
  CHECK(contains(manifest, "advance93_readback"));
  CHECK(contains(manifest, "advance93_cross_check"));
  Advance93M10Result out;
  out =
      cross_check_advance93_m10_digest_export(base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 126);
  CHECK(out.stages[124] ==
        "batch_index_audit_export_full_summary_audit_"
        "digest_chain_advance93_readback");
  CHECK(out.stages[125] ==
        "batch_index_audit_export_full_summary_audit_"
        "digest_chain_advance93_cross_check");
  CHECK(out.document_count == 5);
  CHECK(out.mismatched == 3);
  CHECK(out.unaffected == 2);
  CHECK(out.prev_chain_hash == base.chain_hash);
  CHECK(out.chain_hash != 0);
  CHECK(out.manifest_json == manifest);
  CHECK(out.prev_manifest_json == base.manifest_json);
  CHECK(out.lines.size() == 1);
  CHECK(contains(out.lines[0], "stages=126"));
  CHECK(contains(out.lines[0], "mismatched=3"));
  CHECK(contains(out.lines[0], "unaffected=2"));
  CHECK(contains(out.lines[0], "real_vsync=NOT_VERIFIED"));
  CHECK(contains(out.lines[0], "real_audio=NOT_VERIFIED"));
  CHECK(contains(out.lines[0], "real_gpu=NOT_VERIFIED"));
  CHECK(out.hash != 0);
}

void test_m10_advance93_export_and_refusals() {
  const fs::path dir = fs::temp_directory_path() /
      "wf_advance93_m10_digest";
  std::error_code ec;
  fs::remove_all(dir, ec);
  Advance92M10Result base;
  base = base92_fixture();
  Advance93M10Result out;
  out = export_advance93_m10_digest(base, dir);
  CHECK(out.ok());
  CHECK(out.stages.size() == 126);
  const fs::path path = dir /
      "batch_index_audit_export_full_summary_audit_"
      "digest_chain_advance93.json";
  CHECK(fs::exists(path));
  // Existing target refuses by name, never clobbers.
  Advance93M10Result again;
  again = export_advance93_m10_digest(base, dir);
  CHECK(!again.ok());
  CHECK(contains(again.error, "TARGET_EXISTS"));
  CHECK(again.lines.empty() && again.stages.empty());
  fs::remove_all(dir, ec);
  const std::string manifest =
      build_advance93_m10_manifest(base);
  // Forged handed manifest refuses by name.
  std::string forged = manifest;
  forged[forged.size() / 2] ^= 1;
  Advance93M10Result bad_forged;
  bad_forged =
      cross_check_advance93_m10_digest_export(base, forged);
  CHECK(!bad_forged.ok());
  CHECK(contains(bad_forged.error,
                 "MANIFEST_BYTES_DISAGREE"));
  CHECK(bad_forged.lines.empty() &&
        bad_forged.stages.empty() &&
        bad_forged.manifest_json.empty());
  // Empty manifest refuses by name.
  Advance93M10Result bad_empty;
  bad_empty =
      cross_check_advance93_m10_digest_export(base, "");
  CHECK(!bad_empty.ok());
  CHECK(contains(bad_empty.error, "MANIFEST_EMPTY"));
  // Tampered held prev manifest refuses by name.
  Advance92M10Result tampered;
  tampered = base;
  tampered.manifest_json += " ";
  Advance93M10Result bad_prev;
  bad_prev = cross_check_advance93_m10_digest_export(
      tampered, build_advance93_m10_manifest(tampered));
  CHECK(!bad_prev.ok());
  CHECK(contains(bad_prev.error,
                 "PREV_MANIFEST_BYTES_DISAGREE"));
  CHECK(bad_prev.lines.empty() && bad_prev.stages.empty());
  // Shape drift refuses by name.
  Advance92M10Result drift;
  drift = base;
  drift.mismatched = 2;
  Advance93M10Result bad_shape;
  bad_shape =
      cross_check_advance93_m10_digest_export(drift, manifest);
  CHECK(!bad_shape.ok());
  CHECK(contains(bad_shape.error, "BASE_SHAPE"));
  Advance92M10Result drift2;
  drift2 = base;
  drift2.stages.pop_back();
  Advance93M10Result bad_shape2;
  bad_shape2 =
      cross_check_advance93_m10_digest_export(drift2, manifest);
  CHECK(!bad_shape2.ok() &&
        contains(bad_shape2.error, "BASE_SHAPE"));
  // Refused base.
  Advance92M10Result refused;
  refused = base;
  refused.error = "M10_X_REFUSED";
  Advance93M10Result bad_base;
  bad_base =
      cross_check_advance93_m10_digest_export(refused, manifest);
  CHECK(!bad_base.ok() &&
        contains(bad_base.error, "BASE_REFUSED"));
  // Export with tampered base removes the file it wrote.
  const fs::path dir2 = fs::temp_directory_path() /
      "wf_advance93_m10_tamper";
  fs::remove_all(dir2, ec);
  Advance93M10Result bad_export;
  bad_export =
      export_advance93_m10_digest(tampered, dir2);
  CHECK(!bad_export.ok());
  CHECK(!fs::exists(dir2 /
      "batch_index_audit_export_full_summary_audit_"
      "digest_chain_advance93.json"));
  fs::remove_all(dir2, ec);
}

}  // namespace

int main() {
  test_m9_closure();
  test_m9_closure_refusals();
  test_m10_advance93_digest();
  test_m10_advance93_export_and_refusals();
  std::printf("advance93 m9m10: %d checks, %d failures\n",
              g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
