// Shuttleforge M8-M11 advance, forty-third cut,
// C group (2026-12-26, based on advance42).
// AICL + M11 wiring pieces only; M8/M9/M10 are
// not touched by this cut:
//
//  AICL+: advance42 event-stream text merge joined
//      to the navigation detail verification --
//      cross_check_aicl_event_merge_nav_detail_
//      verify() takes the advance42 detail-verify
//      x event-text merge plus the same step
//      inputs and cross-checks event <-> nav <->
//      detail one-to-one per step: the nav step
//      (label / key / focus chain / refusal flag /
//      expanded set, from both the advance37 nav
//      sequence and the advance31 detail step)
//      against the caller input, the detail ids
//      against the expected detail ids and the
//      nav expanded set, and the events derived
//      at the step (verbatim, contiguous sequence,
//      event-text step label/key/count/first/last)
//      against the caller expected events;
//      missing / extra / duplicate / out-of-order
//      events or detail ids, a broken focus chain
//      and any forged base text each refuse by
//      name. The advance42 base is re-rendered
//      from the inputs and compared byte for
//      byte. Output text is the advance42 text
//      verbatim plus one triple-verify line per
//      step, a summary and an
//      a3_online_authorized=false footer last.
//      Any refusal carries no text and no lines
//      (no partial result). AiPolicy is never
//      widened, A3 online channel still
//      unauthorized (a3_online_authorized=false,
//      asserted offline in the demo:
//      online_allowed=false, authorize=
//      AiOnlineDenied), not done, no GUI.
//
//  M11+: advance42 hash-chain tail verification
//      joined to the deterministic report merge --
//      render_import_batch_chain_tail_
//      deterministic_merged() takes the advance42
//      console-merge chain-tail verify plus the
//      advance27 deterministic report and the
//      five chain segments, fully re-verifies
//      every segment (fixed name/order, prev
//      linkage, payload against the held tail,
//      recomputed hash, final chain_hash), checks
//      the chain_tail line and the
//      formal_assets_present=0 footer as the last
//      two lines of the advance42 text, crosses
//      the deterministic report (hash, per-run
//      hashes, verdict, formal=0 footer) against
//      the advance42 deterministic fields,
//      re-renders the advance42 merge byte for
//      byte, then appends the deterministic
//      report text verbatim and a
//      formal_assets_present=0 footer as the last
//      line (toy fixture, not formal, written
//      out). Tampering any segment, tail line,
//      footer, deterministic text or hash refuses
//      by name with no text; the verify overload
//      cross-checks a handed-in text byte for
//      byte. The reports overload builds both
//      sides from the same workers={1,4} reports
//      (the demo produces them with the real
//      std::thread pool, twice, and asserts the
//      merged text and hash are identical across
//      rounds, DONE6/FAILED2, formal=0). Pure
//      text over caller reports; real GPU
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

#include "weftforge/render/m8_m11_advance42_aicl_m11.h"

namespace wf::milestone {

// ============================ AICL+ =========================
// Advance42 event merge joined to the navigation
// detail verification: event <-> nav <-> detail
// one-to-one per step over the same inputs.
struct AiclEventMergeNavDetailVerifyConfig {
  int width = 100;
  bool ai_policy_widened = false;
};

struct AiclEventMergeNavDetailVerify {
  std::string error;  // "" when all three agree
  AiclDetailVerifyEventTextMerge base;  // advance42
  std::int64_t step_count = 0;
  std::int64_t event_count = 0;
  std::int64_t detail_steps = 0;
  std::int64_t detail_blocks = 0;
  std::int64_t max_expanded = 0;
  std::int64_t key_steps = 0;
  std::int64_t refusal_steps = 0;
  std::int64_t focus_moves = 0;
  std::int64_t expand_events = 0;
  std::int64_t collapse_events = 0;
  std::int64_t prune_events = 0;
  std::int64_t triple_checked_steps = 0;  // == steps
  std::uint64_t sequence_hash = 0;
  // Advance42 text verbatim + one triple-verify
  // line per step + summary + a3 footer last,
  // every line exactly cfg.width. Empty on
  // refusal (no partial result).
  std::string text;
  std::int64_t line_count = 0;
  std::int64_t base_line_count = 0;  // advance42 lines
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

// Cross-check one held advance42 event merge
// against the navigation + detail verification
// over the same step inputs. Any missing / extra
// / duplicate / out-of-order event or detail id,
// broken focus chain, forged nav/detail/event
// field or forged base text byte refuses by name
// with no text and no lines.
inline AiclEventMergeNavDetailVerify
cross_check_aicl_event_merge_nav_detail_verify(
    const AiclDetailVerifyEventTextMerge& base,
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclEventMergeNavDetailVerifyConfig& cfg = {}) {
  using advance19_detail::fit_width;
  AiclEventMergeNavDetailVerify out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    AiclDetailVerifyEventTextMerge fresh_base;
    out.base = std::move(fresh_base);
    out.step_count = 0;
    out.event_count = 0;
    out.detail_steps = 0;
    out.detail_blocks = 0;
    out.max_expanded = 0;
    out.key_steps = 0;
    out.refusal_steps = 0;
    out.focus_moves = 0;
    out.expand_events = 0;
    out.collapse_events = 0;
    out.prune_events = 0;
    out.triple_checked_steps = 0;
    out.sequence_hash = 0;
    out.text.clear();
    out.line_count = 0;
    out.base_line_count = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "AICL_EVENT_MERGE_NAV_DETAIL_VERIFY_";
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:event merge nav "
                  "detail verify never widens AiPolicy "
                  "(A3 unauthorized)");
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
      base.verify.ai_policy_widened ||
      base.verify.a3_online_authorized ||
      base.event_merge.ai_policy_widened ||
      base.event_merge.a3_online_authorized)
    return refuse(prefix + "POLICY_WIDENED:"
                           "ai_policy_widened/a3_online_"
                           "authorized must stay false");
  const std::int64_t steps =
      static_cast<std::int64_t>(inputs.size());
  const std::vector<AiclNavDetailMergedStep>& detail_steps =
      base.verify.detail_merge.detail.steps;
  const std::vector<AiclMarkerKeyboardNavStep>& nav_steps =
      base.verify.nav_merge.nav.nav.steps;
  const std::vector<AiclEventMergeTextStep>& event_steps =
      base.event_merge.event_text.steps;
  const std::vector<AiclDetailDiffMergedEvent>& events =
      base.event_merge.event_text.merge.events;
  if (steps < 2 || base.step_count != steps ||
      static_cast<std::int64_t>(detail_steps.size()) !=
          steps ||
      static_cast<std::int64_t>(nav_steps.size()) != steps ||
      static_cast<std::int64_t>(event_steps.size()) !=
          steps ||
      base.event_count !=
          static_cast<std::int64_t>(events.size()))
    return refuse(prefix + "COUNT_DISAGREE:inputs=" +
                  std::to_string(steps) +
                  ":base_steps=" +
                  std::to_string(base.step_count) +
                  ":detail_steps=" +
                  std::to_string(detail_steps.size()) +
                  ":nav_steps=" +
                  std::to_string(nav_steps.size()) +
                  ":event_steps=" +
                  std::to_string(event_steps.size()) +
                  ":events=" + std::to_string(base.event_count) +
                  "/" + std::to_string(events.size()));

  // Event <-> nav <-> detail, one-to-one per step.
  std::vector<std::string> tail;
  std::int64_t key_steps = 0;
  std::int64_t refusal_steps = 0;
  std::int64_t focus_moves = 0;
  std::int64_t expand_events = 0;
  std::int64_t collapse_events = 0;
  std::int64_t prune_events = 0;
  std::int64_t detail_blocks = 0;
  std::size_t event_cursor = 0;
  std::int64_t want_sequence = 0;
  for (std::size_t i = 0; i < inputs.size(); ++i) {
    const AiclNavDetailMergedPruneStepInput& in = inputs[i];
    const AiclMarkerKeyboardNavStepInput& nav_in =
        in.merged.nav;
    const AiclNavDetailMergedStep& detail_step =
        detail_steps[i];
    const AiclMarkerKeyboardNavStep& nav_step = nav_steps[i];
    const AiclEventMergeTextStep& event_step =
        event_steps[i];
    const std::string at =
        ":step=" + nav_in.label +
        ":index=" + std::to_string(i);
    // Nav: both held nav views against the input,
    // focus chain across steps, refusal flag.
    if (detail_step.label != nav_in.label ||
        detail_step.key != nav_in.key ||
        detail_step.nav_step.label != nav_in.label ||
        detail_step.nav_step.key != nav_in.key ||
        nav_step.label != nav_in.label ||
        nav_step.key != nav_in.key ||
        nav_step.focused_before != nav_in.focused_before ||
        nav_step.focused_after != nav_in.focused_after ||
        nav_step.focused_after != nav_in.expected_focused_id ||
        detail_step.nav_step.focused_before !=
            nav_step.focused_before ||
        detail_step.nav_step.focused_after !=
            nav_step.focused_after ||
        nav_step.expanded_ids !=
            nav_in.expected_expanded_ids ||
        detail_step.nav_step.expanded_ids !=
            nav_step.expanded_ids)
      return refuse(prefix + "NAV_STEP_DISAGREE" + at +
                    ":key=" + nav_step.key +
                    ":focus=" + nav_step.focused_before +
                    "->" + nav_step.focused_after +
                    ":expected_focus=" +
                    nav_in.expected_focused_id);
    if (i > 0 && nav_step.focused_before !=
                     nav_steps[i - 1].focused_after)
      return refuse(prefix + "FOCUS_CHAIN_BROKEN" + at +
                    ":focused_before=" +
                    nav_step.focused_before +
                    ":previous_focused_after=" +
                    nav_steps[i - 1].focused_after);
    const bool want_refused = !nav_in.refusal_error.empty();
    if (nav_step.refused != want_refused ||
        nav_step.refusal_error != nav_in.refusal_error ||
        detail_step.nav_step.refused != nav_step.refused)
      return refuse(prefix + "NAV_REFUSAL_DISAGREE" + at +
                    ":refused=" +
                    advance20_detail::bool_name(
                        nav_step.refused) +
                    ":refusal_error=" +
                    nav_step.refusal_error);
    if (nav_step.refused) {
      ++refusal_steps;
    } else if (nav_in.key != "initial" &&
               nav_in.key != "poll") {
      ++key_steps;
    }
    if (!nav_step.refused && i > 0 &&
        nav_step.focused_before != nav_step.focused_after)
      ++focus_moves;
    // Detail: ids against expected ids and the nav
    // expanded set, classified by name.
    {
      std::string offender;
      const std::string kind =
          advance41_detail::classify_id_set(
              in.merged.expected_detail_ids,
              detail_step.detail_ids, offender);
      if (!kind.empty())
        return refuse(prefix + "DETAIL_ID_" + kind + at +
                      ":id=" + offender +
                      ":detail_ids=" +
                      advance41_detail::join_ids(
                          detail_step.detail_ids) +
                      ":expected=" +
                      advance41_detail::join_ids(
                          in.merged.expected_detail_ids));
    }
    if (detail_step.detail_ids != nav_step.expanded_ids)
      return refuse(prefix + "DETAIL_NAV_DISAGREE" + at +
                    ":detail_ids=" +
                    advance41_detail::join_ids(
                        detail_step.detail_ids) +
                    ":expanded_ids=" +
                    advance41_detail::join_ids(
                        nav_step.expanded_ids));
    detail_blocks +=
        static_cast<std::int64_t>(detail_step.detail_ids.size());
    // Events at this step: verbatim against the
    // caller expectation, contiguous sequence,
    // event-text step shape, kind totals, and the
    // detail carry rule (expand carries the id,
    // collapse/prune no longer do).
    std::vector<std::string> step_events;
    while (event_cursor < events.size() &&
           events[event_cursor].step_index ==
               static_cast<std::int64_t>(i)) {
      const AiclDetailDiffMergedEvent& e =
          events[event_cursor];
      if (e.sequence != ++want_sequence ||
          e.step_label != nav_in.label || e.key != nav_in.key)
        return refuse(prefix + "EVENT_STEP_DISAGREE" + at +
                      ":seq=" + std::to_string(e.sequence) +
                      ":event=" + e.event);
      const bool carries =
          std::set<std::string>(
              detail_step.detail_ids.begin(),
              detail_step.detail_ids.end())
              .count(e.id) != 0;
      if ((e.kind == "ENTER_EXPAND") != carries ||
          (e.kind != "ENTER_EXPAND" &&
           e.kind != "ENTER_COLLAPSE" &&
           e.kind != "ENTER_TOGGLE_PRUNED"))
        return refuse(prefix + "EVENT_DETAIL_DISAGREE" + at +
                      ":kind=" + e.kind + ":id=" + e.id +
                      ":detail_ids=" +
                      advance41_detail::join_ids(
                          detail_step.detail_ids));
      if (e.kind == "ENTER_EXPAND") ++expand_events;
      if (e.kind == "ENTER_COLLAPSE") ++collapse_events;
      if (e.kind == "ENTER_TOGGLE_PRUNED") ++prune_events;
      step_events.push_back(e.event);
      ++event_cursor;
    }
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
    const std::int64_t first_seq =
        step_events.empty()
            ? -1
            : want_sequence -
                  static_cast<std::int64_t>(step_events.size()) +
                  1;
    const std::int64_t last_seq =
        step_events.empty() ? -1 : want_sequence;
    if (event_step.step_index !=
            static_cast<std::int64_t>(i) ||
        event_step.label != nav_in.label ||
        event_step.key != nav_in.key ||
        event_step.event_count !=
            static_cast<std::int64_t>(step_events.size()) ||
        event_step.first_sequence != first_seq ||
        event_step.last_sequence != last_seq)
      return refuse(prefix + "EVENT_TEXT_STEP_DISAGREE" + at +
                    ":event_count=" +
                    std::to_string(event_step.event_count) +
                    ":first_sequence=" +
                    std::to_string(event_step.first_sequence) +
                    ":last_sequence=" +
                    std::to_string(event_step.last_sequence) +
                    ":expected=" +
                    std::to_string(step_events.size()) + "/" +
                    std::to_string(first_seq) + "/" +
                    std::to_string(last_seq));
    tail.push_back(
        "triple_verify step=" + nav_in.label +
        " key=" + nav_in.key +
        " focus=" + nav_step.focused_after +
        " exp=" + std::to_string(detail_step.detail_ids.size()) +
        " ev=" + std::to_string(step_events.size()));
  }
  if (event_cursor != events.size() ||
      expand_events != base.expand_events ||
      collapse_events != base.collapse_events ||
      prune_events != base.prune_events ||
      detail_blocks != base.detail_blocks ||
      key_steps != base.verify.key_steps ||
      refusal_steps != base.verify.refusal_steps ||
      focus_moves != base.verify.focus_moves)
    return refuse(prefix + "TRIPLE_TOTALS_DISAGREE:events=" +
                  std::to_string(event_cursor) + "/" +
                  std::to_string(events.size()) +
                  ":expand=" + std::to_string(expand_events) +
                  ":collapse=" +
                  std::to_string(collapse_events) +
                  ":prune=" + std::to_string(prune_events) +
                  ":detail_blocks=" +
                  std::to_string(detail_blocks) +
                  ":key_steps=" + std::to_string(key_steps) +
                  ":refusal_steps=" +
                  std::to_string(refusal_steps) +
                  ":focus_moves=" +
                  std::to_string(focus_moves));

  // Re-render the advance42 base from the inputs:
  // a forged base text/count/hash refuses here,
  // byte for byte.
  AiclDetailVerifyEventTextMergeConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclDetailVerifyEventTextMerge expected =
      build_aicl_detail_verify_event_text_merge(inputs,
                                                base_cfg);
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
      " detail_blocks=" + std::to_string(detail_blocks) +
      " focus_moves=" + std::to_string(focus_moves));
  tail.push_back(
      "event_merge_nav_detail_verify_one_to_one "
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
  out.detail_blocks = detail_blocks;
  out.max_expanded = base.max_expanded;
  out.key_steps = key_steps;
  out.refusal_steps = refusal_steps;
  out.focus_moves = focus_moves;
  out.expand_events = expand_events;
  out.collapse_events = collapse_events;
  out.prune_events = prune_events;
  out.triple_checked_steps = steps;
  out.sequence_hash = base.sequence_hash;
  out.text = text;
  out.base_line_count = base.line_count;
  out.line_count =
      base.line_count + static_cast<std::int64_t>(tail.size());
  out.hash = advance20_detail::fnv1a(out.text);
  for (const std::string& line : base.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "AICL_EVENT_MERGE_NAV_DETAIL_VERIFY steps=" +
      std::to_string(out.step_count) +
      " events=" + std::to_string(out.event_count) +
      " detail_steps=" + std::to_string(out.detail_steps) +
      " detail_blocks=" + std::to_string(out.detail_blocks) +
      " max_expanded=" + std::to_string(out.max_expanded) +
      " key_steps=" + std::to_string(out.key_steps) +
      " refusal_steps=" + std::to_string(out.refusal_steps) +
      " focus_moves=" + std::to_string(out.focus_moves) +
      " expand_events=" + std::to_string(out.expand_events) +
      " collapse_events=" +
      std::to_string(out.collapse_events) +
      " prune_events=" + std::to_string(out.prune_events) +
      " triple_checked_steps=" +
      std::to_string(out.triple_checked_steps) +
      " width=" + std::to_string(cfg.width) +
      " base_lines=" + std::to_string(out.base_line_count) +
      " lines=" + std::to_string(out.line_count) +
      " sequence_hash=" +
      advance21_detail::hex64(out.sequence_hash) +
      " correspondence="
      "event_merge_nav_detail_verify_one_to_one"
      " missing_extra_duplicate_out_of_order_refused=true"
      " ai_policy_widened=false"
      " a3_online_authorized=false gui=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  return out;
}

// Inputs overload: build the advance42 event
// merge from the same inputs (same width), then
// cross-check event <-> nav <-> detail.
inline AiclEventMergeNavDetailVerify
build_aicl_event_merge_nav_detail_verify(
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclEventMergeNavDetailVerifyConfig& cfg = {}) {
  const std::string prefix =
      "AICL_EVENT_MERGE_NAV_DETAIL_VERIFY_";
  auto refuse = [&prefix](const std::string& error) {
    AiclEventMergeNavDetailVerify out;
    out.error = prefix + error;
    return out;
  };
  if (cfg.ai_policy_widened)
    return refuse(
        "AI_POLICY_WIDENED:event merge nav detail "
        "verify never widens AiPolicy (A3 "
        "unauthorized)");
  AiclDetailVerifyEventTextMergeConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclDetailVerifyEventTextMerge base =
      build_aicl_detail_verify_event_text_merge(inputs,
                                                base_cfg);
  if (!base.ok()) return refuse("BASE_REFUSED:" + base.error);
  return cross_check_aicl_event_merge_nav_detail_verify(
      base, inputs, cfg);
}

// ============================ M11+ ==========================
// Advance42 hash-chain tail verification joined to
// the deterministic report merge: advance42 text
// verbatim, deterministic report text verbatim,
// formal footer last.
struct ImportBatchChainTailDeterministicMergedConfig {
  int width = 100;
  int formal_assets_present = 0;  // asserted 0
  bool toy_fixture_not_formal = true;
};

struct ImportBatchChainTailDeterministicMerged {
  std::string error;  // "" when tail + report held
  ImportBatchConsoleMergeChainTailVerify base;  // adv42
  ImportBatchDeterministicReport deterministic;  // adv27
  std::vector<ImportBatchHashChainSegment> segments;
  std::string text;        // empty on refusal
  std::string tail_line;   // advance42 chain_tail line
  std::string footer_line; // trimmed, as rendered
  std::int64_t line_count = 0;
  std::int64_t base_line_count = 0;
  std::int64_t deterministic_line_count = 0;
  std::int64_t segment_count = 0;   // 5 on success
  std::int64_t segments_reverified = 0;  // 5 on success
  std::uint64_t chain_hash = 0;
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

// Full segment re-verification, tail/footer check
// and deterministic cross-check first, then the
// merge. Any tampered segment, tail line, footer,
// deterministic text, hash or formal claim
// refuses by name, no text.
inline ImportBatchChainTailDeterministicMerged
render_import_batch_chain_tail_deterministic_merged(
    const ImportBatchConsoleMergeChainTailVerify& base,
    const ImportBatchDeterministicReport& deterministic,
    const std::vector<ImportBatchHashChainSegment>& segments,
    const ImportBatchChainTailDeterministicMergedConfig&
        cfg = {}) {
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchChainTailDeterministicMerged out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    ImportBatchConsoleMergeChainTailVerify fresh_base;
    out.base = std::move(fresh_base);
    out.deterministic = ImportBatchDeterministicReport{};
    out.segments.clear();
    out.text.clear();
    out.tail_line.clear();
    out.footer_line.clear();
    out.line_count = 0;
    out.base_line_count = 0;
    out.deterministic_line_count = 0;
    out.segment_count = 0;
    out.segments_reverified = 0;
    out.chain_hash = 0;
    out.deterministic_hash = 0;
    out.per_run_deterministic_hashes.clear();
    out.deterministic_verdict = false;
    out.per_run_hashes_equal = false;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "IMPORT_BATCH_CHAIN_TAIL_DETERMINISTIC_MERGED_";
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
  if (!deterministic.ok())
    return refuse(prefix + "DETERMINISTIC_REFUSED:" +
                  deterministic.error);
  if (base.formal_assets_present != 0 ||
      !base.toy_fixture_not_formal ||
      deterministic.formal_assets_present != 0 ||
      deterministic.report.formal_assets_present != 0 ||
      base.segment_count != 5 ||
      base.segments_reverified != 5 ||
      base.segments.size() != 5 || segments.size() != 5 ||
      base.chain_hash == 0 || !base.deterministic_verdict ||
      !base.per_run_hashes_equal ||
      base.per_run_deterministic_hashes.size() != 2)
    return refuse(prefix + "BASE_SHAPE:segments=" +
                  std::to_string(segments.size()) +
                  ":formal_assets_present=" +
                  std::to_string(base.formal_assets_present) +
                  ":expected=5/0");
  // Five segments fully re-verified: fixed name /
  // order, prev linkage, payload against the held
  // advance42 tail, recomputed hash, final hash.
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
                    "advance42 tail segment");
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
  // Tail line + formal footer are the last two
  // lines of the advance42 text.
  const std::string want_tail =
      "chain_tail segments=5 chain_hash=" +
      advance21_detail::hex64(base.chain_hash) +
      " formal_assets_present=0";
  const std::vector<std::string> base_lines =
      advance42_detail::split_fixed(base.text);
  if (base.tail_line != want_tail ||
      base_lines.size() < 2 ||
      advance42_detail::trim_right(
          base_lines[base_lines.size() - 2]) != want_tail)
    return refuse(prefix + "TAIL_LINE_MISMATCH:expected=\"" +
                  want_tail + "\":handed=\"" + base.tail_line +
                  "\"");
  if (base.footer_line.find("formal_assets_present=0") ==
          std::string::npos ||
      advance42_detail::trim_right(base_lines.back()) !=
          base.footer_line)
    return refuse(prefix + "FOOTER_LINE_MISMATCH:expected_"
                           "formal_assets_present=0:handed=\""
                           +
                  base.footer_line + "\"");
  // Deterministic report crossed against the
  // advance42 deterministic fields.
  if (deterministic.deterministic_hash == 0 ||
      deterministic.deterministic_hash !=
          base.deterministic_hash ||
      deterministic.per_run_deterministic_hashes !=
          base.per_run_deterministic_hashes ||
      !deterministic.per_run_hashes_equal ||
      !deterministic.deterministic ||
      deterministic.deterministic_text.empty() ||
      deterministic.deterministic_line_count <= 0 ||
      advance20_detail::fnv1a(
          deterministic.deterministic_text) !=
          deterministic.deterministic_hash)
    return refuse(prefix + "DETERMINISTIC_DISAGREE:hash=" +
                  advance21_detail::hex64(
                      deterministic.deterministic_hash) +
                  ":base_hash=" +
                  advance21_detail::hex64(
                      base.deterministic_hash) +
                  ":per_run_equal=" +
                  bool_name(
                      deterministic.per_run_hashes_equal));
  const std::vector<std::string> det_lines =
      advance42_detail::split_fixed(
          deterministic.deterministic_text);
  if (static_cast<std::int64_t>(det_lines.size()) !=
          deterministic.deterministic_line_count ||
      det_lines.empty() ||
      advance42_detail::trim_right(det_lines.back())
              .find("formal_assets_present=0") ==
          std::string::npos)
    return refuse(prefix + "DETERMINISTIC_FOOTER_MISMATCH:"
                           "lines=" +
                  std::to_string(det_lines.size()) +
                  ":expected=" +
                  std::to_string(
                      deterministic.deterministic_line_count) +
                  ":footer must carry "
                  "formal_assets_present=0 last");
  for (const std::string& line : det_lines)
    if (line.size() != static_cast<std::size_t>(cfg.width))
      return refuse(prefix + "DETERMINISTIC_WIDTH_DISAGREE:"
                             "line_bytes=" +
                    std::to_string(line.size()) +
                    ":width=" + std::to_string(cfg.width));
  // Re-render the advance42 merge and compare byte
  // for byte.
  ImportBatchConsoleMergeChainTailVerifyConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.formal_assets_present = cfg.formal_assets_present;
  base_cfg.toy_fixture_not_formal =
      cfg.toy_fixture_not_formal;
  const ImportBatchConsoleMergeChainTailVerify expected =
      render_import_batch_console_merge_chain_tail_verify(
          base.merged, segments, base_cfg);
  if (!expected.ok())
    return refuse(prefix + "BASE_RERENDER_REFUSED:" +
                  expected.error);
  if (base.text != expected.text ||
      base.hash != expected.hash ||
      base.footer_line != expected.footer_line ||
      base.tail_line != expected.tail_line ||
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
  const std::string footer_line =
      "chain_tail_deterministic_merged segments=5 "
      "toy_fixture_not_formal=true "
      "formal_assets_present=0";
  std::string text = base.text;
  text += deterministic.deterministic_text;
  if (footer_line.size() > width)
    return refuse(prefix + "TEXT_LINE_TOO_WIDE:line=\"" +
                  footer_line + "\":width=" +
                  std::to_string(cfg.width));
  text += fit_width(footer_line, width);
  text += '\n';

  out.base = base;
  out.deterministic = deterministic;
  out.segments = segments;
  out.text = text;
  out.tail_line = want_tail;
  out.footer_line = footer_line;
  out.base_line_count = base.line_count;
  out.deterministic_line_count =
      deterministic.deterministic_line_count;
  out.line_count = base.line_count +
                   deterministic.deterministic_line_count + 1;
  out.segment_count = 5;
  out.segments_reverified = 5;
  out.chain_hash = base.chain_hash;
  out.deterministic_hash = deterministic.deterministic_hash;
  out.per_run_deterministic_hashes =
      deterministic.per_run_deterministic_hashes;
  out.deterministic_verdict = base.deterministic_verdict;
  out.per_run_hashes_equal =
      deterministic.per_run_hashes_equal;
  out.hash = advance20_detail::fnv1a(out.text);
  for (const std::string& line : base.lines)
    out.lines.push_back(line);
  for (const std::string& line : deterministic.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "IMPORT_BATCH_CHAIN_TAIL_DETERMINISTIC_MERGED "
      "segments=5 segment_names=genesis_canonical,"
      "deterministic_report,stream_counts,terminal_table,"
      "verdict_footer segments_reverified=5 width=" +
      std::to_string(cfg.width) +
      " base_lines=" + std::to_string(out.base_line_count) +
      " deterministic_lines=" +
      std::to_string(out.deterministic_line_count) +
      " lines=" + std::to_string(out.line_count) +
      " chain_hash=" + advance21_detail::hex64(out.chain_hash) +
      " deterministic_hash=" +
      advance21_detail::hex64(out.deterministic_hash) +
      " per_run_deterministic_hashes_equal=true"
      " tail_line=\"" +
      want_tail +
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

// Verify one handed-in text against the advance42
// tail verify + deterministic report + segments:
// re-render and compare byte for byte. A forged
// footer or any forged byte refuses by name, no
// text.
inline ImportBatchChainTailDeterministicMerged
verify_import_batch_chain_tail_deterministic_merged_text(
    const ImportBatchConsoleMergeChainTailVerify& base,
    const ImportBatchDeterministicReport& deterministic,
    const std::vector<ImportBatchHashChainSegment>& segments,
    const std::string& handed_text,
    const ImportBatchChainTailDeterministicMergedConfig&
        cfg = {}) {
  const std::string prefix =
      "IMPORT_BATCH_CHAIN_TAIL_DETERMINISTIC_MERGED_";
  ImportBatchChainTailDeterministicMerged expected =
      render_import_batch_chain_tail_deterministic_merged(
          base, deterministic, segments, cfg);
  if (!expected.ok()) return expected;
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchChainTailDeterministicMerged out;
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

// Reports overload: build the advance42 tail
// verify and the deterministic report from the
// same workers={1,4} reports. Any other worker
// set refuses by name with no text.
inline ImportBatchChainTailDeterministicMerged
render_import_batch_chain_tail_deterministic_merged(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchChainTailDeterministicMergedConfig&
        cfg = {}) {
  const std::string prefix =
      "IMPORT_BATCH_CHAIN_TAIL_DETERMINISTIC_MERGED_";
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchChainTailDeterministicMerged out;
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
  ImportBatchConsoleMergeChainTailVerifyConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.formal_assets_present = cfg.formal_assets_present;
  base_cfg.toy_fixture_not_formal =
      cfg.toy_fixture_not_formal;
  const ImportBatchConsoleMergeChainTailVerify base =
      render_import_batch_console_merge_chain_tail_verify(
          reports, worker_counts, base_cfg);
  if (!base.ok()) return refuse("BASE_REFUSED:" + base.error);
  ImportBatchVerdictProgressDeterminismReportConfig det_cfg;
  det_cfg.width = cfg.width;
  const ImportBatchDeterministicReport deterministic =
      render_import_batch_deterministic_report(
          reports, worker_counts, det_cfg);
  if (!deterministic.ok())
    return refuse("DETERMINISTIC_REFUSED:" +
                  deterministic.error);
  return render_import_batch_chain_tail_deterministic_merged(
      base, deterministic, base.segments, cfg);
}

}  // namespace wf::milestone
