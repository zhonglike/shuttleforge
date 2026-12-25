// Shuttleforge M8-M11 advance, twenty-fifth cut
// (2026-12-26, based on advance24). Data-layer pieces
// only; M8 is not touched by this cut:
//
//  M9+: camera_motion category real-encode spot check
//      -- verify_vbv_regression_camera_real_encode_
//      spotcheck() pins the advance24 spot check to the
//      camera_motion_tight regression case (category
//      camera_motion, profile tight_2p5m) and asserts
//      the tight caliber in the verdict itself:
//      guarantees_window_cap=false is required, never
//      upgraded by a measured window within cap (VBV
//      bound 3360000 > cap 3000000, the bound error is
//      written out); the legacy red 3031632bps stays
//      legacy_retained=true / legacy_held=false. The
//      frame-source label is mandatory and carried
//      verbatim (per-frame true re-render or derived
//      frames, disclosed by the caller; this layer
//      runs no encode). Held=false is a verdict with
//      lines, not a refusal. Hardware encode / real
//      GPU NOT_VERIFIED. tools/m9_camera_spotcheck_
//      demo.cpp is the resolve/verify driver; the
//      evidence run encodes decoded advance13 camera
//      frames (derived, disclosed) at tight_2p5m.
//
//  M10+: SVG batch index verify-failure recovery
//      sequence -- run_av_offset_svg_batch_index_
//      verify_recovery_sequence() runs the full named
//      sequence export -> verify_clean -> index_tamper
//      -> verify_refused -> index_restore ->
//      verify_restored: the batch exports through
//      advance22, verifies clean through advance23,
//      one hex digit of the named document's hash
//      inside index.json is flipped (same size, JSON
//      stays valid, documents untouched) and the
//      verification must refuse by the name
//      HASH_MISMATCH:<id>, the original index bytes
//      are restored and verification must pass clean
//      with the identical hash and the index bytes
//      back to the exact exported bytes. This is the
//      index-side counterpart of the advance24
//      document-tamper chain. An unknown tamper id
//      refuses before anything is written; a tamper
//      that verifies clean or refuses under another
//      name is itself a named sequence refusal (the
//      index is restored first). The completed stage
//      names ride the result in order.
//      peak_bucket_index_rederived=false and
//      real_gpu=NOT_VERIFIED ride the summary line.
//
//  AICL+: error-detail expansion Enter toggle model
//      -- AiclPanelErrorDetailToggle is the pure-data
//      keyboard model over the advance24 expansion
//      rows: Enter toggles the focused row's error
//      detail (expand a collapsed error row, collapse
//      an expanded one; focus/selection never move),
//      ArrowUp/ArrowDown/PageUp/PageDown/NextError
//      delegate to the advance20 nav with the
//      expanded set preserved. Expanding a healthy
//      row, Enter with no focus / unseeded / empty
//      panel, an unknown key, or expanding an error
//      row whose caller-supplied detail input
//      (rollback state / active version) was never
//      registered all refuse by name with the state
//      untouched -- rollback state is never invented.
//      A poll apply prunes expanded rows that vanished,
//      healed, or lost their detail input, naming
//      each prune. render() feeds the expanded set
//      (panel order) into the advance24 renderer.
//      Pure data, no GUI; ai_policy_widened=false
//      everywhere, A3 online channel still
//      unauthorized, not done. tools/aicl_panel_enter_
//      toggle_demo.cpp wires it to real .aicl packages.
//
//  M11+: verdict+progress merged snapshot console
//      fixed-width rendering --
//      render_import_batch_verdict_progress_console()
//      takes the advance24 merged snapshot and renders
//      it as one console text: a header line, the
//      merged lines verbatim (every line re-validated
//      at exactly the console width, no control
//      chars, never truncated or reflowed), and a
//      closing footer line carrying
//      formal_assets_present=0. A nonzero formal
//      count at any layer (merged, verdict console,
//      any progress snapshot) refuses by name with no
//      text; a width that disagrees with the merged
//      lines refuses instead of truncating. The
//      reports overload runs the advance24 merge
//      first. Determinism stays the verdict's
//      canonical claim; progress snapshots carry live
//      event order, labelled in the merged text.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance24.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Camera-motion category real-encode spot check.
inline constexpr const char* kVbvCameraSpotCheckCaseId =
    "camera_motion_tight";
inline constexpr const char* kVbvCameraSpotCheckCategory =
    "camera_motion";

struct VbvCameraRealEncodeSpotCheck {
  std::string error;  // "" when the verdict was computed
  VbvRegressionRealEncodeSpotCheck spotcheck;
  // Tight caliber, asserted by construction below:
  // the measured window may hold on this content, the
  // guarantee flag never follows it up.
  bool guarantees_window_cap = false;
  bool held = false;
  std::int64_t legacy_failure_window_bps =
      kVbvPeakAnchorLegacyFailureWindowBps;
  bool legacy_held = false;  // 3031632 > 3000000 cap
  bool legacy_retained = true;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Resolve only the camera case (dry chain + pick),
// with the category/profile/guarantee shape asserted
// before any encode is run against it.
inline VbvRegressionSpotCheckCase
resolve_vbv_regression_camera_spotcheck_case(
    const VbvRegressionDryConfig& dry_cfg = {}) {
  VbvRegressionSpotCheckCase out =
      resolve_vbv_regression_spotcheck_case(
          kVbvCameraSpotCheckCaseId, dry_cfg);
  if (!out.ok()) return out;
  const VbvRegressionDryCaseResult& c = out.case_result;
  if (c.category != kVbvCameraSpotCheckCategory ||
      c.profile_name != kVbvProfileTightName ||
      c.guarantees_window_cap) {
    out.error =
        "M9_CAMERA_SPOTCHECK_CASE_SHAPE_UNEXPECTED:case=" +
        c.id + ":category=" + c.category + ":profile=" +
        c.profile_name + ":guarantees_window_cap=" +
        advance20_detail::bool_name(c.guarantees_window_cap) +
        ":expected_category=camera_motion"
        ":expected_profile=tight_2p5m"
        ":expected_guarantees_window_cap=false";
    out.found = false;
  }
  return out;
}

// Judge one measured tight_2p5m encode of the
// camera_motion regression case. The caller ran
// ffmpeg strict VBV and measured window / PSNR / avg;
// frame_source_label must disclose the frame source
// (per-frame true re-render or derived frames).
inline VbvCameraRealEncodeSpotCheck
verify_vbv_regression_camera_real_encode_spotcheck(
    const AutoEncodeObservation& obs,
    const std::string& frame_source_label,
    const VbvRegressionDryConfig& dry_cfg = {}) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  VbvCameraRealEncodeSpotCheck out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.lines.clear();
    out.held = false;
    return out;
  };
  out.spotcheck = verify_vbv_regression_real_encode_spotcheck(
      kVbvCameraSpotCheckCaseId, obs, frame_source_label,
      dry_cfg);
  if (!out.spotcheck.ok())
    return refuse("M9_CAMERA_SPOTCHECK_REFUSED:" +
                  out.spotcheck.error);
  const VbvRegressionRealEncodeSpotCheck& s = out.spotcheck;
  if (s.category != kVbvCameraSpotCheckCategory ||
      s.profile_name != kVbvProfileTightName)
    return refuse(
        "M9_CAMERA_SPOTCHECK_CASE_SHAPE_UNEXPECTED:case=" +
        s.case_id + ":category=" + s.category +
        ":profile=" + s.profile_name);
  // Tight guarantees=false is the caliber, not a
  // finding: if the dry layer ever reported true here
  // the verdict would be lying about the VBV bound.
  if (s.guarantees_window_cap)
    return refuse(
        "M9_CAMERA_SPOTCHECK_GUARANTEE_UNEXPECTEDLY_TRUE:"
        "case=" +
        s.case_id + ":profile=" + s.profile_name +
        ":vbv_validation=" + s.vbv_validation_error);
  out.guarantees_window_cap = false;
  out.held = s.held;
  out.legacy_failure_window_bps =
      s.legacy_failure_window_bps;
  out.legacy_held = s.legacy_held;
  out.legacy_retained = s.legacy_retained;

  out.lines = s.lines;
  out.lines.push_back(
      "M9_CAMERA_SPOTCHECK case=" + s.case_id +
      " category=" + s.category + " profile=" +
      s.profile_name + " measured_worst_window_bps=" +
      std::to_string(s.measured_worst_window_bps) +
      " window_cap_bps=" + std::to_string(s.window_cap_bps) +
      " window_margin_bps=" +
      std::to_string(s.window_cap_bps -
                     s.measured_worst_window_bps) +
      " measured_psnr_db=" +
      advance20_detail::fmt_fixed(s.measured_psnr_db, 2) +
      " psnr_verdict=" + s.psnr_verdict +
      " measured_avg_bps=" +
      std::to_string(s.measured_avg_bps) +
      " target_bitrate_bps=" +
      std::to_string(s.target_bitrate_bps) +
      " held=" + bool_name(out.held) +
      " guarantees_window_cap=false"
      " legacy_failure_window_bps=" +
      std::to_string(out.legacy_failure_window_bps) +
      " legacy_held=false legacy_retained=true"
      " hardware_encode=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, s.hash);
  h = hash_str(h, s.case_id);
  h = hash_mix(h, out.held ? 1u : 2u);
  h = hash_mix(h, 3u);  // guarantees_window_cap=false
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// SVG batch index verify-failure recovery sequence.
struct AvOffsetSvgBatchIndexRecoveryConfig {
  // Document id whose hash claim inside index.json
  // gets one hex digit flipped (same size) between
  // the clean and restored verifications. The
  // document files themselves are never touched.
  std::string tamper_id;
  AvOffsetSvgBatchConfig export_cfg;
  AvOffsetSvgBatchVerifyConfig verify_cfg;
};

struct AvOffsetSvgBatchIndexRecoverySequence {
  std::string error;  // "" when the whole sequence held
  AvOffsetSvgBatchExport exported;
  AvOffsetSvgBatchVerification clean;
  // The named refusal the tampered index produced
  // (HASH_MISMATCH:<tamper_id> on success).
  std::string tamper_error;
  AvOffsetSvgBatchVerification restored;
  std::string tampered_id;
  std::string index_file;
  // Completed stage names, in order: export,
  // verify_clean, index_tamper, verify_refused,
  // index_restore, verify_restored. On a refusal the
  // stages completed before it stay listed.
  std::vector<std::string> stages;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Full index-side recovery sequence over one output
// directory. Export targets must not pre-exist
// (advance22 rule); on a sequence refusal after
// export the exported files stay in place for
// inspection, with the index restored to the exact
// exported bytes before returning whenever it was
// touched.
inline AvOffsetSvgBatchIndexRecoverySequence
run_av_offset_svg_batch_index_verify_recovery_sequence(
    const std::vector<AvOffsetSvgBatchItem>& items,
    const std::filesystem::path& output_dir,
    const AvOffsetSvgBatchIndexRecoveryConfig& cfg) {
  using namespace advance17_detail;
  namespace fs = std::filesystem;
  AvOffsetSvgBatchIndexRecoverySequence out;
  out.tampered_id = cfg.tamper_id;
  out.index_file = cfg.export_cfg.index_file_name;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.lines.clear();
    return out;
  };
  const std::string prefix = "M10_SVG_BATCH_INDEX_RECOVERY_";
  // Tamper target resolved before any write, so an
  // unknown id leaves the directory untouched.
  bool known_id = false;
  std::string known;
  for (const AvOffsetSvgBatchItem& item : items) {
    if (!known.empty()) known += ",";
    known += item.id;
    if (item.id == cfg.tamper_id) known_id = true;
  }
  if (!known_id)
    return refuse(prefix + "TAMPER_ID_UNKNOWN:" +
                  cfg.tamper_id + ":known=" + known);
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
  out.stages.push_back("export");

  const fs::path index_path =
      output_dir / cfg.export_cfg.index_file_name;
  std::string index_on_disk;
  if (!advance23_detail::read_file_bytes(index_path,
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
  out.stages.push_back("verify_clean");

  // Flip one hex digit of the named document's hash
  // claim inside the index (same size, JSON stays
  // valid). The id is [A-Za-z0-9_-]+ by the advance22
  // rule, so the literal search cannot be spoofed by
  // escaping.
  const std::string original_index = out.exported.index_json;
  std::string tampered_index = original_index;
  const std::string id_needle =
      "\"id\":\"" + cfg.tamper_id + "\"";
  const std::size_t id_at = tampered_index.find(id_needle);
  const std::string hash_needle = "\"hash\":\"";
  const std::size_t hash_at =
      id_at == std::string::npos
          ? std::string::npos
          : tampered_index.find(hash_needle, id_at);
  if (hash_at == std::string::npos)
    return refuse(prefix + "INDEX_HASH_CLAIM_NOT_FOUND:" +
                  cfg.tamper_id + ":index=" +
                  cfg.export_cfg.index_file_name);
  const std::size_t digit_at = hash_at + hash_needle.size();
  if (digit_at >= tampered_index.size())
    return refuse(prefix + "INDEX_HASH_CLAIM_TRUNCATED:" +
                  cfg.tamper_id);
  const char digit = tampered_index[digit_at];
  const bool hex_digit =
      (digit >= '0' && digit <= '9') ||
      (digit >= 'a' && digit <= 'f') ||
      (digit >= 'A' && digit <= 'F');
  if (!hex_digit)
    return refuse(prefix + "INDEX_HASH_NOT_HEX:" +
                  cfg.tamper_id + ":byte=" +
                  std::to_string(
                      static_cast<unsigned char>(digit)));
  tampered_index[digit_at] = digit == '0' ? '1' : '0';
  if (tampered_index == original_index ||
      tampered_index.size() != original_index.size())
    return refuse(prefix + "INDEX_TAMPER_NO_CHANGE:" +
                  cfg.tamper_id);
  if (!advance22_detail::write_file_bytes(index_path,
                                          tampered_index))
    return refuse(prefix + "INDEX_TAMPER_WRITE_FAILED:" +
                  cfg.export_cfg.index_file_name);
  out.stages.push_back("index_tamper");

  const AvOffsetSvgBatchVerification tamper =
      verify_av_offset_svg_batch(output_dir, cfg.verify_cfg);
  out.tamper_error = tamper.error;
  // Restore the exact exported index bytes before any
  // verdict on the tamper outcome.
  const bool restored_write =
      advance22_detail::write_file_bytes(index_path,
                                         original_index);
  if (!restored_write)
    return refuse(prefix + "INDEX_RESTORE_WRITE_FAILED:" +
                  cfg.export_cfg.index_file_name);
  out.stages.push_back("index_restore");
  if (tamper.ok())
    return refuse(prefix + "INDEX_TAMPER_VERIFIED_CLEAN:" +
                  cfg.tamper_id);
  const std::string expected_refusal =
      "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:" + cfg.tamper_id;
  if (tamper.error.rfind(expected_refusal, 0) != 0)
    return refuse(prefix +
                  "INDEX_TAMPER_WRONG_REFUSAL:expected=" +
                  expected_refusal + ":actual=" + tamper.error);
  if (!tamper.lines.empty() || !tamper.documents.empty())
    return refuse(prefix + "INDEX_TAMPER_REFUSAL_NOT_EMPTY:" +
                  cfg.tamper_id);
  // verify_refused is recorded after index_restore in
  // wall-clock order; the stage list is re-ordered to
  // the logical sequence below.
  out.stages.insert(out.stages.end() - 1, "verify_refused");

  std::string index_after_restore;
  if (!advance23_detail::read_file_bytes(
           index_path, index_after_restore)
           .empty() ||
      index_after_restore != original_index)
    return refuse(prefix + "INDEX_RESTORE_BYTES_MISMATCH:" +
                  cfg.export_cfg.index_file_name);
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
  out.stages.push_back("verify_restored");

  std::string stage_list;
  for (const std::string& s : out.stages) {
    if (!stage_list.empty()) stage_list += ",";
    stage_list += s;
  }
  out.lines.push_back(
      "M10_SVG_BATCH_INDEX_RECOVERY_EXPORT documents=" +
      std::to_string(out.exported.entries.size()) +
      " total_bytes=" +
      std::to_string(out.exported.total_bytes) + " index=" +
      cfg.export_cfg.index_file_name + " index_bytes=" +
      std::to_string(out.exported.index_json.size()) +
      " index_bytes_match_disk=true");
  out.lines.push_back(
      "M10_SVG_BATCH_INDEX_RECOVERY_VERIFY_CLEAN documents=" +
      std::to_string(out.clean.documents.size()) +
      " total_bytes=" + std::to_string(out.clean.total_bytes) +
      " verify_hash=" +
      advance21_detail::hex64(out.clean.hash) +
      " entries_match_export=true");
  out.lines.push_back(
      "M10_SVG_BATCH_INDEX_RECOVERY_TAMPER_REFUSED id=" +
      cfg.tamper_id + " index=" +
      cfg.export_cfg.index_file_name +
      " index_bytes_same_size=true documents_untouched=true"
      " error=\"" +
      out.tamper_error + "\"");
  out.lines.push_back(
      "M10_SVG_BATCH_INDEX_RECOVERY_RESTORED id=" +
      cfg.tamper_id + " verify_hash=" +
      advance21_detail::hex64(out.restored.hash) +
      " hash_matches_clean=true"
      " index_bytes_match_export=true");
  out.lines.push_back(
      "M10_SVG_BATCH_INDEX_RECOVERY documents=" +
      std::to_string(out.clean.documents.size()) +
      " stages=" + stage_list +
      " peak_bucket_index_rederived=false "
      "real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.exported.hash);
  h = hash_mix(h, out.clean.hash);
  h = hash_str(h, out.tamper_error);
  h = hash_mix(h, out.restored.hash);
  h = hash_str(h, stage_list);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ AICL+ =========================
// Error-detail expansion Enter toggle model (pure data).
struct AiclPanelEnterToggleResult {
  std::string error;  // "" when the key/op applied
  std::string key;    // named key or op attempted
  // EXPANDED / COLLAPSED / FOCUS_MOVED / SEEDED /
  // POLL_APPLIED / DETAIL_INPUTS_UPDATED / NONE.
  std::string action = "NONE";
  std::string row_id;  // toggled row, "" when none
  std::string focused_before;  // "" = none
  std::string focused_after;   // "" = none
  std::string selected_id;     // never moved by keys
  // Expanded row ids after the op, panel order.
  std::vector<std::string> expanded_ids;
  std::vector<std::string> events;
  // Always false: pure data, A3 stays unauthorized.
  bool ai_policy_widened = false;
  bool ok() const { return error.empty(); }
};

class AiclPanelErrorDetailToggle {
 public:
  // Seed rows/selection/focus/page size plus the
  // caller-supplied detail inputs (rollback state /
  // active version per error row; never inferred
  // here). A refusal leaves any previous state intact
  // and the expanded set empty only on a fresh seed.
  AiclPanelEnterToggleResult reset(
      const std::vector<AiclPanelRow>& rows,
      const std::string& selected_id = "",
      const std::string& focused_id = "",
      std::int64_t page_size = 10,
      const std::vector<AiclPanelErrorDetailInput>&
          detail_inputs = {}) {
    AiclPanelEnterToggleResult out = snapshot("RESET");
    const std::string input_error =
        detail_inputs_error(rows, detail_inputs);
    if (!input_error.empty()) {
      out.error = input_error;
      return out;
    }
    AiclWidgetKeyboardNav next_nav = nav_;
    const AiclSelectionFocusResult seeded = next_nav.reset(
        rows, selected_id, focused_id, page_size);
    if (!seeded.ok()) {
      out.error = seeded.error;
      return out;
    }
    nav_ = next_nav;
    rows_ = rows;
    detail_inputs_ = detail_inputs;
    expanded_.clear();
    out = snapshot("RESET");
    out.action = "SEEDED";
    out.events.push_back(
        "ENTER_TOGGLE_SEEDED:rows=" +
        std::to_string(rows.size()) + ":detail_inputs=" +
        std::to_string(detail_inputs.size()));
    return out;
  }

  // Replace the caller-supplied detail inputs (e.g.
  // after a poll changed rollback state). Expanded
  // rows that lose their input are pruned by name --
  // an expanded block is never rendered from invented
  // rollback state.
  AiclPanelEnterToggleResult update_detail_inputs(
      const std::vector<AiclPanelErrorDetailInput>&
          detail_inputs) {
    AiclPanelEnterToggleResult out =
        snapshot("DETAIL_INPUTS");
    if (!nav_.seeded()) {
      out.error = "AICL_PANEL_ENTER_TOGGLE_NOT_SEEDED:"
                  "DETAIL_INPUTS";
      return out;
    }
    const std::string input_error =
        detail_inputs_error(rows_, detail_inputs);
    if (!input_error.empty()) {
      out.error = input_error;
      return out;
    }
    detail_inputs_ = detail_inputs;
    prune_expanded(out, "detail_input_removed");
    out.action = "DETAIL_INPUTS_UPDATED";
    out.expanded_ids = expanded_ids();
    out.events.push_back(
        "ENTER_TOGGLE_DETAIL_INPUTS_UPDATED:inputs=" +
        std::to_string(detail_inputs.size()) +
        ":expanded=" + std::to_string(expanded_.size()));
    return out;
  }

  // Consume one poll diff (advance20 survival rules)
  // with the next rows and their detail inputs.
  // Expanded rows that vanished, healed, or lost
  // their detail input are pruned by name.
  AiclPanelEnterToggleResult apply(
      const AiclPanelPollDiff& diff,
      const std::vector<AiclPanelRow>& next_rows,
      const std::vector<AiclPanelErrorDetailInput>&
          detail_inputs = {}) {
    AiclPanelEnterToggleResult out = snapshot("POLL");
    if (!nav_.seeded()) {
      out.error =
          "AICL_PANEL_ENTER_TOGGLE_NOT_SEEDED:POLL";
      return out;
    }
    const std::string input_error =
        detail_inputs_error(next_rows, detail_inputs);
    if (!input_error.empty()) {
      out.error = input_error;
      return out;
    }
    AiclWidgetKeyboardNav next_nav = nav_;
    const AiclSelectionFocusResult applied =
        next_nav.apply(diff, next_rows);
    if (!applied.ok()) {
      out.error = applied.error;
      return out;
    }
    nav_ = next_nav;
    rows_ = next_rows;
    detail_inputs_ = detail_inputs;
    prune_expanded(out, "poll");
    out.action = "POLL_APPLIED";
    out.focused_after = nav_.focused_id();
    out.selected_id = nav_.selected_id();
    out.expanded_ids = expanded_ids();
    out.events.push_back(
        "ENTER_TOGGLE_POLL_APPLIED:rows=" +
        std::to_string(rows_.size()) + ":expanded=" +
        std::to_string(expanded_.size()));
    return out;
  }

  // One named key. Enter toggles the focused row's
  // error detail; the advance20 nav keys move focus
  // with the expanded set preserved. Every boundary
  // is a named refusal leaving state untouched.
  AiclPanelEnterToggleResult handle_key_name(
      const std::string& name) {
    if (name == "Enter") return handle_enter();
    const AiclNavKeyParse parsed =
        aicl_nav_key_from_name(name);
    AiclPanelEnterToggleResult out = snapshot(name);
    if (!parsed.ok()) {
      out.error =
          "AICL_PANEL_ENTER_TOGGLE_UNKNOWN_KEY:" + name +
          ":known=Enter,ArrowUp,ArrowDown,PageUp,"
          "PageDown,NextError";
      return out;
    }
    const AiclKeyboardNavResult moved =
        nav_.handle_key(parsed.key);
    out.focused_after = nav_.focused_id();
    out.selected_id = nav_.selected_id();
    out.expanded_ids = expanded_ids();
    if (!moved.ok()) {
      out.error = moved.error;
      out.events.clear();
      return out;
    }
    out.action = "FOCUS_MOVED";
    out.events = moved.events;
    return out;
  }

  // Render the advance24 expanded cursor snapshot for
  // the current expanded set (panel order).
  AiclPanelExpandedCursorText render(
      const AiclPanelExpandedCursorConfig& cfg = {}) const {
    std::vector<AiclPanelErrorDetailInput> expanded;
    for (const AiclPanelRow& row : rows_) {
      if (expanded_.count(row.id) == 0) continue;
      for (const AiclPanelErrorDetailInput& in :
           detail_inputs_)
        if (in.row_id == row.id) expanded.push_back(in);
    }
    return render_aicl_panel_expanded_cursor_text(
        nav_, rows_, expanded, cfg);
  }

  bool seeded() const { return nav_.seeded(); }
  const std::string& focused_id() const {
    return nav_.focused_id();
  }
  const std::string& selected_id() const {
    return nav_.selected_id();
  }
  const std::vector<AiclPanelRow>& rows() const {
    return rows_;
  }
  const AiclWidgetKeyboardNav& nav() const { return nav_; }
  bool is_expanded(const std::string& row_id) const {
    return expanded_.count(row_id) != 0;
  }
  // Expanded row ids in panel order.
  std::vector<std::string> expanded_ids() const {
    std::vector<std::string> out;
    for (const AiclPanelRow& row : rows_)
      if (expanded_.count(row.id) != 0) out.push_back(row.id);
    return out;
  }

 private:
  static std::string detail_inputs_error(
      const std::vector<AiclPanelRow>& rows,
      const std::vector<AiclPanelErrorDetailInput>& inputs) {
    std::set<std::string> seen;
    for (const AiclPanelErrorDetailInput& in : inputs) {
      if (!seen.insert(in.row_id).second)
        return "AICL_PANEL_ENTER_TOGGLE_DETAIL_INPUT_"
               "DUPLICATE:" +
               in.row_id;
      bool known = false;
      for (const AiclPanelRow& row : rows)
        if (row.id == in.row_id) known = true;
      if (!known)
        return "AICL_PANEL_ENTER_TOGGLE_DETAIL_INPUT_"
               "ROW_UNKNOWN:" +
               in.row_id;
    }
    return "";
  }

  AiclPanelEnterToggleResult snapshot(
      const std::string& key) const {
    AiclPanelEnterToggleResult out;
    out.key = key;
    out.focused_before = nav_.focused_id();
    out.focused_after = nav_.focused_id();
    out.selected_id = nav_.selected_id();
    out.expanded_ids = expanded_ids();
    out.ai_policy_widened = false;
    return out;
  }

  // Drop expanded ids whose row vanished, healed, or
  // lost its detail input; each prune is named.
  void prune_expanded(AiclPanelEnterToggleResult& out,
                      const char* reason) {
    std::vector<std::string> keep;
    for (const std::string& id : expanded_ids()) {
      const AiclPanelRow* row = nullptr;
      for (const AiclPanelRow& r : rows_)
        if (r.id == id) row = &r;
      bool has_input = false;
      for (const AiclPanelErrorDetailInput& in :
           detail_inputs_)
        if (in.row_id == id) has_input = true;
      const char* why = nullptr;
      if (row == nullptr)
        why = "row_removed";
      else if (row->error.empty() || row->healthy())
        why = "row_healed";
      else if (!has_input)
        why = "detail_input_missing";
      if (why == nullptr) {
        keep.push_back(id);
      } else {
        out.events.push_back(
            std::string("ENTER_TOGGLE_PRUNED:") + id +
            ":reason=" + why + ":via=" + reason);
      }
    }
    expanded_ = std::set<std::string>(keep.begin(),
                                      keep.end());
  }

  AiclPanelEnterToggleResult handle_enter() {
    AiclPanelEnterToggleResult out = snapshot("Enter");
    auto refuse = [&out](const std::string& error) {
      out.error = error;
      out.action = "NONE";
      out.events.clear();
      return out;
    };
    const std::string prefix = "AICL_PANEL_ENTER_TOGGLE_";
    if (!nav_.seeded())
      return refuse(prefix + "NOT_SEEDED:Enter");
    if (rows_.empty())
      return refuse(prefix + "EMPTY_PANEL:Enter");
    const std::string focused = nav_.focused_id();
    if (focused.empty())
      return refuse(prefix + "NO_FOCUS:Enter");
    const AiclPanelRow* row = nullptr;
    for (const AiclPanelRow& r : rows_)
      if (r.id == focused) row = &r;
    if (row == nullptr)
      return refuse(prefix + "FOCUSED_ROW_UNKNOWN:" +
                    focused);
    out.row_id = focused;
    if (expanded_.count(focused) != 0) {
      expanded_.erase(focused);
      out.action = "COLLAPSED";
      out.expanded_ids = expanded_ids();
      out.events.push_back("ENTER_COLLAPSE:" + focused +
                           ":expanded=" +
                           std::to_string(expanded_.size()));
      return out;
    }
    if (row->error.empty() || row->healthy())
      return refuse(prefix + "EXPAND_HEALTHY_ROW:" +
                    focused + ":status=" + row->status +
                    ":class=" +
                    aicl_panel_status_class_name(
                        row->status_class));
    bool has_input = false;
    for (const AiclPanelErrorDetailInput& in :
         detail_inputs_)
      if (in.row_id == focused) has_input = true;
    if (!has_input)
      return refuse(prefix + "DETAIL_INPUT_MISSING:" +
                    focused +
                    ":rollback_state_not_registered");
    expanded_.insert(focused);
    out.action = "EXPANDED";
    out.expanded_ids = expanded_ids();
    out.events.push_back("ENTER_EXPAND:" + focused +
                         ":expanded=" +
                         std::to_string(expanded_.size()));
    return out;
  }

  AiclWidgetKeyboardNav nav_;
  std::vector<AiclPanelRow> rows_;
  std::vector<AiclPanelErrorDetailInput> detail_inputs_;
  std::set<std::string> expanded_;
};

// ============================ M11+ ==========================
// Merged verdict+progress snapshot, console rendering.
struct ImportBatchVerdictProgressConsoleConfig {
  // Must equal the merged snapshot's line width; a
  // disagreement refuses instead of truncating.
  int width = 100;
};

struct ImportBatchVerdictProgressConsoleText {
  std::string error;  // "" when the console text rendered
  std::string text;   // empty on refusal, never partial
  std::int64_t line_count = 0;
  int width = 0;
  bool deterministic = false;
  bool snapshot_partial = false;
  std::int64_t run_count = 0;
  // Asserted 0 at every layer; the footer line of
  // text carries formal_assets_present=0 verbatim.
  int formal_assets_present = 0;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over console text
  bool ok() const { return error.empty(); }
};

// Render one advance24 merged snapshot as fixed-width
// console text: header, merged lines verbatim
// (re-validated at exactly cfg.width), separator,
// formal_assets_present=0 footer as the last line.
inline ImportBatchVerdictProgressConsoleText
render_import_batch_verdict_progress_console(
    const ImportBatchVerdictProgressMerged& merged,
    const ImportBatchVerdictProgressConsoleConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchVerdictProgressConsoleText out;
  out.width = cfg.width;
  out.deterministic = merged.deterministic;
  out.snapshot_partial = merged.snapshot_partial;
  out.run_count = static_cast<std::int64_t>(
      merged.progress_snapshots.size());
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.text.clear();
    out.line_count = 0;
    out.lines.clear();
    return out;
  };
  const std::string prefix =
      "IMPORT_BATCH_VERDICT_PROGRESS_CONSOLE_";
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
  if (!merged.ok())
    return refuse(prefix + "MERGED_REFUSED:" + merged.error);
  // Nonzero formal count at any layer refuses by name,
  // before any text is produced.
  if (merged.formal_assets_present != 0)
    return refuse(prefix + "FORMAL_ASSETS_PRESENT:merged=" +
                  std::to_string(merged.formal_assets_present) +
                  ":expected=0");
  if (merged.verdict_render.formal_assets_present != 0)
    return refuse(
        prefix + "FORMAL_ASSETS_PRESENT:verdict=" +
        std::to_string(
            merged.verdict_render.formal_assets_present) +
        ":expected=0");
  if (merged.verdict_render.console.formal_assets_present !=
      0)
    return refuse(
        prefix + "FORMAL_ASSETS_PRESENT:verdict_console=" +
        std::to_string(merged.verdict_render.console
                           .formal_assets_present) +
        ":expected=0");
  for (std::size_t i = 0;
       i < merged.progress_snapshots.size(); ++i) {
    const int formal =
        merged.progress_snapshots[i].formal_assets_present;
    if (formal != 0)
      return refuse(prefix +
                    "FORMAL_ASSETS_PRESENT:progress_run=" +
                    std::to_string(i) + "=" +
                    std::to_string(formal) + ":expected=0");
  }
  if (merged.text.empty())
    return refuse(prefix + "MERGED_TEXT_EMPTY");
  if (merged.text.back() != '\n')
    return refuse(prefix + "MERGED_TEXT_NOT_NEWLINE_"
                           "TERMINATED");

  std::vector<std::string> merged_lines;
  {
    std::size_t pos = 0;
    while (pos < merged.text.size()) {
      const std::size_t nl = merged.text.find('\n', pos);
      if (nl == std::string::npos) break;
      merged_lines.push_back(
          merged.text.substr(pos, nl - pos));
      pos = nl + 1;
    }
  }
  if (merged.line_count !=
      static_cast<std::int64_t>(merged_lines.size()))
    return refuse(prefix + "MERGED_LINE_COUNT_MISMATCH:"
                           "declared=" +
                  std::to_string(merged.line_count) +
                  ":actual=" +
                  std::to_string(merged_lines.size()));
  for (std::size_t i = 0; i < merged_lines.size(); ++i) {
    const std::string& line = merged_lines[i];
    if (static_cast<int>(line.size()) != cfg.width)
      return refuse(prefix + "WIDTH_MISMATCH:console=" +
                    std::to_string(cfg.width) + ":line=" +
                    std::to_string(i) + ":merged_width=" +
                    std::to_string(line.size()));
    if (advance22_detail::has_control_char(line))
      return refuse(prefix + "CONTROL_CHAR:line=" +
                    std::to_string(i));
  }

  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  std::vector<std::string> lines;
  lines.push_back(fit_width(
      "M11 VERDICT+PROGRESS CONSOLE runs=" +
          std::to_string(out.run_count) +
          " deterministic=" + bool_name(out.deterministic) +
          " snapshot_partial=" +
          bool_name(out.snapshot_partial) +
          " width=" + std::to_string(cfg.width),
      width));
  lines.push_back(std::string(width, '='));
  for (const std::string& line : merged_lines)
    lines.push_back(line);
  lines.push_back(std::string(width, '='));
  // Footer: last line, formal count verbatim.
  lines.push_back(fit_width(
      std::string("formal_assets_present=0 deterministic=") +
          bool_name(out.deterministic) +
          " live_order_excluded_from_verdict=true",
      width));
  for (const std::string& line : lines) {
    out.text += line;
    out.text += '\n';
  }
  out.line_count = static_cast<std::int64_t>(lines.size());
  out.formal_assets_present = 0;
  out.hash = advance20_detail::fnv1a(out.text);
  out.lines.push_back(
      "M11_VERDICT_PROGRESS_CONSOLE runs=" +
      std::to_string(out.run_count) + " deterministic=" +
      bool_name(out.deterministic) +
      " snapshot_partial=" + bool_name(out.snapshot_partial) +
      " width=" + std::to_string(cfg.width) +
      " console_lines=" + std::to_string(out.line_count) +
      " merged_lines=" + std::to_string(merged.line_count) +
      " merged_hash=" + advance21_detail::hex64(merged.hash) +
      " console_hash=" + advance21_detail::hex64(out.hash) +
      " formal_assets_present=0");
  return out;
}

// Reports overload: advance24 merge first (its formal
// gate refuses nonzero reports), then the console
// rendering above.
inline ImportBatchVerdictProgressConsoleText
render_import_batch_verdict_progress_console(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchVerdictProgressMergedConfig& merged_cfg,
    const ImportBatchVerdictProgressConsoleConfig&
        console_cfg = {},
    const ImportBatchCanonicalConfig& canonical_cfg = {}) {
  const ImportBatchVerdictProgressMerged merged =
      render_import_batch_verdict_progress_merged(
          reports, worker_counts, merged_cfg, canonical_cfg);
  if (!merged.ok()) {
    ImportBatchVerdictProgressConsoleText out;
    out.width = console_cfg.width;
    out.error =
        "IMPORT_BATCH_VERDICT_PROGRESS_CONSOLE_MERGED_"
        "REFUSED:" +
        merged.error;
    return out;
  }
  return render_import_batch_verdict_progress_console(
      merged, console_cfg);
}

}  // namespace wf::milestone
