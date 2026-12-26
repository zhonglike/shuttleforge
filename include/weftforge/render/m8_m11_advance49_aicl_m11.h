// Shuttleforge M8-M11 advance, forty-ninth cut,
// C group (2026-12-26, based on advance48).
// AICL + M11 wiring pieces only; M8/M9/M10 are
// not touched by this cut:
//
//  AICL+: advance48 detail text x event merge
//      joined to nav/detail --
//      cross_check_aicl_event_merge_nav_detail()
//      takes the advance48 result plus the same
//      step inputs and cross-checks the merged
//      event stream against nav and detail
//      one-to-one, re-derived from the held
//      detail steps, nav steps and event stream
//      alone: every detail_event tail line in the
//      advance48 text must equal the line
//      re-derived for its step (label/key/event
//      count/sequence range/ERROR DETAIL block
//      count/ids), the ERROR DETAIL block ids
//      extracted from each step's detail merged
//      text must equal that step's detail ids and
//      nav expanded set (missing / extra /
//      duplicate / out-of-order classified by
//      name), every merged event's sequence/step/
//      key must agree and its target id must make
//      the detail text transition its kind claims
//      (expand: absent before, present now;
//      collapse/prune: present before, absent
//      now; expanded=N suffix equals the detail
//      count), and the per-step events must equal
//      the caller expectation verbatim. The
//      advance48 base is re-rendered from the
//      inputs and compared byte for byte. Output
//      text is the advance48 text verbatim plus
//      one event_nav_detail line per step, a
//      summary and an a3_online_authorized=false
//      footer last. Any refusal carries no text
//      and no lines (no partial result). AiPolicy
//      is never widened, A3 online channel still
//      unauthorized (a3_online_authorized=false,
//      asserted offline in the demo:
//      online_allowed=false, authorize=
//      AiOnlineDenied), not done, no GUI.
//
//  M11+: advance48 console merge x hash-chain
//      tail joined to the deterministic merge --
//      render_import_batch_hash_chain_tail_
//      deterministic_merge() takes the advance48
//      console merge chain tail plus the five
//      chain segments, fully re-verifies every
//      segment (fixed name/order, prev linkage,
//      payload against the held advance48
//      segments, recomputed hash, final
//      chain_hash), crosses the console_merge
//      rows, console_merge summary/footer, the
//      hash_chain_tail line, the advance48
//      summary and footer against the held
//      advance48 text tail, crosses the segment
//      lines and deterministic tail line, crosses
//      the deterministic fields against the held
//      deterministic report, re-renders the
//      advance48 merge byte for byte, then
//      appends five deterministic_merge rows
//      (segment hash x deterministic hash per
//      segment), a summary and a
//      formal_assets_present=0 footer as the last
//      line (toy fixture, not formal, written
//      out). Tampering any segment, console merge
//      row, chain tail line, summary, footer,
//      segment line, deterministic tail line or
//      deterministic field refuses by name with
//      no text; the verify overload cross-checks
//      a handed-in text byte for byte
//      (deterministic merge rows, summary and
//      footer named). The reports overload builds
//      the advance48 merge from the same
//      workers={1,4} reports (the demo produces
//      them with the real std::thread pool, twice,
//      and asserts the merged text and hash are
//      identical across rounds, DONE6/FAILED2,
//      formal=0). Pure text over caller reports;
//      real GPU NOT_VERIFIED.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance48_aicl_m11.h"

namespace wf::milestone {

// ============================ AICL+ =========================
// Advance48 nav-event x detail text joined to the
// event merge: nav_detail_text lines, ERROR DETAIL
// blocks and merged event transitions correspond
// one-to-one per step, re-derived alone.
struct AiclEventMergeNavDetailConfig {
  int width = 100;
  bool ai_policy_widened = false;
};

struct AiclEventMergeNavDetail {
  std::string error;  // "" when detail+event held
  AiclDetailTextEventMerge base;  // advance48
  std::int64_t step_count = 0;
  std::int64_t event_count = 0;
  std::int64_t detail_steps = 0;
  std::int64_t detail_blocks = 0;
  std::int64_t max_expanded = 0;
  std::int64_t final_expanded = 0;
  std::int64_t event_steps = 0;
  std::int64_t expand_events = 0;
  std::int64_t collapse_events = 0;
  std::int64_t prune_events = 0;
  std::int64_t detail_text_lines = 0;   // == steps
  std::int64_t detail_text_blocks = 0;  // extracted total
  std::int64_t transitions_checked = 0;  // == events
  std::int64_t silent_changes = 0;  // asserted 0
  std::uint64_t sequence_hash = 0;
  // Advance48 text verbatim + one
  // detail_event line per step + summary +
  // a3 footer last, every line exactly cfg.width.
  // Empty on refusal.
  std::string text;
  std::int64_t line_count = 0;
  std::int64_t base_line_count = 0;  // advance48 lines
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

inline AiclEventMergeNavDetail
cross_check_aicl_event_merge_nav_detail(
    const AiclDetailTextEventMerge& base,
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclEventMergeNavDetailConfig& cfg = {}) {
  using advance19_detail::fit_width;
  AiclEventMergeNavDetail out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    AiclDetailTextEventMerge fresh_base;
    out.base = std::move(fresh_base);
    out.step_count = 0;
    out.event_count = 0;
    out.detail_steps = 0;
    out.detail_blocks = 0;
    out.max_expanded = 0;
    out.final_expanded = 0;
    out.event_steps = 0;
    out.expand_events = 0;
    out.collapse_events = 0;
    out.prune_events = 0;
    out.detail_text_lines = 0;
    out.detail_text_blocks = 0;
    out.transitions_checked = 0;
    out.silent_changes = 0;
    out.sequence_hash = 0;
    out.text.clear();
    out.line_count = 0;
    out.base_line_count = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix = "AICL_EVENT_MERGE_NAV_DETAIL_";
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:detail text event "
                  "merge never widens AiPolicy (A3 "
                  "unauthorized)");
  if (cfg.width < kAiclPanelExpandedMarkerMinWidth ||
      cfg.width > kAiclPanelExpandedMarkerMaxWidth)
    return refuse(prefix + "WIDTH_INVALID:" +
                  std::to_string(cfg.width) + ":valid=" +
                  std::to_string(
                      kAiclPanelExpandedMarkerMinWidth) +
                  ".." +
                  std::to_string(
                      kAiclPanelExpandedMarkerMaxWidth));
  if (!base.ok())
    return refuse(prefix + "BASE_REFUSED:" + base.error);
  if (base.ai_policy_widened ||
      base.a3_online_authorized ||
      base.base.ai_policy_widened ||
      base.base.a3_online_authorized ||
      base.base.base.ai_policy_widened ||
      base.base.base.a3_online_authorized)
    return refuse(prefix + "POLICY_WIDENED:"
                           "ai_policy_widened/a3_online_"
                           "authorized must stay false");
  const std::int64_t steps =
      static_cast<std::int64_t>(inputs.size());
  const std::vector<AiclNavDetailMergedStep>& detail_steps =
      base.base.base.base.base.base.base.verify.detail_merge
          .detail.steps;
  const std::vector<AiclMarkerKeyboardNavStep>& nav_steps =
      base.base.base.base.base.base.base.verify.nav_merge.nav.nav
          .steps;
  const std::vector<AiclDetailDiffMergedEvent>& events =
      base.base.base.base.base.base.base.event_merge.event_text
          .merge.events;
  if (steps < 2 || base.step_count != steps ||
      static_cast<std::int64_t>(detail_steps.size()) !=
          steps ||
      static_cast<std::int64_t>(nav_steps.size()) != steps ||
      base.event_count < 0)
    return refuse(prefix + "COUNT_DISAGREE:inputs=" +
                  std::to_string(steps) +
                  ":base_steps=" +
                  std::to_string(base.step_count) +
                  ":detail_steps=" +
                  std::to_string(detail_steps.size()) +
                  ":nav_steps=" +
                  std::to_string(nav_steps.size()) +
                  ":events=" + std::to_string(base.event_count) +
                  "/" + std::to_string(events.size()));
  // Advance48 tail: one nav_detail_text line per
  // step, summary, footer last.
  const std::vector<std::string> base_lines =
      advance42_detail::split_fixed(base.text);
  if (static_cast<std::int64_t>(base_lines.size()) !=
          base.line_count ||
      base_lines.size() <
          static_cast<std::size_t>(steps) + 2)
    return refuse(prefix + "BASE_SHAPE:base_lines=" +
                  std::to_string(base_lines.size()) +
                  ":line_count=" +
                  std::to_string(base.line_count));
  const std::size_t tail_at =
      base_lines.size() - static_cast<std::size_t>(steps) - 2;
  const std::string want_summary =
      "detail_text_event_merge steps=" +
      std::to_string(steps) +
      " events=" + std::to_string(base.event_count) +
      " detail_blocks=" +
      std::to_string(base.detail_text_blocks) +
      " transitions=" +
      std::to_string(base.transitions_checked) +
      " silent_changes=0";
  if (advance42_detail::trim_right(
          base_lines[base_lines.size() - 2]) != want_summary)
    return refuse(prefix + "SUMMARY_LINE_MISMATCH:expected=\""
                           "detail_text_event_merge steps=" +
                  std::to_string(steps) + " events=" +
                  std::to_string(base.event_count) + "\"");
  if (advance42_detail::trim_right(base_lines.back()) !=
      "detail_text_event_merge_one_to_one "
      "a3_online_authorized=false gui=false")
    return refuse(prefix + "FOOTER_LINE_MISMATCH:expected_"
                           "a3_online_authorized=false_last:"
                           "handed=\"" +
                  advance42_detail::trim_right(
                      base_lines.back()) +
                  "\"");

  std::vector<std::string> tail;
  std::int64_t event_steps = 0;
  std::int64_t expand_events = 0;
  std::int64_t collapse_events = 0;
  std::int64_t prune_events = 0;
  std::int64_t detail_text_blocks = 0;
  std::int64_t transitions_checked = 0;
  std::size_t event_cursor = 0;
  std::int64_t want_sequence = 0;
  std::vector<std::string> prev_blocks;
  for (std::size_t i = 0; i < inputs.size(); ++i) {
    const AiclNavDetailMergedPruneStepInput& in = inputs[i];
    const AiclNavDetailMergedStep& detail_step =
        detail_steps[i];
    const AiclMarkerKeyboardNavStep& nav_step = nav_steps[i];
    const std::string at =
        ":step=" + in.merged.nav.label +
        ":index=" + std::to_string(i);
    if (nav_step.label != in.merged.nav.label ||
        nav_step.key != in.merged.nav.key)
      return refuse(prefix + "NAV_STEP_DISAGREE" + at +
                    ":nav_label=" + nav_step.label +
                    ":nav_key=" + nav_step.key);
    if (detail_step.detail_ids != nav_step.expanded_ids)
      return refuse(prefix + "DETAIL_NAV_DISAGREE" + at +
                    ":detail_ids=" +
                    advance41_detail::join_ids(
                        detail_step.detail_ids) +
                    ":expanded_ids=" +
                    advance41_detail::join_ids(
                        nav_step.expanded_ids));
    const std::vector<std::string> blocks =
        advance41_detail::detail_block_ids(
            detail_step.merged_text);
    {
      std::string offender;
      const std::string kind =
          advance41_detail::classify_id_set(
              detail_step.detail_ids, blocks, offender);
      if (!kind.empty())
        return refuse(prefix + "DETAIL_BLOCK_" + kind + at +
                      ":id=" + offender +
                      ":expected=" +
                      std::to_string(
                          detail_step.detail_ids.size()) +
                      ":actual=" +
                      std::to_string(blocks.size()));
    }
    detail_text_blocks +=
        static_cast<std::int64_t>(blocks.size());
    const std::set<std::string> block_set(blocks.begin(),
                                          blocks.end());
    const std::set<std::string> prev_set(prev_blocks.begin(),
                                         prev_blocks.end());
    std::vector<std::string> step_events;
    std::int64_t first_seq = 0;
    std::int64_t last_seq = 0;
    while (event_cursor < events.size() &&
           events[event_cursor].step_index ==
               static_cast<std::int64_t>(i)) {
      const AiclDetailDiffMergedEvent& e =
          events[event_cursor];
      if (e.sequence != ++want_sequence ||
          e.step_label != in.merged.nav.label ||
          e.key != in.merged.nav.key)
        return refuse(prefix + "EVENT_STEP_DISAGREE" + at +
                      ":seq=" + std::to_string(e.sequence) +
                      ":event=" + e.event);
      if (first_seq == 0) first_seq = e.sequence;
      last_seq = e.sequence;
      std::string target;
      std::int64_t expanded_suffix = -1;
      const std::string head = e.kind + ":";
      if (e.event.rfind(head, 0) == 0) {
        const std::string rest = e.event.substr(head.size());
        const std::size_t exp_at = rest.find(":expanded=");
        const std::size_t reason_at = rest.find(":reason=");
        if (exp_at != std::string::npos) {
          target = rest.substr(0, exp_at);
          expanded_suffix = std::stoll(
              rest.substr(exp_at + 10));
        } else if (reason_at != std::string::npos) {
          target = rest.substr(0, reason_at);
        }
      }
      const bool transition_ok =
          !target.empty() &&
          ((e.kind == "ENTER_EXPAND" &&
            !prev_set.count(target) &&
            block_set.count(target)) ||
           ((e.kind == "ENTER_COLLAPSE" ||
             e.kind == "ENTER_TOGGLE_PRUNED") &&
            prev_set.count(target) &&
            !block_set.count(target)));
      if (!transition_ok ||
          (expanded_suffix >= 0 &&
           expanded_suffix !=
               static_cast<std::int64_t>(
                   detail_step.detail_ids.size())))
        return refuse(prefix +
                      "EVENT_DETAIL_TRANSITION_DISAGREE" +
                      at + ":kind=" + e.kind +
                      ":target=" + target +
                      ":event=" + e.event +
                      ":prev_blocks=" +
                      advance41_detail::join_ids(prev_blocks) +
                      ":blocks=" +
                      advance41_detail::join_ids(blocks));
      ++transitions_checked;
      if (e.kind == "ENTER_EXPAND") {
        ++expand_events;
      } else if (e.kind == "ENTER_COLLAPSE") {
        ++collapse_events;
      } else if (e.kind == "ENTER_TOGGLE_PRUNED") {
        ++prune_events;
      } else {
        return refuse(prefix + "EVENT_KIND_DISAGREE" + at +
                      ":kind=" + e.kind +
                      ":event=" + e.event);
      }
      step_events.push_back(e.event);
      ++event_cursor;
    }
    if (!step_events.empty()) ++event_steps;
    {
      std::string offender;
      const std::string kind =
          advance41_detail::classify_id_set(
              in.expected_events, step_events, offender);
      if (!kind.empty())
        return refuse(prefix + "EVENT_" + kind + at +
                      ":event=" + offender +
                      ":expected=" +
                      std::to_string(in.expected_events.size()) +
                      ":actual=" +
                      std::to_string(step_events.size()));
    }
    const std::string want_line =
        "detail_event step=" + in.merged.nav.label +
        " key=" + in.merged.nav.key +
        " ev=" + std::to_string(step_events.size()) +
        " seq=" +
        (step_events.empty()
             ? std::string("none")
             : std::to_string(first_seq) + "-" +
                   std::to_string(last_seq)) +
        " blocks=" + std::to_string(blocks.size()) +
        " ids=" + advance41_detail::join_ids(blocks);
    if (advance42_detail::trim_right(base_lines[tail_at + i]) !=
        want_line)
      return refuse(prefix + "DETAIL_EVENT_LINE_DISAGREE" + at +
                    ":expected=\"" + want_line +
                    "\":handed=\"" +
                    advance42_detail::trim_right(
                        base_lines[tail_at + i]) +
                    "\"");
    tail.push_back(
        "event_nav_detail step=" + in.merged.nav.label +
        " key=" + in.merged.nav.key +
        " ev=" + std::to_string(step_events.size()) +
        " seq=" +
        (step_events.empty()
             ? std::string("none")
             : std::to_string(first_seq) + "-" +
                   std::to_string(last_seq)) +
        " blocks=" + std::to_string(blocks.size()) +
        " ids=" + advance41_detail::join_ids(blocks));
    prev_blocks = blocks;
  }
  if (event_cursor != events.size() ||
      expand_events != base.expand_events ||
      collapse_events != base.collapse_events ||
      prune_events != base.prune_events ||
      event_steps != base.event_steps ||
      detail_text_blocks != base.detail_text_blocks ||
      detail_text_blocks != base.detail_blocks ||
      transitions_checked != base.transitions_checked ||
      transitions_checked !=
          static_cast<std::int64_t>(events.size()))
    return refuse(prefix + "MERGE_TOTALS_DISAGREE:events=" +
                  std::to_string(event_cursor) + "/" +
                  std::to_string(events.size()) +
                  ":expand=" + std::to_string(expand_events) +
                  ":collapse=" +
                  std::to_string(collapse_events) +
                  ":prune=" + std::to_string(prune_events) +
                  ":event_steps=" +
                  std::to_string(event_steps) +
                  ":detail_text_blocks=" +
                  std::to_string(detail_text_blocks) +
                  ":transitions=" +
                  std::to_string(transitions_checked));

  AiclDetailTextEventMergeConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.ai_policy_widened = cfg.ai_policy_widened;
  AiclDetailTextEventMerge expected;
  expected =
      build_aicl_detail_text_event_merge(inputs, base_cfg);
  if (!expected.ok())
    return refuse(prefix + "BASE_RERENDER_REFUSED:" +
                  expected.error);
  if (base.text != expected.text ||
      base.hash != expected.hash ||
      base.line_count != expected.line_count ||
      base.sequence_hash != expected.sequence_hash)
    return refuse(prefix + "BASE_TEXT_DISAGREE:handed_"
                           "bytes=" +
                  std::to_string(base.text.size()) +
                  ":expected_bytes=" +
                  std::to_string(expected.text.size()) +
                  ":handed_hash=" +
                  advance21_detail::hex64(base.hash) +
                  ":expected_hash=" +
                  advance21_detail::hex64(expected.hash));

  tail.push_back(
      "event_merge_nav_detail steps=" +
      std::to_string(steps) +
      " events=" + std::to_string(events.size()) +
      " detail_blocks=" + std::to_string(detail_text_blocks) +
      " transitions=" + std::to_string(transitions_checked) +
      " silent_changes=0");
  tail.push_back(
      "event_merge_nav_detail_one_to_one "
      "a3_online_authorized=false gui=false");
  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  std::string text = base.text;
  for (const std::string& line : tail) {
    if (line.size() > width)
      return refuse(prefix + "TEXT_LINE_TOO_WIDE:line=\"" +
                    line + "\":width=" +
                    std::to_string(cfg.width));
    text += fit_width(line, width);
    text += '\n';
  }

  out.base = base;
  out.step_count = steps;
  out.event_count = static_cast<std::int64_t>(events.size());
  out.detail_steps = base.detail_steps;
  out.detail_blocks = base.detail_blocks;
  out.max_expanded = base.max_expanded;
  out.final_expanded = base.final_expanded;
  out.event_steps = event_steps;
  out.expand_events = expand_events;
  out.collapse_events = collapse_events;
  out.prune_events = prune_events;
  out.detail_text_lines = steps;
  out.detail_text_blocks = detail_text_blocks;
  out.transitions_checked = transitions_checked;
  out.silent_changes = 0;
  out.sequence_hash = base.sequence_hash;
  out.text = text;
  out.base_line_count = base.line_count;
  out.line_count =
      base.line_count + static_cast<std::int64_t>(tail.size());
  out.hash = advance20_detail::fnv1a(out.text);
  for (const std::string& line : base.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "AICL_EVENT_MERGE_NAV_DETAIL steps=" +
      std::to_string(out.step_count) +
      " events=" + std::to_string(out.event_count) +
      " detail_steps=" + std::to_string(out.detail_steps) +
      " detail_blocks=" + std::to_string(out.detail_blocks) +
      " max_expanded=" + std::to_string(out.max_expanded) +
      " final_expanded=" +
      std::to_string(out.final_expanded) +
      " event_steps=" + std::to_string(out.event_steps) +
      " expand_events=" + std::to_string(out.expand_events) +
      " collapse_events=" +
      std::to_string(out.collapse_events) +
      " prune_events=" + std::to_string(out.prune_events) +
      " detail_text_lines=" +
      std::to_string(out.detail_text_lines) +
      " detail_text_blocks=" +
      std::to_string(out.detail_text_blocks) +
      " transitions_checked=" +
      std::to_string(out.transitions_checked) +
      " silent_changes=0"
      " width=" +
      std::to_string(cfg.width) +
      " base_lines=" + std::to_string(out.base_line_count) +
      " lines=" + std::to_string(out.line_count) +
      " sequence_hash=" +
      advance21_detail::hex64(out.sequence_hash) +
      " correspondence=event_merge_nav_detail_one_to_one"
      " detail_event_lines_rederived=true"
      " detail_blocks_from_text=true"
      " event_nav_detail_transitions_checked=true"
      " missing_extra_duplicate_out_of_order_refused=true"
      " ai_policy_widened=false"
      " a3_online_authorized=false gui=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  return out;
}

inline AiclEventMergeNavDetail
build_aicl_event_merge_nav_detail(
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclEventMergeNavDetailConfig& cfg = {}) {
  const std::string prefix = "AICL_EVENT_MERGE_NAV_DETAIL_";
  auto refuse = [&prefix](const std::string& error) {
    AiclEventMergeNavDetail out;
    out.error = prefix + error;
    return out;
  };
  if (cfg.ai_policy_widened)
    return refuse(
        "AI_POLICY_WIDENED:detail text event merge never "
        "widens AiPolicy (A3 unauthorized)");
  AiclDetailTextEventMergeConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.ai_policy_widened = cfg.ai_policy_widened;
  AiclDetailTextEventMerge base;
  base =
      build_aicl_detail_text_event_merge(inputs, base_cfg);
  if (!base.ok()) return refuse("BASE_REFUSED:" + base.error);
  return cross_check_aicl_event_merge_nav_detail(base, inputs,
                                                  cfg);
}

// ============================ M11+ ==========================
// Advance48 deterministic tail x console merge
// joined to the hash-chain tail line: advance48
// text verbatim, hash_chain_tail line, summary,
// formal footer last.
struct ImportBatchHashChainTailDeterministicMergeConfig {
  int width = 100;
  int formal_assets_present = 0;  // asserted 0
  bool toy_fixture_not_formal = true;
};

struct ImportBatchHashChainTailDeterministicMerge {
  std::string error;  // "" when merge + tail held
  ImportBatchConsoleMergeChainTail base;  // adv47
  std::vector<ImportBatchHashChainSegment> segments;
  std::string text;  // empty on refusal
  std::vector<std::string> segment_lines;  // 5, trimmed
  std::vector<std::string> console_merge_lines;  // 5
  std::string deterministic_tail_line;  // trimmed
  std::string chain_tail_line;  // held adv48 tail, trimmed
  std::vector<std::string> deterministic_merge_lines;  // 5
  std::string summary_line;  // trimmed, as rendered
  std::string footer_line;  // trimmed, as rendered
  std::int64_t line_count = 0;
  std::int64_t base_line_count = 0;
  std::int64_t segment_count = 0;        // 5 on success
  std::int64_t segments_reverified = 0;  // 5 on success
  std::int64_t console_rows = 0;         // 5 on success
  std::int64_t console_merge_rows = 0;   // 5 on success
  std::uint64_t chain_hash = 0;
  std::uint64_t console_hash = 0;
  std::uint64_t deterministic_hash = 0;
  std::vector<std::uint64_t> per_run_deterministic_hashes;
  bool deterministic_verdict = false;
  bool per_run_hashes_equal = false;
  bool toy_fixture_not_formal = true;
  int formal_assets_present = 0;  // asserted 0
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

inline ImportBatchHashChainTailDeterministicMerge
render_import_batch_hash_chain_tail_deterministic_merge(
    const ImportBatchConsoleMergeChainTail& base,
    const std::vector<ImportBatchHashChainSegment>& segments,
    const ImportBatchHashChainTailDeterministicMergeConfig& cfg = {}) {
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchHashChainTailDeterministicMerge out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    ImportBatchConsoleMergeChainTail fresh_base;
    out.base = std::move(fresh_base);
    out.segments.clear();
    out.text.clear();
    out.segment_lines.clear();
    out.console_merge_lines.clear();
    out.deterministic_tail_line.clear();
    out.chain_tail_line.clear();
    out.deterministic_merge_lines.clear();
    out.summary_line.clear();
    out.footer_line.clear();
    out.line_count = 0;
    out.base_line_count = 0;
    out.segment_count = 0;
    out.segments_reverified = 0;
    out.console_rows = 0;
    out.console_merge_rows = 0;
    out.chain_hash = 0;
    out.console_hash = 0;
    out.deterministic_hash = 0;
    out.per_run_deterministic_hashes.clear();
    out.deterministic_verdict = false;
    out.per_run_hashes_equal = false;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "IMPORT_BATCH_HASH_CHAIN_TAIL_DETERMINISTIC_MERGE_";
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
  if (!base.ok())
    return refuse(prefix + "BASE_REFUSED:" + base.error);
  if (base.formal_assets_present != 0 ||
      !base.toy_fixture_not_formal ||
      base.segment_count != 5 ||
      base.segments_reverified != 5 ||
      base.console_rows != 5 ||
      base.console_merge_rows != 5 ||
      base.segments.size() != 5 || segments.size() != 5 ||
      base.segment_lines.size() != 5 ||
      base.console_merge_lines.size() != 5 ||
      base.chain_tail_line.empty() ||
      base.chain_hash == 0 || !base.deterministic_verdict ||
      !base.per_run_hashes_equal ||
      base.per_run_deterministic_hashes.size() != 2 ||
      base.deterministic_hash == 0)
    return refuse(prefix + "BASE_SHAPE:segments=" +
                  std::to_string(segments.size()) +
                  ":formal_assets_present=" +
                  std::to_string(base.formal_assets_present) +
                  ":expected=5/0");
  const char* want_names[5] = {"genesis_canonical",
                               "deterministic_report",
                               "stream_counts",
                               "terminal_table",
                               "verdict_footer"};
  for (std::size_t i = 0; i < 5; ++i) {
    const ImportBatchHashChainSegment& seg = segments[i];
    const ImportBatchHashChainSegment& held =
        base.segments[i];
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
                    ":segment differs from the held "
                    "advance48 segment");
    const std::uint64_t recomputed =
        import_batch_hash_chain_segment_hash(
            seg.prev_hash, seg.name, seg.payload);
    if (recomputed != seg.hash)
      return refuse(prefix + "SEGMENT_HASH_MISMATCH" + at +
                    ":declared=" +
                    advance21_detail::hex64(seg.hash) +
                    ":recomputed=" +
                    advance21_detail::hex64(recomputed));
  }
  if (segments.back().hash != base.chain_hash ||
      segments.back().name != "verdict_footer")
    return refuse(prefix + "CHAIN_HASH_DISAGREE:final=" +
                  advance21_detail::hex64(
                      segments.back().hash) +
                  ":chain_hash=" +
                  advance21_detail::hex64(base.chain_hash));
  // Advance48 tail: five console_merge rows,
  // console_merge summary/footer, hash_chain_tail
  // line, console_merge_chain_tail summary, footer
  // last (ten lines).
  const std::vector<std::string> base_lines =
      advance42_detail::split_fixed(base.text);
  if (base_lines.size() < 10 ||
      static_cast<std::int64_t>(base_lines.size()) !=
          base.line_count)
    return refuse(prefix + "BASE_SHAPE:base_lines=" +
                  std::to_string(base_lines.size()) +
                  ":line_count=" +
                  std::to_string(base.line_count));
  for (std::size_t i = 0; i < 5; ++i) {
    const std::string want_row =
        "console_merge " + std::to_string(i) + " " +
        segments[i].name +
        " h=" + advance21_detail::hex64(segments[i].hash) +
        " d=" +
        advance21_detail::hex64(base.deterministic_hash) +
        " formal_assets_present=0";
    if (base.console_merge_lines[i] != want_row ||
        advance42_detail::trim_right(
            base_lines[base_lines.size() - 10 + i]) != want_row)
      return refuse(prefix + "CONSOLE_MERGE_LINE_MISMATCH:"
                             "index=" +
                    std::to_string(i) + ":expected=\"" +
                    want_row + "\":handed=\"" +
                    base.console_merge_lines[i] + "\"");
    const std::string want_seg =
        "hash_chain_segment index=" + std::to_string(i) +
        " " + segments[i].name +
        " prev_hash=" +
        advance21_detail::hex64(segments[i].prev_hash) +
        " hash=" +
        advance21_detail::hex64(segments[i].hash);
    if (base.segment_lines[i] != want_seg)
      return refuse(prefix + "SEGMENT_LINE_MISMATCH:index=" +
                    std::to_string(i) + ":expected=\"" +
                    want_seg + "\":handed=\"" +
                    base.segment_lines[i] + "\"");
  }
  if (advance42_detail::trim_right(
          base_lines[base_lines.size() - 5]) !=
      "console_merge segments=5 rows=5 "
      "per_run_equal=true formal_assets_present=0" ||
      advance42_detail::trim_right(
          base_lines[base_lines.size() - 4]) !=
          "deterministic_tail_console_merge_footer "
          "toy_fixture_not_formal=true "
          "formal_assets_present=0")
    return refuse(prefix + "BASE_TAIL_MISMATCH:expected_"
                           "console_merge_summary_footer");
  const std::string chain_tail_line =
      "hash_chain_tail segments=5 chain=" +
      advance21_detail::hex64(base.chain_hash) +
      " det=" +
      advance21_detail::hex64(base.deterministic_hash) +
      " formal_assets_present=0";
  if (base.chain_tail_line != chain_tail_line ||
      advance42_detail::trim_right(
          base_lines[base_lines.size() - 3]) !=
          chain_tail_line)
    return refuse(prefix + "CHAIN_TAIL_LINE_MISMATCH:"
                           "expected=\"" +
                  chain_tail_line + "\":handed=\"" +
                  base.chain_tail_line + "\"");
  if (advance42_detail::trim_right(
          base_lines[base_lines.size() - 2]) !=
      "console_merge_chain_tail segments=5 rows=5 "
      "per_run_equal=true formal_assets_present=0")
    return refuse(prefix + "SUMMARY_LINE_MISMATCH:expected=\""
                           "console_merge_chain_tail "
                           "segments=5 rows=5 "
                           "per_run_equal=true "
                           "formal_assets_present=0\"");
  if (advance42_detail::trim_right(base_lines.back()) !=
          base.footer_line ||
      base.footer_line !=
          "console_merge_chain_tail_footer "
          "toy_fixture_not_formal=true "
          "formal_assets_present=0")
    return refuse(prefix + "FOOTER_LINE_MISMATCH:expected_"
                           "formal_assets_present=0_last:"
                           "handed=\"" +
                  base.footer_line + "\"");
  const std::string deterministic_tail_line =
      "deterministic_tail hash=" +
      advance21_detail::hex64(base.deterministic_hash) +
      " per_run_equal=true formal_assets_present=0";
  if (base.deterministic_tail_line !=
      deterministic_tail_line)
    return refuse(prefix + "DETERMINISTIC_TAIL_LINE_MISMATCH:"
                           "expected=\"" +
                  deterministic_tail_line + "\":handed=\"" +
                  base.deterministic_tail_line + "\"");
  if (base.base.base.base.base.base.deterministic
              .deterministic_hash != base.deterministic_hash ||
      base.base.base.base.base.base.deterministic
              .per_run_deterministic_hashes !=
          base.per_run_deterministic_hashes ||
      !base.base.base.base.base.base.deterministic
           .per_run_hashes_equal ||
      !base.base.base.base.base.base.deterministic.deterministic ||
      base.per_run_deterministic_hashes[0] !=
          base.per_run_deterministic_hashes[1] ||
      advance20_detail::fnv1a(
          base.base.base.base.base.base.deterministic
              .deterministic_text) != base.deterministic_hash)
    return refuse(prefix + "DETERMINISTIC_DISAGREE:hash=" +
                  advance21_detail::hex64(
                      base.deterministic_hash) +
                  ":per_run_equal=" +
                  bool_name(base.per_run_hashes_equal));
  ImportBatchConsoleMergeChainTailConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.formal_assets_present = cfg.formal_assets_present;
  base_cfg.toy_fixture_not_formal =
      cfg.toy_fixture_not_formal;
  ImportBatchConsoleMergeChainTail expected;
  expected =
      render_import_batch_console_merge_chain_tail(
          base.base, segments, base_cfg);
  if (!expected.ok())
    return refuse(prefix + "BASE_RERENDER_REFUSED:" +
                  expected.error);
  if (base.text != expected.text ||
      base.hash != expected.hash ||
      base.footer_line != expected.footer_line ||
      base.console_merge_lines !=
          expected.console_merge_lines ||
      base.segment_lines != expected.segment_lines ||
      base.deterministic_tail_line !=
          expected.deterministic_tail_line ||
      base.chain_tail_line != expected.chain_tail_line ||
      base.line_count != expected.line_count)
    return refuse(prefix + "BASE_TEXT_DISAGREE:handed_"
                           "bytes=" +
                  std::to_string(base.text.size()) +
                  ":expected_bytes=" +
                  std::to_string(expected.text.size()) +
                  ":handed_hash=" +
                  advance21_detail::hex64(base.hash) +
                  ":expected_hash=" +
                  advance21_detail::hex64(expected.hash));

  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  std::vector<std::string> deterministic_merge_lines;
  for (std::size_t i = 0; i < 5; ++i)
    deterministic_merge_lines.push_back(
        "deterministic_merge " + std::to_string(i) + " " +
        segments[i].name +
        " h=" + advance21_detail::hex64(segments[i].hash) +
        " d=" +
        advance21_detail::hex64(base.deterministic_hash) +
        " formal=0");
  const std::string summary_line =
      "hash_chain_tail_deterministic_merge segments=5 rows=5 "
      "per_run_equal=true formal_assets_present=0";
  const std::string footer_line =
      "hash_chain_tail_deterministic_merge_footer "
      "toy_fixture_not_formal=true "
      "formal_assets_present=0";
  for (const std::string& row : deterministic_merge_lines)
    if (row.size() > width)
      return refuse(prefix + "TEXT_LINE_TOO_WIDE:width=" +
                    std::to_string(cfg.width));
  if (summary_line.size() > width ||
      footer_line.size() > width)
    return refuse(prefix + "TEXT_LINE_TOO_WIDE:width=" +
                  std::to_string(cfg.width));
  std::string text = base.text;
  for (const std::string& row : deterministic_merge_lines) {
    text += fit_width(row, width);
    text += '\n';
  }
  text += fit_width(summary_line, width);
  text += '\n';
  text += fit_width(footer_line, width);
  text += '\n';

  out.base = base;
  out.segments = segments;
  out.text = text;
  out.segment_lines = base.segment_lines;
  out.console_merge_lines = base.console_merge_lines;
  out.deterministic_tail_line = deterministic_tail_line;
  out.chain_tail_line = chain_tail_line;
  out.deterministic_merge_lines = deterministic_merge_lines;
  out.summary_line = summary_line;
  out.footer_line = footer_line;
  out.base_line_count = base.line_count;
  out.line_count = base.line_count + 7;
  out.segment_count = 5;
  out.segments_reverified = 5;
  out.console_rows = 5;
  out.console_merge_rows = 5;
  out.chain_hash = base.chain_hash;
  out.console_hash = base.console_hash;
  out.deterministic_hash = base.deterministic_hash;
  out.per_run_deterministic_hashes =
      base.per_run_deterministic_hashes;
  out.deterministic_verdict = base.deterministic_verdict;
  out.per_run_hashes_equal = base.per_run_hashes_equal;
  out.hash = advance20_detail::fnv1a(out.text);
  for (const std::string& line : base.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "IMPORT_BATCH_HASH_CHAIN_TAIL_DETERMINISTIC_MERGE "
      "segments=5 segment_names=genesis_canonical,"
      "deterministic_report,stream_counts,terminal_table,"
      "verdict_footer segments_reverified=5 "
      "console_rows=5 console_merge_rows=5 "
      "deterministic_merge_rows=5 width=" +
      std::to_string(cfg.width) +
      " base_lines=" + std::to_string(out.base_line_count) +
      " lines=" + std::to_string(out.line_count) +
      " chain_hash=" + advance21_detail::hex64(out.chain_hash) +
      " console_hash=" +
      advance21_detail::hex64(out.console_hash) +
      " deterministic_hash=" +
      advance21_detail::hex64(out.deterministic_hash) +
      " per_run_deterministic_hashes_equal=true"
      " chain_tail_line=\"" +
      chain_tail_line +
      "\" deterministic_merge_first=\"" +
      deterministic_merge_lines.front() +
      "\" summary_line=\"" +
      summary_line +
      "\" footer_line=\"" +
      footer_line +
      "\" footer_last=true"
      " console_merge_row_aligned=true"
      " hash_chain_tail_last_segment=verdict_footer"
      " deterministic_verdict=" +
      bool_name(out.deterministic_verdict) +
      " per_run_hashes_equal=" +
      bool_name(out.per_run_hashes_equal) +
      " toy_fixture_not_formal=true"
      " formal_assets_present=0 real_gpu=NOT_VERIFIED");
  return out;
}

inline ImportBatchHashChainTailDeterministicMerge
verify_import_batch_hash_chain_tail_deterministic_merge_text(
    const ImportBatchConsoleMergeChainTail& base,
    const std::vector<ImportBatchHashChainSegment>& segments,
    const std::string& handed_text,
    const ImportBatchHashChainTailDeterministicMergeConfig& cfg = {}) {
  const std::string prefix =
      "IMPORT_BATCH_HASH_CHAIN_TAIL_DETERMINISTIC_MERGE_";
  ImportBatchHashChainTailDeterministicMerge expected;
  expected =
      render_import_batch_hash_chain_tail_deterministic_merge(base,
                                                   segments,
                                                   cfg);
  if (!expected.ok()) return expected;
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchHashChainTailDeterministicMerge out;
    out.error = prefix + error;
    return out;
  };
  if (handed_text.empty())
    return refuse("TEXT_EMPTY:handed text is empty");
  const std::vector<std::string> handed_lines =
      advance42_detail::split_fixed(handed_text);
  if (handed_lines.size() < 7 ||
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
      expected.summary_line)
    return refuse("SUMMARY_LINE_MISMATCH:expected=\"" +
                  expected.summary_line +
                  "\":handed=\"" +
                  advance42_detail::trim_right(
                      handed_lines[handed_lines.size() - 2]) +
                  "\"");
  for (std::size_t i = 0; i < 5; ++i)
    if (advance42_detail::trim_right(
            handed_lines[handed_lines.size() - 7 + i]) !=
        expected.deterministic_merge_lines[i])
      return refuse(
          "DETERMINISTIC_MERGE_LINE_MISMATCH:index=" +
          std::to_string(i) + ":expected=\"" +
          expected.deterministic_merge_lines[i] +
          "\":handed=\"" +
          advance42_detail::trim_right(
              handed_lines[handed_lines.size() - 7 + i]) +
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

inline ImportBatchHashChainTailDeterministicMerge
render_import_batch_hash_chain_tail_deterministic_merge(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchHashChainTailDeterministicMergeConfig& cfg = {}) {
  const std::string prefix =
      "IMPORT_BATCH_HASH_CHAIN_TAIL_DETERMINISTIC_MERGE_";
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchHashChainTailDeterministicMerge out;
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
  ImportBatchConsoleMergeChainTailConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.formal_assets_present = cfg.formal_assets_present;
  base_cfg.toy_fixture_not_formal =
      cfg.toy_fixture_not_formal;
  ImportBatchConsoleMergeChainTail base;
  base =
      render_import_batch_console_merge_chain_tail(
          reports, worker_counts, base_cfg);
  if (!base.ok()) return refuse("BASE_REFUSED:" + base.error);
  return render_import_batch_hash_chain_tail_deterministic_merge(
      base, base.segments, cfg);
}

}  // namespace wf::milestone
