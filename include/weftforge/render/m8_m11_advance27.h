// Shuttleforge M8-M11 advance, twenty-seventh cut
// (2026-12-26, based on advance26). Data-layer pieces
// only; M8 is not touched by this cut:
//
//  M9+: fresh camera re-render frame complexity joins
//      the recommender regression set as the FOURTH
//      category -- vbv_multi_content_regression_
//      cases_four_categories() is the advance22
//      three-category table plus the advance26 fresh
//      per-frame true re-render row (240f 640x360,
//      complexity mean=3.3811 peak=4.2077 min=2.6028
//      over 239 pairs, tight_2p5m strict-VBV window
//      2677960<=cap3000000, PSNR 37.87dB, avg
//      2249614bps, held=true, guarantees_window_
//      cap=false; legacy red 3031632 retained).
//      run_vbv_four_category_regression() requires
//      exactly one case per category (synthetic_
//      static / camera_motion / beach_v17 / camera_
//      fresh_rerender), pins the fresh row's measured
//      numbers (drift refuses by name), replays the
//      advance22 runner, and turns any expectation
//      mismatch into a named refusal naming case +
//      field + expected + actual (no lines, never a
//      softened pass). No encode/render runs here;
//      hardware encode / real GPU NOT_VERIFIED.
//
//  M10+: tamper localization joins the index audit
//      report JSON -- render_av_offset_svg_batch_
//      tamper_localization_audit_json() renders one
//      advance26 localization sequence as a stable
//      fixed-key-order audit JSON (schema, documents,
//      localized id/file/path/index_position,
//      mismatched/unaffected counts, tamper_error,
//      stages, per-document audit rows with expected
//      vs actual hash/bytes and match flag,
//      verify_hash, real_gpu). The sequence is
//      re-validated first (exactly one mismatch, the
//      localized row, sequential index positions,
//      match/hash consistency, exact stage list);
//      any inconsistency refuses by name with empty
//      JSON -- no half-finished audit. Pure data;
//      real vsync/GPU/audio NOT_VERIFIED.
//
//  AICL+: expansion events join the panel diff --
//      diff_aicl_panel_expansion() folds Enter
//      expand / collapse and poll-heal prune events
//      into an advance13 AiclPanelPollDiff as named
//      "expanded" field changes (expansion_changes
//      rows carry id, fields=["expanded"],
//      before/after expanded flags, cause and the
//      verbatim event; base-diff changed rows for
//      the same id gain the "expanded" field name).
//      An expansion that appears without an
//      ENTER_EXPAND event, or disappears without an
//      ENTER_TOGGLE_PRUNED / ENTER_COLLAPSE event,
//      refuses by name; an event naming no real
//      transition refuses too. AiPolicy is never
//      widened (a widened claim refuses), A3 online
//      channel still unauthorized, not done, no GUI.
//
//  M11+: three-in-one report, deterministic-hash
//      edition -- render_import_batch_verdict_
//      deterministic_report()
//      renders the advance26 report for workers=1/4
//      (any other worker set refuses by name) and
//      additionally hashes ONLY the deterministic
//      content: the [2/3 PROGRESS] live-order section
//      is replaced by a fixed exclusion marker line,
//      so deterministic_hash is invariant under
//      progress live order / partial checkpoints,
//      while the full report hash (advance26) still
//      covers the live text and is NOT deterministic
//      evidence. Per-run deterministic hashes (worker
//      count label excluded) must agree when the
//      verdict says deterministic; disagreement
//      renders deterministic=false with the first
//      diff named, never softened. The
//      formal_assets_present=0 footer stays the last
//      line of both texts; a nonzero formal count at
//      any layer refuses by name with no text.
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

#include "weftforge/render/m8_m11_advance26.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Fresh camera re-render row as fourth regression
// category. Measured numbers pinned from the
// advance26 evidence run (docs/reports/m8-m11-
// advance26-20261226/m9_camera_fresh_rerender_demo.txt).
inline constexpr const char* kVbvFreshCameraCategory =
    "camera_fresh_rerender";
inline constexpr const char* kVbvFreshCameraCaseId =
    "camera_fresh_rerender_tight";
inline constexpr double kVbvFreshComplexityMean = 3.3811;
inline constexpr double kVbvFreshComplexityPeak = 4.2077;
inline constexpr double kVbvFreshComplexityMin = 2.6028;
inline constexpr std::int64_t kVbvFreshWindowBps =
    2'677'960;
inline constexpr double kVbvFreshPsnrDb = 37.87;
inline constexpr std::int64_t kVbvFreshAvgBps = 2'249'614;

inline VbvMultiContentRegressionCase
vbv_regression_fresh_camera_case() {
  VbvMultiContentRegressionCase c;
  c.id = kVbvFreshCameraCaseId;
  c.category = kVbvFreshCameraCategory;
  c.source =
      "advance26 camera fresh per-frame true re-render "
      "240f 640x360 tri Vulkan llvmpipe U_TIME (NOT "
      "derived) docs/reports/m8-m11-advance26-20261226/"
      "m9_camera_fresh_rerender_demo.txt complexity "
      "mean=3.3811 peak=4.2077 min=2.6028 pairs=239; "
      "tight_2p5m strict VBV window 2677960bps "
      "<=cap3000000 PSNR 37.87dB "
      "ABOVE_EXPECTED_INTERVAL avg 2249614bps "
      "held=true guarantees_window_cap=false";
  c.probe_kind = "reported_mean_peak_exact_fresh_rerender";
  c.measured_complexity_min = kVbvFreshComplexityMin;
  c.measured_complexity_max = kVbvFreshComplexityPeak;
  c.probe_mean = kVbvFreshComplexityMean;
  c.probe_peak = kVbvFreshComplexityPeak;
  c.frame_pairs = 239;
  c.window_cap_bps = 3'000'000;
  c.require_window_guarantee = false;
  c.expected_base_profile = kVbvProfileTightName;
  c.expected_profile = kVbvProfileTightName;
  // mean 3.3811 >= 3.3466 measured-band floor.
  c.expected_band = "HIGH_MEASURED";
  // peak/mean = 1.2445, far under the 3.0 burst rule.
  c.expected_high_peak = false;
  c.expected_peak_fallback = false;
  // Tight VBV bound 3.36Mbps > 3.0Mbps cap: measured
  // window held, guarantee flag stays false.
  c.expected_guarantees_window_cap = false;
  c.expected_held = true;
  c.observation_profile = kVbvProfileTightName;
  c.observation_source =
      "advance26 fresh re-render tight encode exact: "
      "window 2677960bps avg 2249614bps PSNR 37.87dB "
      "240f 640x360";
  c.observation = {kVbvFreshWindowBps, kVbvFreshPsnrDb,
                   kVbvFreshAvgBps, 240, 640, 360};
  return c;
}

// Advance22 three categories + the fresh fourth.
inline std::vector<VbvMultiContentRegressionCase>
vbv_multi_content_regression_cases_four_categories() {
  std::vector<VbvMultiContentRegressionCase> cases =
      vbv_multi_content_regression_cases();
  cases.push_back(vbv_regression_fresh_camera_case());
  return cases;
}

struct VbvFourCategoryRegression {
  std::string error;  // "" when every expectation held
  VbvMultiContentRegression regression;
  std::int64_t category_count = 0;  // 4 on success
  bool fresh_category_present = false;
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

// Replay the four-category set. Exactly one case per
// category; the fresh row's measured numbers are
// pinned (drift = named refusal, the row may not be
// quietly re-measured into a pass); an expectation
// mismatch from the advance22 replay is a named
// refusal here, not a passed=false verdict.
inline VbvFourCategoryRegression
run_vbv_four_category_regression(
    const std::vector<VbvMultiContentRegressionCase>&
        cases) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvFourCategoryRegression out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.lines.clear();
    out.passed = false;
    return out;
  };
  const std::string prefix = "M9_REGRESSION_FOUR_CATEGORY_";
  const std::vector<std::string> required = {
      "synthetic_static", "camera_motion", "beach_v17",
      kVbvFreshCameraCategory};
  std::set<std::string> seen_categories;
  const VbvMultiContentRegressionCase* fresh = nullptr;
  for (const VbvMultiContentRegressionCase& c : cases) {
    if (std::find(required.begin(), required.end(),
                  c.category) == required.end())
      return refuse(prefix + "CATEGORY_UNKNOWN:" +
                    c.category + ":case=" + c.id);
    if (!seen_categories.insert(c.category).second)
      return refuse(prefix + "CATEGORY_DUPLICATE:" +
                    c.category + ":case=" + c.id);
    if (c.category == kVbvFreshCameraCategory) fresh = &c;
  }
  for (const std::string& category : required)
    if (seen_categories.count(category) == 0)
      return refuse(prefix + "CATEGORY_MISSING:" + category);
  if (cases.size() != required.size())
    return refuse(prefix + "CASE_COUNT:cases=" +
                  std::to_string(cases.size()) +
                  ":expected=4");
  out.category_count = 4;
  out.fresh_category_present = fresh != nullptr;

  // Pin the fresh row: every measured number and
  // expectation must equal the advance26 evidence.
  const VbvMultiContentRegressionCase pinned =
      vbv_regression_fresh_camera_case();
  auto drift = [&refuse, &prefix](const char* field,
                                  const std::string& expected,
                                  const std::string& actual) {
    return refuse(prefix + "FRESH_CASE_DRIFT field=" + field +
                  " expected=" + expected +
                  " actual=" + actual);
  };
  if (fresh->id != pinned.id)
    return drift("id", pinned.id, fresh->id);
  if (fresh->probe_kind != pinned.probe_kind)
    return drift("probe_kind", pinned.probe_kind,
                 fresh->probe_kind);
  struct DriftCheck {
    bool bad = false;
    std::string error;
  };
  auto check_double = [](const char* field,
                                   double expected,
                                   double actual) {
    DriftCheck d;
    if (!std::isfinite(actual) ||
        std::abs(actual - expected) > 1e-9) {
      d.bad = true;
      d.error = std::string("field=") + field +
                " expected=" + fmt_fixed(expected, 4) +
                " actual=" + fmt_fixed(actual, 4);
    }
    return d;
  };
  for (const DriftCheck& d :
       {check_double("probe_mean", pinned.probe_mean,
                     fresh->probe_mean),
        check_double("probe_peak", pinned.probe_peak,
                     fresh->probe_peak),
        check_double("measured_complexity_min",
                     pinned.measured_complexity_min,
                     fresh->measured_complexity_min),
        check_double("measured_complexity_max",
                     pinned.measured_complexity_max,
                     fresh->measured_complexity_max),
        check_double("observation_psnr_db",
                     pinned.observation.measured_psnr_db,
                     fresh->observation.measured_psnr_db)})
    if (d.bad)
      return refuse(prefix + "FRESH_CASE_DRIFT " + d.error);
  if (fresh->frame_pairs != pinned.frame_pairs)
    return drift("frame_pairs",
                 std::to_string(pinned.frame_pairs),
                 std::to_string(fresh->frame_pairs));
  if (fresh->window_cap_bps != pinned.window_cap_bps)
    return drift("window_cap_bps",
                 std::to_string(pinned.window_cap_bps),
                 std::to_string(fresh->window_cap_bps));
  if (fresh->require_window_guarantee !=
      pinned.require_window_guarantee)
    return drift(
        "require_window_guarantee",
        bool_name(pinned.require_window_guarantee),
        bool_name(fresh->require_window_guarantee));
  if (fresh->expected_base_profile !=
      pinned.expected_base_profile)
    return drift("expected_base_profile",
                 pinned.expected_base_profile,
                 fresh->expected_base_profile);
  if (fresh->expected_profile != pinned.expected_profile)
    return drift("expected_profile", pinned.expected_profile,
                 fresh->expected_profile);
  if (fresh->expected_band != pinned.expected_band)
    return drift("expected_band", pinned.expected_band,
                 fresh->expected_band);
  if (fresh->expected_high_peak != pinned.expected_high_peak)
    return drift("expected_high_peak",
                 bool_name(pinned.expected_high_peak),
                 bool_name(fresh->expected_high_peak));
  if (fresh->expected_peak_fallback !=
      pinned.expected_peak_fallback)
    return drift("expected_peak_fallback",
                 bool_name(pinned.expected_peak_fallback),
                 bool_name(fresh->expected_peak_fallback));
  if (fresh->expected_guarantees_window_cap !=
      pinned.expected_guarantees_window_cap)
    return drift(
        "expected_guarantees_window_cap",
        bool_name(pinned.expected_guarantees_window_cap),
        bool_name(fresh->expected_guarantees_window_cap));
  if (fresh->expected_held != pinned.expected_held)
    return drift("expected_held",
                 bool_name(pinned.expected_held),
                 bool_name(fresh->expected_held));
  if (fresh->observation_profile !=
      pinned.observation_profile)
    return drift("observation_profile",
                 pinned.observation_profile,
                 fresh->observation_profile);
  const AutoEncodeObservation& obs = fresh->observation;
  const AutoEncodeObservation& pobs = pinned.observation;
  if (obs.measured_worst_window_bps !=
      pobs.measured_worst_window_bps)
    return drift(
        "observation_window_bps",
        std::to_string(pobs.measured_worst_window_bps),
        std::to_string(obs.measured_worst_window_bps));
  if (obs.measured_avg_bps != pobs.measured_avg_bps)
    return drift("observation_avg_bps",
                 std::to_string(pobs.measured_avg_bps),
                 std::to_string(obs.measured_avg_bps));
  if (obs.frames != pobs.frames || obs.width != pobs.width ||
      obs.height != pobs.height)
    return drift("observation_shape",
                 std::to_string(pobs.frames) + "f " +
                     std::to_string(pobs.width) + "x" +
                     std::to_string(pobs.height),
                 std::to_string(obs.frames) + "f " +
                     std::to_string(obs.width) + "x" +
                     std::to_string(obs.height));

  out.regression = run_vbv_multi_content_regression(cases);
  if (!out.regression.ok())
    return refuse(prefix + "REPLAY_REFUSED:" +
                  out.regression.error);
  if (!out.regression.passed) {
    for (const VbvMultiContentRegressionCaseResult& r :
         out.regression.cases)
      if (!r.mismatches.empty())
        return refuse(prefix + "EXPECTATION_MISMATCH:" +
                      r.mismatches.front());
    return refuse(prefix + "EXPECTATION_MISMATCH:unnamed");
  }
  out.passed = true;
  out.lines = out.regression.lines;
  out.lines.push_back(
      "M9_REGRESSION_FOUR_CATEGORY cases=4 categories=4"
      " fresh_category=camera_fresh_rerender"
      " fresh_case=camera_fresh_rerender_tight"
      " complexity_mean=3.3811 complexity_peak=4.2077"
      " complexity_min=2.6028 frames=240"
      " measured_worst_window_bps=2677960"
      " window_cap_bps=3000000 measured_psnr_db=37.87"
      " held=true guarantees_window_cap=false"
      " legacy_failure_window_bps=3031632"
      " legacy_held=false legacy_retained=true"
      " passed=true hardware_encode=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.regression.hash);
  h = hash_str(h, kVbvFreshCameraCategory);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Tamper localization index audit report JSON.
inline constexpr const char*
    kAvOffsetSvgBatchTamperAuditSchema =
        "wf.m10.svg_batch_tamper_audit.v1";

struct AvOffsetSvgBatchTamperAuditJson {
  std::string error;  // "" when the audit rendered
  std::string json;   // empty on refusal, never partial
  std::int64_t document_count = 0;
  std::string localized_id;
  std::string localized_file;
  std::string localized_path;
  std::int64_t localized_index_position = -1;
  std::int64_t mismatched = 0;
  std::int64_t unaffected = 0;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over json bytes
  bool ok() const { return error.empty(); }
};

// Render one advance26 localization sequence as the
// index audit JSON. Fixed key order, built by hand:
// schema, document_count, localized{id,file,path,
// index_position}, mismatched, unaffected,
// tamper_error, stages[], audit[] (id, file, path,
// index_position, match, expected_hash, actual_hash,
// expected_bytes, actual_bytes), verify_hash,
// peak_bucket_index_rederived, real_gpu. The sequence
// is re-validated before any byte is emitted; an
// inconsistent sequence refuses by name, json empty.
inline AvOffsetSvgBatchTamperAuditJson
render_av_offset_svg_batch_tamper_localization_audit_json(
    const AvOffsetSvgBatchTamperLocalizationSequence& seq) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  AvOffsetSvgBatchTamperAuditJson out;
  out.localized_id = seq.localized_id;
  out.localized_file = seq.localized_file;
  out.localized_path = seq.localized_path;
  out.localized_index_position =
      seq.localized_index_position;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.json.clear();
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix = "M10_SVG_BATCH_AUDIT_JSON_";
  if (!seq.ok())
    return refuse(prefix + "SEQUENCE_REFUSED:" + seq.error);
  if (seq.audit.size() < 2)
    return refuse(prefix + "AUDIT_TOO_SMALL:documents=" +
                  std::to_string(seq.audit.size()) +
                  ":minimum=2");
  const std::vector<std::string> want_stages = {
      "export",       "verify_clean", "document_tamper",
      "verify_refused", "localized",  "document_restore",
      "verify_restored"};
  if (seq.stages != want_stages)
    return refuse(prefix + "STAGES_UNEXPECTED:stages=" +
                  std::to_string(seq.stages.size()));
  if (seq.localized_id.empty() ||
      seq.localized_file.empty() ||
      seq.localized_path.empty() ||
      advance22_detail::has_control_char(seq.localized_id) ||
      advance22_detail::has_control_char(seq.localized_file) ||
      advance22_detail::has_control_char(seq.localized_path))
    return refuse(prefix + "LOCALIZED_SHAPE_INVALID:id=" +
                  seq.localized_id);
  const std::string want_tamper_error =
      "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:" +
      seq.localized_id;
  if (seq.tamper_error.rfind(want_tamper_error, 0) != 0)
    return refuse(prefix + "TAMPER_ERROR_UNEXPECTED:expected=" +
                  want_tamper_error +
                  ":actual=" + seq.tamper_error);
  if (seq.mismatched_ids.size() != 1 ||
      seq.mismatched_ids.front() != seq.localized_id)
    return refuse(prefix + "MISMATCHED_SET_UNEXPECTED:count=" +
                  std::to_string(seq.mismatched_ids.size()) +
                  ":localized=" + seq.localized_id);
  if (seq.clean.hash != seq.restored.hash ||
      seq.clean.documents.size() != seq.audit.size())
    return refuse(prefix + "VERIFY_HASH_DRIFT:clean=" +
                  advance21_detail::hex64(seq.clean.hash) +
                  ":restored=" +
                  advance21_detail::hex64(seq.restored.hash));
  std::set<std::string> ids;
  std::int64_t mismatched = 0;
  for (std::size_t i = 0; i < seq.audit.size(); ++i) {
    const AvOffsetSvgBatchDocumentAudit& a = seq.audit[i];
    const std::string at = ":index=" + std::to_string(i) +
                           ":id=" + a.id;
    if (a.id.empty() || a.file_name.empty() ||
        a.path.empty() ||
        advance22_detail::has_control_char(a.id) ||
        advance22_detail::has_control_char(a.file_name) ||
        advance22_detail::has_control_char(a.path))
      return refuse(prefix + "AUDIT_ROW_SHAPE" + at);
    if (!ids.insert(a.id).second)
      return refuse(prefix + "AUDIT_ID_DUPLICATE" + at);
    if (a.index_position != static_cast<std::int64_t>(i))
      return refuse(prefix + "AUDIT_INDEX_POSITION" + at +
                    ":declared=" +
                    std::to_string(a.index_position));
    if (a.expected_bytes <= 0 || a.actual_bytes <= 0)
      return refuse(prefix + "AUDIT_BYTES_INVALID" + at +
                    ":expected=" +
                    std::to_string(a.expected_bytes) +
                    ":actual=" +
                    std::to_string(a.actual_bytes));
    const bool hash_match = a.actual_hash == a.expected_hash;
    const bool bytes_match =
        a.actual_bytes == a.expected_bytes;
    if (a.matches != (hash_match && bytes_match))
      return refuse(prefix + "AUDIT_MATCH_FLAG_INCONSISTENT" +
                    at + ":match=" + bool_name(a.matches) +
                    ":hash_match=" + bool_name(hash_match) +
                    ":bytes_match=" + bool_name(bytes_match));
    const bool is_localized = a.id == seq.localized_id;
    if (is_localized && a.matches)
      return refuse(prefix + "LOCALIZED_ROW_MATCHES" + at);
    if (!is_localized && !a.matches)
      return refuse(prefix + "NEIGHBOUR_MISMATCHED" + at +
                    ":localized=" + seq.localized_id);
    if (is_localized) {
      if (a.file_name != seq.localized_file ||
          a.path != seq.localized_path ||
          a.index_position != seq.localized_index_position)
        return refuse(prefix + "LOCALIZED_ROW_DRIFT" + at +
                      ":file=" + a.file_name +
                      ":path=" + a.path +
                      ":index_position=" +
                      std::to_string(a.index_position));
      if (hash_match)
        return refuse(prefix + "LOCALIZED_HASH_UNCHANGED" +
                      at);
    }
    if (!a.matches) ++mismatched;
  }
  if (mismatched != 1)
    return refuse(prefix + "MISMATCHED_COUNT:count=" +
                  std::to_string(mismatched) +
                  ":expected=1");
  if (ids.count(seq.localized_id) == 0)
    return refuse(prefix + "LOCALIZED_NOT_IN_AUDIT:id=" +
                  seq.localized_id);

  out.document_count =
      static_cast<std::int64_t>(seq.audit.size());
  out.mismatched = mismatched;
  out.unaffected = out.document_count - mismatched;
  std::string json = "{\"schema\":\"";
  json += kAvOffsetSvgBatchTamperAuditSchema;
  json += "\",\"document_count\":" +
          std::to_string(out.document_count) +
          ",\"localized\":{\"id\":\"" +
          advance22_detail::json_escape(seq.localized_id) +
          "\",\"file\":\"" +
          advance22_detail::json_escape(seq.localized_file) +
          "\",\"path\":\"" +
          advance22_detail::json_escape(seq.localized_path) +
          "\",\"index_position\":" +
          std::to_string(seq.localized_index_position) +
          "},\"mismatched\":" + std::to_string(out.mismatched) +
          ",\"unaffected\":" + std::to_string(out.unaffected) +
          ",\"tamper_error\":\"" +
          advance22_detail::json_escape(seq.tamper_error) +
          "\",\"stages\":[";
  for (std::size_t i = 0; i < seq.stages.size(); ++i) {
    if (i > 0) json += ",";
    json += "\"" +
            advance22_detail::json_escape(seq.stages[i]) + "\"";
  }
  json += "],\"audit\":[";
  for (std::size_t i = 0; i < seq.audit.size(); ++i) {
    const AvOffsetSvgBatchDocumentAudit& a = seq.audit[i];
    if (i > 0) json += ",";
    json += "{\"id\":\"" +
            advance22_detail::json_escape(a.id) +
            "\",\"file\":\"" +
            advance22_detail::json_escape(a.file_name) +
            "\",\"path\":\"" +
            advance22_detail::json_escape(a.path) +
            "\",\"index_position\":" +
            std::to_string(a.index_position) +
            ",\"match\":" + bool_name(a.matches) +
            ",\"expected_hash\":\"" +
            advance21_detail::hex64(a.expected_hash) +
            "\",\"actual_hash\":\"" +
            advance21_detail::hex64(a.actual_hash) +
            "\",\"expected_bytes\":" +
            std::to_string(a.expected_bytes) +
            ",\"actual_bytes\":" +
            std::to_string(a.actual_bytes) + "}";
  }
  json += "],\"verify_hash\":\"" +
          advance21_detail::hex64(seq.clean.hash) +
          "\",\"peak_bucket_index_rederived\":false"
          ",\"real_gpu\":\"NOT_VERIFIED\"}\n";
  out.json = json;
  out.hash = advance20_detail::fnv1a(out.json);
  out.lines.push_back(
      "M10_SVG_BATCH_AUDIT_JSON schema=" +
      std::string(kAvOffsetSvgBatchTamperAuditSchema) +
      " documents=" + std::to_string(out.document_count) +
      " localized_id=" + out.localized_id +
      " localized_file=" + out.localized_file +
      " localized_path=" + out.localized_path +
      " localized_index_position=" +
      std::to_string(out.localized_index_position) +
      " mismatched=" + std::to_string(out.mismatched) +
      " unaffected=" + std::to_string(out.unaffected) +
      " json_bytes=" + std::to_string(out.json.size()) +
      " audit_hash=" + advance21_detail::hex64(out.hash) +
      " peak_bucket_index_rederived=false"
      " real_gpu=NOT_VERIFIED");
  return out;
}

// ============================ AICL+ =========================
// Expansion events folded into the panel poll diff.
struct AiclPanelExpansionDiffInput {
  AiclPanelPollDiff base;
  std::vector<std::string> prev_expanded_ids;
  std::vector<std::string> next_expanded_ids;
  // Toggle events of this transition, verbatim:
  // ENTER_EXPAND:<id>... / ENTER_COLLAPSE:<id>... /
  // ENTER_TOGGLE_PRUNED:<id>... Non-ENTER_ events
  // (poll applied, focus moves) are ignored.
  std::vector<std::string> events;
  // A widened claim refuses; this layer never widens.
  bool ai_policy_widened = false;
};

struct AiclPanelExpansionChange {
  std::string id;
  // Named fields that moved: always {"expanded"}.
  std::vector<std::string> fields;
  bool before_expanded = false;
  bool after_expanded = false;
  // ENTER_EXPAND / ENTER_COLLAPSE / ENTER_TOGGLE_PRUNED.
  std::string cause;
  std::string event;  // verbatim naming event
};

struct AiclPanelExpansionDiff {
  std::string error;  // "" when the diff was computed
  // Base diff with "expanded" appended to the fields
  // of changed rows whose expansion also moved.
  AiclPanelPollDiff merged;
  std::vector<AiclPanelExpansionChange> expansion_changes;
  std::vector<std::string> expanded_added;
  std::vector<std::string> expanded_removed_pruned;
  std::vector<std::string> expanded_removed_collapsed;
  // Always false: pure data, A3 stays unauthorized.
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
  bool empty() const {
    return merged.empty() && expansion_changes.empty();
  }
};

// Fold one expansion transition into the panel diff.
// Appearing expansions need ENTER_EXPAND, vanishing
// expansions need ENTER_TOGGLE_PRUNED or
// ENTER_COLLAPSE -- an unnamed appear/vanish refuses
// by name, as does an expansion event naming no real
// transition. Order: added in next order, removed in
// prev order.
inline AiclPanelExpansionDiff diff_aicl_panel_expansion(
    const AiclPanelExpansionDiffInput& in) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  AiclPanelExpansionDiff out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.merged = AiclPanelPollDiff{};
    out.expansion_changes.clear();
    out.expanded_added.clear();
    out.expanded_removed_pruned.clear();
    out.expanded_removed_collapsed.clear();
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix = "AICL_PANEL_EXPANSION_DIFF_";
  if (in.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:expansion diff never "
                  "widens AiPolicy (A3 unauthorized)");
  if (!in.base.ok())
    return refuse(prefix + "BASE_DIFF_REFUSED:" +
                  in.base.error);
  std::set<std::string> prev_set;
  std::set<std::string> next_set;
  std::string id_error;
  auto collect = [&id_error, &prefix](
                     const std::vector<std::string>& ids,
                     const char* which,
                     std::set<std::string>& set) {
    for (const std::string& id : ids) {
      if (id.empty() ||
          advance22_detail::has_control_char(id)) {
        id_error = prefix + "EXPANDED_ID_INVALID:" + which +
                   ":id=" + id;
        return;
      }
      if (!set.insert(id).second) {
        id_error = prefix + "EXPANDED_ID_DUPLICATE:" +
                   which + ":id=" + id;
        return;
      }
    }
  };
  collect(in.prev_expanded_ids, "prev", prev_set);
  if (!id_error.empty()) return refuse(id_error);
  collect(in.next_expanded_ids, "next", next_set);
  if (!id_error.empty()) return refuse(id_error);

  // Parse expansion events: kind -> id -> verbatim.
  struct ParsedEvent {
    std::string kind;
    std::string id;
    std::string verbatim;
  };
  std::vector<ParsedEvent> parsed;
  std::set<std::string> event_keys;
  const std::vector<std::string> kinds = {
      "ENTER_TOGGLE_PRUNED", "ENTER_COLLAPSE",
      "ENTER_EXPAND"};
  for (const std::string& e : in.events) {
    if (e.rfind("ENTER_", 0) != 0) continue;
    // Known non-expansion toggle events ride along
    // with poll/seed transitions; ignore them.
    if (e.rfind("ENTER_TOGGLE_POLL_APPLIED", 0) == 0 ||
        e.rfind("ENTER_TOGGLE_SEEDED", 0) == 0 ||
        e.rfind("ENTER_TOGGLE_DETAIL_INPUTS_UPDATED", 0) ==
            0)
      continue;
    bool matched = false;
    for (const std::string& kind : kinds) {
      const std::string head = kind + ":";
      if (e.rfind(head, 0) != 0) continue;
      matched = true;
      // Row ids contain ':' (pkg:game / script:hud);
      // the id is the remainder minus trailing
      // :key=value annotation segments
      // (expanded=1, reason=row_healed, via=poll).
      std::string id = e.substr(head.size());
      for (;;) {
        const std::size_t colon = id.rfind(':');
        if (colon == std::string::npos) break;
        if (id.find('=', colon) == std::string::npos)
          break;
        id = id.substr(0, colon);
      }
      if (id.empty() ||
          advance22_detail::has_control_char(id))
        return refuse(prefix + "EVENT_ID_INVALID:event=" + e);
      if (!event_keys.insert(kind + ":" + id).second)
        return refuse(prefix + "EVENT_DUPLICATE:event=" + e);
      parsed.push_back({kind, id, e});
      break;
    }
    if (!matched)
      return refuse(prefix + "EVENT_UNKNOWN:event=" + e +
                    ":known=ENTER_EXPAND,ENTER_COLLAPSE,"
                    "ENTER_TOGGLE_PRUNED");
  }
  auto find_event = [&parsed](const std::string& kind,
                              const std::string& id)
      -> const ParsedEvent* {
    for (const ParsedEvent& p : parsed)
      if (p.kind == kind && p.id == id) return &p;
    return nullptr;
  };

  std::set<std::string> transition_ids;
  for (const std::string& id : in.next_expanded_ids) {
    if (prev_set.count(id) != 0) continue;
    transition_ids.insert(id);
    const ParsedEvent* e = find_event("ENTER_EXPAND", id);
    if (e == nullptr)
      return refuse(prefix + "EXPANSION_APPEARED_UNNAMED:id=" +
                    id + ":need event ENTER_EXPAND:" + id);
    AiclPanelExpansionChange change;
    change.id = id;
    change.fields = {"expanded"};
    change.before_expanded = false;
    change.after_expanded = true;
    change.cause = "ENTER_EXPAND";
    change.event = e->verbatim;
    out.expansion_changes.push_back(change);
    out.expanded_added.push_back(id);
  }
  for (const std::string& id : in.prev_expanded_ids) {
    if (next_set.count(id) != 0) continue;
    transition_ids.insert(id);
    const ParsedEvent* pruned =
        find_event("ENTER_TOGGLE_PRUNED", id);
    const ParsedEvent* collapsed =
        find_event("ENTER_COLLAPSE", id);
    if (pruned != nullptr && collapsed != nullptr)
      return refuse(prefix +
                    "EXPANSION_REMOVED_AMBIGUOUS:id=" + id +
                    ":both ENTER_TOGGLE_PRUNED and "
                    "ENTER_COLLAPSE named it");
    if (pruned == nullptr && collapsed == nullptr)
      return refuse(prefix + "EXPANSION_VANISHED_UNNAMED:id=" +
                    id + ":need event ENTER_TOGGLE_PRUNED:" +
                    id + " or ENTER_COLLAPSE:" + id);
    const ParsedEvent* e =
        pruned != nullptr ? pruned : collapsed;
    AiclPanelExpansionChange change;
    change.id = id;
    change.fields = {"expanded"};
    change.before_expanded = true;
    change.after_expanded = false;
    change.cause = e->kind;
    change.event = e->verbatim;
    out.expansion_changes.push_back(change);
    if (pruned != nullptr)
      out.expanded_removed_pruned.push_back(id);
    else
      out.expanded_removed_collapsed.push_back(id);
  }
  for (const ParsedEvent& p : parsed) {
    const bool real =
        (p.kind == "ENTER_EXPAND" &&
         prev_set.count(p.id) == 0 &&
         next_set.count(p.id) != 0) ||
        (p.kind != "ENTER_EXPAND" &&
         prev_set.count(p.id) != 0 &&
         next_set.count(p.id) == 0);
    if (!real)
      return refuse(prefix +
                    "EVENT_WITHOUT_TRANSITION:event=" +
                    p.verbatim);
  }

  // Merge: base changed rows whose expansion moved
  // gain the named "expanded" field (once).
  out.merged = in.base;
  for (AiclPanelRowChange& row_change : out.merged.changed) {
    if (transition_ids.count(row_change.id) == 0) continue;
    if (std::find(row_change.fields.begin(),
                  row_change.fields.end(),
                  "expanded") == row_change.fields.end())
      row_change.fields.push_back("expanded");
  }

  for (const AiclPanelExpansionChange& c :
       out.expansion_changes)
    out.lines.push_back(
        "AICL_PANEL_EXPANSION_CHANGE id=" + c.id +
        " fields=expanded before_expanded=" +
        bool_name(c.before_expanded) + " after_expanded=" +
        bool_name(c.after_expanded) + " cause=" + c.cause +
        " event=\"" + c.event + "\"");
  auto join = [](const std::vector<std::string>& ids) {
    std::string s;
    for (const std::string& id : ids) {
      if (!s.empty()) s += ",";
      s += id;
    }
    return s.empty() ? std::string("none") : s;
  };
  out.lines.push_back(
      "AICL_PANEL_EXPANSION_DIFF sequence=" +
      std::to_string(in.base.sequence) +
      " base_added=" + std::to_string(in.base.added.size()) +
      " base_removed=" +
      std::to_string(in.base.removed.size()) +
      " base_changed=" +
      std::to_string(in.base.changed.size()) +
      " expanded_added=" + join(out.expanded_added) +
      " expanded_removed_pruned=" +
      join(out.expanded_removed_pruned) +
      " expanded_removed_collapsed=" +
      join(out.expanded_removed_collapsed) +
      " expansion_changes=" +
      std::to_string(out.expansion_changes.size()) +
      " ai_policy_widened=false a3_online_authorized=false"
      " note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, in.base.hash);
  for (const AiclPanelExpansionChange& c :
       out.expansion_changes) {
    h = hash_str(h, c.id);
    h = hash_str(h, c.cause);
    h = hash_str(h, c.event);
    h = hash_mix(h, c.after_expanded ? 1u : 2u);
  }
  for (const AiclPanelRowChange& row_change :
       out.merged.changed)
    for (const std::string& f : row_change.fields)
      h = hash_str(h, row_change.id + ":" + f);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M11+ ==========================
// Three-in-one report, deterministic-hash edition.
struct ImportBatchDeterministicReport {
  std::string error;  // "" when the report rendered
  ImportBatchVerdictProgressDeterminismReport report;
  // Report text with the [2/3 PROGRESS] live-order
  // section replaced by one fixed exclusion marker
  // line; footer formal_assets_present=0 stays last.
  std::string deterministic_text;  // empty on refusal
  std::int64_t deterministic_line_count = 0;
  // FNV-1a over deterministic_text only: invariant
  // under progress live order / partial checkpoints.
  std::uint64_t deterministic_hash = 0;
  // Per-run deterministic hashes (canonical summary
  // content, worker-count label excluded), run order
  // workers=1 then workers=4.
  std::vector<std::uint64_t> per_run_deterministic_hashes;
  bool per_run_hashes_equal = false;
  bool deterministic = false;
  int formal_assets_present = 0;  // asserted 0
  std::vector<std::string> lines;  // empty on refusal
  bool ok() const { return error.empty(); }
};

// Render the advance26 three-section report for
// workers=1/4 plus its deterministic hash. Any other
// worker set refuses by name; a nonzero formal count
// refuses through the advance26 gate with no text.
inline ImportBatchDeterministicReport
render_import_batch_deterministic_report(
        const ImportBatchVerdictProgressMerged& merged,
        const std::vector<int>& worker_counts,
        const ImportBatchVerdictProgressDeterminismReportConfig&
            cfg = {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchDeterministicReport out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.deterministic_text.clear();
    out.deterministic_line_count = 0;
    out.deterministic_hash = 0;
    out.per_run_deterministic_hashes.clear();
    out.lines.clear();
    return out;
  };
  const std::string prefix =
      "IMPORT_BATCH_DETERMINISTIC_REPORT_";
  if (worker_counts != std::vector<int>({1, 4})) {
    std::string given;
    for (std::size_t i = 0; i < worker_counts.size(); ++i) {
      if (i > 0) given += ",";
      given += std::to_string(worker_counts[i]);
    }
    return refuse(prefix + "WORKERS_1_4_REQUIRED:given=" +
                  (given.empty() ? std::string("none") : given) +
                  ":expected=1,4");
  }
  out.report =
      render_import_batch_verdict_progress_determinism_report(
          merged, worker_counts, cfg);
  if (!out.report.ok())
    return refuse(prefix + "REPORT_REFUSED:" +
                  out.report.error);
  if (out.report.formal_assets_present != 0)
    return refuse(prefix + "FORMAL_ASSETS_PRESENT:report=" +
                  std::to_string(
                      out.report.formal_assets_present) +
                  ":expected=0");
  out.deterministic = out.report.deterministic;

  // Per-run deterministic hashes from the canonical
  // summaries; the workers= label is excluded so
  // workers=1 and workers=4 hash identically iff
  // their deterministic content agrees.
  const ImportBatchWorkerDeterminism& verdict =
      merged.verdict_render.verdict;
  if (verdict.summaries.size() != 2)
    return refuse(prefix + "SUMMARY_COUNT:count=" +
                  std::to_string(verdict.summaries.size()) +
                  ":expected=2");
  for (std::size_t i = 0; i < verdict.summaries.size();
       ++i) {
    const ImportBatchCanonicalSummary& s =
        verdict.summaries[i];
    if (s.formal_assets_present != 0)
      return refuse(prefix + "FORMAL_ASSETS_PRESENT:summary_"
                             "index=" +
                    std::to_string(i) + ":workers=" +
                    std::to_string(worker_counts[i]) + "=" +
                    std::to_string(s.formal_assets_present) +
                    ":expected=0");
    std::uint64_t h = kHashSeed;
    h = hash_mix(h, s.canonical_hash);
    h = hash_mix(h, static_cast<std::uint64_t>(s.done));
    h = hash_mix(h, static_cast<std::uint64_t>(s.failed));
    h = hash_mix(h,
                 static_cast<std::uint64_t>(s.cancelled));
    h = hash_mix(h, static_cast<std::uint64_t>(s.timeout));
    h = hash_mix(h, 0u);  // formal_assets_present=0
    out.per_run_deterministic_hashes.push_back(h);
  }
  out.per_run_hashes_equal =
      out.per_run_deterministic_hashes[0] ==
      out.per_run_deterministic_hashes[1];
  if (out.deterministic && !out.per_run_hashes_equal)
    return refuse(prefix +
                  "DETERMINISM_INCONSISTENT:deterministic="
                  "true but per-run deterministic hashes "
                  "differ workers=1:" +
                  advance21_detail::hex64(
                      out.per_run_deterministic_hashes[0]) +
                  " workers=4:" +
                  advance21_detail::hex64(
                      out.per_run_deterministic_hashes[1]));

  // Deterministic text: full report minus the
  // [2/3 PROGRESS] live-order section.
  const std::vector<std::string> report_lines =
      advance26_detail::split_fixed_lines(out.report.text);
  std::int64_t progress_at = -1;
  std::int64_t determ_at = -1;
  for (std::size_t i = 0; i < report_lines.size(); ++i) {
    if (report_lines[i].rfind("[2/3 PROGRESS]", 0) == 0)
      progress_at = static_cast<std::int64_t>(i);
    if (report_lines[i].rfind("[3/3 DETERMINISM]", 0) == 0)
      determ_at = static_cast<std::int64_t>(i);
  }
  if (progress_at <= 0 || determ_at <= progress_at + 1)
    return refuse(prefix + "SECTION_SHAPE:progress_at=" +
                  std::to_string(progress_at) +
                  ":determinism_at=" +
                  std::to_string(determ_at));
  // The line before [3/3] is the section separator;
  // keep it, drop everything from the progress header
  // up to (not including) that separator.
  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  std::vector<std::string> det_lines;
  for (std::int64_t i = 0; i < progress_at; ++i)
    det_lines.push_back(
        report_lines[static_cast<std::size_t>(i)]);
  det_lines.push_back(fit_width(
      "[2/3 PROGRESS] excluded_from_deterministic_hash"
      " live_order=true",
      width));
  for (std::int64_t i = determ_at - 1;
       i < static_cast<std::int64_t>(report_lines.size());
       ++i)
    det_lines.push_back(
        report_lines[static_cast<std::size_t>(i)]);
  for (const std::string& line : det_lines) {
    if (static_cast<int>(line.size()) != cfg.width ||
        advance22_detail::has_control_char(line))
      return refuse(prefix + "DETERMINISTIC_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width));
    out.deterministic_text += line;
    out.deterministic_text += '\n';
  }
  if (det_lines.back().rfind("formal_assets_present=0 ", 0) !=
      0)
    return refuse(prefix + "FOOTER_DRIFT:last_line=\"" +
                  det_lines.back() + "\"");
  out.deterministic_line_count =
      static_cast<std::int64_t>(det_lines.size());
  out.deterministic_hash =
      advance20_detail::fnv1a(out.deterministic_text);
  out.formal_assets_present = 0;
  out.lines.push_back(
      std::string(
          "M11_DETERMINISTIC_REPORT workers=1,4 "
          "deterministic=") +
      bool_name(out.deterministic) + " hashes_equal=" +
      bool_name(out.report.hashes_equal) +
      " per_run_hashes_equal=" +
      bool_name(out.per_run_hashes_equal) +
      " canonical_hash=" +
      advance21_detail::hex64(out.report.canonical_hash) +
      " deterministic_hash=" +
      advance21_detail::hex64(out.deterministic_hash) +
      " per_run_deterministic_hash_workers1=" +
      advance21_detail::hex64(
          out.per_run_deterministic_hashes[0]) +
      " per_run_deterministic_hash_workers4=" +
      advance21_detail::hex64(
          out.per_run_deterministic_hashes[1]) +
      " report_hash_includes_live_order=" +
      advance21_detail::hex64(out.report.hash) +
      " progress_live_order_excluded=true report_lines=" +
      std::to_string(out.report.line_count) +
      " deterministic_lines=" +
      std::to_string(out.deterministic_line_count) +
      " formal_assets_present=0");
  return out;
}

// Reports overload: advance24 merge first (its formal
// gate refuses nonzero reports), then the above.
inline ImportBatchDeterministicReport
render_import_batch_deterministic_report(
        const std::vector<ImportBatchProgressReport>& reports,
        const std::vector<int>& worker_counts,
        const ImportBatchVerdictProgressDeterminismReportConfig&
            cfg = {},
        const ImportBatchCanonicalConfig& canonical_cfg = {}) {
  if (worker_counts != std::vector<int>({1, 4})) {
    std::string given;
    for (std::size_t i = 0; i < worker_counts.size(); ++i) {
      if (i > 0) given += ",";
      given += std::to_string(worker_counts[i]);
    }
    ImportBatchDeterministicReport out;
    out.error =
        "IMPORT_BATCH_DETERMINISTIC_REPORT_WORKERS_1_4_"
        "REQUIRED:given=" +
        (given.empty() ? std::string("none") : given) +
        ":expected=1,4";
    return out;
  }
  ImportBatchVerdictProgressMergedConfig merged_cfg;
  merged_cfg.width = cfg.width;
  merged_cfg.snapshot_event_count = cfg.snapshot_event_count;
  const ImportBatchVerdictProgressMerged merged =
      render_import_batch_verdict_progress_merged(
          reports, worker_counts, merged_cfg, canonical_cfg);
  if (!merged.ok()) {
    ImportBatchDeterministicReport out;
    out.error = "IMPORT_BATCH_DETERMINISTIC_REPORT_MERGE_"
                "REFUSED:" +
                merged.error;
    return out;
  }
  return render_import_batch_deterministic_report(
      merged, worker_counts, cfg);
}

}  // namespace wf::milestone
