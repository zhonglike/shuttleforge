// Shuttleforge M8-M11 advance, fifty-second cut,
// D group (2026-12-26, based on advance51).
// AICL + M11 wiring pieces only; M8/M9/M10 are
// not touched by this header:
//
//  AICL+: advance51 event text x detail merge
//      joined to the nav detail + expanded set --
//      cross_check_aicl_detail_merge_nav_expand()
//      takes the advance51 result plus the same
//      step inputs and cross-checks FOUR ways per
//      step, re-derived from the held nav steps,
//      detail steps, merged events and event-text
//      steps alone: (1) event text (step header,
//      provenance and verbatim event lines, step
//      hash), (2) nav detail (focus chain
//      continuous, glyph/marker/refusal state
//      equal the caller expectation, refused steps
//      keep focus and expanded set), (3) expanded
//      set simulated from the event stream alone
//      (expand adds, collapse/prune removes, no
//      silent change) == nav expanded ids ==
//      detail ids == caller expected ids, event
//      kind bound to its key class (Enter
//      expand/collapse, poll prune, no event on
//      any other step), and (4) ERROR DETAIL
//      blocks extracted from the detail merged
//      text (missing / extra / duplicate /
//      out-of-order classified by name). The
//      advance51 event_text_detail/detail_expand
//      tail pairs, summary and footer are
//      re-derived per step and the advance51 base
//      is re-rendered byte for byte. Output text
//      is the advance51 text verbatim plus two
//      lines per step (detail_nav_expand,
//      expand_set), a summary and an
//      a3_online_authorized=false footer last.
//      Any refusal carries no text and no lines
//      (no partial result). AiPolicy is never
//      widened, A3 online channel still
//      unauthorized (a3_online_authorized=false,
//      asserted offline in the demo:
//      online_allowed=false,
//      authorize=AiOnlineDenied), not done, no GUI.
//
//  M11+: advance51 console tail x hash-chain full
//      verify joined to the console / deterministic
//      merge -- render_import_batch_hash_chain_
//      full_verify_console_merge() takes the
//      advance51 merge plus the five chain
//      segments, fully re-verifies every segment
//      (fixed name/order, prev linkage, payload
//      against the held advance51 segments,
//      recomputed hash, final chain_hash), crosses
//      the chain_full_verify rows, deterministic_
//      merge rows, console_merge rows, segment
//      lines, hash_chain_tail / console_tail /
//      deterministic tail lines, advance51 summary
//      and footer against the held advance51 text,
//      crosses the deterministic fields against
//      the held deterministic report, re-renders
//      the advance51 merge byte for byte, then
//      appends five deterministic_console segment
//      rows (segment hash + deterministic hash +
//      console hash per segment), a summary and a
//      formal_assets_present=0 footer as the last
//      line (toy fixture, not formal, written
//      out). Tampering any segment, chain full
//      verify row, deterministic merge row,
//      console merge row, tail line, summary,
//      footer, segment line or deterministic field
//      refuses by name with no text; the verify
//      overload cross-checks a handed-in text byte
//      for byte (rows, summary and footer named).
//      The reports overload builds the advance51
//      merge from the same workers={1,4} reports
//      (the demo produces them with the real
//      std::thread pool, twice, and asserts the
//      merged text and hash are identical across
//      rounds, DONE6/FAILED2, formal=0). Pure text
//      over caller reports; real GPU NOT_VERIFIED.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance51_aicl_m11.h"

namespace wf::milestone {

// ============================ AICL+ =========================
// Advance51 event text x detail merge joined to
// the nav detail + expanded set: event text, nav
// detail, simulated expanded set and ERROR DETAIL
// blocks correspond four ways per step, re-derived
// alone.
struct AiclDetailMergeNavExpandConfig {
  int width = 100;
  bool ai_policy_widened = false;
};

struct AiclDetailMergeNavExpand {
  std::string error;  // "" when four-way held
  AiclEventTextDetailMerge base;  // advance51
  std::int64_t step_count = 0;
  std::int64_t event_count = 0;
  std::int64_t detail_steps = 0;
  std::int64_t detail_blocks = 0;
  std::int64_t max_expanded = 0;
  std::int64_t final_expanded = 0;
  std::int64_t key_steps = 0;
  std::int64_t refusal_steps = 0;
  std::int64_t focus_moves = 0;
  std::int64_t enter_toggles = 0;
  std::int64_t event_steps = 0;
  std::int64_t expand_events = 0;
  std::int64_t collapse_events = 0;
  std::int64_t prune_events = 0;
  std::int64_t detail_text_lines = 0;   // == steps
  std::int64_t detail_text_blocks = 0;  // extracted total
  std::int64_t event_text_steps = 0;    // == steps
  std::int64_t event_text_lines = 0;    // step text lines
  std::int64_t transitions_checked = 0;  // == events
  std::int64_t expand_set_steps = 0;     // == steps
  std::int64_t four_way_steps = 0;       // == steps
  std::int64_t silent_changes = 0;  // asserted 0
  std::uint64_t sequence_hash = 0;
  // Advance51 text verbatim + two lines per step
  // (detail_nav_expand, expand_set) + summary
  // + a3 footer last, every line exactly
  // cfg.width. Empty on refusal.
  std::string text;
  std::int64_t line_count = 0;
  std::int64_t base_line_count = 0;  // advance51 lines
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

inline AiclDetailMergeNavExpand
cross_check_aicl_detail_merge_nav_expand(
    const AiclEventTextDetailMerge& base,
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclDetailMergeNavExpandConfig& cfg = {}) {
  using advance19_detail::fit_width;
  AiclDetailMergeNavExpand out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    AiclEventTextDetailMerge fresh_base;
    out.base = std::move(fresh_base);
    out.step_count = 0;
    out.event_count = 0;
    out.detail_steps = 0;
    out.detail_blocks = 0;
    out.max_expanded = 0;
    out.final_expanded = 0;
    out.key_steps = 0;
    out.refusal_steps = 0;
    out.focus_moves = 0;
    out.enter_toggles = 0;
    out.event_steps = 0;
    out.expand_events = 0;
    out.collapse_events = 0;
    out.prune_events = 0;
    out.detail_text_lines = 0;
    out.detail_text_blocks = 0;
    out.event_text_steps = 0;
    out.event_text_lines = 0;
    out.transitions_checked = 0;
    out.expand_set_steps = 0;
    out.four_way_steps = 0;
    out.silent_changes = 0;
    out.sequence_hash = 0;
    out.text.clear();
    out.line_count = 0;
    out.base_line_count = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "AICL_DETAIL_MERGE_NAV_EXPAND_";
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:detail merge nav "
                  "expand never widens AiPolicy (A3 "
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
      base.base.base.a3_online_authorized ||
      base.base.base.base.ai_policy_widened ||
      base.base.base.base.a3_online_authorized ||
      base.base.base.base.base.ai_policy_widened ||
      base.base.base.base.base.a3_online_authorized)
    return refuse(prefix + "POLICY_WIDENED:"
                           "ai_policy_widened/a3_online_"
                           "authorized must stay false");
  const std::int64_t steps =
      static_cast<std::int64_t>(inputs.size());
  const auto& held =
      base.base.base.base.base.base.base.base.base.base;
  const std::vector<AiclNavDetailMergedStep>& detail_steps =
      held.verify.detail_merge.detail.steps;
  const std::vector<AiclMarkerKeyboardNavStep>& nav_steps =
      held.verify.nav_merge.nav.nav.steps;
  const AiclEventMergeTextSequence& event_text =
      held.event_merge.event_text;
  const std::vector<AiclDetailDiffMergedEvent>& events =
      event_text.merge.events;
  if (steps < 2 || base.step_count != steps ||
      static_cast<std::int64_t>(detail_steps.size()) !=
          steps ||
      static_cast<std::int64_t>(nav_steps.size()) != steps ||
      event_text.step_count != steps ||
      static_cast<std::int64_t>(event_text.steps.size()) !=
          steps ||
      event_text.event_count != base.event_count ||
      event_text.sequence_hash != base.sequence_hash)
    return refuse(prefix + "COUNT_DISAGREE:inputs=" +
                  std::to_string(steps) +
                  ":base_steps=" +
                  std::to_string(base.step_count) +
                  ":detail_steps=" +
                  std::to_string(detail_steps.size()) +
                  ":nav_steps=" +
                  std::to_string(nav_steps.size()) +
                  ":event_text_steps=" +
                  std::to_string(event_text.steps.size()) +
                  ":events=" + std::to_string(base.event_count) +
                  "/" + std::to_string(events.size()));
  // Advance51 tail: event_text_detail + detail_expand
  // line pair per step, summary, footer last.
  const std::vector<std::string> base_lines =
      advance42_detail::split_fixed(base.text);
  if (static_cast<std::int64_t>(base_lines.size()) !=
          base.line_count ||
      base_lines.size() <
          static_cast<std::size_t>(2 * steps) + 2)
    return refuse(prefix + "BASE_SHAPE:base_lines=" +
                  std::to_string(base_lines.size()) +
                  ":line_count=" +
                  std::to_string(base.line_count));
  const std::size_t tail_at =
      base_lines.size() -
      static_cast<std::size_t>(2 * steps) - 2;
  const std::string want_summary =
      "event_text_detail_merge steps=" +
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
                           "event_text_detail_merge steps=" +
                  std::to_string(steps) + " events=" +
                  std::to_string(base.event_count) + "\"");
  if (advance42_detail::trim_right(base_lines.back()) !=
      "event_text_detail_merge_one_to_one "
      "a3_online_authorized=false gui=false")
    return refuse(prefix + "FOOTER_LINE_MISMATCH:expected_"
                           "a3_online_authorized=false_last:"
                           "handed=\"" +
                  advance42_detail::trim_right(
                      base_lines.back()) +
                  "\"");

  std::vector<std::string> tail;
  std::int64_t key_steps = 0;
  std::int64_t refusal_steps = 0;
  std::int64_t focus_moves = 0;
  std::int64_t enter_toggles = 0;
  std::int64_t event_steps = 0;
  std::int64_t expand_events = 0;
  std::int64_t collapse_events = 0;
  std::int64_t prune_events = 0;
  std::int64_t detail_text_blocks = 0;
  std::int64_t event_text_lines = 0;
  std::int64_t transitions_checked = 0;
  std::size_t event_cursor = 0;
  std::int64_t want_sequence = 0;
  std::vector<std::string> prev_blocks;
  std::set<std::string> simulated;  // expanded set alone
  std::string prev_focused_after;
  for (std::size_t i = 0; i < inputs.size(); ++i) {
    const AiclNavDetailMergedPruneStepInput& in = inputs[i];
    const AiclNavDetailMergedStep& detail_step =
        detail_steps[i];
    const AiclMarkerKeyboardNavStep& nav_step = nav_steps[i];
    const AiclEventMergeTextStep& text_step =
        event_text.steps[i];
    const std::string at =
        ":step=" + in.merged.nav.label +
        ":index=" + std::to_string(i);
    if (nav_step.label != in.merged.nav.label ||
        nav_step.key != in.merged.nav.key)
      return refuse(prefix + "NAV_STEP_DISAGREE" + at +
                    ":nav_label=" + nav_step.label +
                    ":nav_key=" + nav_step.key);
    // Nav focus chain + caller expectation, exact;
    // refused steps keep focus.
    if (nav_step.focused_before !=
            in.merged.nav.focused_before ||
        nav_step.focused_after !=
            in.merged.nav.focused_after ||
        nav_step.focused_after !=
            in.merged.nav.expected_focused_id ||
        nav_step.focused_before != prev_focused_after ||
        nav_step.glyph_sequence !=
            in.merged.nav.expected_glyph_sequence ||
        nav_step.marker_sequence !=
            in.merged.nav.expected_marker_sequence ||
        nav_step.refused !=
            !in.merged.nav.refusal_error.empty() ||
        nav_step.refusal_error !=
            in.merged.nav.refusal_error ||
        (nav_step.refused &&
         nav_step.focused_before != nav_step.focused_after))
      return refuse(prefix + "NAV_FOCUS_DISAGREE" + at +
                    ":focused=" + nav_step.focused_before +
                    "->" + nav_step.focused_after +
                    ":previous_after=" + prev_focused_after +
                    ":glyph=" + nav_step.glyph_sequence +
                    ":marker=" + nav_step.marker_sequence +
                    ":refused=" +
                    advance20_detail::bool_name(
                        nav_step.refused));
    prev_focused_after = nav_step.focused_after;
    if (nav_step.key != "initial" && nav_step.key != "poll" &&
        !nav_step.refused)
      ++key_steps;  // applied keys, nav_sequence caliber
    if (nav_step.refused) ++refusal_steps;
    if (i > 0 && !nav_step.refused &&
        nav_step.focused_before != nav_step.focused_after)
      ++focus_moves;
    if (nav_step.key == "Enter" && !nav_step.refused)
      ++enter_toggles;
    if (detail_step.detail_ids != nav_step.expanded_ids ||
        detail_step.detail_ids !=
            in.merged.expected_detail_ids)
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
    const std::set<std::string> simulated_before = simulated;
    std::vector<std::string> step_events;
    std::vector<std::string> step_targets;
    std::string step_markers;
    std::int64_t first_seq = 0;
    std::int64_t last_seq = 0;
    const std::size_t step_event_begin = event_cursor;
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
      const std::string marker =
          aicl_event_merge_marker(e.kind);
      // Event kind bound to its key class: Enter
      // expand/collapse, poll prune, nothing else.
      const bool key_class_ok =
          ((e.kind == "ENTER_EXPAND" ||
            e.kind == "ENTER_COLLAPSE") &&
           nav_step.key == "Enter" && !nav_step.refused) ||
          (e.kind == "ENTER_TOGGLE_PRUNED" &&
           nav_step.key == "poll" && !nav_step.refused);
      const bool transition_ok =
          key_class_ok && !target.empty() &&
          target == e.id && !marker.empty() &&
          ((e.kind == "ENTER_EXPAND" &&
            !prev_set.count(target) &&
            block_set.count(target) &&
            !simulated.count(target)) ||
           ((e.kind == "ENTER_COLLAPSE" ||
             e.kind == "ENTER_TOGGLE_PRUNED") &&
            prev_set.count(target) &&
            !block_set.count(target) &&
            simulated.count(target)));
      if (!transition_ok ||
          (expanded_suffix >= 0 &&
           expanded_suffix !=
               static_cast<std::int64_t>(
                   detail_step.detail_ids.size())))
        return refuse(prefix +
                      "EVENT_DETAIL_TRANSITION_DISAGREE" +
                      at + ":kind=" + e.kind +
                      ":key=" + nav_step.key +
                      ":id=" + e.id +
                      ":target=" + target +
                      ":event=" + e.event +
                      ":prev_blocks=" +
                      advance41_detail::join_ids(prev_blocks) +
                      ":blocks=" +
                      advance41_detail::join_ids(blocks));
      // Expanded set simulated from events alone.
      if (e.kind == "ENTER_EXPAND") {
        simulated.insert(target);
        ++expand_events;
      } else if (e.kind == "ENTER_COLLAPSE") {
        simulated.erase(target);
        ++collapse_events;
      } else if (e.kind == "ENTER_TOGGLE_PRUNED") {
        simulated.erase(target);
        ++prune_events;
      } else {
        return refuse(prefix + "EVENT_KIND_DISAGREE" + at +
                      ":kind=" + e.kind +
                      ":event=" + e.event);
      }
      ++transitions_checked;
      step_events.push_back(e.event);
      step_targets.push_back(e.id);
      step_markers += marker;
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
    // Four-way expanded set: simulated == blocks ==
    // nav expanded == detail ids == expected ids;
    // refused / event-free steps change nothing.
    if (simulated != block_set ||
        (step_events.empty() &&
         simulated != simulated_before) ||
        (nav_step.refused &&
         simulated != simulated_before))
      return refuse(prefix + "EXPAND_SET_DISAGREE" + at +
                    ":simulated=" +
                    advance41_detail::join_ids(
                        std::vector<std::string>(
                            simulated.begin(),
                            simulated.end())) +
                    ":blocks=" +
                    advance41_detail::join_ids(blocks) +
                    ":expanded_ids=" +
                    advance41_detail::join_ids(
                        nav_step.expanded_ids));
    // Event-text step re-derived exactly: header,
    // provenance/verbatim line pairs, step hash.
    const std::vector<std::string> text_lines =
        advance42_detail::split_fixed(text_step.text);
    event_text_lines +=
        static_cast<std::int64_t>(text_lines.size());
    const std::string want_header =
        "[STEP " + std::to_string(i) + "/" +
        std::to_string(steps) + "] label=" +
        in.merged.nav.label + " key=" + in.merged.nav.key +
        " events=" + std::to_string(step_events.size()) +
        " seq=" +
        (step_events.empty()
             ? std::string("none")
             : std::to_string(first_seq) + ".." +
                   std::to_string(last_seq)) +
        " marker=" +
        (step_events.empty() ? std::string("[-]")
                             : std::string("[*]"));
    if (text_step.step_index !=
            static_cast<std::int64_t>(i) ||
        text_step.label != in.merged.nav.label ||
        text_step.key != in.merged.nav.key ||
        text_step.event_count !=
            static_cast<std::int64_t>(step_events.size()) ||
        text_step.first_sequence !=
            (step_events.empty() ? -1 : first_seq) ||
        text_step.last_sequence !=
            (step_events.empty() ? -1 : last_seq) ||
        text_step.hash !=
            advance20_detail::fnv1a(text_step.text) ||
        text_lines.size() != 1 + 2 * step_events.size() ||
        advance42_detail::trim_right(text_lines.front()) !=
            want_header)
      return refuse(prefix + "EVENT_TEXT_STEP_DISAGREE" + at +
                    ":expected_header=\"" + want_header +
                    "\":handed_header=\"" +
                    (text_lines.empty()
                         ? std::string()
                         : advance42_detail::trim_right(
                               text_lines.front())) +
                    "\"");
    for (std::size_t k = 0; k < step_events.size(); ++k) {
      const AiclDetailDiffMergedEvent& e =
          events[step_event_begin + k];
      const std::string want_prov =
          "  seq=" + std::to_string(e.sequence) +
          " step_index=" + std::to_string(e.step_index) +
          " kind=" + e.kind +
          " marker=" + aicl_event_merge_marker(e.kind) +
          " sources=" + e.sources;
      if (advance42_detail::trim_right(
              text_lines[1 + 2 * k]) != want_prov ||
          advance42_detail::trim_right(
              text_lines[2 + 2 * k]) !=
              "    event=" + e.event)
        return refuse(prefix + "EVENT_TEXT_LINE_DISAGREE" +
                      at + ":seq=" +
                      std::to_string(e.sequence) +
                      ":expected=\"" + want_prov +
                      "\":handed=\"" +
                      advance42_detail::trim_right(
                          text_lines[1 + 2 * k]) +
                      "\"");
    }
    const std::string want_detail_line =
        "event_text_detail step=" + in.merged.nav.label +
        " ev=" + std::to_string(step_events.size()) +
        " seq=" +
        (step_events.empty()
             ? std::string("none")
             : std::to_string(first_seq) + "-" +
                   std::to_string(last_seq)) +
        " markers=" +
        (step_markers.empty() ? std::string("[-]")
                              : step_markers) +
        " blocks=" + std::to_string(blocks.size()) +
        " ids=" + advance41_detail::join_ids(blocks);
    const std::string want_expand_line =
        "detail_expand step=" + in.merged.nav.label +
        " key=" + in.merged.nav.key +
        " focus=" +
        (nav_step.focused_after.empty()
             ? std::string("none")
             : nav_step.focused_after) +
        " exp=" +
        std::to_string(detail_step.detail_ids.size()) +
        " ids=" +
        advance41_detail::join_ids(detail_step.detail_ids);
    if (advance42_detail::trim_right(
            base_lines[tail_at + 2 * i]) !=
            want_detail_line ||
        advance42_detail::trim_right(
            base_lines[tail_at + 2 * i + 1]) !=
            want_expand_line)
      return refuse(prefix + "BASE_TAIL_LINE_DISAGREE" + at +
                    ":expected=\"" + want_detail_line +
                    "\"/\"" + want_expand_line +
                    "\":handed=\"" +
                    advance42_detail::trim_right(
                        base_lines[tail_at + 2 * i]) +
                    "\"/\"" +
                    advance42_detail::trim_right(
                        base_lines[tail_at + 2 * i + 1]) +
                    "\"");
    tail.push_back(
        "detail_nav_expand step=" + in.merged.nav.label +
        " ev=" + std::to_string(step_events.size()) +
        " seq=" +
        (step_events.empty()
             ? std::string("none")
             : std::to_string(first_seq) + "-" +
                   std::to_string(last_seq)) +
        " markers=" +
        (step_markers.empty() ? std::string("[-]")
                              : step_markers) +
        " exp=" + std::to_string(simulated.size()) +
        " ids=" + advance41_detail::join_ids(blocks));
    tail.push_back(
        "expand_set step=" + in.merged.nav.label +
        " key=" + in.merged.nav.key +
        " focus=" +
        (nav_step.focused_after.empty()
             ? std::string("none")
             : nav_step.focused_after) +
        " p=" + std::to_string(simulated_before.size()) +
        " n=" + std::to_string(simulated.size()) +
        " ids=" +
        advance41_detail::join_ids(detail_step.detail_ids));
    prev_blocks = blocks;
  }
  if (event_cursor != events.size() ||
      expand_events != base.expand_events ||
      collapse_events != base.collapse_events ||
      prune_events != base.prune_events ||
      event_steps != base.event_steps ||
      event_steps != event_text.steps_with_events ||
      detail_text_blocks != base.detail_text_blocks ||
      detail_text_blocks != base.detail_blocks ||
      transitions_checked != base.transitions_checked ||
      transitions_checked !=
          static_cast<std::int64_t>(events.size()) ||
      static_cast<std::int64_t>(simulated.size()) !=
          base.final_expanded)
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
                  std::to_string(transitions_checked) +
                  ":final_expanded=" +
                  std::to_string(simulated.size()));

  AiclEventTextDetailMergeConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.ai_policy_widened = cfg.ai_policy_widened;
  AiclEventTextDetailMerge expected;
  expected =
      build_aicl_event_text_detail_merge(inputs, base_cfg);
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
      "detail_merge_nav_expand steps=" +
      std::to_string(steps) +
      " events=" + std::to_string(events.size()) +
      " detail_blocks=" + std::to_string(detail_text_blocks) +
      " transitions=" + std::to_string(transitions_checked) +
      " silent_changes=0");
  tail.push_back(
      "detail_merge_nav_expand_one_to_one "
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
  out.key_steps = key_steps;
  out.refusal_steps = refusal_steps;
  out.focus_moves = focus_moves;
  out.enter_toggles = enter_toggles;
  out.event_steps = event_steps;
  out.expand_events = expand_events;
  out.collapse_events = collapse_events;
  out.prune_events = prune_events;
  out.detail_text_lines = steps;
  out.detail_text_blocks = detail_text_blocks;
  out.event_text_steps = steps;
  out.event_text_lines = event_text_lines;
  out.transitions_checked = transitions_checked;
  out.expand_set_steps = steps;
  out.four_way_steps = steps;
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
      "AICL_DETAIL_MERGE_NAV_EXPAND steps=" +
      std::to_string(out.step_count) +
      " events=" + std::to_string(out.event_count) +
      " detail_steps=" + std::to_string(out.detail_steps) +
      " detail_blocks=" + std::to_string(out.detail_blocks) +
      " max_expanded=" + std::to_string(out.max_expanded) +
      " final_expanded=" +
      std::to_string(out.final_expanded) +
      " key_steps=" + std::to_string(out.key_steps) +
      " refusal_steps=" + std::to_string(out.refusal_steps) +
      " focus_moves=" + std::to_string(out.focus_moves) +
      " enter_toggles=" + std::to_string(out.enter_toggles) +
      " event_steps=" + std::to_string(out.event_steps) +
      " expand_events=" + std::to_string(out.expand_events) +
      " collapse_events=" +
      std::to_string(out.collapse_events) +
      " prune_events=" + std::to_string(out.prune_events) +
      " detail_text_lines=" +
      std::to_string(out.detail_text_lines) +
      " detail_text_blocks=" +
      std::to_string(out.detail_text_blocks) +
      " event_text_steps=" +
      std::to_string(out.event_text_steps) +
      " event_text_lines=" +
      std::to_string(out.event_text_lines) +
      " transitions_checked=" +
      std::to_string(out.transitions_checked) +
      " expand_set_steps=" +
      std::to_string(out.expand_set_steps) +
      " four_way_steps=" +
      std::to_string(out.four_way_steps) +
      " silent_changes=0"
      " width=" +
      std::to_string(cfg.width) +
      " base_lines=" + std::to_string(out.base_line_count) +
      " lines=" + std::to_string(out.line_count) +
      " sequence_hash=" +
      advance21_detail::hex64(out.sequence_hash) +
      " correspondence=detail_merge_nav_expand_one_to_one"
      " nav_focus_chain_checked=true"
      " expand_set_simulated_from_events=true"
      " event_key_class_checked=true"
      " base_tail_pairs_rederived=true"
      " event_text_lines_rederived=true"
      " detail_blocks_from_text=true"
      " event_id_target_checked=true"
      " missing_extra_duplicate_out_of_order_refused=true"
      " ai_policy_widened=false"
      " a3_online_authorized=false gui=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  return out;
}

inline AiclDetailMergeNavExpand
build_aicl_detail_merge_nav_expand(
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclDetailMergeNavExpandConfig& cfg = {}) {
  const std::string prefix =
      "AICL_DETAIL_MERGE_NAV_EXPAND_";
  auto refuse = [&prefix](const std::string& error) {
    AiclDetailMergeNavExpand out;
    out.error = prefix + error;
    return out;
  };
  if (cfg.ai_policy_widened)
    return refuse(
        "AI_POLICY_WIDENED:detail merge nav expand never "
        "widens AiPolicy (A3 unauthorized)");
  AiclEventTextDetailMergeConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.ai_policy_widened = cfg.ai_policy_widened;
  AiclEventTextDetailMerge base;
  base =
      build_aicl_event_text_detail_merge(inputs, base_cfg);
  if (!base.ok()) return refuse("BASE_REFUSED:" + base.error);
  return cross_check_aicl_detail_merge_nav_expand(base,
                                                  inputs, cfg);
}

// ============================ M11+ ==========================
// Advance51 console tail x hash-chain full verify
// joined to the console / deterministic merge:
// advance51 text verbatim, five
// deterministic_console segment rows, summary,
// formal footer last.
struct ImportBatchHashChainFullVerifyConsoleMergeConfig {
  int width = 100;
  int formal_assets_present = 0;  // asserted 0
  bool toy_fixture_not_formal = true;
};

struct ImportBatchHashChainFullVerifyConsoleMerge {
  std::string error;  // "" when verify + merge held
  ImportBatchConsoleTailHashChainFullVerify base;  // adv51
  std::vector<ImportBatchHashChainSegment> segments;
  std::string text;  // empty on refusal
  std::vector<std::string> segment_lines;  // 5, trimmed
  std::vector<std::string> console_merge_lines;  // 5
  std::vector<std::string> deterministic_merge_lines;  // 5
  std::vector<std::string> chain_full_verify_lines;  // 5
  std::vector<std::string> deterministic_console_lines;  // 5
  std::string deterministic_tail_line;  // trimmed
  std::string chain_tail_line;  // held, trimmed
  std::string console_tail_line;  // held, trimmed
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

inline ImportBatchHashChainFullVerifyConsoleMerge
render_import_batch_hash_chain_full_verify_console_merge(
    const ImportBatchConsoleTailHashChainFullVerify& base,
    const std::vector<ImportBatchHashChainSegment>& segments,
    const ImportBatchHashChainFullVerifyConsoleMergeConfig&
        cfg = {}) {
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchHashChainFullVerifyConsoleMerge out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    ImportBatchConsoleTailHashChainFullVerify fresh_base;
    out.base = std::move(fresh_base);
    out.segments.clear();
    out.text.clear();
    out.segment_lines.clear();
    out.console_merge_lines.clear();
    out.deterministic_merge_lines.clear();
    out.chain_full_verify_lines.clear();
    out.deterministic_console_lines.clear();
    out.deterministic_tail_line.clear();
    out.chain_tail_line.clear();
    out.console_tail_line.clear();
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
      "IMPORT_BATCH_HASH_CHAIN_FULL_VERIFY_CONSOLE_MERGE_";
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
      base.deterministic_merge_lines.size() != 5 ||
      base.chain_full_verify_lines.size() != 5 ||
      base.chain_tail_line.empty() ||
      base.console_tail_line.empty() ||
      base.chain_hash == 0 || base.console_hash == 0 ||
      !base.deterministic_verdict ||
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
                    "advance51 segment");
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
  // Advance51 tail: five chain_full_verify rows,
  // summary, footer last (seven lines); above them
  // the advance50 ten-line tail.
  const std::vector<std::string> base_lines =
      advance42_detail::split_fixed(base.text);
  if (base_lines.size() < 17 ||
      static_cast<std::int64_t>(base_lines.size()) !=
          base.line_count)
    return refuse(prefix + "BASE_SHAPE:base_lines=" +
                  std::to_string(base_lines.size()) +
                  ":line_count=" +
                  std::to_string(base.line_count));
  for (std::size_t i = 0; i < 5; ++i) {
    const std::string want_verify =
        "chain_full_verify " + std::to_string(i) + " " +
        segments[i].name +
        " prev=" +
        advance21_detail::hex64(segments[i].prev_hash) +
        " hash=" +
        advance21_detail::hex64(segments[i].hash) +
        " formal=0";
    if (base.chain_full_verify_lines[i] != want_verify ||
        advance42_detail::trim_right(
            base_lines[base_lines.size() - 7 + i]) !=
            want_verify)
      return refuse(prefix +
                    "CHAIN_FULL_VERIFY_LINE_MISMATCH:"
                    "index=" +
                    std::to_string(i) + ":expected=\"" +
                    want_verify + "\":handed=\"" +
                    base.chain_full_verify_lines[i] + "\"");
    const std::string want_det =
        "deterministic_merge " + std::to_string(i) + " " +
        segments[i].name +
        " h=" + advance21_detail::hex64(segments[i].hash) +
        " d=" +
        advance21_detail::hex64(base.deterministic_hash) +
        " formal=0";
    if (base.deterministic_merge_lines[i] != want_det ||
        advance42_detail::trim_right(
            base_lines[base_lines.size() - 17 + i]) != want_det)
      return refuse(prefix +
                    "DETERMINISTIC_MERGE_LINE_MISMATCH:"
                    "index=" +
                    std::to_string(i) + ":expected=\"" +
                    want_det + "\":handed=\"" +
                    base.deterministic_merge_lines[i] + "\"");
    const std::string want_row =
        "console_merge " + std::to_string(i) + " " +
        segments[i].name +
        " h=" + advance21_detail::hex64(segments[i].hash) +
        " d=" +
        advance21_detail::hex64(base.deterministic_hash) +
        " formal_assets_present=0";
    if (base.console_merge_lines[i] != want_row)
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
          base_lines[base_lines.size() - 12]) !=
      "hash_chain_tail_deterministic_merge segments=5 rows=5 "
      "per_run_equal=true formal_assets_present=0" ||
      advance42_detail::trim_right(
          base_lines[base_lines.size() - 11]) !=
          "hash_chain_tail_deterministic_merge_footer "
          "toy_fixture_not_formal=true "
          "formal_assets_present=0" ||
      advance42_detail::trim_right(
          base_lines[base_lines.size() - 9]) !=
          "deterministic_merge_console_tail segments=5 "
          "rows=5 per_run_equal=true "
          "formal_assets_present=0" ||
      advance42_detail::trim_right(
          base_lines[base_lines.size() - 8]) !=
          "deterministic_merge_console_tail_footer "
          "toy_fixture_not_formal=true "
          "formal_assets_present=0")
    return refuse(prefix + "BASE_SUMMARY_LINE_MISMATCH:"
                           "expected advance49/50 summary/"
                           "footer above the advance51 rows");
  if (advance42_detail::trim_right(
          base_lines[base_lines.size() - 2]) !=
          base.summary_line ||
      base.summary_line !=
          "console_tail_hash_chain_full_verify segments=5 "
          "rows=5 per_run_equal=true "
          "formal_assets_present=0")
    return refuse(prefix + "SUMMARY_LINE_MISMATCH:expected=\""
                           "console_tail_hash_chain_full_"
                           "verify segments=5 rows=5 "
                           "per_run_equal=true "
                           "formal_assets_present=0\"");
  if (advance42_detail::trim_right(base_lines.back()) !=
          base.footer_line ||
      base.footer_line !=
          "console_tail_hash_chain_full_verify_footer "
          "toy_fixture_not_formal=true "
          "formal_assets_present=0")
    return refuse(prefix + "FOOTER_LINE_MISMATCH:expected_"
                           "formal_assets_present=0_last:"
                           "handed=\"" +
                  base.footer_line + "\"");
  const std::string chain_tail_line =
      "hash_chain_tail segments=5 chain=" +
      advance21_detail::hex64(base.chain_hash) +
      " det=" +
      advance21_detail::hex64(base.deterministic_hash) +
      " formal_assets_present=0";
  if (advance42_detail::trim_right(
          base_lines[base_lines.size() - 10]) !=
      base.console_tail_line)
    return refuse(prefix + "CONSOLE_TAIL_LINE_MISMATCH:"
                           "console_tail line not above the "
                           "advance50 summary");
  if (base.chain_tail_line != chain_tail_line)
    return refuse(prefix + "CHAIN_TAIL_LINE_MISMATCH:"
                           "expected=\"" +
                  chain_tail_line + "\":handed=\"" +
                  base.chain_tail_line + "\"");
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
  const auto& deterministic =
      base.base.base.base.base.base.base.base.base
          .deterministic;
  if (deterministic.deterministic_hash !=
          base.deterministic_hash ||
      deterministic.per_run_deterministic_hashes !=
          base.per_run_deterministic_hashes ||
      !deterministic.per_run_hashes_equal ||
      !deterministic.deterministic ||
      base.per_run_deterministic_hashes[0] !=
          base.per_run_deterministic_hashes[1] ||
      advance20_detail::fnv1a(
          deterministic.deterministic_text) !=
          base.deterministic_hash)
    return refuse(prefix + "DETERMINISTIC_DISAGREE:hash=" +
                  advance21_detail::hex64(
                      base.deterministic_hash) +
                  ":per_run_equal=" +
                  bool_name(base.per_run_hashes_equal));
  ImportBatchConsoleTailHashChainFullVerifyConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.formal_assets_present = cfg.formal_assets_present;
  base_cfg.toy_fixture_not_formal =
      cfg.toy_fixture_not_formal;
  ImportBatchConsoleTailHashChainFullVerify expected;
  expected =
      render_import_batch_console_tail_hash_chain_full_verify(
          base.base, segments, base_cfg);
  if (!expected.ok())
    return refuse(prefix + "BASE_RERENDER_REFUSED:" +
                  expected.error);
  if (base.text != expected.text ||
      base.hash != expected.hash ||
      base.footer_line != expected.footer_line ||
      base.console_merge_lines !=
          expected.console_merge_lines ||
      base.deterministic_merge_lines !=
          expected.deterministic_merge_lines ||
      base.chain_full_verify_lines !=
          expected.chain_full_verify_lines ||
      base.segment_lines != expected.segment_lines ||
      base.deterministic_tail_line !=
          expected.deterministic_tail_line ||
      base.chain_tail_line != expected.chain_tail_line ||
      base.console_tail_line != expected.console_tail_line ||
      base.summary_line != expected.summary_line ||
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
  const std::string console_tail_line = base.console_tail_line;
  std::vector<std::string> deterministic_console_lines;
  for (std::size_t i = 0; i < 5; ++i)
    deterministic_console_lines.push_back(
        "det_console " + std::to_string(i) + " " +
        segments[i].name +
        " h=" + advance21_detail::hex64(segments[i].hash) +
        " d=" +
        advance21_detail::hex64(base.deterministic_hash) +
        " c=" + advance21_detail::hex64(base.console_hash) +
        " formal=0");
  const std::string summary_line =
      "hash_chain_full_verify_console_merge segments=5 "
      "rows=5 per_run_equal=true formal_assets_present=0";
  const std::string footer_line =
      "hash_chain_full_verify_console_merge_footer "
      "toy_fixture_not_formal=true "
      "formal_assets_present=0";
  for (const std::string& line : deterministic_console_lines)
    if (line.size() > width)
      return refuse(prefix + "TEXT_LINE_TOO_WIDE:width=" +
                    std::to_string(cfg.width));
  if (summary_line.size() > width ||
      footer_line.size() > width)
    return refuse(prefix + "TEXT_LINE_TOO_WIDE:width=" +
                  std::to_string(cfg.width));
  std::string text = base.text;
  for (const std::string& line : deterministic_console_lines) {
    text += fit_width(line, width);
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
  out.deterministic_merge_lines =
      base.deterministic_merge_lines;
  out.chain_full_verify_lines = base.chain_full_verify_lines;
  out.deterministic_console_lines =
      deterministic_console_lines;
  out.deterministic_tail_line = deterministic_tail_line;
  out.chain_tail_line = chain_tail_line;
  out.console_tail_line = console_tail_line;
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
      "IMPORT_BATCH_HASH_CHAIN_FULL_VERIFY_CONSOLE_MERGE "
      "segments=5 segment_names=genesis_canonical,"
      "deterministic_report,stream_counts,terminal_table,"
      "verdict_footer segments_reverified=5 "
      "console_rows=5 console_merge_rows=5 "
      "deterministic_merge_rows=5 "
      "chain_full_verify_rows=5 "
      "deterministic_console_rows=5 width=" +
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
      "\" console_tail_line=\"" +
      console_tail_line +
      "\" summary_line=\"" +
      summary_line +
      "\" footer_line=\"" +
      footer_line +
      "\" footer_last=true"
      " deterministic_console_row_aligned=true"
      " hash_chain_tail_last_segment=verdict_footer"
      " deterministic_verdict=" +
      bool_name(out.deterministic_verdict) +
      " per_run_hashes_equal=" +
      bool_name(out.per_run_hashes_equal) +
      " toy_fixture_not_formal=true"
      " formal_assets_present=0 real_gpu=NOT_VERIFIED");
  return out;
}

inline ImportBatchHashChainFullVerifyConsoleMerge
verify_import_batch_hash_chain_full_verify_console_merge_text(
    const ImportBatchConsoleTailHashChainFullVerify& base,
    const std::vector<ImportBatchHashChainSegment>& segments,
    const std::string& handed_text,
    const ImportBatchHashChainFullVerifyConsoleMergeConfig&
        cfg = {}) {
  const std::string prefix =
      "IMPORT_BATCH_HASH_CHAIN_FULL_VERIFY_CONSOLE_MERGE_";
  ImportBatchHashChainFullVerifyConsoleMerge expected;
  expected =
      render_import_batch_hash_chain_full_verify_console_merge(
          base, segments, cfg);
  if (!expected.ok()) return expected;
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchHashChainFullVerifyConsoleMerge out;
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
        expected.deterministic_console_lines[i])
      return refuse("DETERMINISTIC_CONSOLE_LINE_MISMATCH:"
                    "index=" +
                    std::to_string(i) + ":expected=\"" +
                    expected.deterministic_console_lines[i] +
                    "\":handed=\"" +
                    advance42_detail::trim_right(
                        handed_lines[handed_lines.size() - 7 +
                                     i]) +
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

inline ImportBatchHashChainFullVerifyConsoleMerge
render_import_batch_hash_chain_full_verify_console_merge(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchHashChainFullVerifyConsoleMergeConfig&
        cfg = {}) {
  const std::string prefix =
      "IMPORT_BATCH_HASH_CHAIN_FULL_VERIFY_CONSOLE_MERGE_";
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchHashChainFullVerifyConsoleMerge out;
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
  ImportBatchConsoleTailHashChainFullVerifyConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.formal_assets_present = cfg.formal_assets_present;
  base_cfg.toy_fixture_not_formal =
      cfg.toy_fixture_not_formal;
  ImportBatchConsoleTailHashChainFullVerify base;
  base =
      render_import_batch_console_tail_hash_chain_full_verify(
          reports, worker_counts, base_cfg);
  if (!base.ok()) return refuse("BASE_REFUSED:" + base.error);
  return render_import_batch_hash_chain_full_verify_console_merge(
      base, base.segments, cfg);
}

}  // namespace wf::milestone
