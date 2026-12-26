// Shuttleforge M8-M11 advance, forty-second cut,
// C group (2026-12-26, based on advance41).
// AICL + M11 wiring pieces only; M8/M9/M10 are
// not touched by this cut:
//
//  AICL+: advance41 detail-expansion verification
//      joined to the advance39 event-stream text
//      merge -- cross_check_aicl_detail_verify_
//      event_text_merge() takes the advance41 nav
//      merge x detail expand verify plus the
//      advance39 detail-merge event text over the
//      same step inputs and cross-checks them
//      one-to-one: every event (sequence / step /
//      kind / id / verbatim text) against the
//      caller expected events flattened in step
//      order and against the per-step expected
//      events, the verbatim event lines and
//      provenance lines rendered in the event
//      text, and the detail blocks verified at
//      the event's step (expand carries the id,
//      collapse/prune no longer do); missing /
//      extra / duplicate / out-of-order events
//      each refuse by name. Counts, sequence_hash
//      and the embedded advance39 base must agree,
//      then both sides are re-rendered from the
//      inputs and compared byte for byte. Output
//      text is the advance41 text verbatim plus
//      one event-verify line per event, a summary
//      and an a3_online_authorized=false footer
//      last. Any refusal carries no text and no
//      lines (no partial result). AiPolicy is
//      never widened, A3 online channel still
//      unauthorized (a3_online_authorized=false,
//      asserted offline in the demo:
//      online_allowed=false, authorize=
//      AiOnlineDenied), not done, no GUI.
//
//  M11+: advance41 console merged report joined
//      to the hash-chain tail line verification --
//      render_import_batch_console_merge_chain_
//      tail_verify() takes the advance41 tail x
//      console merged report plus the five chain
//      segments, fully re-verifies every segment
//      (fixed name/order, prev linkage, payload,
//      recomputed hash, final chain_hash),
//      aligns the five console rows row-for-row
//      against the segments (name / prev_hash /
//      hash / OK), re-renders the advance41 merge
//      byte for byte, then appends one chain
//      verify line per segment, the advance37
//      chain_tail line (segments=5, chain_hash,
//      formal_assets_present=0) and a
//      formal_assets_present=0 footer as the last
//      line (toy fixture, not formal, written
//      out). Tampering any segment, console row,
//      text, hash or footer refuses by name with
//      no text; the verify overload cross-checks
//      a handed-in text byte for byte. The
//      reports overload builds the merge and the
//      segments from the same workers={1,4}
//      reports (the demo produces them with the
//      real std::thread pool, twice, and asserts
//      the merged text and hash are identical
//      across rounds, DONE6/FAILED2, formal=0).
//      Pure text over caller reports; real GPU
//      NOT_VERIFIED.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance41_aicl_m11.h"

namespace wf::milestone {

// ============================ AICL+ =========================
// Advance41 detail verification joined to the
// advance39 event-stream text merge: event <->
// expected events / verbatim text lines / detail
// blocks at the event step, one-to-one.
struct AiclDetailVerifyEventTextMergeConfig {
  int width = 100;
  bool ai_policy_widened = false;
};

struct AiclDetailVerifyEventTextMerge {
  std::string error;  // "" when verify and events agree
  AiclNavMergeDetailExpandVerify verify;  // advance41
  AiclDetailMergeEventText event_merge;   // advance39
  std::int64_t step_count = 0;
  std::int64_t event_count = 0;
  std::int64_t detail_steps = 0;
  std::int64_t detail_blocks = 0;
  std::int64_t max_expanded = 0;
  std::int64_t expand_events = 0;
  std::int64_t collapse_events = 0;
  std::int64_t prune_events = 0;
  std::int64_t deduped_events = 0;
  std::int64_t detail_only_events = 0;
  std::uint64_t sequence_hash = 0;
  // Advance41 text verbatim + one event-verify
  // line per event + summary + a3 footer last,
  // every line exactly cfg.width. Empty on
  // refusal (no partial result).
  std::string text;
  std::int64_t line_count = 0;
  std::int64_t verify_line_count = 0;  // advance41 lines
  std::int64_t event_line_count = 0;   // advance39 lines
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

namespace advance42_detail {

// Composite identity of one event: sequence, step
// and verbatim text. The same verbatim event may
// legitimately recur at a later step (re-expand),
// so classification runs over composites.
inline std::string event_key(std::int64_t sequence,
                             std::int64_t step_index,
                             const std::string& event) {
  return "seq=" + std::to_string(sequence) +
         ":step=" + std::to_string(step_index) + ":" +
         event;
}

inline std::vector<std::string> split_fixed(
    const std::string& text) {
  std::vector<std::string> out;
  std::size_t pos = 0;
  while (pos < text.size()) {
    const std::size_t nl = text.find('\n', pos);
    if (nl == std::string::npos) {
      out.push_back(text.substr(pos));
      break;
    }
    out.push_back(text.substr(pos, nl - pos));
    pos = nl + 1;
  }
  return out;
}

inline std::string trim_right(std::string s) {
  while (!s.empty() && s.back() == ' ') s.pop_back();
  return s;
}

}  // namespace advance42_detail

// Cross-check one held advance41 detail verify
// against one held advance39 event text merge
// over the same step inputs. Any missing / extra
// / duplicate / out-of-order event, forged
// verbatim line or forged verify/event text byte
// refuses by name with no text and no lines.
inline AiclDetailVerifyEventTextMerge
cross_check_aicl_detail_verify_event_text_merge(
    const AiclNavMergeDetailExpandVerify& verify,
    const AiclDetailMergeEventText& event_merge,
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclDetailVerifyEventTextMergeConfig& cfg = {}) {
  using namespace advance42_detail;
  using advance19_detail::fit_width;
  AiclDetailVerifyEventTextMerge out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.verify = AiclNavMergeDetailExpandVerify{};
    out.event_merge = AiclDetailMergeEventText{};
    out.step_count = 0;
    out.event_count = 0;
    out.detail_steps = 0;
    out.detail_blocks = 0;
    out.max_expanded = 0;
    out.expand_events = 0;
    out.collapse_events = 0;
    out.prune_events = 0;
    out.deduped_events = 0;
    out.detail_only_events = 0;
    out.sequence_hash = 0;
    out.text.clear();
    out.line_count = 0;
    out.verify_line_count = 0;
    out.event_line_count = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "AICL_DETAIL_VERIFY_EVENT_TEXT_MERGE_";
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:detail verify "
                  "event text merge never widens "
                  "AiPolicy (A3 unauthorized)");
  if (cfg.width < kAiclPanelExpandedMarkerMinWidth ||
      cfg.width > kAiclPanelExpandedMarkerMaxWidth)
    return refuse(prefix + "WIDTH_INVALID:" +
                  std::to_string(cfg.width) + ":valid=" +
                  std::to_string(
                      kAiclPanelExpandedMarkerMinWidth) +
                  ".." +
                  std::to_string(
                      kAiclPanelExpandedMarkerMaxWidth));
  if (!verify.ok())
    return refuse(prefix + "VERIFY_REFUSED:" + verify.error);
  if (!event_merge.ok())
    return refuse(prefix + "EVENT_MERGE_REFUSED:" +
                  event_merge.error);
  if (verify.ai_policy_widened ||
      verify.a3_online_authorized ||
      verify.nav_merge.ai_policy_widened ||
      verify.nav_merge.a3_online_authorized ||
      verify.detail_merge.ai_policy_widened ||
      verify.detail_merge.a3_online_authorized ||
      event_merge.ai_policy_widened ||
      event_merge.a3_online_authorized ||
      event_merge.detail_merge.ai_policy_widened ||
      event_merge.detail_merge.a3_online_authorized ||
      event_merge.event_text.ai_policy_widened ||
      event_merge.event_text.a3_online_authorized)
    return refuse(prefix + "POLICY_WIDENED:"
                           "ai_policy_widened/a3_online_"
                           "authorized must stay false");
  const std::int64_t steps =
      static_cast<std::int64_t>(inputs.size());
  if (steps < 2 || verify.step_count != steps ||
      event_merge.step_count != steps ||
      verify.event_count != event_merge.event_count ||
      verify.detail_steps != event_merge.detail_steps ||
      verify.detail_blocks != event_merge.detail_blocks ||
      verify.max_expanded != event_merge.max_expanded ||
      verify.sequence_hash != event_merge.sequence_hash ||
      static_cast<std::int64_t>(
          verify.detail_merge.detail.steps.size()) != steps)
    return refuse(prefix + "COUNT_DISAGREE:inputs=" +
                  std::to_string(steps) +
                  ":verify_steps=" +
                  std::to_string(verify.step_count) +
                  ":event_steps=" +
                  std::to_string(event_merge.step_count) +
                  ":events=" +
                  std::to_string(verify.event_count) + "/" +
                  std::to_string(event_merge.event_count) +
                  ":detail_blocks=" +
                  std::to_string(verify.detail_blocks) +
                  "/" +
                  std::to_string(event_merge.detail_blocks) +
                  ":sequence_hash_equal=" +
                  advance20_detail::bool_name(
                      verify.sequence_hash ==
                      event_merge.sequence_hash));
  // The advance39 base embedded in the advance41
  // verify (via advance40) must be this same
  // event merge.
  const AiclDetailMergeEventText& embedded =
      verify.nav_merge.base;
  if (embedded.text != event_merge.text ||
      embedded.hash != event_merge.hash ||
      embedded.event_count != event_merge.event_count)
    return refuse(prefix + "EVENT_EMBEDDED_DISAGREE:"
                           "embedded_hash=" +
                  advance21_detail::hex64(embedded.hash) +
                  ":event_hash=" +
                  advance21_detail::hex64(event_merge.hash));

  // Expected events flattened in step order, with
  // the sequence each must carry.
  std::vector<std::string> expected_keys;
  std::int64_t expected_seq = 0;
  for (std::size_t i = 0; i < inputs.size(); ++i)
    for (const std::string& event : inputs[i].expected_events)
      expected_keys.push_back(event_key(
          ++expected_seq, static_cast<std::int64_t>(i),
          event));
  const std::vector<AiclDetailDiffMergedEvent>& events =
      event_merge.event_text.merge.events;
  std::vector<std::string> actual_keys;
  for (const AiclDetailDiffMergedEvent& e : events)
    actual_keys.push_back(
        event_key(e.sequence, e.step_index, e.event));
  {
    std::string offender;
    const std::string kind =
        advance41_detail::classify_id_set(
            expected_keys, actual_keys, offender);
    if (!kind.empty())
      return refuse(prefix + "EVENT_" + kind +
                    ":event=" + offender +
                    ":expected=" +
                    std::to_string(expected_keys.size()) +
                    ":actual=" +
                    std::to_string(actual_keys.size()));
  }

  // Per-event one-to-one, named classification
  // first: kind/id against the verbatim text, the
  // rendered verbatim + provenance lines in the
  // event text, and the detail blocks verified
  // at the event's step.
  const std::vector<std::string> event_lines =
      split_fixed(event_merge.event_text.text);
  std::vector<std::string> tail;
  std::int64_t expand_events = 0;
  std::int64_t collapse_events = 0;
  std::int64_t prune_events = 0;
  std::size_t cursor = 0;
  for (const AiclDetailDiffMergedEvent& e : events) {
    const std::string at = ":seq=" +
                           std::to_string(e.sequence) +
                           ":step=" + e.step_label +
                           ":index=" +
                           std::to_string(e.step_index);
    if (e.step_index < 0 || e.step_index >= steps ||
        e.step_label !=
            inputs[static_cast<std::size_t>(e.step_index)]
                .merged.nav.label ||
        e.key != inputs[static_cast<std::size_t>(e.step_index)]
                     .merged.nav.key)
      return refuse(prefix + "EVENT_STEP_DISAGREE" + at +
                    ":event=" + e.event);
    const std::string kind_prefix = e.kind + ":";
    if ((e.kind != "ENTER_EXPAND" &&
         e.kind != "ENTER_COLLAPSE" &&
         e.kind != "ENTER_TOGGLE_PRUNED") ||
        e.event.rfind(kind_prefix, 0) != 0 ||
        e.event.compare(kind_prefix.size(), e.id.size(),
                        e.id) != 0 ||
        (e.sources != "both" &&
         e.sources != "detail_transition") ||
        (e.sources == "both" && e.diff_position < 0))
      return refuse(prefix + "EVENT_KIND_DISAGREE" + at +
                    ":kind=" + e.kind + ":id=" + e.id +
                    ":sources=" + e.sources +
                    ":event=" + e.event);
    if (e.kind == "ENTER_EXPAND") ++expand_events;
    if (e.kind == "ENTER_COLLAPSE") ++collapse_events;
    if (e.kind == "ENTER_TOGGLE_PRUNED") ++prune_events;
    // Verbatim line with provenance directly above,
    // in sequence order in the event text.
    bool found = false;
    for (std::size_t i = cursor; i < event_lines.size();
         ++i) {
      if (trim_right(event_lines[i]) !=
          "    event=" + e.event)
        continue;
      if (i == 0 ||
          event_lines[i - 1].find(
              "seq=" + std::to_string(e.sequence)) ==
              std::string::npos ||
          event_lines[i - 1].find(
              "step_index=" + std::to_string(e.step_index)) ==
              std::string::npos ||
          event_lines[i - 1].find("kind=" + e.kind) ==
              std::string::npos ||
          event_lines[i - 1].find(
              "marker=" + aicl_event_merge_marker(e.kind)) ==
              std::string::npos)
        return refuse(prefix + "EVENT_PROVENANCE_DISAGREE" +
                      at + ":event=" + e.event);
      cursor = i + 1;
      found = true;
      break;
    }
    if (!found)
      return refuse(prefix + "EVENT_TEXT_LINE_MISSING" + at +
                    ":event=" + e.event);
    // Detail blocks verified at this step.
    const std::vector<std::string>& detail_ids =
        verify.detail_merge.detail
            .steps[static_cast<std::size_t>(e.step_index)]
            .detail_ids;
    const bool carries =
        std::set<std::string>(detail_ids.begin(),
                              detail_ids.end())
            .count(e.id) != 0;
    if ((e.kind == "ENTER_EXPAND") != carries)
      return refuse(prefix + "EVENT_DETAIL_DISAGREE" + at +
                    ":kind=" + e.kind + ":id=" + e.id +
                    ":detail_ids=" +
                    advance41_detail::join_ids(detail_ids));
    tail.push_back(
        "event_verify seq=" + std::to_string(e.sequence) +
        " step=" + e.step_label + " kind=" + e.kind +
        " exp=" + std::to_string(detail_ids.size()) +
        " ids=" + advance41_detail::join_ids(detail_ids));
  }
  if (expand_events != event_merge.expand_events ||
      collapse_events != event_merge.collapse_events ||
      prune_events != event_merge.prune_events ||
      event_merge.deduped_events +
              event_merge.detail_only_events !=
          static_cast<std::int64_t>(events.size()))
    return refuse(prefix + "EVENT_TOTALS_DISAGREE:expand=" +
                  std::to_string(expand_events) +
                  ":collapse=" +
                  std::to_string(collapse_events) +
                  ":prune=" + std::to_string(prune_events) +
                  ":expected=" +
                  std::to_string(event_merge.expand_events) +
                  "/" +
                  std::to_string(
                      event_merge.collapse_events) +
                  "/" +
                  std::to_string(event_merge.prune_events));

  // Re-render both sides from the inputs: a forged
  // verify or event-merge text/count/hash refuses
  // here, byte for byte.
  AiclNavMergeDetailExpandVerifyConfig verify_cfg;
  verify_cfg.width = cfg.width;
  verify_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclNavMergeDetailExpandVerify expected_verify =
      build_aicl_nav_merge_detail_expand_verify(inputs,
                                                verify_cfg);
  if (!expected_verify.ok())
    return refuse(prefix + "VERIFY_RERENDER_REFUSED:" +
                  expected_verify.error);
  if (verify.text != expected_verify.text ||
      verify.hash != expected_verify.hash ||
      verify.line_count != expected_verify.line_count)
    return refuse(prefix + "VERIFY_TEXT_DISAGREE:"
                           "handed_bytes=" +
                  std::to_string(verify.text.size()) +
                  ":expected_bytes=" +
                  std::to_string(expected_verify.text.size()) +
                  ":handed_hash=" +
                  advance21_detail::hex64(verify.hash) +
                  ":expected_hash=" +
                  advance21_detail::hex64(
                      expected_verify.hash));
  AiclDetailMergeEventTextConfig event_cfg;
  event_cfg.width = cfg.width;
  event_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclDetailMergeEventText expected_event =
      build_aicl_detail_merge_event_text(inputs, event_cfg);
  if (!expected_event.ok())
    return refuse(prefix + "EVENT_RERENDER_REFUSED:" +
                  expected_event.error);
  if (event_merge.text != expected_event.text ||
      event_merge.hash != expected_event.hash ||
      event_merge.line_count != expected_event.line_count)
    return refuse(prefix + "EVENT_TEXT_DISAGREE:"
                           "handed_bytes=" +
                  std::to_string(event_merge.text.size()) +
                  ":expected_bytes=" +
                  std::to_string(expected_event.text.size()) +
                  ":handed_hash=" +
                  advance21_detail::hex64(event_merge.hash) +
                  ":expected_hash=" +
                  advance21_detail::hex64(
                      expected_event.hash));

  tail.push_back(
      "detail_verify_event_text steps=" +
      std::to_string(steps) +
      " events=" + std::to_string(events.size()) +
      " expand=" + std::to_string(expand_events) +
      " collapse=" + std::to_string(collapse_events) +
      " prune=" + std::to_string(prune_events) +
      " detail_blocks=" + std::to_string(verify.detail_blocks));
  tail.push_back(
      "detail_verify_event_text_merge_one_to_one "
      "a3_online_authorized=false gui=false");
  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  std::string text = verify.text;
  for (const std::string& line : tail) {
    if (line.size() > width)
      return refuse(prefix + "TEXT_LINE_TOO_WIDE:line=\"" +
                    line + "\":width=" +
                    std::to_string(cfg.width));
    text += fit_width(line, width);
    text += '\n';
  }

  out.verify = verify;
  out.event_merge = event_merge;
  out.step_count = steps;
  out.event_count = static_cast<std::int64_t>(events.size());
  out.detail_steps = verify.detail_steps;
  out.detail_blocks = verify.detail_blocks;
  out.max_expanded = verify.max_expanded;
  out.expand_events = expand_events;
  out.collapse_events = collapse_events;
  out.prune_events = prune_events;
  out.deduped_events = event_merge.deduped_events;
  out.detail_only_events = event_merge.detail_only_events;
  out.sequence_hash = verify.sequence_hash;
  out.text = text;
  out.verify_line_count = verify.line_count;
  out.event_line_count = event_merge.line_count;
  out.line_count = verify.line_count +
                   static_cast<std::int64_t>(tail.size());
  out.hash = advance20_detail::fnv1a(out.text);
  for (const std::string& line : verify.lines)
    out.lines.push_back(line);
  for (const std::string& line : event_merge.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "AICL_DETAIL_VERIFY_EVENT_TEXT_MERGE steps=" +
      std::to_string(out.step_count) +
      " events=" + std::to_string(out.event_count) +
      " detail_steps=" + std::to_string(out.detail_steps) +
      " detail_blocks=" + std::to_string(out.detail_blocks) +
      " max_expanded=" + std::to_string(out.max_expanded) +
      " expand_events=" + std::to_string(out.expand_events) +
      " collapse_events=" +
      std::to_string(out.collapse_events) +
      " prune_events=" + std::to_string(out.prune_events) +
      " deduped_events=" + std::to_string(out.deduped_events) +
      " detail_only_events=" +
      std::to_string(out.detail_only_events) +
      " width=" + std::to_string(cfg.width) +
      " verify_lines=" + std::to_string(out.verify_line_count) +
      " event_lines=" + std::to_string(out.event_line_count) +
      " lines=" + std::to_string(out.line_count) +
      " sequence_hash=" +
      advance21_detail::hex64(out.sequence_hash) +
      " correspondence="
      "detail_verify_event_text_merge_one_to_one"
      " missing_extra_duplicate_out_of_order_refused=true"
      " ai_policy_widened=false"
      " a3_online_authorized=false gui=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  return out;
}

// Inputs overload: build the advance41 detail
// verify and the advance39 event merge from the
// same inputs (same width), then cross-check.
inline AiclDetailVerifyEventTextMerge
build_aicl_detail_verify_event_text_merge(
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclDetailVerifyEventTextMergeConfig& cfg = {}) {
  const std::string prefix =
      "AICL_DETAIL_VERIFY_EVENT_TEXT_MERGE_";
  auto refuse = [&prefix](const std::string& error) {
    AiclDetailVerifyEventTextMerge out;
    out.error = prefix + error;
    return out;
  };
  if (cfg.ai_policy_widened)
    return refuse(
        "AI_POLICY_WIDENED:detail verify event text "
        "merge never widens AiPolicy (A3 "
        "unauthorized)");
  AiclNavMergeDetailExpandVerifyConfig verify_cfg;
  verify_cfg.width = cfg.width;
  verify_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclNavMergeDetailExpandVerify verify =
      build_aicl_nav_merge_detail_expand_verify(inputs,
                                                verify_cfg);
  if (!verify.ok())
    return refuse("VERIFY_REFUSED:" + verify.error);
  AiclDetailMergeEventTextConfig event_cfg;
  event_cfg.width = cfg.width;
  event_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclDetailMergeEventText event_merge =
      build_aicl_detail_merge_event_text(inputs, event_cfg);
  if (!event_merge.ok())
    return refuse("EVENT_MERGE_REFUSED:" + event_merge.error);
  return cross_check_aicl_detail_verify_event_text_merge(
      verify, event_merge, inputs, cfg);
}

// ============================ M11+ ==========================
// Advance41 console merged report joined to the
// hash-chain tail line verification: merged text
// verbatim, five chain verify lines, chain_tail
// line, formal footer last.
struct ImportBatchConsoleMergeChainTailVerifyConfig {
  int width = 100;
  int formal_assets_present = 0;  // asserted 0
  bool toy_fixture_not_formal = true;
};

struct ImportBatchConsoleMergeChainTailVerify {
  std::string error;  // "" when merge + chain held
  ImportBatchTailConsoleMergedReport merged;  // advance41
  std::vector<ImportBatchHashChainSegment> segments;
  std::string text;        // empty on refusal
  std::string tail_line;   // advance37 chain_tail line
  std::string footer_line; // trimmed, as rendered
  std::int64_t line_count = 0;
  std::int64_t merged_line_count = 0;
  std::int64_t segment_count = 0;   // 5 on success
  std::int64_t segments_reverified = 0;  // 5 on success
  std::int64_t console_rows = 0;    // 5 on success
  std::uint64_t chain_hash = 0;
  std::uint64_t deterministic_hash = 0;
  std::uint64_t report_hash = 0;
  std::uint64_t merged_hash = 0;
  std::uint64_t console_hash = 0;
  std::vector<std::uint64_t> per_run_deterministic_hashes;
  bool deterministic_verdict = false;
  bool per_run_hashes_equal = false;
  bool toy_fixture_not_formal = true;
  int formal_assets_present = 0;  // asserted 0
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

// Full segment re-verification and row alignment
// first, then the merge. Any tampered segment,
// console row, merged text, hash or formal claim
// refuses by name, no text.
inline ImportBatchConsoleMergeChainTailVerify
render_import_batch_console_merge_chain_tail_verify(
    const ImportBatchTailConsoleMergedReport& merged,
    const std::vector<ImportBatchHashChainSegment>& segments,
    const ImportBatchConsoleMergeChainTailVerifyConfig& cfg =
        {}) {
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchConsoleMergeChainTailVerify out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.merged = ImportBatchTailConsoleMergedReport{};
    out.segments.clear();
    out.text.clear();
    out.tail_line.clear();
    out.footer_line.clear();
    out.line_count = 0;
    out.merged_line_count = 0;
    out.segment_count = 0;
    out.segments_reverified = 0;
    out.console_rows = 0;
    out.chain_hash = 0;
    out.deterministic_hash = 0;
    out.report_hash = 0;
    out.merged_hash = 0;
    out.console_hash = 0;
    out.per_run_deterministic_hashes.clear();
    out.deterministic_verdict = false;
    out.per_run_hashes_equal = false;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "IMPORT_BATCH_CONSOLE_MERGE_CHAIN_TAIL_VERIFY_";
  if (cfg.formal_assets_present != 0)
    return refuse(prefix + "FORMAL_ASSETS_PRESENT:formal_"
                           "assets_present=" +
                  std::to_string(cfg.formal_assets_present) +
                  ":expected=0");
  if (!cfg.toy_fixture_not_formal)
    return refuse(prefix +
                  "TOY_FIXTURE_NOT_ASSERTED:toy fixture "
                  "(not formal) must be asserted by the "
                  "caller; formal_assets_present=0");
  if (cfg.width < kImportBatchHashChainConsoleMinWidth ||
      cfg.width > kImportBatchHashChainConsoleMaxWidth)
    return refuse(prefix + "WIDTH_INVALID:" +
                  std::to_string(cfg.width) + ":valid=" +
                  std::to_string(
                      kImportBatchHashChainConsoleMinWidth) +
                  ".." +
                  std::to_string(
                      kImportBatchHashChainConsoleMaxWidth));
  if (!merged.ok())
    return refuse(prefix + "MERGED_REFUSED:" + merged.error);
  if (merged.formal_assets_present != 0 ||
      !merged.toy_fixture_not_formal ||
      merged.segment_count != 5 || merged.console_rows != 5 ||
      merged.console.rows.size() != 5 ||
      merged.tail.segments.size() != 5 ||
      segments.size() != 5 || merged.chain_hash == 0 ||
      !merged.deterministic_verdict ||
      !merged.per_run_hashes_equal ||
      merged.per_run_deterministic_hashes.size() != 2 ||
      merged.per_run_deterministic_hashes[0] !=
          merged.per_run_deterministic_hashes[1])
    return refuse(prefix + "BASE_SHAPE:segments=" +
                  std::to_string(segments.size()) +
                  ":console_rows=" +
                  std::to_string(merged.console.rows.size()) +
                  ":formal_assets_present=" +
                  std::to_string(
                      merged.formal_assets_present) +
                  ":expected=5/5/0");
  // Five segments fully re-verified: fixed name /
  // order, prev linkage, payload against the
  // merged tail, recomputed hash, final hash.
  const char* want_names[5] = {"genesis_canonical",
                               "deterministic_report",
                               "stream_counts",
                               "terminal_table",
                               "verdict_footer"};
  for (std::size_t i = 0; i < 5; ++i) {
    const ImportBatchHashChainSegment& seg = segments[i];
    const ImportBatchHashChainSegment& held =
        merged.tail.segments[i];
    const std::string at = ":segment=" +
                           std::to_string(i) + ":" + seg.name;
    if (seg.name != want_names[i])
      return refuse(prefix + "SEGMENT_NAME_DISAGREE" + at +
                    ":expected=" + want_names[i]);
    if (i > 0 && seg.prev_hash != segments[i - 1].hash)
      return refuse(prefix + "SEGMENT_PREV_LINK_DISAGREE" +
                    at + ":prev_hash=" +
                    advance21_detail::hex64(seg.prev_hash) +
                    ":previous_hash=" +
                    advance21_detail::hex64(
                        segments[i - 1].hash));
    if (seg.payload != held.payload ||
        seg.prev_hash != held.prev_hash ||
        seg.hash != held.hash)
      return refuse(prefix + "SEGMENT_DISAGREE" + at +
                    ":segment differs from the merged "
                    "tail segment");
    const std::uint64_t recomputed =
        import_batch_hash_chain_segment_hash(
            seg.prev_hash, seg.name, seg.payload);
    if (recomputed != seg.hash)
      return refuse(prefix + "SEGMENT_HASH_MISMATCH" + at +
                    ":declared=" +
                    advance21_detail::hex64(seg.hash) +
                    ":recomputed=" +
                    advance21_detail::hex64(recomputed));
    // Console row aligned row-for-row.
    const std::string& row = merged.console.rows[i];
    if (row.size() != static_cast<std::size_t>(cfg.width) ||
        row.find(seg.name) == std::string::npos ||
        row.find(advance21_detail::hex64(seg.prev_hash)) ==
            std::string::npos ||
        row.find(advance21_detail::hex64(seg.hash)) ==
            std::string::npos ||
        row.find(" OK ") == std::string::npos)
      return refuse(prefix + "CONSOLE_ROW_ALIGNMENT:row=" +
                    std::to_string(i) + ":segment=" +
                    seg.name +
                    ":row must carry segment name, "
                    "prev_hash, hash and OK at width " +
                    std::to_string(cfg.width));
  }
  if (segments.back().hash != merged.chain_hash ||
      segments.back().name != "verdict_footer")
    return refuse(prefix + "CHAIN_HASH_DISAGREE:final=" +
                  advance21_detail::hex64(
                      segments.back().hash) +
                  ":chain_hash=" +
                  advance21_detail::hex64(merged.chain_hash));
  // Re-render the advance41 merge and compare byte
  // for byte.
  ImportBatchTailConsoleMergedReportConfig merged_cfg;
  merged_cfg.width = cfg.width;
  merged_cfg.formal_assets_present =
      cfg.formal_assets_present;
  merged_cfg.toy_fixture_not_formal =
      cfg.toy_fixture_not_formal;
  const ImportBatchTailConsoleMergedReport expected =
      render_import_batch_tail_console_merged_report(
          merged.tail, merged.console, merged_cfg);
  if (!expected.ok())
    return refuse(prefix + "MERGED_RERENDER_REFUSED:" +
                  expected.error);
  if (merged.text != expected.text ||
      merged.hash != expected.hash ||
      merged.footer_line != expected.footer_line ||
      merged.line_count != expected.line_count)
    return refuse(prefix + "MERGED_TEXT_DISAGREE:handed_"
                           "bytes=" +
                  std::to_string(merged.text.size()) +
                  ":expected_bytes=" +
                  std::to_string(expected.text.size()) +
                  ":handed_hash=" +
                  advance21_detail::hex64(merged.hash) +
                  ":expected_hash=" +
                  advance21_detail::hex64(expected.hash));

  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  std::vector<std::string> tail;
  for (std::size_t i = 0; i < 5; ++i)
    tail.push_back(
        "chain_verify i=" + std::to_string(i) + " " +
        segments[i].name +
        " prev=" +
        advance21_detail::hex64(segments[i].prev_hash) +
        " hash=" + advance21_detail::hex64(segments[i].hash) +
        " OK");
  const std::string tail_line =
      "chain_tail segments=5 chain_hash=" +
      advance21_detail::hex64(merged.chain_hash) +
      " formal_assets_present=0";
  tail.push_back(tail_line);
  const std::string footer_line =
      "console_merge_chain_tail segments=5 "
      "rows=5 toy_fixture_not_formal=true "
      "formal_assets_present=0";
  tail.push_back(footer_line);
  std::string text = merged.text;
  for (const std::string& line : tail) {
    if (line.size() > width)
      return refuse(prefix + "TEXT_LINE_TOO_WIDE:line=\"" +
                    line + "\":width=" +
                    std::to_string(cfg.width));
    text += fit_width(line, width);
    text += '\n';
  }

  out.merged = merged;
  out.segments = segments;
  out.text = text;
  out.tail_line = tail_line;
  out.footer_line = footer_line;
  out.merged_line_count = merged.line_count;
  out.line_count =
      merged.line_count + static_cast<std::int64_t>(tail.size());
  out.segment_count = 5;
  out.segments_reverified = 5;
  out.console_rows = 5;
  out.chain_hash = merged.chain_hash;
  out.deterministic_hash = merged.deterministic_hash;
  out.report_hash = merged.report_hash;
  out.merged_hash = merged.merged_hash;
  out.console_hash = merged.console_hash;
  out.per_run_deterministic_hashes =
      merged.per_run_deterministic_hashes;
  out.deterministic_verdict = merged.deterministic_verdict;
  out.per_run_hashes_equal = merged.per_run_hashes_equal;
  out.hash = advance20_detail::fnv1a(out.text);
  for (const std::string& line : merged.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "IMPORT_BATCH_CONSOLE_MERGE_CHAIN_TAIL_VERIFY "
      "segments=5 segment_names=genesis_canonical,"
      "deterministic_report,stream_counts,terminal_table,"
      "verdict_footer segments_reverified=5 console_rows=5"
      " console_rows_aligned=true width=" +
      std::to_string(cfg.width) +
      " merged_lines=" + std::to_string(out.merged_line_count) +
      " lines=" + std::to_string(out.line_count) +
      " chain_hash=" + advance21_detail::hex64(out.chain_hash) +
      " deterministic_hash=" +
      advance21_detail::hex64(out.deterministic_hash) +
      " report_hash=" + advance21_detail::hex64(out.report_hash) +
      " merged_hash=" + advance21_detail::hex64(out.merged_hash) +
      " console_hash=" +
      advance21_detail::hex64(out.console_hash) +
      " per_run_deterministic_hashes_equal=true"
      " tail_line=\"" +
      tail_line +
      "\" footer_line=\"" +
      footer_line +
      "\" footer_last=true"
      " deterministic_verdict=" +
      bool_name(out.deterministic_verdict) +
      " per_run_hashes_equal=" +
      bool_name(out.per_run_hashes_equal) +
      " toy_fixture_not_formal=true"
      " formal_assets_present=0 real_gpu=NOT_VERIFIED");
  return out;
}

// Verify one handed-in text against the advance41
// merge + segments: re-render and compare byte for
// byte. A forged chain_tail line or footer refuses
// by name, no text.
inline ImportBatchConsoleMergeChainTailVerify
verify_import_batch_console_merge_chain_tail_verify_text(
    const ImportBatchTailConsoleMergedReport& merged,
    const std::vector<ImportBatchHashChainSegment>& segments,
    const std::string& handed_text,
    const ImportBatchConsoleMergeChainTailVerifyConfig& cfg =
        {}) {
  const std::string prefix =
      "IMPORT_BATCH_CONSOLE_MERGE_CHAIN_TAIL_VERIFY_";
  ImportBatchConsoleMergeChainTailVerify expected =
      render_import_batch_console_merge_chain_tail_verify(
          merged, segments, cfg);
  if (!expected.ok()) return expected;
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchConsoleMergeChainTailVerify out;
    out.error = prefix + error;
    return out;
  };
  if (handed_text.empty())
    return refuse("TEXT_EMPTY:handed text is empty");
  const std::vector<std::string> handed_lines =
      advance42_detail::split_fixed(handed_text);
  if (handed_lines.size() < 2 ||
      advance42_detail::trim_right(handed_lines.back()) !=
          expected.footer_line)
    return refuse("FOOTER_LINE_MISMATCH:expected=\"" +
                  expected.footer_line +
                  "\":handed_last_line=\"" +
                  (handed_lines.empty()
                       ? std::string()
                       : advance42_detail::trim_right(
                             handed_lines.back())) +
                  "\"");
  if (advance42_detail::trim_right(
          handed_lines[handed_lines.size() - 2]) !=
      expected.tail_line)
    return refuse("TAIL_LINE_MISMATCH:expected=\"" +
                  expected.tail_line +
                  "\":handed_tail_line=\"" +
                  advance42_detail::trim_right(
                      handed_lines[handed_lines.size() - 2]) +
                  "\"");
  if (handed_text != expected.text) {
    std::size_t diff = 0;
    while (diff < handed_text.size() &&
           diff < expected.text.size() &&
           handed_text[diff] == expected.text[diff])
      ++diff;
    return refuse("TEXT_BYTES_DISAGREE:handed_bytes=" +
                  std::to_string(handed_text.size()) +
                  ":expected_bytes=" +
                  std::to_string(expected.text.size()) +
                  ":first_diff_offset=" + std::to_string(diff));
  }
  return expected;
}

// Reports overload: build the advance41 merge and
// the segments from the same workers={1,4}
// reports. Any other worker set refuses by name
// with no text.
inline ImportBatchConsoleMergeChainTailVerify
render_import_batch_console_merge_chain_tail_verify(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchConsoleMergeChainTailVerifyConfig& cfg =
        {}) {
  const std::string prefix =
      "IMPORT_BATCH_CONSOLE_MERGE_CHAIN_TAIL_VERIFY_";
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchConsoleMergeChainTailVerify out;
    out.error = prefix + error;
    return out;
  };
  if (worker_counts != std::vector<int>({1, 4})) {
    std::string given;
    for (std::size_t i = 0; i < worker_counts.size(); ++i) {
      if (i > 0) given += ",";
      given += std::to_string(worker_counts[i]);
    }
    return refuse("WORKERS_1_4_REQUIRED:given=" +
                  (given.empty() ? std::string("none") : given) +
                  ":expected=1,4");
  }
  if (cfg.formal_assets_present != 0)
    return refuse("FORMAL_ASSETS_PRESENT:formal_assets_"
                  "present=" +
                  std::to_string(cfg.formal_assets_present) +
                  ":expected=0");
  if (!cfg.toy_fixture_not_formal)
    return refuse("TOY_FIXTURE_NOT_ASSERTED:toy fixture "
                  "(not formal) must be asserted by the "
                  "caller; formal_assets_present=0");
  ImportBatchTailConsoleMergedReportConfig merged_cfg;
  merged_cfg.width = cfg.width;
  merged_cfg.formal_assets_present =
      cfg.formal_assets_present;
  merged_cfg.toy_fixture_not_formal =
      cfg.toy_fixture_not_formal;
  const ImportBatchTailConsoleMergedReport merged =
      render_import_batch_tail_console_merged_report(
          reports, worker_counts, merged_cfg);
  if (!merged.ok())
    return refuse("MERGED_REFUSED:" + merged.error);
  return render_import_batch_console_merge_chain_tail_verify(
      merged, merged.tail.segments, cfg);
}

}  // namespace wf::milestone
