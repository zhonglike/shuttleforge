// Shuttleforge M8-M11 advance, twenty-second cut
// (2026-12-26, based on advance21). Data-layer pieces
// only:
//
//  M9+: multi-content recommender regression set --
//      vbv_multi_content_regression_cases() is a
//      three-category table (synthetic_static /
//      camera_motion / beach_v17) built only from
//      already-measured rows, each row naming its
//      source. Static and camera-motion sources report
//      a per-frame complexity RANGE, not a mean/peak
//      pair, so those probes use the measured range
//      endpoints (lo as probe mean, hi as probe peak)
//      and say so in probe_kind; no mean is invented.
//      Beach v17 carries the reported exact mean
//      6.167257 / peak 29.717791. run_vbv_multi_
//      content_regression() replays the peak-anchored
//      recommender plus the measured observation of
//      the recommended profile per category and
//      compares profile / band / high-peak / fallback
//      / guarantee / held against the table: an
//      expectation mismatch is a passed=false verdict
//      naming case+field+expected+actual, shape
//      problems are named refusals. The legacy red
//      3031632bps (mean-only tight_2p5m, held=false)
//      is retained on every result and line set. No
//      encode runs in this layer; observations are
//      measured values replayed at unit level.
//      Hardware encode / real GPU NOT_VERIFIED.
//
//  M10+: SVG report batch export --
//      export_av_offset_svg_batch() validates every
//      advance21 full-film peak-annotated document
//      first (id / file name shape, duplicates,
//      document refusal, XML shape, finite peak),
//      then writes all documents plus a fixed-key-
//      order summary index JSON (per document: id,
//      file, bytes, FNV-1a hash of the SVG bytes,
//      peak_ms / peak_t_s / peak_bucket_index, label).
//      Any refusal writes nothing: targets must not
//      pre-exist, documents land via temp file +
//      rename, the index lands last, and an I/O
//      failure removes everything this call created
//      (no half-finished batch, no orphan index).
//      tools/m10_svg_batch_export_demo.cpp exports
//      three drift variants end to end; XML well-
//      formedness is proven externally (python3
//      xml.etree ElementTree parse). Pure file output,
//      not a web runtime; real vsync / GPU / audio
//      device NOT_VERIFIED.
//
//  AICL+: panel cursor snapshot sequence --
//      build_aicl_panel_cursor_sequence() collects
//      advance21 cursor text snapshots (one per poll /
//      key step, caller-labelled) into one validated
//      sequence: duplicate/empty/control-char labels,
//      a refused snapshot, inconsistent line widths
//      or a snapshot claiming ai_policy_widened=true
//      refuse by name and empty the whole sequence
//      (never a partial sequence). tools/
//      aicl_panel_poll_cursor_demo.cpp wires it to the
//      REAL poll loop (real .aicl files, real
//      AiclHotReloader behind AiclConsoleModel,
//      AiPolicy default offline): good -> break the
//      focused script (rollback) -> keyboard cursor
//      moves -> fix it -> NextError named refusal with
//      the snapshot unchanged. Pure data, no GUI
//      window; the A3 online channel still needs
//      owner authorization, not done; nothing here
//      widens AiPolicy (ai_policy_widened=false on
//      every result).
//
//  M11+: batch determinism verdict console text --
//      render_import_batch_determinism_console_text()
//      renders an advance21 ImportBatchWorker-
//      Determinism verdict as fixed-width console
//      lines: one row per worker-count run, the
//      deterministic=true/false verdict line (with
//      first-diff naming when false) and a footer
//      carrying formal_assets_present=0. A nonzero
//      formal count, a refused verdict, an invalid
//      width or a verdict inconsistent with its own
//      summaries (deterministic flag vs canonical
//      hashes) are named refusals with no text.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance21.h"

namespace wf::milestone {

namespace advance22_detail {
inline bool has_control_char(const std::string& s,
                             std::size_t* at = nullptr) {
  for (std::size_t i = 0; i < s.size(); ++i) {
    const unsigned char c =
        static_cast<unsigned char>(s[i]);
    if (c < 0x20 || c == 0x7f) {
      if (at != nullptr) *at = i;
      return true;
    }
  }
  return false;
}
inline std::string json_escape(const std::string& s) {
  std::string out;
  for (const unsigned char c : s) {
    switch (c) {
      case '"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\b': out += "\\b"; break;
      case '\f': out += "\\f"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if (c < 0x20) {
          char buf[8];
          std::snprintf(buf, sizeof(buf), "\\u%04x", c);
          out += buf;
        } else {
          out.push_back(static_cast<char>(c));
        }
    }
  }
  return out;
}
}  // namespace advance22_detail

// ============================ M9+ ===========================
// Multi-content recommender regression set.
struct VbvMultiContentRegressionCase {
  std::string id;
  // synthetic_static / camera_motion / beach_v17.
  std::string category;
  // Named provenance of every number in this row.
  std::string source;
  // How probe_mean/probe_peak relate to the source:
  // reported exact pair vs measured range endpoints.
  std::string probe_kind;
  // Measured per-frame complexity range of the source
  // content (beach v17: reported min..peak).
  double measured_complexity_min = 0.0;
  double measured_complexity_max = 0.0;
  double probe_mean = 0.0;
  double probe_peak = 0.0;
  std::int64_t frame_pairs = 239;  // 240 frames
  std::int64_t window_cap_bps = 3'000'000;
  bool require_window_guarantee = false;
  std::string expected_base_profile;
  std::string expected_profile;
  std::string expected_band;
  bool expected_high_peak = false;
  bool expected_peak_fallback = false;
  bool expected_guarantees_window_cap = false;
  bool expected_held = false;
  // Measured observation OF THE EXPECTED PROFILE on
  // this content (replayed, no encode runs here).
  std::string observation_profile;
  std::string observation_source;
  AutoEncodeObservation observation;
};

// The regression table. Every value is copied from the
// named source; rounded/derived values say so.
inline std::vector<VbvMultiContentRegressionCase>
vbv_multi_content_regression_cases() {
  std::vector<VbvMultiContentRegressionCase> cases;

  VbvMultiContentRegressionCase static_case;
  static_case.id = "synthetic_static_default";
  static_case.category = "synthetic_static";
  static_case.source =
      "advance12 static-camera shader rerender "
      "docs/reports/m8-m11-advance12-20261225/"
      "m9_rerender_capture_meta.txt complexity_min="
      "0.9169 max=1.0422 (240f 640x360) + "
      "m9_rerender_chain_summary.txt worst window "
      "2.324Mbps, encoded avg 1.890Mbps, PSNR avg "
      "43.41dB @default_2m; advance17 measured table "
      "row static_camera_rerender";
  static_case.probe_kind =
      "measured_range_endpoints_lo_as_probe_mean_hi_as_"
      "probe_peak_not_a_reported_mean_peak_pair";
  static_case.measured_complexity_min = 0.9169;
  static_case.measured_complexity_max = 1.0422;
  static_case.probe_mean = 0.9169;
  static_case.probe_peak = 1.0422;
  static_case.expected_base_profile = kVbvProfileDefaultName;
  static_case.expected_profile = kVbvProfileDefaultName;
  static_case.expected_band = "LOW_MEASURED";
  static_case.expected_high_peak = false;
  static_case.expected_peak_fallback = false;
  static_case.expected_guarantees_window_cap = true;
  static_case.expected_held = true;
  static_case.observation_profile = kVbvProfileDefaultName;
  static_case.observation_source =
      "advance12 chain summary: window 2324000bps and "
      "avg 1890000bps are the reported rounded "
      "2.324Mbps / 1.890Mbps, PSNR 43.41dB exact";
  static_case.observation = {2'324'000, 43.41, 1'890'000,
                             240, 640, 360};
  cases.push_back(static_case);

  VbvMultiContentRegressionCase camera_case;
  camera_case.id = "camera_motion_tight";
  camera_case.category = "camera_motion";
  camera_case.source =
      "advance16 camera-motion tight_2p5m same-frames "
      "chain docs/reports/m8-m11-advance16-20261225/"
      "m9_tight_chain_summary.txt complexity min="
      "3.4511 max=6.9179 (advance13 default chain "
      "min=3.3466 max=6.7906), worst window "
      "2829760bps, encoded total 24908624 bits, PSNR "
      "avg 35.10dB @tight_2p5m; advance17 measured "
      "table row camera_motion_rerender@tight_2p5m";
  camera_case.probe_kind =
      "measured_range_endpoints_lo_as_probe_mean_hi_as_"
      "probe_peak_not_a_reported_mean_peak_pair";
  camera_case.measured_complexity_min = 3.4511;
  camera_case.measured_complexity_max = 6.9179;
  camera_case.probe_mean = 3.4511;
  camera_case.probe_peak = 6.9179;
  camera_case.expected_base_profile = kVbvProfileTightName;
  camera_case.expected_profile = kVbvProfileTightName;
  camera_case.expected_band = "HIGH_MEASURED";
  camera_case.expected_high_peak = false;
  camera_case.expected_peak_fallback = false;
  // Tight VBV bound 3.36Mbps > 3.0Mbps cap: the
  // measured window held on this content, the
  // guarantee flag stays false.
  camera_case.expected_guarantees_window_cap = false;
  camera_case.expected_held = true;
  camera_case.observation_profile = kVbvProfileTightName;
  camera_case.observation_source =
      "advance16 tight chain: window 2829760bps and "
      "PSNR 35.10dB exact, avg 2490862bps derived as "
      "floor(encoded total 24908624 bits / 10s)";
  camera_case.observation = {2'829'760, 35.10, 2'490'862,
                             240, 640, 360};
  cases.push_back(camera_case);

  VbvMultiContentRegressionCase beach_case;
  beach_case.id = "beach_v17_peak_fallback";
  beach_case.category = "beach_v17";
  beach_case.source =
      "advance19 v17 pan-crop 240f 640x360 docs/"
      "reports/m8-m11-advance19-20261225/"
      "m9_auto_encode_verify_evidence.txt complexity "
      "mean=6.167257 peak=29.717791 min=0.010000 "
      "frame_pairs=239; same frames under "
      "require_window_guarantee fell back to "
      "default_2m window 2669072bps avg 1956312bps "
      "PSNR 44.37dB held=true; advance21 re-encode "
      "summary reproduced the same numbers";
  beach_case.probe_kind = "reported_mean_peak_exact";
  beach_case.measured_complexity_min = 0.010;
  beach_case.measured_complexity_max = 29.717791;
  beach_case.probe_mean = 6.167257;
  beach_case.probe_peak = 29.717791;
  beach_case.expected_base_profile = kVbvProfileTightName;
  beach_case.expected_profile = kVbvProfileDefaultName;
  beach_case.expected_band = "HIGH_MEASURED";
  beach_case.expected_high_peak = true;
  beach_case.expected_peak_fallback = true;
  beach_case.expected_guarantees_window_cap = true;
  beach_case.expected_held = true;
  beach_case.observation_profile = kVbvProfileDefaultName;
  beach_case.observation_source =
      "advance19 same-frames fallback encode exact: "
      "window 2669072bps avg 1956312bps PSNR 44.37dB";
  beach_case.observation = {2'669'072, 44.37, 1'956'312,
                            240, 640, 360};
  cases.push_back(beach_case);

  return cases;
}

struct VbvMultiContentRegressionConfig {
  // The shipped set must cover all three categories.
  bool require_three_categories = true;
};

struct VbvMultiContentRegressionCaseResult {
  std::string id;
  std::string category;
  VbvPeakAnchoredRecommendation recommendation;
  AutoEncodeVerification verification;
  bool held = false;
  std::vector<std::string> mismatches;  // named, per field
  bool passed() const { return mismatches.empty(); }
};

struct VbvMultiContentRegression {
  std::string error;  // "" when the set was replayed
  std::vector<VbvMultiContentRegressionCaseResult> cases;
  // Every expectation matched. A mismatch is a verdict
  // (ok() stays true), never softened into a pass.
  bool passed = false;
  // Legacy red record, retained on every result.
  std::int64_t legacy_failure_window_bps =
      kVbvPeakAnchorLegacyFailureWindowBps;
  bool legacy_held = false;  // 3031632 > 3000000 cap
  bool legacy_retained = true;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline VbvMultiContentRegression
run_vbv_multi_content_regression(
    const std::vector<VbvMultiContentRegressionCase>& cases,
    const VbvMultiContentRegressionConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvMultiContentRegression out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.cases.clear();
    out.lines.clear();
    out.passed = false;
    return out;
  };
  if (cases.empty())
    return refuse("M9_REGRESSION_NO_CASES");
  std::set<std::string> ids;
  std::set<std::string> categories;
  for (const VbvMultiContentRegressionCase& c : cases) {
    if (c.id.empty())
      return refuse("M9_REGRESSION_CASE_ID_EMPTY");
    if (!ids.insert(c.id).second)
      return refuse("M9_REGRESSION_DUPLICATE_CASE:" + c.id);
    if (c.category.empty() || c.source.empty() ||
        c.probe_kind.empty() ||
        c.observation_source.empty())
      return refuse(
          "M9_REGRESSION_CASE_PROVENANCE_MISSING:" + c.id);
    std::size_t at = 0;
    if (advance22_detail::has_control_char(c.id, &at) ||
        advance22_detail::has_control_char(c.source, &at))
      return refuse("M9_REGRESSION_CASE_CONTROL_CHAR:" +
                    c.id + ":" + std::to_string(at));
    if (c.expected_profile != kVbvProfileDefaultName &&
        c.expected_profile != kVbvProfileTightName)
      return refuse("M9_REGRESSION_EXPECTED_PROFILE_UNKNOWN:" +
                    c.id + ":" + c.expected_profile);
    // An observation of a different profile can never
    // verify this recommendation (the legacy tight
    // encode must not verify the default fallback).
    if (c.observation_profile != c.expected_profile)
      return refuse(
          "M9_REGRESSION_OBSERVATION_PROFILE_MISMATCH:" +
          c.id + ":observation=" + c.observation_profile +
          ":expected=" + c.expected_profile);
    categories.insert(c.category);
  }
  if (cfg.require_three_categories) {
    for (const char* required :
         {"synthetic_static", "camera_motion", "beach_v17"})
      if (categories.count(required) == 0)
        return refuse(
            std::string("M9_REGRESSION_CATEGORY_MISSING:") +
            required);
  }

  out.passed = true;
  std::uint64_t h = kHashSeed;
  for (const VbvMultiContentRegressionCase& c : cases) {
    VbvProfileRecommendInput in;
    in.complexity.mean = c.probe_mean;
    in.complexity.peak = c.probe_peak;
    in.complexity.frame_pairs = c.frame_pairs;
    in.window_cap_bps = c.window_cap_bps;
    in.require_window_guarantee = c.require_window_guarantee;
    VbvMultiContentRegressionCaseResult result;
    result.id = c.id;
    result.category = c.category;
    result.recommendation =
        recommend_vbv_profile_peak_anchored(in);
    if (!result.recommendation.ok())
      return refuse("M9_REGRESSION_CASE_REFUSED:" + c.id +
                    ":" + result.recommendation.error);
    result.verification = verify_peak_anchored_auto_encode(
        result.recommendation, c.observation);
    if (!result.verification.ok())
      return refuse("M9_REGRESSION_CASE_REFUSED:" + c.id +
                    ":" + result.verification.error);
    result.held = result.verification.recommendation_held;

    auto expect = [&result, &c](const char* field,
                                const std::string& expected,
                                const std::string& actual) {
      if (expected != actual)
        result.mismatches.push_back(
            "M9_REGRESSION_MISMATCH case=" + c.id +
            " field=" + field + " expected=" + expected +
            " actual=" + actual);
    };
    const VbvPeakAnchoredRecommendation& rec =
        result.recommendation;
    expect("base_profile", c.expected_base_profile,
           rec.base_profile_name);
    expect("profile", c.expected_profile,
           rec.recommendation.profile_name);
    expect("band", c.expected_band,
           rec.recommendation.complexity_band);
    expect("high_peak", bool_name(c.expected_high_peak),
           bool_name(rec.high_peak));
    expect("peak_fallback",
           bool_name(c.expected_peak_fallback),
           bool_name(rec.peak_fallback_applied));
    expect("guarantees_window_cap",
           bool_name(c.expected_guarantees_window_cap),
           bool_name(rec.recommendation.guarantees_window_cap));
    expect("held", bool_name(c.expected_held),
           bool_name(result.held));
    if (!result.passed()) out.passed = false;

    out.lines.push_back(
        "M9_REGRESSION_CASE id=" + c.id +
        " category=" + c.category +
        " probe_kind=" + c.probe_kind +
        " measured_complexity=" +
        fmt_fixed(c.measured_complexity_min, 4) + ".." +
        fmt_fixed(c.measured_complexity_max, 4) +
        " probe_mean=" + fmt_fixed(c.probe_mean, 4) +
        " probe_peak=" + fmt_fixed(c.probe_peak, 4) +
        " base_profile=" + rec.base_profile_name +
        " profile=" + rec.recommendation.profile_name +
        " band=" + rec.recommendation.complexity_band +
        " high_peak=" + bool_name(rec.high_peak) +
        " peak_fallback=" +
        bool_name(rec.peak_fallback_applied) +
        " guarantees_window_cap=" +
        bool_name(rec.recommendation.guarantees_window_cap) +
        " measured_worst_window_bps=" +
        std::to_string(
            result.verification.measured_worst_window_bps) +
        " measured_psnr_db=" +
        fmt_fixed(result.verification.measured_psnr_db, 2) +
        " held=" + bool_name(result.held) +
        " passed=" + bool_name(result.passed()) +
        " source=\"" + c.source + "\"");
    for (const std::string& m : result.mismatches)
      out.lines.push_back(m);
    h = hash_mix(h, rec.hash);
    h = hash_mix(h, result.verification.hash);
    h = hash_str(h, c.id);
    h = hash_mix(h, result.passed() ? 1u : 2u);
    out.cases.push_back(std::move(result));
  }
  out.lines.push_back(
      "M9_REGRESSION_LEGACY legacy_failure_window_bps=" +
      std::to_string(out.legacy_failure_window_bps) +
      " legacy_held=false legacy_retained=true note=\"" +
      std::string(kVbvPeakAnchorLegacyNote) + "\"");
  out.lines.push_back(
      "M9_REGRESSION cases=" + std::to_string(cases.size()) +
      " categories=" + std::to_string(categories.size()) +
      " passed=" + bool_name(out.passed) +
      " legacy_failure_window_bps=" +
      std::to_string(out.legacy_failure_window_bps) +
      " legacy_retained=true real_encode=false");
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// SVG report batch export + fixed-key-order index JSON.
inline constexpr std::size_t kAvOffsetSvgBatchMaxDocuments =
    64;
inline constexpr const char* kAvOffsetSvgBatchIndexSchema =
    "weftforge.m10_svg_batch_index.v1";

struct AvOffsetSvgBatchItem {
  std::string id;         // [A-Za-z0-9_-]+, unique
  std::string file_name;  // bare *.svg name, unique
  FullFilmMultitrackPeakAnnotatedSvg document;
};

struct AvOffsetSvgBatchConfig {
  std::string index_file_name = "index.json";
};

struct AvOffsetSvgBatchEntry {
  std::string id;
  std::string file_name;
  std::int64_t bytes = 0;
  std::uint64_t hash = 0;  // FNV-1a over the SVG bytes
  double peak_ms = 0.0;
  double peak_t_s = 0.0;
  std::int64_t peak_bucket_index = -1;
  std::string label;
};

struct AvOffsetSvgBatchExport {
  std::string error;  // "" when the batch + index landed
  std::vector<AvOffsetSvgBatchEntry> entries;
  std::string index_json;  // exact bytes written
  std::int64_t total_bytes = 0;  // documents only
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

namespace advance22_detail {
inline bool batch_id_valid(const std::string& id) {
  if (id.empty() || id.size() > 64) return false;
  for (const unsigned char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-';
    if (!ok) return false;
  }
  return true;
}
inline bool batch_file_name_valid(const std::string& name,
                                  const char* suffix) {
  const std::string suf = suffix;
  if (name.size() <= suf.size() ||
      name.compare(name.size() - suf.size(), suf.size(),
                   suf) != 0)
    return false;
  if (name.find('/') != std::string::npos ||
      name.find('\\') != std::string::npos ||
      name.find("..") != std::string::npos ||
      name.front() == '.')
    return false;
  return batch_id_valid(
      name.substr(0, name.size() - suf.size()));
}
inline bool write_file_bytes(
    const std::filesystem::path& path,
    const std::string& bytes) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  if (!out) return false;
  out.write(bytes.data(),
            static_cast<std::streamsize>(bytes.size()));
  out.flush();
  return out.good();
}
}  // namespace advance22_detail

// Validate everything, then write everything. A named
// refusal (validation or I/O) leaves no document and
// no index from this call behind; pre-existing targets
// refuse by name instead of being clobbered.
inline AvOffsetSvgBatchExport export_av_offset_svg_batch(
    const std::vector<AvOffsetSvgBatchItem>& items,
    const std::filesystem::path& output_dir,
    const AvOffsetSvgBatchConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance20_detail::fmt_fixed;
  namespace fs = std::filesystem;
  AvOffsetSvgBatchExport out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.entries.clear();
    out.index_json.clear();
    out.total_bytes = 0;
    out.lines.clear();
    return out;
  };
  if (items.empty())
    return refuse("M10_SVG_BATCH_NO_DOCUMENTS");
  if (items.size() > kAvOffsetSvgBatchMaxDocuments)
    return refuse("M10_SVG_BATCH_TOO_MANY_DOCUMENTS:" +
                  std::to_string(items.size()) + ":max=" +
                  std::to_string(
                      kAvOffsetSvgBatchMaxDocuments));
  if (!advance22_detail::batch_file_name_valid(
          cfg.index_file_name, ".json"))
    return refuse("M10_SVG_BATCH_INDEX_NAME_INVALID:" +
                  cfg.index_file_name);
  if (output_dir.empty())
    return refuse("M10_SVG_BATCH_OUTPUT_DIR_EMPTY");

  std::set<std::string> ids;
  std::set<std::string> file_names;
  for (const AvOffsetSvgBatchItem& item : items) {
    if (!advance22_detail::batch_id_valid(item.id))
      return refuse("M10_SVG_BATCH_ID_INVALID:" + item.id);
    if (!ids.insert(item.id).second)
      return refuse("M10_SVG_BATCH_DUPLICATE_ID:" + item.id);
    if (!advance22_detail::batch_file_name_valid(
            item.file_name, ".svg"))
      return refuse("M10_SVG_BATCH_FILE_NAME_INVALID:" +
                    item.id + ":" + item.file_name);
    if (!file_names.insert(item.file_name).second)
      return refuse("M10_SVG_BATCH_DUPLICATE_FILE:" +
                    item.file_name);
    if (!item.document.ok())
      return refuse("M10_SVG_BATCH_DOCUMENT_REFUSED:" +
                    item.id + ":" + item.document.error);
    const std::string& svg = item.document.annotated.svg;
    const std::string close = "</svg>\n";
    if (svg.rfind("<?xml version=\"1.0\"", 0) != 0 ||
        svg.size() < close.size() ||
        svg.compare(svg.size() - close.size(), close.size(),
                    close) != 0 ||
        svg.find("id=\"peak-annotation\"") ==
            std::string::npos ||
        svg.find("<script") != std::string::npos)
      return refuse("M10_SVG_BATCH_DOCUMENT_SHAPE_INVALID:" +
                    item.id);
    if (!std::isfinite(item.document.annotated.peak_ms) ||
        !std::isfinite(item.document.annotated.peak_t_s) ||
        item.document.annotated.peak_bucket_index < 0)
      return refuse("M10_SVG_BATCH_PEAK_INVALID:" + item.id);
    AvOffsetSvgBatchEntry entry;
    entry.id = item.id;
    entry.file_name = item.file_name;
    entry.bytes = static_cast<std::int64_t>(svg.size());
    entry.hash = advance20_detail::fnv1a(svg);
    entry.peak_ms = item.document.annotated.peak_ms;
    entry.peak_t_s = item.document.annotated.peak_t_s;
    entry.peak_bucket_index =
        item.document.annotated.peak_bucket_index;
    entry.label = item.document.annotated.label;
    out.total_bytes += entry.bytes;
    out.entries.push_back(std::move(entry));
  }

  // Fixed key order, built by hand: schema,
  // document_count, total_bytes, documents[] (id,
  // file, bytes, hash, peak_ms, peak_t_s,
  // peak_bucket_index, label), real_gpu.
  std::string json = "{\"schema\":\"";
  json += kAvOffsetSvgBatchIndexSchema;
  json += "\",\"document_count\":" +
          std::to_string(out.entries.size()) +
          ",\"total_bytes\":" +
          std::to_string(out.total_bytes) + ",\"documents\":[";
  for (std::size_t i = 0; i < out.entries.size(); ++i) {
    const AvOffsetSvgBatchEntry& e = out.entries[i];
    if (i > 0) json += ",";
    json += "{\"id\":\"" +
            advance22_detail::json_escape(e.id) +
            "\",\"file\":\"" +
            advance22_detail::json_escape(e.file_name) +
            "\",\"bytes\":" + std::to_string(e.bytes) +
            ",\"hash\":\"" + advance21_detail::hex64(e.hash) +
            "\",\"peak_ms\":" + fmt_fixed(e.peak_ms, 3) +
            ",\"peak_t_s\":" + fmt_fixed(e.peak_t_s, 3) +
            ",\"peak_bucket_index\":" +
            std::to_string(e.peak_bucket_index) +
            ",\"label\":\"" +
            advance22_detail::json_escape(e.label) + "\"}";
  }
  json += "],\"real_gpu\":\"NOT_VERIFIED\"}\n";
  out.index_json = json;

  std::error_code ec;
  if (fs::exists(output_dir, ec) &&
      !fs::is_directory(output_dir, ec))
    return refuse("M10_SVG_BATCH_OUTPUT_DIR_NOT_DIRECTORY:" +
                  output_dir.string());
  if (!fs::exists(output_dir, ec)) {
    fs::create_directories(output_dir, ec);
    if (ec)
      return refuse("M10_SVG_BATCH_OUTPUT_DIR_CREATE_FAILED:" +
                    output_dir.string());
  }
  // No clobbering: every target (and temp) must be new.
  std::vector<fs::path> targets;
  std::vector<fs::path> temps;
  for (const AvOffsetSvgBatchItem& item : items) {
    targets.push_back(output_dir / item.file_name);
    temps.push_back(output_dir /
                    (item.file_name + ".tmp-advance22"));
  }
  targets.push_back(output_dir / cfg.index_file_name);
  temps.push_back(output_dir /
                  (cfg.index_file_name + ".tmp-advance22"));
  for (const fs::path& p : targets)
    if (fs::exists(p, ec))
      return refuse("M10_SVG_BATCH_TARGET_EXISTS:" +
                    p.filename().string());
  for (const fs::path& p : temps)
    if (fs::exists(p, ec))
      return refuse("M10_SVG_BATCH_TEMP_EXISTS:" +
                    p.filename().string());

  std::vector<fs::path> created;
  auto cleanup = [&created]() {
    std::error_code rm_ec;
    for (const fs::path& p : created) fs::remove(p, rm_ec);
  };
  for (std::size_t i = 0; i < items.size(); ++i) {
    if (!advance22_detail::write_file_bytes(
            temps[i], items[i].document.annotated.svg)) {
      created.push_back(temps[i]);
      cleanup();
      return refuse("M10_SVG_BATCH_WRITE_FAILED:" +
                    items[i].id);
    }
    created.push_back(temps[i]);
  }
  if (!advance22_detail::write_file_bytes(temps.back(),
                                          out.index_json)) {
    created.push_back(temps.back());
    cleanup();
    return refuse("M10_SVG_BATCH_WRITE_FAILED:index");
  }
  created.push_back(temps.back());
  for (std::size_t i = 0; i < targets.size(); ++i) {
    fs::rename(temps[i], targets[i], ec);
    if (ec) {
      cleanup();
      // Renamed targets are not in `created` under
      // their final names; remove them explicitly.
      std::error_code rm_ec;
      for (std::size_t k = 0; k < i; ++k)
        fs::remove(targets[k], rm_ec);
      return refuse("M10_SVG_BATCH_RENAME_FAILED:" +
                    targets[i].filename().string());
    }
  }

  std::uint64_t h = kHashSeed;
  for (const AvOffsetSvgBatchEntry& e : out.entries) {
    h = hash_str(h, e.id);
    h = hash_mix(h, e.hash);
    h = hash_mix(h, static_cast<std::uint64_t>(e.bytes));
    out.lines.push_back(
        "M10_SVG_BATCH_DOCUMENT id=" + e.id +
        " file=" + e.file_name +
        " bytes=" + std::to_string(e.bytes) +
        " hash=" + advance21_detail::hex64(e.hash) +
        " peak_ms=" + fmt_fixed(e.peak_ms, 3) +
        " peak_t_s=" + fmt_fixed(e.peak_t_s, 3) +
        " peak_bucket_index=" +
        std::to_string(e.peak_bucket_index) + " label=\"" +
        e.label + "\"");
  }
  out.lines.push_back(
      "M10_SVG_BATCH_EXPORT documents=" +
      std::to_string(out.entries.size()) +
      " total_bytes=" + std::to_string(out.total_bytes) +
      " index=" + cfg.index_file_name +
      " index_bytes=" + std::to_string(out.index_json.size()) +
      " output_dir=\"" + output_dir.string() +
      "\" real_gpu=NOT_VERIFIED");
  // Hash covers entries + index bytes, not the output
  // directory path in the export line: the same batch
  // exported elsewhere is the same batch.
  h = hash_str(h, out.index_json);
  out.hash = h;
  return out;
}

// ============================ AICL+ =========================
// Panel cursor snapshot sequence (poll / key steps).
inline constexpr std::size_t kAiclPanelCursorSequenceMaxSteps =
    256;
inline constexpr std::size_t kAiclPanelCursorStepLabelMaxBytes =
    64;

struct AiclPanelCursorSequenceStep {
  std::string label;  // caller step name, unique
  AiclPanelCursorText snapshot;
};

struct AiclPanelCursorSequence {
  std::string error;  // "" when the sequence is whole
  std::vector<AiclPanelCursorSequenceStep> steps;
  // Always false: pure data, A3 stays unauthorized.
  bool ai_policy_widened = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Validate the whole sequence or refuse it whole: a
// partial snapshot sequence would misstate the poll /
// cursor history it claims to record.
inline AiclPanelCursorSequence
build_aicl_panel_cursor_sequence(
    std::vector<AiclPanelCursorSequenceStep> steps) {
  using namespace advance17_detail;
  AiclPanelCursorSequence out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.steps.clear();
    out.lines.clear();
    return out;
  };
  if (steps.empty())
    return refuse("AICL_PANEL_CURSOR_SEQUENCE_NO_STEPS");
  if (steps.size() > kAiclPanelCursorSequenceMaxSteps)
    return refuse(
        "AICL_PANEL_CURSOR_SEQUENCE_TOO_MANY_STEPS:" +
        std::to_string(steps.size()) + ":max=" +
        std::to_string(kAiclPanelCursorSequenceMaxSteps));
  std::set<std::string> labels;
  std::uint64_t h = kHashSeed;
  for (std::size_t i = 0; i < steps.size(); ++i) {
    const AiclPanelCursorSequenceStep& step = steps[i];
    if (step.label.empty())
      return refuse(
          "AICL_PANEL_CURSOR_SEQUENCE_LABEL_EMPTY:" +
          std::to_string(i));
    if (step.label.size() >
        kAiclPanelCursorStepLabelMaxBytes)
      return refuse(
          "AICL_PANEL_CURSOR_SEQUENCE_LABEL_TOO_LONG:" +
          step.label);
    std::size_t at = 0;
    if (advance22_detail::has_control_char(step.label, &at))
      return refuse(
          "AICL_PANEL_CURSOR_SEQUENCE_LABEL_CONTROL_CHAR:" +
          std::to_string(i) + ":" + std::to_string(at));
    if (!labels.insert(step.label).second)
      return refuse(
          "AICL_PANEL_CURSOR_SEQUENCE_DUPLICATE_LABEL:" +
          step.label);
    const AiclPanelCursorText& snap = step.snapshot;
    if (!snap.ok())
      return refuse(
          "AICL_PANEL_CURSOR_SEQUENCE_SNAPSHOT_REFUSED:" +
          step.label + ":" + snap.error);
    if (snap.ai_policy_widened)
      return refuse(
          "AICL_PANEL_CURSOR_SEQUENCE_AI_POLICY_WIDENED:" +
          step.label);
    if (snap.text.empty() || snap.text.back() != '\n')
      return refuse(
          "AICL_PANEL_CURSOR_SEQUENCE_SNAPSHOT_SHAPE:" +
          step.label);
    // Every snapshot line exactly one width.
    std::size_t width = 0;
    std::size_t pos = 0;
    std::int64_t lines = 0;
    while (pos < snap.text.size()) {
      const std::size_t nl = snap.text.find('\n', pos);
      if (nl == std::string::npos)
        return refuse(
            "AICL_PANEL_CURSOR_SEQUENCE_SNAPSHOT_SHAPE:" +
            step.label);
      if (lines == 0) width = nl - pos;
      if (nl - pos != width)
        return refuse(
            "AICL_PANEL_CURSOR_SEQUENCE_LINE_WIDTH_MISMATCH:" +
            step.label + ":line=" + std::to_string(lines));
      ++lines;
      pos = nl + 1;
    }
    if (lines != snap.line_count)
      return refuse(
          "AICL_PANEL_CURSOR_SEQUENCE_LINE_COUNT_MISMATCH:" +
          step.label);
    out.lines.push_back(
        "AICL_PANEL_CURSOR_STEP index=" + std::to_string(i) +
        " label=" + step.label +
        " rows=" + std::to_string(snap.row_count) +
        " focus=" +
        (snap.focused_id.empty() ? "none" : snap.focused_id) +
        " focus_index=" + std::to_string(snap.focus_index) +
        " selected=" +
        (snap.selected_id.empty() ? "none"
                                  : snap.selected_id) +
        " snapshot_hash=" +
        advance21_detail::hex64(snap.hash) +
        " ai_policy_widened=false");
    h = hash_str(h, step.label);
    h = hash_mix(h, snap.hash);
  }
  out.lines.push_back(
      "AICL_PANEL_CURSOR_SEQUENCE steps=" +
      std::to_string(steps.size()) +
      " ai_policy_widened=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  out.steps = std::move(steps);
  return out;
}

// ============================ M11+ ==========================
// Batch determinism verdict console text.
inline constexpr int kImportBatchDeterminismConsoleMinWidth =
    64;
inline constexpr int kImportBatchDeterminismConsoleMaxWidth =
    240;

struct ImportBatchDeterminismConsoleConfig {
  int width = 100;  // every line exactly this wide
};

struct ImportBatchDeterminismConsoleText {
  std::string error;  // "" when text is a full rendering
  std::string text;   // empty on refusal, never partial
  std::int64_t line_count = 0;
  bool deterministic = false;
  int formal_assets_present = 0;
  std::uint64_t hash = 0;  // FNV-1a over text bytes
  bool ok() const { return error.empty(); }
};

// Fixed-width rendering of the advance21 verdict. The
// footer always carries formal_assets_present=0; a
// nonzero formal count refuses by name instead of
// rendering a footer that would normalise it.
inline ImportBatchDeterminismConsoleText
render_import_batch_determinism_console_text(
    const ImportBatchWorkerDeterminism& verdict,
    const ImportBatchDeterminismConsoleConfig& cfg = {}) {
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchDeterminismConsoleText out;
  out.deterministic = verdict.deterministic;
  out.formal_assets_present = verdict.formal_assets_present;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.text.clear();
    out.line_count = 0;
    return out;
  };
  if (cfg.width < kImportBatchDeterminismConsoleMinWidth ||
      cfg.width > kImportBatchDeterminismConsoleMaxWidth)
    return refuse(
        "IMPORT_BATCH_DETERMINISM_CONSOLE_WIDTH_INVALID:" +
        std::to_string(cfg.width) + ":valid=" +
        std::to_string(
            kImportBatchDeterminismConsoleMinWidth) +
        ".." +
        std::to_string(
            kImportBatchDeterminismConsoleMaxWidth));
  if (!verdict.ok())
    return refuse(
        "IMPORT_BATCH_DETERMINISM_CONSOLE_VERDICT_REFUSED:" +
        verdict.error);
  if (verdict.summaries.empty() ||
      verdict.summaries.size() != verdict.worker_counts.size())
    return refuse(
        "IMPORT_BATCH_DETERMINISM_CONSOLE_SHAPE_INVALID:"
        "summaries=" +
        std::to_string(verdict.summaries.size()) +
        ":workers=" +
        std::to_string(verdict.worker_counts.size()));
  if (verdict.formal_assets_present != 0)
    return refuse(
        "IMPORT_BATCH_DETERMINISM_CONSOLE_FORMAL_ASSETS_"
        "PRESENT:" +
        std::to_string(verdict.formal_assets_present) +
        ":expected=0");
  for (std::size_t i = 0; i < verdict.summaries.size();
       ++i) {
    const ImportBatchCanonicalSummary& s =
        verdict.summaries[i];
    if (!s.ok())
      return refuse(
          "IMPORT_BATCH_DETERMINISM_CONSOLE_SUMMARY_REFUSED:"
          "index=" +
          std::to_string(i) + ":" + s.error);
    if (s.formal_assets_present != 0)
      return refuse(
          "IMPORT_BATCH_DETERMINISM_CONSOLE_FORMAL_ASSETS_"
          "PRESENT:index=" +
          std::to_string(i) + ":" +
          std::to_string(s.formal_assets_present) +
          ":expected=0");
  }
  // The verdict flag must agree with its own summaries:
  // deterministic=true iff every canonical hash and
  // terminal table equals the first run's.
  bool all_equal = true;
  std::int64_t first_diff = -1;
  for (std::size_t i = 1; i < verdict.summaries.size();
       ++i) {
    const ImportBatchCanonicalSummary& s =
        verdict.summaries[i];
    if (s.canonical_hash !=
            verdict.summaries.front().canonical_hash ||
        s.terminal_by_item !=
            verdict.summaries.front().terminal_by_item ||
        s.terminal_detail_by_item !=
            verdict.summaries.front()
                .terminal_detail_by_item) {
      all_equal = false;
      first_diff = static_cast<std::int64_t>(i);
      break;
    }
  }
  if (all_equal != verdict.deterministic ||
      verdict.canonical_hash !=
          verdict.summaries.front().canonical_hash)
    return refuse(
        "IMPORT_BATCH_DETERMINISM_CONSOLE_INCONSISTENT:"
        "deterministic=" +
        std::string(bool_name(verdict.deterministic)) +
        ":summaries_equal=" + bool_name(all_equal));

  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  std::string workers_list;
  for (std::size_t i = 0; i < verdict.worker_counts.size();
       ++i) {
    if (i > 0) workers_list += ",";
    workers_list += std::to_string(verdict.worker_counts[i]);
  }
  std::vector<std::string> lines;
  lines.push_back(fit_width(
      "M11 BATCH DETERMINISM runs=" +
          std::to_string(verdict.summaries.size()) +
          " workers=" + workers_list +
          " canonical_hash=" +
          advance21_detail::hex64(verdict.canonical_hash),
      width));
  lines.push_back(std::string(width, '-'));
  lines.push_back(fit_width(
      "  RUN WORKERS CANONICAL_HASH   DONE FAILED "
      "CANCELLED TIMEOUT FORMAL",
      width));
  for (std::size_t i = 0; i < verdict.summaries.size();
       ++i) {
    const ImportBatchCanonicalSummary& s =
        verdict.summaries[i];
    char buf[192];
    std::snprintf(
        buf, sizeof(buf),
        "%5zu %7d %016llx %4lld %6lld %9lld %7lld %6d", i,
        verdict.worker_counts[i],
        static_cast<unsigned long long>(s.canonical_hash),
        static_cast<long long>(s.done),
        static_cast<long long>(s.failed),
        static_cast<long long>(s.cancelled),
        static_cast<long long>(s.timeout),
        s.formal_assets_present);
    lines.push_back(fit_width(buf, width));
  }
  lines.push_back(std::string(width, '-'));
  // Canonical hash rides the header line; the verdict
  // line stays short enough that first-diff naming is
  // never truncated away at the default width.
  std::string verdict_line =
      "VERDICT deterministic=" +
      std::string(bool_name(verdict.deterministic)) +
      " workers=" + workers_list;
  if (first_diff >= 0)
    verdict_line +=
        " first_diff_index=" + std::to_string(first_diff) +
        " first_diff_workers=" +
        std::to_string(verdict.worker_counts[static_cast<
            std::size_t>(first_diff)]);
  lines.push_back(fit_width(verdict_line, width));
  lines.push_back(fit_width(
      "formal_assets_present=0 items=" +
          std::to_string(
              verdict.summaries.front()
                  .terminal_by_item.size()) +
          " live_event_order_excluded=true",
      width));

  for (const std::string& line : lines) {
    out.text += line;
    out.text += '\n';
  }
  out.line_count = static_cast<std::int64_t>(lines.size());
  out.hash = advance20_detail::fnv1a(out.text);
  return out;
}

}  // namespace wf::milestone
