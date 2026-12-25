// M8-M11 advance twenty-eighth-cut tests
// (2026-12-26): M9 four-category regression dry
// batch (labelled batches replayed dry, per-category
// held/guarantees summary, fresh guarantees=false
// written out, legacy red 3031632 retained,
// non-dry / label / expectation-mismatch named
// refusals with no half summary), M10 audit JSON x
// batch export index cross-check (5 documents,
// per-document hash/bytes audit-vs-index-vs-entry,
// peak index-vs-entry-vs-label, forged hash/peak/
// bucket/label/count/artifact-hash named refusals
// with empty rows), AICL expanded markers in panel
// text ([v]/[>] row markers, diff fields=[expanded]
// lines cross-validated against the rendered set,
// unknown/duplicate/widened/after-state/fields/
// cause/summary/merged-field named refusals; A3
// unauthorized, AiPolicy never widened), M11
// deterministic dual text (full | deterministic
// side by side at column width=100, LCS-aligned
// common/full-only/deterministic-only counts,
// exclusion marker stands alone, footer
// formal_assets_present=0 last line, formal nonzero
// / hash / footer / width / workers named refusals
// with no text). Self-contained main (single TU, no
// Catch). CPU software layer only; real GPU /
// hardware encode NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance28.cpp -pthread -o /tmp/t28
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance28.h"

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
std::string replace_first(std::string s,
                          const std::string& from,
                          const std::string& to) {
  const std::size_t at = s.find(from);
  if (at != std::string::npos) s.replace(at, from.size(), to);
  return s;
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

// ---- M9 four-category dry batch ----
VbvFourCategoryDryBatchInput dry_input(const char* label) {
  VbvFourCategoryDryBatchInput in;
  in.label = label;
  in.cases = vbv_multi_content_regression_cases_four_categories();
  return in;
}

void test_m9_dry_batch() {
  const std::vector<VbvFourCategoryDryBatchInput> inputs = {
      dry_input("dry-a"), dry_input("dry-b"),
      dry_input("dry-c")};
  const VbvFourCategoryDryBatch r =
      run_vbv_four_category_dry_batch(inputs);
  CHECK(r.ok());
  CHECK(r.passed);
  CHECK(r.dry_run);
  CHECK(r.encode_runs == 0);
  CHECK(r.render_runs == 0);
  CHECK(r.batch_count == 3);
  CHECK(r.case_runs == 12);
  CHECK(r.runs.size() == 3);
  CHECK(r.batch_labels ==
        (std::vector<std::string>{"dry-a", "dry-b", "dry-c"}));
  for (const VbvFourCategoryRegression& run : r.runs) {
    CHECK((run.ok() && run.passed));
    CHECK(run.category_count == 4);
    CHECK(run.fresh_category_present);
  }
  CHECK(r.category_summaries.size() == 4);
  const auto& s = r.category_summaries;
  CHECK(s[0].category == "synthetic_static");
  CHECK(s[1].category == "camera_motion");
  CHECK(s[2].category == "beach_v17");
  CHECK(s[3].category == "camera_fresh_rerender");
  for (const auto& summary : s) {
    CHECK(summary.runs == 3);
    CHECK(summary.held == 3);
    CHECK(summary.guarantees_true +
              summary.guarantees_false ==
          3);
  }
  CHECK(s[0].guarantees_true == 3);
  CHECK(s[1].guarantees_false == 3);
  CHECK(s[2].guarantees_true == 3);
  // Fresh: held its measured window, guarantees
  // nothing -- written out, never upgraded.
  CHECK(s[3].guarantees_true == 0);
  CHECK(s[3].guarantees_false == 3);
  CHECK(r.legacy_failure_window_bps == 3'031'632);
  CHECK(!r.legacy_held);
  CHECK(r.legacy_retained);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(r.lines, "DRY_BATCH_RUN batch=dry-a"));
  CHECK(any_contains(r.lines, "dry_run=true encode_runs=0 "
                              "render_runs=0"));
  CHECK(any_contains(r.lines,
                     "fresh_guarantees_window_cap=false"));
  CHECK(any_contains(r.lines, "category=camera_fresh_"
                              "rerender runs=3 held=3"));
  CHECK(any_contains(r.lines, "guarantees_window_cap=false"));
  CHECK(any_contains(r.lines, "DRY_BATCH batches=3 "
                              "case_runs=12 categories=4"));
  CHECK(any_contains(r.lines,
                     "legacy_failure_window_bps=3031632"));
  CHECK(any_contains(r.lines, "legacy_retained=true"));
  CHECK(any_contains(r.lines, "hardware_encode=NOT_VERIFIED"));
  // Deterministic; batch order/labels are part of it.
  const VbvFourCategoryDryBatch again =
      run_vbv_four_category_dry_batch(inputs);
  CHECK((again.ok() && again.hash == r.hash &&
        again.lines == r.lines));
  const VbvFourCategoryDryBatch relabelled =
      run_vbv_four_category_dry_batch(
          {dry_input("dry-x"), dry_input("dry-b"),
           dry_input("dry-c")});
  CHECK((relabelled.ok() && relabelled.hash != r.hash));
  // Single batch is a valid dry batch.
  const VbvFourCategoryDryBatch one =
      run_vbv_four_category_dry_batch({dry_input("only")});
  CHECK((one.ok() && one.batch_count == 1 &&
        one.case_runs == 4));
}

void test_m9_dry_batch_refusals() {
  auto refused =
      [](const std::vector<VbvFourCategoryDryBatchInput>&
             inputs,
         const char* needle) {
        const VbvFourCategoryDryBatch r =
            run_vbv_four_category_dry_batch(inputs);
        CHECK(!r.ok());
        CHECK(!r.passed);
        CHECK(r.runs.empty());  // no half summary
        CHECK(r.category_summaries.empty());
        CHECK(r.lines.empty());
        CHECK(r.hash == 0);
        CHECK(contains(r.error, needle));
        CHECK(r.legacy_failure_window_bps == 3'031'632);
        CHECK(!r.legacy_held);
        CHECK(r.legacy_retained);
      };
  refused({}, "NO_BATCHES");
  {
    std::vector<VbvFourCategoryDryBatchInput> many;
    for (int i = 0; i < 65; ++i)
      many.push_back(
          dry_input(("b" + std::to_string(i)).c_str()));
    refused(many, "TOO_MANY_BATCHES:batches=65");
  }
  refused({dry_input("dup"), dry_input("dup")},
          "LABEL_DUPLICATE:label=dup");
  {
    auto in = dry_input("x");
    in.label.clear();
    refused({in}, "LABEL_INVALID:index=0");
  }
  {
    auto in = dry_input("x");
    in.label = "bad\nlabel";
    refused({in}, "LABEL_INVALID");
  }
  {
    // Non-dry request: this layer never encodes.
    auto in = dry_input("wet");
    in.dry_run = false;
    refused({dry_input("dry-a"), in},
            "DRY_RUN_REQUIRED:batch=wet:index=1");
  }
  {
    // Expectation mismatch in the second batch names
    // batch + index + case + field + expected/actual.
    auto bad = dry_input("bad-band");
    bad.cases[0].expected_band = "HIGH_MEASURED";
    const std::vector<VbvFourCategoryDryBatchInput> inputs =
        {dry_input("dry-a"), bad, dry_input("dry-c")};
    refused(inputs, "BATCH_REFUSED:batch=bad-band:index=1");
    const VbvFourCategoryDryBatch r =
        run_vbv_four_category_dry_batch(inputs);
    CHECK(contains(r.error, "EXPECTATION_MISMATCH"));
    CHECK(contains(r.error, "case=synthetic_static_default"));
    CHECK(contains(r.error, "field=band"));
    CHECK(contains(r.error, "expected=HIGH_MEASURED"));
    CHECK(contains(r.error, "actual=LOW_MEASURED"));
  }
  {
    // Fresh-row drift inside a batch refuses by name.
    auto bad = dry_input("drifted");
    bad.cases[3].probe_mean = 3.5000;
    refused({bad}, "BATCH_REFUSED:batch=drifted:index=0");
    const VbvFourCategoryDryBatch r =
        run_vbv_four_category_dry_batch({bad});
    CHECK(contains(r.error, "FRESH_CASE_DRIFT field=probe_mean"));
  }
  {
    auto bad = dry_input("three");
    bad.cases.pop_back();
    refused({bad},
            "CATEGORY_MISSING:camera_fresh_rerender");
  }
}

// ---- M10 audit JSON x index cross-check ----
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

void test_m10_cross_check() {
  TempDir tmp("wf_adv28_svg_cross");
  const AvOffsetSvgBatchTamperLocalizationSequence seq =
      run_localize(tmp.dir);
  CHECK(seq.ok());
  const AvOffsetSvgBatchTamperAuditJson audit =
      render_av_offset_svg_batch_tamper_localization_audit_json(
          seq);
  CHECK(audit.ok());
  const AvOffsetSvgBatchAuditIndexCrossCheck cross =
      cross_check_av_offset_svg_batch_audit_index(
          audit, seq.exported);
  CHECK(cross.ok());
  if (!cross.ok())
    std::printf("cross error: %s\n", cross.error.c_str());
  CHECK(cross.document_count == 5);
  CHECK(cross.hash_checked == 5);
  CHECK(cross.peak_checked == 5);
  CHECK(cross.mismatched == 1);
  CHECK(cross.unaffected == 4);
  CHECK(cross.localized_id == "drift_zero");
  CHECK(cross.localized_index_position == 2);
  CHECK(cross.total_bytes == seq.exported.total_bytes);
  CHECK(cross.rows.size() == 5);
  for (std::size_t i = 0; i < cross.rows.size(); ++i) {
    const auto& row = cross.rows[i];
    const AvOffsetSvgBatchEntry& entry =
        seq.exported.entries[i];
    CHECK(row.id == entry.id);
    CHECK(row.file_name == entry.file_name);
    CHECK(row.index_position == static_cast<std::int64_t>(i));
    CHECK(row.hash == entry.hash);
    CHECK(row.hash == seq.audit[i].expected_hash);
    CHECK(row.bytes == entry.bytes);
    CHECK(row.peak_bucket_index == entry.peak_bucket_index);
    CHECK(row.peak_bucket_index >= 0);
    CHECK(row.localized == (i == 2));
    CHECK(row.audit_match == (i != 2));
  }
  for (const std::string& line : cross.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(cross.lines,
                     "AUDIT_INDEX_CROSS_DOCUMENT "
                     "id=drift_zero"));
  CHECK(any_contains(cross.lines, "hash_match=true"));
  CHECK(any_contains(cross.lines, "peak_match=true"));
  CHECK(any_contains(cross.lines, "audit_match=false "
                                  "localized=true"));
  CHECK(any_contains(cross.lines,
                     "AUDIT_INDEX_CROSS_CHECK documents=5 "
                     "hash_checked=5 peak_checked=5"));
  CHECK(any_contains(cross.lines, "mismatched=1 "
                                  "unaffected=4"));
  CHECK(any_contains(cross.lines,
                     "peak_bucket_index_rederived=false"));
  CHECK(any_contains(cross.lines, "real_gpu=NOT_VERIFIED"));
  // Sequence overload agrees byte for byte.
  const AvOffsetSvgBatchAuditIndexCrossCheck via_seq =
      cross_check_av_offset_svg_batch_audit_index(seq);
  CHECK((via_seq.ok() && via_seq.hash == cross.hash &&
        via_seq.lines == cross.lines));
  const AvOffsetSvgBatchAuditIndexCrossCheck again =
      cross_check_av_offset_svg_batch_audit_index(
          audit, seq.exported);
  CHECK((again.ok() && again.hash == cross.hash));
}

void test_m10_cross_check_refusals() {
  TempDir tmp("wf_adv28_svg_cross_refuse");
  const AvOffsetSvgBatchTamperLocalizationSequence seq =
      run_localize(tmp.dir);
  CHECK(seq.ok());
  const AvOffsetSvgBatchTamperAuditJson audit =
      render_av_offset_svg_batch_tamper_localization_audit_json(
          seq);
  CHECK(audit.ok());
  auto refused = [](const AvOffsetSvgBatchTamperAuditJson& a,
                    const AvOffsetSvgBatchExport& e,
                    const char* needle) {
    const AvOffsetSvgBatchAuditIndexCrossCheck cross =
        cross_check_av_offset_svg_batch_audit_index(a, e);
    CHECK(!cross.ok());
    CHECK(cross.rows.empty());  // no half-finished check
    CHECK(cross.lines.empty());
    CHECK(cross.hash == 0);
    CHECK(cross.document_count == 0);
    CHECK(contains(cross.error, needle));
  };
  {
    auto a = audit;
    a.error = "M10_SVG_BATCH_AUDIT_JSON_FORGED";
    refused(a, seq.exported, "AUDIT_REFUSED");
  }
  {
    auto e = seq.exported;
    e.error = "M10_SVG_BATCH_FORGED";
    refused(audit, e, "EXPORT_REFUSED");
  }
  {
    // Entry peak bucket forged: index disagrees.
    auto e = seq.exported;
    e.entries[0].peak_bucket_index += 1;
    refused(audit, e,
            "PEAK_BUCKET_MISMATCH:index=0:id=drift_plus300");
  }
  {
    // Index peak bucket forged in the JSON itself.
    auto e = seq.exported;
    const std::string from = "\"peak_bucket_index\":" +
        std::to_string(e.entries[0].peak_bucket_index);
    const std::string to = "\"peak_bucket_index\":" +
        std::to_string(e.entries[0].peak_bucket_index + 7);
    e.index_json = replace_first(e.index_json, from, to);
    refused(audit, e, "PEAK_BUCKET_MISMATCH");
  }
  {
    auto e = seq.exported;
    e.entries[1].peak_ms += 10.0;
    refused(audit, e, "PEAK_MISMATCH:index=1:id=drift_minus200");
  }
  {
    auto e = seq.exported;
    e.entries[3].peak_t_s += 5.0;
    refused(audit, e, "PEAK_MISMATCH:index=3:id=drift_plus150");
  }
  {
    auto e = seq.exported;
    e.entries[0].hash ^= 1;
    refused(audit, e, "HASH_MISMATCH:index=0:id=drift_plus300");
    const AvOffsetSvgBatchAuditIndexCrossCheck cross =
        cross_check_av_offset_svg_batch_audit_index(audit, e);
    CHECK(contains(cross.error, "audit_expected_hash="));
    CHECK(contains(cross.error, "index_hash="));
    CHECK(contains(cross.error, "entry_hash="));
  }
  {
    // Audit JSON expected_hash forged (first row).
    auto a = audit;
    const std::size_t at =
        a.json.find("\"expected_hash\":\"");
    CHECK(at != std::string::npos);
    char& digit = a.json[at + 17];
    digit = digit == '0' ? '1' : '0';
    refused(a, seq.exported, "HASH_MISMATCH:index=0");
  }
  {
    auto e = seq.exported;
    e.entries[2].bytes += 1;
    refused(audit, e, "BYTES_MISMATCH:index=2:id=drift_zero");
  }
  {
    auto e = seq.exported;
    e.entries[2].label += " forged";
    refused(audit, e, "LABEL_MISMATCH:index=2:id=drift_zero");
  }
  {
    // Label numbers forged consistently in index JSON
    // and entry: label tail disagrees with peak_ms.
    auto e = seq.exported;
    const std::string forged_label =
        "peak-plus300 999.99ms @ 1.00s";
    e.index_json = replace_first(
        e.index_json, e.entries[0].label, forged_label);
    e.entries[0].label = forged_label;
    refused(audit, e,
            "PEAK_LABEL_MISMATCH:index=0:id=drift_plus300");
  }
  {
    auto a = audit;
    a.json = replace_first(a.json, "\"mismatched\":1",
                           "\"mismatched\":2");
    refused(a, seq.exported, "MISMATCH_COUNT_MISMATCH");
  }
  {
    auto e = seq.exported;
    e.index_json = replace_first(
        e.index_json, "weftforge.m10_svg_batch_index.v1",
        "weftforge.m10_svg_batch_index.v9");
    refused(audit, e, "INDEX_SCHEMA_UNEXPECTED");
  }
  {
    auto e = seq.exported;
    e.entries.pop_back();
    refused(audit, e, "DOCUMENT_COUNT_MISMATCH");
  }
  {
    // Fields agree, artifact hash stale.
    auto a = audit;
    a.hash ^= 1;
    refused(a, seq.exported, "AUDIT_HASH_DRIFT");
  }
  {
    auto e = seq.exported;
    e.hash ^= 1;
    refused(audit, e, "EXPORT_HASH_DRIFT");
  }
  {
    auto a = audit;
    a.localized_id = "drift_plus150";
    refused(a, seq.exported, "LOCALIZED_MISMATCH");
  }
  {
    auto a = audit;
    a.json = replace_first(a.json, "\"real_gpu\":"
                                   "\"NOT_VERIFIED\"",
                           "\"real_gpu\":\"VERIFIED\"");
    refused(a, seq.exported, "REAL_GPU_CLAIM");
  }
}

// ---- AICL expanded markers ----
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
std::vector<AiclPanelRow> marker_rows() {
  return {panel_row("pkg:game", "PARTIAL", true),
          panel_row("script:hud",
                    "AICL_HOT_RELOAD_ROLLED_BACK", true),
          panel_row("script:menu", "AICL_HOT_RELOAD_OK",
                    false)};
}
AiclPanelExpansionDiff expand_diff() {
  AiclPanelPollDiffer differ;
  const std::vector<AiclPanelRow> healthy = {
      panel_row("pkg:game", "ALL_LOADED", false),
      panel_row("script:hud", "AICL_HOT_RELOAD_OK", false),
      panel_row("script:menu", "AICL_HOT_RELOAD_OK", false)};
  differ.poll(healthy);
  const AiclPanelPollDiff broken_diff =
      differ.poll(marker_rows());
  AiclPanelExpansionDiffInput in;
  in.base = broken_diff;
  in.prev_expanded_ids = {};
  in.next_expanded_ids = {"pkg:game", "script:hud"};
  in.events = {"ENTER_EXPAND:pkg:game:expanded=1",
               "ENTER_EXPAND:script:hud:expanded=2"};
  return diff_aicl_panel_expansion(in);
}

void test_aicl_expanded_markers() {
  const std::vector<AiclPanelRow> rows = marker_rows();
  const AiclPanelExpansionDiff diff = expand_diff();
  CHECK(diff.ok());
  // Input order reversed: markers/ids come out in
  // panel order.
  const AiclPanelExpandedMarkerText text =
      render_aicl_panel_expanded_marker_text(
          rows, "pkg:game", "script:hud",
          {"script:hud", "pkg:game"}, diff);
  CHECK(text.ok());
  if (!text.ok())
    std::printf("marker error: %s\n", text.error.c_str());
  CHECK(text.row_count == 3);
  CHECK(text.expanded_count == 2);
  CHECK(text.collapsed_count == 1);
  CHECK(text.expanded_ids ==
        (std::vector<std::string>{"pkg:game", "script:hud"}));
  CHECK(text.markers.size() == 3);
  CHECK((text.markers[0].marker == "[v]" &&
        text.markers[0].expanded));
  CHECK((text.markers[1].marker == "[v]" &&
        text.markers[1].expanded));
  CHECK((text.markers[2].marker == "[>]" &&
        !text.markers[2].expanded));
  CHECK(text.diff_expansion_changes == 2);
  CHECK(!text.ai_policy_widened);
  CHECK(!text.a3_online_authorized);
  std::printf("%s", text.text.c_str());
  const std::vector<std::string> lines =
      split_lines(text.text);
  CHECK(static_cast<std::int64_t>(lines.size()) ==
        text.line_count);
  for (const std::string& line : lines)
    CHECK(line.size() == 100);
  CHECK(contains(lines[0], "rows=3 expanded=2 collapsed=1"));
  CHECK(contains(lines[0], "markers=[v]=expanded,"
                           "[>]=collapsed"));
  // Row lines: marker, focus/selection glyphs, id.
  CHECK(lines[3].rfind("[v]  * pkg:game", 0) == 0);
  CHECK(lines[4].rfind("[v] >  script:hud", 0) == 0);
  CHECK(lines[5].rfind("[>]    script:menu", 0) == 0);
  CHECK(contains(text.text,
                 "diff [v] id=pkg:game fields=expanded "
                 "cause=ENTER_EXPAND"));
  CHECK(contains(text.text,
                 "diff [v] id=script:hud fields=expanded "
                 "cause=ENTER_EXPAND"));
  CHECK(contains(lines.back(), "expanded=2 collapsed=1"));
  CHECK(contains(lines.back(), "ai_policy_widened=false"));
  CHECK(contains(lines.back(),
                 "a3_online_authorized=false"));
  CHECK(any_contains(text.lines,
                     "EXPANDED_MARKER id=pkg:game "
                     "marker=[v] expanded=true"));
  CHECK(any_contains(text.lines,
                     "EXPANDED_MARKER id=script:menu "
                     "marker=[>] expanded=false"));
  CHECK(any_contains(text.lines, "fields=expanded"));
  const AiclPanelExpandedMarkerText again =
      render_aicl_panel_expanded_marker_text(
          rows, "pkg:game", "script:hud",
          {"pkg:game", "script:hud"}, diff);
  CHECK((again.ok() && again.text == text.text &&
        again.hash == text.hash));

  // Collapse: hud back to [>], diff line names it.
  AiclPanelExpansionDiffInput collapse_in;
  collapse_in.base = AiclPanelPollDiff{};
  collapse_in.prev_expanded_ids = {"pkg:game", "script:hud"};
  collapse_in.next_expanded_ids = {"pkg:game"};
  collapse_in.events = {"ENTER_COLLAPSE:script:hud:expanded=1"};
  const AiclPanelExpansionDiff collapsed =
      diff_aicl_panel_expansion(collapse_in);
  CHECK(collapsed.ok());
  const AiclPanelExpandedMarkerText after_collapse =
      render_aicl_panel_expanded_marker_text(
          rows, "", "", {"pkg:game"}, collapsed);
  CHECK(after_collapse.ok());
  CHECK(after_collapse.expanded_count == 1);
  CHECK(after_collapse.markers[1].marker == "[>]");
  CHECK(contains(after_collapse.text,
                 "diff [>] id=script:hud fields=expanded "
                 "cause=ENTER_COLLAPSE"));

  // No diff, nothing expanded: all [>], diff line 0.
  const AiclPanelExpandedMarkerText idle =
      render_aicl_panel_expanded_marker_text(rows, "", "",
                                             {});
  CHECK(idle.ok());
  CHECK(idle.expanded_count == 0);
  CHECK(idle.collapsed_count == 3);
  CHECK(contains(idle.text,
                 "diff_expansion_changes=0 fields=expanded"));

  // Pruned row that left the panel: diff line still
  // renders, no marker row required for it.
  AiclPanelExpansionDiffInput prune_in;
  prune_in.base = AiclPanelPollDiff{};
  prune_in.prev_expanded_ids = {"script:gone"};
  prune_in.next_expanded_ids = {};
  prune_in.events = {
      "ENTER_TOGGLE_PRUNED:script:gone:reason=row_healed:"
      "via=poll"};
  const AiclPanelExpansionDiff pruned =
      diff_aicl_panel_expansion(prune_in);
  CHECK(pruned.ok());
  const AiclPanelExpandedMarkerText after_prune =
      render_aicl_panel_expanded_marker_text(rows, "", "",
                                             {}, pruned);
  CHECK(after_prune.ok());
  CHECK(contains(after_prune.text,
                 "diff [>] id=script:gone fields=expanded "
                 "cause=ENTER_TOGGLE_PRUNED"));
}

void test_aicl_expanded_marker_refusals() {
  const std::vector<AiclPanelRow> rows = marker_rows();
  const AiclPanelExpansionDiff diff = expand_diff();
  CHECK(diff.ok());
  auto refused = [&rows](
                     const std::vector<std::string>& expanded,
                     const AiclPanelExpansionDiff& d,
                     const AiclPanelExpandedMarkerConfig& cfg,
                     const char* needle) {
    const AiclPanelExpandedMarkerText text =
        render_aicl_panel_expanded_marker_text(
            rows, "", "", expanded, d, cfg);
    CHECK(!text.ok());
    CHECK(text.text.empty());  // never partial
    CHECK(text.markers.empty());
    CHECK(text.lines.empty());
    CHECK(text.hash == 0);
    CHECK(contains(text.error, needle));
    CHECK(!text.ai_policy_widened);
    CHECK(!text.a3_online_authorized);
  };
  const AiclPanelExpandedMarkerConfig cfg;
  refused({"script:nope"}, {}, cfg,
          "EXPANDED_ID_UNKNOWN:id=script:nope");
  refused({"pkg:game", "pkg:game"}, {}, cfg,
          "EXPANDED_ID_DUPLICATE:id=pkg:game");
  refused({""}, {}, cfg, "EXPANDED_ID_INVALID");
  {
    AiclPanelExpandedMarkerConfig narrow;
    narrow.width = 32;
    refused({}, {}, narrow, "WIDTH_INVALID:32:valid=64..200");
  }
  {
    AiclPanelExpandedMarkerConfig widened;
    widened.ai_policy_widened = true;
    refused({}, {}, widened, "AI_POLICY_WIDENED");
  }
  {
    auto d = diff;
    d.ai_policy_widened = true;
    refused({"pkg:game", "script:hud"}, d, cfg,
            "AI_POLICY_WIDENED");
  }
  {
    auto d = diff;
    d.a3_online_authorized = true;
    refused({"pkg:game", "script:hud"}, d, cfg,
            "AI_POLICY_WIDENED");
  }
  {
    auto d = diff;
    d.error = "AICL_PANEL_EXPANSION_DIFF_FORGED";
    refused({"pkg:game", "script:hud"}, d, cfg,
            "DIFF_REFUSED");
  }
  {
    // Diff says hud expanded, rendered set says not.
    refused({"pkg:game"}, diff, cfg,
            "DIFF_AFTER_STATE_MISMATCH:id=script:hud");
  }
  {
    auto d = diff;
    d.expansion_changes[0].fields = {"status"};
    refused({"pkg:game", "script:hud"}, d, cfg,
            "DIFF_FIELDS_UNEXPECTED:id=pkg:game");
  }
  {
    auto d = diff;
    d.expansion_changes[0].cause = "ENTER_COLLAPSE";
    refused({"pkg:game", "script:hud"}, d, cfg,
            "DIFF_CAUSE_MISMATCH:id=pkg:game");
  }
  {
    auto d = diff;
    d.expanded_added.clear();
    refused({"pkg:game", "script:hud"}, d, cfg,
            "DIFF_SUMMARY_MISMATCH");
  }
  {
    // Merged row claims expanded with no change.
    AiclPanelExpansionDiff d;
    AiclPanelRowChange rc;
    rc.id = "script:menu";
    rc.fields = {"status", "expanded"};
    d.merged.changed.push_back(rc);
    refused({}, d, cfg, "MERGED_FIELD_ORPHAN:id=script:menu");
  }
  {
    // Change exists, merged row lost the field.
    auto d = diff;
    auto& fields = d.merged.changed[0].fields;
    fields.erase(std::remove(fields.begin(), fields.end(),
                             "expanded"),
                 fields.end());
    refused({"pkg:game", "script:hud"}, d, cfg,
            "MERGED_FIELD_MISSING");
  }
  {
    // Collapsed row must exist to carry its [>].
    AiclPanelExpansionDiff d;
    AiclPanelExpansionChange c;
    c.id = "script:gone";
    c.fields = {"expanded"};
    c.before_expanded = true;
    c.after_expanded = false;
    c.cause = "ENTER_COLLAPSE";
    c.event = "ENTER_COLLAPSE:script:gone:expanded=0";
    d.expansion_changes.push_back(c);
    d.expanded_removed_collapsed = {"script:gone"};
    refused({}, d, cfg,
            "DIFF_COLLAPSED_ROW_UNKNOWN:id=script:gone");
  }
  {
    // Unknown focus still refuses through the base.
    const AiclPanelExpandedMarkerText text =
        render_aicl_panel_expanded_marker_text(
            rows, "", "script:nope", {});
    CHECK((!text.ok() && text.text.empty()));
    CHECK(contains(text.error, "CURSOR_REFUSED"));
    CHECK(contains(text.error, "FOCUS_UNKNOWN"));
  }
}

// ---- M11 deterministic dual text ----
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

void test_m11_dual_text() {
  const ImportBatchProgressReport serial = make_report();
  const ImportBatchProgressReport reversed =
      make_report(true);
  const ImportBatchDeterministicReport det =
      render_import_batch_deterministic_report(
          {serial, reversed}, {1, 4});
  CHECK(det.ok());
  const ImportBatchDeterministicDualText dual =
      render_import_batch_deterministic_dual_text(det);
  CHECK(dual.ok());
  if (!dual.ok())
    std::printf("dual error: %s\n", dual.error.c_str());
  CHECK(dual.column_width == 100);
  CHECK(dual.total_width == 207);
  CHECK(dual.full_line_count == det.report.line_count);
  CHECK(dual.deterministic_line_count ==
        det.deterministic_line_count);
  CHECK(dual.deterministic);
  CHECK(dual.formal_assets_present == 0);
  // LCS accounting: every source line is common or
  // one-sided; only the exclusion marker is
  // deterministic-only.
  CHECK(dual.common_lines + dual.full_only_lines ==
        dual.full_line_count);
  CHECK(dual.common_lines + dual.deterministic_only_lines ==
        dual.deterministic_line_count);
  CHECK(dual.deterministic_only_lines == 1);
  CHECK(dual.full_only_lines > 0);
  CHECK(dual.common_lines > 0);
  std::printf("%s", dual.text.c_str());
  const std::vector<std::string> lines =
      split_lines(dual.text);
  CHECK(static_cast<std::int64_t>(lines.size()) ==
        dual.line_count);
  for (const std::string& line : lines)
    CHECK(line.size() == 207);
  CHECK(contains(lines[0], "M11 DETERMINISTIC DUAL TEXT"));
  CHECK(contains(lines[0], "full=live_order_included"));
  CHECK(contains(lines[0],
                 "deterministic=progress_live_order_"
                 "excluded"));
  CHECK(lines[1].rfind("FULL REPORT", 0) == 0);
  CHECK(contains(lines[1], " | DETERMINISTIC REPORT"));
  CHECK(lines[2] == std::string(207, '-'));
  // Footer last line carries formal_assets_present=0.
  CHECK(lines.back().rfind("formal_assets_present=0 ", 0) ==
        0);
  CHECK(contains(lines.back(), "deterministic=true"));
  CHECK(contains(lines.back(), "common_lines="));
  // Paired footer: formal line on BOTH columns,
  // marked common.
  const std::string& paired_footer = lines[lines.size() - 2];
  CHECK(paired_footer.rfind("formal_assets_present=0 ", 0) ==
        0);
  CHECK(contains(paired_footer,
                 " | formal_assets_present=0 "));
  CHECK((paired_footer.size() >= 2 &&
        paired_footer.compare(paired_footer.size() - 2, 2,
                              " =") == 0));
  // Exclusion marker stands alone: blank full column,
  // marked !.
  bool marker_seen = false;
  bool live_seen = false;
  bool verdict_common = false;
  for (const std::string& line : lines) {
    if (contains(line, "excluded_from_deterministic_hash")) {
      marker_seen = true;
      CHECK(line.rfind(std::string(100, ' ') +
                           " | [2/3 PROGRESS] excluded",
                       0) == 0);
      CHECK(line.compare(line.size() - 2, 2, " !") == 0);
    }
    if (contains(line, "RUN 0 workers=1")) {
      live_seen = true;
      CHECK(line.compare(line.size() - 2, 2, " !") == 0);
    }
    if (contains(line, "[1/3 VERDICT]") &&
        line.compare(line.size() - 2, 2, " =") == 0)
      verdict_common = true;
  }
  CHECK(marker_seen);
  CHECK(live_seen);
  CHECK(verdict_common);
  for (const std::string& line : dual.lines)
    std::printf("%s\n", line.c_str());
  CHECK(any_contains(dual.lines,
                     "M11_DETERMINISTIC_DUAL_TEXT "
                     "column_width=100 total_width=207"));
  CHECK(any_contains(dual.lines, "formal_assets_present=0"));
  // Reports overload agrees.
  const ImportBatchDeterministicDualText via_reports =
      render_import_batch_deterministic_dual_text(
          {serial, reversed}, {1, 4});
  CHECK((via_reports.ok() && via_reports.text == dual.text &&
        via_reports.hash == dual.hash));
  // Live order flipped: full column moves, alignment
  // accounting and deterministic column do not.
  const ImportBatchDeterministicDualText flipped =
      render_import_batch_deterministic_dual_text(
          {reversed, serial}, {1, 4});
  CHECK(flipped.ok());
  CHECK(flipped.text != dual.text);
  CHECK(flipped.common_lines == dual.common_lines);
  CHECK(flipped.full_only_lines == dual.full_only_lines);
  CHECK(flipped.deterministic_only_lines == 1);
  CHECK(contains(flipped.text,
                 "excluded_from_deterministic_hash"));
  CHECK(split_lines(flipped.text)
            .back()
            .rfind("formal_assets_present=0 ", 0) == 0);
  // Differing runs render deterministic=false, never
  // softened, footer still formal_assets_present=0.
  const ImportBatchProgressReport mutated =
      make_report(false, true);
  const ImportBatchDeterministicDualText diff =
      render_import_batch_deterministic_dual_text(
          {serial, mutated}, {1, 4});
  CHECK(diff.ok());
  CHECK(!diff.deterministic);
  CHECK(contains(diff.text, "deterministic=false"));
  CHECK(split_lines(diff.text)
            .back()
            .rfind("formal_assets_present=0 ", 0) == 0);
}

void test_m11_dual_text_refusals() {
  const ImportBatchProgressReport serial = make_report();
  const ImportBatchDeterministicReport good =
      render_import_batch_deterministic_report(
          {serial, serial}, {1, 4});
  CHECK(good.ok());
  auto refused = [](const ImportBatchDeterministicDualText& d,
                    const char* needle) {
    CHECK(!d.ok());
    CHECK(d.text.empty());  // no half dual text
    CHECK(d.lines.empty());
    CHECK(d.hash == 0);
    CHECK(contains(d.error, needle));
  };
  {
    auto det = good;
    det.formal_assets_present = 1;
    refused(render_import_batch_deterministic_dual_text(det),
            "FORMAL_ASSETS_PRESENT:deterministic_report=1");
  }
  {
    auto det = good;
    det.report.formal_assets_present = 2;
    refused(render_import_batch_deterministic_dual_text(det),
            "FORMAL_ASSETS_PRESENT:report=2");
  }
  {
    // Formal nonzero at the source report layer.
    const ImportBatchProgressReport formal_report =
        make_report(false, false, 1);
    refused(render_import_batch_deterministic_dual_text(
                {formal_report, serial}, {1, 4}),
            "FORMAL_ASSETS_PRESENT");
  }
  refused(render_import_batch_deterministic_dual_text(
              {serial, serial}, {1, 2}),
          "WORKERS_1_4_REQUIRED");
  {
    auto det = good;
    det.report.worker_counts = {1, 2};
    refused(render_import_batch_deterministic_dual_text(det),
            "WORKERS_1_4_REQUIRED");
  }
  {
    auto det = good;
    det.error = "IMPORT_BATCH_DETERMINISTIC_REPORT_FORGED";
    refused(render_import_batch_deterministic_dual_text(det),
            "DETERMINISTIC_REPORT_REFUSED");
  }
  {
    auto det = good;
    det.deterministic = !det.deterministic;
    refused(render_import_batch_deterministic_dual_text(det),
            "DETERMINISM_FLAG_DRIFT");
  }
  {
    auto det = good;
    det.deterministic_hash ^= 1;
    refused(render_import_batch_deterministic_dual_text(det),
            "DETERMINISTIC_HASH_DRIFT");
  }
  {
    auto det = good;
    det.report.hash ^= 1;
    refused(render_import_batch_deterministic_dual_text(det),
            "REPORT_HASH_DRIFT");
  }
  {
    // Footer forged with a consistent hash: still
    // refuses, the footer never lies.
    auto det = good;
    const std::size_t at = det.deterministic_text.rfind(
        "formal_assets_present=0 ");
    CHECK(at != std::string::npos);
    det.deterministic_text.replace(
        at, std::string("formal_assets_present=0 ").size(),
        "formal_assets_present=1 ");
    det.deterministic_hash =
        advance20_detail::fnv1a(det.deterministic_text);
    refused(render_import_batch_deterministic_dual_text(det),
            "FOOTER_DRIFT:deterministic");
  }
  {
    // One deterministic line shortened, hash fixed up.
    auto det = good;
    det.deterministic_text.erase(10, 1);
    det.deterministic_hash =
        advance20_detail::fnv1a(det.deterministic_text);
    refused(render_import_batch_deterministic_dual_text(det),
            "LINE_SHAPE:deterministic");
  }
  {
    ImportBatchDeterministicDualTextConfig cfg;
    cfg.max_lines_per_text = 4;
    refused(render_import_batch_deterministic_dual_text(
                good, cfg),
            "TOO_MANY_LINES");
  }
}

}  // namespace

int main() {
  std::setbuf(stdout, nullptr);
  test_m9_dry_batch();
  test_m9_dry_batch_refusals();
  test_m10_cross_check();
  test_m10_cross_check_refusals();
  test_aicl_expanded_markers();
  test_aicl_expanded_marker_refusals();
  test_m11_dual_text();
  test_m11_dual_text_refusals();
  std::printf("advance28 checks=%d failures=%d\n", g_checks,
              g_failures);
  if (g_failures == 0)
    std::printf("ADVANCE28_TESTS_OK\n");
  return g_failures == 0 ? 0 : 1;
}
