// Shuttleforge M8-M11 advance, forty-fifth cut,
// C group (2026-12-26, based on advance44).
// AICL + M11 wiring pieces only; M8/M9/M10 are
// not touched by this cut:
//
//  AICL+: advance44 nav detail + event-text
//      correspondence joined to the detail
//      expansion verification --
//      cross_check_aicl_event_text_detail_expand_
//      verify() takes the advance44 merge plus the
//      same step inputs and re-derives the expanded
//      detail set step by step from the event
//      stream alone: starting from the empty set,
//      ENTER_EXPAND must add an id that is not yet
//      expanded, ENTER_COLLAPSE /
//      ENTER_TOGGLE_PRUNED must remove an id that
//      is expanded, and after each step's events
//      the simulated set must equal that step's
//      detail ids, the nav expanded set and the
//      caller expected detail ids (missing /
//      extra / duplicate / out-of-order classified
//      by name). A step with no events must leave
//      the set untouched (no silent expand or
//      collapse), the event-text step label / key /
//      count / first / last sequence must agree,
//      and the advance44 base is re-rendered from
//      the inputs and compared byte for byte.
//      Output text is the advance44 text verbatim
//      plus one event_detail_expand line per step,
//      a summary and an a3_online_authorized=false
//      footer last. Any refusal carries no text
//      and no lines (no partial result). AiPolicy
//      is never widened, A3 online channel still
//      unauthorized (a3_online_authorized=false,
//      asserted offline in the demo:
//      online_allowed=false, authorize=
//      AiOnlineDenied), not done, no GUI.
//
//  M11+: advance44 deterministic merged console
//      tail joined to the hash-chain full-segment
//      listing -- render_import_batch_console_
//      tail_hash_chain_full() takes the advance44
//      console tail plus the five chain segments,
//      fully re-verifies every segment (fixed
//      name/order, prev linkage, payload against
//      the held advance44 segments, recomputed
//      hash, final chain_hash), re-renders the
//      advance32 console from the segments and
//      crosses rows/text/hash against the held
//      console, crosses the deterministic fields
//      and the advance44 console tail / footer
//      lines, re-renders the advance44 merge byte
//      for byte, then appends one hash_chain_
//      segment line per segment (index, name,
//      prev_hash, hash -- all five segments, in
//      order), a chain summary and a
//      formal_assets_present=0 footer as the last
//      line (toy fixture, not formal, written
//      out). Tampering any segment, console row,
//      tail line, footer or deterministic field
//      refuses by name with no text; the verify
//      overload cross-checks a handed-in text byte
//      for byte (segment lines and footer named).
//      The reports overload builds the advance44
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

#include "weftforge/render/m8_m11_advance44_aicl_m11.h"

namespace wf::milestone {

// ============================ AICL+ =========================
// Advance44 nav detail + event-text correspondence
// joined to the detail expansion verification: the
// expanded set re-derived from the events alone.
struct AiclEventTextDetailExpandVerifyConfig {
  int width = 100;
  bool ai_policy_widened = false;
};

struct AiclEventTextDetailExpandVerify {
  std::string error;  // "" when expansion held
  AiclNavDetailEventTextMerge base;  // advance44
  std::int64_t step_count = 0;
  std::int64_t event_count = 0;
  std::int64_t detail_steps = 0;
  std::int64_t detail_blocks = 0;
  std::int64_t max_expanded = 0;
  std::int64_t final_expanded = 0;
  std::int64_t expand_events = 0;
  std::int64_t collapse_events = 0;
  std::int64_t prune_events = 0;
  std::int64_t transitions_checked = 0;  // == steps
  std::int64_t silent_changes = 0;       // asserted 0
  std::uint64_t sequence_hash = 0;
  // Advance44 text verbatim + one expansion line
  // per step + summary + a3 footer last, every
  // line exactly cfg.width. Empty on refusal.
  std::string text;
  std::int64_t line_count = 0;
  std::int64_t base_line_count = 0;  // advance44 lines
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

// Cross-check one held advance44 merge against
// the detail expansion re-derived from its event
// stream over the same step inputs. Any forged
// event/detail/nav field, silent set change or
// forged base text byte refuses by name with no
// text and no lines.
inline AiclEventTextDetailExpandVerify
cross_check_aicl_event_text_detail_expand_verify(
    const AiclNavDetailEventTextMerge& base,
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclEventTextDetailExpandVerifyConfig& cfg = {}) {
  using advance19_detail::fit_width;
  AiclEventTextDetailExpandVerify out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    AiclNavDetailEventTextMerge fresh_base;
    out.base = std::move(fresh_base);
    out.step_count = 0;
    out.event_count = 0;
    out.detail_steps = 0;
    out.detail_blocks = 0;
    out.max_expanded = 0;
    out.final_expanded = 0;
    out.expand_events = 0;
    out.collapse_events = 0;
    out.prune_events = 0;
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
  const std::string prefix =
      "AICL_EVENT_TEXT_DETAIL_EXPAND_VERIFY_";
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:event text detail "
                  "expand verify never widens AiPolicy "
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
      base.base.ai_policy_widened ||
      base.base.a3_online_authorized)
    return refuse(prefix + "POLICY_WIDENED:"
                           "ai_policy_widened/a3_online_"
                           "authorized must stay false");
  const std::int64_t steps =
      static_cast<std::int64_t>(inputs.size());
  const std::vector<AiclNavDetailMergedStep>& detail_steps =
      base.base.base.verify.detail_merge.detail.steps;
  const std::vector<AiclMarkerKeyboardNavStep>& nav_steps =
      base.base.base.verify.nav_merge.nav.nav.steps;
  const std::vector<AiclEventMergeTextStep>& event_steps =
      base.base.base.event_merge.event_text.steps;
  const std::vector<AiclDetailDiffMergedEvent>& events =
      base.base.base.event_merge.event_text.merge.events;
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

  // Re-derive the expanded set from the events:
  // expand adds a not-yet-expanded id, collapse /
  // prune removes an expanded id, no-event steps
  // change nothing, and the simulated set after
  // each step equals detail ids == nav expanded
  // == caller expected detail ids.
  std::vector<std::string> tail;
  std::set<std::string> expanded;
  std::int64_t expand_events = 0;
  std::int64_t collapse_events = 0;
  std::int64_t prune_events = 0;
  std::int64_t detail_blocks = 0;
  std::int64_t max_expanded = 0;
  std::size_t event_cursor = 0;
  std::int64_t want_sequence = 0;
  for (std::size_t i = 0; i < inputs.size(); ++i) {
    const AiclNavDetailMergedPruneStepInput& in = inputs[i];
    const AiclNavDetailMergedStep& detail_step =
        detail_steps[i];
    const AiclMarkerKeyboardNavStep& nav_step = nav_steps[i];
    const AiclEventMergeTextStep& event_step =
        event_steps[i];
    const std::string at =
        ":step=" + in.merged.nav.label +
        ":index=" + std::to_string(i);
    const std::set<std::string> before = expanded;
    std::vector<std::string> step_events;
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
      if (e.kind == "ENTER_EXPAND") {
        if (!expanded.insert(e.id).second)
          return refuse(prefix + "EXPAND_ALREADY_EXPANDED" +
                        at + ":id=" + e.id +
                        ":event=" + e.event);
        ++expand_events;
      } else if (e.kind == "ENTER_COLLAPSE" ||
                 e.kind == "ENTER_TOGGLE_PRUNED") {
        if (expanded.erase(e.id) != 1)
          return refuse(prefix + "COLLAPSE_NOT_EXPANDED" +
                        at + ":id=" + e.id +
                        ":kind=" + e.kind +
                        ":event=" + e.event);
        if (e.kind == "ENTER_COLLAPSE") {
          ++collapse_events;
        } else {
          ++prune_events;
        }
      } else {
        return refuse(prefix + "EVENT_KIND_UNKNOWN" + at +
                      ":kind=" + e.kind +
                      ":event=" + e.event);
      }
      step_events.push_back(e.event);
      ++event_cursor;
    }
    if (step_events.empty() && expanded != before)
      return refuse(prefix + "SILENT_CHANGE" + at +
                    ":expanded changed with no event");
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
    // Simulated set (as a set) vs detail ids, then
    // detail ids vs expected / nav expanded as
    // ordered sets, classified by name.
    const std::set<std::string> detail_set(
        detail_step.detail_ids.begin(),
        detail_step.detail_ids.end());
    if (detail_set != expanded ||
        detail_set.size() != detail_step.detail_ids.size())
      return refuse(prefix + "EXPANSION_DISAGREE" + at +
                    ":detail_ids=" +
                    advance41_detail::join_ids(
                        detail_step.detail_ids) +
                    ":simulated=" +
                    advance41_detail::join_ids(
                        std::vector<std::string>(
                            expanded.begin(),
                            expanded.end())));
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
        event_step.label != in.merged.nav.label ||
        event_step.key != in.merged.nav.key ||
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
    detail_blocks +=
        static_cast<std::int64_t>(detail_step.detail_ids.size());
    if (static_cast<std::int64_t>(expanded.size()) >
        max_expanded)
      max_expanded =
          static_cast<std::int64_t>(expanded.size());
    tail.push_back(
        "event_detail_expand step=" + in.merged.nav.label +
        " key=" + in.merged.nav.key +
        " exp_before=" + std::to_string(before.size()) +
        " exp_after=" + std::to_string(expanded.size()) +
        " ev=" + std::to_string(step_events.size()));
  }
  if (event_cursor != events.size() ||
      expand_events != base.expand_events ||
      collapse_events != base.collapse_events ||
      prune_events != base.prune_events ||
      detail_blocks != base.detail_blocks ||
      max_expanded != base.max_expanded)
    return refuse(prefix + "EXPANSION_TOTALS_DISAGREE:events=" +
                  std::to_string(event_cursor) + "/" +
                  std::to_string(events.size()) +
                  ":expand=" + std::to_string(expand_events) +
                  ":collapse=" +
                  std::to_string(collapse_events) +
                  ":prune=" + std::to_string(prune_events) +
                  ":detail_blocks=" +
                  std::to_string(detail_blocks) +
                  ":max_expanded=" +
                  std::to_string(max_expanded));

  // Re-render the advance44 base from the inputs:
  // a forged base text/count/hash refuses here,
  // byte for byte.
  AiclNavDetailEventTextMergeConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclNavDetailEventTextMerge expected =
      build_aicl_nav_detail_event_text_merge(inputs,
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
      "event_detail_expand steps=" + std::to_string(steps) +
      " events=" + std::to_string(events.size()) +
      " detail_blocks=" + std::to_string(detail_blocks) +
      " final_expanded=" + std::to_string(expanded.size()) +
      " silent_changes=0");
  tail.push_back(
      "event_text_detail_expand_verify_one_to_one "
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
  out.max_expanded = max_expanded;
  out.final_expanded =
      static_cast<std::int64_t>(expanded.size());
  out.expand_events = expand_events;
  out.collapse_events = collapse_events;
  out.prune_events = prune_events;
  out.transitions_checked = steps;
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
      "AICL_EVENT_TEXT_DETAIL_EXPAND_VERIFY steps=" +
      std::to_string(out.step_count) +
      " events=" + std::to_string(out.event_count) +
      " detail_steps=" + std::to_string(out.detail_steps) +
      " detail_blocks=" + std::to_string(out.detail_blocks) +
      " max_expanded=" + std::to_string(out.max_expanded) +
      " final_expanded=" +
      std::to_string(out.final_expanded) +
      " expand_events=" + std::to_string(out.expand_events) +
      " collapse_events=" +
      std::to_string(out.collapse_events) +
      " prune_events=" + std::to_string(out.prune_events) +
      " transitions_checked=" +
      std::to_string(out.transitions_checked) +
      " silent_changes=0"
      " width=" +
      std::to_string(cfg.width) +
      " base_lines=" + std::to_string(out.base_line_count) +
      " lines=" + std::to_string(out.line_count) +
      " sequence_hash=" +
      advance21_detail::hex64(out.sequence_hash) +
      " correspondence="
      "event_text_detail_expand_verify_one_to_one"
      " expansion_rederived_from_events=true"
      " missing_extra_duplicate_out_of_order_refused=true"
      " ai_policy_widened=false"
      " a3_online_authorized=false gui=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  return out;
}

// Inputs overload: build the advance44 merge from
// the same inputs (same width), then verify the
// detail expansion re-derived from its events.
inline AiclEventTextDetailExpandVerify
build_aicl_event_text_detail_expand_verify(
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclEventTextDetailExpandVerifyConfig& cfg = {}) {
  const std::string prefix =
      "AICL_EVENT_TEXT_DETAIL_EXPAND_VERIFY_";
  auto refuse = [&prefix](const std::string& error) {
    AiclEventTextDetailExpandVerify out;
    out.error = prefix + error;
    return out;
  };
  if (cfg.ai_policy_widened)
    return refuse(
        "AI_POLICY_WIDENED:event text detail expand "
        "verify never widens AiPolicy (A3 "
        "unauthorized)");
  AiclNavDetailEventTextMergeConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclNavDetailEventTextMerge base =
      build_aicl_nav_detail_event_text_merge(inputs,
                                             base_cfg);
  if (!base.ok()) return refuse("BASE_REFUSED:" + base.error);
  return cross_check_aicl_event_text_detail_expand_verify(
      base, inputs, cfg);
}

// ============================ M11+ ==========================
// Advance44 deterministic merged console tail
// joined to the hash-chain full-segment listing:
// advance44 text verbatim, one segment line per
// segment (all five, in order), chain summary,
// formal footer last.
struct ImportBatchConsoleTailHashChainFullConfig {
  int width = 100;
  int formal_assets_present = 0;  // asserted 0
  bool toy_fixture_not_formal = true;
};

struct ImportBatchConsoleTailHashChainFull {
  std::string error;  // "" when tail + chain held
  ImportBatchDeterministicMergedConsoleTail base;  // adv44
  std::vector<ImportBatchHashChainSegment> segments;
  std::string text;         // empty on refusal
  std::string console_tail_line;  // advance44, trimmed
  std::vector<std::string> segment_lines;  // 5, trimmed
  std::string footer_line;  // trimmed, as rendered
  std::int64_t line_count = 0;
  std::int64_t base_line_count = 0;
  std::int64_t segment_count = 0;        // 5 on success
  std::int64_t segments_reverified = 0;  // 5 on success
  std::int64_t segments_listed = 0;      // 5 on success
  std::int64_t console_rows = 0;         // 5 on success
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

// Full segment re-verification, console cross-
// check and deterministic cross-check first, then
// the full-segment listing. Any tampered segment,
// console row, tail line, footer, deterministic
// field or formal claim refuses by name, no text.
inline ImportBatchConsoleTailHashChainFull
render_import_batch_console_tail_hash_chain_full(
    const ImportBatchDeterministicMergedConsoleTail& base,
    const std::vector<ImportBatchHashChainSegment>& segments,
    const ImportBatchConsoleTailHashChainFullConfig& cfg = {}) {
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchConsoleTailHashChainFull out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    ImportBatchDeterministicMergedConsoleTail fresh_base;
    out.base = std::move(fresh_base);
    out.segments.clear();
    out.text.clear();
    out.console_tail_line.clear();
    out.segment_lines.clear();
    out.footer_line.clear();
    out.line_count = 0;
    out.base_line_count = 0;
    out.segment_count = 0;
    out.segments_reverified = 0;
    out.segments_listed = 0;
    out.console_rows = 0;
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
      "IMPORT_BATCH_CONSOLE_TAIL_HASH_CHAIN_FULL_";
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
      base.segments.size() != 5 || segments.size() != 5 ||
      base.chain_hash == 0 || !base.deterministic_verdict ||
      !base.per_run_hashes_equal ||
      base.per_run_deterministic_hashes.size() != 2 ||
      base.deterministic_hash == 0)
    return refuse(prefix + "BASE_SHAPE:segments=" +
                  std::to_string(segments.size()) +
                  ":formal_assets_present=" +
                  std::to_string(base.formal_assets_present) +
                  ":expected=5/0");
  // Five segments fully re-verified: fixed name /
  // order, prev linkage, payload against the held
  // advance44 segments, recomputed hash, final.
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
                    "advance44 segment");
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
  // Advance44 console tail + footer are its last
  // two lines; footer carries formal=0.
  const std::vector<std::string> base_lines =
      advance42_detail::split_fixed(base.text);
  if (base.console_tail_line !=
      "console_tail chain_hash=" +
          advance21_detail::hex64(base.chain_hash) +
          " console_hash=" +
          advance21_detail::hex64(base.console_hash) +
          " formal_assets_present=0")
    return refuse(prefix + "CONSOLE_TAIL_LINE_MISMATCH:"
                           "handed=\"" +
                  base.console_tail_line + "\"");
  if (base_lines.size() < 2 ||
      advance42_detail::trim_right(
          base_lines[base_lines.size() - 2]) !=
          base.console_tail_line ||
      advance42_detail::trim_right(base_lines.back()) !=
          base.footer_line ||
      base.footer_line.find("formal_assets_present=0") ==
          std::string::npos)
    return refuse(prefix + "FOOTER_LINE_MISMATCH:expected_"
                           "console_tail_then_formal_"
                           "assets_present=0_last:handed=\"" +
                  base.footer_line + "\"");
  // Console crossed from the segments: re-render
  // the advance32 console and compare rows, text
  // and hash against the held console inside the
  // advance41 merged report.
  const ImportBatchHashChainConsole& held_console =
      base.base.base.merged.console;
  ImportBatchHashChainConsoleConfig console_cfg;
  console_cfg.width = cfg.width;
  console_cfg.formal_assets_present = 0;
  const ImportBatchHashChainConsole console =
      render_import_batch_hash_chain_console(
          segments, base.chain_hash, console_cfg);
  if (!console.ok())
    return refuse(prefix + "CONSOLE_REFUSED:" +
                  console.error);
  if (held_console.rows.size() != 5 ||
      console.rows != held_console.rows ||
      console.text != held_console.text ||
      console.hash != held_console.hash ||
      console.chain_hash != base.chain_hash ||
      held_console.chain_hash != base.chain_hash ||
      base.console_hash != console.hash ||
      base.console_rows != 5 ||
      console.formal_assets_present != 0)
    return refuse(prefix + "CONSOLE_DISAGREE:rows=" +
                  std::to_string(held_console.rows.size()) +
                  ":console_hash=" +
                  advance21_detail::hex64(console.hash) +
                  ":held_console_hash=" +
                  advance21_detail::hex64(held_console.hash) +
                  ":expected=5/equal");
  // Deterministic fields crossed against the held
  // advance43 deterministic report.
  if (base.base.deterministic.deterministic_hash !=
          base.deterministic_hash ||
      base.base.deterministic
              .per_run_deterministic_hashes !=
          base.per_run_deterministic_hashes ||
      !base.base.deterministic.per_run_hashes_equal ||
      !base.base.deterministic.deterministic ||
      advance20_detail::fnv1a(
          base.base.deterministic.deterministic_text) !=
          base.deterministic_hash)
    return refuse(prefix + "DETERMINISTIC_DISAGREE:hash=" +
                  advance21_detail::hex64(
                      base.deterministic_hash) +
                  ":per_run_equal=" +
                  bool_name(base.per_run_hashes_equal));
  // Re-render the advance44 merge and compare byte
  // for byte.
  ImportBatchDeterministicMergedConsoleTailConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.formal_assets_present = cfg.formal_assets_present;
  base_cfg.toy_fixture_not_formal =
      cfg.toy_fixture_not_formal;
  const ImportBatchDeterministicMergedConsoleTail expected =
      render_import_batch_deterministic_merged_console_tail(
          base.base, segments, base_cfg);
  if (!expected.ok())
    return refuse(prefix + "BASE_RERENDER_REFUSED:" +
                  expected.error);
  if (base.text != expected.text ||
      base.hash != expected.hash ||
      base.footer_line != expected.footer_line ||
      base.console_tail_line !=
          expected.console_tail_line ||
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
  std::vector<std::string> segment_lines;
  for (std::size_t i = 0; i < segments.size(); ++i)
    segment_lines.push_back(
        "hash_chain_segment index=" + std::to_string(i) +
        " " + segments[i].name +
        " prev_hash=" +
        advance21_detail::hex64(segments[i].prev_hash) +
        " hash=" +
        advance21_detail::hex64(segments[i].hash));
  const std::string summary_line =
      "hash_chain_full segments=5 "
      "segments_reverified=5 segments_listed=5 "
      "formal_assets_present=0";
  const std::string footer_line =
      "console_tail_hash_chain_full_footer "
      "toy_fixture_not_formal=true "
      "formal_assets_present=0";
  for (const std::string& line : segment_lines)
    if (line.size() > width)
      return refuse(prefix + "TEXT_LINE_TOO_WIDE:line=\"" +
                    line + "\":width=" +
                    std::to_string(cfg.width));
  if (summary_line.size() > width ||
      footer_line.size() > width)
    return refuse(prefix + "TEXT_LINE_TOO_WIDE:width=" +
                  std::to_string(cfg.width));
  std::string text = base.text;
  for (const std::string& line : segment_lines) {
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
  out.console_tail_line = base.console_tail_line;
  out.segment_lines = segment_lines;
  out.footer_line = footer_line;
  out.base_line_count = base.line_count;
  out.line_count = base.line_count + 7;
  out.segment_count = 5;
  out.segments_reverified = 5;
  out.segments_listed = 5;
  out.console_rows = 5;
  out.chain_hash = base.chain_hash;
  out.console_hash = console.hash;
  out.deterministic_hash = base.deterministic_hash;
  out.per_run_deterministic_hashes =
      base.per_run_deterministic_hashes;
  out.deterministic_verdict = base.deterministic_verdict;
  out.per_run_hashes_equal = base.per_run_hashes_equal;
  out.hash = advance20_detail::fnv1a(out.text);
  for (const std::string& line : base.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "IMPORT_BATCH_CONSOLE_TAIL_HASH_CHAIN_FULL "
      "segments=5 segment_names=genesis_canonical,"
      "deterministic_report,stream_counts,terminal_table,"
      "verdict_footer segments_reverified=5 "
      "segments_listed=5 console_rows=5 width=" +
      std::to_string(cfg.width) +
      " base_lines=" + std::to_string(out.base_line_count) +
      " lines=" + std::to_string(out.line_count) +
      " chain_hash=" + advance21_detail::hex64(out.chain_hash) +
      " console_hash=" +
      advance21_detail::hex64(out.console_hash) +
      " deterministic_hash=" +
      advance21_detail::hex64(out.deterministic_hash) +
      " per_run_deterministic_hashes_equal=true"
      " console_tail_line=\"" +
      out.console_tail_line +
      "\" summary_line=\"" +
      summary_line +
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

// Verify one handed-in text against the advance44
// console tail + segments: re-render and compare
// byte for byte. A forged segment line, summary,
// footer or any forged byte refuses by name, no
// text.
inline ImportBatchConsoleTailHashChainFull
verify_import_batch_console_tail_hash_chain_full_text(
    const ImportBatchDeterministicMergedConsoleTail& base,
    const std::vector<ImportBatchHashChainSegment>& segments,
    const std::string& handed_text,
    const ImportBatchConsoleTailHashChainFullConfig& cfg = {}) {
  const std::string prefix =
      "IMPORT_BATCH_CONSOLE_TAIL_HASH_CHAIN_FULL_";
  ImportBatchConsoleTailHashChainFull expected;
  expected =
      render_import_batch_console_tail_hash_chain_full(
          base, segments, cfg);
  if (!expected.ok()) return expected;
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchConsoleTailHashChainFull out;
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
  for (std::size_t i = 0; i < 5; ++i) {
    const std::string& handed = advance42_detail::trim_right(
        handed_lines[handed_lines.size() - 7 + i]);
    if (handed != expected.segment_lines[i])
      return refuse("SEGMENT_LINE_MISMATCH:index=" +
                    std::to_string(i) + ":expected=\"" +
                    expected.segment_lines[i] +
                    "\":handed=\"" + handed + "\"");
  }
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

// Reports overload: build the advance44 console
// tail from the same workers={1,4} reports, then
// join the hash-chain full-segment listing. Any
// other worker set refuses by name with no text.
inline ImportBatchConsoleTailHashChainFull
render_import_batch_console_tail_hash_chain_full(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchConsoleTailHashChainFullConfig& cfg = {}) {
  const std::string prefix =
      "IMPORT_BATCH_CONSOLE_TAIL_HASH_CHAIN_FULL_";
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchConsoleTailHashChainFull out;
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
  ImportBatchDeterministicMergedConsoleTailConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.formal_assets_present = cfg.formal_assets_present;
  base_cfg.toy_fixture_not_formal =
      cfg.toy_fixture_not_formal;
  const ImportBatchDeterministicMergedConsoleTail base =
      render_import_batch_deterministic_merged_console_tail(
          reports, worker_counts, base_cfg);
  if (!base.ok()) return refuse("BASE_REFUSED:" + base.error);
  return render_import_batch_console_tail_hash_chain_full(
      base, base.segments, cfg);
}

}  // namespace wf::milestone
