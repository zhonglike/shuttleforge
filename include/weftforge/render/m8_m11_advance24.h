// Shuttleforge M8-M11 advance, twenty-fourth cut
// (2026-12-26, based on advance23). Data-layer pieces
// only; M8 is not touched by this cut:
//
//  M9+: regression dry run + real-encode spot check --
//      resolve_vbv_regression_spotcheck_case() runs the
//      advance23 three-category dry chain and picks one
//      case by id; verify_vbv_regression_real_encode_
//      spotcheck() then judges ONE measured encode
//      observation of that case (ffmpeg strict VBV run
//      by tools/m9_regression_spotcheck_demo.cpp's
//      caller: this layer runs no encode) against the
//      dry recommendation: measured worst 1s window vs
//      cap, measured PSNR vs the recommendation's
//      expected interval, frame count vs the dry case.
//      guarantees_window_cap is copied from the dry
//      case and never upgraded by a measured pass
//      (tight_2p5m stays false with its bound-exceeds-
//      cap error written out); the legacy red
//      3031632bps stays legacy_retained=true /
//      legacy_held=false. Held=false is a verdict with
//      lines, not a refusal; malformed observations /
//      unknown case / missing frame-source label refuse
//      by name with no lines. Hardware encode / real
//      GPU NOT_VERIFIED.
//
//  M10+: SVG batch export->index->verify->tamper->
//      restore full chain -- run_av_offset_svg_batch_
//      export_verify_chain() exports through advance22,
//      re-reads the index file byte-for-byte, verifies
//      clean through advance23 (cross-checked against
//      the export entries), flips one byte of one named
//      document (same size) and requires the named
//      HASH_MISMATCH refusal, restores the original
//      bytes and requires a clean verification with the
//      identical hash. An unknown tamper id refuses
//      before anything is written; a tamper that
//      verifies clean or refuses under another name is
//      itself a named chain refusal (the document is
//      restored first). peak_bucket_index_rederived=
//      false and real_gpu=NOT_VERIFIED ride the summary
//      line, as in advance23.
//
//  AICL+: panel cursor error-detail expansion rows --
//      render_aicl_panel_expanded_cursor_text() renders
//      the advance21 cursor snapshot plus one expanded
//      detail block per named row: the verbatim named
//      error (wrapped, never truncated away), the
//      extracted error code, the jump location when the
//      error carries one (location=not_reported_by_
//      runtime plus the caller-supplied script path
//      when it does not -- never guessed), and the
//      caller-supplied rollback state / active version
//      (ACTIVE_VERSION_KEPT / NO_ACTIVE_VERSION /
//      NOT_APPLICABLE / UNKNOWN_NOT_REPORTED, checked
//      for consistency with the active version).
//      Expanding a healthy row, an unknown / duplicate
//      row, or an inconsistent rollback claim refuses
//      by name with no text. Pure data, no GUI;
//      ai_policy_widened=false everywhere, A3 online
//      channel still unauthorized, not done.
//      tools/aicl_panel_error_detail_demo.cpp wires it
//      to real .aicl packages + script rows (real
//      AiclHotReloader per script, AiPolicy default
//      offline).
//
//  M11+: verdict + progress console merged snapshot --
//      render_import_batch_verdict_progress_merged()
//      runs the advance23 verdict verify+render gate
//      and merges its console text with one advance20
//      progress prefix snapshot per run (final snapshot
//      by default, or a named partial checkpoint) into
//      one fixed-width console text. formal_assets_
//      present=0 is asserted at every layer (verdict,
//      console, each progress snapshot); any refusal
//      yields no merged text. The progress snapshots
//      carry live event order and are labelled as such:
//      determinism is the verdict's canonical claim,
//      never the snapshots' byte equality.
//      tools/m11_verdict_progress_merged_demo.cpp feeds
//      it real std::thread-pool toy-fixture batches at
//      workers=1/4.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance23.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Regression dry case resolution + real-encode spot check.
struct VbvRegressionSpotCheckCase {
  std::string error;  // "" when the case resolved
  VbvRegressionDryRun dry;
  VbvRegressionDryCaseResult case_result;
  bool found = false;
  bool ok() const { return error.empty() && found; }
};

// Run the advance23 dry chain (all three categories)
// and pick one case by exact id. A dry refusal or an
// unknown id refuses by name; the dry result rides
// along for diagnosis either way.
inline VbvRegressionSpotCheckCase
resolve_vbv_regression_spotcheck_case(
    const std::string& case_id,
    const VbvRegressionDryConfig& dry_cfg = {}) {
  VbvRegressionSpotCheckCase out;
  out.dry = run_vbv_regression_capture_chain_dry(
      vbv_multi_content_regression_cases(), dry_cfg);
  if (!out.dry.ok()) {
    out.error = "M9_REGRESSION_SPOTCHECK_DRY_REFUSED:" +
                out.dry.error;
    return out;
  }
  for (const VbvRegressionDryCaseResult& c : out.dry.cases) {
    if (c.id == case_id) {
      out.case_result = c;
      out.found = true;
      return out;
    }
  }
  std::string known;
  for (const VbvRegressionDryCaseResult& c : out.dry.cases) {
    if (!known.empty()) known += ",";
    known += c.id;
  }
  out.error = "M9_REGRESSION_SPOTCHECK_CASE_UNKNOWN:" +
              case_id + ":known=" + known;
  return out;
}

struct VbvRegressionRealEncodeSpotCheck {
  std::string error;  // "" when the verdict was computed
  VbvRegressionSpotCheckCase resolved;
  std::string case_id;
  std::string category;
  std::string profile_name;
  // Copied from the dry case, never upgraded by a
  // measured pass (tight_2p5m: false, bound 3.36M > cap).
  bool guarantees_window_cap = false;
  std::string vbv_validation_error;
  std::int64_t window_cap_bps = 0;
  std::int64_t measured_worst_window_bps = 0;
  bool window_within_cap = false;  // measured, this run
  double measured_psnr_db = 0.0;
  double expected_psnr_low_db = 0.0;
  double expected_psnr_high_db = 0.0;
  // BELOW_/WITHIN_/ABOVE_EXPECTED_INTERVAL, as advance19.
  std::string psnr_verdict;
  std::int64_t measured_avg_bps = 0;
  std::int64_t target_bitrate_bps = 0;
  std::string frame_source_label;
  // Window within cap AND PSNR not below the expected
  // interval. One measured run of one category; not a
  // guarantee for other content.
  bool held = false;
  std::int64_t legacy_failure_window_bps =
      kVbvPeakAnchorLegacyFailureWindowBps;
  bool legacy_held = false;  // 3031632 > 3000000 cap
  bool legacy_retained = true;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Judge one measured encode of the named regression
// case. This layer runs no encode: the caller ran
// ffmpeg strict VBV at the resolved profile and
// measured window / PSNR / avg (see the demo tool).
inline VbvRegressionRealEncodeSpotCheck
verify_vbv_regression_real_encode_spotcheck(
    const std::string& case_id,
    const AutoEncodeObservation& obs,
    const std::string& frame_source_label,
    const VbvRegressionDryConfig& dry_cfg = {}) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvRegressionRealEncodeSpotCheck out;
  out.case_id = case_id;
  out.frame_source_label = frame_source_label;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.lines.clear();
    out.held = false;
    return out;
  };
  const std::string label_err = advance21_detail::label_error(
      frame_source_label,
      "M9_REGRESSION_SPOTCHECK_FRAME_SOURCE",
      kPeakAnchorReencodeFrameSourceMaxBytes);
  if (!label_err.empty()) return refuse(label_err);

  out.resolved =
      resolve_vbv_regression_spotcheck_case(case_id, dry_cfg);
  if (!out.resolved.ok()) return refuse(out.resolved.error);
  const VbvRegressionDryCaseResult& c =
      out.resolved.case_result;

  if (obs.measured_worst_window_bps <= 0)
    return refuse("M9_REGRESSION_SPOTCHECK_WINDOW_INVALID:" +
                  std::to_string(
                      obs.measured_worst_window_bps));
  if (!std::isfinite(obs.measured_psnr_db) ||
      obs.measured_psnr_db <= 0.0)
    return refuse("M9_REGRESSION_SPOTCHECK_PSNR_INVALID:" +
                  fmt_fixed(obs.measured_psnr_db, 4));
  if (obs.measured_avg_bps <= 0)
    return refuse("M9_REGRESSION_SPOTCHECK_AVG_INVALID:" +
                  std::to_string(obs.measured_avg_bps));
  if (obs.width <= 0 || obs.height <= 0)
    return refuse("M9_REGRESSION_SPOTCHECK_SHAPE_INVALID:size=" +
                  std::to_string(obs.width) + "x" +
                  std::to_string(obs.height));
  if (obs.frames != c.frames)
    return refuse(
        "M9_REGRESSION_SPOTCHECK_FRAME_COUNT_MISMATCH:case=" +
        case_id + ":dry_frames=" + std::to_string(c.frames) +
        ":measured_frames=" + std::to_string(obs.frames));

  out.category = c.category;
  out.profile_name = c.profile_name;
  out.guarantees_window_cap = c.guarantees_window_cap;
  out.vbv_validation_error = c.vbv_validation_error;
  out.window_cap_bps = c.window_cap_bps;
  out.measured_worst_window_bps =
      obs.measured_worst_window_bps;
  out.window_within_cap =
      obs.measured_worst_window_bps <= c.window_cap_bps;
  out.measured_psnr_db = obs.measured_psnr_db;
  const VbvProfileRecommendation& rec =
      c.recommendation.recommendation;
  out.expected_psnr_low_db = rec.expected_psnr_low_db;
  out.expected_psnr_high_db = rec.expected_psnr_high_db;
  out.psnr_verdict =
      obs.measured_psnr_db < rec.expected_psnr_low_db
          ? "BELOW_EXPECTED_INTERVAL"
          : (obs.measured_psnr_db > rec.expected_psnr_high_db
                 ? "ABOVE_EXPECTED_INTERVAL"
                 : "WITHIN_EXPECTED_INTERVAL");
  out.measured_avg_bps = obs.measured_avg_bps;
  out.target_bitrate_bps = c.bitrate_bps;
  out.held = out.window_within_cap &&
             out.psnr_verdict != "BELOW_EXPECTED_INTERVAL";

  const VbvProfileEntry& entry = rec.entry;
  out.lines.push_back(
      "M9_REGRESSION_SPOTCHECK case=" + c.id +
      " category=" + c.category + " profile=" +
      c.profile_name + " base_profile=" +
      c.recommendation.base_profile_name +
      " peak_fallback=" +
      bool_name(c.recommendation.peak_fallback_applied) +
      " bitrate_bps=" + std::to_string(c.bitrate_bps) +
      " maxrate_bps=" +
      std::to_string(entry.profile.maxrate_bps) +
      " bufsize_bits=" +
      std::to_string(entry.profile.bufsize_bits) +
      " frames=" + std::to_string(obs.frames) + " size=" +
      std::to_string(obs.width) + "x" +
      std::to_string(obs.height) + " frame_source=\"" +
      frame_source_label + "\" real_encode=true");
  out.lines.push_back(
      "M9_REGRESSION_SPOTCHECK_WINDOW case=" + c.id +
      " measured_worst_window_bps=" +
      std::to_string(out.measured_worst_window_bps) +
      " window_cap_bps=" +
      std::to_string(out.window_cap_bps) +
      " window_verdict=" +
      (out.window_within_cap ? "MEASURED_WITHIN_CAP"
                             : "MEASURED_OVER_CAP") +
      " guarantees_window_cap=" +
      bool_name(out.guarantees_window_cap) +
      " vbv_validation=" +
      (out.vbv_validation_error.empty()
           ? "ok"
           : out.vbv_validation_error));
  out.lines.push_back(
      "M9_REGRESSION_SPOTCHECK_PSNR case=" + c.id +
      " measured_psnr_db=" +
      fmt_fixed(out.measured_psnr_db, 2) +
      " expected_low_db=" +
      fmt_fixed(out.expected_psnr_low_db, 2) +
      " expected_high_db=" +
      fmt_fixed(out.expected_psnr_high_db, 2) +
      " psnr_verdict=" + out.psnr_verdict +
      " measured_avg_bps=" +
      std::to_string(out.measured_avg_bps) +
      " target_bitrate_bps=" +
      std::to_string(out.target_bitrate_bps) +
      " held=" + bool_name(out.held));
  out.lines.push_back(
      "M9_REGRESSION_SPOTCHECK_LEGACY case=" + c.id +
      " legacy_failure_window_bps=" +
      std::to_string(out.legacy_failure_window_bps) +
      " legacy_held=false legacy_retained=true "
      "guarantees_window_cap=" +
      bool_name(out.guarantees_window_cap) +
      " note=\"" +
      (out.guarantees_window_cap
           ? "VBV bound fits the cap; measured window "
             "confirms this run, legacy red retained"
           : "VBV bound exceeds the cap; "
             "guarantees_window_cap=false stands -- a "
             "measured window within cap on this "
             "category is not a guarantee") +
      "\" hardware_encode=NOT_VERIFIED");

  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.resolved.dry.hash);
  h = hash_str(h, c.id);
  h = hash_str(h, frame_source_label);
  h = hash_mix(h, static_cast<std::uint64_t>(
                      out.measured_worst_window_bps));
  h = hash_double_milli(h, out.measured_psnr_db);
  h = hash_mix(h,
               static_cast<std::uint64_t>(out.measured_avg_bps));
  h = hash_mix(h, out.window_within_cap ? 1u : 2u);
  h = hash_mix(h, out.guarantees_window_cap ? 3u : 4u);
  h = hash_mix(h, out.held ? 5u : 6u);
  h = hash_mix(h, static_cast<std::uint64_t>(
                      out.legacy_failure_window_bps));
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// SVG batch export->index->verify->tamper->restore chain.
struct AvOffsetSvgBatchChainConfig {
  // Document id whose file gets one byte flipped (same
  // size) between the clean and restored verifications.
  std::string tamper_id;
  AvOffsetSvgBatchConfig export_cfg;
  AvOffsetSvgBatchVerifyConfig verify_cfg;
};

struct AvOffsetSvgBatchExportVerifyChain {
  std::string error;  // "" when the whole chain held
  AvOffsetSvgBatchExport exported;
  AvOffsetSvgBatchVerification clean;
  // The named refusal the tampered batch produced
  // (HASH_MISMATCH:<tamper_id> on success).
  std::string tamper_error;
  AvOffsetSvgBatchVerification restored;
  std::string tampered_id;
  std::string tampered_file;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Full chain over one output directory. The export
// targets must not pre-exist (advance22 rule); on a
// chain refusal after export the exported files stay
// in place for inspection, with the tampered document
// restored before returning whenever it was touched.
inline AvOffsetSvgBatchExportVerifyChain
run_av_offset_svg_batch_export_verify_chain(
    const std::vector<AvOffsetSvgBatchItem>& items,
    const std::filesystem::path& output_dir,
    const AvOffsetSvgBatchChainConfig& cfg) {
  using namespace advance17_detail;
  namespace fs = std::filesystem;
  AvOffsetSvgBatchExportVerifyChain out;
  out.tampered_id = cfg.tamper_id;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.lines.clear();
    return out;
  };
  const std::string prefix = "M10_SVG_BATCH_CHAIN_";
  // Tamper target resolved before any write, so an
  // unknown id leaves the directory untouched.
  const AvOffsetSvgBatchItem* victim = nullptr;
  for (const AvOffsetSvgBatchItem& item : items)
    if (item.id == cfg.tamper_id) victim = &item;
  if (victim == nullptr) {
    std::string known;
    for (const AvOffsetSvgBatchItem& item : items) {
      if (!known.empty()) known += ",";
      known += item.id;
    }
    return refuse(prefix + "TAMPER_ID_UNKNOWN:" +
                  cfg.tamper_id + ":known=" + known);
  }
  out.tampered_file = victim->file_name;
  if (cfg.export_cfg.index_file_name !=
      cfg.verify_cfg.index_file_name)
    return refuse(prefix + "INDEX_NAME_MISMATCH:export=" +
                  cfg.export_cfg.index_file_name +
                  ":verify=" +
                  cfg.verify_cfg.index_file_name);

  out.exported =
      export_av_offset_svg_batch(items, output_dir,
                                 cfg.export_cfg);
  if (!out.exported.ok())
    return refuse(prefix + "EXPORT_REFUSED:" +
                  out.exported.error);

  // Index on disk must be the exact bytes the export
  // reported (the verify step re-parses it strictly).
  std::string index_on_disk;
  if (!advance23_detail::read_file_bytes(
           output_dir / cfg.export_cfg.index_file_name,
           index_on_disk)
           .empty())
    return refuse(prefix + "INDEX_READ_FAILED:" +
                  cfg.export_cfg.index_file_name);
  if (index_on_disk != out.exported.index_json)
    return refuse(prefix + "INDEX_BYTES_MISMATCH:index=" +
                  cfg.export_cfg.index_file_name +
                  ":export_bytes=" +
                  std::to_string(
                      out.exported.index_json.size()) +
                  ":disk_bytes=" +
                  std::to_string(index_on_disk.size()));

  out.clean =
      verify_av_offset_svg_batch(output_dir, cfg.verify_cfg);
  if (!out.clean.ok())
    return refuse(prefix + "CLEAN_VERIFY_REFUSED:" +
                  out.clean.error);
  if (out.clean.documents.size() !=
          out.exported.entries.size() ||
      out.clean.total_bytes != out.exported.total_bytes)
    return refuse(prefix + "CLEAN_VERIFY_SHAPE_MISMATCH:"
                           "documents=" +
                  std::to_string(out.clean.documents.size()) +
                  ":exported=" +
                  std::to_string(out.exported.entries.size()));
  for (std::size_t i = 0; i < out.exported.entries.size();
       ++i) {
    const AvOffsetSvgBatchEntry& e = out.exported.entries[i];
    const AvOffsetSvgBatchVerifiedDocument& d =
        out.clean.documents[i];
    if (d.id != e.id || d.file_name != e.file_name ||
        d.bytes != e.bytes || d.hash != e.hash)
      return refuse(prefix + "CLEAN_VERIFY_ENTRY_MISMATCH:" +
                    e.id);
  }

  // Tamper one byte (same size), require the named
  // hash refusal, restore, require clean + same hash.
  const fs::path victim_path = output_dir / out.tampered_file;
  std::string original;
  if (!advance23_detail::read_file_bytes(victim_path,
                                         original)
           .empty() ||
      original.empty())
    return refuse(prefix + "TAMPER_READ_FAILED:" +
                  out.tampered_file);
  std::string tampered = original;
  const std::size_t at = tampered.size() / 2;
  tampered[at] = tampered[at] == '0' ? '1' : '0';
  if (tampered == original)
    return refuse(prefix + "TAMPER_NO_CHANGE:" +
                  out.tampered_file);
  if (!advance22_detail::write_file_bytes(victim_path,
                                          tampered))
    return refuse(prefix + "TAMPER_WRITE_FAILED:" +
                  out.tampered_file);
  const AvOffsetSvgBatchVerification tamper =
      verify_av_offset_svg_batch(output_dir, cfg.verify_cfg);
  out.tamper_error = tamper.error;
  const bool restored_write =
      advance22_detail::write_file_bytes(victim_path,
                                         original);
  if (!restored_write)
    return refuse(prefix + "RESTORE_WRITE_FAILED:" +
                  out.tampered_file);
  if (tamper.ok())
    return refuse(prefix + "TAMPER_VERIFIED_CLEAN:" +
                  cfg.tamper_id);
  const std::string expected_refusal =
      "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:" + cfg.tamper_id;
  if (tamper.error.rfind(expected_refusal, 0) != 0)
    return refuse(prefix + "TAMPER_WRONG_REFUSAL:expected=" +
                  expected_refusal + ":actual=" + tamper.error);
  if (!tamper.lines.empty() || !tamper.documents.empty())
    return refuse(prefix + "TAMPER_REFUSAL_NOT_EMPTY:" +
                  cfg.tamper_id);

  out.restored =
      verify_av_offset_svg_batch(output_dir, cfg.verify_cfg);
  if (!out.restored.ok())
    return refuse(prefix + "RESTORED_VERIFY_REFUSED:" +
                  out.restored.error);
  if (out.restored.hash != out.clean.hash ||
      out.restored.total_bytes != out.clean.total_bytes)
    return refuse(prefix + "RESTORED_HASH_DRIFT:clean=" +
                  advance21_detail::hex64(out.clean.hash) +
                  ":restored=" +
                  advance21_detail::hex64(out.restored.hash));

  out.lines.push_back(
      "M10_SVG_BATCH_CHAIN_EXPORT documents=" +
      std::to_string(out.exported.entries.size()) +
      " total_bytes=" +
      std::to_string(out.exported.total_bytes) + " index=" +
      cfg.export_cfg.index_file_name + " index_bytes=" +
      std::to_string(out.exported.index_json.size()) +
      " index_bytes_match_disk=true");
  out.lines.push_back(
      "M10_SVG_BATCH_CHAIN_VERIFY_CLEAN documents=" +
      std::to_string(out.clean.documents.size()) +
      " total_bytes=" + std::to_string(out.clean.total_bytes) +
      " verify_hash=" +
      advance21_detail::hex64(out.clean.hash) +
      " entries_match_export=true");
  out.lines.push_back(
      "M10_SVG_BATCH_CHAIN_TAMPER_REFUSED id=" +
      cfg.tamper_id + " file=" + out.tampered_file +
      " error=\"" + out.tamper_error + "\"");
  out.lines.push_back(
      "M10_SVG_BATCH_CHAIN_RESTORED id=" + cfg.tamper_id +
      " verify_hash=" +
      advance21_detail::hex64(out.restored.hash) +
      " hash_matches_clean=true");
  out.lines.push_back(
      "M10_SVG_BATCH_CHAIN documents=" +
      std::to_string(out.clean.documents.size()) +
      " stages=export,index,verify,tamper_refused,restored"
      " peak_bucket_index_rederived=false "
      "real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.exported.hash);
  h = hash_mix(h, out.clean.hash);
  h = hash_str(h, out.tamper_error);
  h = hash_mix(h, out.restored.hash);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ AICL+ =========================
// Panel cursor error-detail expansion rows (pure data).
struct AiclPanelErrorDetailInput {
  std::string row_id;  // panel row to expand
  // Named rollback state, supplied by the caller from
  // the real reloader / batch outcome, never inferred
  // here: ACTIVE_VERSION_KEPT (candidate failed, the
  // previous version is still active; active_version
  // >= 1), NO_ACTIVE_VERSION (candidate failed with
  // nothing to roll back to; active_version == 0),
  // NOT_APPLICABLE (package rows and other rows with
  // no versioned active script; active_version == -1),
  // UNKNOWN_NOT_REPORTED (caller does not know;
  // active_version == -1, written out as unknown).
  std::string rollback_state;
  std::int64_t active_version = -1;
  // Caller-known script path for the row ("" when the
  // row has none). Shown when the error itself carries
  // no jump location; never used to invent a line.
  std::string script_path;
};

struct AiclPanelExpandedCursorConfig {
  int width = 100;  // every line exactly this wide
};

struct AiclPanelExpandedCursorText {
  std::string error;  // "" when text is a full snapshot
  std::string text;   // empty on refusal, never partial
  std::int64_t line_count = 0;
  std::int64_t row_count = 0;
  std::int64_t expanded_count = 0;
  std::string focused_id;
  std::string selected_id;
  // One summary line per expanded row, panel order.
  std::vector<std::string> detail_lines;
  // Always false: pure data, A3 stays unauthorized.
  bool ai_policy_widened = false;
  std::uint64_t hash = 0;  // FNV-1a over text bytes
  bool ok() const { return error.empty(); }
};

namespace advance24_detail {
// First named error code in the verbatim error: an
// E_<NAME> runtime code wins, then an AICL_<NAME>
// outcome/error name, else UNNAMED_ERROR (written out,
// never invented).
inline std::string aicl_error_code_of(
    const std::string& error) {
  auto scan = [&error](const char* prefix) -> std::string {
    const std::string p = prefix;
    std::size_t at = 0;
    while ((at = error.find(p, at)) != std::string::npos) {
      const bool boundary =
          at == 0 ||
          !((error[at - 1] >= 'A' && error[at - 1] <= 'Z') ||
            (error[at - 1] >= '0' && error[at - 1] <= '9') ||
            error[at - 1] == '_');
      std::size_t end = at + p.size();
      while (end < error.size() &&
             ((error[end] >= 'A' && error[end] <= 'Z') ||
              (error[end] >= '0' && error[end] <= '9') ||
              error[end] == '_'))
        ++end;
      // Require at least one letter after the prefix so
      // a bare "E_" / "AICL_" is not a code.
      bool has_letter = false;
      for (std::size_t i = at + p.size(); i < end; ++i)
        if (error[i] >= 'A' && error[i] <= 'Z')
          has_letter = true;
      if (boundary && has_letter)
        return error.substr(at, end - at);
      at = end > at ? end : at + 1;
    }
    return "";
  };
  const std::string e_code = scan("E_");
  if (!e_code.empty()) return e_code;
  const std::string aicl_code = scan("AICL_");
  if (!aicl_code.empty()) return aicl_code;
  return "UNNAMED_ERROR";
}

inline bool rollback_state_known(const std::string& state) {
  return state == "ACTIVE_VERSION_KEPT" ||
         state == "NO_ACTIVE_VERSION" ||
         state == "NOT_APPLICABLE" ||
         state == "UNKNOWN_NOT_REPORTED";
}
}  // namespace advance24_detail

// Cursor snapshot + expanded error-detail blocks.
// Detail blocks follow panel row order regardless of
// input order. The verbatim named error is wrapped
// across fixed-width lines, never truncated away.
inline AiclPanelExpandedCursorText
render_aicl_panel_expanded_cursor_text(
    const std::vector<AiclPanelRow>& rows,
    const std::string& selected_id,
    const std::string& focused_id,
    const std::vector<AiclPanelErrorDetailInput>& expanded,
    const AiclPanelExpandedCursorConfig& cfg = {}) {
  using advance19_detail::fit_width;
  AiclPanelExpandedCursorText out;
  out.row_count = static_cast<std::int64_t>(rows.size());
  out.focused_id = focused_id;
  out.selected_id = selected_id;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.text.clear();
    out.line_count = 0;
    out.expanded_count = 0;
    out.detail_lines.clear();
    return out;
  };
  const std::string prefix = "AICL_PANEL_ERROR_DETAIL_";
  AiclPanelCursorTextConfig cursor_cfg;
  cursor_cfg.width = cfg.width;
  const AiclPanelCursorText base =
      render_aicl_panel_cursor_text(rows, selected_id,
                                    focused_id, cursor_cfg);
  if (!base.ok())
    return refuse(prefix + "CURSOR_REFUSED:" + base.error);

  std::set<std::string> seen;
  for (const AiclPanelErrorDetailInput& in : expanded) {
    if (!seen.insert(in.row_id).second)
      return refuse(prefix + "DUPLICATE_ROW:" + in.row_id);
    const AiclPanelRow* row = nullptr;
    for (const AiclPanelRow& r : rows)
      if (r.id == in.row_id) row = &r;
    if (row == nullptr)
      return refuse(prefix + "ROW_UNKNOWN:" + in.row_id);
    if (row->error.empty() || row->healthy())
      return refuse(prefix + "EXPAND_HEALTHY_ROW:" +
                    in.row_id + ":status=" + row->status +
                    ":class=" +
                    aicl_panel_status_class_name(
                        row->status_class));
    if (!advance24_detail::rollback_state_known(
            in.rollback_state))
      return refuse(prefix + "ROLLBACK_STATE_UNKNOWN:" +
                    in.row_id + ":" + in.rollback_state);
    const bool version_consistent =
        (in.rollback_state == "ACTIVE_VERSION_KEPT" &&
         in.active_version >= 1) ||
        (in.rollback_state == "NO_ACTIVE_VERSION" &&
         in.active_version == 0) ||
        ((in.rollback_state == "NOT_APPLICABLE" ||
          in.rollback_state == "UNKNOWN_NOT_REPORTED") &&
         in.active_version == -1);
    if (!version_consistent)
      return refuse(prefix +
                    "ROLLBACK_VERSION_INCONSISTENT:" +
                    in.row_id + ":rollback_state=" +
                    in.rollback_state + ":active_version=" +
                    std::to_string(in.active_version));
    if (advance22_detail::has_control_char(in.script_path))
      return refuse(prefix + "SCRIPT_PATH_CONTROL_CHAR:" +
                    in.row_id);
  }

  const std::size_t width = static_cast<std::size_t>(cfg.width);
  std::vector<std::string> lines;
  {
    std::size_t pos = 0;
    while (pos < base.text.size()) {
      const std::size_t nl = base.text.find('\n', pos);
      if (nl == std::string::npos) break;
      lines.push_back(base.text.substr(pos, nl - pos));
      pos = nl + 1;
    }
  }
  // The base footer stays; detail blocks append below
  // it, then the expansion footer closes the snapshot.
  for (const AiclPanelRow& row : rows) {
    const AiclPanelErrorDetailInput* in = nullptr;
    for (const AiclPanelErrorDetailInput& e : expanded)
      if (e.row_id == row.id) in = &e;
    if (in == nullptr) continue;
    ++out.expanded_count;
    const std::string code =
        advance24_detail::aicl_error_code_of(row.error);
    std::string location;
    if (row.jump.valid) {
      location = row.jump.file + ":" +
                 std::to_string(row.jump.line);
      if (row.jump.column > 0)
        location += ":" + std::to_string(row.jump.column);
    } else {
      location = "not_reported_by_runtime";
    }
    lines.push_back(fit_width(
        "  +-- ERROR DETAIL id=" + row.id +
            " status=" + row.status + " class=" +
            aicl_panel_status_class_name(row.status_class) +
            " error_code=" + code,
        width));
    // Verbatim named error, word-wrapped at width-6
    // (a single overlong word hard-splits; no byte of
    // the error is dropped either way).
    const std::string named = "named_error=" + row.error;
    const std::size_t chunk = width - 6;
    std::size_t at = 0;
    while (at < named.size()) {
      std::size_t take = std::min(chunk, named.size() - at);
      if (at + take < named.size()) {
        const std::size_t space =
            named.rfind(' ', at + take - 1);
        if (space != std::string::npos && space > at &&
            space - at > chunk / 2)
          take = space - at;
      }
      lines.push_back(fit_width(
          "  |   " + named.substr(at, take), width));
      at += take;
      if (at < named.size() && named[at] == ' ') ++at;
    }
    lines.push_back(fit_width(
        "  |   location=" + location +
            (row.jump.valid
                 ? std::string(" jump=valid")
                 : " jump=invalid script=" +
                       (in->script_path.empty()
                            ? std::string("unknown")
                            : in->script_path)),
        width));
    lines.push_back(fit_width(
        "  |   rollback_state=" + in->rollback_state +
            " active_version=" +
            (in->active_version < 0
                 ? std::string("none")
                 : std::to_string(in->active_version)) +
            " detail=\"" + row.detail + "\"",
        width));
    lines.push_back(fit_width(
        "  +-- id=" + row.id + " ai_policy_widened=false",
        width));
    out.detail_lines.push_back(
        "AICL_PANEL_ERROR_DETAIL id=" + row.id +
        " status=" + row.status + " class=" +
        aicl_panel_status_class_name(row.status_class) +
        " error_code=" + code + " location=" + location +
        (row.jump.valid || in->script_path.empty()
             ? std::string("")
             : " script=" + in->script_path) +
        " rollback_state=" + in->rollback_state +
        " active_version=" +
        (in->active_version < 0
             ? std::string("none")
             : std::to_string(in->active_version)) +
        " named_error=\"" + row.error +
        "\" ai_policy_widened=false");
  }
  lines.push_back(fit_width(
      "expanded=" + std::to_string(out.expanded_count) +
          " focus=" +
          (focused_id.empty() ? "none" : focused_id) +
          " ai_policy_widened=false note=\"" +
          std::string(kAiclPanelCursorAiPolicyNote) + "\"",
      width));
  for (const std::string& line : lines) {
    out.text += line;
    out.text += '\n';
  }
  out.line_count = static_cast<std::int64_t>(lines.size());
  out.hash = advance20_detail::fnv1a(out.text);
  return out;
}

// Nav overload: rows must be the exact rows the nav
// was seeded/applied with (advance21 rule).
inline AiclPanelExpandedCursorText
render_aicl_panel_expanded_cursor_text(
    const AiclWidgetKeyboardNav& nav,
    const std::vector<AiclPanelRow>& rows,
    const std::vector<AiclPanelErrorDetailInput>& expanded,
    const AiclPanelExpandedCursorConfig& cfg = {}) {
  if (!nav.seeded()) {
    AiclPanelExpandedCursorText out;
    out.error = "AICL_PANEL_ERROR_DETAIL_CURSOR_REFUSED:"
                "AICL_PANEL_CURSOR_NOT_SEEDED";
    out.focused_id = nav.focused_id();
    out.selected_id = nav.selected_id();
    return out;
  }
  const std::vector<std::string>& order = nav.order();
  bool mismatch = order.size() != rows.size();
  for (std::size_t i = 0; !mismatch && i < rows.size(); ++i)
    mismatch = order[i] != rows[i].id;
  if (mismatch) {
    AiclPanelExpandedCursorText out;
    out.error =
        "AICL_PANEL_ERROR_DETAIL_CURSOR_REFUSED:"
        "AICL_PANEL_CURSOR_ROWS_ORDER_MISMATCH:nav_rows=" +
        std::to_string(order.size()) +
        ":given_rows=" + std::to_string(rows.size());
    out.focused_id = nav.focused_id();
    out.selected_id = nav.selected_id();
    return out;
  }
  return render_aicl_panel_expanded_cursor_text(
      rows, nav.selected_id(), nav.focused_id(), expanded,
      cfg);
}

// ============================ M11+ ==========================
// Verdict console + per-run progress snapshots, merged.
struct ImportBatchVerdictProgressMergedConfig {
  int width = 100;  // verdict and progress share it
  // Progress events per run snapshot; -1 = each run's
  // final (full) snapshot, otherwise a partial
  // checkpoint count valid for every run.
  std::int64_t snapshot_event_count = -1;
};

struct ImportBatchVerdictProgressMerged {
  std::string error;  // "" when the merged text rendered
  ImportBatchDeterminismVerdictRender verdict_render;
  std::vector<ImportBatchProgressPrefixText>
      progress_snapshots;  // one per run, worker order
  std::string text;        // empty on refusal
  std::int64_t line_count = 0;
  bool deterministic = false;
  bool snapshot_partial = false;
  int formal_assets_present = 0;  // asserted 0 throughout
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over merged text
  bool ok() const { return error.empty(); }
};

// One gated merged console snapshot: advance23 verdict
// verify+render, then one advance20 progress prefix
// snapshot per run under its own header. The progress
// snapshots carry live event order (labelled in the
// text); determinism is the verdict's canonical claim
// only. formal_assets_present=0 is asserted by the
// verdict gate and again per progress snapshot.
inline ImportBatchVerdictProgressMerged
render_import_batch_verdict_progress_merged(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchVerdictProgressMergedConfig& cfg = {},
    const ImportBatchCanonicalConfig& canonical_cfg = {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchVerdictProgressMerged out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.text.clear();
    out.line_count = 0;
    out.progress_snapshots.clear();
    out.lines.clear();
    return out;
  };
  const std::string prefix =
      "IMPORT_BATCH_VERDICT_PROGRESS_MERGED_";
  if (cfg.width < kImportBatchDeterminismConsoleMinWidth ||
      cfg.width > kImportBatchDeterminismConsoleMaxWidth ||
      cfg.width < kImportBatchProgressTextMinWidth ||
      cfg.width > kImportBatchProgressTextMaxWidth)
    return refuse(prefix + "WIDTH_INVALID:" +
                  std::to_string(cfg.width) + ":valid=" +
                  std::to_string(
                      kImportBatchDeterminismConsoleMinWidth) +
                  ".." +
                  std::to_string(
                      kImportBatchDeterminismConsoleMaxWidth));
  if (cfg.snapshot_event_count == 0 ||
      cfg.snapshot_event_count < -1)
    return refuse(prefix + "SNAPSHOT_EVENT_COUNT_INVALID:" +
                  std::to_string(cfg.snapshot_event_count) +
                  ":valid=-1(final) or >=1");

  ImportBatchDeterminismConsoleConfig console_cfg;
  console_cfg.width = cfg.width;
  out.verdict_render =
      verify_and_render_import_batch_determinism(
          reports, worker_counts, console_cfg, canonical_cfg);
  if (!out.verdict_render.ok())
    return refuse(prefix + "VERDICT_REFUSED:" +
                  out.verdict_render.error);
  out.deterministic = out.verdict_render.deterministic;
  out.formal_assets_present =
      out.verdict_render.formal_assets_present;
  if (out.formal_assets_present != 0 ||
      out.verdict_render.console.formal_assets_present != 0)
    return refuse(prefix + "FORMAL_ASSETS_PRESENT:" +
                  std::to_string(out.formal_assets_present) +
                  ":expected=0");
  if (reports.size() != worker_counts.size())
    return refuse(prefix + "SHAPE_MISMATCH:reports=" +
                  std::to_string(reports.size()) +
                  ":workers=" +
                  std::to_string(worker_counts.size()));

  ImportBatchProgressTextConfig progress_cfg;
  progress_cfg.width = cfg.width;
  progress_cfg.expect_formal_assets_zero = true;
  for (std::size_t i = 0; i < reports.size(); ++i) {
    const std::int64_t total =
        static_cast<std::int64_t>(reports[i].events.size());
    const std::int64_t count =
        cfg.snapshot_event_count < 0
            ? total
            : cfg.snapshot_event_count;
    ImportBatchProgressPrefixText snap =
        render_import_batch_progress_prefix_text(
            reports[i], count, progress_cfg);
    if (!snap.ok())
      return refuse(prefix + "PROGRESS_REFUSED:run=" +
                    std::to_string(i) + ":workers=" +
                    std::to_string(worker_counts[i]) + ":" +
                    snap.error);
    if (snap.formal_assets_present != 0)
      return refuse(prefix + "FORMAL_ASSETS_PRESENT:run=" +
                    std::to_string(i) + ":" +
                    std::to_string(snap.formal_assets_present) +
                    ":expected=0");
    if (i == 0) out.snapshot_partial = snap.partial;
    if (snap.partial != out.snapshot_partial)
      return refuse(prefix + "SNAPSHOT_PARTIAL_MISMATCH:run=" +
                    std::to_string(i));
    out.progress_snapshots.push_back(std::move(snap));
  }

  const std::size_t width = static_cast<std::size_t>(cfg.width);
  std::string workers_list;
  for (std::size_t i = 0; i < worker_counts.size(); ++i) {
    if (i > 0) workers_list += ",";
    workers_list += std::to_string(worker_counts[i]);
  }
  std::vector<std::string> lines;
  lines.push_back(fit_width(
      "M11 VERDICT+PROGRESS MERGED SNAPSHOT runs=" +
          std::to_string(reports.size()) +
          " workers=" + workers_list +
          " deterministic=" + bool_name(out.deterministic) +
          " formal_assets_present=0",
      width));
  lines.push_back(std::string(width, '='));
  {
    std::size_t pos = 0;
    const std::string& console =
        out.verdict_render.console.text;
    while (pos < console.size()) {
      const std::size_t nl = console.find('\n', pos);
      if (nl == std::string::npos) break;
      lines.push_back(console.substr(pos, nl - pos));
      pos = nl + 1;
    }
  }
  for (std::size_t i = 0; i < reports.size(); ++i) {
    const ImportBatchProgressPrefixText& snap =
        out.progress_snapshots[i];
    lines.push_back(std::string(width, '='));
    lines.push_back(fit_width(
        "RUN " + std::to_string(i) + " workers=" +
            std::to_string(worker_counts[i]) +
            " PROGRESS events=" +
            std::to_string(snap.event_count) + "/" +
            std::to_string(snap.total_event_count) +
            " partial=" + bool_name(snap.partial) +
            " formal_assets_present=0 live_order=true",
        width));
    lines.push_back(std::string(width, '-'));
    std::size_t pos = 0;
    while (pos < snap.text.size()) {
      const std::size_t nl = snap.text.find('\n', pos);
      if (nl == std::string::npos) break;
      lines.push_back(snap.text.substr(pos, nl - pos));
      pos = nl + 1;
    }
  }
  lines.push_back(std::string(width, '='));
  lines.push_back(fit_width(
      std::string("MERGED deterministic=") +
          bool_name(out.deterministic) +
          " formal_assets_present=0"
          " live_order_excluded_from_verdict=true",
      width));
  for (const std::string& line : lines) {
    out.text += line;
    out.text += '\n';
  }
  out.line_count = static_cast<std::int64_t>(lines.size());
  out.hash = advance20_detail::fnv1a(out.text);

  out.lines = out.verdict_render.lines;
  out.lines.push_back(
      "M11_VERDICT_PROGRESS_MERGED runs=" +
      std::to_string(reports.size()) +
      " workers=" + workers_list + " deterministic=" +
      bool_name(out.deterministic) +
      " formal_assets_present=0 progress_snapshots=" +
      std::to_string(out.progress_snapshots.size()) +
      " snapshot_partial=" + bool_name(out.snapshot_partial) +
      " snapshot_event_count=" +
      std::to_string(cfg.snapshot_event_count) +
      " canonical_hash=" +
      advance21_detail::hex64(
          out.verdict_render.verdict.canonical_hash) +
      " merged_lines=" + std::to_string(out.line_count) +
      " merged_hash=" + advance21_detail::hex64(out.hash));
  return out;
}

}  // namespace wf::milestone
