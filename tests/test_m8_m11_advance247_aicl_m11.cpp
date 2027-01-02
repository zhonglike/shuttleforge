// M8-M11 advance two-hundred-forty-seventh-cut C-group
// tests (2027-01-02): AICL advance247 four-way
// summary-audit digest chain over the held
// advance246 result (steps=22 events=6
// detail_blocks=17, a3_online_authorized=false
// footer last, AiPolicy offline asserted for
// real, A3/widened/tamper refuse by name with no
// text; A3 unauthorized, not done, default
// offline refusal), M11 advance247 console merge
// summary-audit digest chain over the held
// advance246 result (segments=5, workers=1/4
// hashes equal, formal_assets_present=0 footer
// last, formal/non-toy/tamper refuse by name
// with no text). Held-result fixtures joined
// through the real earlier layers (default-init
// + move assignment, depth < 15). Self-contained
// main (single TU, no Catch). CPU software layer
// only; real GPU NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE, formal_assets=0,
// A3 unauthorized a3_online_authorized=false.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra -fmax-include-depth=400
//   tests/test_m8_m11_advance247_aicl_m11.cpp
//   -pthread -o scratch247c/t247aicl
#include <cstdint>
#include <cstdio>
#if defined(_WIN32)
#include <windows.h>
#else
#include <pthread.h>
#endif
#include <string>
#include <utility>

#include "weftforge/render/m8_m11_advance247_aicl_m11.h"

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



Advance75AiclResult aicl75_fixture() {
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest out;
  out = cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(aicl74_fixture());
  CHECK(out.ok());
  return out;
}

Advance76AiclResult aicl76_fixture() {
  Advance76AiclResult out;
  out = cross_check_aicl_advance76_digest(aicl75_fixture());
  CHECK(out.ok());
  return out;
}

Advance77AiclResult aicl77_fixture() {
  Advance77AiclResult out;
  out = cross_check_aicl_advance77_digest(aicl76_fixture());
  CHECK(out.ok());
  return out;
}

Advance78AiclResult aicl78_fixture() {
  Advance78AiclResult out;
  out = cross_check_aicl_advance78_digest(aicl77_fixture());
  CHECK(out.ok());
  return out;
}

Advance79AiclResult aicl79_fixture() {
  Advance79AiclResult out;
  out = cross_check_aicl_advance79_digest(aicl78_fixture());
  CHECK(out.ok());
  return out;
}

Advance80AiclResult aicl80_fixture() {
  Advance80AiclResult out;
  out = cross_check_aicl_advance80_digest(aicl79_fixture());
  CHECK(out.ok());
  return out;
}

Advance81AiclResult aicl81_fixture() {
  Advance81AiclResult out;
  out = cross_check_aicl_advance81_digest(aicl80_fixture());
  CHECK(out.ok());
  return out;
}

Advance82AiclResult aicl82_fixture() {
  Advance82AiclResult out;
  out = cross_check_aicl_advance82_digest(aicl81_fixture());
  CHECK(out.ok());
  return out;
}

Advance83AiclResult aicl83_fixture() {
  Advance83AiclResult out;
  out = cross_check_aicl_advance83_digest(aicl82_fixture());
  CHECK(out.ok());
  return out;
}

Advance84AiclResult aicl84_fixture() {
  Advance84AiclResult out;
  out = cross_check_aicl_advance84_digest(aicl83_fixture());
  CHECK(out.ok());
  return out;
}

Advance85AiclResult aicl85_fixture() {
  Advance85AiclResult out;
  out = cross_check_aicl_advance85_digest(aicl84_fixture());
  CHECK(out.ok());
  return out;
}

Advance86AiclResult aicl86_fixture() {
  Advance86AiclResult out;
  out = cross_check_aicl_advance86_digest(aicl85_fixture());
  CHECK(out.ok());
  return out;
}

Advance87AiclResult aicl87_fixture() {
  Advance87AiclResult out;
  out = cross_check_aicl_advance87_digest(aicl86_fixture());
  CHECK(out.ok());
  return out;
}

Advance88AiclResult aicl88_fixture() {
  Advance88AiclResult out;
  out = cross_check_aicl_advance88_digest(aicl87_fixture());
  CHECK(out.ok());
  return out;
}

Advance89AiclResult aicl89_fixture() {
  Advance89AiclResult out;
  out = cross_check_aicl_advance89_digest(aicl88_fixture());
  CHECK(out.ok());
  return out;
}

Advance90AiclResult aicl90_fixture() {
  Advance90AiclResult out;
  out = cross_check_aicl_advance90_digest(aicl89_fixture());
  CHECK(out.ok());
  return out;
}

Advance91AiclResult aicl91_fixture() {
  Advance91AiclResult out;
  out = cross_check_aicl_advance91_digest(aicl90_fixture());
  CHECK(out.ok());
  return out;
}

Advance92AiclResult aicl92_fixture() {
  Advance92AiclResult out;
  out = cross_check_aicl_advance92_digest(aicl91_fixture());
  CHECK(out.ok());
  return out;
}

Advance93AiclResult aicl93_fixture() {
  Advance93AiclResult out;
  out = cross_check_aicl_advance93_digest(aicl92_fixture());
  CHECK(out.ok());
  return out;
}

Advance94AiclResult aicl94_fixture() {
  Advance94AiclResult out;
  out = cross_check_aicl_advance94_digest(aicl93_fixture());
  CHECK(out.ok());
  return out;
}
Advance95AiclResult aicl95_fixture() {
  Advance95AiclResult out;
  out = cross_check_aicl_advance95_digest(aicl94_fixture());
  CHECK(out.ok());
  return out;
}
Advance96AiclResult aicl96_fixture() {
  Advance96AiclResult out;
  out = cross_check_aicl_advance96_digest(aicl95_fixture());
  CHECK(out.ok());
  return out;
}
Advance97AiclResult aicl97_fixture() {
  Advance97AiclResult out;
  out = cross_check_aicl_advance97_digest(aicl96_fixture());
  CHECK(out.ok());
  return out;
}
Advance98AiclResult aicl98_fixture() {
  Advance98AiclResult out;
  out = cross_check_aicl_advance98_digest(aicl97_fixture());
  CHECK(out.ok());
  return out;
}
Advance99AiclResult aicl99_fixture() {
  Advance99AiclResult out;
  out = cross_check_aicl_advance99_digest(aicl98_fixture());
  CHECK(out.ok());
  return out;
}
Advance100AiclResult aicl100_fixture() {
  Advance100AiclResult out;
  out = cross_check_aicl_advance100_digest(aicl99_fixture());
  CHECK(out.ok());
  return out;
}

Advance101AiclResult aicl101_fixture() {
  Advance101AiclResult out;
  out = cross_check_aicl_advance101_digest(aicl100_fixture());
  CHECK(out.ok());
  return out;
}
Advance102AiclResult aicl102_fixture() {
  Advance102AiclResult out;
  out = cross_check_aicl_advance102_digest(aicl101_fixture());
  CHECK(out.ok());
  return out;
}

Advance103AiclResult aicl103_fixture() {
  Advance103AiclResult out;
  out = cross_check_aicl_advance103_digest(aicl102_fixture());
  CHECK(out.ok());
  return out;
}


Advance104AiclResult aicl104_fixture() {
  Advance104AiclResult out;
  out = cross_check_aicl_advance104_digest(aicl103_fixture());
  CHECK(out.ok());
  return out;
}

Advance105AiclResult aicl105_fixture() {
  Advance105AiclResult out;
  out = cross_check_aicl_advance105_digest(aicl104_fixture());
  CHECK(out.ok());
  return out;
}

Advance106AiclResult aicl106_fixture() {
  Advance106AiclResult out;
  out = cross_check_aicl_advance106_digest(aicl105_fixture());
  CHECK(out.ok());
  return out;
}

Advance107AiclResult aicl107_fixture() {
  Advance107AiclResult out;
  out = cross_check_aicl_advance107_digest(aicl106_fixture());
  CHECK(out.ok());
  return out;
}

Advance108AiclResult aicl108_fixture() {
  Advance107AiclResult base;
  base = aicl107_fixture();
  Advance108AiclResult out;
  out = cross_check_aicl_advance108_digest(base);
  CHECK(out.ok());
  return out;
}

Advance109AiclResult aicl109_fixture() {
  Advance108AiclResult base;
  base = aicl108_fixture();
  Advance109AiclResult out;
  out = cross_check_aicl_advance109_digest(base);
  CHECK(out.ok());
  return out;
}

Advance110AiclResult aicl110_fixture() {
  Advance109AiclResult base;
  base = aicl109_fixture();
  Advance110AiclResult out;
  out = cross_check_aicl_advance110_digest(base);
  CHECK(out.ok());
  return out;
}

Advance111AiclResult aicl111_fixture() {
  Advance110AiclResult base;
  base = aicl110_fixture();
  Advance111AiclResult out;
  out = cross_check_aicl_advance111_digest(base);
  CHECK(out.ok());
  return out;
}

Advance112AiclResult aicl112_fixture() {
  Advance111AiclResult base;
  base = aicl111_fixture();
  Advance112AiclResult out;
  out = cross_check_aicl_advance112_digest(base);
  CHECK(out.ok());
  return out;
}

Advance113AiclResult aicl113_fixture() {
  Advance112AiclResult base;
  base = aicl112_fixture();
  Advance113AiclResult out;
  out = cross_check_aicl_advance113_digest(base);
  CHECK(out.ok());
  return out;
}

Advance114AiclResult aicl114_fixture() {
  Advance113AiclResult base;
  base = aicl113_fixture();
  Advance114AiclResult out;
  out = cross_check_aicl_advance114_digest(base);
  CHECK(out.ok());
  return out;
}

Advance115AiclResult aicl115_fixture() {
  Advance114AiclResult base;
  base = aicl114_fixture();
  Advance115AiclResult out;
  out = cross_check_aicl_advance115_digest(base);
  CHECK(out.ok());
  return out;
}

Advance116AiclResult aicl116_fixture() {
  Advance115AiclResult base;
  base = aicl115_fixture();
  Advance116AiclResult out;
  out = cross_check_aicl_advance116_digest(base);
  CHECK(out.ok());
  return out;
}

Advance117AiclResult aicl117_fixture() {
  Advance116AiclResult base;
  base = aicl116_fixture();
  Advance117AiclResult out;
  out = cross_check_aicl_advance117_digest(base);
  CHECK(out.ok());
  return out;
}

Advance118AiclResult aicl118_fixture() {
  Advance117AiclResult base;
  base = aicl117_fixture();
  Advance118AiclResult out;
  out = cross_check_aicl_advance118_digest(base);
  CHECK(out.ok());
  return out;
}

Advance119AiclResult aicl119_fixture() {
  Advance118AiclResult base;
  base = aicl118_fixture();
  Advance119AiclResult out;
  out = cross_check_aicl_advance119_digest(base);
  CHECK(out.ok());
  return out;
}

Advance120AiclResult aicl120_fixture() {
  Advance119AiclResult base;
  base = aicl119_fixture();
  Advance120AiclResult out;
  out = cross_check_aicl_advance120_digest(base);
  CHECK(out.ok());
  return out;
}


Advance121AiclResult aicl121_fixture() {
  Advance120AiclResult base;
  base = aicl120_fixture();
  Advance121AiclResult out;
  out = cross_check_aicl_advance121_digest(base);
  CHECK(out.ok());
  return out;
}

Advance122AiclResult aicl122_fixture() {
  Advance121AiclResult base;
  base = aicl121_fixture();
  Advance122AiclResult out;
  out = cross_check_aicl_advance122_digest(base);
  CHECK(out.ok());
  return out;
}

Advance123AiclResult aicl123_fixture() {
  Advance122AiclResult base;
  base = aicl122_fixture();
  Advance123AiclResult out;
  out = cross_check_aicl_advance123_digest(base);
  CHECK(out.ok());
  return out;
}

Advance124AiclResult aicl124_fixture() {
  Advance123AiclResult base;
  base = aicl123_fixture();
  Advance124AiclResult out;
  out = cross_check_aicl_advance124_digest(base);
  CHECK(out.ok());
  return out;
}

Advance125AiclResult aicl125_fixture() {
  Advance124AiclResult base;
  base = aicl124_fixture();
  Advance125AiclResult out;
  out = cross_check_aicl_advance125_digest(base);
  CHECK(out.ok());
  return out;
}

Advance126AiclResult aicl126_fixture() {
  Advance125AiclResult base;
  base = aicl125_fixture();
  Advance126AiclResult out;
  out = cross_check_aicl_advance126_digest(base);
  CHECK(out.ok());
  return out;
}

Advance127AiclResult aicl127_fixture() {
  Advance126AiclResult base;
  base = aicl126_fixture();
  Advance127AiclResult out;
  out = cross_check_aicl_advance127_digest(base);
  CHECK(out.ok());
  return out;
}

Advance128AiclResult aicl128_fixture() {
  Advance127AiclResult base;
  base = aicl127_fixture();
  Advance128AiclResult out;
  out = cross_check_aicl_advance128_digest(base);
  CHECK(out.ok());
  return out;
}

Advance129AiclResult aicl129_fixture() {
  Advance128AiclResult base;
  base = aicl128_fixture();
  Advance129AiclResult out;
  out = cross_check_aicl_advance129_digest(base);
  CHECK(out.ok());
  return out;
}

Advance130AiclResult aicl130_fixture() {
  Advance129AiclResult base;
  base = aicl129_fixture();
  Advance130AiclResult out;
  out = cross_check_aicl_advance130_digest(base);
  CHECK(out.ok());
  return out;
}

Advance131AiclResult aicl131_fixture() {
  Advance130AiclResult base;
  base = aicl130_fixture();
  Advance131AiclResult out;
  out = cross_check_aicl_advance131_digest(base);
  CHECK(out.ok());
  return out;
}


Advance132AiclResult aicl132_fixture() {
  Advance131AiclResult base;
  base = aicl131_fixture();
  Advance132AiclResult out;
  out = cross_check_aicl_advance132_digest(base);
  CHECK(out.ok());
  return out;
}


Advance133AiclResult aicl133_fixture() {
  Advance132AiclResult base;
  base = aicl132_fixture();
  Advance133AiclResult out;
  out = cross_check_aicl_advance133_digest(base);
  CHECK(out.ok());
  return out;
}

Advance134AiclResult aicl134_fixture() {
  Advance133AiclResult base;
  base = aicl133_fixture();
  Advance134AiclResult out;
  out = cross_check_aicl_advance134_digest(base);
  CHECK(out.ok());
  return out;
}

Advance135AiclResult aicl135_fixture() {
  Advance134AiclResult base;
  base = aicl134_fixture();
  Advance135AiclResult out;
  out = cross_check_aicl_advance135_digest(base);
  CHECK(out.ok());
  return out;
}

Advance136AiclResult aicl136_fixture() {
  Advance135AiclResult base;
  base = aicl135_fixture();
  Advance136AiclResult out;
  out = cross_check_aicl_advance136_digest(base);
  CHECK(out.ok());
  return out;
}

Advance137AiclResult aicl137_fixture() {
  Advance136AiclResult base;
  base = aicl136_fixture();
  Advance137AiclResult out;
  out = cross_check_aicl_advance137_digest(base);
  CHECK(out.ok());
  return out;
}

Advance138AiclResult aicl138_fixture() {
  Advance137AiclResult base;
  base = aicl137_fixture();
  Advance138AiclResult out;
  out = cross_check_aicl_advance138_digest(base);
  CHECK(out.ok());
  return out;
}

Advance139AiclResult aicl139_fixture() {
  Advance138AiclResult base;
  base = aicl138_fixture();
  Advance139AiclResult out;
  out = cross_check_aicl_advance139_digest(base);
  CHECK(out.ok());
  return out;
}

Advance140AiclResult aicl140_fixture() {
  Advance139AiclResult base;
  base = aicl139_fixture();
  Advance140AiclResult out;
  out = cross_check_aicl_advance140_digest(base);
  CHECK(out.ok());
  return out;
}

Advance141AiclResult aicl141_fixture() {
  Advance140AiclResult base;
  base = aicl140_fixture();
  Advance141AiclResult out;
  out = cross_check_aicl_advance141_digest(base);
  CHECK(out.ok());
  return out;
}


Advance142AiclResult aicl142_fixture() {
  Advance141AiclResult base;
  base = aicl141_fixture();
  Advance142AiclResult out;
  out = cross_check_aicl_advance142_digest(base);
  CHECK(out.ok());
  return out;
}

Advance143AiclResult aicl143_fixture() {
  Advance142AiclResult base;
  base = aicl142_fixture();
  Advance143AiclResult out;
  out = cross_check_aicl_advance143_digest(base);
  CHECK(out.ok());
  return out;
}

Advance144AiclResult aicl144_fixture() {
  Advance143AiclResult base;
  base = aicl143_fixture();
  Advance144AiclResult out;
  out = cross_check_aicl_advance144_digest(base);
  CHECK(out.ok());
  return out;
}

Advance145AiclResult aicl145_fixture() {
  Advance144AiclResult base;
  base = aicl144_fixture();
  Advance145AiclResult out;
  out = cross_check_aicl_advance145_digest(base);
  CHECK(out.ok());
  return out;
}

Advance146AiclResult aicl146_fixture() {
  Advance145AiclResult base;
  base = aicl145_fixture();
  Advance146AiclResult out;
  out = cross_check_aicl_advance146_digest(base);
  CHECK(out.ok());
  return out;
}

Advance147AiclResult aicl147_fixture() {
  Advance146AiclResult base;
  base = aicl146_fixture();
  Advance147AiclResult out;
  out = cross_check_aicl_advance147_digest(base);
  CHECK(out.ok());
  return out;
}

Advance148AiclResult aicl148_fixture() {
  Advance147AiclResult base;
  base = aicl147_fixture();
  Advance148AiclResult out;
  out = cross_check_aicl_advance148_digest(base);
  CHECK(out.ok());
  return out;
}

Advance149AiclResult aicl149_fixture() {
  Advance148AiclResult base;
  base = aicl148_fixture();
  Advance149AiclResult out;
  out = cross_check_aicl_advance149_digest(base);
  CHECK(out.ok());
  return out;
}

Advance150AiclResult aicl150_fixture() {
  Advance149AiclResult base;
  base = aicl149_fixture();
  Advance150AiclResult out;
  out = cross_check_aicl_advance150_digest(base);
  CHECK(out.ok());
  return out;
}

Advance151AiclResult aicl151_fixture() {
  Advance150AiclResult base;
  base = aicl150_fixture();
  Advance151AiclResult out;
  out = cross_check_aicl_advance151_digest(base);
  CHECK(out.ok());
  return out;
}

Advance152AiclResult aicl152_fixture() {
  Advance151AiclResult base;
  base = aicl151_fixture();
  Advance152AiclResult out;
  out = cross_check_aicl_advance152_digest(base);
  CHECK(out.ok());
  return out;
}


Advance153AiclResult aicl153_fixture() {
  Advance152AiclResult base;
  base = aicl152_fixture();
  Advance153AiclResult out;
  out = cross_check_aicl_advance153_digest(base);
  CHECK(out.ok());
  return out;
}


Advance154AiclResult aicl154_fixture() {
  Advance153AiclResult base;
  base = aicl153_fixture();
  Advance154AiclResult out;
  out = cross_check_aicl_advance154_digest(base);
  CHECK(out.ok());
  return out;
}

Advance155AiclResult aicl155_fixture() {
  Advance154AiclResult base;
  base = aicl154_fixture();
  Advance155AiclResult out;
  out = cross_check_aicl_advance155_digest(base);
  CHECK(out.ok());
  return out;
}

Advance156AiclResult aicl156_fixture() {
  Advance155AiclResult base;
  base = aicl155_fixture();
  Advance156AiclResult out;
  out = cross_check_aicl_advance156_digest(base);
  CHECK(out.ok());
  return out;
}


Advance157AiclResult aicl157_fixture() {
  Advance156AiclResult base;
  base = aicl156_fixture();
  Advance157AiclResult out;
  out = cross_check_aicl_advance157_digest(base);
  CHECK(out.ok());
  return out;
}

Advance158AiclResult aicl158_fixture() {
  Advance157AiclResult base;
  base = aicl157_fixture();
  Advance158AiclResult out;
  out = cross_check_aicl_advance158_digest(base);
  CHECK(out.ok());
  return out;
}

Advance159AiclResult aicl159_fixture() {
  Advance158AiclResult base;
  base = aicl158_fixture();
  Advance159AiclResult out;
  out = cross_check_aicl_advance159_digest(base);
  CHECK(out.ok());
  return out;
}

Advance160AiclResult aicl160_fixture() {
  Advance159AiclResult base;
  base = aicl159_fixture();
  Advance160AiclResult out;
  out = cross_check_aicl_advance160_digest(base);
  CHECK(out.ok());
  return out;
}

Advance161AiclResult aicl161_fixture() {
  Advance160AiclResult base;
  base = aicl160_fixture();
  Advance161AiclResult out;
  out = cross_check_aicl_advance161_digest(base);
  CHECK(out.ok());
  return out;
}

Advance162AiclResult aicl162_fixture() {
  Advance161AiclResult base;
  base = aicl161_fixture();
  Advance162AiclResult out;
  out = cross_check_aicl_advance162_digest(base);
  CHECK(out.ok());
  return out;
}

Advance163AiclResult aicl163_fixture() {
  Advance162AiclResult base;
  base = aicl162_fixture();
  Advance163AiclResult out;
  out = cross_check_aicl_advance163_digest(base);
  CHECK(out.ok());
  return out;
}

Advance164AiclResult aicl164_fixture() {
  Advance163AiclResult base;
  base = aicl163_fixture();
  Advance164AiclResult out;
  out = cross_check_aicl_advance164_digest(base);
  CHECK(out.ok());
  return out;
}

Advance165AiclResult aicl165_fixture() {
  Advance164AiclResult base;
  base = aicl164_fixture();
  Advance165AiclResult out;
  out = cross_check_aicl_advance165_digest(base);
  CHECK(out.ok());
  return out;
}

Advance166AiclResult aicl166_fixture() {
  Advance165AiclResult base;
  base = aicl165_fixture();
  Advance166AiclResult out;
  out = cross_check_aicl_advance166_digest(base);
  CHECK(out.ok());
  return out;
}

Advance167AiclResult aicl167_fixture() {
  Advance166AiclResult base;
  base = aicl166_fixture();
  Advance167AiclResult out;
  out = cross_check_aicl_advance167_digest(base);
  CHECK(out.ok());
  return out;
}

Advance168AiclResult aicl168_fixture() {
  Advance167AiclResult base;
  base = aicl167_fixture();
  Advance168AiclResult out;
  out = cross_check_aicl_advance168_digest(base);
  CHECK(out.ok());
  return out;
}

Advance169AiclResult aicl169_fixture() {
  Advance168AiclResult base;
  base = aicl168_fixture();
  Advance169AiclResult out;
  out = cross_check_aicl_advance169_digest(base);
  CHECK(out.ok());
  return out;
}

Advance170AiclResult aicl170_fixture() {
  Advance169AiclResult base;
  base = aicl169_fixture();
  Advance170AiclResult out;
  out = cross_check_aicl_advance170_digest(base);
  CHECK(out.ok());
  return out;
}

Advance171AiclResult aicl171_fixture() {
  Advance170AiclResult base;
  base = aicl170_fixture();
  Advance171AiclResult out;
  out = cross_check_aicl_advance171_digest(base);
  CHECK(out.ok());
  return out;
}


Advance172AiclResult aicl172_fixture() {
  Advance171AiclResult base;
  base = aicl171_fixture();
  Advance172AiclResult out;
  out = cross_check_aicl_advance172_digest(base);
  CHECK(out.ok());
  return out;
}

Advance173AiclResult aicl173_fixture() {
  Advance172AiclResult base;
  base = aicl172_fixture();
  Advance173AiclResult out;
  out = cross_check_aicl_advance173_digest(base);
  CHECK(out.ok());
  return out;
}


Advance174AiclResult aicl174_fixture() {
  Advance173AiclResult base;
  base = aicl173_fixture();
  Advance174AiclResult out;
  out = cross_check_aicl_advance174_digest(base);
  CHECK(out.ok());
  return out;
}


Advance175AiclResult aicl175_fixture() {
  Advance174AiclResult base;
  base = aicl174_fixture();
  Advance175AiclResult out;
  out = cross_check_aicl_advance175_digest(base);
  CHECK(out.ok());
  return out;
}


Advance176AiclResult aicl176_fixture() {
  Advance175AiclResult base;
  base = aicl175_fixture();
  Advance176AiclResult out;
  out = cross_check_aicl_advance176_digest(base);
  CHECK(out.ok());
  return out;
}

Advance177AiclResult aicl177_fixture() {
  Advance176AiclResult base;
  base = aicl176_fixture();
  Advance177AiclResult out;
  out = cross_check_aicl_advance177_digest(base);
  CHECK(out.ok());
  return out;
}

Advance178AiclResult aicl178_fixture() {
  Advance177AiclResult base;
  base = aicl177_fixture();
  Advance178AiclResult out;
  out = cross_check_aicl_advance178_digest(base);
  CHECK(out.ok());
  return out;
}

Advance179AiclResult aicl179_fixture() {
  Advance178AiclResult base;
  base = aicl178_fixture();
  Advance179AiclResult out;
  out = cross_check_aicl_advance179_digest(base);
  CHECK(out.ok());
  return out;
}


Advance180AiclResult aicl180_fixture() {
  Advance179AiclResult base;
  base = aicl179_fixture();
  Advance180AiclResult out;
  out = cross_check_aicl_advance180_digest(base);
  CHECK(out.ok());
  return out;
}

Advance181AiclResult aicl181_fixture() {
  Advance180AiclResult base;
  base = aicl180_fixture();
  Advance181AiclResult out;
  out = cross_check_aicl_advance181_digest(base);
  CHECK(out.ok());
  return out;
}

Advance182AiclResult aicl182_fixture() {
  Advance181AiclResult base;
  base = aicl181_fixture();
  Advance182AiclResult out;
  out = cross_check_aicl_advance182_digest(base);
  CHECK(out.ok());
  return out;
}

Advance183AiclResult aicl183_fixture() {
  Advance182AiclResult base;
  base = aicl182_fixture();
  Advance183AiclResult out;
  out = cross_check_aicl_advance183_digest(base);
  CHECK(out.ok());
  return out;
}

Advance184AiclResult aicl184_fixture() {
  Advance183AiclResult base;
  base = aicl183_fixture();
  Advance184AiclResult out;
  out = cross_check_aicl_advance184_digest(base);
  CHECK(out.ok());
  return out;
}

Advance185AiclResult aicl185_fixture() {
  Advance184AiclResult base;
  base = aicl184_fixture();
  Advance185AiclResult out;
  out = cross_check_aicl_advance185_digest(base);
  CHECK(out.ok());
  return out;
}

Advance186AiclResult aicl186_fixture() {
  Advance185AiclResult base;
  base = aicl185_fixture();
  Advance186AiclResult out;
  out = cross_check_aicl_advance186_digest(base);
  CHECK(out.ok());
  return out;
}

Advance187AiclResult aicl187_fixture() {
  Advance186AiclResult base;
  base = aicl186_fixture();
  Advance187AiclResult out;
  out = cross_check_aicl_advance187_digest(base);
  CHECK(out.ok());
  return out;
}

Advance188AiclResult aicl188_fixture() {
  Advance187AiclResult base;
  base = aicl187_fixture();
  Advance188AiclResult out;
  out = cross_check_aicl_advance188_digest(base);
  CHECK(out.ok());
  return out;
}

Advance189AiclResult aicl189_fixture() {
  Advance188AiclResult base;
  base = aicl188_fixture();
  Advance189AiclResult out;
  out = cross_check_aicl_advance189_digest(base);
  CHECK(out.ok());
  return out;
}

Advance190AiclResult aicl190_fixture() {
  Advance189AiclResult base;
  base = aicl189_fixture();
  Advance190AiclResult out;
  out = cross_check_aicl_advance190_digest(base);
  CHECK(out.ok());
  return out;
}

Advance191AiclResult aicl191_fixture() {
  Advance190AiclResult base;
  base = aicl190_fixture();
  Advance191AiclResult out;
  out = cross_check_aicl_advance191_digest(base);
  CHECK(out.ok());
  return out;
}

Advance192AiclResult aicl192_fixture() {
  Advance191AiclResult base;
  base = aicl191_fixture();
  Advance192AiclResult out;
  out = cross_check_aicl_advance192_digest(base);
  CHECK(out.ok());
  return out;
}

Advance193AiclResult aicl193_fixture() {
  Advance192AiclResult base;
  base = aicl192_fixture();
  Advance193AiclResult out;
  out = cross_check_aicl_advance193_digest(base);
  CHECK(out.ok());
  return out;
}

Advance194AiclResult aicl194_fixture() {
  Advance193AiclResult base;
  base = aicl193_fixture();
  Advance194AiclResult out;
  out = cross_check_aicl_advance194_digest(base);
  CHECK(out.ok());
  return out;
}

Advance195AiclResult aicl195_fixture() {
  Advance194AiclResult base;
  base = aicl194_fixture();
  Advance195AiclResult out;
  out = cross_check_aicl_advance195_digest(base);
  CHECK(out.ok());
  return out;
}


Advance196AiclResult aicl196_fixture() {
  Advance195AiclResult base;
  base = aicl195_fixture();
  Advance196AiclResult out;
  out = cross_check_aicl_advance196_digest(base);
  CHECK(out.ok());
  return out;
}

Advance197AiclResult aicl197_fixture() {
  Advance196AiclResult base;
  base = aicl196_fixture();
  Advance197AiclResult out;
  out = cross_check_aicl_advance197_digest(base);
  CHECK(out.ok());
  return out;
}

Advance198AiclResult aicl198_fixture() {
  Advance197AiclResult base;
  base = aicl197_fixture();
  Advance198AiclResult out;
  out = cross_check_aicl_advance198_digest(base);
  CHECK(out.ok());
  return out;
}

Advance199AiclResult aicl199_fixture() {
  Advance198AiclResult base;
  base = aicl198_fixture();
  Advance199AiclResult out;
  out = cross_check_aicl_advance199_digest(base);
  CHECK(out.ok());
  return out;
}

Advance200AiclResult aicl200_fixture() {
  Advance199AiclResult base;
  base = aicl199_fixture();
  Advance200AiclResult out;
  out = cross_check_aicl_advance200_digest(base);
  CHECK(out.ok());
  return out;
}

Advance201AiclResult aicl201_fixture() {
  Advance200AiclResult base;
  base = aicl200_fixture();
  Advance201AiclResult out;
  out = cross_check_aicl_advance201_digest(base);
  CHECK(out.ok());
  return out;
}

Advance202AiclResult aicl202_fixture() {
  Advance201AiclResult base;
  base = aicl201_fixture();
  Advance202AiclResult out;
  out = cross_check_aicl_advance202_digest(base);
  CHECK(out.ok());
  return out;
}

Advance203AiclResult aicl203_fixture() {
  Advance202AiclResult base;
  base = aicl202_fixture();
  Advance203AiclResult out;
  out = cross_check_aicl_advance203_digest(base);
  CHECK(out.ok());
  return out;
}

Advance204AiclResult aicl204_fixture() {
  Advance203AiclResult base;
  base = aicl203_fixture();
  Advance204AiclResult out;
  out = cross_check_aicl_advance204_digest(base);
  CHECK(out.ok());
  return out;
}

Advance205AiclResult aicl205_fixture() {
  Advance204AiclResult base;
  base = aicl204_fixture();
  Advance205AiclResult out;
  out = cross_check_aicl_advance205_digest(base);
  CHECK(out.ok());
  return out;
}

Advance206AiclResult aicl206_fixture() {
  Advance205AiclResult base;
  base = aicl205_fixture();
  Advance206AiclResult out;
  out = cross_check_aicl_advance206_digest(base);
  CHECK(out.ok());
  return out;
}

Advance207AiclResult aicl207_fixture() {
  Advance206AiclResult base;
  base = aicl206_fixture();
  Advance207AiclResult out;
  out = cross_check_aicl_advance207_digest(base);
  CHECK(out.ok());
  return out;
}

Advance208AiclResult aicl208_fixture() {
  Advance207AiclResult base;
  base = aicl207_fixture();
  Advance208AiclResult out;
  out = cross_check_aicl_advance208_digest(base);
  CHECK(out.ok());
  return out;
}

Advance209AiclResult aicl209_fixture() {
  Advance208AiclResult base;
  base = aicl208_fixture();
  Advance209AiclResult out;
  out = cross_check_aicl_advance209_digest(base);
  CHECK(out.ok());
  return out;
}

Advance210AiclResult aicl210_fixture() {
  Advance209AiclResult base;
  base = aicl209_fixture();
  Advance210AiclResult out;
  out = cross_check_aicl_advance210_digest(base);
  CHECK(out.ok());
  return out;
}

Advance211AiclResult aicl211_fixture() {
  Advance210AiclResult base;
  base = aicl210_fixture();
  Advance211AiclResult out;
  out = cross_check_aicl_advance211_digest(base);
  CHECK(out.ok());
  return out;
}


Advance212AiclResult aicl212_fixture() {
  Advance211AiclResult base;
  base = aicl211_fixture();
  Advance212AiclResult out;
  out = cross_check_aicl_advance212_digest(base);
  CHECK(out.ok());
  return out;
}


Advance213AiclResult aicl213_fixture() {
  Advance212AiclResult base;
  base = aicl212_fixture();
  Advance213AiclResult out;
  out = cross_check_aicl_advance213_digest(base);
  CHECK(out.ok());
  return out;
}


Advance214AiclResult aicl214_fixture() {
  Advance213AiclResult base;
  base = aicl213_fixture();
  Advance214AiclResult out;
  out = cross_check_aicl_advance214_digest(base);
  CHECK(out.ok());
  return out;
}

Advance215AiclResult aicl215_fixture() {
  Advance214AiclResult base;
  base = aicl214_fixture();
  Advance215AiclResult out;
  out = cross_check_aicl_advance215_digest(base);
  CHECK(out.ok());
  return out;
}

Advance216AiclResult aicl216_fixture() {
  Advance215AiclResult base;
  base = aicl215_fixture();
  Advance216AiclResult out;
  out = cross_check_aicl_advance216_digest(base);
  CHECK(out.ok());
  return out;
}


Advance217AiclResult aicl217_fixture() {
  Advance216AiclResult base;
  base = aicl216_fixture();
  Advance217AiclResult out;
  out = cross_check_aicl_advance217_digest(base);
  CHECK(out.ok());
  return out;
}

Advance218AiclResult aicl218_fixture() {
  Advance217AiclResult base;
  base = aicl217_fixture();
  Advance218AiclResult out;
  out = cross_check_aicl_advance218_digest(base);
  CHECK(out.ok());
  return out;
}

Advance219AiclResult aicl219_fixture() {
  Advance218AiclResult base;
  base = aicl218_fixture();
  Advance219AiclResult out;
  out = cross_check_aicl_advance219_digest(base);
  CHECK(out.ok());
  return out;
}

Advance220AiclResult aicl220_fixture() {
  Advance219AiclResult base;
  base = aicl219_fixture();
  Advance220AiclResult out;
  out = cross_check_aicl_advance220_digest(base);
  CHECK(out.ok());
  return out;
}

Advance221AiclResult aicl221_fixture() {
  Advance220AiclResult base;
  base = aicl220_fixture();
  Advance221AiclResult out;
  out = cross_check_aicl_advance221_digest(base);
  CHECK(out.ok());
  return out;
}


Advance222AiclResult aicl222_fixture() {
  Advance221AiclResult base;
  base = aicl221_fixture();
  Advance222AiclResult out;
  out = cross_check_aicl_advance222_digest(base);
  CHECK(out.ok());
  return out;
}


Advance223AiclResult aicl223_fixture() {
  Advance222AiclResult base;
  base = aicl222_fixture();
  Advance223AiclResult out;
  out = cross_check_aicl_advance223_digest(base);
  CHECK(out.ok());
  return out;
}

Advance224AiclResult aicl224_fixture() {
  Advance223AiclResult base;
  base = aicl223_fixture();
  Advance224AiclResult out;
  out = cross_check_aicl_advance224_digest(base);
  CHECK(out.ok());
  return out;
}

Advance225AiclResult aicl225_fixture() {
  Advance224AiclResult base;
  base = aicl224_fixture();
  Advance225AiclResult out;
  out = cross_check_aicl_advance225_digest(base);
  CHECK(out.ok());
  return out;
}

Advance226AiclResult aicl226_fixture() {
  Advance225AiclResult base;
  base = aicl225_fixture();
  Advance226AiclResult out;
  out = cross_check_aicl_advance226_digest(base);
  CHECK(out.ok());
  return out;
}


Advance227AiclResult aicl227_fixture() {
  Advance226AiclResult base;
  base = aicl226_fixture();
  Advance227AiclResult out;
  out = cross_check_aicl_advance227_digest(base);
  CHECK(out.ok());
  return out;
}

Advance228AiclResult aicl228_fixture() {
  Advance227AiclResult base;
  base = aicl227_fixture();
  Advance228AiclResult out;
  out = cross_check_aicl_advance228_digest(base);
  CHECK(out.ok());
  return out;
}


Advance229AiclResult aicl229_fixture() {
  Advance228AiclResult base;
  base = aicl228_fixture();
  Advance229AiclResult out;
  out = cross_check_aicl_advance229_digest(base);
  CHECK(out.ok());
  return out;
}


Advance230AiclResult aicl230_fixture() {
  Advance229AiclResult base;
  base = aicl229_fixture();
  Advance230AiclResult out;
  out = cross_check_aicl_advance230_digest(base);
  CHECK(out.ok());
  return out;
}

Advance231AiclResult aicl231_fixture() {
  Advance230AiclResult base;
  base = aicl230_fixture();
  Advance231AiclResult out;
  out = cross_check_aicl_advance231_digest(base);
  CHECK(out.ok());
  return out;
}


Advance232AiclResult aicl232_fixture() {
  Advance231AiclResult base;
  base = aicl231_fixture();
  Advance232AiclResult out;
  out = cross_check_aicl_advance232_digest(base);
  CHECK(out.ok());
  return out;
}

Advance233AiclResult aicl233_fixture() {
  Advance232AiclResult base;
  base = aicl232_fixture();
  Advance233AiclResult out;
  out = cross_check_aicl_advance233_digest(base);
  CHECK(out.ok());
  return out;
}

Advance234AiclResult aicl234_fixture() {
  Advance233AiclResult base;
  base = aicl233_fixture();
  Advance234AiclResult out;
  out = cross_check_aicl_advance234_digest(base);
  CHECK(out.ok());
  return out;
}

Advance235AiclResult aicl235_fixture() {
  Advance234AiclResult base;
  base = aicl234_fixture();
  Advance235AiclResult out;
  out = cross_check_aicl_advance235_digest(base);
  CHECK(out.ok());
  return out;
}

Advance236AiclResult aicl236_fixture() {
  Advance235AiclResult base;
  base = aicl235_fixture();
  Advance236AiclResult out;
  out = cross_check_aicl_advance236_digest(base);
  CHECK(out.ok());
  return out;
}

Advance237AiclResult aicl237_fixture() {
  Advance236AiclResult base;
  base = aicl236_fixture();
  Advance237AiclResult out;
  out = cross_check_aicl_advance237_digest(base);
  CHECK(out.ok());
  return out;
}

Advance238AiclResult aicl238_fixture() {
  Advance237AiclResult base;
  base = aicl237_fixture();
  Advance238AiclResult out;
  out = cross_check_aicl_advance238_digest(base);
  CHECK(out.ok());
  return out;
}

Advance239AiclResult aicl239_fixture() {
  Advance238AiclResult base;
  base = aicl238_fixture();
  Advance239AiclResult out;
  out = cross_check_aicl_advance239_digest(base);
  CHECK(out.ok());
  return out;
}

Advance240AiclResult aicl240_fixture() {
  Advance239AiclResult base;
  base = aicl239_fixture();
  Advance240AiclResult out;
  out = cross_check_aicl_advance240_digest(base);
  CHECK(out.ok());
  return out;
}

Advance241AiclResult aicl241_fixture() {
  Advance240AiclResult base;
  base = aicl240_fixture();
  Advance241AiclResult out;
  out = cross_check_aicl_advance241_digest(base);
  CHECK(out.ok());
  return out;
}

Advance242AiclResult aicl242_fixture() {
  Advance241AiclResult base;
  base = aicl241_fixture();
  Advance242AiclResult out;
  out = cross_check_aicl_advance242_digest(base);
  CHECK(out.ok());
  return out;
}

Advance243AiclResult aicl243_fixture() {
  Advance242AiclResult base;
  base = aicl242_fixture();
  Advance243AiclResult out;
  out = cross_check_aicl_advance243_digest(base);
  CHECK(out.ok());
  return out;
}


Advance244AiclResult aicl244_fixture() {
  Advance243AiclResult base;
  base = aicl243_fixture();
  Advance244AiclResult out;
  out = cross_check_aicl_advance244_digest(base);
  CHECK(out.ok());
  return out;
}

Advance245AiclResult aicl245_fixture() {
  Advance244AiclResult base;
  base = aicl244_fixture();
  Advance245AiclResult out;
  out = cross_check_aicl_advance245_digest(base);
  CHECK(out.ok());
  return out;
}

Advance246AiclResult aicl246_fixture() {
  Advance245AiclResult base;
  base = aicl245_fixture();
  Advance246AiclResult out;
  out = cross_check_aicl_advance246_digest(base);
  CHECK(out.ok());
  return out;
}

void test_aicl_advance247_digest() {
  Advance246AiclResult base;
  base = aicl246_fixture();
  Advance247AiclResult out;
  out = cross_check_aicl_advance247_digest(base);
  CHECK(out.ok());
  CHECK(out.step_count == 22);
  CHECK(out.event_count == 6);
  CHECK(out.detail_blocks == 17);
  CHECK(out.four_way_steps == 22);
  CHECK(out.silent_changes == 0);
  CHECK(!out.ai_policy_online_allowed);
  CHECK(out.ai_policy_authorize_denied);
  CHECK(!out.ai_policy_widened);
  CHECK(!out.a3_online_authorized);
  CHECK(out.line_count == base.line_count + 2);
  CHECK(out.base_line_count == base.line_count);
  CHECK(out.text.rfind(base.text, 0) == 0);
  CHECK(contains(out.text, "a3_online_authorized=false"));
  CHECK(out.hash == advance20_detail::fnv1a(out.text));
  CHECK(out.lines.size() == 1);
  CHECK(contains(out.lines[0], "steps=22"));
  CHECK(contains(out.lines[0],
                 "a3_online_authorized=false"));
  CHECK(contains(out.lines[0], "AiOnlineDenied"));
}

void test_aicl_advance247_refusals() {
  Advance246AiclResult base;
  base = aicl246_fixture();
  Advance247AiclConfig cfg;
  cfg.a3_online_authorized = true;
  Advance247AiclResult denied;
  denied =
      cross_check_aicl_advance247_digest(base, cfg);
  CHECK(!denied.ok());
  CHECK(contains(denied.error, "A3_ONLINE_DENIED"));
  CHECK(denied.text.empty() && denied.lines.empty());
  CHECK(!denied.a3_online_authorized);
  { Advance247AiclConfig fresh_cfg;
    cfg = std::move(fresh_cfg); }
  cfg.ai_policy_widened = true;
  CHECK(contains(
      cross_check_aicl_advance247_digest(base, cfg).error,
      "AI_POLICY_WIDENED"));
  { Advance247AiclConfig fresh_cfg;
    cfg = std::move(fresh_cfg); }
  cfg.width = 10;
  CHECK(contains(
      cross_check_aicl_advance247_digest(base, cfg).error,
      "WIDTH_TOO_SMALL"));
  Advance246AiclResult bad;
  bad = base;
  bad.a3_online_authorized = true;
  CHECK(contains(
      cross_check_aicl_advance247_digest(bad).error,
      "BASE_POLICY_DRIFT"));
  bad = base;
  bad.step_count = 21;
  CHECK(contains(
      cross_check_aicl_advance247_digest(bad).error,
      "PROFILE_DRIFT"));
  bad = base;
  bad.four_way_steps = 21;
  CHECK(contains(
      cross_check_aicl_advance247_digest(bad).error,
      "STEP_COUNT_MISMATCH"));
  bad = base;
  bad.silent_changes = 1;
  CHECK(contains(
      cross_check_aicl_advance247_digest(bad).error,
      "SILENT_CHANGES"));
  bad = base;
  bad.text += "tamper\n";
  CHECK(contains(
      cross_check_aicl_advance247_digest(bad).error,
      "TEXT_HASH_MISMATCH"));
  bad = base;
  bad.line_count += 1;
  CHECK(contains(
      cross_check_aicl_advance247_digest(bad).error,
      "LINE_COUNT_MISMATCH"));
  bad = base;
  bad.text = "no footer here\n";
  bad.line_count = 1;
  bad.hash = advance20_detail::fnv1a(bad.text);
  CHECK(contains(
      cross_check_aicl_advance247_digest(bad).error,
      "A3_FOOTER_MISSING"));
  bad = base;
  bad.error = "AICL_X_REFUSED";
  CHECK(contains(
      cross_check_aicl_advance247_digest(bad).error,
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
  base.chain_hash = 0x1126;
  base.console_hash = 0x2243;
  base.deterministic_hash = 0x3333;
  base.per_run_deterministic_hashes.clear();
  base.per_run_deterministic_hashes.push_back(0x4444);
  base.per_run_deterministic_hashes.push_back(0x4444);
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



Advance75M11Result m11_75_fixture() {
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest out;
  out = render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(m11_74_fixture());
  CHECK(out.ok());
  return out;
}

Advance76M11Result m11_76_fixture() {
  Advance76M11Result out;
  out = render_m11_advance76_merge_digest(m11_75_fixture());
  CHECK(out.ok());
  return out;
}

Advance77M11Result m11_77_fixture() {
  Advance77M11Result out;
  out = render_m11_advance77_merge_digest(m11_76_fixture());
  CHECK(out.ok());
  return out;
}

Advance78M11Result m11_78_fixture() {
  Advance78M11Result out;
  out = render_m11_advance78_merge_digest(m11_77_fixture());
  CHECK(out.ok());
  return out;
}

Advance79M11Result m11_79_fixture() {
  Advance79M11Result out;
  out = render_m11_advance79_merge_digest(m11_78_fixture());
  CHECK(out.ok());
  return out;
}

Advance80M11Result m11_80_fixture() {
  Advance80M11Result out;
  out = render_m11_advance80_merge_digest(m11_79_fixture());
  CHECK(out.ok());
  return out;
}

Advance81M11Result m11_81_fixture() {
  Advance81M11Result out;
  out = render_m11_advance81_merge_digest(m11_80_fixture());
  CHECK(out.ok());
  return out;
}

Advance82M11Result m11_82_fixture() {
  Advance82M11Result out;
  out = render_m11_advance82_merge_digest(m11_81_fixture());
  CHECK(out.ok());
  return out;
}

Advance83M11Result m11_83_fixture() {
  Advance83M11Result out;
  out = render_m11_advance83_merge_digest(m11_82_fixture());
  CHECK(out.ok());
  return out;
}

Advance84M11Result m11_84_fixture() {
  Advance84M11Result out;
  out = render_m11_advance84_merge_digest(m11_83_fixture());
  CHECK(out.ok());
  return out;
}

Advance85M11Result m11_85_fixture() {
  Advance85M11Result out;
  out = render_m11_advance85_merge_digest(m11_84_fixture());
  CHECK(out.ok());
  return out;
}

Advance86M11Result m11_86_fixture() {
  Advance86M11Result out;
  out = render_m11_advance86_merge_digest(m11_85_fixture());
  CHECK(out.ok());
  return out;
}

Advance87M11Result m11_87_fixture() {
  Advance87M11Result out;
  out = render_m11_advance87_merge_digest(m11_86_fixture());
  CHECK(out.ok());
  return out;
}

Advance88M11Result m11_88_fixture() {
  Advance88M11Result out;
  out = render_m11_advance88_merge_digest(m11_87_fixture());
  CHECK(out.ok());
  return out;
}

Advance89M11Result m11_89_fixture() {
  Advance89M11Result out;
  out = render_m11_advance89_merge_digest(m11_88_fixture());
  CHECK(out.ok());
  return out;
}

Advance90M11Result m11_90_fixture() {
  Advance90M11Result out;
  out = render_m11_advance90_merge_digest(m11_89_fixture());
  CHECK(out.ok());
  return out;
}

Advance91M11Result m11_91_fixture() {
  Advance91M11Result out;
  out = render_m11_advance91_merge_digest(m11_90_fixture());
  CHECK(out.ok());
  return out;
}

Advance92M11Result m11_92_fixture() {
  Advance92M11Result out;
  out = render_m11_advance92_merge_digest(m11_91_fixture());
  CHECK(out.ok());
  return out;
}

Advance93M11Result m11_93_fixture() {
  Advance93M11Result out;
  out = render_m11_advance93_merge_digest(m11_92_fixture());
  CHECK(out.ok());
  return out;
}

Advance94M11Result m11_94_fixture() {
  Advance94M11Result out;
  out = render_m11_advance94_merge_digest(m11_93_fixture());
  CHECK(out.ok());
  return out;
}
Advance95M11Result m11_95_fixture() {
  Advance95M11Result out;
  out = render_m11_advance95_merge_digest(m11_94_fixture());
  CHECK(out.ok());
  return out;
}
Advance96M11Result m11_96_fixture() {
  Advance96M11Result out;
  out = render_m11_advance96_merge_digest(m11_95_fixture());
  CHECK(out.ok());
  return out;
}
Advance97M11Result m11_97_fixture() {
  Advance97M11Result out;
  out = render_m11_advance97_merge_digest(m11_96_fixture());
  CHECK(out.ok());
  return out;
}
Advance98M11Result m11_98_fixture() {
  Advance98M11Result out;
  out = render_m11_advance98_merge_digest(m11_97_fixture());
  CHECK(out.ok());
  return out;
}
Advance99M11Result m11_99_fixture() {
  Advance99M11Result out;
  out = render_m11_advance99_merge_digest(m11_98_fixture());
  CHECK(out.ok());
  return out;
}
Advance100M11Result m11_100_fixture() {
  Advance100M11Result out;
  out = render_m11_advance100_merge_digest(m11_99_fixture());
  CHECK(out.ok());
  return out;
}

Advance101M11Result m11_101_fixture() {
  Advance101M11Result out;
  out = render_m11_advance101_merge_digest(m11_100_fixture());
  CHECK(out.ok());
  return out;
}
Advance102M11Result m11_102_fixture() {
  Advance102M11Result out;
  out = render_m11_advance102_merge_digest(m11_101_fixture());
  CHECK(out.ok());
  return out;
}

Advance103M11Result m11_103_fixture() {
  Advance103M11Result out;
  out = render_m11_advance103_merge_digest(m11_102_fixture());
  CHECK(out.ok());
  return out;
}


Advance104M11Result m11_104_fixture() {
  Advance104M11Result out;
  out = render_m11_advance104_merge_digest(m11_103_fixture());
  CHECK(out.ok());
  return out;
}

Advance105M11Result m11_105_fixture() {
  Advance105M11Result out;
  out = render_m11_advance105_merge_digest(m11_104_fixture());
  CHECK(out.ok());
  return out;
}

Advance106M11Result m11_106_fixture() {
  Advance106M11Result out;
  out = render_m11_advance106_merge_digest(m11_105_fixture());
  CHECK(out.ok());
  return out;
}

Advance107M11Result m11_107_fixture() {
  Advance107M11Result out;
  out = render_m11_advance107_merge_digest(m11_106_fixture());
  CHECK(out.ok());
  return out;
}

Advance108M11Result m11_108_fixture() {
  Advance107M11Result base;
  base = m11_107_fixture();
  Advance108M11Result out;
  out = render_m11_advance108_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance109M11Result m11_109_fixture() {
  Advance108M11Result base;
  base = m11_108_fixture();
  Advance109M11Result out;
  out = render_m11_advance109_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance110M11Result m11_110_fixture() {
  Advance109M11Result base;
  base = m11_109_fixture();
  Advance110M11Result out;
  out = render_m11_advance110_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance111M11Result m11_111_fixture() {
  Advance110M11Result base;
  base = m11_110_fixture();
  Advance111M11Result out;
  out = render_m11_advance111_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance112M11Result m11_112_fixture() {
  Advance111M11Result base;
  base = m11_111_fixture();
  Advance112M11Result out;
  out = render_m11_advance112_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance113M11Result m11_113_fixture() {
  Advance112M11Result base;
  base = m11_112_fixture();
  Advance113M11Result out;
  out = render_m11_advance113_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance114M11Result m11_114_fixture() {
  Advance113M11Result base;
  base = m11_113_fixture();
  Advance114M11Result out;
  out = render_m11_advance114_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance115M11Result m11_115_fixture() {
  Advance114M11Result base;
  base = m11_114_fixture();
  Advance115M11Result out;
  out = render_m11_advance115_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance116M11Result m11_116_fixture() {
  Advance115M11Result base;
  base = m11_115_fixture();
  Advance116M11Result out;
  out = render_m11_advance116_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance117M11Result m11_117_fixture() {
  Advance116M11Result base;
  base = m11_116_fixture();
  Advance117M11Result out;
  out = render_m11_advance117_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance118M11Result m11_118_fixture() {
  Advance117M11Result base;
  base = m11_117_fixture();
  Advance118M11Result out;
  out = render_m11_advance118_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance119M11Result m11_119_fixture() {
  Advance118M11Result base;
  base = m11_118_fixture();
  Advance119M11Result out;
  out = render_m11_advance119_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance120M11Result m11_120_fixture() {
  Advance119M11Result base;
  base = m11_119_fixture();
  Advance120M11Result out;
  out = render_m11_advance120_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance121M11Result m11_121_fixture() {
  Advance120M11Result base;
  base = m11_120_fixture();
  Advance121M11Result out;
  out = render_m11_advance121_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance122M11Result m11_122_fixture() {
  Advance121M11Result base;
  base = m11_121_fixture();
  Advance122M11Result out;
  out = render_m11_advance122_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance123M11Result m11_123_fixture() {
  Advance122M11Result base;
  base = m11_122_fixture();
  Advance123M11Result out;
  out = render_m11_advance123_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance124M11Result m11_124_fixture() {
  Advance123M11Result base;
  base = m11_123_fixture();
  Advance124M11Result out;
  out = render_m11_advance124_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance125M11Result m11_125_fixture() {
  Advance124M11Result base;
  base = m11_124_fixture();
  Advance125M11Result out;
  out = render_m11_advance125_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance126M11Result m11_126_fixture() {
  Advance125M11Result base;
  base = m11_125_fixture();
  Advance126M11Result out;
  out = render_m11_advance126_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance127M11Result m11_127_fixture() {
  Advance126M11Result base;
  base = m11_126_fixture();
  Advance127M11Result out;
  out = render_m11_advance127_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance128M11Result m11_128_fixture() {
  Advance127M11Result base;
  base = m11_127_fixture();
  Advance128M11Result out;
  out = render_m11_advance128_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance129M11Result m11_129_fixture() {
  Advance128M11Result base;
  base = m11_128_fixture();
  Advance129M11Result out;
  out = render_m11_advance129_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance130M11Result m11_130_fixture() {
  Advance129M11Result base;
  base = m11_129_fixture();
  Advance130M11Result out;
  out = render_m11_advance130_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance131M11Result m11_131_fixture() {
  Advance130M11Result base;
  base = m11_130_fixture();
  Advance131M11Result out;
  out = render_m11_advance131_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance132M11Result m11_132_fixture() {
  Advance131M11Result base;
  base = m11_131_fixture();
  Advance132M11Result out;
  out = render_m11_advance132_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance133M11Result m11_133_fixture() {
  Advance132M11Result base;
  base = m11_132_fixture();
  Advance133M11Result out;
  out = render_m11_advance133_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance134M11Result m11_134_fixture() {
  Advance133M11Result base;
  base = m11_133_fixture();
  Advance134M11Result out;
  out = render_m11_advance134_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance135M11Result m11_135_fixture() {
  Advance134M11Result base;
  base = m11_134_fixture();
  Advance135M11Result out;
  out = render_m11_advance135_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance136M11Result m11_136_fixture() {
  Advance135M11Result base;
  base = m11_135_fixture();
  Advance136M11Result out;
  out = render_m11_advance136_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance137M11Result m11_137_fixture() {
  Advance136M11Result base;
  base = m11_136_fixture();
  Advance137M11Result out;
  out = render_m11_advance137_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance138M11Result m11_138_fixture() {
  Advance137M11Result base;
  base = m11_137_fixture();
  Advance138M11Result out;
  out = render_m11_advance138_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance139M11Result m11_139_fixture() {
  Advance138M11Result base;
  base = m11_138_fixture();
  Advance139M11Result out;
  out = render_m11_advance139_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance140M11Result m11_140_fixture() {
  Advance139M11Result base;
  base = m11_139_fixture();
  Advance140M11Result out;
  out = render_m11_advance140_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance141M11Result m11_141_fixture() {
  Advance140M11Result base;
  base = m11_140_fixture();
  Advance141M11Result out;
  out = render_m11_advance141_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance142M11Result m11_142_fixture() {
  Advance141M11Result base;
  base = m11_141_fixture();
  Advance142M11Result out;
  out = render_m11_advance142_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance143M11Result m11_143_fixture() {
  Advance142M11Result base;
  base = m11_142_fixture();
  Advance143M11Result out;
  out = render_m11_advance143_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance144M11Result m11_144_fixture() {
  Advance143M11Result base;
  base = m11_143_fixture();
  Advance144M11Result out;
  out = render_m11_advance144_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance145M11Result m11_145_fixture() {
  Advance144M11Result base;
  base = m11_144_fixture();
  Advance145M11Result out;
  out = render_m11_advance145_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance146M11Result m11_146_fixture() {
  Advance145M11Result base;
  base = m11_145_fixture();
  Advance146M11Result out;
  out = render_m11_advance146_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance147M11Result m11_147_fixture() {
  Advance146M11Result base;
  base = m11_146_fixture();
  Advance147M11Result out;
  out = render_m11_advance147_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance148M11Result m11_148_fixture() {
  Advance147M11Result base;
  base = m11_147_fixture();
  Advance148M11Result out;
  out = render_m11_advance148_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance149M11Result m11_149_fixture() {
  Advance148M11Result base;
  base = m11_148_fixture();
  Advance149M11Result out;
  out = render_m11_advance149_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance150M11Result m11_150_fixture() {
  Advance149M11Result base;
  base = m11_149_fixture();
  Advance150M11Result out;
  out = render_m11_advance150_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance151M11Result m11_151_fixture() {
  Advance150M11Result base;
  base = m11_150_fixture();
  Advance151M11Result out;
  out = render_m11_advance151_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance152M11Result m11_152_fixture() {
  Advance151M11Result base;
  base = m11_151_fixture();
  Advance152M11Result out;
  out = render_m11_advance152_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance153M11Result m11_153_fixture() {
  Advance152M11Result base;
  base = m11_152_fixture();
  Advance153M11Result out;
  out = render_m11_advance153_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance154M11Result m11_154_fixture() {
  Advance153M11Result base;
  base = m11_153_fixture();
  Advance154M11Result out;
  out = render_m11_advance154_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance155M11Result m11_155_fixture() {
  Advance154M11Result base;
  base = m11_154_fixture();
  Advance155M11Result out;
  out = render_m11_advance155_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance156M11Result m11_156_fixture() {
  Advance155M11Result base;
  base = m11_155_fixture();
  Advance156M11Result out;
  out = render_m11_advance156_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance157M11Result m11_157_fixture() {
  Advance156M11Result base;
  base = m11_156_fixture();
  Advance157M11Result out;
  out = render_m11_advance157_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance158M11Result m11_158_fixture() {
  Advance157M11Result base;
  base = m11_157_fixture();
  Advance158M11Result out;
  out = render_m11_advance158_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance159M11Result m11_159_fixture() {
  Advance158M11Result base;
  base = m11_158_fixture();
  Advance159M11Result out;
  out = render_m11_advance159_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance160M11Result m11_160_fixture() {
  Advance159M11Result base;
  base = m11_159_fixture();
  Advance160M11Result out;
  out = render_m11_advance160_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance161M11Result m11_161_fixture() {
  Advance160M11Result base;
  base = m11_160_fixture();
  Advance161M11Result out;
  out = render_m11_advance161_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance162M11Result m11_162_fixture() {
  Advance161M11Result base;
  base = m11_161_fixture();
  Advance162M11Result out;
  out = render_m11_advance162_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance163M11Result m11_163_fixture() {
  Advance162M11Result base;
  base = m11_162_fixture();
  Advance163M11Result out;
  out = render_m11_advance163_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance164M11Result m11_164_fixture() {
  Advance163M11Result base;
  base = m11_163_fixture();
  Advance164M11Result out;
  out = render_m11_advance164_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance165M11Result m11_165_fixture() {
  Advance164M11Result base;
  base = m11_164_fixture();
  Advance165M11Result out;
  out = render_m11_advance165_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance166M11Result m11_166_fixture() {
  Advance165M11Result base;
  base = m11_165_fixture();
  Advance166M11Result out;
  out = render_m11_advance166_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance167M11Result m11_167_fixture() {
  Advance166M11Result base;
  base = m11_166_fixture();
  Advance167M11Result out;
  out = render_m11_advance167_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance168M11Result m11_168_fixture() {
  Advance167M11Result base;
  base = m11_167_fixture();
  Advance168M11Result out;
  out = render_m11_advance168_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance169M11Result m11_169_fixture() {
  Advance168M11Result base;
  base = m11_168_fixture();
  Advance169M11Result out;
  out = render_m11_advance169_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance170M11Result m11_170_fixture() {
  Advance169M11Result base;
  base = m11_169_fixture();
  Advance170M11Result out;
  out = render_m11_advance170_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance171M11Result m11_171_fixture() {
  Advance170M11Result base;
  base = m11_170_fixture();
  Advance171M11Result out;
  out = render_m11_advance171_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance172M11Result m11_172_fixture() {
  Advance171M11Result base;
  base = m11_171_fixture();
  Advance172M11Result out;
  out = render_m11_advance172_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance173M11Result m11_173_fixture() {
  Advance172M11Result base;
  base = m11_172_fixture();
  Advance173M11Result out;
  out = render_m11_advance173_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance174M11Result m11_174_fixture() {
  Advance173M11Result base;
  base = m11_173_fixture();
  Advance174M11Result out;
  out = render_m11_advance174_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance175M11Result m11_175_fixture() {
  Advance174M11Result base;
  base = m11_174_fixture();
  Advance175M11Result out;
  out = render_m11_advance175_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance176M11Result m11_176_fixture() {
  Advance175M11Result base;
  base = m11_175_fixture();
  Advance176M11Result out;
  out = render_m11_advance176_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance177M11Result m11_177_fixture() {
  Advance176M11Result base;
  base = m11_176_fixture();
  Advance177M11Result out;
  out = render_m11_advance177_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance178M11Result m11_178_fixture() {
  Advance177M11Result base;
  base = m11_177_fixture();
  Advance178M11Result out;
  out = render_m11_advance178_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance179M11Result m11_179_fixture() {
  Advance178M11Result base;
  base = m11_178_fixture();
  Advance179M11Result out;
  out = render_m11_advance179_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance180M11Result m11_180_fixture() {
  Advance179M11Result base;
  base = m11_179_fixture();
  Advance180M11Result out;
  out = render_m11_advance180_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance181M11Result m11_181_fixture() {
  Advance180M11Result base;
  base = m11_180_fixture();
  Advance181M11Result out;
  out = render_m11_advance181_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance182M11Result m11_182_fixture() {
  Advance181M11Result base;
  base = m11_181_fixture();
  Advance182M11Result out;
  out = render_m11_advance182_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance183M11Result m11_183_fixture() {
  Advance182M11Result base;
  base = m11_182_fixture();
  Advance183M11Result out;
  out = render_m11_advance183_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance184M11Result m11_184_fixture() {
  Advance183M11Result base;
  base = m11_183_fixture();
  Advance184M11Result out;
  out = render_m11_advance184_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance185M11Result m11_185_fixture() {
  Advance184M11Result base;
  base = m11_184_fixture();
  Advance185M11Result out;
  out = render_m11_advance185_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance186M11Result m11_186_fixture() {
  Advance185M11Result base;
  base = m11_185_fixture();
  Advance186M11Result out;
  out = render_m11_advance186_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance187M11Result m11_187_fixture() {
  Advance186M11Result base;
  base = m11_186_fixture();
  Advance187M11Result out;
  out = render_m11_advance187_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance188M11Result m11_188_fixture() {
  Advance187M11Result base;
  base = m11_187_fixture();
  Advance188M11Result out;
  out = render_m11_advance188_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance189M11Result m11_189_fixture() {
  Advance188M11Result base;
  base = m11_188_fixture();
  Advance189M11Result out;
  out = render_m11_advance189_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance190M11Result m11_190_fixture() {
  Advance189M11Result base;
  base = m11_189_fixture();
  Advance190M11Result out;
  out = render_m11_advance190_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance191M11Result m11_191_fixture() {
  Advance190M11Result base;
  base = m11_190_fixture();
  Advance191M11Result out;
  out = render_m11_advance191_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance192M11Result m11_192_fixture() {
  Advance191M11Result base;
  base = m11_191_fixture();
  Advance192M11Result out;
  out = render_m11_advance192_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance193M11Result m11_193_fixture() {
  Advance192M11Result base;
  base = m11_192_fixture();
  Advance193M11Result out;
  out = render_m11_advance193_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance194M11Result m11_194_fixture() {
  Advance193M11Result base;
  base = m11_193_fixture();
  Advance194M11Result out;
  out = render_m11_advance194_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance195M11Result m11_195_fixture() {
  Advance194M11Result base;
  base = m11_194_fixture();
  Advance195M11Result out;
  out = render_m11_advance195_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance196M11Result m11_196_fixture() {
  Advance195M11Result base;
  base = m11_195_fixture();
  Advance196M11Result out;
  out = render_m11_advance196_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance197M11Result m11_197_fixture() {
  Advance196M11Result base;
  base = m11_196_fixture();
  Advance197M11Result out;
  out = render_m11_advance197_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance198M11Result m11_198_fixture() {
  Advance197M11Result base;
  base = m11_197_fixture();
  Advance198M11Result out;
  out = render_m11_advance198_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance199M11Result m11_199_fixture() {
  Advance198M11Result base;
  base = m11_198_fixture();
  Advance199M11Result out;
  out = render_m11_advance199_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance200M11Result m11_200_fixture() {
  Advance199M11Result base;
  base = m11_199_fixture();
  Advance200M11Result out;
  out = render_m11_advance200_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance201M11Result m11_201_fixture() {
  Advance200M11Result base;
  base = m11_200_fixture();
  Advance201M11Result out;
  out = render_m11_advance201_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance202M11Result m11_202_fixture() {
  Advance201M11Result base;
  base = m11_201_fixture();
  Advance202M11Result out;
  out = render_m11_advance202_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance203M11Result m11_203_fixture() {
  Advance202M11Result base;
  base = m11_202_fixture();
  Advance203M11Result out;
  out = render_m11_advance203_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance204M11Result m11_204_fixture() {
  Advance203M11Result base;
  base = m11_203_fixture();
  Advance204M11Result out;
  out = render_m11_advance204_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance205M11Result m11_205_fixture() {
  Advance204M11Result base;
  base = m11_204_fixture();
  Advance205M11Result out;
  out = render_m11_advance205_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance206M11Result m11_206_fixture() {
  Advance205M11Result base;
  base = m11_205_fixture();
  Advance206M11Result out;
  out = render_m11_advance206_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance207M11Result m11_207_fixture() {
  Advance206M11Result base;
  base = m11_206_fixture();
  Advance207M11Result out;
  out = render_m11_advance207_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance208M11Result m11_208_fixture() {
  Advance207M11Result base;
  base = m11_207_fixture();
  Advance208M11Result out;
  out = render_m11_advance208_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance209M11Result m11_209_fixture() {
  Advance208M11Result base;
  base = m11_208_fixture();
  Advance209M11Result out;
  out = render_m11_advance209_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance210M11Result m11_210_fixture() {
  Advance209M11Result base;
  base = m11_209_fixture();
  Advance210M11Result out;
  out = render_m11_advance210_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance211M11Result m11_211_fixture() {
  Advance210M11Result base;
  base = m11_210_fixture();
  Advance211M11Result out;
  out = render_m11_advance211_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance212M11Result m11_212_fixture() {
  Advance211M11Result base;
  base = m11_211_fixture();
  Advance212M11Result out;
  out = render_m11_advance212_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance213M11Result m11_213_fixture() {
  Advance212M11Result base;
  base = m11_212_fixture();
  Advance213M11Result out;
  out = render_m11_advance213_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance214M11Result m11_214_fixture() {
  Advance213M11Result base;
  base = m11_213_fixture();
  Advance214M11Result out;
  out = render_m11_advance214_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance215M11Result m11_215_fixture() {
  Advance214M11Result base;
  base = m11_214_fixture();
  Advance215M11Result out;
  out = render_m11_advance215_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance216M11Result m11_216_fixture() {
  Advance215M11Result base;
  base = m11_215_fixture();
  Advance216M11Result out;
  out = render_m11_advance216_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance217M11Result m11_217_fixture() {
  Advance216M11Result base;
  base = m11_216_fixture();
  Advance217M11Result out;
  out = render_m11_advance217_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance218M11Result m11_218_fixture() {
  Advance217M11Result base;
  base = m11_217_fixture();
  Advance218M11Result out;
  out = render_m11_advance218_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance219M11Result m11_219_fixture() {
  Advance218M11Result base;
  base = m11_218_fixture();
  Advance219M11Result out;
  out = render_m11_advance219_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance220M11Result m11_220_fixture() {
  Advance219M11Result base;
  base = m11_219_fixture();
  Advance220M11Result out;
  out = render_m11_advance220_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance221M11Result m11_221_fixture() {
  Advance220M11Result base;
  base = m11_220_fixture();
  Advance221M11Result out;
  out = render_m11_advance221_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance222M11Result m11_222_fixture() {
  Advance221M11Result base;
  base = m11_221_fixture();
  Advance222M11Result out;
  out = render_m11_advance222_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance223M11Result m11_223_fixture() {
  Advance222M11Result base;
  base = m11_222_fixture();
  Advance223M11Result out;
  out = render_m11_advance223_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance224M11Result m11_224_fixture() {
  Advance223M11Result base;
  base = m11_223_fixture();
  Advance224M11Result out;
  out = render_m11_advance224_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance225M11Result m11_225_fixture() {
  Advance224M11Result base;
  base = m11_224_fixture();
  Advance225M11Result out;
  out = render_m11_advance225_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance226M11Result m11_226_fixture() {
  Advance225M11Result base;
  base = m11_225_fixture();
  Advance226M11Result out;
  out = render_m11_advance226_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance227M11Result m11_227_fixture() {
  Advance226M11Result base;
  base = m11_226_fixture();
  Advance227M11Result out;
  out = render_m11_advance227_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance228M11Result m11_228_fixture() {
  Advance227M11Result base;
  base = m11_227_fixture();
  Advance228M11Result out;
  out = render_m11_advance228_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance229M11Result m11_229_fixture() {
  Advance228M11Result base;
  base = m11_228_fixture();
  Advance229M11Result out;
  out = render_m11_advance229_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance230M11Result m11_230_fixture() {
  Advance229M11Result base;
  base = m11_229_fixture();
  Advance230M11Result out;
  out = render_m11_advance230_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance231M11Result m11_231_fixture() {
  Advance230M11Result base;
  base = m11_230_fixture();
  Advance231M11Result out;
  out = render_m11_advance231_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance232M11Result m11_232_fixture() {
  Advance231M11Result base;
  base = m11_231_fixture();
  Advance232M11Result out;
  out = render_m11_advance232_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance233M11Result m11_233_fixture() {
  Advance232M11Result base;
  base = m11_232_fixture();
  Advance233M11Result out;
  out = render_m11_advance233_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance234M11Result m11_234_fixture() {
  Advance233M11Result base;
  base = m11_233_fixture();
  Advance234M11Result out;
  out = render_m11_advance234_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance235M11Result m11_235_fixture() {
  Advance234M11Result base;
  base = m11_234_fixture();
  Advance235M11Result out;
  out = render_m11_advance235_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance236M11Result m11_236_fixture() {
  Advance235M11Result base;
  base = m11_235_fixture();
  Advance236M11Result out;
  out = render_m11_advance236_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance237M11Result m11_237_fixture() {
  Advance236M11Result base;
  base = m11_236_fixture();
  Advance237M11Result out;
  out = render_m11_advance237_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance238M11Result m11_238_fixture() {
  Advance237M11Result base;
  base = m11_237_fixture();
  Advance238M11Result out;
  out = render_m11_advance238_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance239M11Result m11_239_fixture() {
  Advance238M11Result base;
  base = m11_238_fixture();
  Advance239M11Result out;
  out = render_m11_advance239_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance240M11Result m11_240_fixture() {
  Advance239M11Result base;
  base = m11_239_fixture();
  Advance240M11Result out;
  out = render_m11_advance240_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance241M11Result m11_241_fixture() {
  Advance240M11Result base;
  base = m11_240_fixture();
  Advance241M11Result out;
  out = render_m11_advance241_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance242M11Result m11_242_fixture() {
  Advance241M11Result base;
  base = m11_241_fixture();
  Advance242M11Result out;
  out = render_m11_advance242_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance243M11Result m11_243_fixture() {
  Advance242M11Result base;
  base = m11_242_fixture();
  Advance243M11Result out;
  out = render_m11_advance243_merge_digest(base);
  CHECK(out.ok());
  return out;
}


Advance244M11Result m11_244_fixture() {
  Advance243M11Result base;
  base = m11_243_fixture();
  Advance244M11Result out;
  out = render_m11_advance244_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance245M11Result m11_245_fixture() {
  Advance244M11Result base;
  base = m11_244_fixture();
  Advance245M11Result out;
  out = render_m11_advance245_merge_digest(base);
  CHECK(out.ok());
  return out;
}

Advance246M11Result m11_246_fixture() {
  Advance245M11Result base;
  base = m11_245_fixture();
  Advance246M11Result out;
  out = render_m11_advance246_merge_digest(base);
  CHECK(out.ok());
  return out;
}

void test_m11_advance247_digest() {
  Advance246M11Result base;
  base = m11_246_fixture();
  Advance247M11Result out;
  out = render_m11_advance247_merge_digest(base);
  CHECK(out.ok());
  CHECK(out.segment_count == 5);
  CHECK(out.deterministic_verdict);
  CHECK(out.workers1_hash != 0);
  CHECK(out.workers1_hash == out.workers4_hash);
  CHECK(out.workers_hashes_equal);
  CHECK(out.formal_assets_present == 0);
  CHECK(out.toy_fixture_not_formal);
  CHECK(out.line_count == base.line_count + 2);
  CHECK(out.base_line_count == base.line_count);
  CHECK(out.text.rfind(base.text, 0) == 0);
  CHECK(contains(out.text, "formal_assets_present=0"));
  CHECK(out.hash == advance20_detail::fnv1a(out.text));
  CHECK(out.lines.size() == 1);
  CHECK(contains(out.lines[0], "segments=5"));
  CHECK(contains(out.lines[0], "workers=1/4"));
  CHECK(contains(out.lines[0],
                 "formal_assets_present=0"));
  CHECK(contains(out.lines[0], "real_gpu=NOT_VERIFIED"));
}

void test_m11_advance247_refusals() {
  Advance246M11Result base;
  base = m11_246_fixture();
  Advance247M11Config cfg;
  cfg.formal_assets_present = 1;
  Advance247M11Result formal;
  formal =
      render_m11_advance247_merge_digest(base, cfg);
  CHECK(!formal.ok());
  CHECK(contains(formal.error, "FORMAL_ASSETS_REFUSED"));
  CHECK(formal.text.empty() && formal.lines.empty());
  CHECK(formal.formal_assets_present == 0);
  { Advance247M11Config fresh_cfg;
    cfg = std::move(fresh_cfg); }
  cfg.toy_fixture_not_formal = false;
  CHECK(contains(
      render_m11_advance247_merge_digest(base, cfg).error,
      "TOY_FIXTURE_CLAIM_REQUIRED"));
  { Advance247M11Config fresh_cfg;
    cfg = std::move(fresh_cfg); }
  cfg.width = 10;
  CHECK(contains(
      render_m11_advance247_merge_digest(base, cfg).error,
      "WIDTH_TOO_SMALL"));
  Advance246M11Result bad;
  bad = base;
  bad.formal_assets_present = 1;
  CHECK(contains(
      render_m11_advance247_merge_digest(bad).error,
      "BASE_FORMAL_DRIFT"));
  bad = base;
  bad.segment_count = 4;
  CHECK(contains(
      render_m11_advance247_merge_digest(bad).error,
      "SEGMENT_COUNT"));
  bad = base;
  bad.deterministic_verdict = false;
  CHECK(contains(
      render_m11_advance247_merge_digest(bad).error,
      "DETERMINISTIC_VERDICT_FALSE"));
  bad = base;
  bad.workers4_hash ^= 1;
  CHECK(contains(
      render_m11_advance247_merge_digest(bad).error,
      "WORKERS_HASHES_DISAGREE"));
  bad = base;
  bad.text += "tamper\n";
  CHECK(contains(
      render_m11_advance247_merge_digest(bad).error,
      "TEXT_HASH_MISMATCH"));
  bad = base;
  bad.line_count += 1;
  CHECK(contains(
      render_m11_advance247_merge_digest(bad).error,
      "LINE_COUNT_MISMATCH"));
  bad = base;
  bad.text = "no formal count\n";
  bad.line_count = 1;
  bad.hash = advance20_detail::fnv1a(bad.text);
  CHECK(contains(
      render_m11_advance247_merge_digest(bad).error,
      "FORMAL_FOOTER_MISSING"));
  bad = base;
  bad.error = "M11_X_REFUSED";
  CHECK(contains(
      render_m11_advance247_merge_digest(bad).error,
      "BASE_REFUSED"));
}

int run_all() {
  test_ai_policy_offline_real();
  test_aicl_advance247_digest();
  test_aicl_advance247_refusals();
  test_m11_advance247_digest();
  test_m11_advance247_refusals();
  std::printf(
      "advance247_aicl_m11 checks=%d failures=%d "
      "carrier=0/4 template=0/7 READY=NONE "
      "real_gpu=NOT_VERIFIED formal_assets=0 "
      "a3_online_authorized=false\n",
      g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}

}  // namespace

// The held-result fixture chain nests one result
// struct per advance layer by value; at advance223
// the default 8MB main-thread stack overflows at
// -O0 (observed segfault, successor C group; the
// same binary passes 904 checks on a large stack),
// so the suite runs on a worker thread with a
// 512MB stack, same as the m9m10 suite. Checks
// and fixtures are unchanged. Windows branch
// included, NOT_VERIFIED on Windows.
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
