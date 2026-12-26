// M8-M11 advance fifty-third-cut B-group tests
// (2026-12-26): M9 six-round rotation closed-loop
// summary (24 entries, category re-derived per index,
// camera_motion/fresh guarantees upgrade refused by
// name, measured miss is held=false not a refusal,
// closing index-23 cross-checked against the held
// advance52 fresh encode shape, legacy red 3031632
// retained on refusals too), M10 advance52 forty-four
// stages joined to the summary read-back layer
// (forty-six stages, summary manifest exported to its
// own directory and read back, handed bytes crossed
// byte for byte, held prev-chain manifest rebuilt and
// crossed; forged summary/prev-chain and an existing
// target refuse by name with no lines/stages/JSON).
// Held-result fixtures are shape fixtures: the full
// encode/chain runs are exercised by the advance52
// tests/demo, this layer validates summaries over held
// results. Self-contained main (single TU, no Catch).
// CPU software layer only; real GPU / vsync / audio /
// hardware encode NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance53_m9m10.cpp -pthread
//   -o /tmp/t53m9m10
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance53_m9m10.h"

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

std::vector<VbvRotate6RoundEntry> round_entries() {
  std::vector<VbvRotate6RoundEntry> entries;
  for (std::int64_t i = 0; i < 24; ++i) {
    VbvRotate6RoundEntry e;
    e.rotation_index = i;
    e.category = vbv_rotate_category(i);
    e.held = true;
    // synthetic_static / beach_v17 may guarantee;
    // camera_motion / fresh never do.
    e.guarantees_window_cap =
        e.category == "synthetic_static" ||
        e.category == "beach_v17";
    entries.push_back(e);
  }
  return entries;
}

VbvRotate6FreshEncode closing_fixture(bool held) {
  VbvRotate6FreshEncode c;
  c.rotate.rotation_index = 23;
  c.rotate.selected_category = kVbvFreshCameraCategory;
  c.held = held;
  c.guarantees_window_cap = false;
  c.legacy_failure_window_bps = 3'031'632;
  c.legacy_held = false;
  c.legacy_retained = true;
  c.hash = 0x53;
  return c;
}

void test_m9_summary() {
  const auto entries = round_entries();
  const auto closing = closing_fixture(true);
  const auto out = summarize_vbv_rotate6_rounds(entries, &closing);
  CHECK(out.ok());
  CHECK(out.rounds == 6);
  CHECK(out.entries == 24);
  CHECK(out.held_count == 24);
  CHECK(out.all_held);
  CHECK(out.closing_cross_checked);
  CHECK(out.categories.size() == 4);
  for (const auto& c : out.categories) {
    CHECK(c.runs == 6);
    CHECK(c.held == 6);
  }
  CHECK(out.categories[0].guarantees_true == 6);
  CHECK(out.categories[1].guarantees_false == 6);
  CHECK(out.categories[3].guarantees_false == 6);
  CHECK(out.legacy_failure_window_bps == 3'031'632);
  CHECK(!out.legacy_held && out.legacy_retained);
  CHECK(out.lines.size() == 5);
  CHECK(out.hash != 0);
  // Deterministic.
  CHECK(summarize_vbv_rotate6_rounds(entries, &closing).hash ==
        out.hash);
  // Without closing cross-check still validates.
  const auto bare = summarize_vbv_rotate6_rounds(entries);
  CHECK(bare.ok() && !bare.closing_cross_checked);
  // Measured miss: held=false verdict, not a refusal.
  auto miss = entries;
  miss[5].held = false;
  const auto miss_out = summarize_vbv_rotate6_rounds(miss);
  CHECK(miss_out.ok());
  CHECK(miss_out.held_count == 23);
  CHECK(!miss_out.all_held);
}

void test_m9_refusals() {
  const auto entries = round_entries();
  auto expect_refuse = [](std::vector<VbvRotate6RoundEntry> e,
                          const char* needle) {
    const auto out = summarize_vbv_rotate6_rounds(e);
    CHECK(!out.ok());
    CHECK(contains(out.error, needle));
    CHECK(out.lines.empty());
    CHECK(out.hash == 0);
    CHECK(out.legacy_failure_window_bps == 3'031'632);
    CHECK(!out.legacy_held && out.legacy_retained);
  };
  expect_refuse({entries.begin(), entries.begin() + 23},
                "ENTRY_COUNT");
  auto bad = entries;
  bad[3].rotation_index = 4;
  expect_refuse(bad, "INDEX_SEQUENCE");
  bad = entries;
  bad[1].category = "beach_v17";
  expect_refuse(bad, "CATEGORY_MISMATCH");
  bad = entries;
  bad[1].guarantees_window_cap = true;  // camera_motion
  expect_refuse(bad, "GUARANTEES_UPGRADE_REFUSED");
  bad = entries;
  bad[23].guarantees_window_cap = true;  // fresh
  expect_refuse(bad, "GUARANTEES_UPGRADE_REFUSED");
  bad = entries;
  bad[0].legacy_held = true;
  expect_refuse(bad, "LEGACY_DRIFT");
  bad = entries;
  bad[0].legacy_failure_window_bps = 3'000'000;
  expect_refuse(bad, "LEGACY_DRIFT");
  // Closing mismatch / refused closing.
  const auto wrong_closing = closing_fixture(false);
  const auto out =
      summarize_vbv_rotate6_rounds(entries, &wrong_closing);
  CHECK(!out.ok());
  CHECK(contains(out.error, "CLOSING_MISMATCH"));
  auto refused_closing = closing_fixture(true);
  refused_closing.error = "M9_ROTATE6_FRESH_ENCODE_X";
  const auto out2 =
      summarize_vbv_rotate6_rounds(entries, &refused_closing);
  CHECK(!out2.ok());
  CHECK(contains(out2.error, "CLOSING_REFUSED"));
}

// Held advance52 result shape fixture (44 stages).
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
  // Held advance51 base the 44-stage manifest rebuilds from.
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

void test_m10_summary() {
  const auto base = base52_fixture();
  CHECK(base.stages.size() == 44);
  const std::string manifest =
      build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_manifest(
          base);
  CHECK(contains(manifest, "\"stage_count\": 46"));
  CHECK(contains(manifest, "summary_readback"));
  CHECK(contains(manifest, "summary_cross_check"));
  const auto out =
      cross_check_av_offset_svg_batch_multi3_fortyfour_stage_batch_index_audit_export_full_summary_export(
          base, manifest);
  CHECK(out.ok());
  CHECK(out.stages.size() == 46);
  CHECK(out.stages[44] ==
        "batch_index_audit_export_full_summary_readback");
  CHECK(out.stages[45] ==
        "batch_index_audit_export_full_summary_cross_check");
  CHECK(out.document_count == 5);
  CHECK(out.mismatched == 3);
  CHECK(out.unaffected == 2);
  CHECK(out.prev_chain_hash == 0x5555);
  CHECK(out.chain_hash != 0);
  CHECK(out.summary_json == manifest);
  CHECK(out.lines.size() == 1);
  CHECK(contains(out.lines[0], "stages=46"));
  CHECK(out.hash != 0);
}

void test_m10_export_and_refusals() {
  const fs::path dir =
      fs::temp_directory_path() / "wf_advance53_m10_summary";
  std::error_code ec;
  fs::remove_all(dir, ec);
  const auto base = base52_fixture();
  const auto out =
      export_av_offset_svg_batch_multi3_fortyfour_stage_batch_index_audit_export_full_summary(
          base, dir);
  CHECK(out.ok());
  CHECK(out.stages.size() == 46);
  const fs::path file =
      dir / "batch_index_audit_export_full_summary.json";
  CHECK(fs::exists(file));
  {
    std::ifstream in(file, std::ios::binary);
    const std::string on_disk(
        (std::istreambuf_iterator<char>(in)),
        std::istreambuf_iterator<char>());
    CHECK(on_disk == out.summary_json);
  }
  // Existing target never clobbered.
  const auto again =
      export_av_offset_svg_batch_multi3_fortyfour_stage_batch_index_audit_export_full_summary(
          base, dir);
  CHECK(!again.ok());
  CHECK(contains(again.error, "SUMMARY_TARGET_EXISTS"));
  CHECK(again.lines.empty() && again.stages.empty());
  fs::remove_all(dir, ec);

  // Forged summary bytes.
  std::string forged =
      build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_manifest(
          base);
  forged[forged.find("46")] = '9';
  const auto bad =
      cross_check_av_offset_svg_batch_multi3_fortyfour_stage_batch_index_audit_export_full_summary_export(
          base, forged);
  CHECK(!bad.ok());
  CHECK(contains(bad.error, "SUMMARY_BYTES_DISAGREE"));
  CHECK(bad.lines.empty() && bad.stages.empty() &&
        bad.summary_json.empty());
  // Empty summary.
  const auto empty =
      cross_check_av_offset_svg_batch_multi3_fortyfour_stage_batch_index_audit_export_full_summary_export(
          base, "");
  CHECK(!empty.ok() && contains(empty.error, "SUMMARY_EMPTY"));
  // Tampered held prev-chain manifest.
  auto tampered = base;
  tampered.chain_json += " ";
  const std::string manifest =
      build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_manifest(
          tampered);
  const auto bad_prev =
      cross_check_av_offset_svg_batch_multi3_fortyfour_stage_batch_index_audit_export_full_summary_export(
          tampered, manifest);
  CHECK(!bad_prev.ok());
  CHECK(contains(bad_prev.error, "PREV_CHAIN_BYTES_DISAGREE"));
  // Base shape drift.
  auto drift = base;
  drift.mismatched = 2;
  const auto bad_shape =
      cross_check_av_offset_svg_batch_multi3_fortyfour_stage_batch_index_audit_export_full_summary_export(
          drift,
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_manifest(
              drift));
  CHECK(!bad_shape.ok() &&
        contains(bad_shape.error, "BASE_SHAPE"));
  // Refused base.
  auto refused = base;
  refused.error = "M10_X_REFUSED";
  const auto bad_base =
      cross_check_av_offset_svg_batch_multi3_fortyfour_stage_batch_index_audit_export_full_summary_export(
          refused, manifest);
  CHECK(!bad_base.ok() &&
        contains(bad_base.error, "BASE_REFUSED"));
  // Export with tampered base removes the file it wrote.
  const fs::path dir2 =
      fs::temp_directory_path() / "wf_advance53_m10_tamper";
  fs::remove_all(dir2, ec);
  const auto bad_export =
      export_av_offset_svg_batch_multi3_fortyfour_stage_batch_index_audit_export_full_summary(
          tampered, dir2);
  CHECK(!bad_export.ok());
  CHECK(!fs::exists(
      dir2 / "batch_index_audit_export_full_summary.json"));
  fs::remove_all(dir2, ec);
}
}  // namespace

int main() {
  test_m9_summary();
  test_m9_refusals();
  test_m10_summary();
  test_m10_export_and_refusals();
  std::printf(
      "advance53_m9m10 checks=%d failures=%d "
      "carrier=0/4 template=0/7 READY=NONE "
      "real_gpu=NOT_VERIFIED formal_assets=0\n",
      g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
