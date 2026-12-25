// Shuttleforge M8-M11 advance, twenty-eighth cut
// (2026-12-26, based on advance27). Data-layer pieces
// only; M8 is not touched by this cut:
//
//  M9+: four-category regression dry batch --
//      run_vbv_four_category_dry_batch() replays N
//      labelled four-category sets (synthetic_static
//      / camera_motion / beach_v17 / camera_fresh_
//      rerender) through the advance27 runner as a
//      DRY batch: no encode and no render runs here
//      (dry_run=true, encode_runs=0, render_runs=0
//      written out; a batch asking for a non-dry run
//      refuses by name). The summary aggregates per
//      category (runs / held / guarantees true+false
//      counts); the fresh category's
//      guarantees_window_cap=false is asserted and
//      written out explicitly, never upgraded. The
//      legacy red 3031632 stays retained held=false
//      on every result, refusals included. Any batch
//      refusal (expectation mismatch included) is a
//      named refusal naming batch label + index +
//      the inner named error, with no half summary.
//      Hardware encode / real GPU NOT_VERIFIED.
//
//  M10+: audit JSON x batch export index cross-check
//      -- cross_check_av_offset_svg_batch_audit_
//      index() parses BOTH artifacts (advance27
//      tamper audit JSON and advance22 batch index
//      JSON, strict parser, exact key sets) and
//      cross-checks them document by document
//      against each other and against the export
//      entries: id / file / index_position, audit
//      expected_hash+expected_bytes vs index
//      hash+bytes vs entry hash+bytes, audit match
//      flag vs actual hash/bytes, exactly one
//      mismatched document and it is the localized
//      one, counts / total_bytes / stages /
//      tamper_error shape. The audit JSON carries no
//      peak field, so peak is cross-checked where it
//      lives: index peak_ms / peak_t_s /
//      peak_bucket_index / label vs the export entry
//      and vs the label's own "<peak>ms @ <t>s" tail
//      (peak_bucket_index_rederived=false: the peak
//      is never re-derived from SVG bytes here).
//      Artifact hashes (audit fnv1a, export hash) are
//      re-derived last so a forged field is named by
//      the cross-check first. Any inconsistency
//      refuses by name with rows/lines empty -- no
//      half-finished cross-check. Pure data; real
//      vsync/GPU/audio NOT_VERIFIED.
//
//  AICL+: expanded markers in panel text --
//      render_aicl_panel_expanded_marker_text()
//      renders the panel rows as fixed-width text
//      with an explicit expansion marker per row
//      line: [v] expanded, [>] collapsed, beside the
//      focus/selection glyphs. The advance27
//      expansion diff is folded in as diff lines
//      naming fields=expanded per change, and the
//      two are cross-validated: every change's
//      fields must be exactly ["expanded"], its
//      after_expanded must agree with the rendered
//      expanded set, its cause must match the
//      transition direction, the diff summary lists
//      must agree with the changes, and merged
//      changed rows must carry the "expanded" field
//      exactly for the changed ids. Unknown /
//      duplicate expanded ids and any inconsistency
//      refuse by name with no text. AiPolicy is
//      never widened (a widened claim refuses), A3
//      online channel still unauthorized, not done,
//      no GUI.
//
//  M11+: deterministic report console dual text --
//      render_import_batch_deterministic_dual_text()
//      renders the advance27 full report text and
//      deterministic text side by side at fixed
//      column width (column = report width, no
//      truncation), LCS-aligned so common lines pair
//      up (marked =) and live-order-only / exclusion-
//      marker lines stand alone against a blank
//      column (marked !). Both texts are re-validated
//      first (workers=1,4, uniform line width, fnv1a
//      hash of each text, footer last line); a
//      nonzero formal count at either layer refuses
//      by name with no text, and the dual footer
//      carries formal_assets_present=0 as its last
//      line. Pure text; real GPU NOT_VERIFIED.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance27.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Four-category regression dry batch.
inline constexpr std::size_t
    kVbvFourCategoryDryBatchMaxBatches = 64;

struct VbvFourCategoryDryBatchInput {
  std::string label;  // unique, named in refusals
  std::vector<VbvMultiContentRegressionCase> cases;
  // This layer never encodes/renders: a non-dry
  // request refuses by name instead of pretending.
  bool dry_run = true;
};

struct VbvFourCategoryDryCategorySummary {
  std::string category;
  std::int64_t runs = 0;
  std::int64_t held = 0;
  std::int64_t guarantees_true = 0;
  std::int64_t guarantees_false = 0;
};

struct VbvFourCategoryDryBatch {
  std::string error;  // "" when every batch passed
  std::vector<VbvFourCategoryRegression> runs;
  std::vector<std::string> batch_labels;
  std::int64_t batch_count = 0;
  std::int64_t case_runs = 0;  // 4 * batch_count
  // Fixed category order: synthetic_static,
  // camera_motion, beach_v17, camera_fresh_rerender.
  std::vector<VbvFourCategoryDryCategorySummary>
      category_summaries;
  bool passed = false;
  bool dry_run = true;
  std::int64_t encode_runs = 0;
  std::int64_t render_runs = 0;
  // Legacy red record, retained on every result.
  std::int64_t legacy_failure_window_bps =
      kVbvPeakAnchorLegacyFailureWindowBps;
  bool legacy_held = false;  // 3031632 > 3000000 cap
  bool legacy_retained = true;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Replay labelled four-category sets dry and
// summarize. All-or-nothing: the first refusing
// batch refuses the whole batch run by name (batch
// label + index + inner error, expectation mismatch
// included) and no partial summary is returned.
inline VbvFourCategoryDryBatch
run_vbv_four_category_dry_batch(
    const std::vector<VbvFourCategoryDryBatchInput>&
        inputs) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  VbvFourCategoryDryBatch out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.runs.clear();
    out.batch_labels.clear();
    out.batch_count = 0;
    out.case_runs = 0;
    out.category_summaries.clear();
    out.passed = false;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "M9_REGRESSION_FOUR_CATEGORY_DRY_BATCH_";
  if (inputs.empty())
    return refuse(prefix + "NO_BATCHES");
  if (inputs.size() > kVbvFourCategoryDryBatchMaxBatches)
    return refuse(prefix + "TOO_MANY_BATCHES:batches=" +
                  std::to_string(inputs.size()) + ":max=" +
                  std::to_string(
                      kVbvFourCategoryDryBatchMaxBatches));
  std::set<std::string> labels;
  for (std::size_t i = 0; i < inputs.size(); ++i) {
    const VbvFourCategoryDryBatchInput& in = inputs[i];
    if (in.label.empty() || in.label.size() > 64 ||
        advance22_detail::has_control_char(in.label))
      return refuse(prefix + "LABEL_INVALID:index=" +
                    std::to_string(i) + ":label=" + in.label);
    if (!labels.insert(in.label).second)
      return refuse(prefix + "LABEL_DUPLICATE:label=" +
                    in.label);
    if (!in.dry_run)
      return refuse(prefix + "DRY_RUN_REQUIRED:batch=" +
                    in.label + ":index=" +
                    std::to_string(i) +
                    ":this layer never encodes/renders");
  }

  const std::vector<std::string> categories = {
      "synthetic_static", "camera_motion", "beach_v17",
      kVbvFreshCameraCategory};
  std::vector<VbvFourCategoryDryCategorySummary> summaries;
  for (const std::string& category : categories) {
    VbvFourCategoryDryCategorySummary s;
    s.category = category;
    summaries.push_back(s);
  }
  std::vector<VbvFourCategoryRegression> runs;
  std::vector<std::string> lines;
  for (std::size_t i = 0; i < inputs.size(); ++i) {
    const VbvFourCategoryDryBatchInput& in = inputs[i];
    VbvFourCategoryRegression run =
        run_vbv_four_category_regression(in.cases);
    if (!run.ok())
      return refuse(prefix + "BATCH_REFUSED:batch=" +
                    in.label + ":index=" + std::to_string(i) +
                    ":" + run.error);
    if (!run.passed || run.category_count != 4 ||
        !run.fresh_category_present ||
        run.regression.cases.size() != 4)
      return refuse(prefix + "BATCH_SHAPE:batch=" + in.label +
                    ":index=" + std::to_string(i));
    if (run.legacy_failure_window_bps != 3'031'632 ||
        run.legacy_held || !run.legacy_retained)
      return refuse(prefix + "LEGACY_DRIFT:batch=" +
                    in.label + ":legacy_failure_window_bps=" +
                    std::to_string(
                        run.legacy_failure_window_bps) +
                    ":legacy_held=" +
                    bool_name(run.legacy_held) +
                    ":legacy_retained=" +
                    bool_name(run.legacy_retained) +
                    ":expected=3031632/false/true");
    for (const VbvMultiContentRegressionCaseResult& r :
         run.regression.cases) {
      const bool guarantees =
          r.recommendation.recommendation
              .guarantees_window_cap;
      // Written out, never upgraded: the fresh row
      // held its measured window but guarantees
      // nothing.
      if (r.category == kVbvFreshCameraCategory &&
          guarantees)
        return refuse(prefix +
                      "FRESH_GUARANTEES_TRUE:batch=" +
                      in.label + ":case=" + r.id +
                      ":guarantees_window_cap=true"
                      ":expected=false");
      for (VbvFourCategoryDryCategorySummary& s : summaries) {
        if (s.category != r.category) continue;
        ++s.runs;
        if (r.held) ++s.held;
        if (guarantees)
          ++s.guarantees_true;
        else
          ++s.guarantees_false;
      }
    }
    lines.push_back(
        "M9_REGRESSION_FOUR_CATEGORY_DRY_BATCH_RUN batch=" +
        in.label + " index=" + std::to_string(i) +
        " cases=4 categories=4 passed=true dry_run=true"
        " encode_runs=0 render_runs=0"
        " fresh_guarantees_window_cap=false"
        " legacy_failure_window_bps=3031632"
        " legacy_held=false legacy_retained=true hash=" +
        advance21_detail::hex64(run.hash));
    runs.push_back(std::move(run));
  }

  out.runs = std::move(runs);
  for (const VbvFourCategoryDryBatchInput& in : inputs)
    out.batch_labels.push_back(in.label);
  out.batch_count = static_cast<std::int64_t>(inputs.size());
  out.case_runs = out.batch_count * 4;
  out.category_summaries = summaries;
  out.passed = true;
  out.lines = lines;
  for (const VbvFourCategoryDryCategorySummary& s :
       summaries) {
    std::string line =
        "M9_REGRESSION_FOUR_CATEGORY_DRY_CATEGORY"
        " category=" +
        s.category + " runs=" + std::to_string(s.runs) +
        " held=" + std::to_string(s.held) +
        " guarantees_window_cap_true=" +
        std::to_string(s.guarantees_true) +
        " guarantees_window_cap_false=" +
        std::to_string(s.guarantees_false);
    if (s.category == kVbvFreshCameraCategory)
      line += " guarantees_window_cap=false";
    out.lines.push_back(line);
  }
  out.lines.push_back(
      "M9_REGRESSION_FOUR_CATEGORY_DRY_BATCH batches=" +
      std::to_string(out.batch_count) +
      " case_runs=" + std::to_string(out.case_runs) +
      " categories=4 passed=true dry_run=true"
      " encode_runs=0 render_runs=0"
      " fresh_guarantees_window_cap=false"
      " legacy_failure_window_bps=3031632"
      " legacy_held=false legacy_retained=true"
      " hardware_encode=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  for (std::size_t i = 0; i < out.runs.size(); ++i) {
    h = hash_str(h, out.batch_labels[i]);
    h = hash_mix(h, out.runs[i].hash);
  }
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Audit JSON x batch export index cross-check.
struct AvOffsetSvgBatchAuditIndexCrossCheckRow {
  std::string id;
  std::string file_name;
  std::int64_t index_position = -1;
  std::uint64_t hash = 0;  // audit expected == index ==
                           // entry, cross-checked
  std::int64_t bytes = 0;  // audit expected == index ==
                           // entry, cross-checked
  double peak_ms = 0.0;    // index == entry (3dp) ==
                           // label tail (2dp)
  double peak_t_s = 0.0;
  std::int64_t peak_bucket_index = -1;  // index == entry
  bool audit_match = false;  // audit row match flag
  bool localized = false;
};

struct AvOffsetSvgBatchAuditIndexCrossCheck {
  std::string error;  // "" when both artifacts agree
  std::vector<AvOffsetSvgBatchAuditIndexCrossCheckRow>
      rows;  // empty on refusal, never partial
  std::int64_t document_count = 0;
  std::int64_t hash_checked = 0;
  std::int64_t peak_checked = 0;
  std::int64_t mismatched = 0;
  std::int64_t unaffected = 0;
  std::string localized_id;
  std::int64_t localized_index_position = -1;
  std::int64_t total_bytes = 0;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Cross-check one advance27 audit JSON against the
// batch export index (exported.index_json) and the
// export entries, document by document. See the cut
// header for exactly what is (and is not) checked;
// any inconsistency refuses by name naming document
// + field + both values, rows/lines empty.
inline AvOffsetSvgBatchAuditIndexCrossCheck
cross_check_av_offset_svg_batch_audit_index(
    const AvOffsetSvgBatchTamperAuditJson& audit,
    const AvOffsetSvgBatchExport& exported) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  using advance23_detail::JsonValue;
  AvOffsetSvgBatchAuditIndexCrossCheck out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.rows.clear();
    out.document_count = 0;
    out.hash_checked = 0;
    out.peak_checked = 0;
    out.mismatched = 0;
    out.unaffected = 0;
    out.localized_id.clear();
    out.localized_index_position = -1;
    out.total_bytes = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "M10_SVG_BATCH_AUDIT_INDEX_CROSS_CHECK_";
  if (!audit.ok())
    return refuse(prefix + "AUDIT_REFUSED:" + audit.error);
  if (!exported.ok())
    return refuse(prefix + "EXPORT_REFUSED:" +
                  exported.error);
  if (audit.json.empty() || exported.index_json.empty())
    return refuse(prefix + "ARTIFACT_EMPTY:audit_bytes=" +
                  std::to_string(audit.json.size()) +
                  ":index_bytes=" +
                  std::to_string(exported.index_json.size()));
  if (audit.json.size() > kAvOffsetSvgBatchIndexMaxBytes ||
      exported.index_json.size() >
          kAvOffsetSvgBatchIndexMaxBytes)
    return refuse(prefix + "ARTIFACT_TOO_LARGE:audit_bytes=" +
                  std::to_string(audit.json.size()) +
                  ":index_bytes=" +
                  std::to_string(exported.index_json.size()) +
                  ":max=" +
                  std::to_string(
                      kAvOffsetSvgBatchIndexMaxBytes));

  JsonValue audit_root;
  {
    advance23_detail::JsonParser parser(audit.json);
    if (!parser.parse(audit_root))
      return refuse(prefix + "AUDIT_JSON_INVALID:" +
                    parser.error);
  }
  JsonValue index_root;
  {
    advance23_detail::JsonParser parser(
        exported.index_json);
    if (!parser.parse(index_root))
      return refuse(prefix + "INDEX_JSON_INVALID:" +
                    parser.error);
  }
  auto exact_keys = [&prefix](
                        const JsonValue& object,
                        const std::vector<const char*>& keys,
                        const char* where) -> std::string {
    if (object.type != JsonValue::Type::Object)
      return prefix + "NOT_OBJECT:" + where;
    const std::string err =
        advance23_detail::exact_keys_error(object, keys);
    if (!err.empty()) return prefix + err + ":" + where;
    return "";
  };
  std::string err = exact_keys(
      audit_root,
      {"schema", "document_count", "localized",
       "mismatched", "unaffected", "tamper_error", "stages",
       "audit", "verify_hash",
       "peak_bucket_index_rederived", "real_gpu"},
      "audit");
  if (!err.empty()) return refuse(err);
  err = exact_keys(index_root,
                   {"schema", "document_count", "total_bytes",
                    "documents", "real_gpu"},
                   "index");
  if (!err.empty()) return refuse(err);

  auto get_string = [](const JsonValue& object,
                       const char* key,
                       std::string& value) {
    const JsonValue* v = object.find(key);
    if (v == nullptr || v->type != JsonValue::Type::String)
      return false;
    value = v->str;
    return true;
  };
  auto get_int = [](const JsonValue& object, const char* key,
                    std::int64_t& value) {
    const JsonValue* v = object.find(key);
    return v != nullptr && v->is_integer(value);
  };
  auto parse_hex64 = [](const std::string& text,
                        std::uint64_t& value) {
    if (text.size() != 16) return false;
    value = 0;
    for (const char ch : text) {
      value <<= 4;
      if (ch >= '0' && ch <= '9')
        value |= static_cast<std::uint64_t>(ch - '0');
      else if (ch >= 'a' && ch <= 'f')
        value |= static_cast<std::uint64_t>(ch - 'a' + 10);
      else
        return false;
    }
    return true;
  };

  std::string audit_schema;
  std::string index_schema;
  std::string audit_gpu;
  std::string index_gpu;
  if (!get_string(audit_root, "schema", audit_schema) ||
      audit_schema != kAvOffsetSvgBatchTamperAuditSchema)
    return refuse(prefix + "AUDIT_SCHEMA_UNEXPECTED:schema=" +
                  audit_schema + ":expected=" +
                  kAvOffsetSvgBatchTamperAuditSchema);
  if (!get_string(index_root, "schema", index_schema) ||
      index_schema != kAvOffsetSvgBatchIndexSchema)
    return refuse(prefix + "INDEX_SCHEMA_UNEXPECTED:schema=" +
                  index_schema + ":expected=" +
                  kAvOffsetSvgBatchIndexSchema);
  if (!get_string(audit_root, "real_gpu", audit_gpu) ||
      audit_gpu != "NOT_VERIFIED" ||
      !get_string(index_root, "real_gpu", index_gpu) ||
      index_gpu != "NOT_VERIFIED")
    return refuse(prefix + "REAL_GPU_CLAIM:audit=" + audit_gpu +
                  ":index=" + index_gpu +
                  ":expected=NOT_VERIFIED");
  const JsonValue* rederived =
      audit_root.find("peak_bucket_index_rederived");
  if (rederived == nullptr ||
      rederived->type != JsonValue::Type::Bool ||
      rederived->boolean)
    return refuse(prefix +
                  "PEAK_REDERIVED_CLAIM:expected=false");

  std::int64_t audit_count = -1;
  std::int64_t index_count = -1;
  std::int64_t index_total_bytes = -1;
  std::int64_t audit_mismatched = -1;
  std::int64_t audit_unaffected = -1;
  if (!get_int(audit_root, "document_count", audit_count) ||
      !get_int(index_root, "document_count", index_count) ||
      !get_int(index_root, "total_bytes",
               index_total_bytes) ||
      !get_int(audit_root, "mismatched", audit_mismatched) ||
      !get_int(audit_root, "unaffected", audit_unaffected))
    return refuse(prefix + "COUNT_FIELD_INVALID");
  const JsonValue& audit_rows = *audit_root.find("audit");
  const JsonValue& index_docs = *index_root.find("documents");
  if (audit_rows.type != JsonValue::Type::Array ||
      index_docs.type != JsonValue::Type::Array)
    return refuse(prefix + "ROWS_NOT_ARRAY");
  const std::int64_t documents =
      static_cast<std::int64_t>(audit_rows.items.size());
  if (documents < 2 ||
      audit_count != documents ||
      index_count != documents ||
      static_cast<std::int64_t>(index_docs.items.size()) !=
          documents ||
      static_cast<std::int64_t>(exported.entries.size()) !=
          documents ||
      audit.document_count != documents)
    return refuse(prefix + "DOCUMENT_COUNT_MISMATCH:audit_json=" +
                  std::to_string(audit_count) +
                  ":audit_rows=" + std::to_string(documents) +
                  ":index_json=" +
                  std::to_string(index_count) +
                  ":index_documents=" +
                  std::to_string(index_docs.items.size()) +
                  ":export_entries=" +
                  std::to_string(exported.entries.size()) +
                  ":audit_struct=" +
                  std::to_string(audit.document_count));
  if (audit_mismatched != 1 ||
      audit_unaffected != documents - 1 ||
      audit.mismatched != audit_mismatched ||
      audit.unaffected != audit_unaffected)
    return refuse(prefix + "MISMATCH_COUNT_MISMATCH:audit_json="
                  "mismatched=" +
                  std::to_string(audit_mismatched) +
                  ":unaffected=" +
                  std::to_string(audit_unaffected) +
                  ":audit_struct_mismatched=" +
                  std::to_string(audit.mismatched) +
                  ":documents=" + std::to_string(documents) +
                  ":expected=mismatched1");

  // Localized block vs audit struct.
  const JsonValue& localized = *audit_root.find("localized");
  err = exact_keys(localized,
                   {"id", "file", "path", "index_position"},
                   "audit.localized");
  if (!err.empty()) return refuse(err);
  std::string localized_id;
  std::string localized_file;
  std::string localized_path;
  std::int64_t localized_pos = -1;
  if (!get_string(localized, "id", localized_id) ||
      !get_string(localized, "file", localized_file) ||
      !get_string(localized, "path", localized_path) ||
      !get_int(localized, "index_position", localized_pos) ||
      localized_id != audit.localized_id ||
      localized_file != audit.localized_file ||
      localized_path != audit.localized_path ||
      localized_pos != audit.localized_index_position ||
      localized_pos < 0 || localized_pos >= documents)
    return refuse(prefix + "LOCALIZED_MISMATCH:json_id=" +
                  localized_id + ":struct_id=" +
                  audit.localized_id + ":json_index_position=" +
                  std::to_string(localized_pos) +
                  ":struct_index_position=" +
                  std::to_string(
                      audit.localized_index_position));
  std::string tamper_error;
  const std::string want_tamper =
      "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:" + localized_id;
  if (!get_string(audit_root, "tamper_error", tamper_error) ||
      tamper_error.rfind(want_tamper, 0) != 0)
    return refuse(prefix + "TAMPER_ERROR_UNEXPECTED:expected=" +
                  want_tamper + ":actual=" + tamper_error);
  const JsonValue& stages = *audit_root.find("stages");
  const std::vector<std::string> want_stages = {
      "export",       "verify_clean", "document_tamper",
      "verify_refused", "localized",  "document_restore",
      "verify_restored"};
  bool stages_ok =
      stages.type == JsonValue::Type::Array &&
      stages.items.size() == want_stages.size();
  for (std::size_t i = 0; stages_ok && i < want_stages.size();
       ++i)
    stages_ok = stages.items[i].type ==
                    JsonValue::Type::String &&
                stages.items[i].str == want_stages[i];
  if (!stages_ok)
    return refuse(prefix + "STAGES_UNEXPECTED");
  std::string verify_hash_text;
  std::uint64_t verify_hash = 0;
  if (!get_string(audit_root, "verify_hash",
                  verify_hash_text) ||
      !parse_hex64(verify_hash_text, verify_hash))
    return refuse(prefix + "VERIFY_HASH_FORMAT:verify_hash=" +
                  verify_hash_text);

  std::vector<AvOffsetSvgBatchAuditIndexCrossCheckRow> rows;
  std::int64_t sum_bytes = 0;
  std::int64_t mismatched_seen = 0;
  std::set<std::string> ids;
  for (std::int64_t i = 0; i < documents; ++i) {
    const JsonValue& a =
        audit_rows.items[static_cast<std::size_t>(i)];
    const JsonValue& d =
        index_docs.items[static_cast<std::size_t>(i)];
    const AvOffsetSvgBatchEntry& e =
        exported.entries[static_cast<std::size_t>(i)];
    const std::string at =
        ":index=" + std::to_string(i) + ":id=" + e.id;
    err = exact_keys(a,
                     {"id", "file", "path", "index_position",
                      "match", "expected_hash", "actual_hash",
                      "expected_bytes", "actual_bytes"},
                     "audit.audit[]");
    if (!err.empty()) return refuse(err + at);
    err = exact_keys(d,
                     {"id", "file", "bytes", "hash", "peak_ms",
                      "peak_t_s", "peak_bucket_index",
                      "label"},
                     "index.documents[]");
    if (!err.empty()) return refuse(err + at);

    std::string a_id, a_file, a_path, a_expected_hash_text,
        a_actual_hash_text;
    std::string d_id, d_file, d_hash_text, d_label;
    std::int64_t a_pos = -1, a_expected_bytes = -1,
                 a_actual_bytes = -1;
    std::int64_t d_bytes = -1, d_bucket = -1;
    const JsonValue* a_match = a.find("match");
    const JsonValue* d_peak_ms = d.find("peak_ms");
    const JsonValue* d_peak_t = d.find("peak_t_s");
    if (!get_string(a, "id", a_id) ||
        !get_string(a, "file", a_file) ||
        !get_string(a, "path", a_path) ||
        !get_string(a, "expected_hash",
                    a_expected_hash_text) ||
        !get_string(a, "actual_hash", a_actual_hash_text) ||
        !get_int(a, "index_position", a_pos) ||
        !get_int(a, "expected_bytes", a_expected_bytes) ||
        !get_int(a, "actual_bytes", a_actual_bytes) ||
        a_match == nullptr ||
        a_match->type != JsonValue::Type::Bool ||
        !get_string(d, "id", d_id) ||
        !get_string(d, "file", d_file) ||
        !get_string(d, "hash", d_hash_text) ||
        !get_string(d, "label", d_label) ||
        !get_int(d, "bytes", d_bytes) ||
        !get_int(d, "peak_bucket_index", d_bucket) ||
        d_peak_ms == nullptr ||
        d_peak_ms->type != JsonValue::Type::Number ||
        d_peak_t == nullptr ||
        d_peak_t->type != JsonValue::Type::Number)
      return refuse(prefix + "ROW_FIELD_INVALID" + at);
    if (!ids.insert(a_id).second)
      return refuse(prefix + "ID_DUPLICATE" + at);
    if (a_id != d_id || a_id != e.id || a_file != d_file ||
        a_file != e.file_name || a_pos != i)
      return refuse(prefix + "IDENTITY_MISMATCH" + at +
                    ":audit_id=" + a_id + ":index_id=" + d_id +
                    ":audit_file=" + a_file +
                    ":index_file=" + d_file +
                    ":entry_file=" + e.file_name +
                    ":audit_index_position=" +
                    std::to_string(a_pos));
    if (a_path.empty() ||
        advance22_detail::has_control_char(a_path) ||
        a_path.size() < a_file.size() ||
        a_path.compare(a_path.size() - a_file.size(),
                       a_file.size(), a_file) != 0)
      return refuse(prefix + "AUDIT_PATH_MISMATCH" + at +
                    ":path=" + a_path + ":file=" + a_file);

    std::uint64_t a_expected_hash = 0, a_actual_hash = 0,
                  d_hash = 0;
    if (!parse_hex64(a_expected_hash_text, a_expected_hash) ||
        !parse_hex64(a_actual_hash_text, a_actual_hash) ||
        !parse_hex64(d_hash_text, d_hash))
      return refuse(prefix + "HASH_FORMAT_INVALID" + at +
                    ":audit_expected=" + a_expected_hash_text +
                    ":index=" + d_hash_text);
    if (a_expected_hash != d_hash || d_hash != e.hash)
      return refuse(prefix + "HASH_MISMATCH" + at +
                    ":audit_expected_hash=" +
                    a_expected_hash_text +
                    ":index_hash=" + d_hash_text +
                    ":entry_hash=" +
                    advance21_detail::hex64(e.hash));
    if (a_expected_bytes != d_bytes || d_bytes != e.bytes ||
        d_bytes <= 0 || a_actual_bytes <= 0)
      return refuse(prefix + "BYTES_MISMATCH" + at +
                    ":audit_expected_bytes=" +
                    std::to_string(a_expected_bytes) +
                    ":index_bytes=" + std::to_string(d_bytes) +
                    ":entry_bytes=" + std::to_string(e.bytes) +
                    ":audit_actual_bytes=" +
                    std::to_string(a_actual_bytes));
    const bool match_consistent =
        a_match->boolean ==
        (a_actual_hash == a_expected_hash &&
         a_actual_bytes == a_expected_bytes);
    if (!match_consistent)
      return refuse(prefix + "AUDIT_MATCH_FLAG_INCONSISTENT" +
                    at + ":match=" +
                    bool_name(a_match->boolean) +
                    ":actual_hash=" + a_actual_hash_text +
                    ":expected_hash=" + a_expected_hash_text);
    const bool is_localized = i == localized_pos;
    if (is_localized &&
        (a_id != localized_id || a_file != localized_file ||
         a_path != localized_path || a_match->boolean))
      return refuse(prefix + "LOCALIZED_ROW_MISMATCH" + at +
                    ":localized_id=" + localized_id +
                    ":match=" + bool_name(a_match->boolean));
    if (!is_localized && !a_match->boolean)
      return refuse(prefix + "NEIGHBOUR_MISMATCHED" + at +
                    ":localized_id=" + localized_id);
    if (!a_match->boolean) ++mismatched_seen;

    // Peak: index vs entry vs label tail. The audit
    // JSON has no peak field; nothing is re-derived
    // from the SVG here.
    const double peak_ms = d_peak_ms->number;
    const double peak_t_s = d_peak_t->number;
    if (!std::isfinite(peak_ms) || !std::isfinite(peak_t_s) ||
        !std::isfinite(e.peak_ms) ||
        !std::isfinite(e.peak_t_s) || d_bucket < 0)
      return refuse(prefix + "PEAK_INVALID" + at +
                    ":index_peak_ms=" + fmt_fixed(peak_ms, 3) +
                    ":index_peak_t_s=" +
                    fmt_fixed(peak_t_s, 3) +
                    ":peak_bucket_index=" +
                    std::to_string(d_bucket));
    if (d_bucket != e.peak_bucket_index)
      return refuse(prefix + "PEAK_BUCKET_MISMATCH" + at +
                    ":index_peak_bucket_index=" +
                    std::to_string(d_bucket) +
                    ":entry_peak_bucket_index=" +
                    std::to_string(e.peak_bucket_index));
    if (std::abs(peak_ms - e.peak_ms) > 0.0006 ||
        std::abs(peak_t_s - e.peak_t_s) > 0.0006)
      return refuse(prefix + "PEAK_MISMATCH" + at +
                    ":index_peak_ms=" + fmt_fixed(peak_ms, 3) +
                    ":entry_peak_ms=" +
                    fmt_fixed(e.peak_ms, 3) +
                    ":index_peak_t_s=" +
                    fmt_fixed(peak_t_s, 3) +
                    ":entry_peak_t_s=" +
                    fmt_fixed(e.peak_t_s, 3));
    if (d_label != e.label || d_label.empty() ||
        advance22_detail::has_control_char(d_label))
      return refuse(prefix + "LABEL_MISMATCH" + at +
                    ":index_label=\"" + d_label +
                    "\":entry_label=\"" + e.label + "\"");
    double label_peak_ms = 0.0, label_peak_t_s = 0.0;
    if (!advance23_detail::parse_peak_label(
            d_label, label_peak_ms, label_peak_t_s))
      return refuse(prefix + "PEAK_LABEL_UNPARSEABLE" + at +
                    ":label=\"" + d_label + "\"");
    if (std::abs(label_peak_ms - peak_ms) > 0.0051 ||
        std::abs(label_peak_t_s - peak_t_s) > 0.0051)
      return refuse(prefix + "PEAK_LABEL_MISMATCH" + at +
                    ":index_peak_ms=" + fmt_fixed(peak_ms, 3) +
                    ":label_peak_ms=" +
                    fmt_fixed(label_peak_ms, 2) +
                    ":index_peak_t_s=" +
                    fmt_fixed(peak_t_s, 3) +
                    ":label_peak_t_s=" +
                    fmt_fixed(label_peak_t_s, 2));

    AvOffsetSvgBatchAuditIndexCrossCheckRow row;
    row.id = a_id;
    row.file_name = a_file;
    row.index_position = i;
    row.hash = d_hash;
    row.bytes = d_bytes;
    row.peak_ms = peak_ms;
    row.peak_t_s = peak_t_s;
    row.peak_bucket_index = d_bucket;
    row.audit_match = a_match->boolean;
    row.localized = is_localized;
    rows.push_back(row);
    sum_bytes += d_bytes;
  }
  if (mismatched_seen != 1)
    return refuse(prefix + "MISMATCHED_COUNT:count=" +
                  std::to_string(mismatched_seen) +
                  ":expected=1");
  if (sum_bytes != index_total_bytes ||
      index_total_bytes != exported.total_bytes)
    return refuse(prefix + "TOTAL_BYTES_MISMATCH:sum=" +
                  std::to_string(sum_bytes) +
                  ":index_total_bytes=" +
                  std::to_string(index_total_bytes) +
                  ":export_total_bytes=" +
                  std::to_string(exported.total_bytes));

  // Artifact hashes last: a forged field above is
  // named by the cross-check; a stale artifact hash
  // with otherwise-agreeing fields is named here.
  if (audit.hash != advance20_detail::fnv1a(audit.json))
    return refuse(prefix + "AUDIT_HASH_DRIFT:struct_hash=" +
                  advance21_detail::hex64(audit.hash) +
                  ":fnv1a_json=" +
                  advance21_detail::hex64(
                      advance20_detail::fnv1a(audit.json)));
  {
    std::uint64_t h = kHashSeed;
    for (const AvOffsetSvgBatchEntry& e : exported.entries) {
      h = hash_str(h, e.id);
      h = hash_mix(h, e.hash);
      h = hash_mix(h, static_cast<std::uint64_t>(e.bytes));
    }
    h = hash_str(h, exported.index_json);
    if (exported.hash != h)
      return refuse(prefix + "EXPORT_HASH_DRIFT:struct_hash=" +
                    advance21_detail::hex64(exported.hash) +
                    ":rederived=" +
                    advance21_detail::hex64(h));
  }

  out.rows = rows;
  out.document_count = documents;
  out.hash_checked = documents;
  out.peak_checked = documents;
  out.mismatched = mismatched_seen;
  out.unaffected = documents - mismatched_seen;
  out.localized_id = localized_id;
  out.localized_index_position = localized_pos;
  out.total_bytes = sum_bytes;
  for (const AvOffsetSvgBatchAuditIndexCrossCheckRow& row :
       rows)
    out.lines.push_back(
        "M10_SVG_BATCH_AUDIT_INDEX_CROSS_DOCUMENT id=" +
        row.id + " file=" + row.file_name +
        " index_position=" +
        std::to_string(row.index_position) +
        " hash=" + advance21_detail::hex64(row.hash) +
        " hash_match=true bytes=" +
        std::to_string(row.bytes) +
        " peak_ms=" + fmt_fixed(row.peak_ms, 3) +
        " peak_t_s=" + fmt_fixed(row.peak_t_s, 3) +
        " peak_bucket_index=" +
        std::to_string(row.peak_bucket_index) +
        " peak_match=true audit_match=" +
        bool_name(row.audit_match) +
        " localized=" + bool_name(row.localized));
  out.lines.push_back(
      "M10_SVG_BATCH_AUDIT_INDEX_CROSS_CHECK documents=" +
      std::to_string(documents) +
      " hash_checked=" + std::to_string(out.hash_checked) +
      " peak_checked=" + std::to_string(out.peak_checked) +
      " mismatched=" + std::to_string(out.mismatched) +
      " unaffected=" + std::to_string(out.unaffected) +
      " localized_id=" + localized_id +
      " localized_index_position=" +
      std::to_string(localized_pos) +
      " total_bytes=" + std::to_string(sum_bytes) +
      " verify_hash=" + verify_hash_text +
      " peak_bucket_index_rederived=false"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_str(h, audit.json);
  h = hash_str(h, exported.index_json);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// Sequence overload: render the advance27 audit JSON
// from the localization sequence, then cross-check
// it against that sequence's own export index.
inline AvOffsetSvgBatchAuditIndexCrossCheck
cross_check_av_offset_svg_batch_audit_index(
    const AvOffsetSvgBatchTamperLocalizationSequence& seq) {
  const AvOffsetSvgBatchTamperAuditJson audit =
      render_av_offset_svg_batch_tamper_localization_audit_json(
          seq);
  if (!audit.ok()) {
    AvOffsetSvgBatchAuditIndexCrossCheck out;
    out.error = "M10_SVG_BATCH_AUDIT_INDEX_CROSS_CHECK_"
                "AUDIT_RENDER_REFUSED:" +
                audit.error;
    return out;
  }
  return cross_check_av_offset_svg_batch_audit_index(
      audit, seq.exported);
}

// ============================ AICL+ =========================
// Expanded markers in panel text, diff fields=
// [expanded] folded in and cross-validated.
inline constexpr const char* kAiclPanelExpandedMarker =
    "[v]";
inline constexpr const char* kAiclPanelCollapsedMarker =
    "[>]";
inline constexpr int kAiclPanelExpandedMarkerMinWidth = 64;
inline constexpr int kAiclPanelExpandedMarkerMaxWidth = 200;

struct AiclPanelExpandedMarkerConfig {
  int width = 100;  // every line exactly this wide
  // A widened claim refuses; this layer never widens.
  bool ai_policy_widened = false;
};

struct AiclPanelExpandedMarkerRow {
  std::string id;
  bool expanded = false;
  std::string marker;  // [v] expanded / [>] collapsed
};

struct AiclPanelExpandedMarkerText {
  std::string error;  // "" when text is a full snapshot
  std::string text;   // empty on refusal, never partial
  std::int64_t line_count = 0;
  std::int64_t row_count = 0;
  std::int64_t expanded_count = 0;
  std::int64_t collapsed_count = 0;
  // Panel order, one per row.
  std::vector<AiclPanelExpandedMarkerRow> markers;
  std::vector<std::string> expanded_ids;  // panel order
  std::int64_t diff_expansion_changes = 0;
  // Always false: pure data, A3 stays unauthorized.
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over text bytes
  bool ok() const { return error.empty(); }
};

// Fixed-width panel text with expansion markers.
// Row layout (width W):
//   marker(3) space [> or space][* or space] space
//   id(20) space status(14) space class(6) space
//   tail(W-50)
// where marker is [v] for an expanded row and [>]
// for a collapsed one, >/* keep their advance21
// focus/selection meaning, and tail is the advance21
// "title detail [!error]" tail. Below the rows, one
// diff line per advance27 expansion change names
// fields=expanded with cause and before/after; the
// diff is cross-validated against the rendered
// expanded set (see cut header) and any illegal
// state refuses by name with no text.
inline AiclPanelExpandedMarkerText
render_aicl_panel_expanded_marker_text(
    const std::vector<AiclPanelRow>& rows,
    const std::string& selected_id,
    const std::string& focused_id,
    const std::vector<std::string>& expanded_ids,
    const AiclPanelExpansionDiff& diff = {},
    const AiclPanelExpandedMarkerConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  AiclPanelExpandedMarkerText out;
  out.row_count = static_cast<std::int64_t>(rows.size());
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.text.clear();
    out.line_count = 0;
    out.expanded_count = 0;
    out.collapsed_count = 0;
    out.markers.clear();
    out.expanded_ids.clear();
    out.diff_expansion_changes = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix = "AICL_PANEL_EXPANDED_MARKER_";
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:expanded marker text "
                  "never widens AiPolicy (A3 unauthorized)");
  if (diff.ai_policy_widened || diff.a3_online_authorized)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:diff claims "
                  "ai_policy_widened=" +
                  bool_name(diff.ai_policy_widened) +
                  " a3_online_authorized=" +
                  bool_name(diff.a3_online_authorized) +
                  ":expected=false/false");
  if (!diff.ok())
    return refuse(prefix + "DIFF_REFUSED:" + diff.error);
  if (cfg.width < kAiclPanelExpandedMarkerMinWidth ||
      cfg.width > kAiclPanelExpandedMarkerMaxWidth)
    return refuse(prefix + "WIDTH_INVALID:" +
                  std::to_string(cfg.width) + ":valid=" +
                  std::to_string(
                      kAiclPanelExpandedMarkerMinWidth) +
                  ".." +
                  std::to_string(
                      kAiclPanelExpandedMarkerMaxWidth));
  // Base cursor render validates rows / focus /
  // selection / control chars (advance21 rules).
  AiclPanelCursorTextConfig cursor_cfg;
  cursor_cfg.width = cfg.width;
  const AiclPanelCursorText base =
      render_aicl_panel_cursor_text(rows, selected_id,
                                    focused_id, cursor_cfg);
  if (!base.ok())
    return refuse(prefix + "CURSOR_REFUSED:" + base.error);

  std::set<std::string> row_ids;
  for (const AiclPanelRow& r : rows) row_ids.insert(r.id);
  std::set<std::string> expanded_set;
  for (const std::string& id : expanded_ids) {
    if (id.empty() ||
        advance22_detail::has_control_char(id))
      return refuse(prefix + "EXPANDED_ID_INVALID:id=" + id);
    if (!expanded_set.insert(id).second)
      return refuse(prefix + "EXPANDED_ID_DUPLICATE:id=" +
                    id);
    if (row_ids.count(id) == 0)
      return refuse(prefix + "EXPANDED_ID_UNKNOWN:id=" + id +
                    ":no such panel row");
  }

  // Diff cross-validation: fields exactly [expanded],
  // after-state agrees with the rendered set, cause
  // matches direction, summary lists agree.
  std::set<std::string> change_ids;
  std::set<std::string> want_added;
  std::set<std::string> want_pruned;
  std::set<std::string> want_collapsed;
  for (const AiclPanelExpansionChange& c :
       diff.expansion_changes) {
    if (c.fields != std::vector<std::string>{"expanded"})
      return refuse(prefix + "DIFF_FIELDS_UNEXPECTED:id=" +
                    c.id + ":fields_count=" +
                    std::to_string(c.fields.size()) +
                    ":expected=expanded");
    if (!change_ids.insert(c.id).second)
      return refuse(prefix + "DIFF_CHANGE_DUPLICATE:id=" +
                    c.id);
    if (c.before_expanded == c.after_expanded)
      return refuse(prefix + "DIFF_NO_TRANSITION:id=" + c.id +
                    ":before_expanded=" +
                    bool_name(c.before_expanded) +
                    ":after_expanded=" +
                    bool_name(c.after_expanded));
    const bool rendered_expanded =
        expanded_set.count(c.id) != 0;
    if (c.after_expanded != rendered_expanded)
      return refuse(prefix + "DIFF_AFTER_STATE_MISMATCH:id=" +
                    c.id + ":diff_after_expanded=" +
                    bool_name(c.after_expanded) +
                    ":rendered_expanded=" +
                    bool_name(rendered_expanded));
    if (c.after_expanded) {
      if (c.cause != "ENTER_EXPAND")
        return refuse(prefix + "DIFF_CAUSE_MISMATCH:id=" +
                      c.id + ":cause=" + c.cause +
                      ":expected=ENTER_EXPAND");
      want_added.insert(c.id);
    } else if (c.cause == "ENTER_TOGGLE_PRUNED") {
      want_pruned.insert(c.id);
      // A pruned row may have left the panel entirely;
      // a collapsed row must still be there to carry
      // its [>] marker.
    } else if (c.cause == "ENTER_COLLAPSE") {
      want_collapsed.insert(c.id);
      if (row_ids.count(c.id) == 0)
        return refuse(prefix + "DIFF_COLLAPSED_ROW_UNKNOWN:"
                               "id=" +
                      c.id + ":no such panel row");
    } else {
      return refuse(prefix + "DIFF_CAUSE_MISMATCH:id=" + c.id +
                    ":cause=" + c.cause +
                    ":expected=ENTER_TOGGLE_PRUNED or "
                    "ENTER_COLLAPSE");
    }
    if (c.event.empty() ||
        advance22_detail::has_control_char(c.event))
      return refuse(prefix + "DIFF_EVENT_INVALID:id=" + c.id);
  }
  auto same_set = [](const std::vector<std::string>& ids,
                     const std::set<std::string>& want) {
    if (ids.size() != want.size()) return false;
    std::set<std::string> got(ids.begin(), ids.end());
    return got == want;
  };
  if (!same_set(diff.expanded_added, want_added) ||
      !same_set(diff.expanded_removed_pruned, want_pruned) ||
      !same_set(diff.expanded_removed_collapsed,
                want_collapsed))
    return refuse(prefix +
                  "DIFF_SUMMARY_MISMATCH:added=" +
                  std::to_string(diff.expanded_added.size()) +
                  ":pruned=" +
                  std::to_string(
                      diff.expanded_removed_pruned.size()) +
                  ":collapsed=" +
                  std::to_string(
                      diff.expanded_removed_collapsed.size()) +
                  ":changes=" +
                  std::to_string(diff.expansion_changes.size()));
  // Merged changed rows carry "expanded" exactly for
  // the ids whose expansion moved.
  for (const AiclPanelRowChange& rc : diff.merged.changed) {
    const bool has_expanded =
        std::find(rc.fields.begin(), rc.fields.end(),
                  "expanded") != rc.fields.end();
    const bool moved = change_ids.count(rc.id) != 0;
    if (has_expanded && !moved)
      return refuse(prefix + "MERGED_FIELD_ORPHAN:id=" +
                    rc.id +
                    ":fields contains expanded but no "
                    "expansion change names it");
    if (moved && !has_expanded)
      return refuse(prefix + "MERGED_FIELD_MISSING:id=" +
                    rc.id +
                    ":expansion change without expanded "
                    "in merged fields");
  }

  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  const std::size_t tail_width = width - 50;
  std::vector<std::string> lines;
  for (const AiclPanelRow& r : rows) {
    const bool expanded = expanded_set.count(r.id) != 0;
    AiclPanelExpandedMarkerRow marker;
    marker.id = r.id;
    marker.expanded = expanded;
    marker.marker = expanded ? kAiclPanelExpandedMarker
                             : kAiclPanelCollapsedMarker;
    out.markers.push_back(marker);
    if (expanded) {
      ++out.expanded_count;
      out.expanded_ids.push_back(r.id);
    } else {
      ++out.collapsed_count;
    }
  }
  // Header/footer stay short enough that the marker
  // legend and the policy flags survive width=100
  // untruncated; focus/selection ids ride the
  // summary line (glyphs mark them in the rows).
  lines.push_back(fit_width(
      "AICL PANEL rows=" + std::to_string(rows.size()) +
          " expanded=" + std::to_string(out.expanded_count) +
          " collapsed=" +
          std::to_string(out.collapsed_count) +
          " markers=[v]=expanded,[>]=collapsed",
      width));
  lines.push_back(std::string(width, '-'));
  lines.push_back(fit_width(
      "[ ]   " + fit_width("ID", 20) + " " +
          fit_width("STATUS", 14) + " " +
          fit_width("CLASS", 6) + " TITLE/DETAIL/ERROR",
      width));
  for (std::size_t i = 0; i < rows.size(); ++i) {
    const AiclPanelRow& r = rows[i];
    std::string tail = r.title;
    if (!r.detail.empty()) tail += " " + r.detail;
    if (!r.error.empty()) tail += " !" + r.error;
    std::string line = out.markers[i].marker;
    line.push_back(' ');
    line.push_back(r.id == focused_id ? '>' : ' ');
    line.push_back(r.id == selected_id ? '*' : ' ');
    line.push_back(' ');
    line += fit_width(r.id, 20);
    line.push_back(' ');
    line += fit_width(r.status, 14);
    line.push_back(' ');
    line += fit_width(
        aicl_panel_status_class_name(r.status_class), 6);
    line.push_back(' ');
    line += fit_width(tail, tail_width);
    lines.push_back(line);
  }
  lines.push_back(std::string(width, '-'));
  if (diff.expansion_changes.empty()) {
    lines.push_back(fit_width(
        "diff_expansion_changes=0 fields=expanded", width));
  } else {
    for (const AiclPanelExpansionChange& c :
         diff.expansion_changes)
      lines.push_back(fit_width(
          std::string("diff ") +
              (c.after_expanded ? kAiclPanelExpandedMarker
                                : kAiclPanelCollapsedMarker) +
              " id=" + c.id +
              " fields=expanded cause=" + c.cause +
              " before_expanded=" +
              bool_name(c.before_expanded) +
              " after_expanded=" +
              bool_name(c.after_expanded),
          width));
  }
  lines.push_back(fit_width(
      "expanded=" + std::to_string(out.expanded_count) +
          " collapsed=" + std::to_string(out.collapsed_count) +
          " ai_policy_widened=false"
          " a3_online_authorized=false",
      width));
  for (const std::string& line : lines) {
    if (line.size() != width ||
        advance22_detail::has_control_char(line))
      return refuse(prefix + "LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(width));
    out.text += line;
    out.text += '\n';
  }
  out.line_count = static_cast<std::int64_t>(lines.size());
  out.diff_expansion_changes =
      static_cast<std::int64_t>(diff.expansion_changes.size());
  out.hash = advance20_detail::fnv1a(out.text);
  for (const AiclPanelExpandedMarkerRow& m : out.markers)
    out.lines.push_back(
        "AICL_PANEL_EXPANDED_MARKER id=" + m.id +
        " marker=" + m.marker +
        " expanded=" + bool_name(m.expanded));
  out.lines.push_back(
      "AICL_PANEL_EXPANDED_MARKER_TEXT rows=" +
      std::to_string(out.row_count) +
      " expanded=" + std::to_string(out.expanded_count) +
      " collapsed=" + std::to_string(out.collapsed_count) +
      " diff_expansion_changes=" +
      std::to_string(out.diff_expansion_changes) +
      " focus=" +
      (focused_id.empty() ? "none" : focused_id) +
      " selected=" +
      (selected_id.empty() ? "none" : selected_id) +
      " fields=expanded ai_policy_widened=false"
      " a3_online_authorized=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  return out;
}

// ============================ M11+ ==========================
// Deterministic report console dual text: full text
// and deterministic text side by side, LCS-aligned.
struct ImportBatchDeterministicDualTextConfig {
  // LCS alignment cap per text; real reports are
  // tens of lines.
  std::int64_t max_lines_per_text = 1024;
};

struct ImportBatchDeterministicDualText {
  std::string error;  // "" when the dual text rendered
  std::string text;   // empty on refusal, never partial
  std::int64_t line_count = 0;
  int column_width = 0;  // == report width, no truncation
  int total_width = 0;   // 2*column + 7
  std::int64_t full_line_count = 0;
  std::int64_t deterministic_line_count = 0;
  std::int64_t common_lines = 0;        // paired, marked =
  std::int64_t full_only_lines = 0;     // live order only
  std::int64_t deterministic_only_lines = 0;  // marker line
  bool deterministic = false;
  int formal_assets_present = 0;  // asserted 0
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over dual text
  bool ok() const { return error.empty(); }
};

// Render full | deterministic side by side. Both
// source texts are re-validated before any line is
// emitted; a nonzero formal count at either layer,
// a width/hash/footer drift, or a determinism-flag
// disagreement refuses by name with no text. The
// last line is the footer carrying
// formal_assets_present=0.
inline ImportBatchDeterministicDualText
render_import_batch_deterministic_dual_text(
    const ImportBatchDeterministicReport& det,
    const ImportBatchDeterministicDualTextConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchDeterministicDualText out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.text.clear();
    out.line_count = 0;
    out.column_width = 0;
    out.total_width = 0;
    out.full_line_count = 0;
    out.deterministic_line_count = 0;
    out.common_lines = 0;
    out.full_only_lines = 0;
    out.deterministic_only_lines = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "IMPORT_BATCH_DETERMINISTIC_DUAL_TEXT_";
  if (!det.ok())
    return refuse(prefix + "DETERMINISTIC_REPORT_REFUSED:" +
                  det.error);
  if (!det.report.ok())
    return refuse(prefix + "REPORT_REFUSED:" +
                  det.report.error);
  if (det.formal_assets_present != 0)
    return refuse(prefix + "FORMAL_ASSETS_PRESENT:"
                           "deterministic_report=" +
                  std::to_string(det.formal_assets_present) +
                  ":expected=0");
  if (det.report.formal_assets_present != 0)
    return refuse(prefix + "FORMAL_ASSETS_PRESENT:report=" +
                  std::to_string(
                      det.report.formal_assets_present) +
                  ":expected=0");
  if (det.report.worker_counts != std::vector<int>({1, 4}))
    return refuse(prefix + "WORKERS_1_4_REQUIRED:report_"
                           "worker_count=" +
                  std::to_string(
                      det.report.worker_counts.size()) +
                  ":expected=1,4");
  if (det.deterministic != det.report.deterministic)
    return refuse(prefix + "DETERMINISM_FLAG_DRIFT:"
                           "deterministic_report=" +
                  bool_name(det.deterministic) +
                  ":report=" +
                  bool_name(det.report.deterministic));
  if (det.report.text.empty() ||
      det.deterministic_text.empty())
    return refuse(prefix + "TEXT_EMPTY:full_bytes=" +
                  std::to_string(det.report.text.size()) +
                  ":deterministic_bytes=" +
                  std::to_string(det.deterministic_text.size()));
  if (det.report.hash !=
      advance20_detail::fnv1a(det.report.text))
    return refuse(prefix + "REPORT_HASH_DRIFT:struct_hash=" +
                  advance21_detail::hex64(det.report.hash) +
                  ":fnv1a_text=" +
                  advance21_detail::hex64(
                      advance20_detail::fnv1a(
                          det.report.text)));
  if (det.deterministic_hash !=
      advance20_detail::fnv1a(det.deterministic_text))
    return refuse(prefix +
                  "DETERMINISTIC_HASH_DRIFT:struct_hash=" +
                  advance21_detail::hex64(
                      det.deterministic_hash) +
                  ":fnv1a_text=" +
                  advance21_detail::hex64(
                      advance20_detail::fnv1a(
                          det.deterministic_text)));
  const std::vector<std::string> full_lines =
      advance26_detail::split_fixed_lines(det.report.text);
  const std::vector<std::string> det_lines =
      advance26_detail::split_fixed_lines(
          det.deterministic_text);
  if (cfg.max_lines_per_text < 1 ||
      static_cast<std::int64_t>(full_lines.size()) >
          cfg.max_lines_per_text ||
      static_cast<std::int64_t>(det_lines.size()) >
          cfg.max_lines_per_text)
    return refuse(prefix + "TOO_MANY_LINES:full_lines=" +
                  std::to_string(full_lines.size()) +
                  ":deterministic_lines=" +
                  std::to_string(det_lines.size()) +
                  ":max=" +
                  std::to_string(cfg.max_lines_per_text));
  if (static_cast<std::int64_t>(full_lines.size()) !=
          det.report.line_count ||
      static_cast<std::int64_t>(det_lines.size()) !=
          det.deterministic_line_count)
    return refuse(prefix + "LINE_COUNT_DRIFT:full_lines=" +
                  std::to_string(full_lines.size()) +
                  ":report_line_count=" +
                  std::to_string(det.report.line_count) +
                  ":deterministic_lines=" +
                  std::to_string(det_lines.size()) +
                  ":deterministic_line_count=" +
                  std::to_string(det.deterministic_line_count));
  const int column = det.report.width;
  if (column <= 0)
    return refuse(prefix + "WIDTH_INVALID:report_width=" +
                  std::to_string(column));
  auto check_lines = [&prefix, column](
                         const std::vector<std::string>& ls,
                         const char* which) -> std::string {
    for (std::size_t i = 0; i < ls.size(); ++i) {
      if (static_cast<int>(ls[i].size()) != column ||
          advance22_detail::has_control_char(ls[i]))
        return prefix + "LINE_SHAPE:" + which +
               ":index=" + std::to_string(i) +
               ":width=" + std::to_string(ls[i].size()) +
               ":expected=" + std::to_string(column);
    }
    if (ls.empty() ||
        ls.back().rfind("formal_assets_present=0 ", 0) != 0)
      return prefix + "FOOTER_DRIFT:" + which +
             ":last_line=\"" +
             (ls.empty() ? std::string() : ls.back()) + "\"";
    return "";
  };
  std::string err = check_lines(full_lines, "full");
  if (!err.empty()) return refuse(err);
  err = check_lines(det_lines, "deterministic");
  if (!err.empty()) return refuse(err);

  // LCS alignment (tie-break: common, then full-only,
  // then deterministic-only; fully deterministic).
  const std::size_t n = full_lines.size();
  const std::size_t m = det_lines.size();
  std::vector<std::vector<int>> lcs(
      n + 1, std::vector<int>(m + 1, 0));
  for (std::size_t i = n; i-- > 0;)
    for (std::size_t j = m; j-- > 0;)
      lcs[i][j] = full_lines[i] == det_lines[j]
                      ? lcs[i + 1][j + 1] + 1
                      : std::max(lcs[i + 1][j],
                                 lcs[i][j + 1]);
  struct Pair {
    std::int64_t full_at;  // -1 = blank column
    std::int64_t det_at;
  };
  std::vector<Pair> pairs;
  std::size_t i = 0, j = 0;
  while (i < n && j < m) {
    if (full_lines[i] == det_lines[j]) {
      pairs.push_back({static_cast<std::int64_t>(i),
                       static_cast<std::int64_t>(j)});
      ++i;
      ++j;
    } else if (lcs[i + 1][j] >= lcs[i][j + 1]) {
      pairs.push_back({static_cast<std::int64_t>(i), -1});
      ++i;
    } else {
      pairs.push_back({-1, static_cast<std::int64_t>(j)});
      ++j;
    }
  }
  while (i < n) {
    pairs.push_back({static_cast<std::int64_t>(i), -1});
    ++i;
  }
  while (j < m) {
    pairs.push_back({-1, static_cast<std::int64_t>(j)});
    ++j;
  }

  const std::size_t col = static_cast<std::size_t>(column);
  const std::size_t total = col * 2 + 7;
  const std::string blank(col, ' ');
  std::vector<std::string> lines;
  lines.push_back(fit_width(
      "M11 DETERMINISTIC DUAL TEXT"
      " full=live_order_included"
      " deterministic=progress_live_order_excluded"
      " workers=1,4 deterministic=" +
          std::string(bool_name(det.deterministic)),
      total));
  lines.push_back(fit_width("FULL REPORT", col) + " | " +
                  fit_width("DETERMINISTIC REPORT", col) +
                  " | =");
  lines.push_back(std::string(total, '-'));
  for (const Pair& p : pairs) {
    const std::string& left =
        p.full_at >= 0
            ? full_lines[static_cast<std::size_t>(p.full_at)]
            : blank;
    const std::string& right =
        p.det_at >= 0
            ? det_lines[static_cast<std::size_t>(p.det_at)]
            : blank;
    const bool common = p.full_at >= 0 && p.det_at >= 0;
    if (common)
      ++out.common_lines;
    else if (p.full_at >= 0)
      ++out.full_only_lines;
    else
      ++out.deterministic_only_lines;
    lines.push_back(left + " | " + right + " | " +
                    (common ? "=" : "!"));
  }
  lines.push_back(fit_width(
      "formal_assets_present=0 deterministic=" +
          std::string(bool_name(det.deterministic)) +
          " full_lines=" + std::to_string(n) +
          " deterministic_lines=" + std::to_string(m) +
          " common_lines=" +
          std::to_string(out.common_lines) +
          " full_only_lines=" +
          std::to_string(out.full_only_lines) +
          " deterministic_only_lines=" +
          std::to_string(out.deterministic_only_lines),
      total));
  for (const std::string& line : lines) {
    if (line.size() != total ||
        advance22_detail::has_control_char(line))
      return refuse(prefix + "DUAL_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(total));
    out.text += line;
    out.text += '\n';
  }
  out.line_count = static_cast<std::int64_t>(lines.size());
  out.column_width = column;
  out.total_width = static_cast<int>(total);
  out.full_line_count = static_cast<std::int64_t>(n);
  out.deterministic_line_count =
      static_cast<std::int64_t>(m);
  out.deterministic = det.deterministic;
  out.formal_assets_present = 0;
  out.hash = advance20_detail::fnv1a(out.text);
  out.lines.push_back(
      "M11_DETERMINISTIC_DUAL_TEXT column_width=" +
      std::to_string(column) +
      " total_width=" + std::to_string(total) +
      " full_lines=" + std::to_string(n) +
      " deterministic_lines=" + std::to_string(m) +
      " common_lines=" + std::to_string(out.common_lines) +
      " full_only_lines=" +
      std::to_string(out.full_only_lines) +
      " deterministic_only_lines=" +
      std::to_string(out.deterministic_only_lines) +
      " deterministic=" + bool_name(det.deterministic) +
      " report_hash=" +
      advance21_detail::hex64(det.report.hash) +
      " deterministic_hash=" +
      advance21_detail::hex64(det.deterministic_hash) +
      " dual_hash=" + advance21_detail::hex64(out.hash) +
      " formal_assets_present=0");
  return out;
}

// Reports overload: advance27 deterministic report
// first (its formal/worker gates refuse by name),
// then the dual text above.
inline ImportBatchDeterministicDualText
render_import_batch_deterministic_dual_text(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchVerdictProgressDeterminismReportConfig&
        report_cfg = {},
    const ImportBatchCanonicalConfig& canonical_cfg = {},
    const ImportBatchDeterministicDualTextConfig& cfg = {}) {
  const ImportBatchDeterministicReport det =
      render_import_batch_deterministic_report(
          reports, worker_counts, report_cfg, canonical_cfg);
  if (!det.ok()) {
    ImportBatchDeterministicDualText out;
    out.error = "IMPORT_BATCH_DETERMINISTIC_DUAL_TEXT_"
                "DETERMINISTIC_REPORT_REFUSED:" +
                det.error;
    return out;
  }
  return render_import_batch_deterministic_dual_text(det,
                                                     cfg);
}

}  // namespace wf::milestone
