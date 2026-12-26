// Shuttleforge M8-M11 advance, fifty-third cut,
// D group (2026-12-26, based on advance52).
// AICL + M11 wiring pieces only; M8/M9/M10 are
// not touched by this header:
//
//  AICL+: advance52 four-way cross (event text x
//      nav detail x expanded set x ERROR DETAIL
//      blocks) joined to a summary cross-check --
//      cross_check_aicl_four_way_summary() takes
//      the held advance52 result and re-derives
//      the summary from its counts alone (four-way
//      / expand-set / event-text / detail steps all
//      equal step_count, transitions == events,
//      silent_changes == 0, expand+collapse+prune
//      == events, text hash and line count
//      recomputed, a3 footer present in the text),
//      then appends a four_way_summary line and an
//      a3_online_authorized=false footer last.
//      A3 online is still unauthorized: a config
//      claiming a3_online_authorized or a widened
//      AiPolicy refuses by name (AiOnlineDenied),
//      always -- there is no authorized mode in
//      this layer. Any count/hash/footer tamper
//      refuses by name with no text (no partial
//      result). Not done, no GUI.
//
//  M11+: advance52 console/deterministic merge
//      joined to a merge summary --
//      render_import_batch_console_merge_summary()
//      takes the held advance52 merge, re-checks
//      five segments reverified, deterministic
//      verdict + per-run hashes equal, formal
//      count zero and the formal footer, recomputes
//      the text hash, then appends a merge summary
//      line and a formal_assets_present=0 footer as
//      the last line (toy fixture, not formal,
//      written out). A nonzero formal count, a
//      non-toy claim, or any tampered count/hash/
//      footer refuses by name with no text. Pure
//      text over the held result; real GPU
//      NOT_VERIFIED.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance52_aicl_m11.h"

namespace wf::milestone {

// ============================ AICL+ =========================
struct AiclFourWaySummaryConfig {
  int width = 100;
  bool ai_policy_widened = false;
  // Must stay false: A3 online channel unauthorized.
  // True refuses by name, always (AiOnlineDenied).
  bool a3_online_authorized = false;
};

struct AiclFourWaySummary {
  std::string error;  // "" when four-way summary held
  AiclDetailMergeNavExpand base;  // advance52
  std::int64_t step_count = 0;
  std::int64_t event_count = 0;
  std::int64_t four_way_steps = 0;
  std::int64_t silent_changes = 0;  // asserted 0
  std::string text;  // advance52 text + summary + footer
  std::int64_t line_count = 0;
  std::int64_t base_line_count = 0;
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;  // asserted false
  std::vector<std::string> lines;     // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

inline AiclFourWaySummary cross_check_aicl_four_way_summary(
    const AiclDetailMergeNavExpand& base,
    const AiclFourWaySummaryConfig& cfg = {}) {
  using advance19_detail::fit_width;
  AiclFourWaySummary out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    AiclDetailMergeNavExpand fresh_base;
    out.base = std::move(fresh_base);
    out.step_count = 0;
    out.event_count = 0;
    out.four_way_steps = 0;
    out.silent_changes = 0;
    out.text.clear();
    out.line_count = 0;
    out.base_line_count = 0;
    out.lines.clear();
    out.hash = 0;
    out.ai_policy_widened = false;
    out.a3_online_authorized = false;
    return out;
  };
  const std::string prefix = "AICL_FOUR_WAY_SUMMARY_";
  if (cfg.a3_online_authorized)
    return refuse(prefix +
                  "A3_ONLINE_DENIED:AiOnlineDenied"
                  ":a3_online_authorized=true claimed"
                  ":A3 online channel unauthorized"
                  ":never_authorized_in_this_layer=true");
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:four-way summary never "
                  "widens AiPolicy (A3 unauthorized)");
  if (cfg.width < 40)
    return refuse(prefix + "WIDTH_TOO_SMALL:width=" +
                  std::to_string(cfg.width));
  if (!base.ok())
    return refuse(prefix + "BASE_REFUSED:" + base.error);
  if (base.a3_online_authorized || base.ai_policy_widened)
    return refuse(prefix +
                  "BASE_POLICY_DRIFT:a3_online_authorized=" +
                  std::string(base.a3_online_authorized
                                  ? "true"
                                  : "false") +
                  ":ai_policy_widened=" +
                  (base.ai_policy_widened ? "true" : "false") +
                  ":expected=false/false:AiOnlineDenied");
  const std::int64_t steps = base.step_count;
  if (steps <= 0 || base.four_way_steps != steps ||
      base.expand_set_steps != steps ||
      base.event_text_steps != steps ||
      base.detail_text_lines != steps ||
      base.detail_steps != steps)
    return refuse(prefix + "STEP_COUNT_MISMATCH:steps=" +
                  std::to_string(steps) + ":four_way=" +
                  std::to_string(base.four_way_steps) +
                  ":expand_set=" +
                  std::to_string(base.expand_set_steps) +
                  ":event_text=" +
                  std::to_string(base.event_text_steps) +
                  ":detail=" +
                  std::to_string(base.detail_steps) +
                  ":expected=all_equal_steps");
  if (base.silent_changes != 0)
    return refuse(prefix + "SILENT_CHANGES:silent_changes=" +
                  std::to_string(base.silent_changes) +
                  ":expected=0");
  if (base.transitions_checked != base.event_count ||
      base.expand_events + base.collapse_events +
              base.prune_events !=
          base.event_count)
    return refuse(prefix + "EVENT_COUNT_MISMATCH:events=" +
                  std::to_string(base.event_count) +
                  ":transitions=" +
                  std::to_string(base.transitions_checked) +
                  ":expand+collapse+prune=" +
                  std::to_string(base.expand_events +
                                 base.collapse_events +
                                 base.prune_events));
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
                  "A3_FOOTER_MISSING:advance52 text carries "
                  "no a3_online_authorized=false footer");
  const std::string summary =
      "aicl_four_way_summary steps=" + std::to_string(steps) +
      " events=" + std::to_string(base.event_count) +
      " four_way_steps=" + std::to_string(steps) +
      " silent_changes=0";
  const std::string footer =
      "aicl_four_way_summary_one_to_one "
      "a3_online_authorized=false gui=false";
  const std::size_t width = static_cast<std::size_t>(cfg.width);
  if (summary.size() > width || footer.size() > width)
    return refuse(prefix + "TEXT_LINE_TOO_WIDE:width=" +
                  std::to_string(cfg.width));
  out.base = base;
  out.step_count = steps;
  out.event_count = base.event_count;
  out.four_way_steps = steps;
  out.silent_changes = 0;
  out.text = base.text + fit_width(summary, width) + "\n" +
             fit_width(footer, width) + "\n";
  out.base_line_count = base.line_count;
  out.line_count = base.line_count + 2;
  out.hash = advance20_detail::fnv1a(out.text);
  out.lines.push_back(
      "AICL_FOUR_WAY_SUMMARY steps=" + std::to_string(steps) +
      " events=" + std::to_string(base.event_count) +
      " detail_blocks=" + std::to_string(base.detail_blocks) +
      " four_way_steps=" + std::to_string(steps) +
      " expand_set_steps=" + std::to_string(steps) +
      " transitions_checked=" +
      std::to_string(base.transitions_checked) +
      " silent_changes=0"
      " correspondence=four_way_one_to_one"
      " ai_policy_widened=false"
      " a3_online_authorized=false gui=false"
      " authorize=AiOnlineDenied");
  return out;
}

// ============================ M11+ ==========================
struct ImportBatchConsoleMergeSummaryConfig {
  int width = 100;
  int formal_assets_present = 0;  // asserted 0
  bool toy_fixture_not_formal = true;
};

struct ImportBatchConsoleMergeSummary {
  std::string error;  // "" when merge summary held
  ImportBatchHashChainFullVerifyConsoleMerge base;  // adv52
  std::string text;  // advance52 text + summary + footer
  std::int64_t line_count = 0;
  std::int64_t base_line_count = 0;
  std::int64_t segment_count = 0;  // 5 on success
  bool deterministic_verdict = false;
  bool toy_fixture_not_formal = true;
  int formal_assets_present = 0;  // asserted 0
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

inline ImportBatchConsoleMergeSummary
render_import_batch_console_merge_summary(
    const ImportBatchHashChainFullVerifyConsoleMerge& base,
    const ImportBatchConsoleMergeSummaryConfig& cfg = {}) {
  using advance19_detail::fit_width;
  ImportBatchConsoleMergeSummary out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    ImportBatchHashChainFullVerifyConsoleMerge fresh_base;
    out.base = std::move(fresh_base);
    out.text.clear();
    out.line_count = 0;
    out.base_line_count = 0;
    out.segment_count = 0;
    out.deterministic_verdict = false;
    out.lines.clear();
    out.hash = 0;
    out.formal_assets_present = 0;
    return out;
  };
  const std::string prefix = "M11_CONSOLE_MERGE_SUMMARY_";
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
      !base.toy_fixture_not_formal)
    return refuse(prefix + "BASE_FORMAL_DRIFT:formal=" +
                  std::to_string(base.formal_assets_present) +
                  ":toy_fixture_not_formal=" +
                  (base.toy_fixture_not_formal ? "true"
                                               : "false") +
                  ":expected=0/true");
  if (base.segment_count != 5 ||
      base.segments_reverified != 5 ||
      base.deterministic_console_lines.size() != 5)
    return refuse(prefix + "SEGMENT_COUNT:segments=" +
                  std::to_string(base.segment_count) +
                  ":reverified=" +
                  std::to_string(base.segments_reverified) +
                  ":deterministic_console_rows=" +
                  std::to_string(
                      base.deterministic_console_lines.size()) +
                  ":expected=5/5/5");
  if (!base.deterministic_verdict ||
      !base.per_run_hashes_equal)
    return refuse(prefix +
                  "DETERMINISTIC_VERDICT_FALSE:verdict=" +
                  std::string(base.deterministic_verdict
                                  ? "true"
                                  : "false") +
                  ":per_run_hashes_equal=" +
                  (base.per_run_hashes_equal ? "true"
                                             : "false") +
                  ":never_softened=true");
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
  if (base.footer_line.find("formal_assets_present=0") ==
      std::string::npos)
    return refuse(prefix +
                  "FORMAL_FOOTER_MISSING:advance52 footer "
                  "carries no formal_assets_present=0");
  const std::string summary =
      "console_merge_summary segments=5 reverified=5"
      " deterministic=true formal_assets_present=0";
  const std::string footer =
      "console_merge_summary_one_to_one "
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
  out.hash = advance20_detail::fnv1a(out.text);
  out.lines.push_back(
      "M11_CONSOLE_MERGE_SUMMARY segments=5 reverified=5"
      " deterministic=true per_run_hashes_equal=true"
      " chain_hash=" +
      advance21_detail::hex64(base.chain_hash) +
      " console_hash=" +
      advance21_detail::hex64(base.console_hash) +
      " deterministic_hash=" +
      advance21_detail::hex64(base.deterministic_hash) +
      " formal_assets_present=0"
      " toy_fixture_not_formal=true"
      " real_gpu=NOT_VERIFIED");
  return out;
}

}  // namespace wf::milestone
