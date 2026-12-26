// M8-M11 advance seventy-fifth-cut C-group tests
// (2026-12-26): AICL advance74 four-way
// summary-audit digest chain joined to one more
// digest layer (real .aicl three-package profile
// steps=22 events=6 detail_blocks=17 pinned,
// four-way steps equal, silent_changes=0, text
// hash/line count recomputed, a3 footer required,
// AiPolicy offline asserted for real --
// online_allowed=false, authorize() denies
// ASK/THINK/AIAPI by name AiOnlineDenied;
// a3_online_authorized=true and a widened
// AiPolicy refuse by name always, A3 online
// unauthorized, no GUI), M11 advance74 console /
// deterministic merge summary-audit digest chain
// joined to one more merge digest layer (five
// segments, deterministic verdict, workers={1,4}
// hashes equal nonzero, formal_assets_present=0
// footer last, toy fixture not formal written
// out; nonzero formal / non-toy claim / unequal
// workers hashes / tampered counts refuse by
// name with no text). Held-result fixtures are
// shape fixtures joined through the real
// advance53..74 layers. Self-contained main
// (single TU, no Catch). CPU software layer only;
// real GPU NOT_VERIFIED, carrier 0/4, template
// 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance75_aicl_m11.cpp
//   -pthread -o /tmp/t75aicl
#include <cstdint>
#include <cstdio>
#include <string>

#include "weftforge/render/m8_m11_advance75_aicl_m11.h"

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

AiclDetailMergeNavExpand aicl52_fixture() {
  AiclDetailMergeNavExpand base;
  base.step_count = 22;
  base.event_count = 6;
  base.detail_steps = 22;
  base.detail_blocks = 17;
  base.max_expanded = 3;
  base.final_expanded = 1;
  base.expand_events = 3;
  base.collapse_events = 2;
  base.prune_events = 1;
  base.detail_text_lines = 22;
  base.detail_text_blocks = 17;
  base.event_text_steps = 22;
  base.event_text_lines = 22;
  base.transitions_checked = 6;
  base.expand_set_steps = 22;
  base.four_way_steps = 22;
  base.silent_changes = 0;
  base.text =
      "aicl step text\n"
      "detail_merge_nav_expand steps=22\n"
      "detail_merge_nav_expand_one_to_one "
      "a3_online_authorized=false gui=false\n";
  base.line_count = count_newlines(base.text);
  base.base_line_count = 1;
  base.hash = advance20_detail::fnv1a(base.text);
  base.ai_policy_widened = false;
  base.a3_online_authorized = false;
  return base;
}

AiclFourWaySummary aicl53_fixture() {
  AiclFourWaySummary out;
  out = cross_check_aicl_four_way_summary(aicl52_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.event_count == 6);
  return out;
}

void test_ai_policy_offline_real() {
  // Real AiPolicy, not a shape claim.
  const wf::aicl_host::AiPolicy policy;
  CHECK(!policy.online_allowed);
  CHECK(policy.authorize("ASK") ==
        wf::aicl_host::AiclError::AiOnlineDenied);
  CHECK(policy.authorize("THINK") ==
        wf::aicl_host::AiclError::AiOnlineDenied);
  CHECK(policy.authorize("AIAPI") ==
        wf::aicl_host::AiclError::AiOnlineDenied);
  CHECK(std::string(wf::aicl_host::aicl_error_name(
            wf::aicl_host::AiclError::AiOnlineDenied)) ==
        "AICL_AI_ONLINE_DENIED");
}

AiclFourWaySummaryAudit aicl54_fixture() {
  AiclFourWaySummaryAudit out;
  out = cross_check_aicl_four_way_summary_audit(aicl53_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.detail_blocks == 17);
  return out;
}

AiclFourWaySummaryAuditDigest aicl55_fixture() {
  AiclFourWaySummaryAuditDigest out;
  out =
      cross_check_aicl_four_way_summary_audit_digest(aicl54_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.detail_blocks == 17);
  return out;
}

AiclFourWaySummaryAuditDigestAudit aicl56_fixture() {
  AiclFourWaySummaryAuditDigestAudit out;
  out =
      cross_check_aicl_four_way_summary_audit_digest_audit(
          aicl55_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.detail_blocks == 17);
  return out;
}


AiclFourWaySummaryAuditDigestAuditDigest aicl57_fixture() {
  AiclFourWaySummaryAuditDigestAuditDigest out;
  out =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest(
          aicl56_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.detail_blocks == 17);
  return out;
}


AiclFourWaySummaryAuditDigestAuditDigestAudit aicl58_fixture() {
  AiclFourWaySummaryAuditDigestAuditDigestAudit out;
  out =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit(
          aicl57_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.detail_blocks == 17);
  return out;
}


AiclFourWaySummaryAuditDigestAuditDigestAuditDigest aicl59_fixture() {
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigest out;
  out =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest(
          aicl58_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.detail_blocks == 17);
  return out;
}

AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAudit aicl60_fixture() {
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAudit out;
  out =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit(
          aicl59_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.detail_blocks == 17);
  return out;
}

AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigest aicl61_fixture() {
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigest out;
  out =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest(
          aicl60_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.detail_blocks == 17);
  return out;
}


AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAudit aicl62_fixture() {
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAudit out;
  out =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_audit(
          aicl61_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.detail_blocks == 17);
  return out;
}


AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest aicl63_fixture() {
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest out;
  out =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit(
          aicl62_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.detail_blocks == 17);
  return out;
}

AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAudit aicl64_fixture() {
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAudit out;
  out =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest(
          aicl63_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.detail_blocks == 17);
  return out;
}


AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest aicl65_fixture() {
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest out;
  out =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit(
          aicl64_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.detail_blocks == 17);
  return out;
}



AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAudit aicl66_fixture() {
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAudit out;
  out =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest(
          aicl65_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.event_count == 6);
  return out;
}


AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest aicl67_fixture() {
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest out;
  out =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit(
          aicl66_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.event_count == 6);
  return out;
}


AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAudit aicl68_fixture() {
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAudit out;
  out =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest(aicl67_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.event_count == 6);
  return out;
}

AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest aicl69_fixture() {
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest out;
  out =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit(aicl68_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.event_count == 6);
  return out;
}

AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAudit aicl70_fixture() {
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAudit out;
  out =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest(aicl69_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.event_count == 6);
  return out;
}


AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest aicl71_fixture() {
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest out;
  out =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest(aicl70_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.event_count == 6);
  return out;
}


AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAudit aicl72_fixture() {
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAudit out;
  out =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit(aicl71_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.detail_blocks == 17);
  return out;
}

AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest aicl73_fixture() {
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest out;
  out =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest(aicl72_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.detail_blocks == 17);
  return out;
}


AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest aicl74_fixture() {
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest out;
  out =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest(aicl73_fixture());
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.detail_blocks == 17);
  return out;
}


void test_aicl_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest() {
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest base;
  base = aicl74_fixture();
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest out;
  out =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(base);
  CHECK(out.ok());
  if (!out.ok())
    std::printf("aicl digest error: %s\n", out.error.c_str());
  CHECK(out.step_count == 22);
  CHECK(out.event_count == 6);
  CHECK(out.detail_blocks == 17);
  CHECK(out.four_way_steps == 22);
  CHECK(out.silent_changes == 0);
  CHECK(!out.ai_policy_online_allowed);
  CHECK(out.ai_policy_authorize_denied);
  CHECK(!out.a3_online_authorized);
  CHECK(!out.ai_policy_widened);
  CHECK(out.line_count == base.line_count + 2);
  CHECK(count_newlines(out.text) == out.line_count);
  CHECK(out.text.rfind(base.text, 0) == 0);
  CHECK(contains(out.text,
                 "aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest steps=22"));
  CHECK(contains(out.text, "detail_blocks=17"));
  const std::string tail = out.text.substr(
      out.text.rfind("aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest_one_to_one"));
  CHECK(contains(tail, "a3_online_authorized=false"));
  CHECK(contains(tail, "gui=false"));
  CHECK(out.hash == advance20_detail::fnv1a(out.text));
  CHECK(out.lines.size() == 1);
  CHECK(contains(out.lines[0], "steps=22 events=6"));
  CHECK(contains(out.lines[0], "detail_blocks=17"));
  CHECK(contains(out.lines[0],
                 "ai_policy_online_allowed=false"));
  CHECK(contains(out.lines[0],
                 "ai_policy_authorize=AiOnlineDenied"));
  CHECK(contains(out.lines[0], "a3_online_authorized=false"));
}

void test_aicl_refusals() {
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest base;
  base = aicl74_fixture();
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestConfig cfg;
  cfg.a3_online_authorized = true;
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest a3;
  a3 =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(base, cfg);
  CHECK(!a3.ok());
  CHECK(contains(a3.error, "A3_ONLINE_DENIED"));
  CHECK(contains(a3.error, "AiOnlineDenied"));
  CHECK(a3.text.empty() && a3.lines.empty());
  CHECK(!a3.a3_online_authorized);
  cfg = AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestConfig{};
  cfg.ai_policy_widened = true;
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest widened;
  widened =
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(base, cfg);
  CHECK(!widened.ok() &&
        contains(widened.error, "AI_POLICY_WIDENED"));
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest drift;
  drift = base;
  drift.a3_online_authorized = true;
  CHECK(contains(
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(drift).error,
      "BASE_POLICY_DRIFT"));
  // Profile drift: steps/events/detail_blocks pinned.
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest bad;
  bad = base;
  bad.step_count = 21;
  CHECK(contains(
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(bad).error,
      "PROFILE_DRIFT"));
  bad = base;
  bad.event_count = 5;
  CHECK(contains(
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(bad).error,
      "PROFILE_DRIFT"));
  bad = base;
  bad.detail_blocks = 16;
  CHECK(contains(
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(bad).error,
      "PROFILE_DRIFT"));
  bad = base;
  bad.four_way_steps = 21;
  CHECK(contains(
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(bad).error,
      "STEP_COUNT_MISMATCH"));
  bad = base;
  bad.silent_changes = 1;
  CHECK(contains(
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(bad).error,
      "SILENT_CHANGES"));
  bad = base;
  bad.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.expand_events = 4;
  CHECK(contains(
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(bad).error,
      "EVENT_COUNT_MISMATCH"));
  bad = base;
  bad.text += "tamper\n";
  bad.line_count = count_newlines(bad.text);
  CHECK(contains(
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(bad).error,
      "TEXT_HASH_MISMATCH"));
  bad = base;
  bad.line_count += 1;
  CHECK(contains(
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(bad).error,
      "LINE_COUNT_MISMATCH"));
  bad = base;
  bad.text = "no footer here\n";
  bad.line_count = 1;
  bad.hash = advance20_detail::fnv1a(bad.text);
  CHECK(contains(
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(bad).error,
      "A3_FOOTER_MISSING"));
  bad = base;
  bad.error = "AICL_X_REFUSED";
  CHECK(contains(
      cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(bad).error,
      "BASE_REFUSED"));
}

// Held advance52 M11 merge result shape fixture,
// workers={1,4} per-run hashes equal.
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
  base.per_run_deterministic_hashes = {0x4444, 0x4444};
  base.deterministic_verdict = true;
  base.per_run_hashes_equal = true;
  base.toy_fixture_not_formal = true;
  base.formal_assets_present = 0;
  base.footer_line =
      "formal_assets_present=0 toy_fixture_not_formal=true";
  base.hash = advance20_detail::fnv1a(base.text);
  return base;
}

ImportBatchConsoleMergeSummary m11_53_fixture() {
  ImportBatchConsoleMergeSummary out;
  out =
      render_import_batch_console_merge_summary(m11_52_fixture());
  CHECK(out.ok());
  CHECK(out.segment_count == 5);
  return out;
}

ImportBatchConsoleMergeSummaryAudit m11_54_fixture() {
  ImportBatchConsoleMergeSummaryAudit out;
  out =
      render_import_batch_console_merge_summary_audit(m11_53_fixture());
  CHECK(out.ok());
  CHECK(out.segment_count == 5);
  CHECK(out.workers_hashes_equal);
  return out;
}

ImportBatchConsoleMergeSummaryAuditDigest m11_55_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigest out;
  out = render_import_batch_console_merge_summary_audit_digest(
      m11_54_fixture());
  CHECK(out.ok());
  CHECK(out.segment_count == 5);
  CHECK(out.workers_hashes_equal);
  return out;
}

ImportBatchConsoleMergeSummaryAuditDigestAudit
m11_56_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigestAudit out;
  out =
      render_import_batch_console_merge_summary_audit_digest_audit(
          m11_55_fixture());
  CHECK(out.ok());
  CHECK(out.segment_count == 5);
  CHECK(out.workers_hashes_equal);
  return out;
}


ImportBatchConsoleMergeSummaryAuditDigestAuditDigest m11_57_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigest out;
  out =
      render_import_batch_console_merge_summary_audit_digest_audit_digest(
          m11_56_fixture());
  CHECK(out.ok());
  return out;
}


ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAudit m11_58_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAudit out;
  out =
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit(
          m11_57_fixture());
  CHECK(out.ok());
  return out;
}


ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigest m11_59_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigest out;
  out =
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest(
          m11_58_fixture());
  CHECK(out.ok());
  CHECK(out.segment_count == 5);
  CHECK(out.workers_hashes_equal);
  return out;
}

ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAudit m11_60_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAudit out;
  out =
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit(
          m11_59_fixture());
  CHECK(out.ok());
  CHECK(out.segment_count == 5);
  CHECK(out.workers_hashes_equal);
  return out;
}

ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigest
m11_61_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigest out;
  out =
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest(
          m11_60_fixture());
  CHECK(out.ok());
  CHECK(out.segment_count == 5);
  CHECK(out.workers_hashes_equal);
  return out;
}


ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAudit
m11_62_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAudit out;
  out =
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_audit(
          m11_61_fixture());
  CHECK(out.ok());
  CHECK(out.segment_count == 5);
  CHECK(out.workers_hashes_equal);
  return out;
}


ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest
m11_63_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest out;
  out =
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit(
          m11_62_fixture());
  CHECK(out.ok());
  CHECK(out.segment_count == 5);
  CHECK(out.workers_hashes_equal);
  return out;
}

ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAudit
m11_64_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAudit out;
  out =
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest(
          m11_63_fixture());
  CHECK(out.ok());
  CHECK(out.segment_count == 5);
  CHECK(out.workers_hashes_equal);
  return out;
}


ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest
m11_65_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest out;
  out =
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit(
          m11_64_fixture());
  CHECK(out.ok());
  CHECK(out.segment_count == 5);
  CHECK(out.workers_hashes_equal);
  return out;
}



ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAudit
m11_66_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAudit out;
  out =
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest(
          m11_65_fixture());
  CHECK(out.ok());
  return out;
}


ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest
m11_67_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest out;
  out =
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit(
          m11_66_fixture());
  CHECK(out.ok());
  return out;
}

ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAudit
m11_68_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAudit out;
  out =
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest(m11_67_fixture());
  CHECK(out.ok());
  CHECK(out.segment_count == 5);
  CHECK(out.formal_assets_present == 0);
  return out;
}

ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest
m11_69_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest out;
  out =
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit(m11_68_fixture());
  CHECK(out.ok());
  CHECK(out.segment_count == 5);
  CHECK(out.formal_assets_present == 0);
  return out;
}

ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAudit
m11_70_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAudit out;
  out =
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest(m11_69_fixture());
  CHECK(out.ok());
  CHECK(out.segment_count == 5);
  CHECK(out.formal_assets_present == 0);
  return out;
}


ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest
m11_71_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest out;
  out =
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest(m11_70_fixture());
  CHECK(out.ok());
  CHECK(out.segment_count == 5);
  CHECK(out.formal_assets_present == 0);
  return out;
}


ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAudit
m11_72_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAudit out;
  out =
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit(m11_71_fixture());
  CHECK(out.ok());
  CHECK(out.segment_count == 5);
  CHECK(out.formal_assets_present == 0);
  return out;
}

ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest
m11_73_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest out;
  out =
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest(m11_72_fixture());
  CHECK(out.ok());
  CHECK(out.segment_count == 5);
  CHECK(out.formal_assets_present == 0);
  return out;
}


ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest
m11_74_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest out;
  out =
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest(m11_73_fixture());
  CHECK(out.ok());
  CHECK(out.segment_count == 5);
  CHECK(out.formal_assets_present == 0);
  return out;
}


void test_m11_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest base;
  base = m11_74_fixture();
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest out;
  out =
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(base);
  CHECK(out.ok());
  if (!out.ok())
    std::printf("m11 audit error: %s\n", out.error.c_str());
  CHECK(out.segment_count == 5);
  CHECK(out.deterministic_verdict);
  CHECK(out.workers1_hash == 0x4444);
  CHECK(out.workers4_hash == 0x4444);
  CHECK(out.workers_hashes_equal);
  CHECK(out.formal_assets_present == 0);
  CHECK(out.toy_fixture_not_formal);
  CHECK(out.line_count == base.line_count + 2);
  CHECK(count_newlines(out.text) == out.line_count);
  CHECK(out.text.rfind(base.text, 0) == 0);
  CHECK(contains(out.text, "workers=1/4"));
  const std::string tail = out.text.substr(out.text.rfind(
      "console_merge_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_audit_digest_audit_digest_audit_digest_audit_audit_digest_one_to_one"));
  CHECK(contains(tail, "formal_assets_present=0"));
  CHECK(contains(tail, "toy_fixture_not_formal=true"));
  CHECK(out.hash == advance20_detail::fnv1a(out.text));
  CHECK(out.lines.size() == 1);
  CHECK(contains(out.lines[0], "workers=1/4"));
  CHECK(contains(out.lines[0], "workers_hashes_equal=true"));
  CHECK(contains(out.lines[0], "formal_assets_present=0"));
  CHECK(contains(out.lines[0],
                 "toy_fixture_not_formal=true"));
  CHECK(contains(out.lines[0], "real_gpu=NOT_VERIFIED"));
}

void test_m11_refusals() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest base;
  base = m11_74_fixture();
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestConfig cfg;
  cfg.formal_assets_present = 1;
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest formal;
  formal =
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(base, cfg);
  CHECK(!formal.ok());
  CHECK(contains(formal.error, "FORMAL_ASSETS_REFUSED"));
  CHECK(formal.text.empty() && formal.lines.empty());
  CHECK(formal.formal_assets_present == 0);
  cfg = ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestConfig{};
  cfg.toy_fixture_not_formal = false;
  CHECK(contains(
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(base, cfg)
          .error,
      "TOY_FIXTURE_CLAIM_REQUIRED"));
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest bad;
  bad = base;
  bad.formal_assets_present = 2;
  CHECK(contains(
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(bad).error,
      "BASE_FORMAL_DRIFT"));
  bad = base;
  bad.segment_count = 4;
  CHECK(contains(
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(bad).error,
      "SEGMENT_COUNT"));
  bad = base;
  bad.deterministic_verdict = false;
  CHECK(contains(
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(bad).error,
      "DETERMINISTIC_VERDICT_FALSE"));
  bad = base;
  bad.workers_hashes_equal = false;
  CHECK(contains(
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(bad).error,
      "DETERMINISTIC_VERDICT_FALSE"));
  // workers=1/4 hashes disagree: named, no text.
  bad = base;
  bad.workers4_hash = 0x5555;
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest workers;
  workers =
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(bad);
  CHECK(!workers.ok());
  CHECK(contains(workers.error, "WORKERS_HASHES_DISAGREE"));
  CHECK(workers.text.empty() && workers.lines.empty());
  CHECK(!workers.workers_hashes_equal);
  bad = base;
  bad.workers4_hash = 0;
  CHECK(contains(
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(bad).error,
      "WORKERS_HASHES_DISAGREE"));
  bad = base;
  bad.workers1_hash = 0;
  bad.workers4_hash = 0;
  CHECK(contains(
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(bad).error,
      "WORKERS_HASHES_DISAGREE"));
  bad = base;
  bad.text += "tamper\n";
  bad.line_count = count_newlines(bad.text);
  CHECK(contains(
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(bad).error,
      "TEXT_HASH_MISMATCH"));
  bad = base;
  bad.text = "no formal count\n";
  bad.line_count = 1;
  bad.hash = advance20_detail::fnv1a(bad.text);
  CHECK(contains(
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(bad).error,
      "FORMAL_FOOTER_MISSING"));
  bad = base;
  bad.error = "M11_X_REFUSED";
  CHECK(contains(
      render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(bad).error,
      "BASE_REFUSED"));
}

}  // namespace

int main() {
  test_ai_policy_offline_real();
  test_aicl_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest();
  test_aicl_refusals();
  test_m11_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest();
  test_m11_refusals();
  std::printf(
      "advance75_aicl_m11 checks=%d failures=%d "
      "carrier=0/4 template=0/7 READY=NONE "
      "real_gpu=NOT_VERIFIED formal_assets=0 "
      "a3_online_authorized=false\n",
      g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
