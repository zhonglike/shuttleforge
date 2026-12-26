// M8-M11 advance fifty-third-cut D-group tests
// (2026-12-26): AICL advance52 four-way cross joined
// to the summary cross-check (counts re-derived,
// silent_changes=0, text hash/line count recomputed,
// a3 footer required; A3 online claim and widened
// AiPolicy refuse by name AiOnlineDenied, always),
// M11 advance52 console/deterministic merge joined to
// the merge summary (5 segments reverified,
// deterministic verdict never softened, formal=0
// footer last; nonzero formal / non-toy claim /
// tampered counts-hash-footer refuse by name with no
// text). Held-result fixtures are shape fixtures: the
// full four-way/merge runs are exercised by the
// advance52 tests/demo. Self-contained main (single
// TU, no Catch). CPU text layer only; real GPU
// NOT_VERIFIED, carrier 0/4, template 0/7,
// READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance53_aicl_m11.cpp -pthread
//   -o /tmp/t53aicl
#include <cstdint>
#include <cstdio>
#include <string>

#include "weftforge/render/m8_m11_advance53_aicl_m11.h"

using namespace wf::milestone;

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
std::int64_t count_newlines(const std::string& s) {
  std::int64_t n = 0;
  for (char c : s)
    if (c == '\n') ++n;
  return n;
}

// Held advance52 AICL four-way result shape fixture.
AiclDetailMergeNavExpand aicl52_fixture() {
  AiclDetailMergeNavExpand base;
  base.step_count = 6;
  base.event_count = 3;
  base.detail_steps = 6;
  base.detail_blocks = 2;
  base.max_expanded = 2;
  base.final_expanded = 1;
  base.expand_events = 2;
  base.collapse_events = 1;
  base.prune_events = 0;
  base.detail_text_lines = 6;
  base.detail_text_blocks = 2;
  base.event_text_steps = 6;
  base.event_text_lines = 6;
  base.transitions_checked = 3;
  base.expand_set_steps = 6;
  base.four_way_steps = 6;
  base.silent_changes = 0;
  base.text =
      "aicl step text\n"
      "detail_merge_nav_expand steps=6\n"
      "detail_merge_nav_expand_one_to_one "
      "a3_online_authorized=false gui=false\n";
  base.line_count = count_newlines(base.text);
  base.base_line_count = 1;
  base.hash = advance20_detail::fnv1a(base.text);
  base.ai_policy_widened = false;
  base.a3_online_authorized = false;
  return base;
}

void test_aicl_summary() {
  AiclDetailMergeNavExpand base;
  base = aicl52_fixture();
  AiclFourWaySummary out;
  out = cross_check_aicl_four_way_summary(base);
  CHECK(out.ok());
  CHECK(out.step_count == 6);
  CHECK(out.event_count == 3);
  CHECK(out.four_way_steps == 6);
  CHECK(out.silent_changes == 0);
  CHECK(!out.a3_online_authorized);
  CHECK(!out.ai_policy_widened);
  CHECK(out.line_count == base.line_count + 2);
  CHECK(count_newlines(out.text) == out.line_count);
  CHECK(out.text.rfind(base.text, 0) == 0);
  CHECK(contains(out.text, "aicl_four_way_summary steps=6"));
  // Footer is the last line and denies A3.
  const std::string tail =
      out.text.substr(out.text.rfind(
          "aicl_four_way_summary_one_to_one"));
  CHECK(contains(tail, "a3_online_authorized=false"));
  CHECK(out.hash == advance20_detail::fnv1a(out.text));
  CHECK(out.lines.size() == 1);
  CHECK(contains(out.lines[0], "AiOnlineDenied"));
}

void test_aicl_refusals() {
  AiclDetailMergeNavExpand base;
  base = aicl52_fixture();
  // A3 claim: constant refusal.
  AiclFourWaySummaryConfig cfg;
  cfg.a3_online_authorized = true;
  AiclFourWaySummary a3;
  a3 = cross_check_aicl_four_way_summary(base, cfg);
  CHECK(!a3.ok());
  CHECK(contains(a3.error, "A3_ONLINE_DENIED"));
  CHECK(contains(a3.error, "AiOnlineDenied"));
  CHECK(a3.text.empty() && a3.lines.empty());
  CHECK(!a3.a3_online_authorized);
  // Widened policy.
  cfg = AiclFourWaySummaryConfig{};
  cfg.ai_policy_widened = true;
  AiclFourWaySummary widened;
  widened =
      cross_check_aicl_four_way_summary(base, cfg);
  CHECK(!widened.ok() &&
        contains(widened.error, "AI_POLICY_WIDENED"));
  // Base policy drift.
  AiclDetailMergeNavExpand drift;
  drift = base;
  drift.a3_online_authorized = true;
  AiclFourWaySummary drift_out;
  drift_out = cross_check_aicl_four_way_summary(drift);
  CHECK(!drift_out.ok() &&
        contains(drift_out.error, "BASE_POLICY_DRIFT"));
  // Count tampering.
  AiclDetailMergeNavExpand bad;
  bad = base;
  bad.four_way_steps = 5;
  CHECK(contains(cross_check_aicl_four_way_summary(bad).error,
                 "STEP_COUNT_MISMATCH"));
  bad = base;
  bad.silent_changes = 1;
  CHECK(contains(cross_check_aicl_four_way_summary(bad).error,
                 "SILENT_CHANGES"));
  bad = base;
  bad.expand_events = 3;
  CHECK(contains(cross_check_aicl_four_way_summary(bad).error,
                 "EVENT_COUNT_MISMATCH"));
  bad = base;
  bad.text += "tamper\n";
  bad.line_count = count_newlines(bad.text);
  CHECK(contains(cross_check_aicl_four_way_summary(bad).error,
                 "TEXT_HASH_MISMATCH"));
  bad = base;
  bad.line_count += 1;
  CHECK(contains(cross_check_aicl_four_way_summary(bad).error,
                 "LINE_COUNT_MISMATCH"));
  bad = base;
  bad.text = "no footer here\n";
  bad.line_count = 1;
  bad.hash = advance20_detail::fnv1a(bad.text);
  CHECK(contains(cross_check_aicl_four_way_summary(bad).error,
                 "A3_FOOTER_MISSING"));
  bad = base;
  bad.error = "AICL_X_REFUSED";
  CHECK(contains(cross_check_aicl_four_way_summary(bad).error,
                 "BASE_REFUSED"));
}

// Held advance52 M11 merge result shape fixture.
ImportBatchHashChainFullVerifyConsoleMerge m11_52_fixture() {
  ImportBatchHashChainFullVerifyConsoleMerge base;
  base.text =
      "import batch text\n"
      "console_merge_summary formal_assets_present=0\n";
  base.line_count = count_newlines(base.text);
  base.base_line_count = 1;
  base.segment_count = 5;
  base.segments_reverified = 5;
  base.deterministic_console_lines.assign(5, "row");
  base.chain_hash = 0x1111;
  base.console_hash = 0x2222;
  base.deterministic_hash = 0x3333;
  base.deterministic_verdict = true;
  base.per_run_hashes_equal = true;
  base.toy_fixture_not_formal = true;
  base.formal_assets_present = 0;
  base.footer_line =
      "formal_assets_present=0 toy_fixture_not_formal=true";
  base.hash = advance20_detail::fnv1a(base.text);
  return base;
}

void test_m11_summary() {
  ImportBatchHashChainFullVerifyConsoleMerge base;
  base = m11_52_fixture();
  ImportBatchConsoleMergeSummary out;
  out = render_import_batch_console_merge_summary(base);
  CHECK(out.ok());
  CHECK(out.segment_count == 5);
  CHECK(out.deterministic_verdict);
  CHECK(out.formal_assets_present == 0);
  CHECK(out.toy_fixture_not_formal);
  CHECK(out.line_count == base.line_count + 2);
  CHECK(count_newlines(out.text) == out.line_count);
  CHECK(out.text.rfind(base.text, 0) == 0);
  const std::string tail = out.text.substr(
      out.text.rfind("console_merge_summary_one_to_one"));
  CHECK(contains(tail, "formal_assets_present=0"));
  CHECK(out.hash == advance20_detail::fnv1a(out.text));
  CHECK(out.lines.size() == 1);
  CHECK(contains(out.lines[0], "formal_assets_present=0"));
  CHECK(contains(out.lines[0], "real_gpu=NOT_VERIFIED"));
}

void test_m11_refusals() {
  ImportBatchHashChainFullVerifyConsoleMerge base;
  base = m11_52_fixture();
  ImportBatchConsoleMergeSummaryConfig cfg;
  cfg.formal_assets_present = 1;
  ImportBatchConsoleMergeSummary formal;
  formal =
      render_import_batch_console_merge_summary(base, cfg);
  CHECK(!formal.ok());
  CHECK(contains(formal.error, "FORMAL_ASSETS_REFUSED"));
  CHECK(formal.text.empty() && formal.lines.empty());
  CHECK(formal.formal_assets_present == 0);
  cfg = ImportBatchConsoleMergeSummaryConfig{};
  cfg.toy_fixture_not_formal = false;
  CHECK(contains(
      render_import_batch_console_merge_summary(base, cfg).error,
      "TOY_FIXTURE_CLAIM_REQUIRED"));
  ImportBatchHashChainFullVerifyConsoleMerge bad;
  bad = base;
  bad.formal_assets_present = 2;
  CHECK(contains(
      render_import_batch_console_merge_summary(bad).error,
      "BASE_FORMAL_DRIFT"));
  bad = base;
  bad.segment_count = 4;
  CHECK(contains(
      render_import_batch_console_merge_summary(bad).error,
      "SEGMENT_COUNT"));
  bad = base;
  bad.deterministic_verdict = false;
  CHECK(contains(
      render_import_batch_console_merge_summary(bad).error,
      "DETERMINISTIC_VERDICT_FALSE"));
  bad = base;
  bad.per_run_hashes_equal = false;
  CHECK(contains(
      render_import_batch_console_merge_summary(bad).error,
      "DETERMINISTIC_VERDICT_FALSE"));
  bad = base;
  bad.text += "tamper\n";
  bad.line_count = count_newlines(bad.text);
  CHECK(contains(
      render_import_batch_console_merge_summary(bad).error,
      "TEXT_HASH_MISMATCH"));
  bad = base;
  bad.footer_line = "no formal count";
  CHECK(contains(
      render_import_batch_console_merge_summary(bad).error,
      "FORMAL_FOOTER_MISSING"));
  bad = base;
  bad.error = "M11_X_REFUSED";
  CHECK(contains(
      render_import_batch_console_merge_summary(bad).error,
      "BASE_REFUSED"));
}
}  // namespace

int main() {
  test_aicl_summary();
  test_aicl_refusals();
  test_m11_summary();
  test_m11_refusals();
  std::printf(
      "advance53_aicl_m11 checks=%d failures=%d "
      "carrier=0/4 template=0/7 READY=NONE "
      "real_gpu=NOT_VERIFIED formal_assets=0 "
      "a3_online_authorized=false\n",
      g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
