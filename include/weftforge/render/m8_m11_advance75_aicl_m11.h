// Shuttleforge M8-M11 advance, seventy-fifth cut,
// C group (2026-12-26, based on advance74).
// AICL + M11 wiring pieces only; M8/M9/M10 are
// not touched by this header:
//
//  AICL+: advance74 four-way summary-audit digest
//      chain joined to one more digest layer --
//      cross_check_aicl_four_way_summary_audit_digest_
//      digest..._digest() takes the held advance74
//      result and re-derives the digest from its
//      counts alone, pinned to the real .aicl
//      three-package profile (steps=22, events=6,
//      detail_blocks=17; four-way steps equal 22,
//      silent_changes == 0, text hash and line
//      count recomputed, a3 footer present in the
//      text), then appends a summary-audit digest
//      chain line and an
//      a3_online_authorized=false footer last.
//      AiPolicy is asserted offline for real in
//      this layer: the default
//      aicl_host::AiPolicy has online_allowed=
//      false and authorize() denies ASK/THINK/
//      AIAPI by name (AiOnlineDenied). A3 online
//      is still unauthorized: a config claiming
//      a3_online_authorized or a widened AiPolicy
//      refuses by name, always -- there is no
//      authorized mode in this layer. Any count/
//      hash/footer/profile tamper refuses by name
//      with no text (no partial result). Not
//      done, no GUI.
//
//  M11+: advance74 console/deterministic merge
//      summary-audit digest chain joined to one
//      more merge digest layer --
//      render_import_batch_console_merge_summary_
//      audit_digest..._digest() takes the held
//      advance74 result, re-checks five segments,
//      deterministic verdict, the workers={1,4}
//      hashes present, nonzero and equal, formal
//      count zero and the formal footer,
//      recomputes the text hash, then appends a
//      merge audit-digest chain line and a
//      formal_assets_present=0 footer as the last
//      line (toy fixture, not formal, written
//      out). A nonzero formal count, a non-toy
//      claim, unequal workers hashes, or any
//      tampered count/hash/footer refuses by name
//      with no text. Pure text over the held
//      result; real GPU NOT_VERIFIED.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/framework/aicl_host.h"
#include "weftforge/render/m8_m11_advance74_aicl_m11.h"

namespace wf::milestone {



// ============================ AICL+ =========================
// Real .aicl three-package profile pinned for
// this cut; drift refuses by name, never relabeled.
inline constexpr std::int64_t kAiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestSteps =
    22;
inline constexpr std::int64_t kAiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestEvents =
    6;
inline constexpr std::int64_t
    kAiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestDetailBlocks = 17;

struct AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestConfig {
  int width = 250;  // chain name grew (+digest)
  bool ai_policy_widened = false;
  // Must stay false: A3 online channel unauthorized.
  // True refuses by name, always (AiOnlineDenied).
  bool a3_online_authorized = false;
};

struct AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest {
  std::string error;  // "" when summary digest held
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest base;  // advance74
  std::int64_t step_count = 0;      // 22 on success
  std::int64_t event_count = 0;     // 6 on success
  std::int64_t detail_blocks = 0;   // 17 on success
  std::int64_t four_way_steps = 0;  // 22 on success
  std::int64_t silent_changes = 0;  // asserted 0
  // Real AiPolicy offline assertion, re-derived
  // in this layer (never trusted from the caller).
  bool ai_policy_online_allowed = false;
  bool ai_policy_authorize_denied = false;
  std::string text;  // advance74 text + digest + footer
  std::int64_t line_count = 0;
  std::int64_t base_line_count = 0;
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;  // asserted false
  std::vector<std::string> lines;     // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

inline AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest
cross_check_aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(
    const AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest& base,
    const AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestConfig& cfg = {}) {
  using advance19_detail::fit_width;
  AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    AiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest fresh_base;
    out.base = std::move(fresh_base);
    out.step_count = 0;
    out.event_count = 0;
    out.detail_blocks = 0;
    out.four_way_steps = 0;
    out.silent_changes = 0;
    out.ai_policy_online_allowed = false;
    out.ai_policy_authorize_denied = false;
    out.text.clear();
    out.line_count = 0;
    out.base_line_count = 0;
    out.lines.clear();
    out.hash = 0;
    out.ai_policy_widened = false;
    out.a3_online_authorized = false;
    return out;
  };
  const std::string prefix = "AICL_FOUR_WAY_SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_";
  if (cfg.a3_online_authorized)
    return refuse(prefix +
                  "A3_ONLINE_DENIED:AiOnlineDenied"
                  ":a3_online_authorized=true claimed"
                  ":A3 online channel unauthorized"
                  ":never_authorized_in_this_layer=true");
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:four-way summary audit "
                  "never widens AiPolicy (A3 unauthorized)");
  if (cfg.width < 40)
    return refuse(prefix + "WIDTH_TOO_SMALL:width=" +
                  std::to_string(cfg.width));
  // Real offline assertion: default AiPolicy must
  // deny every AI channel kind by name. If the
  // host default ever widens, this layer refuses
  // instead of following it.
  const aicl_host::AiPolicy policy;
  if (policy.online_allowed ||
      policy.authorize("ASK") !=
          aicl_host::AiclError::AiOnlineDenied ||
      policy.authorize("THINK") !=
          aicl_host::AiclError::AiOnlineDenied ||
      policy.authorize("AIAPI") !=
          aicl_host::AiclError::AiOnlineDenied)
    return refuse(prefix +
                  "AI_POLICY_NOT_OFFLINE:AiOnlineDenied"
                  ":default AiPolicy must stay offline"
                  ":online_allowed=false");
  if (!base.ok())
    return refuse(prefix + "BASE_REFUSED:" + base.error);
  if (base.a3_online_authorized || base.ai_policy_widened ||
      base.base.base.a3_online_authorized ||
      base.base.base.ai_policy_widened)
    return refuse(prefix +
                  "BASE_POLICY_DRIFT:a3_online_authorized=" +
                  std::string(base.a3_online_authorized
                                  ? "true"
                                  : "false") +
                  ":ai_policy_widened=" +
                  (base.ai_policy_widened ? "true" : "false") +
                  ":expected=false/false:AiOnlineDenied");
  if (base.step_count != kAiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestSteps ||
      base.event_count != kAiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestEvents ||
      base.detail_blocks !=
          kAiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestDetailBlocks ||
      base.base.base.step_count != kAiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestSteps ||
      base.base.base.event_count != kAiclFourWaySummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestEvents)
    return refuse(prefix +
                  "PROFILE_DRIFT:steps=" +
                  std::to_string(base.step_count) +
                  ":events=" +
                  std::to_string(base.event_count) +
                  ":detail_blocks=" +
                  std::to_string(base.detail_blocks) +
                  ":expected=22/6/17"
                  ":real_aicl_three_package=true");
  const std::int64_t steps = base.step_count;
  if (base.four_way_steps != steps ||
      base.base.base.four_way_steps != steps ||
      base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.expand_set_steps != steps ||
      base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.event_text_steps != steps ||
      base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.detail_text_lines != steps ||
      base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.detail_steps != steps)
    return refuse(prefix + "STEP_COUNT_MISMATCH:steps=" +
                  std::to_string(steps) + ":four_way=" +
                  std::to_string(base.four_way_steps) +
                  ":expand_set=" +
                  std::to_string(base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.expand_set_steps) +
                  ":event_text=" +
                  std::to_string(base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.event_text_steps) +
                  ":detail=" +
                  std::to_string(base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.detail_steps) +
                  ":expected=all_equal_steps");
  if (base.silent_changes != 0 ||
      base.base.base.silent_changes != 0)
    return refuse(prefix + "SILENT_CHANGES:silent_changes=" +
                  std::to_string(base.silent_changes) +
                  ":expected=0");
  if (base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.transitions_checked != base.event_count ||
      base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.expand_events + base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.collapse_events +
              base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.prune_events !=
          base.event_count)
    return refuse(prefix + "EVENT_COUNT_MISMATCH:events=" +
                  std::to_string(base.event_count) +
                  ":transitions=" +
                  std::to_string(
                      base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.transitions_checked) +
                  ":expand+collapse+prune=" +
                  std::to_string(base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.expand_events +
                                 base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.collapse_events +
                                 base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.prune_events));
  if (base.text.empty() ||
      advance20_detail::fnv1a(base.text) != base.hash)
    return refuse(prefix +
                  "TEXT_HASH_MISMATCH:recomputed hash != "
                  "held hash (tampered text)");
  std::int64_t newline_count = 0;
  for (char c : base.text)
    if (c == '\n') ++newline_count;
  if (newline_count != base.line_count)
    return refuse(prefix + "LINE_COUNT_MISMATCH:lines=" +
                  std::to_string(base.line_count) +
                  ":newlines=" +
                  std::to_string(newline_count));
  if (base.text.find("a3_online_authorized=false") ==
      std::string::npos)
    return refuse(prefix +
                  "A3_FOOTER_MISSING:advance73 text carries "
                  "no a3_online_authorized=false footer");
  const std::string summary =
      "aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest steps=22 events=6"
      " detail_blocks=17 silent_changes=0";
  const std::string footer =
      "aicl_four_way_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest_one_to_one "
      "a3_online_authorized=false gui=false";
  const std::size_t width = static_cast<std::size_t>(cfg.width);
  if (summary.size() > width || footer.size() > width)
    return refuse(prefix + "TEXT_LINE_TOO_WIDE:width=" +
                  std::to_string(cfg.width));
  out.base = base;
  out.step_count = steps;
  out.event_count = base.event_count;
  out.detail_blocks = base.detail_blocks;
  out.four_way_steps = steps;
  out.silent_changes = 0;
  out.ai_policy_online_allowed = false;
  out.ai_policy_authorize_denied = true;
  out.text = base.text + fit_width(summary, width) + "\n" +
             fit_width(footer, width) + "\n";
  out.base_line_count = base.line_count;
  out.line_count = base.line_count + 2;
  out.hash = advance20_detail::fnv1a(out.text);
  out.lines.push_back(
      "AICL_FOUR_WAY_SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_AUDIT_DIGEST_AUDIT_DIGEST steps=22 events=6"
      " detail_blocks=17 four_way_steps=22"
      " expand_set_steps=22 transitions_checked=6"
      " silent_changes=0"
      " correspondence=four_way_one_to_one"
      " real_aicl_three_package=true"
      " ai_policy_online_allowed=false"
      " ai_policy_authorize=AiOnlineDenied"
      " ai_policy_widened=false"
      " a3_online_authorized=false gui=false"
      " authorize=AiOnlineDenied");
  return out;
}

// ============================ M11+ ==========================
struct ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestConfig {
  int width = 250;  // chain name grew (+digest)
  int formal_assets_present = 0;  // asserted 0
  bool toy_fixture_not_formal = true;
};

struct ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest {
  std::string error;  // "" when merge digest held
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest base;  // advance74
  std::string text;  // advance74 text + digest + footer
  std::int64_t line_count = 0;
  std::int64_t base_line_count = 0;
  std::int64_t segment_count = 0;  // 5 on success
  bool deterministic_verdict = false;
  // workers={1,4} per-run deterministic hashes.
  std::uint64_t workers1_hash = 0;
  std::uint64_t workers4_hash = 0;
  bool workers_hashes_equal = false;
  bool toy_fixture_not_formal = true;
  int formal_assets_present = 0;  // asserted 0
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

inline ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest
render_import_batch_console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest(
    const ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest& base,
    const ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestConfig& cfg = {}) {
  using advance19_detail::fit_width;
  ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    ImportBatchConsoleMergeSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigest fresh_base;
    out.base = std::move(fresh_base);
    out.text.clear();
    out.line_count = 0;
    out.base_line_count = 0;
    out.segment_count = 0;
    out.deterministic_verdict = false;
    out.workers1_hash = 0;
    out.workers4_hash = 0;
    out.workers_hashes_equal = false;
    out.lines.clear();
    out.hash = 0;
    out.formal_assets_present = 0;
    return out;
  };
  const std::string prefix = "M11_CONSOLE_MERGE_SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_";
  if (cfg.formal_assets_present != 0)
    return refuse(prefix + "FORMAL_ASSETS_REFUSED:formal=" +
                  std::to_string(cfg.formal_assets_present) +
                  ":expected=0:toy fixture, not formal");
  if (!cfg.toy_fixture_not_formal)
    return refuse(prefix +
                  "TOY_FIXTURE_CLAIM_REQUIRED:"
                  "toy_fixture_not_formal=false claimed"
                  ":formal_assets_present=0");
  if (cfg.width < 40)
    return refuse(prefix + "WIDTH_TOO_SMALL:width=" +
                  std::to_string(cfg.width));
  if (!base.ok())
    return refuse(prefix + "BASE_REFUSED:" + base.error);
  if (base.formal_assets_present != 0 ||
      !base.toy_fixture_not_formal ||
      base.base.base.formal_assets_present != 0 ||
      !base.base.base.toy_fixture_not_formal)
    return refuse(prefix + "BASE_FORMAL_DRIFT:formal=" +
                  std::to_string(base.formal_assets_present) +
                  ":toy_fixture_not_formal=" +
                  (base.toy_fixture_not_formal ? "true"
                                               : "false") +
                  ":expected=0/true");
  if (base.segment_count != 5 ||
      base.base.base.segment_count != 5 ||
      base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.segments_reverified != 5 ||
      base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.deterministic_console_lines.size() != 5)
    return refuse(prefix + "SEGMENT_COUNT:segments=" +
                  std::to_string(base.segment_count) +
                  ":reverified=" +
                  std::to_string(
                      base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.segments_reverified) +
                  ":deterministic_console_rows=" +
                  std::to_string(base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base
                                     .deterministic_console_lines
                                     .size()) +
                  ":expected=5/5/5");
  if (!base.deterministic_verdict ||
      !base.base.base.deterministic_verdict ||
      !base.workers_hashes_equal)
    return refuse(prefix +
                  "DETERMINISTIC_VERDICT_FALSE:verdict=" +
                  std::string(base.deterministic_verdict
                                  ? "true"
                                  : "false") +
                  ":per_run_hashes_equal=" +
                  (base.workers_hashes_equal ? "true"
                                                  : "false") +
                  ":never_softened=true");
  const std::uint64_t workers1 = base.workers1_hash;
  const std::uint64_t workers4 = base.workers4_hash;
  if (!base.workers_hashes_equal || workers1 == 0 ||
      workers1 != workers4)
    return refuse(prefix +
                  "WORKERS_HASHES_DISAGREE:workers=1/4"
                  ":workers1_hash=" +
                  advance21_detail::hex64(workers1) +
                  ":workers4_hash=" +
                  advance21_detail::hex64(workers4) +
                  ":expected=equal_nonzero");
  if (base.text.empty() ||
      advance20_detail::fnv1a(base.text) != base.hash)
    return refuse(prefix +
                  "TEXT_HASH_MISMATCH:recomputed hash != "
                  "held hash (tampered text)");
  std::int64_t newline_count = 0;
  for (char c : base.text)
    if (c == '\n') ++newline_count;
  if (newline_count != base.line_count)
    return refuse(prefix + "LINE_COUNT_MISMATCH:lines=" +
                  std::to_string(base.line_count) +
                  ":newlines=" +
                  std::to_string(newline_count));
  if (base.text.find("formal_assets_present=0") ==
      std::string::npos)
    return refuse(prefix +
                  "FORMAL_FOOTER_MISSING:advance73 text "
                  "carries no formal_assets_present=0");
  const std::string summary =
      "console_merge_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest segments=5"
      " workers=1/4 hashes_equal=true";
  const std::string footer =
      "console_merge_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_audit_digest_audit_digest_audit_digest_audit_audit_digest_one_to_one "
      "formal_assets_present=0 toy_fixture_not_formal=true";
  const std::size_t width = static_cast<std::size_t>(cfg.width);
  if (summary.size() > width || footer.size() > width)
    return refuse(prefix + "TEXT_LINE_TOO_WIDE:width=" +
                  std::to_string(cfg.width));
  out.base = base;
  out.text = base.text + fit_width(summary, width) + "\n" +
             fit_width(footer, width) + "\n";
  out.base_line_count = base.line_count;
  out.line_count = base.line_count + 2;
  out.segment_count = 5;
  out.deterministic_verdict = true;
  out.workers1_hash = workers1;
  out.workers4_hash = workers4;
  out.workers_hashes_equal = true;
  out.hash = advance20_detail::fnv1a(out.text);
  out.lines.push_back(
      "M11_CONSOLE_MERGE_SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_AUDIT_DIGEST_AUDIT_DIGEST segments=5"
      " reverified=5 deterministic=true"
      " per_run_hashes_equal=true workers=1/4"
      " workers1_hash=" +
      advance21_detail::hex64(workers1) +
      " workers4_hash=" +
      advance21_detail::hex64(workers4) +
      " workers_hashes_equal=true chain_hash=" +
      advance21_detail::hex64(base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.chain_hash) +
      " console_hash=" +
      advance21_detail::hex64(base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.console_hash) +
      " deterministic_hash=" +
      advance21_detail::hex64(base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.deterministic_hash) +
      " formal_assets_present=0"
      " toy_fixture_not_formal=true"
      " real_gpu=NOT_VERIFIED");
  return out;
}

}  // namespace wf::milestone
