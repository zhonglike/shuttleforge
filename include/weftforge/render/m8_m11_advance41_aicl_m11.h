// Shuttleforge M8-M11 advance, forty-first cut,
// C group (2026-12-26, based on advance40).
// AICL + M11 wiring pieces only; M8/M9/M10 are
// not touched by this cut:
//
//  AICL+: advance40 navigation merge joined to
//      the detail-expansion verification --
//      cross_check_aicl_nav_merge_detail_expand_
//      verify() takes the advance40 event-text x
//      nav-sequence merge plus the advance38
//      nav-sequence x error-detail merge over the
//      same step inputs and cross-checks them
//      one-to-one: every nav step's expanded set
//      against that step's detail ids, expected
//      detail ids, detail inputs and the ERROR
//      DETAIL blocks rendered in the step's
//      merged text (missing / extra / duplicate /
//      out-of-order each refuse by name), the nav
//      tail line per step, counts and
//      sequence_hash, then both sides re-rendered
//      from the inputs and compared byte for
//      byte. Output text is the advance40 text
//      verbatim plus one detail-verify line per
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
//  M11+: advance40 deterministic tail joined to
//      the console verify rows in one merged
//      report -- render_import_batch_tail_
//      console_merged_report() takes the
//      advance40 chain-full deterministic tail
//      plus the advance32 hash-chain console,
//      re-renders both sides (tail from its
//      chain-full base + segments + deterministic
//      report, console from the five segments),
//      aligns the five console rows row-for-row
//      against the segments (name / prev_hash /
//      hash / OK) and the tail console_hash, then
//      appends the console text verbatim and a
//      formal_assets_present=0 footer as the
//      last line (toy fixture, not formal,
//      written out). Tampering any row, segment,
//      text, hash or footer refuses by name with
//      no text; the verify overload cross-checks
//      a handed-in text byte for byte. The
//      reports overload builds both sides from
//      the same workers={1,4} reports (the demo
//      produces them with the real std::thread
//      pool, twice, and asserts the merged text
//      and hash are identical across rounds,
//      DONE6/FAILED2, formal=0). Pure text over
//      caller reports; real GPU NOT_VERIFIED.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance40.h"

namespace wf::milestone {

// ============================ AICL+ =========================
// Advance40 navigation merge joined to the
// detail-expansion verification: nav expanded set
// <-> detail ids / inputs / ERROR DETAIL blocks
// one-to-one per step, detail-verify tail lines
// appended, a3 footer last.
struct AiclNavMergeDetailExpandVerifyConfig {
  int width = 100;
  bool ai_policy_widened = false;
};

struct AiclNavMergeDetailExpandVerify {
  std::string error;  // "" when nav and detail agree
  AiclEventTextNavMerge nav_merge;       // advance40
  AiclNavSequenceDetailMerge detail_merge;  // advance38
  std::int64_t step_count = 0;
  std::int64_t event_count = 0;
  std::int64_t detail_steps = 0;
  std::int64_t detail_blocks = 0;
  std::int64_t max_expanded = 0;
  std::int64_t key_steps = 0;
  std::int64_t refusal_steps = 0;
  std::int64_t focus_moves = 0;
  std::int64_t enter_toggles = 0;
  std::uint64_t sequence_hash = 0;
  // Advance40 text verbatim + one detail-verify
  // line per step + summary + a3 footer last,
  // every line exactly cfg.width. Empty on
  // refusal (no partial result).
  std::string text;
  std::int64_t line_count = 0;
  std::int64_t nav_merge_line_count = 0;
  std::int64_t detail_line_count = 0;  // advance38 lines
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

namespace advance41_detail {

// Classify `actual` against the expected ordered
// set: "" when identical, else a named kind --
// DUPLICATE / MISSING / EXTRA / OUT_OF_ORDER --
// with the offending id in `offender`.
inline std::string classify_id_set(
    const std::vector<std::string>& expected,
    const std::vector<std::string>& actual,
    std::string& offender) {
  std::set<std::string> seen;
  for (const std::string& id : actual) {
    if (!seen.insert(id).second) {
      offender = id;
      return "DUPLICATE";
    }
  }
  const std::set<std::string> want(expected.begin(),
                                   expected.end());
  for (const std::string& id : expected)
    if (!seen.count(id)) {
      offender = id;
      return "MISSING";
    }
  for (const std::string& id : actual)
    if (!want.count(id)) {
      offender = id;
      return "EXTRA";
    }
  if (actual != expected) {
    for (std::size_t i = 0; i < expected.size(); ++i)
      if (actual[i] != expected[i]) {
        offender = actual[i];
        break;
      }
    return "OUT_OF_ORDER";
  }
  return "";
}

inline std::string join_ids(
    const std::vector<std::string>& ids) {
  std::string s;
  for (const std::string& id : ids) {
    if (!s.empty()) s += ",";
    s += id;
  }
  return s.empty() ? std::string("none") : s;
}

// ERROR DETAIL block ids rendered in one step's
// merged text, in render order.
inline std::vector<std::string> detail_block_ids(
    const std::string& merged_text) {
  const std::string header = "  +-- ERROR DETAIL id=";
  std::vector<std::string> ids;
  std::size_t pos = 0;
  while (pos < merged_text.size()) {
    const std::size_t nl = merged_text.find('\n', pos);
    const std::string line = merged_text.substr(
        pos, nl == std::string::npos ? std::string::npos
                                     : nl - pos);
    if (line.rfind(header, 0) == 0) {
      const std::size_t begin = header.size();
      const std::size_t end = line.find(' ', begin);
      ids.push_back(line.substr(begin, end - begin));
    }
    if (nl == std::string::npos) break;
    pos = nl + 1;
  }
  return ids;
}

}  // namespace advance41_detail

// Cross-check one held advance40 nav merge against
// one held advance38 detail merge over the same
// step inputs. Any missing / extra / duplicate /
// out-of-order detail block, id or input, and any
// forged nav/detail text byte, refuses by name
// with no text and no lines.
inline AiclNavMergeDetailExpandVerify
cross_check_aicl_nav_merge_detail_expand_verify(
    const AiclEventTextNavMerge& nav_merge,
    const AiclNavSequenceDetailMerge& detail_merge,
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclNavMergeDetailExpandVerifyConfig& cfg = {}) {
  using namespace advance41_detail;
  using advance19_detail::fit_width;
  AiclNavMergeDetailExpandVerify out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.nav_merge = AiclEventTextNavMerge{};
    out.detail_merge = AiclNavSequenceDetailMerge{};
    out.step_count = 0;
    out.event_count = 0;
    out.detail_steps = 0;
    out.detail_blocks = 0;
    out.max_expanded = 0;
    out.key_steps = 0;
    out.refusal_steps = 0;
    out.focus_moves = 0;
    out.enter_toggles = 0;
    out.sequence_hash = 0;
    out.text.clear();
    out.line_count = 0;
    out.nav_merge_line_count = 0;
    out.detail_line_count = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "AICL_NAV_MERGE_DETAIL_EXPAND_VERIFY_";
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:nav merge detail "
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
  if (!nav_merge.ok())
    return refuse(prefix + "NAV_MERGE_REFUSED:" +
                  nav_merge.error);
  if (!detail_merge.ok())
    return refuse(prefix + "DETAIL_MERGE_REFUSED:" +
                  detail_merge.error);
  if (nav_merge.ai_policy_widened ||
      nav_merge.a3_online_authorized ||
      nav_merge.base.ai_policy_widened ||
      nav_merge.base.a3_online_authorized ||
      nav_merge.nav.ai_policy_widened ||
      nav_merge.nav.a3_online_authorized ||
      detail_merge.ai_policy_widened ||
      detail_merge.a3_online_authorized ||
      detail_merge.nav_sequence.ai_policy_widened ||
      detail_merge.nav_sequence.a3_online_authorized ||
      detail_merge.detail.ai_policy_widened ||
      detail_merge.detail.a3_online_authorized)
    return refuse(prefix + "POLICY_WIDENED:"
                           "ai_policy_widened/a3_online_"
                           "authorized must stay false");
  const std::int64_t steps =
      static_cast<std::int64_t>(inputs.size());
  if (steps < 2 || nav_merge.step_count != steps ||
      detail_merge.step_count != steps ||
      static_cast<std::int64_t>(
          nav_merge.nav.nav.steps.size()) != steps ||
      static_cast<std::int64_t>(
          detail_merge.detail.steps.size()) != steps ||
      nav_merge.event_count != detail_merge.event_count ||
      nav_merge.detail_steps != detail_merge.detail_steps ||
      nav_merge.detail_blocks !=
          detail_merge.detail_blocks ||
      nav_merge.max_expanded != detail_merge.max_expanded ||
      nav_merge.sequence_hash !=
          detail_merge.sequence_hash)
    return refuse(prefix + "COUNT_DISAGREE:inputs=" +
                  std::to_string(steps) +
                  ":nav_steps=" +
                  std::to_string(nav_merge.step_count) +
                  ":detail_steps_count=" +
                  std::to_string(detail_merge.step_count) +
                  ":detail_blocks=" +
                  std::to_string(nav_merge.detail_blocks) +
                  "/" +
                  std::to_string(detail_merge.detail_blocks) +
                  ":sequence_hash_equal=" +
                  advance20_detail::bool_name(
                      nav_merge.sequence_hash ==
                      detail_merge.sequence_hash));
  // The detail merge embedded in the advance40
  // event text must be this same detail merge.
  const AiclNavSequenceDetailMerge& embedded =
      nav_merge.base.detail_merge;
  if (embedded.text != detail_merge.text ||
      embedded.hash != detail_merge.hash ||
      embedded.detail_blocks != detail_merge.detail_blocks)
    return refuse(prefix + "DETAIL_EMBEDDED_DISAGREE:"
                           "embedded_hash=" +
                  advance21_detail::hex64(embedded.hash) +
                  ":detail_hash=" +
                  advance21_detail::hex64(detail_merge.hash));

  // Per-step one-to-one, named classification
  // first: nav expanded set <-> detail ids /
  // expected ids / detail inputs / rendered
  // ERROR DETAIL blocks.
  std::vector<std::string> tail;
  std::int64_t detail_steps = 0;
  std::int64_t detail_blocks = 0;
  std::int64_t max_expanded = 0;
  for (std::size_t i = 0; i < inputs.size(); ++i) {
    const AiclNavDetailMergedStepInput& in =
        inputs[i].merged;
    const AiclMarkerKeyboardNavStep& nav_step =
        nav_merge.nav.nav.steps[i];
    const AiclNavDetailMergedStep& detail_step =
        detail_merge.detail.steps[i];
    const std::string at = ":step=" + in.nav.label +
                           ":index=" + std::to_string(i) +
                           ":key=" + in.nav.key;
    if (nav_step.label != in.nav.label ||
        nav_step.key != in.nav.key ||
        detail_step.label != in.nav.label ||
        detail_step.key != in.nav.key ||
        detail_step.nav_step.label != in.nav.label ||
        detail_step.nav_step.expanded_ids !=
            nav_step.expanded_ids)
      return refuse(prefix + "NAV_DETAIL_STEP_DISAGREE" + at +
                    ":nav=" + nav_step.label + "/" +
                    nav_step.key +
                    ":detail=" + detail_step.label + "/" +
                    detail_step.key);
    const std::vector<std::string>& expanded =
        nav_step.expanded_ids;
    std::string offender;
    std::string kind =
        classify_id_set(expanded, detail_step.detail_ids,
                        offender);
    if (!kind.empty())
      return refuse(prefix + "DETAIL_BLOCK_" + kind + at +
                    ":id=" + offender +
                    ":detail_ids=" +
                    join_ids(detail_step.detail_ids) +
                    ":expanded=" + join_ids(expanded));
    kind = classify_id_set(expanded, in.expected_detail_ids,
                           offender);
    if (!kind.empty())
      return refuse(prefix + "EXPECTED_DETAIL_" + kind + at +
                    ":id=" + offender +
                    ":expected=" +
                    join_ids(in.expected_detail_ids) +
                    ":expanded=" + join_ids(expanded));
    std::vector<std::string> input_ids;
    for (const AiclPanelErrorDetailInput& d :
         in.detail_inputs)
      input_ids.push_back(d.row_id);
    // Detail inputs are a caller-supplied set
    // (insertion order in the real poll path), so
    // missing / extra / duplicate refuse but input
    // order alone does not; the rendered detail
    // blocks below are order-strict.
    kind = classify_id_set(expanded, input_ids, offender);
    if (kind == "OUT_OF_ORDER") kind.clear();
    if (!kind.empty())
      return refuse(prefix + "DETAIL_INPUT_" + kind + at +
                    ":id=" + offender +
                    ":inputs=" + join_ids(input_ids) +
                    ":expanded=" + join_ids(expanded));
    const std::vector<std::string> block_ids =
        detail_block_ids(detail_step.merged_text);
    kind = classify_id_set(expanded, block_ids, offender);
    if (!kind.empty())
      return refuse(prefix + "DETAIL_BLOCK_TEXT_" + kind +
                    at + ":id=" + offender +
                    ":blocks=" + join_ids(block_ids) +
                    ":expanded=" + join_ids(expanded));
    if (detail_step.detail.expanded_count !=
        static_cast<std::int64_t>(expanded.size()))
      return refuse(prefix + "DETAIL_COUNT_DISAGREE" + at +
                    ":expanded_count=" +
                    std::to_string(
                        detail_step.detail.expanded_count) +
                    ":expanded=" +
                    std::to_string(expanded.size()));
    // The advance40 nav tail line for this step
    // must carry the same expanded count.
    const std::string nav_tail =
        "nav i=" + std::to_string(i) + " " + nav_step.label +
        " key=" + nav_step.key + " focus=";
    const std::size_t at_tail =
        nav_merge.text.find(nav_tail);
    if (at_tail == std::string::npos ||
        nav_merge.text.find(
            " exp=" + std::to_string(expanded.size()) +
                " ref=",
            at_tail) == std::string::npos)
      return refuse(prefix + "NAV_TAIL_LINE_MISSING" + at +
                    ":expanded=" +
                    std::to_string(expanded.size()));
    if (!expanded.empty()) ++detail_steps;
    detail_blocks +=
        static_cast<std::int64_t>(expanded.size());
    if (static_cast<std::int64_t>(expanded.size()) >
        max_expanded)
      max_expanded =
          static_cast<std::int64_t>(expanded.size());
    tail.push_back(
        "detail_verify i=" + std::to_string(i) + " " +
        nav_step.label + " key=" + nav_step.key +
        " exp=" + std::to_string(expanded.size()) +
        " blocks=" + std::to_string(block_ids.size()) +
        " ids=" + join_ids(expanded));
  }
  if (detail_steps != nav_merge.detail_steps ||
      detail_blocks != nav_merge.detail_blocks ||
      max_expanded != nav_merge.max_expanded)
    return refuse(prefix + "DETAIL_TOTALS_DISAGREE:"
                           "detail_steps=" +
                  std::to_string(detail_steps) +
                  ":detail_blocks=" +
                  std::to_string(detail_blocks) +
                  ":max_expanded=" +
                  std::to_string(max_expanded) +
                  ":expected=" +
                  std::to_string(nav_merge.detail_steps) +
                  "/" +
                  std::to_string(nav_merge.detail_blocks) +
                  "/" +
                  std::to_string(nav_merge.max_expanded));

  // Re-render both sides from the inputs: a forged
  // nav-merge or detail-merge text/count/hash
  // refuses here, byte for byte.
  AiclEventTextNavMergeConfig nav_cfg;
  nav_cfg.width = cfg.width;
  nav_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclEventTextNavMerge expected_nav =
      build_aicl_event_text_nav_merge(inputs, nav_cfg);
  if (!expected_nav.ok())
    return refuse(prefix + "NAV_MERGE_RERENDER_REFUSED:" +
                  expected_nav.error);
  if (nav_merge.text != expected_nav.text ||
      nav_merge.hash != expected_nav.hash ||
      nav_merge.line_count != expected_nav.line_count)
    return refuse(prefix + "NAV_MERGE_TEXT_DISAGREE:"
                           "handed_bytes=" +
                  std::to_string(nav_merge.text.size()) +
                  ":expected_bytes=" +
                  std::to_string(expected_nav.text.size()) +
                  ":handed_hash=" +
                  advance21_detail::hex64(nav_merge.hash) +
                  ":expected_hash=" +
                  advance21_detail::hex64(expected_nav.hash));
  AiclNavSequenceDetailMergeConfig detail_cfg;
  detail_cfg.width = cfg.width;
  detail_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclNavSequenceDetailMerge expected_detail =
      build_aicl_nav_sequence_detail_merge(inputs,
                                           detail_cfg);
  if (!expected_detail.ok())
    return refuse(prefix + "DETAIL_MERGE_RERENDER_REFUSED:" +
                  expected_detail.error);
  if (detail_merge.text != expected_detail.text ||
      detail_merge.hash != expected_detail.hash ||
      detail_merge.line_count != expected_detail.line_count)
    return refuse(prefix + "DETAIL_MERGE_TEXT_DISAGREE:"
                           "handed_bytes=" +
                  std::to_string(detail_merge.text.size()) +
                  ":expected_bytes=" +
                  std::to_string(expected_detail.text.size()) +
                  ":handed_hash=" +
                  advance21_detail::hex64(detail_merge.hash) +
                  ":expected_hash=" +
                  advance21_detail::hex64(
                      expected_detail.hash));

  tail.push_back(
      "detail_expand_verify steps=" + std::to_string(steps) +
      " detail_steps=" + std::to_string(detail_steps) +
      " detail_blocks=" + std::to_string(detail_blocks) +
      " max_expanded=" + std::to_string(max_expanded));
  tail.push_back(
      "nav_merge_detail_expand_verify_one_to_one "
      "a3_online_authorized=false gui=false");
  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  std::string text = nav_merge.text;
  for (const std::string& line : tail) {
    if (line.size() > width)
      return refuse(prefix + "TEXT_LINE_TOO_WIDE:line=\"" +
                    line + "\":width=" +
                    std::to_string(cfg.width));
    text += fit_width(line, width);
    text += '\n';
  }

  out.nav_merge = nav_merge;
  out.detail_merge = detail_merge;
  out.step_count = steps;
  out.event_count = nav_merge.event_count;
  out.detail_steps = detail_steps;
  out.detail_blocks = detail_blocks;
  out.max_expanded = max_expanded;
  out.key_steps = nav_merge.key_steps;
  out.refusal_steps = nav_merge.refusal_steps;
  out.focus_moves = nav_merge.focus_moves;
  out.enter_toggles = nav_merge.enter_toggles;
  out.sequence_hash = nav_merge.sequence_hash;
  out.text = text;
  out.nav_merge_line_count = nav_merge.line_count;
  out.detail_line_count = detail_merge.line_count;
  out.line_count = nav_merge.line_count +
                   static_cast<std::int64_t>(tail.size());
  out.hash = advance20_detail::fnv1a(out.text);
  for (const std::string& line : nav_merge.lines)
    out.lines.push_back(line);
  for (const std::string& line : detail_merge.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "AICL_NAV_MERGE_DETAIL_EXPAND_VERIFY steps=" +
      std::to_string(out.step_count) +
      " events=" + std::to_string(out.event_count) +
      " detail_steps=" + std::to_string(out.detail_steps) +
      " detail_blocks=" + std::to_string(out.detail_blocks) +
      " max_expanded=" + std::to_string(out.max_expanded) +
      " key_steps=" + std::to_string(out.key_steps) +
      " refusal_steps=" + std::to_string(out.refusal_steps) +
      " focus_moves=" + std::to_string(out.focus_moves) +
      " enter_toggles=" + std::to_string(out.enter_toggles) +
      " width=" + std::to_string(cfg.width) +
      " nav_merge_lines=" +
      std::to_string(out.nav_merge_line_count) +
      " detail_lines=" + std::to_string(out.detail_line_count) +
      " lines=" + std::to_string(out.line_count) +
      " sequence_hash=" +
      advance21_detail::hex64(out.sequence_hash) +
      " correspondence="
      "nav_merge_detail_expand_verify_one_to_one"
      " missing_extra_duplicate_out_of_order_refused=true"
      " ai_policy_widened=false"
      " a3_online_authorized=false gui=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  return out;
}

// Inputs overload: build the advance40 nav merge
// and the advance38 detail merge from the same
// inputs (same width), then cross-check them.
inline AiclNavMergeDetailExpandVerify
build_aicl_nav_merge_detail_expand_verify(
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclNavMergeDetailExpandVerifyConfig& cfg = {}) {
  const std::string prefix =
      "AICL_NAV_MERGE_DETAIL_EXPAND_VERIFY_";
  auto refuse = [&prefix](const std::string& error) {
    AiclNavMergeDetailExpandVerify out;
    out.error = prefix + error;
    return out;
  };
  if (cfg.ai_policy_widened)
    return refuse(
        "AI_POLICY_WIDENED:nav merge detail expand "
        "verify never widens AiPolicy (A3 "
        "unauthorized)");
  AiclEventTextNavMergeConfig nav_cfg;
  nav_cfg.width = cfg.width;
  nav_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclEventTextNavMerge nav_merge =
      build_aicl_event_text_nav_merge(inputs, nav_cfg);
  if (!nav_merge.ok())
    return refuse("NAV_MERGE_REFUSED:" + nav_merge.error);
  AiclNavSequenceDetailMergeConfig detail_cfg;
  detail_cfg.width = cfg.width;
  detail_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclNavSequenceDetailMerge detail_merge =
      build_aicl_nav_sequence_detail_merge(inputs,
                                           detail_cfg);
  if (!detail_merge.ok())
    return refuse("DETAIL_MERGE_REFUSED:" +
                  detail_merge.error);
  return cross_check_aicl_nav_merge_detail_expand_verify(
      nav_merge, detail_merge, inputs, cfg);
}

// ============================ M11+ ==========================
// Advance40 deterministic tail joined to the
// console verify rows: tail text verbatim, console
// text verbatim, formal footer last.
struct ImportBatchTailConsoleMergedReportConfig {
  int width = 100;
  int formal_assets_present = 0;  // asserted 0
  bool toy_fixture_not_formal = true;
};

struct ImportBatchTailConsoleMergedReport {
  std::string error;  // "" when tail + console held
  ImportBatchChainFullDeterministicTail tail;  // advance40
  ImportBatchHashChainConsole console;         // advance32
  std::string text;  // empty on refusal
  std::string footer_line;  // trimmed, as rendered
  std::int64_t line_count = 0;
  std::int64_t tail_line_count = 0;
  std::int64_t console_line_count = 0;  // 8 on success
  std::int64_t segment_count = 0;       // 5 on success
  std::int64_t console_rows = 0;        // 5 on success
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

// Row-for-row alignment first, then the merge.
// Any tampered console row, segment, tail text,
// hash or formal claim refuses by name, no text.
inline ImportBatchTailConsoleMergedReport
render_import_batch_tail_console_merged_report(
    const ImportBatchChainFullDeterministicTail& tail,
    const ImportBatchHashChainConsole& console,
    const ImportBatchTailConsoleMergedReportConfig& cfg =
        {}) {
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchTailConsoleMergedReport out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.tail = ImportBatchChainFullDeterministicTail{};
    out.console = ImportBatchHashChainConsole{};
    out.text.clear();
    out.footer_line.clear();
    out.line_count = 0;
    out.tail_line_count = 0;
    out.console_line_count = 0;
    out.segment_count = 0;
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
      "IMPORT_BATCH_TAIL_CONSOLE_MERGED_REPORT_";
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
  if (!tail.ok())
    return refuse(prefix + "TAIL_REFUSED:" + tail.error);
  if (!console.ok())
    return refuse(prefix + "CONSOLE_REFUSED:" + console.error);
  if (tail.formal_assets_present != 0 ||
      !tail.toy_fixture_not_formal ||
      tail.segment_count != 5 || tail.segments.size() != 5 ||
      tail.chain_hash == 0 ||
      console.formal_assets_present != 0 ||
      console.segment_count != 5 ||
      console.rows.size() != 5 ||
      console.chain_hash != tail.chain_hash ||
      console.hash != tail.console_hash ||
      !tail.deterministic_verdict ||
      !tail.per_run_hashes_equal ||
      tail.per_run_deterministic_hashes.size() != 2 ||
      tail.per_run_deterministic_hashes[0] !=
          tail.per_run_deterministic_hashes[1])
    return refuse(prefix + "BASE_SHAPE:segments=" +
                  std::to_string(tail.segment_count) +
                  ":console_rows=" +
                  std::to_string(console.rows.size()) +
                  ":formal_assets_present=" +
                  std::to_string(tail.formal_assets_present) +
                  ":console_formal=" +
                  std::to_string(
                      console.formal_assets_present) +
                  ":chain_hash_equal=" +
                  bool_name(console.chain_hash ==
                            tail.chain_hash) +
                  ":console_hash_equal=" +
                  bool_name(console.hash ==
                            tail.console_hash) +
                  ":expected=5/5/0/0/true/true");
  // Re-render the console from the tail segments:
  // row-for-row alignment against the segments
  // first (named per row), then byte equality.
  ImportBatchHashChainConsoleConfig console_cfg;
  console_cfg.width = cfg.width;
  console_cfg.formal_assets_present =
      cfg.formal_assets_present;
  const ImportBatchHashChainConsole expected_console =
      render_import_batch_hash_chain_console(
          tail.segments, tail.chain_hash, console_cfg);
  if (!expected_console.ok())
    return refuse(prefix + "CONSOLE_RERENDER_REFUSED:" +
                  expected_console.error);
  for (std::size_t i = 0; i < 5; ++i) {
    const ImportBatchHashChainSegment& seg = tail.segments[i];
    const std::string& row = console.rows[i];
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
    if (row != expected_console.rows[i])
      return refuse(prefix + "CONSOLE_ROW_TEXT_DISAGREE:row=" +
                    std::to_string(i) + ":segment=" +
                    seg.name);
  }
  if (console.text != expected_console.text ||
      console.hash != expected_console.hash)
    return refuse(prefix + "CONSOLE_TEXT_DISAGREE:handed_"
                           "bytes=" +
                  std::to_string(console.text.size()) +
                  ":expected_bytes=" +
                  std::to_string(expected_console.text.size()) +
                  ":handed_hash=" +
                  advance21_detail::hex64(console.hash) +
                  ":expected_hash=" +
                  advance21_detail::hex64(
                      expected_console.hash));
  // Re-render the advance40 tail and compare byte
  // for byte.
  ImportBatchChainFullDeterministicTailConfig tail_cfg;
  tail_cfg.width = cfg.width;
  tail_cfg.formal_assets_present = cfg.formal_assets_present;
  tail_cfg.toy_fixture_not_formal =
      cfg.toy_fixture_not_formal;
  const ImportBatchChainFullDeterministicTail expected_tail =
      render_import_batch_chain_full_deterministic_tail(
          tail.base, tail.segments, tail.deterministic,
          tail_cfg);
  if (!expected_tail.ok())
    return refuse(prefix + "TAIL_RERENDER_REFUSED:" +
                  expected_tail.error);
  if (tail.text != expected_tail.text ||
      tail.hash != expected_tail.hash ||
      tail.footer_line != expected_tail.footer_line ||
      tail.line_count != expected_tail.line_count)
    return refuse(prefix + "TAIL_TEXT_DISAGREE:handed_"
                           "bytes=" +
                  std::to_string(tail.text.size()) +
                  ":expected_bytes=" +
                  std::to_string(expected_tail.text.size()) +
                  ":handed_hash=" +
                  advance21_detail::hex64(tail.hash) +
                  ":expected_hash=" +
                  advance21_detail::hex64(expected_tail.hash));

  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  const std::string footer_line =
      "tail_console_merged segments=5 "
      "console_rows=5 toy_fixture_not_formal=true "
      "formal_assets_present=0";
  if (footer_line.size() > width)
    return refuse(prefix + "TEXT_LINE_TOO_WIDE:line=\"" +
                  footer_line + "\":width=" +
                  std::to_string(cfg.width));
  std::string text = tail.text;
  text += console.text;
  text += fit_width(footer_line, width);
  text += '\n';

  out.tail = tail;
  out.console = console;
  out.text = text;
  out.footer_line = footer_line;
  out.tail_line_count = tail.line_count;
  out.console_line_count = 8;  // header+columns+5+footer
  out.line_count =
      tail.line_count + out.console_line_count + 1;
  out.segment_count = 5;
  out.console_rows = 5;
  out.chain_hash = tail.chain_hash;
  out.deterministic_hash = tail.deterministic_hash;
  out.report_hash = tail.report_hash;
  out.merged_hash = tail.merged_hash;
  out.console_hash = console.hash;
  out.per_run_deterministic_hashes =
      tail.per_run_deterministic_hashes;
  out.deterministic_verdict = tail.deterministic_verdict;
  out.per_run_hashes_equal = tail.per_run_hashes_equal;
  out.hash = advance20_detail::fnv1a(out.text);
  for (const std::string& line : tail.lines)
    out.lines.push_back(line);
  for (const std::string& line : console.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "IMPORT_BATCH_TAIL_CONSOLE_MERGED_REPORT segments=5"
      " segment_names=genesis_canonical,"
      "deterministic_report,stream_counts,terminal_table,"
      "verdict_footer console_rows=5"
      " console_rows_aligned=true width=" +
      std::to_string(cfg.width) +
      " tail_lines=" + std::to_string(out.tail_line_count) +
      " console_lines=" +
      std::to_string(out.console_line_count) +
      " lines=" + std::to_string(out.line_count) +
      " chain_hash=" + advance21_detail::hex64(out.chain_hash) +
      " deterministic_hash=" +
      advance21_detail::hex64(out.deterministic_hash) +
      " report_hash=" + advance21_detail::hex64(out.report_hash) +
      " merged_hash=" + advance21_detail::hex64(out.merged_hash) +
      " console_hash=" +
      advance21_detail::hex64(out.console_hash) +
      " per_run_deterministic_hashes_equal=true"
      " footer_line=\"" +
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

// Verify one handed-in text against the advance40
// tail + console: re-render and compare byte for
// byte. A forged console row or footer refuses by
// name, no text.
inline ImportBatchTailConsoleMergedReport
verify_import_batch_tail_console_merged_report_text(
    const ImportBatchChainFullDeterministicTail& tail,
    const ImportBatchHashChainConsole& console,
    const std::string& handed_text,
    const ImportBatchTailConsoleMergedReportConfig& cfg =
        {}) {
  const std::string prefix =
      "IMPORT_BATCH_TAIL_CONSOLE_MERGED_REPORT_";
  ImportBatchTailConsoleMergedReport expected =
      render_import_batch_tail_console_merged_report(
          tail, console, cfg);
  if (!expected.ok()) return expected;
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchTailConsoleMergedReport out;
    out.error = prefix + error;
    return out;
  };
  if (handed_text.empty())
    return refuse("TEXT_EMPTY:handed text is empty");
  const std::vector<std::string> handed_lines =
      advance26_detail::split_fixed_lines(handed_text);
  auto trim_right = [](std::string s) {
    while (!s.empty() && s.back() == ' ') s.pop_back();
    return s;
  };
  if (handed_lines.empty() ||
      trim_right(handed_lines.back()) != expected.footer_line)
    return refuse("FOOTER_LINE_MISMATCH:expected=\"" +
                  expected.footer_line +
                  "\":handed_last_line=\"" +
                  (handed_lines.empty()
                       ? std::string()
                       : trim_right(handed_lines.back())) +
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

// Reports overload: build the advance40 tail and
// the console from the same workers={1,4}
// reports. Any other worker set refuses by name
// with no text.
inline ImportBatchTailConsoleMergedReport
render_import_batch_tail_console_merged_report(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchTailConsoleMergedReportConfig& cfg =
        {}) {
  const std::string prefix =
      "IMPORT_BATCH_TAIL_CONSOLE_MERGED_REPORT_";
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchTailConsoleMergedReport out;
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
  ImportBatchChainFullDeterministicTailConfig tail_cfg;
  tail_cfg.width = cfg.width;
  tail_cfg.formal_assets_present = cfg.formal_assets_present;
  tail_cfg.toy_fixture_not_formal =
      cfg.toy_fixture_not_formal;
  const ImportBatchChainFullDeterministicTail tail =
      render_import_batch_chain_full_deterministic_tail(
          reports, worker_counts, tail_cfg);
  if (!tail.ok())
    return refuse("TAIL_REFUSED:" + tail.error);
  ImportBatchHashChainConsoleConfig console_cfg;
  console_cfg.width = cfg.width;
  console_cfg.formal_assets_present =
      cfg.formal_assets_present;
  const ImportBatchHashChainConsole console =
      render_import_batch_hash_chain_console(
          tail.segments, tail.chain_hash, console_cfg);
  if (!console.ok())
    return refuse("CONSOLE_REFUSED:" + console.error);
  return render_import_batch_tail_console_merged_report(
      tail, console, cfg);
}

}  // namespace wf::milestone
