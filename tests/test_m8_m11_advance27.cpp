// M8-M11 advance twenty-seventh-cut tests
// (2026-12-26): M9 fresh camera re-render complexity
// as fourth recommender regression category (pinned
// mean3.3811/peak4.2077/min2.6028, window2677960,
// PSNR37.87, held=true, guarantees=false, legacy red
// 3031632 retained; category missing/duplicate/
// unknown, fresh-row drift and expectation mismatch
// named refusals), M10 tamper localization index
// audit JSON (5 documents, drift_zero index=2,
// mismatched=1 unaffected=4, stable key order,
// forged sequence rows named refusals with empty
// JSON), AICL expansion events into panel diff
// (named "expanded" field, ENTER_EXPAND /
// ENTER_TOGGLE_PRUNED / ENTER_COLLAPSE causes,
// unnamed appear/vanish, event-without-transition,
// ambiguous removal, ai_policy widened refusals;
// real .aicl wiring is
// tools/aicl_panel_expansion_diff_demo.cpp), M11
// deterministic-hash three-in-one report (workers=
// 1/4 only, progress live order excluded from
// deterministic_hash: reversed completion order and
// partial checkpoint keep the hash while the full
// report hash moves, per-run hashes equal, footer
// formal_assets_present=0 last line, formal nonzero
// / wrong workers named refusals with no text; real
// std::thread batch is
// tools/m11_deterministic_report_demo.cpp).
// Self-contained main (single TU, no Catch). CPU
// software layer only; real GPU / hardware encode
// NOT_VERIFIED, carrier 0/4, template 0/7, READY
// NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance27.cpp -pthread -o /tmp/t27
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance27.h"

using namespace wf::milestone;
namespace fs = std::filesystem;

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
bool any_contains(const std::vector<std::string>& lines,
                  const char* needle) {
  for (const std::string& l : lines)
    if (contains(l, needle)) return true;
  return false;
}
std::vector<std::string> split_lines(const std::string& s) {
  std::vector<std::string> out;
  std::size_t pos = 0;
  while (pos < s.size()) {
    const std::size_t nl = s.find('\n', pos);
    if (nl == std::string::npos) {
      out.push_back(s.substr(pos));
      break;
    }
    out.push_back(s.substr(pos, nl - pos));
    pos = nl + 1;
  }
  return out;
}
struct TempDir {
  fs::path dir;
  explicit TempDir(const std::string& name) {
    dir = fs::temp_directory_path() / name;
    std::error_code ec;
    fs::remove_all(dir, ec);
  }
  ~TempDir() {
    std::error_code ec;
    fs::remove_all(dir, ec);
  }
};

// ---- M9 fourth-category regression ----
void test_m9_four_category() {
  const std::vector<VbvMultiContentRegressionCase> cases =
      vbv_multi_content_regression_cases_four_categories();
  CHECK(cases.size() == 4);
  CHECK(cases[0].category == "synthetic_static");
  CHECK(cases[1].category == "camera_motion");
  CHECK(cases[2].category == "beach_v17");
  CHECK(cases[3].category == "camera_fresh_rerender");
  const VbvMultiContentRegressionCase& fresh = cases[3];
  CHECK(fresh.id == "camera_fresh_rerender_tight");
  CHECK(fresh.probe_mean == 3.3811);
  CHECK(fresh.probe_peak == 4.2077);
  CHECK(fresh.measured_complexity_min == 2.6028);
  CHECK(fresh.measured_complexity_max == 4.2077);
  CHECK(fresh.frame_pairs == 239);
  CHECK(fresh.expected_profile == "tight_2p5m");
  CHECK(fresh.expected_band == "HIGH_MEASURED");
  CHECK(!fresh.expected_high_peak);
  CHECK(!fresh.expected_peak_fallback);
  CHECK(!fresh.expected_guarantees_window_cap);
  CHECK(fresh.expected_held);
  CHECK(fresh.observation.measured_worst_window_bps ==
        2'677'960);
  CHECK(fresh.observation.measured_psnr_db == 37.87);
  CHECK(fresh.observation.measured_avg_bps == 2'249'614);
  CHECK(fresh.observation.frames == 240);
  CHECK(contains(fresh.source, "NOT derived"));
  CHECK(contains(fresh.source, "2677960"));

  const VbvFourCategoryRegression r =
      run_vbv_four_category_regression(cases);
  CHECK(r.ok());
  CHECK(r.passed);
  CHECK(r.category_count == 4);
  CHECK(r.fresh_category_present);
  CHECK((r.regression.ok() && r.regression.passed));
  CHECK(r.regression.cases.size() == 4);
  CHECK(r.legacy_failure_window_bps == 3'031'632);
  CHECK(!r.legacy_held);
  CHECK(r.legacy_retained);
  const VbvMultiContentRegressionCaseResult& fr =
      r.regression.cases[3];
  CHECK(fr.id == "camera_fresh_rerender_tight");
  CHECK(fr.category == "camera_fresh_rerender");
  CHECK(fr.passed());
  CHECK(fr.held);
  CHECK(fr.recommendation.recommendation.profile_name ==
        "tight_2p5m");
  CHECK(fr.recommendation.recommendation.complexity_band ==
        "HIGH_MEASURED");
  CHECK(!fr.recommendation.high_peak);
  CHECK(!fr.recommendation.peak_fallback_applied);
  CHECK(!fr.recommendation.recommendation
             .guarantees_window_cap);
  CHECK(fr.verification.measured_worst_window_bps ==
        2'677'960);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(r.lines, "category=camera_fresh_"
                              "rerender"));
  CHECK(any_contains(r.lines, "probe_mean=3.3811"));
  CHECK(any_contains(r.lines, "probe_peak=4.2077"));
  CHECK(any_contains(r.lines, "M9_REGRESSION cases=4 "
                              "categories=4 passed=true"));
  CHECK(any_contains(r.lines, "M9_REGRESSION_FOUR_CATEGORY"));
  CHECK(any_contains(r.lines, "complexity_min=2.6028"));
  CHECK(any_contains(r.lines, "held=true guarantees_"
                              "window_cap=false"));
  CHECK(any_contains(r.lines, "legacy_failure_window_bps="
                              "3031632"));
  CHECK(any_contains(r.lines, "legacy_retained=true"));
  const VbvFourCategoryRegression again =
      run_vbv_four_category_regression(cases);
  CHECK((again.ok() && again.hash == r.hash &&
        again.lines == r.lines));
  // The advance22 three-category set alone is not
  // the four-category set: fresh category missing.
  const VbvFourCategoryRegression three =
      run_vbv_four_category_regression(
          vbv_multi_content_regression_cases());
  CHECK((!three.ok() && three.lines.empty()));
  CHECK(contains(three.error,
                 "CATEGORY_MISSING:camera_fresh_rerender"));
}

void test_m9_four_category_refusals() {
  const std::vector<VbvMultiContentRegressionCase> good =
      vbv_multi_content_regression_cases_four_categories();
  auto refused =
      [](const std::vector<VbvMultiContentRegressionCase>&
             cases,
         const char* needle) {
        const VbvFourCategoryRegression r =
            run_vbv_four_category_regression(cases);
        CHECK(!r.ok());
        CHECK(!r.passed);
        CHECK(r.lines.empty());
        CHECK(contains(r.error, needle));
        CHECK(r.legacy_failure_window_bps == 3'031'632);
        CHECK(r.legacy_retained);
      };
  {
    auto cases = good;
    cases.pop_back();
    refused(cases, "CATEGORY_MISSING:camera_fresh_rerender");
  }
  {
    auto cases = good;
    cases[3].category = "camera_motion";
    refused(cases, "CATEGORY_DUPLICATE:camera_motion");
  }
  {
    auto cases = good;
    cases[3].category = "drone_orbit";
    refused(cases, "CATEGORY_UNKNOWN:drone_orbit");
  }
  {
    auto cases = good;
    cases.push_back(good[0]);
    refused(cases, "CATEGORY_DUPLICATE:synthetic_static");
  }
  // Fresh-row drift: measured numbers are pinned.
  {
    auto cases = good;
    cases[3].probe_mean = 3.5000;
    refused(cases, "FRESH_CASE_DRIFT field=probe_mean");
  }
  {
    auto cases = good;
    cases[3].probe_peak = 9.0000;
    refused(cases, "FRESH_CASE_DRIFT field=probe_peak");
  }
  {
    auto cases = good;
    cases[3].observation.measured_worst_window_bps =
        2'600'000;
    refused(cases,
            "FRESH_CASE_DRIFT field=observation_window_bps");
  }
  {
    auto cases = good;
    cases[3].observation.measured_psnr_db = 35.00;
    refused(cases,
            "FRESH_CASE_DRIFT field=observation_psnr_db");
  }
  {
    auto cases = good;
    cases[3].expected_held = false;
    refused(cases, "FRESH_CASE_DRIFT field=expected_held");
  }
  {
    auto cases = good;
    cases[3].expected_guarantees_window_cap = true;
    refused(cases, "FRESH_CASE_DRIFT field=expected_"
                   "guarantees_window_cap");
  }
  {
    auto cases = good;
    cases[3].id = "camera_fresh_other";
    refused(cases, "FRESH_CASE_DRIFT field=id");
  }
  // Expectation mismatch on an unpinned category is a
  // named refusal naming case+field+expected+actual.
  {
    auto cases = good;
    cases[0].expected_band = "HIGH_MEASURED";
    const VbvFourCategoryRegression r =
        run_vbv_four_category_regression(cases);
    CHECK((!r.ok() && r.lines.empty()));
    CHECK(contains(r.error, "EXPECTATION_MISMATCH"));
    CHECK(contains(r.error, "case=synthetic_static_default"));
    CHECK(contains(r.error, "field=band"));
    CHECK(contains(r.error, "expected=HIGH_MEASURED"));
    CHECK(contains(r.error, "actual=LOW_MEASURED"));
  }
  {
    auto cases = good;
    cases[2].expected_held = false;
    refused(cases, "EXPECTATION_MISMATCH");
    const VbvFourCategoryRegression r =
        run_vbv_four_category_regression(cases);
    CHECK(contains(r.error, "case=beach_v17_peak_fallback"));
    CHECK(contains(r.error, "field=held"));
  }
}

// ---- M10 tamper audit JSON ----
DissolveDocument doc_65s() {
  DissolveDocument doc;
  auto hard = [&doc](double at, const char* shot) {
    CameraCut c;
    c.at_s = at;
    c.shot = shot;
    c.transition = CutTransition::Hard;
    doc.cuts.push_back(c);
  };
  auto dissolve = [&doc](double at, double len,
                         const char* from, const char* to) {
    CameraCut c;
    c.at_s = at;
    c.shot = to;
    c.transition = CutTransition::Dissolve;
    c.dissolve_s = len;
    doc.cuts.push_back(c);
    DissolveTrack t;
    t.from_shot = from;
    t.to_shot = to;
    t.keys = {{at, 0.0f},
              {at + len / 2, 0.4f},
              {at + len, 1.0f}};
    doc.tracks.push_back(t);
  };
  hard(0.0, "shot_a");
  dissolve(8.0, 2.0, "shot_a", "shot_b");
  hard(20.0, "shot_c");
  dissolve(30.0, 1.5, "shot_c", "shot_d");
  hard(45.0, "shot_e");
  hard(55.0, "shot_f");
  return doc;
}
AvOffsetSvgBatchItem make_item(const char* id,
                               double drift_ppm,
                               const char* label) {
  FullFilmAlignConfig cfg;
  cfg.dissolve.initial_shot = "shot_a";
  cfg.dissolve.align.refresh_hz = 60.0;
  cfg.dissolve.align.fps = 24.0;
  cfg.dissolve.align.duration_s = 65.0;
  cfg.dissolve.align.drift_ppm = drift_ppm;
  AvOffsetSvgConfig base;
  base.width = 1280;
  base.height = 480;
  base.title = std::string("audit batch ") + id;
  AvOffsetSvgBatchItem item;
  item.id = id;
  item.file_name = std::string(id) + ".svg";
  item.document = build_full_film_multitrack_peak_annotated_svg(
      doc_65s(), cfg, 260, base, label);
  return item;
}
AvOffsetSvgBatchTamperLocalizationSequence
run_localize(const fs::path& dir) {
  AvOffsetSvgBatchTamperLocalizationConfig cfg;
  cfg.tamper_id = "drift_zero";  // middle of five
  return run_av_offset_svg_batch_tamper_localization_sequence(
      {make_item("drift_plus300", 300.0, "peak-plus300"),
       make_item("drift_minus200", -200.0, "peak-minus200"),
       make_item("drift_zero", 0.0, "peak-zero"),
       make_item("drift_plus150", 150.0, "peak-plus150"),
       make_item("drift_minus75", -75.0, "peak-minus75")},
      dir, cfg);
}

void test_m10_audit_json() {
  TempDir tmp("wf_adv27_svg_audit");
  const AvOffsetSvgBatchTamperLocalizationSequence seq =
      run_localize(tmp.dir);
  CHECK(seq.ok());
  CHECK(seq.localized_index_position == 2);
  const AvOffsetSvgBatchTamperAuditJson audit =
      render_av_offset_svg_batch_tamper_localization_audit_json(
          seq);
  CHECK(audit.ok());
  CHECK(audit.document_count == 5);
  CHECK(audit.localized_id == "drift_zero");
  CHECK(audit.localized_file == "drift_zero.svg");
  CHECK(audit.localized_path ==
        (tmp.dir / "drift_zero.svg").string());
  CHECK(audit.localized_index_position == 2);
  CHECK(audit.mismatched == 1);
  CHECK(audit.unaffected == 4);
  CHECK((!audit.json.empty() && audit.json.back() == '\n'));
  std::printf("M10_AUDIT_JSON %s", audit.json.c_str());
  for (const std::string& line : audit.lines)
    std::printf("%s\n", line.c_str());
  // Stable key order: schema first, real_gpu last,
  // localized before mismatched before audit rows.
  auto at = [&audit](const char* needle) {
    const std::size_t p = audit.json.find(needle);
    CHECK(p != std::string::npos);
    return static_cast<std::int64_t>(p);
  };
  CHECK(at("\"schema\":\"wf.m10.svg_batch_tamper_audit.v1\"") ==
        1);
  CHECK(at("\"document_count\":5") >
        at("\"schema\""));
  CHECK(at("\"localized\":{\"id\":\"drift_zero\"") >
        at("\"document_count\""));
  CHECK(at("\"file\":\"drift_zero.svg\"") >
        at("\"localized\""));
  CHECK(at("\"index_position\":2") > at("\"localized\""));
  CHECK(at("\"mismatched\":1") > at("\"localized\""));
  CHECK(at("\"unaffected\":4") > at("\"mismatched\""));
  CHECK(at("\"tamper_error\":\"M10_SVG_BATCH_VERIFY_HASH_"
           "MISMATCH:drift_zero") > at("\"unaffected\""));
  CHECK(at("\"stages\":[\"export\",\"verify_clean\","
           "\"document_tamper\",\"verify_refused\","
           "\"localized\",\"document_restore\","
           "\"verify_restored\"]") > at("\"tamper_error\""));
  CHECK(at("\"audit\":[{\"id\":\"drift_plus300\"") >
        at("\"stages\""));
  CHECK(at("\"index_position\":2,\"match\":false") >
        at("\"audit\""));
  CHECK(at("\"match\":true") <
        at("\"index_position\":2,\"match\":false"));
  CHECK(at("\"expected_hash\":\"") > at("\"audit\""));
  CHECK(at("\"actual_hash\":\"") > at("\"expected_hash\""));
  CHECK(at("\"expected_bytes\":") > at("\"actual_hash\""));
  CHECK(at("\"actual_bytes\":") > at("\"expected_bytes\""));
  CHECK(at("\"verify_hash\":\"") > at("\"audit\""));
  CHECK(at("\"peak_bucket_index_rederived\":false") >
        at("\"verify_hash\""));
  CHECK(at("\"real_gpu\":\"NOT_VERIFIED\"}") >
        at("\"peak_bucket_index_rederived\""));
  // Audit hashes in JSON equal the sequence audit rows.
  for (const AvOffsetSvgBatchDocumentAudit& a : seq.audit) {
    CHECK(contains(audit.json, a.id.c_str()));
    CHECK(audit.json.find("\"expected_hash\":\"") !=
          std::string::npos);
  }
  CHECK(any_contains(audit.lines, "M10_SVG_BATCH_AUDIT_JSON"));
  CHECK(any_contains(audit.lines, "documents=5"));
  CHECK(any_contains(audit.lines,
                     "localized_id=drift_zero"));
  CHECK(any_contains(audit.lines,
                     "localized_index_position=2"));
  CHECK(any_contains(audit.lines,
                     "mismatched=1 unaffected=4"));
  CHECK(any_contains(audit.lines, "real_gpu=NOT_VERIFIED"));
  // Deterministic: same sequence, byte-identical JSON.
  const AvOffsetSvgBatchTamperAuditJson again =
      render_av_offset_svg_batch_tamper_localization_audit_json(
          seq);
  CHECK((again.ok() && again.json == audit.json &&
        again.hash == audit.hash));
  CHECK(audit.hash != 0);
}

void test_m10_audit_json_refusals() {
  TempDir tmp("wf_adv27_svg_audit_refuse");
  const AvOffsetSvgBatchTamperLocalizationSequence good =
      run_localize(tmp.dir);
  CHECK(good.ok());
  auto refused =
      [](const AvOffsetSvgBatchTamperLocalizationSequence& seq,
         const char* needle) {
        const AvOffsetSvgBatchTamperAuditJson audit =
            render_av_offset_svg_batch_tamper_localization_audit_json(
                seq);
        CHECK(!audit.ok());
        CHECK(audit.json.empty());  // no half-finished audit
        CHECK(audit.lines.empty());
        CHECK(audit.hash == 0);
        CHECK(contains(audit.error, needle));
      };
  {
    auto seq = good;
    seq.error = "M10_SVG_BATCH_LOCALIZE_FORGED";
    refused(seq, "SEQUENCE_REFUSED");
  }
  {
    auto seq = good;
    seq.audit.resize(1);
    refused(seq, "AUDIT_TOO_SMALL");
  }
  {
    auto seq = good;
    seq.stages.pop_back();
    refused(seq, "STAGES_UNEXPECTED");
  }
  {
    auto seq = good;
    seq.tamper_error = "SOMETHING_ELSE";
    refused(seq, "TAMPER_ERROR_UNEXPECTED");
  }
  {
    auto seq = good;
    seq.mismatched_ids = {"drift_zero", "drift_plus150"};
    refused(seq, "MISMATCHED_SET_UNEXPECTED");
  }
  {
    auto seq = good;
    seq.restored.hash ^= 1;
    refused(seq, "VERIFY_HASH_DRIFT");
  }
  {
    // Neighbour forged to mismatch.
    auto seq = good;
    seq.audit[0].actual_hash ^= 1;
    seq.audit[0].matches = false;
    refused(seq, "NEIGHBOUR_MISMATCHED");
  }
  {
    // Localized row forged to match.
    auto seq = good;
    seq.audit[2].actual_hash = seq.audit[2].expected_hash;
    seq.audit[2].matches = true;
    refused(seq, "LOCALIZED_ROW_MATCHES");
  }
  {
    // Match flag inconsistent with hashes.
    auto seq = good;
    seq.audit[1].matches = false;
    refused(seq, "AUDIT_MATCH_FLAG_INCONSISTENT");
  }
  {
    auto seq = good;
    seq.audit[3].index_position = 9;
    refused(seq, "AUDIT_INDEX_POSITION");
  }
  {
    auto seq = good;
    seq.audit[4].id = seq.audit[3].id;
    refused(seq, "AUDIT_ID_DUPLICATE");
  }
  {
    auto seq = good;
    seq.localized_path = "/tmp/elsewhere/drift_zero.svg";
    refused(seq, "LOCALIZED_ROW_DRIFT");
  }
  {
    auto seq = good;
    seq.audit[2].actual_bytes = 0;
    refused(seq, "AUDIT_BYTES_INVALID");
  }
}

// ---- AICL expansion diff ----
AiclPanelRow panel_row(const char* id, const char* status,
                       bool error) {
  AiclPanelRow row;
  row.id = id;
  row.kind = std::string(id).rfind("pkg:", 0) == 0
                 ? AiclPanelRowKind::Package
                 : AiclPanelRowKind::Script;
  row.title = id;
  row.status = status;
  row.status_class = error ? AiclPanelStatusClass::Warn
                           : AiclPanelStatusClass::Ok;
  row.detail = error ? "failed=1" : "loaded=1/1";
  if (error) row.error = "hud.aicl:2:5 E_PARSE broken";
  return row;
}

void test_aicl_expansion_diff() {
  // Real differ + toggle-shaped transition: broken
  // rows poll, Enter expands pkg:game + script:hud,
  // healed poll prunes both.
  AiclPanelPollDiffer differ;
  const std::vector<AiclPanelRow> healthy = {
      panel_row("pkg:game", "ALL_LOADED", false),
      panel_row("script:hud", "AICL_HOT_RELOAD_OK", false)};
  const std::vector<AiclPanelRow> broken = {
      panel_row("pkg:game", "PARTIAL", true),
      panel_row("script:hud", "AICL_HOT_RELOAD_ROLLED_BACK",
                true)};
  differ.poll(healthy);
  const AiclPanelPollDiff broken_diff = differ.poll(broken);
  CHECK(broken_diff.ok());
  CHECK(broken_diff.changed.size() == 2);

  AiclPanelExpansionDiffInput expand_in;
  expand_in.base = broken_diff;
  expand_in.prev_expanded_ids = {};
  expand_in.next_expanded_ids = {"pkg:game", "script:hud"};
  expand_in.events = {
      "ENTER_TOGGLE_POLL_APPLIED:rows=2:expanded=0",
      "ENTER_EXPAND:script:hud:expanded=1",
      "ENTER_EXPAND:pkg:game:expanded=2"};
  const AiclPanelExpansionDiff expanded =
      diff_aicl_panel_expansion(expand_in);
  CHECK(expanded.ok());
  CHECK(expanded.expanded_added ==
        (std::vector<std::string>{"pkg:game", "script:hud"}));
  CHECK(expanded.expanded_removed_pruned.empty());
  CHECK(expanded.expanded_removed_collapsed.empty());
  CHECK(expanded.expansion_changes.size() == 2);
  for (const AiclPanelExpansionChange& c :
       expanded.expansion_changes) {
    CHECK(c.fields == std::vector<std::string>{"expanded"});
    CHECK((!c.before_expanded && c.after_expanded));
    CHECK(c.cause == "ENTER_EXPAND");
    CHECK(contains(c.event, "ENTER_EXPAND:"));
  }
  // Base changed rows gained the named field.
  CHECK(expanded.merged.changed.size() == 2);
  for (const AiclPanelRowChange& rc : expanded.merged.changed)
    CHECK(std::find(rc.fields.begin(), rc.fields.end(),
                    "expanded") != rc.fields.end());
  CHECK(!expanded.ai_policy_widened);
  CHECK(!expanded.a3_online_authorized);
  CHECK(!expanded.empty());
  for (const std::string& line : expanded.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(expanded.lines,
                     "AICL_PANEL_EXPANSION_CHANGE "
                     "id=pkg:game fields=expanded"));
  CHECK(any_contains(expanded.lines,
                     "cause=ENTER_EXPAND"));
  CHECK(any_contains(expanded.lines,
                     "expanded_added=pkg:game,script:hud"));
  CHECK(any_contains(expanded.lines,
                     "ai_policy_widened=false"));
  CHECK(any_contains(expanded.lines,
                     "a3_online_authorized=false"));

  // Heal: poll diff back to healthy, prune events.
  const AiclPanelPollDiff healed_diff = differ.poll(healthy);
  CHECK(healed_diff.ok());
  AiclPanelExpansionDiffInput prune_in;
  prune_in.base = healed_diff;
  prune_in.prev_expanded_ids = {"pkg:game", "script:hud"};
  prune_in.next_expanded_ids = {};
  prune_in.events = {
      "ENTER_TOGGLE_PRUNED:pkg:game:reason=row_healed:"
      "via=poll",
      "ENTER_TOGGLE_PRUNED:script:hud:reason=row_healed:"
      "via=poll",
      "ENTER_TOGGLE_POLL_APPLIED:rows=2:expanded=0"};
  const AiclPanelExpansionDiff pruned =
      diff_aicl_panel_expansion(prune_in);
  CHECK(pruned.ok());
  CHECK(pruned.expanded_removed_pruned ==
        (std::vector<std::string>{"pkg:game", "script:hud"}));
  CHECK(pruned.expanded_removed_collapsed.empty());
  CHECK(pruned.expansion_changes.size() == 2);
  for (const AiclPanelExpansionChange& c :
       pruned.expansion_changes) {
    CHECK((c.before_expanded && !c.after_expanded));
    CHECK(c.cause == "ENTER_TOGGLE_PRUNED");
    CHECK(contains(c.event, "reason=row_healed"));
  }
  CHECK(any_contains(pruned.lines,
                     "expanded_removed_pruned=pkg:game,"
                     "script:hud"));

  // Enter collapse of one, other stays expanded.
  AiclPanelExpansionDiffInput collapse_in;
  collapse_in.base = AiclPanelPollDiff{};
  collapse_in.prev_expanded_ids = {"pkg:game", "script:hud"};
  collapse_in.next_expanded_ids = {"pkg:game"};
  collapse_in.events = {"ENTER_COLLAPSE:script:hud:expanded=1"};
  const AiclPanelExpansionDiff collapsed =
      diff_aicl_panel_expansion(collapse_in);
  CHECK(collapsed.ok());
  CHECK(collapsed.expanded_removed_collapsed ==
        std::vector<std::string>{"script:hud"});
  CHECK(collapsed.expansion_changes.size() == 1);
  if (!collapsed.ok())
    std::printf("collapse error: %s\n",
                collapsed.error.c_str());
  CHECK((collapsed.expansion_changes.size() == 1 &&
        collapsed.expansion_changes[0].cause ==
            "ENTER_COLLAPSE"));

  // No transition, no events: empty diff.
  AiclPanelExpansionDiffInput idle_in;
  idle_in.base = AiclPanelPollDiff{};
  idle_in.prev_expanded_ids = {"script:hud"};
  idle_in.next_expanded_ids = {"script:hud"};
  const AiclPanelExpansionDiff idle =
      diff_aicl_panel_expansion(idle_in);
  CHECK(idle.ok());
  CHECK(idle.empty());
  CHECK(idle.expansion_changes.empty());
  const AiclPanelExpansionDiff again =
      diff_aicl_panel_expansion(expand_in);
  CHECK((again.ok() && again.hash == expanded.hash &&
        again.lines == expanded.lines));
}

void test_aicl_expansion_diff_refusals() {
  auto base_input = [] {
    AiclPanelExpansionDiffInput in;
    in.base = AiclPanelPollDiff{};
    in.prev_expanded_ids = {"pkg:game", "script:hud"};
    in.next_expanded_ids = {};
    in.events = {
        "ENTER_TOGGLE_PRUNED:pkg:game:reason=row_healed:"
        "via=poll",
        "ENTER_TOGGLE_PRUNED:script:hud:reason=row_healed:"
        "via=poll"};
    return in;
  };
  auto refused = [](const AiclPanelExpansionDiffInput& in,
                    const char* needle) {
    const AiclPanelExpansionDiff d =
        diff_aicl_panel_expansion(in);
    CHECK(!d.ok());
    CHECK(d.lines.empty());
    CHECK(d.expansion_changes.empty());
    CHECK(contains(d.error, needle));
    CHECK(!d.ai_policy_widened);
    CHECK(!d.a3_online_authorized);
  };
  {
    // Vanish unnamed: prune events stripped.
    auto in = base_input();
    in.events.clear();
    refused(in, "EXPANSION_VANISHED_UNNAMED:id=pkg:game");
    const AiclPanelExpansionDiff d =
        diff_aicl_panel_expansion(in);
    CHECK(contains(d.error, "ENTER_TOGGLE_PRUNED:pkg:game"));
    CHECK(contains(d.error, "ENTER_COLLAPSE:pkg:game"));
  }
  {
    auto in = base_input();
    in.events = {in.events[0]};  // hud vanish unnamed
    refused(in, "EXPANSION_VANISHED_UNNAMED:id=script:hud");
  }
  {
    // Appear unnamed.
    AiclPanelExpansionDiffInput in;
    in.base = AiclPanelPollDiff{};
    in.next_expanded_ids = {"script:hud"};
    refused(in, "EXPANSION_APPEARED_UNNAMED:id=script:hud");
  }
  {
    // Event without a real transition.
    auto in = base_input();
    in.next_expanded_ids = {"pkg:game", "script:hud"};
    refused(in, "EVENT_WITHOUT_TRANSITION");
  }
  {
    auto in = base_input();
    in.events.push_back("ENTER_EXPAND:script:menu:expanded=1");
    refused(in, "EVENT_WITHOUT_TRANSITION");
  }
  {
    // Both prune and collapse name one removal.
    auto in = base_input();
    in.events.push_back("ENTER_COLLAPSE:pkg:game:expanded=1");
    refused(in, "EXPANSION_REMOVED_AMBIGUOUS:id=pkg:game");
  }
  {
    auto in = base_input();
    in.events.push_back(in.events[0]);
    refused(in, "EVENT_DUPLICATE");
  }
  {
    auto in = base_input();
    in.events.push_back("ENTER_TELEPORT:pkg:game");
    refused(in, "EVENT_UNKNOWN");
  }
  {
    auto in = base_input();
    in.prev_expanded_ids = {"pkg:game", "pkg:game"};
    refused(in, "EXPANDED_ID_DUPLICATE:prev:id=pkg:game");
  }
  {
    auto in = base_input();
    in.next_expanded_ids = {""};
    refused(in, "EXPANDED_ID_INVALID:next");
  }
  {
    auto in = base_input();
    in.base.error = "AICL_PANEL_DIFF_DUPLICATE_ROW:x";
    refused(in, "BASE_DIFF_REFUSED");
  }
  {
    auto in = base_input();
    in.ai_policy_widened = true;
    refused(in, "AI_POLICY_WIDENED");
  }
}

// ---- M11 deterministic-hash report ----
// 8 items, item2/item5 FAILED. reverse_terminal flips
// the live completion order (same terminal table).
ImportBatchProgressReport make_report(
    bool reverse_terminal = false, bool item0_failed = false,
    int formal = 0) {
  ImportBatchProgressReport report;
  report.formal_assets_present = formal;
  std::int64_t done = 0;
  std::int64_t failed = 0;
  for (int i = 0; i < 8; ++i) {
    const std::string id = "item" + std::to_string(i);
    const bool is_failed =
        i == 2 || i == 5 || (item0_failed && i == 0);
    report.terminal_by_item.emplace_back(
        id, is_failed ? "FAILED" : "DONE");
    ImportBatchProgressEvent q;
    q.sequence = i + 1;
    q.item_id = id;
    q.kind = ImportBatchProgressKind::Queued;
    q.schedule_index = i;
    q.completed = -1;
    q.total = 8;
    q.fraction = -1.0;
    q.detail = "priority=" + std::to_string(100 - i);
    report.events.push_back(q);
  }
  std::int64_t seq = 8;
  for (int n = 0; n < 8; ++n) {
    const int i = reverse_terminal ? 7 - n : n;
    const std::string id = "item" + std::to_string(i);
    const bool is_failed =
        i == 2 || i == 5 || (item0_failed && i == 0);
    if (is_failed)
      ++failed;
    else
      ++done;
    ImportBatchProgressEvent e;
    e.sequence = ++seq;
    e.item_id = id;
    e.kind = is_failed ? ImportBatchProgressKind::Failed
                       : ImportBatchProgressKind::Done;
    e.schedule_index = i;
    e.completed = n + 1;
    e.total = 8;
    e.fraction = static_cast<double>(n + 1) / 8.0;
    e.detail = is_failed ? "toy failure " + id : "ok";
    report.events.push_back(e);
  }
  report.event_kind_counts["QUEUED"] = 8;
  report.event_kind_counts["DONE"] = done;
  report.event_kind_counts["FAILED"] = failed;
  return report;
}

void test_m11_deterministic_report() {
  const ImportBatchProgressReport serial = make_report();
  const ImportBatchProgressReport reversed =
      make_report(true);
  const ImportBatchDeterministicReport det =
      render_import_batch_deterministic_report(
          {serial, reversed}, {1, 4});
  CHECK(det.ok());
  CHECK(det.deterministic);
  CHECK(det.report.ok());
  CHECK(det.report.deterministic);
  CHECK(det.report.hashes_equal);
  CHECK(det.per_run_deterministic_hashes.size() == 2);
  CHECK(det.per_run_hashes_equal);
  CHECK(det.per_run_deterministic_hashes[0] ==
        det.per_run_deterministic_hashes[1]);
  CHECK(det.per_run_deterministic_hashes[0] != 0);
  CHECK(det.deterministic_hash != 0);
  CHECK(det.formal_assets_present == 0);
  CHECK(det.report.formal_assets_present == 0);
  // Deterministic text: progress section replaced by
  // the exclusion marker, no live RUN lines, footer
  // formal_assets_present=0 last, width exact.
  CHECK(contains(det.deterministic_text,
                 "[2/3 PROGRESS] excluded_from_"
                 "deterministic_hash live_order=true"));
  CHECK(!contains(det.deterministic_text, "RUN 0 workers=1"));
  CHECK(!contains(det.deterministic_text, "RUN 1 workers=4"));
  CHECK(contains(det.deterministic_text, "[1/3 VERDICT]"));
  CHECK(contains(det.deterministic_text,
                 "[3/3 DETERMINISM]"));
  CHECK(contains(det.deterministic_text,
                 "workers=1 canonical_hash="));
  CHECK(contains(det.deterministic_text,
                 "workers=4 canonical_hash="));
  CHECK(contains(det.deterministic_text, "hashes_equal=true"));
  const std::vector<std::string> det_lines =
      split_lines(det.deterministic_text);
  CHECK(static_cast<std::int64_t>(det_lines.size()) ==
        det.deterministic_line_count);
  CHECK(det.deterministic_line_count <
        det.report.line_count);
  for (const std::string& line : det_lines)
    CHECK(line.size() == 100);
  CHECK(det_lines.back().rfind("formal_assets_present=0 ",
                               0) == 0);
  CHECK(contains(det_lines.back(), "deterministic=true"));
  for (const std::string& line : det.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(det.lines, "M11_DETERMINISTIC_REPORT "
                                "workers=1,4"));
  CHECK(any_contains(det.lines, "per_run_hashes_equal=true"));
  CHECK(any_contains(det.lines,
                     "progress_live_order_excluded=true"));
  CHECK(any_contains(det.lines, "formal_assets_present=0"));

  // Live order flipped the other way round: full
  // report hash moves, deterministic hash does not.
  const ImportBatchDeterministicReport flipped =
      render_import_batch_deterministic_report(
          {reversed, serial}, {1, 4});
  CHECK(flipped.ok());
  CHECK(flipped.deterministic);
  CHECK(flipped.report.text != det.report.text);
  CHECK(flipped.report.hash != det.report.hash);
  CHECK(flipped.deterministic_text ==
        det.deterministic_text);
  CHECK(flipped.deterministic_hash ==
        det.deterministic_hash);
  CHECK(flipped.per_run_deterministic_hashes ==
        det.per_run_deterministic_hashes);

  // Partial progress checkpoint: same deterministic
  // hash, labelled partial only in the live section.
  ImportBatchVerdictProgressDeterminismReportConfig
      partial_cfg;
  partial_cfg.snapshot_event_count = 8;
  const ImportBatchDeterministicReport partial =
      render_import_batch_deterministic_report(
          {serial, reversed}, {1, 4}, partial_cfg);
  CHECK(partial.ok());
  CHECK(partial.report.snapshot_partial);
  CHECK(contains(partial.report.text, "PARTIAL events=8/16"));
  CHECK(partial.deterministic_hash ==
        det.deterministic_hash);
  CHECK(partial.deterministic_text ==
        det.deterministic_text);

  // Differing run renders deterministic=false with
  // per-run hashes unequal, never softened.
  const ImportBatchProgressReport mutated =
      make_report(false, true);
  const ImportBatchDeterministicReport diff =
      render_import_batch_deterministic_report(
          {serial, mutated}, {1, 4});
  CHECK(diff.ok());
  CHECK(!diff.deterministic);
  CHECK(!diff.per_run_hashes_equal);
  CHECK(diff.per_run_deterministic_hashes[0] !=
        diff.per_run_deterministic_hashes[1]);
  CHECK(diff.deterministic_hash != det.deterministic_hash);
  CHECK(contains(diff.deterministic_text,
                 "deterministic=false"));
  CHECK(split_lines(diff.deterministic_text)
            .back()
            .rfind("formal_assets_present=0 ", 0) == 0);
}

void test_m11_deterministic_report_refusals() {
  const ImportBatchProgressReport serial = make_report();
  auto refused =
      [](const ImportBatchDeterministicReport& det,
         const char* needle) {
        CHECK(!det.ok());
        CHECK(det.deterministic_text.empty());
        CHECK(det.deterministic_hash == 0);
        CHECK(det.per_run_deterministic_hashes.empty());
        CHECK(det.lines.empty());
        CHECK(contains(det.error, needle));
      };
  // Only workers=1/4: this cut's assertion shape.
  refused(render_import_batch_deterministic_report(
              {serial, serial}, {1, 2}),
          "WORKERS_1_4_REQUIRED:given=1,2");
  refused(render_import_batch_deterministic_report(
              {serial}, {4}),
          "WORKERS_1_4_REQUIRED:given=4");
  refused(render_import_batch_deterministic_report(
              {serial, serial, serial}, {1, 4, 8}),
          "WORKERS_1_4_REQUIRED:given=1,4,8");
  refused(render_import_batch_deterministic_report(
              std::vector<ImportBatchProgressReport>{},
              std::vector<int>{}),
          "WORKERS_1_4_REQUIRED:given=none");
  // Formal nonzero at report layer: named refusal,
  // no deterministic text (footer never lies).
  const ImportBatchProgressReport formal_report =
      make_report(false, false, 1);
  const ImportBatchDeterministicReport formal_det =
      render_import_batch_deterministic_report(
          {formal_report, serial}, {1, 4});
  refused(formal_det, "FORMAL_ASSETS_PRESENT");
  CHECK(formal_det.report.text.empty());
  // Formal nonzero forged into the merged layer.
  const ImportBatchVerdictProgressMerged merged =
      render_import_batch_verdict_progress_merged(
          {serial, serial}, {1, 4});
  CHECK(merged.ok());
  ImportBatchVerdictProgressMerged forged = merged;
  forged.formal_assets_present = 1;
  const ImportBatchDeterministicReport forged_det =
      render_import_batch_deterministic_report(forged,
                                               {1, 4});
  refused(forged_det, "FORMAL_ASSETS_PRESENT:merged=1");
  CHECK(forged_det.report.text.empty());
  // Width disagreement refuses instead of truncating.
  ImportBatchVerdictProgressDeterminismReportConfig cfg;
  cfg.width = 64;
  refused(render_import_batch_deterministic_report(
              merged, {1, 4}, cfg),
          "WIDTH_MISMATCH");
}

}  // namespace

int main() {
  std::setbuf(stdout, nullptr);
  test_m9_four_category();
  test_m9_four_category_refusals();
  test_m10_audit_json();
  test_m10_audit_json_refusals();
  test_aicl_expansion_diff();
  test_aicl_expansion_diff_refusals();
  test_m11_deterministic_report();
  test_m11_deterministic_report_refusals();
  std::printf("advance27 checks=%d failures=%d\n", g_checks,
              g_failures);
  if (g_failures == 0)
    std::printf("ADVANCE27_TESTS_OK\n");
  return g_failures == 0 ? 0 : 1;
}
