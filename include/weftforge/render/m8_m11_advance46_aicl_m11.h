// Shuttleforge M8-M11 advance, forty-sixth cut,
// C group (2026-12-26, based on advance45).
// AICL + M11 wiring pieces only; M8/M9/M10 are
// not touched by this cut:
//
//  AICL+: advance45 event-text x detail expand
//      verify joined to the navigation-event
//      merge -- cross_check_aicl_detail_verify_
//      nav_event_merge() takes the advance45
//      verify plus the same step inputs and merges
//      the navigation transition with the events
//      derived at each step into one timeline,
//      re-derived from the held nav steps, event
//      stream and detail steps alone: the focus
//      chain must be continuous (initial step
//      focused_before empty, every later step's
//      focused_before equals the previous step's
//      focused_after, label/key agree with the
//      caller input), ENTER_EXPAND /
//      ENTER_COLLAPSE events may only land on
//      Enter steps, ENTER_TOGGLE_PRUNED only on
//      poll steps, and no event may land on an
//      initial / arrow / next-error step; a
//      refused (boundary) step must carry no
//      event, keep its focus and keep the detail
//      ids of the previous step; the per-step
//      event list must equal the caller expected
//      events (missing / extra / duplicate /
//      out-of-order classified by name) with
//      contiguous global sequence, detail ids
//      must equal the nav expanded set, and the
//      focus-move / refusal / key-step /
//      enter-toggle / event-step totals must
//      agree with the held advance44 merge and
//      the advance37 nav sequence. The advance45
//      base is re-rendered from the inputs and
//      compared byte for byte. Output text is the
//      advance45 text verbatim plus one
//      nav_event_merge line per step, a summary
//      and an a3_online_authorized=false footer
//      last. Any refusal carries no text and no
//      lines (no partial result). AiPolicy is
//      never widened, A3 online channel still
//      unauthorized (a3_online_authorized=false,
//      asserted offline in the demo:
//      online_allowed=false, authorize=
//      AiOnlineDenied), not done, no GUI.
//
//  M11+: advance45 console tail x hash-chain
//      full-segment listing joined to the
//      deterministic tail line --
//      render_import_batch_hash_chain_full_
//      deterministic_tail() takes the advance45
//      full-segment listing plus the five chain
//      segments, fully re-verifies every segment
//      (fixed name/order, prev linkage, payload
//      against the held advance45 segments,
//      recomputed hash, final chain_hash),
//      crosses the listed segment lines, summary
//      and footer against the held advance45
//      text tail, crosses the deterministic
//      fields (per-run hashes equal, deterministic
//      text hash) against the held advance43
//      deterministic report, re-renders the
//      advance45 listing byte for byte, then
//      appends the deterministic tail line
//      (deterministic hash, per-run equality,
//      formal_assets_present=0) and a
//      formal_assets_present=0 footer as the last
//      line (toy fixture, not formal, written
//      out). Tampering any segment, segment line,
//      summary, footer or deterministic field
//      refuses by name with no text; the verify
//      overload cross-checks a handed-in text byte
//      for byte (deterministic tail line and
//      footer named). The reports overload builds
//      the advance45 listing from the same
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

#include "weftforge/render/m8_m11_advance45_aicl_m11.h"

namespace wf::milestone {

// ============================ AICL+ =========================
// Advance45 event-text x detail expand verify
// joined to the navigation-event merge: nav
// transition + derived events + detail ids merged
// into one timeline per step, re-derived alone.
struct AiclDetailVerifyNavEventMergeConfig {
  int width = 100;
  bool ai_policy_widened = false;
};

struct AiclDetailVerifyNavEventMerge {
  std::string error;  // "" when nav+event merge held
  AiclEventTextDetailExpandVerify base;  // advance45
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
  std::int64_t event_steps = 0;  // steps carrying events
  std::int64_t expand_events = 0;
  std::int64_t collapse_events = 0;
  std::int64_t prune_events = 0;
  std::int64_t merged_steps = 0;  // == steps
  std::int64_t silent_changes = 0;  // asserted 0
  std::uint64_t sequence_hash = 0;
  // Advance45 text verbatim + one nav-event merge
  // line per step + summary + a3 footer last,
  // every line exactly cfg.width. Empty on
  // refusal.
  std::string text;
  std::int64_t line_count = 0;
  std::int64_t base_line_count = 0;  // advance45 lines
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

// Cross-check one held advance45 verify against
// the navigation-event merge re-derived from its
// nav steps, event stream and detail steps over
// the same step inputs. Any forged nav/event/
// detail field, broken focus chain, event on the
// wrong key class, refused-step change or forged
// base text byte refuses by name with no text
// and no lines.
inline AiclDetailVerifyNavEventMerge
cross_check_aicl_detail_verify_nav_event_merge(
    const AiclEventTextDetailExpandVerify& base,
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclDetailVerifyNavEventMergeConfig& cfg = {}) {
  using advance19_detail::fit_width;
  AiclDetailVerifyNavEventMerge out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    AiclEventTextDetailExpandVerify fresh_base;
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
    out.merged_steps = 0;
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
      "AICL_DETAIL_VERIFY_NAV_EVENT_MERGE_";
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:detail verify nav "
                  "event merge never widens AiPolicy "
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
      base.base.base.base.verify.detail_merge.detail.steps;
  const std::vector<AiclMarkerKeyboardNavStep>& nav_steps =
      base.base.base.base.verify.nav_merge.nav.nav.steps;
  const std::vector<AiclDetailDiffMergedEvent>& events =
      base.base.base.base.event_merge.event_text.merge.events;
  if (steps < 2 || base.step_count != steps ||
      static_cast<std::int64_t>(detail_steps.size()) !=
          steps ||
      static_cast<std::int64_t>(nav_steps.size()) != steps ||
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
                  ":events=" + std::to_string(base.event_count) +
                  "/" + std::to_string(events.size()));

  // Merge nav transition + events + detail ids per
  // step: focus chain continuous, event kind bound
  // to its key class, refused steps unchanged,
  // events equal the caller expectation verbatim.
  std::vector<std::string> tail;
  std::int64_t key_steps = 0;
  std::int64_t refusal_steps = 0;
  std::int64_t focus_moves = 0;
  std::int64_t enter_toggles = 0;
  std::int64_t event_steps = 0;
  std::int64_t expand_events = 0;
  std::int64_t collapse_events = 0;
  std::int64_t prune_events = 0;
  std::size_t event_cursor = 0;
  std::int64_t want_sequence = 0;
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
    if (i == 0) {
      if (!nav_step.focused_before.empty())
        return refuse(prefix + "FOCUS_CHAIN_DISAGREE" + at +
                      ":initial focused_before=\"" +
                      nav_step.focused_before +
                      "\":expected empty");
    } else if (nav_step.focused_before !=
               nav_steps[i - 1].focused_after) {
      return refuse(prefix + "FOCUS_CHAIN_DISAGREE" + at +
                    ":focused_before=" +
                    nav_step.focused_before +
                    ":previous_focused_after=" +
                    nav_steps[i - 1].focused_after);
    }
    const bool is_key = nav_step.key != "initial" &&
                        nav_step.key != "poll";
    if (is_key && !nav_step.refused) ++key_steps;
    if (nav_step.refused) ++refusal_steps;
    if (i > 0 && !nav_step.refused &&
        nav_step.focused_before != nav_step.focused_after)
      ++focus_moves;
    if (nav_step.key == "Enter" && !nav_step.refused)
      ++enter_toggles;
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
      // Event kind is bound to its key class: Enter
      // toggles expand/collapse, poll prunes, every
      // other step carries no event at all.
      const bool kind_ok =
          (nav_step.key == "Enter" &&
           (e.kind == "ENTER_EXPAND" ||
            e.kind == "ENTER_COLLAPSE")) ||
          (nav_step.key == "poll" &&
           e.kind == "ENTER_TOGGLE_PRUNED");
      if (!kind_ok)
        return refuse(prefix + "EVENT_KEY_CLASS_DISAGREE" +
                      at + ":key=" + nav_step.key +
                      ":kind=" + e.kind +
                      ":event=" + e.event);
      if (e.kind == "ENTER_EXPAND") {
        ++expand_events;
      } else if (e.kind == "ENTER_COLLAPSE") {
        ++collapse_events;
      } else {
        ++prune_events;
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
    if (nav_step.refused) {
      // A boundary refusal keeps its snapshot: no
      // event, same focus, same detail ids as the
      // previous step.
      if (!step_events.empty() ||
          nav_step.focused_before != nav_step.focused_after ||
          (i > 0 && detail_step.detail_ids !=
                        detail_steps[i - 1].detail_ids))
        return refuse(prefix + "REFUSED_STEP_CHANGED" + at +
                      ":key=" + nav_step.key +
                      ":events=" +
                      std::to_string(step_events.size()) +
                      ":focused_before=" +
                      nav_step.focused_before +
                      ":focused_after=" +
                      nav_step.focused_after);
    }
    if (detail_step.detail_ids != nav_step.expanded_ids)
      return refuse(prefix + "DETAIL_NAV_DISAGREE" + at +
                    ":detail_ids=" +
                    advance41_detail::join_ids(
                        detail_step.detail_ids) +
                    ":expanded_ids=" +
                    advance41_detail::join_ids(
                        nav_step.expanded_ids));
    tail.push_back(
        "nav_event step=" + in.merged.nav.label +
        " key=" + in.merged.nav.key +
        " focus>" + nav_step.focused_after +
        " ref=" + (nav_step.refused ? "1" : "0") +
        " ev=" + std::to_string(step_events.size()) +
        " detail=" +
        std::to_string(detail_step.detail_ids.size()));
  }
  const AiclMarkerKeyboardNavSequence& nav_sequence =
      base.base.base.base.verify.nav_merge.nav.nav;
  if (event_cursor != events.size() ||
      expand_events != base.expand_events ||
      collapse_events != base.collapse_events ||
      prune_events != base.prune_events ||
      key_steps != base.base.key_steps ||
      refusal_steps != base.base.refusal_steps ||
      focus_moves != base.base.focus_moves ||
      key_steps != nav_sequence.key_steps ||
      refusal_steps != nav_sequence.refusal_steps ||
      focus_moves != nav_sequence.focus_moves ||
      enter_toggles != nav_sequence.enter_toggles)
    return refuse(prefix + "MERGE_TOTALS_DISAGREE:events=" +
                  std::to_string(event_cursor) + "/" +
                  std::to_string(events.size()) +
                  ":expand=" + std::to_string(expand_events) +
                  ":collapse=" +
                  std::to_string(collapse_events) +
                  ":prune=" + std::to_string(prune_events) +
                  ":key_steps=" + std::to_string(key_steps) +
                  ":refusal_steps=" +
                  std::to_string(refusal_steps) +
                  ":focus_moves=" +
                  std::to_string(focus_moves) +
                  ":enter_toggles=" +
                  std::to_string(enter_toggles));

  // Re-render the advance45 base from the inputs:
  // a forged base text/count/hash refuses here,
  // byte for byte.
  AiclEventTextDetailExpandVerifyConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.ai_policy_widened = cfg.ai_policy_widened;
  AiclEventTextDetailExpandVerify expected;
  expected =
      build_aicl_event_text_detail_expand_verify(inputs,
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
      "nav_event_merge steps=" + std::to_string(steps) +
      " events=" + std::to_string(events.size()) +
      " focus_moves=" + std::to_string(focus_moves) +
      " refusal_steps=" + std::to_string(refusal_steps) +
      " silent_changes=0");
  tail.push_back(
      "detail_verify_nav_event_merge_one_to_one "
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
  out.merged_steps = steps;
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
      "AICL_DETAIL_VERIFY_NAV_EVENT_MERGE steps=" +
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
      " merged_steps=" + std::to_string(out.merged_steps) +
      " silent_changes=0"
      " width=" +
      std::to_string(cfg.width) +
      " base_lines=" + std::to_string(out.base_line_count) +
      " lines=" + std::to_string(out.line_count) +
      " sequence_hash=" +
      advance21_detail::hex64(out.sequence_hash) +
      " correspondence="
      "detail_verify_nav_event_merge_one_to_one"
      " nav_event_merged_from_steps=true"
      " focus_chain_continuous=true"
      " event_key_class_bound=true"
      " refused_steps_unchanged=true"
      " missing_extra_duplicate_out_of_order_refused=true"
      " ai_policy_widened=false"
      " a3_online_authorized=false gui=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  return out;
}

// Inputs overload: build the advance45 verify from
// the same inputs (same width), then merge the
// navigation transitions with their events.
inline AiclDetailVerifyNavEventMerge
build_aicl_detail_verify_nav_event_merge(
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclDetailVerifyNavEventMergeConfig& cfg = {}) {
  const std::string prefix =
      "AICL_DETAIL_VERIFY_NAV_EVENT_MERGE_";
  auto refuse = [&prefix](const std::string& error) {
    AiclDetailVerifyNavEventMerge out;
    out.error = prefix + error;
    return out;
  };
  if (cfg.ai_policy_widened)
    return refuse(
        "AI_POLICY_WIDENED:detail verify nav event "
        "merge never widens AiPolicy (A3 "
        "unauthorized)");
  AiclEventTextDetailExpandVerifyConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.ai_policy_widened = cfg.ai_policy_widened;
  AiclEventTextDetailExpandVerify base;
  base =
      build_aicl_event_text_detail_expand_verify(inputs,
                                                 base_cfg);
  if (!base.ok()) return refuse("BASE_REFUSED:" + base.error);
  return cross_check_aicl_detail_verify_nav_event_merge(
      base, inputs, cfg);
}

// ============================ M11+ ==========================
// Advance45 console tail x hash-chain
// full-segment listing joined to the deterministic
// tail line: advance45 text verbatim, deterministic
// tail line, formal footer last.
struct ImportBatchHashChainFullDeterministicTailConfig {
  int width = 100;
  int formal_assets_present = 0;  // asserted 0
  bool toy_fixture_not_formal = true;
};

struct ImportBatchHashChainFullDeterministicTail {
  std::string error;  // "" when chain + tail held
  ImportBatchConsoleTailHashChainFull base;  // adv45
  std::vector<ImportBatchHashChainSegment> segments;
  std::string text;  // empty on refusal
  std::vector<std::string> segment_lines;  // 5, trimmed
  std::string deterministic_tail_line;  // trimmed
  std::string footer_line;  // trimmed, as rendered
  std::int64_t line_count = 0;
  std::int64_t base_line_count = 0;
  std::int64_t segment_count = 0;        // 5 on success
  std::int64_t segments_reverified = 0;  // 5 on success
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

// Full segment re-verification, listed-line /
// summary / footer cross-check and deterministic
// cross-check first, then the deterministic tail
// line. Any tampered segment, segment line,
// summary, footer, deterministic field or formal
// claim refuses by name, no text.
inline ImportBatchHashChainFullDeterministicTail
render_import_batch_hash_chain_full_deterministic_tail(
    const ImportBatchConsoleTailHashChainFull& base,
    const std::vector<ImportBatchHashChainSegment>& segments,
    const ImportBatchHashChainFullDeterministicTailConfig&
        cfg = {}) {
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchHashChainFullDeterministicTail out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    ImportBatchConsoleTailHashChainFull fresh_base;
    out.base = std::move(fresh_base);
    out.segments.clear();
    out.text.clear();
    out.segment_lines.clear();
    out.deterministic_tail_line.clear();
    out.footer_line.clear();
    out.line_count = 0;
    out.base_line_count = 0;
    out.segment_count = 0;
    out.segments_reverified = 0;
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
      "IMPORT_BATCH_HASH_CHAIN_FULL_DETERMINISTIC_TAIL_";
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
      base.segments_listed != 5 ||
      base.segments.size() != 5 || segments.size() != 5 ||
      base.segment_lines.size() != 5 ||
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
  // advance45 segments, recomputed hash, final.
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
                    "advance45 segment");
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
  // Advance45 tail: five segment lines, summary,
  // footer last, all crossed against the segments.
  const std::vector<std::string> base_lines =
      advance42_detail::split_fixed(base.text);
  if (base_lines.size() < 7)
    return refuse(prefix + "BASE_SHAPE:base_lines=" +
                  std::to_string(base_lines.size()) +
                  ":expected>=7");
  for (std::size_t i = 0; i < 5; ++i) {
    const std::string want_line =
        "hash_chain_segment index=" + std::to_string(i) +
        " " + segments[i].name +
        " prev_hash=" +
        advance21_detail::hex64(segments[i].prev_hash) +
        " hash=" +
        advance21_detail::hex64(segments[i].hash);
    if (base.segment_lines[i] != want_line ||
        advance42_detail::trim_right(
            base_lines[base_lines.size() - 7 + i]) !=
            want_line)
      return refuse(prefix + "SEGMENT_LINE_MISMATCH:index=" +
                    std::to_string(i) + ":expected=\"" +
                    want_line + "\":handed=\"" +
                    base.segment_lines[i] + "\"");
  }
  const std::string summary_line =
      "hash_chain_full segments=5 "
      "segments_reverified=5 segments_listed=5 "
      "formal_assets_present=0";
  if (advance42_detail::trim_right(
          base_lines[base_lines.size() - 2]) != summary_line)
    return refuse(prefix + "SUMMARY_LINE_MISMATCH:expected=\""
                           "hash_chain_full segments=5 "
                           "segments_reverified=5 "
                           "segments_listed=5 "
                           "formal_assets_present=0\"");
  if (advance42_detail::trim_right(base_lines.back()) !=
          base.footer_line ||
      base.footer_line !=
          "console_tail_hash_chain_full_footer "
          "toy_fixture_not_formal=true "
          "formal_assets_present=0")
    return refuse(prefix + "FOOTER_LINE_MISMATCH:expected_"
                           "formal_assets_present=0_last:"
                           "handed=\"" +
                  base.footer_line + "\"");
  // Deterministic fields crossed against the held
  // advance43 deterministic report.
  if (base.base.base.deterministic.deterministic_hash !=
          base.deterministic_hash ||
      base.base.base.deterministic
              .per_run_deterministic_hashes !=
          base.per_run_deterministic_hashes ||
      !base.base.base.deterministic.per_run_hashes_equal ||
      !base.base.base.deterministic.deterministic ||
      base.per_run_deterministic_hashes[0] !=
          base.per_run_deterministic_hashes[1] ||
      advance20_detail::fnv1a(
          base.base.base.deterministic
              .deterministic_text) !=
          base.deterministic_hash)
    return refuse(prefix + "DETERMINISTIC_DISAGREE:hash=" +
                  advance21_detail::hex64(
                      base.deterministic_hash) +
                  ":per_run_equal=" +
                  bool_name(base.per_run_hashes_equal));
  // Re-render the advance45 listing and compare
  // byte for byte.
  ImportBatchConsoleTailHashChainFullConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.formal_assets_present = cfg.formal_assets_present;
  base_cfg.toy_fixture_not_formal =
      cfg.toy_fixture_not_formal;
  ImportBatchConsoleTailHashChainFull expected;
  expected =
      render_import_batch_console_tail_hash_chain_full(
          base.base, segments, base_cfg);
  if (!expected.ok())
    return refuse(prefix + "BASE_RERENDER_REFUSED:" +
                  expected.error);
  if (base.text != expected.text ||
      base.hash != expected.hash ||
      base.footer_line != expected.footer_line ||
      base.segment_lines != expected.segment_lines ||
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
  const std::string deterministic_tail_line =
      "deterministic_tail hash=" +
      advance21_detail::hex64(base.deterministic_hash) +
      " per_run_equal=true formal_assets_present=0";
  const std::string footer_line =
      "hash_chain_full_deterministic_tail_footer "
      "toy_fixture_not_formal=true "
      "formal_assets_present=0";
  if (deterministic_tail_line.size() > width ||
      footer_line.size() > width)
    return refuse(prefix + "TEXT_LINE_TOO_WIDE:width=" +
                  std::to_string(cfg.width));
  std::string text = base.text;
  text += fit_width(deterministic_tail_line, width);
  text += '\n';
  text += fit_width(footer_line, width);
  text += '\n';

  out.base = base;
  out.segments = segments;
  out.text = text;
  out.segment_lines = base.segment_lines;
  out.deterministic_tail_line = deterministic_tail_line;
  out.footer_line = footer_line;
  out.base_line_count = base.line_count;
  out.line_count = base.line_count + 2;
  out.segment_count = 5;
  out.segments_reverified = 5;
  out.console_rows = 5;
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
      "IMPORT_BATCH_HASH_CHAIN_FULL_DETERMINISTIC_TAIL "
      "segments=5 segment_names=genesis_canonical,"
      "deterministic_report,stream_counts,terminal_table,"
      "verdict_footer segments_reverified=5 "
      "console_rows=5 width=" +
      std::to_string(cfg.width) +
      " base_lines=" + std::to_string(out.base_line_count) +
      " lines=" + std::to_string(out.line_count) +
      " chain_hash=" + advance21_detail::hex64(out.chain_hash) +
      " console_hash=" +
      advance21_detail::hex64(out.console_hash) +
      " deterministic_hash=" +
      advance21_detail::hex64(out.deterministic_hash) +
      " per_run_deterministic_hashes_equal=true"
      " deterministic_tail_line=\"" +
      deterministic_tail_line +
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

// Verify one handed-in text against the advance45
// listing + segments: re-render and compare byte
// for byte. A forged deterministic tail line,
// footer or any forged byte refuses by name, no
// text.
inline ImportBatchHashChainFullDeterministicTail
verify_import_batch_hash_chain_full_deterministic_tail_text(
    const ImportBatchConsoleTailHashChainFull& base,
    const std::vector<ImportBatchHashChainSegment>& segments,
    const std::string& handed_text,
    const ImportBatchHashChainFullDeterministicTailConfig&
        cfg = {}) {
  const std::string prefix =
      "IMPORT_BATCH_HASH_CHAIN_FULL_DETERMINISTIC_TAIL_";
  ImportBatchHashChainFullDeterministicTail expected;
  expected =
      render_import_batch_hash_chain_full_deterministic_tail(
          base, segments, cfg);
  if (!expected.ok()) return expected;
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchHashChainFullDeterministicTail out;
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
      expected.deterministic_tail_line)
    return refuse("DETERMINISTIC_TAIL_LINE_MISMATCH:"
                  "expected=\"" +
                  expected.deterministic_tail_line +
                  "\":handed=\"" +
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

// Reports overload: build the advance45 listing
// from the same workers={1,4} reports, then join
// the deterministic tail line. Any other worker
// set refuses by name with no text.
inline ImportBatchHashChainFullDeterministicTail
render_import_batch_hash_chain_full_deterministic_tail(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchHashChainFullDeterministicTailConfig&
        cfg = {}) {
  const std::string prefix =
      "IMPORT_BATCH_HASH_CHAIN_FULL_DETERMINISTIC_TAIL_";
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchHashChainFullDeterministicTail out;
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
  ImportBatchConsoleTailHashChainFullConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.formal_assets_present = cfg.formal_assets_present;
  base_cfg.toy_fixture_not_formal =
      cfg.toy_fixture_not_formal;
  ImportBatchConsoleTailHashChainFull base;
  base =
      render_import_batch_console_tail_hash_chain_full(
          reports, worker_counts, base_cfg);
  if (!base.ok()) return refuse("BASE_REFUSED:" + base.error);
  return render_import_batch_hash_chain_full_deterministic_tail(
      base, base.segments, cfg);
}

}  // namespace wf::milestone
