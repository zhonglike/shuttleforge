// M8-M11 advance fifty-eighth-cut C-group tests
// (2026-12-26): M9 seven-round rotation closure
// summary over 28 pinned records (indices 0..27,
// 7 rounds x 4 categories, observation values
// replayed explicitly real_encode=false, held
// recomputed, guarantees 14/14 never upgraded,
// legacy red 3031632 retained held=false, any
// record drift refuses by name with no lines),
// M10 advance57 fifty-four stages joined to the
// summary-audit-digest-audit-digest-audit
// read-back layer (fifty-six stages, manifest
// exported to its own directory and read back,
// handed bytes crossed byte for byte, held prev
// manifest rebuilt and crossed, mismatched=3
// unaffected=2; forged manifest/prev and an
// existing target refuse by name with no
// lines/stages/JSON, no half product).
// Held-result fixtures are shape fixtures joined
// through the real advance53..57 layers.
// Self-contained main (single TU, no Catch). CPU
// software layer only; real GPU / vsync / audio /
// hardware encode NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance58_m9m10.cpp -pthread
//   -o /tmp/t58m9m10
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance58_m9m10.h"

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

// ---- M9 seven-round closure summary ----
void test_m9_closure() {
  const auto records = vbv_rotate_closure_pinned_records();
  CHECK(records.size() == 28);
  CHECK(kVbvRotateClosureRecords == 28);
  CHECK(kVbvRotateClosureRounds == 7);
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
  CHECK(records[27].category == "camera_fresh_rerender");
  CHECK(records[27].profile_name == "tight_2p5m");
  CHECK(records[27].measured_window_bps == 2'252'208);
  CHECK(!records[27].guarantees_window_cap);
  const auto out = summarize_vbv_rotate_seven_round_closure(records);
  CHECK(out.ok());
  CHECK(out.record_count == 28);
  CHECK(out.round_count == 7);
  CHECK(out.held_count == 28);
  CHECK(out.guarantees_true_count == 14);
  CHECK(out.guarantees_false_count == 14);
  CHECK(out.max_window_bps == 2'915'072);
  CHECK(out.max_window_index == 9);
  CHECK(out.min_psnr_db == 34.26);
  CHECK(out.min_psnr_index == 25);
  CHECK(out.legacy_failure_window_bps == 3'031'632);
  CHECK(!out.legacy_held);
  CHECK(out.legacy_retained);
  CHECK(out.lines.size() == 1);
  CHECK(contains(out.lines[0], "records=28"));
  CHECK(contains(out.lines[0], "rounds=7"));
  CHECK(contains(out.lines[0], "held=28"));
  CHECK(contains(out.lines[0], "real_encode=false"));
  CHECK(contains(out.lines[0],
                 "legacy_failure_window_bps=3031632"));
  CHECK(contains(out.lines[0], "legacy_retained=true"));
  CHECK(contains(out.lines[0], "hardware_encode=NOT_VERIFIED"));
  CHECK(out.hash != 0);
  const auto again =
      summarize_vbv_rotate_seven_round_closure(records);
  CHECK(again.hash == out.hash);
}

void test_m9_closure_refusals() {
  const auto records = vbv_rotate_closure_pinned_records();
  auto expect_refuse = [](std::vector<VbvRotateClosureRecord> recs,
                          const char* needle) {
    const auto out = summarize_vbv_rotate_seven_round_closure(recs);
    CHECK(!out.ok());
    CHECK(contains(out.error, needle));
    CHECK(out.lines.empty());
    CHECK(out.hash == 0);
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

void test_m10_summary_audit_digest_audit_digest_audit() {
  const auto base = base57_fixture();
  const std::string manifest =
      build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_manifest(
          base);
  CHECK(contains(manifest, "\"stage_count\": 56"));
  CHECK(contains(manifest, "summary_audit_digest_audit_digest_audit_readback"));
  CHECK(contains(manifest, "summary_audit_digest_audit_digest_audit_cross_check"));
  const auto out =
      cross_check_av_offset_svg_batch_multi3_fiftyfour_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_export(
          base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 56);
  CHECK(out.stages[54] ==
        "batch_index_audit_export_full_summary_audit_digest_"
        "audit_digest_audit_readback");
  CHECK(out.stages[55] ==
        "batch_index_audit_export_full_summary_audit_digest_"
        "audit_digest_audit_cross_check");
  CHECK(out.document_count == 5);
  CHECK(out.mismatched == 3);
  CHECK(out.unaffected == 2);
  CHECK(out.prev_chain_hash == base.chain_hash);
  CHECK(out.chain_hash != 0);
  CHECK(out.summary_audit_digest_audit_digest_audit_json == manifest);
  CHECK(out.prev_summary_audit_digest_audit_digest_json == base.summary_audit_digest_audit_digest_json);
  CHECK(out.lines.size() == 1);
  CHECK(contains(out.lines[0], "stages=56"));
  CHECK(contains(out.lines[0], "mismatched=3"));
  CHECK(contains(out.lines[0], "unaffected=2"));
  CHECK(contains(out.lines[0], "real_vsync=NOT_VERIFIED"));
  CHECK(contains(out.lines[0], "real_audio=NOT_VERIFIED"));
  CHECK(contains(out.lines[0], "real_gpu=NOT_VERIFIED"));
  CHECK(out.hash != 0);
}

void test_m10_export_and_refusals() {
  const fs::path dir =
      fs::temp_directory_path() / "wf_advance58_m10_digest_audit_digest_audit";
  std::error_code ec;
  fs::remove_all(dir, ec);
  const auto base = base57_fixture();
  const auto out =
      export_av_offset_svg_batch_multi3_fiftyfour_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit(
          base, dir);
  CHECK(out.ok());
  CHECK(out.stages.size() == 56);
  const fs::path file =
      dir / "batch_index_audit_export_full_summary_audit_digest_audit_digest_audit.json";
  CHECK(fs::exists(file));
  {
    std::ifstream in(file, std::ios::binary);
    const std::string on_disk(
        (std::istreambuf_iterator<char>(in)),
        std::istreambuf_iterator<char>());
    CHECK(on_disk == out.summary_audit_digest_audit_digest_audit_json);
  }
  // Existing target never clobbered.
  const auto again =
      export_av_offset_svg_batch_multi3_fiftyfour_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit(
          base, dir);
  CHECK(!again.ok());
  CHECK(contains(again.error, "SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_TARGET_EXISTS"));
  CHECK(again.lines.empty() && again.stages.empty());
  fs::remove_all(dir, ec);

  // Forged digest-audit bytes.
  std::string forged =
      build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_manifest(
          base);
  forged[forged.find("56")] = '9';
  const auto bad =
      cross_check_av_offset_svg_batch_multi3_fiftyfour_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_export(
          base, forged);
  CHECK(!bad.ok());
  CHECK(contains(bad.error, "SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_BYTES_DISAGREE"));
  CHECK(bad.lines.empty() && bad.stages.empty() &&
        bad.summary_audit_digest_audit_digest_audit_json.empty());
  // Empty digest-audit.
  const auto empty =
      cross_check_av_offset_svg_batch_multi3_fiftyfour_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_export(
          base, "");
  CHECK(!empty.ok() &&
        contains(empty.error, "SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_EMPTY"));
  // Tampered held prev digest manifest.
  auto tampered = base;
  tampered.summary_audit_digest_audit_digest_json += " ";
  const std::string manifest =
      build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_manifest(
          tampered);
  const auto bad_prev =
      cross_check_av_offset_svg_batch_multi3_fiftyfour_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_export(
          tampered, manifest);
  CHECK(!bad_prev.ok());
  CHECK(contains(bad_prev.error,
                 "PREV_SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_BYTES_DISAGREE"));
  CHECK(bad_prev.lines.empty() && bad_prev.stages.empty());
  // Base shape drift.
  auto drift = base;
  drift.mismatched = 2;
  const auto bad_shape =
      cross_check_av_offset_svg_batch_multi3_fiftyfour_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_export(
          drift,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_manifest(
              drift));
  CHECK(!bad_shape.ok() &&
        contains(bad_shape.error, "BASE_SHAPE"));
  auto drift2 = base;
  drift2.unaffected = 3;
  const auto bad_shape2 =
      cross_check_av_offset_svg_batch_multi3_fiftyfour_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_export(
          drift2,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_manifest(
              drift2));
  CHECK(!bad_shape2.ok() &&
        contains(bad_shape2.error, "BASE_SHAPE"));
  // Refused base.
  auto refused = base;
  refused.error = "M10_X_REFUSED";
  const auto bad_base =
      cross_check_av_offset_svg_batch_multi3_fiftyfour_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_export(
          refused, manifest);
  CHECK(!bad_base.ok() &&
        contains(bad_base.error, "BASE_REFUSED"));
  // Export with tampered base removes the file it wrote.
  const fs::path dir2 =
      fs::temp_directory_path() / "wf_advance58_m10_tamper";
  fs::remove_all(dir2, ec);
  const auto bad_export =
      export_av_offset_svg_batch_multi3_fiftyfour_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit(
          tampered, dir2);
  CHECK(!bad_export.ok());
  CHECK(!fs::exists(
      dir2 /
      "batch_index_audit_export_full_summary_audit_digest_audit_digest_audit.json"));
  fs::remove_all(dir2, ec);
}
}  // namespace

int main() {
  test_m9_closure();
  test_m9_closure_refusals();
  test_m10_summary_audit_digest_audit_digest_audit();
  test_m10_export_and_refusals();
  std::printf(
      "advance58_m9m10 checks=%d failures=%d "
      "carrier=0/4 template=0/7 READY=NONE "
      "real_gpu=NOT_VERIFIED formal_assets=0\n",
      g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
